package falcon.api.internal;

import falcon.api.Plugin;
import falcon.api.event.Events;
import falcon.api.event.ServerTickEvent;
import falcon.api.service.ProxyLogin;
import falcon.api.service.ProxyPlayer;
import falcon.api.service.Services;

import java.lang.foreign.Arena;
import java.lang.foreign.Linker;
import java.lang.foreign.MemorySegment;
import java.lang.foreign.ValueLayout;
import java.lang.invoke.MethodHandle;
import java.lang.invoke.MethodHandles;
import java.util.HashMap;
import java.util.Map;
import java.util.Optional;
import java.util.concurrent.atomic.AtomicInteger;

public final class EventCallbacksTest {
    private static final MethodHandles.Lookup LOOKUP = MethodHandles.lookup();
    private static final MethodHandle DISPATCH = Linker.nativeLinker().downcallHandle(FalconAbi.EVENT_HANDLER);
    private static final MemorySegment PLUGIN_NAME = Arena.global().allocateFrom("events-test");
    private static final Map<Long, Callback> NATIVE = new HashMap<>();
    private static long nextId = 1;
    private static MemorySegment attempted;
    private static int unsubscribeCalls;
    private static boolean reject;
    private static boolean runDisable;
    private static MemorySegment serviceHandler;
    private static MemorySegment serviceToken;

    public static void main(String[] args) throws Throwable {
        try (Arena arena = Arena.ofConfined()) {
            MemorySegment table = arena.allocate(FalconAbi.ServerApi.LAYOUT);
            table.set(ValueLayout.ADDRESS, FalconAbi.ServerApi.SUBSCRIBE,
                    Upcalls.stub(LOOKUP, "subscribe", FalconAbi.ServerApi.SUBSCRIBE_FUNCTION));
            table.set(ValueLayout.ADDRESS, FalconAbi.ServerApi.SUBSCRIBE_CUSTOM_EVENT,
                    Upcalls.stub(LOOKUP, "subscribeCustom", FalconAbi.ServerApi.SUBSCRIBE_CUSTOM_EVENT_FUNCTION));
            table.set(ValueLayout.ADDRESS, FalconAbi.ServerApi.UNSUBSCRIBE,
                    Upcalls.stub(LOOKUP, "unsubscribe", FalconAbi.ServerApi.UNSUBSCRIBE_FUNCTION));
            table.set(ValueLayout.ADDRESS, FalconAbi.ServerApi.REGISTER_SERVICE,
                    Upcalls.stub(LOOKUP, "registerService", FalconAbi.ServerApi.REGISTER_SERVICE_FUNCTION));
            table.set(ValueLayout.ADDRESS, FalconAbi.ServerApi.LOG,
                    Upcalls.stub(LOOKUP, "log", FalconAbi.ServerApi.LOG_FUNCTION));
            table.set(ValueLayout.JAVA_INT, FalconAbi.ServerApi.SIZE, (int) table.byteSize());
            table.set(ValueLayout.JAVA_INT, FalconAbi.ServerApi.VERSION_MAJOR, FalconAbi.API_VERSION_MAJOR);
            table.set(ValueLayout.JAVA_INT, FalconAbi.ServerApi.VERSION_MINOR, FalconAbi.API_VERSION_MINOR);
            table.set(ValueLayout.ADDRESS, FalconAbi.ServerApi.PLUGIN_NAME,
                    Upcalls.stub(LOOKUP, "pluginName", FalconAbi.ServerApi.PLUGIN_NAME_FUNCTION));
            Interop.bind(table);
            runCases();
            failedActivationReleasesCallbacks(arena, table);
        }
    }

    private static void failedActivationReleasesCallbacks(Arena arena, MemorySegment table) throws Throwable {
        MemorySegment callbacks = arena.allocate(FalconAbi.PluginCallbacks.LAYOUT);
        require(Loader.load(table.address(), 1, callbacks.address(), "events-test.jar", FailingPlugin.class.getName(),
                ""), "could not load the lifecycle fixture");
        MemorySegment token = callbacks.get(ValueLayout.ADDRESS, FalconAbi.PluginCallbacks.USER_DATA);
        Linker linker = Linker.nativeLinker();
        linker.downcallHandle(FalconAbi.PluginCallbacks.ON_LOAD_FUNCTION).invokeExact(
                callbacks.get(ValueLayout.ADDRESS, FalconAbi.PluginCallbacks.ON_LOAD), token);
        int enabled = (int) linker.downcallHandle(FalconAbi.PluginCallbacks.ON_ENABLE_FUNCTION).invokeExact(
                callbacks.get(ValueLayout.ADDRESS, FalconAbi.PluginCallbacks.ON_ENABLE), token);
        require(enabled == 0 && Upcalls.target(attempted, Object.class) != null,
                "failed activation released its callback before onDisable");
        linker.downcallHandle(FalconAbi.PluginCallbacks.ON_DISABLE_FUNCTION).invokeExact(
                callbacks.get(ValueLayout.ADDRESS, FalconAbi.PluginCallbacks.ON_DISABLE), token);
        require(runDisable && Upcalls.target(token, PluginContext.class) == null
                && Upcalls.target(attempted, Object.class) == null, "throwing onDisable leaked plugin callbacks");
        NATIVE.clear();
    }

