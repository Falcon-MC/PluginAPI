package falcon.api.internal;

import falcon.api.Plugin;

import java.io.PrintWriter;
import java.io.StringWriter;
import java.lang.foreign.Arena;
import java.lang.foreign.MemorySegment;
import java.util.HashMap;
import java.util.Map;
import java.util.function.BooleanSupplier;
import java.util.function.ToLongFunction;

public final class PluginContext {
    private static final ThreadLocal<PluginContext> PENDING = new ThreadLocal<>();

    private final MemorySegment mHandle;
    private final String mName;
    private final Thread mServerThread = Thread.currentThread();
    private final Map<Long, MemorySegment> mSubscriptions = new HashMap<>();
    private final Map<String, MemorySegment> mProviders = new HashMap<>();
    private volatile ClassLoader mClassLoader;
    private volatile Plugin mPlugin;
    private boolean mLoadSucceeded;

    PluginContext(MemorySegment handle, String name) {
        mHandle = handle;
        mName = name;
    }

    public static PluginContext claim() {
        PluginContext context = PENDING.get();
        if (context == null) {
            throw new IllegalStateException("Plugins are created by the server");
        }
        PENDING.remove();
        return context;
    }

    static void offer(PluginContext context) {
        PENDING.set(context);
    }

    static void withdraw() {
        PENDING.remove();
    }

    void attach(ClassLoader classLoader, Plugin plugin) {
        mClassLoader = classLoader;
        mPlugin = plugin;
    }

    Plugin plugin() {
        return mPlugin;
    }

    ClassLoader classLoader() {
        return mClassLoader;
    }

    void onLoad() {
        mLoadSucceeded = test("onLoad threw an exception", () -> {
            mPlugin.onLoad();
            return true;
        });
    }

    boolean loaded() {
        return mLoadSucceeded;
    }

    public long subscribe(Object handler, ToLongFunction<MemorySegment> register) {
        if (!onServerThread("subscribe")) {
            return 0;
        }
        MemorySegment token = Upcalls.register(handler);
        boolean remembered = false;
        try {
            long id = register.applyAsLong(token);
            if (id != 0) {
                try {
                    mSubscriptions.put(id, token);
                } catch (RuntimeException | Error failure) {
                    Interop.api().unsubscribe(id);
                    throw failure;
                }
                remembered = true;
            }
            return id;
        } finally {
            if (!remembered) {
                release(token);
            }
        }
    }

    public void unsubscribe(long id) {
        if (!onServerThread("unsubscribe")) {
            return;
        }
        MemorySegment token = mSubscriptions.get(id);
        if (token != null) {
            Interop.api().unsubscribe(id);
            release(mSubscriptions.remove(id));
        }
    }

    public boolean isServerThread() {
        return Thread.currentThread() == mServerThread;
    }

    public boolean onServerThread(String operation) {
        if (isServerThread()) {
            return true;
        }
        log(FalconAbi.LOG_WARNING, operation + " must run on the server thread");
        return false;
    }

    public void rememberProvider(String name, MemorySegment token) {
        release(mProviders.put(name, token));
    }

    public void forgetProvider(String name) {
        release(mProviders.remove(name));
    }

    void releaseEventCallbacks() {
        mSubscriptions.values().forEach(PluginContext::release);
        mSubscriptions.clear();
        mProviders.values().forEach(PluginContext::release);
        mProviders.clear();
    }

    private static void release(MemorySegment token) {
        if (token != null) {
            Upcalls.release(token, Object.class);
        }
    }

    public MemorySegment handle() {
        return mHandle;
    }

    public String name() {
        return mName;
    }

    public void log(int level, String message) {
        try (Arena arena = Arena.ofConfined()) {
            Interop.api().log(mHandle, level, Interop.text(arena, message));
        }
    }

    public void report(String where, Throwable throwable) {
        try {
            StringWriter trace = new StringWriter();
            throwable.printStackTrace(new PrintWriter(trace));
            log(FalconAbi.LOG_ERROR, where + ": " + trace.toString().stripTrailing());
        } catch (Throwable ignored) {
        }
    }

    public void guard(String where, Runnable action) {
        ClassLoader previous = enter();
        try {
            action.run();
        } catch (Throwable throwable) {
            report(where, throwable);
        } finally {
            leave(previous);
        }
    }

    public boolean test(String where, BooleanSupplier action) {
        ClassLoader previous = enter();
        try {
            return action.getAsBoolean();
        } catch (Throwable throwable) {
            report(where, throwable);
            return false;
        } finally {
            leave(previous);
        }
    }

    private ClassLoader enter() {
        Thread thread = Thread.currentThread();
        ClassLoader previous = thread.getContextClassLoader();
        ClassLoader own = mClassLoader;
        if (own != null) {
            thread.setContextClassLoader(own);
        }
        return previous;
    }

    private static void leave(ClassLoader previous) {
        Thread.currentThread().setContextClassLoader(previous);
    }
}
