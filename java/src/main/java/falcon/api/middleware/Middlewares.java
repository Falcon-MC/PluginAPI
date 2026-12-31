package falcon.api.middleware;

import falcon.api.Player;
import falcon.api.internal.FalconAbi;
import falcon.api.internal.Interop;
import falcon.api.internal.NativeApi;
import falcon.api.internal.PluginContext;
import falcon.api.internal.Upcalls;

import java.lang.foreign.Arena;
import java.lang.foreign.MemorySegment;
import java.lang.foreign.ValueLayout;
import java.lang.invoke.MethodHandles;
import java.util.concurrent.CompletionException;
import java.util.concurrent.CompletionStage;
import java.util.concurrent.ExecutionException;

/** Makes players wait while a plugin loads their data, without blocking the server. */
public final class Middlewares {
    private static final MethodHandles.Lookup LOOKUP = MethodHandles.lookup();
    private static final MemorySegment RUN = Upcalls.stub(LOOKUP, "run", FalconAbi.MIDDLEWARE_HANDLER);
    private static final MemorySegment RELEASE = Upcalls.stub(LOOKUP, "release", FalconAbi.MIDDLEWARE_RELEASE);
    private static final MemorySegment SETTLE = Upcalls.stub(LOOKUP, "settleLater", FalconAbi.TASK);

    private final PluginContext mContext;

    public Middlewares(PluginContext context) {
        mContext = context;
    }

    /** For every player. Returns its id, 0 when it is refused: the log says why. */
    public long add(Middleware middleware) {
        return register(null, middleware);
    }

    /** For this player, until they leave. */
    public long add(Player player, Middleware middleware) {
        return register(player, middleware);
    }

    /** What still waits for it is dropped. */
    public boolean remove(long middleware) {
        return mContext.onServerThread("remove") && api().removeMiddleware(mContext.handle(), middleware) != 0;
    }

    private long register(Player player, Middleware middleware) {
        if (!mContext.onServerThread("add")) {
            return 0;
        }
        MemorySegment token = Upcalls.register(new Registration(mContext, middleware.handler()));
        long id = 0;
        try (Arena arena = Arena.ofConfined()) {
            int[] packets = middleware.packets();
            int states = (middleware.whileLoading() ? FalconAbi.MIDDLEWARE_WHILE_LOADING : 0)
                    | (middleware.whileSpawned() ? FalconAbi.MIDDLEWARE_WHILE_SPAWNED : 0);
            MemorySegment descriptor = arena.allocate(FalconAbi.MiddlewareDescriptor.LAYOUT);
            descriptor.set(ValueLayout.ADDRESS, FalconAbi.MiddlewareDescriptor.NAME,
                    Interop.text(arena, middleware.name()));
            descriptor.set(ValueLayout.JAVA_INT, FalconAbi.MiddlewareDescriptor.STEP, middleware.step().value());
            descriptor.set(ValueLayout.ADDRESS, FalconAbi.MiddlewareDescriptor.PACKETS,
                    packets.length == 0 ? MemorySegment.NULL : arena.allocateFrom(ValueLayout.JAVA_INT, packets));
            descriptor.set(ValueLayout.JAVA_INT, FalconAbi.MiddlewareDescriptor.PACKET_COUNT, packets.length);
            descriptor.set(ValueLayout.JAVA_INT, FalconAbi.MiddlewareDescriptor.PRIORITY,
                    middleware.priority().value());
            descriptor.set(ValueLayout.JAVA_INT, FalconAbi.MiddlewareDescriptor.ONCE, middleware.runsOnce() ? 1 : 0);
            descriptor.set(ValueLayout.JAVA_INT, FalconAbi.MiddlewareDescriptor.STATES, states);
            descriptor.set(ValueLayout.ADDRESS, FalconAbi.MiddlewareDescriptor.HANDLER, RUN);
            descriptor.set(ValueLayout.ADDRESS, FalconAbi.MiddlewareDescriptor.RELEASE, RELEASE);
            descriptor.set(ValueLayout.ADDRESS, FalconAbi.MiddlewareDescriptor.USER_DATA, token);
            id = player == null ? api().registerMiddleware(mContext.handle(), descriptor)
                    : api().playerRegisterMiddleware(mContext.handle(), player.handle(), descriptor);
            return id;
        } finally {
            if (id == 0) {
                Upcalls.release(token, Registration.class);
            }
        }
    }