    public static final class FailingPlugin extends Plugin {
        @Override
        public boolean onEnable() {
            events().on(ServerTickEvent.class, event -> {});
            return false;
        }

        @Override
        public void onDisable() {
            runDisable = true;
            throw new IllegalStateException("disable failed");
        }
    }

    private static void runCases() throws Throwable {
        PluginContext context = new PluginContext(MemorySegment.ofAddress(1), "test");
        context.attach(EventCallbacksTest.class.getClassLoader(), null);
        Events events = new Events(context);
        Services services = new Services(context);

        AtomicInteger calls = new AtomicInteger();
        long standard = events.on(ServerTickEvent.class, event -> calls.incrementAndGet());
        Callback first = NATIVE.get(standard);
        Thread worker = new Thread(() -> services.off(standard));
        worker.start();
        worker.join();
        first.run();
        require(calls.get() == 1 && NATIVE.containsKey(standard) && unsubscribeCalls == 0,
                "off-thread removal must leave both registrations active");

        services.off(standard);
        services.off(standard);
        first.run();
        require(calls.get() == 1 && !NATIVE.containsKey(standard) && unsubscribeCalls == 1
                && Upcalls.target(first.token(), Object.class) == null, "cross-removal leaked a standard listener");

        long custom = services.on("test", event -> calls.incrementAndGet());
        Callback second = NATIVE.get(custom);
        events.off(custom);
        require(!NATIVE.containsKey(custom) && Upcalls.target(second.token(), Object.class) == null,
                "cross-removal leaked a custom listener");

        reject = true;
        require(events.on(ServerTickEvent.class, event -> {}) == 0
                && Upcalls.target(attempted, Object.class) == null, "native refusal leaked the Java handler");
        reject = false;
        try {
            context.subscribe(new Object(), token -> {
                attempted = token;
                throw new IllegalStateException("registration failed");
            });
            throw new AssertionError("registration failure was swallowed");
        } catch (IllegalStateException expected) {
            require(Upcalls.target(attempted, Object.class) == null, "failed registration leaked the Java handler");
        }

        ProxyLogin[] read = {null};
        require(services.readProxyLogins(login -> {
            read[0] = login;
            return login.clientData().equals("{}") ? Optional.empty()
                    : Optional.of(new ProxyPlayer("203.0.113.7", login.tokenXuid()));
        }), "the proxy reader was rejected");
        require(ask("2535\n[\n]").equals("203.0.113.7\n2535") && read[0].equals(new ProxyLogin("2535", "[\n]")),
                "the login or the player was cut wrong");
        require(ask("\n[]").equals("203.0.113.7\n") && read[0].tokenXuid().isEmpty(),
                "a login without a token XUID was misread");
        require(ask("\n{}").isEmpty() && ask("").isEmpty(), "an unread login got a player");

        long pending = services.on("pending", event -> calls.incrementAndGet());
        MemorySegment listener = NATIVE.remove(pending).token();
        MemorySegment lifecycle = Upcalls.register(context);
        require(Loader.release(lifecycle.address()), "loader did not release a skipped plugin");
        require(Upcalls.target(listener, Object.class) == null
                && Upcalls.target(lifecycle, PluginContext.class) == null
                && !Loader.release(lifecycle.address()), "plugin cleanup leaked callbacks or was not idempotent");
    }

    private static String ask(String request) throws Throwable {
        try (Arena arena = Arena.ofConfined()) {
            MethodHandle serve = Linker.nativeLinker().downcallHandle(FalconAbi.SERVICE_HANDLER);
            return Interop.string((MemorySegment) serve.invokeExact(serviceHandler, Interop.text(arena, request),
                    serviceToken));
        }
    }

    private static int registerService(MemorySegment plugin, MemorySegment name, MemorySegment handler,
                                       MemorySegment token) {
        serviceHandler = handler;
        serviceToken = token;
        return 1;
    }

    private static long subscribe(MemorySegment plugin, int type, int priority, int ignoreCancelled,
                                  MemorySegment handler, MemorySegment token) {
        attempted = token;
        if (reject) {
            return 0;
        }
        long id = nextId++;
        NATIVE.put(id, new Callback(handler, token));
        return id;
    }

    private static long subscribeCustom(MemorySegment plugin, MemorySegment name, int priority, int ignoreCancelled,
                                        MemorySegment handler, MemorySegment token) {
        return subscribe(plugin, FalconAbi.EVENT_CUSTOM, priority, ignoreCancelled, handler, token);
    }

    private static void unsubscribe(long id) {
        unsubscribeCalls++;
        NATIVE.remove(id);
    }

    private static void log(MemorySegment plugin, int level, MemorySegment message) {
    }

    private static MemorySegment pluginName(MemorySegment plugin) {
        return PLUGIN_NAME;
    }

    private static void require(boolean condition, String message) {
        if (!condition) {
            throw new AssertionError(message);
        }
    }

    private record Callback(MemorySegment handler, MemorySegment token) {
        void run() throws Throwable {
            DISPATCH.invokeExact(handler, MemorySegment.NULL, token);
        }
    }
}