    private static void run(MemorySegment call, MemorySegment userData) {
        try {
            Interop.releaseCollected();
            Registration registration = Upcalls.target(userData, Registration.class);
            if (registration == null) {
                return;
            }
            MemorySegment given = call.reinterpret(FalconAbi.MiddlewareCall.LAYOUT.byteSize());
            long token = given.get(ValueLayout.JAVA_LONG, FalconAbi.MiddlewareCall.TOKEN);
            int size = given.get(ValueLayout.JAVA_INT, FalconAbi.MiddlewareCall.SIZE);
            byte[] data = size == 0 ? new byte[0]
                    : given.get(ValueLayout.ADDRESS, FalconAbi.MiddlewareCall.DATA).reinterpret(size)
                            .toArray(ValueLayout.JAVA_BYTE);
            MemorySegment player = given.get(ValueLayout.ADDRESS, FalconAbi.MiddlewareCall.PLAYER);
            MiddlewareContext context = new MiddlewareContext(registration.context(),
                    api().entityRuntimeId(api().playerEntity(player)),
                    MiddlewareStep.of(given.get(ValueLayout.JAVA_INT, FalconAbi.MiddlewareCall.STEP)),
                    given.get(ValueLayout.JAVA_INT, FalconAbi.MiddlewareCall.PACKET_ID), data);
            boolean started = registration.context().test("A middleware threw an exception", () -> {
                CompletionStage<?> stage;
                try {
                    stage = registration.handler().handle(context);
                } catch (Throwable throwable) {
                    settle(registration.context(), token, throwable);
                    return true;
                }
                if (stage == null) {
                    settle(registration.context(), token, null);
                } else {
                    stage.whenComplete((ignored, throwable) -> settle(registration.context(), token, throwable));
                }
                return true;
            });
            if (!started) {
                send(new Answer(registration.context(), token, FalconAbi.MIDDLEWARE_DROP, null));
            }
        } catch (Throwable ignored) {
        }
    }

    private static void release(MemorySegment userData) {
        try {
            Upcalls.release(userData, Registration.class);
        } catch (Throwable ignored) {
        }
    }

    private static void settle(PluginContext context, long token, Throwable failure) {
        Throwable cause = failure;
        while ((cause instanceof CompletionException || cause instanceof ExecutionException)
                && cause.getCause() != null) {
            cause = cause.getCause();
        }
        Answer answer;
        if (cause == null) {
            answer = new Answer(context, token, FalconAbi.MIDDLEWARE_NEXT, null);
        } else if (cause instanceof MiddlewareRefusal) {
            answer = new Answer(context, token, FalconAbi.MIDDLEWARE_DISCONNECT, cause.getMessage());
        } else {
            context.report("A middleware threw an exception", cause);
            answer = new Answer(context, token, FalconAbi.MIDDLEWARE_DROP, null);
        }

        if (context.isServerThread()) {
            send(answer);
            return;
        }
        MemorySegment userData = Upcalls.register(answer);
        if (api().scheduleTask(context.handle(), SETTLE, userData, 0, 0) == 0) {
            Upcalls.release(userData, Answer.class);
        }
    }

    private static void settleLater(MemorySegment userData) {
        try {
            Answer answer = Upcalls.release(userData, Answer.class);
            if (answer != null) {
                send(answer);
            }
        } catch (Throwable ignored) {
        }
    }

    private static void send(Answer answer) {
        try (Arena arena = Arena.ofConfined()) {
            api().middlewareSettle(answer.context().handle(), answer.token(), answer.result(),
                    Interop.nullableText(arena, answer.reason()));
        }
    }

    private static NativeApi api() {
        return Interop.api();
    }

    private record Registration(PluginContext context, MiddlewareHandler handler) {
    }

    private record Answer(PluginContext context, long token, int result, String reason) {
    }
}
