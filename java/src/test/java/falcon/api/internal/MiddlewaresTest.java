package falcon.api.internal;

import falcon.api.event.EventPriority;
import falcon.api.middleware.Middleware;
import falcon.api.middleware.MiddlewareHandler;
import falcon.api.middleware.MiddlewareRefusal;
import falcon.api.middleware.Middlewares;

import java.lang.foreign.Arena;
import java.lang.foreign.Linker;
import java.lang.foreign.MemorySegment;
import java.lang.foreign.ValueLayout;
import java.lang.invoke.MethodHandle;
import java.lang.invoke.MethodHandles;
import java.util.concurrent.CompletableFuture;

public final class MiddlewaresTest {
    private static final MethodHandles.Lookup LOOKUP = MethodHandles.lookup();
    private static final MethodHandle RUN = Linker.nativeLinker().downcallHandle(FalconAbi.MIDDLEWARE_HANDLER);
    private static final MethodHandle RELEASE = Linker.nativeLinker().downcallHandle(FalconAbi.MIDDLEWARE_RELEASE);
    private static final MethodHandle TASK = Linker.nativeLinker().downcallHandle(FalconAbi.TASK);

    private static MemorySegment handler;
    private static MemorySegment release;
    private static MemorySegment userData;
    private static String described = "";
    private static String answers = "";
    private static boolean refuse;
    private static volatile MemorySegment task;
    private static volatile MemorySegment taskData;

    private MiddlewaresTest() {
    }

    /** The table is bound once per process: these entries go in the one of EventCallbacksTest. */
    static void fill(MemorySegment table) {
        table.set(ValueLayout.ADDRESS, FalconAbi.ServerApi.REGISTER_MIDDLEWARE,
                Upcalls.stub(LOOKUP, "register", FalconAbi.ServerApi.REGISTER_MIDDLEWARE_FUNCTION));
        table.set(ValueLayout.ADDRESS, FalconAbi.ServerApi.MIDDLEWARE_SETTLE,
                Upcalls.stub(LOOKUP, "settle", FalconAbi.ServerApi.MIDDLEWARE_SETTLE_FUNCTION));
        table.set(ValueLayout.ADDRESS, FalconAbi.ServerApi.SCHEDULE_TASK,
                Upcalls.stub(LOOKUP, "schedule", FalconAbi.ServerApi.SCHEDULE_TASK_FUNCTION));
        table.set(ValueLayout.ADDRESS, FalconAbi.ServerApi.PLAYER_ENTITY,
                Upcalls.stub(LOOKUP, "playerEntity", FalconAbi.ServerApi.PLAYER_ENTITY_FUNCTION));
        table.set(ValueLayout.ADDRESS, FalconAbi.ServerApi.ENTITY_RUNTIME_ID,
                Upcalls.stub(LOOKUP, "runtimeId", FalconAbi.ServerApi.ENTITY_RUNTIME_ID_FUNCTION));
    }

    static void run() throws Throwable {
        answersReachTheServer(new Middlewares(new PluginContext(MemorySegment.ofAddress(1), "middlewares-test")));
    }

    private static void answersReachTheServer(Middlewares middlewares) throws Throwable {
        require(middlewares.add(Middleware.onPackets("chat", context -> {
            require(context.playerId() == 42 && context.packetId() == 77 && new String(context.data()).equals("hello"),
                    "the context is wrong");
            return null;
        }, 9, 77).priority(EventPriority.HIGH).once().during(true, true)) == 7, "the middleware was refused");
        require(described.equals("chat 2 [9, 77] 3 1 3"), "wrong descriptor " + described);
        run(1);
        require(answers.equals("1:0:;"), "null did not let the packet go on: " + answers);

        check(middlewares, context -> CompletableFuture.completedFuture(null), "2:0:;");
        check(middlewares, context -> {
            throw new MiddlewareRefusal("no");
        }, "2:2:no;");
        check(middlewares, context -> CompletableFuture.failedFuture(new MiddlewareRefusal("later")), "2:2:later;");
        check(middlewares, context -> CompletableFuture.supplyAsync(() -> {
            throw new IllegalStateException("broken");
        }, Runnable::run), "2:1:;");

        CompletableFuture<Void> loading = new CompletableFuture<>();
        check(middlewares, context -> loading, "");
        Thread worker = new Thread(() -> loading.complete(null));
        worker.start();
        worker.join();
        require(answers.isEmpty() && task != null, "another thread called the server");
        TASK.invokeExact(task, taskData);
        require(answers.equals("2:0:;"), "the answer of another thread was lost");

        MemorySegment kept = userData;
        require(Upcalls.target(kept, Object.class) != null, "the handler was dropped early");
        RELEASE.invokeExact(release, kept);
        require(Upcalls.target(kept, Object.class) == null, "the handler leaks");

        refuse = true;
        require(middlewares.add(Middleware.beforeLogin("late", context -> null)) == 0
                && Upcalls.target(userData, Object.class) == null, "a refused middleware leaks");
    }

    private static void check(Middlewares middlewares, MiddlewareHandler tested, String expected) throws Throwable {
        answers = "";
        middlewares.add(Middleware.beforeSpawn("test", tested));
        run(2);
        require(answers.equals(expected), "expected " + expected + ", got " + answers);
    }

    private static void run(long token) throws Throwable {
        try (Arena arena = Arena.ofConfined()) {
            MemorySegment call = arena.allocate(FalconAbi.MiddlewareCall.LAYOUT);
            call.set(ValueLayout.JAVA_LONG, FalconAbi.MiddlewareCall.TOKEN, token);
            call.set(ValueLayout.JAVA_INT, FalconAbi.MiddlewareCall.STEP, FalconAbi.MIDDLEWARE_PACKET);
            call.set(ValueLayout.JAVA_INT, FalconAbi.MiddlewareCall.PACKET_ID, 77);
            call.set(ValueLayout.ADDRESS, FalconAbi.MiddlewareCall.DATA, arena.allocateFrom("hello"));
            call.set(ValueLayout.JAVA_INT, FalconAbi.MiddlewareCall.SIZE, 5);
            RUN.invokeExact(handler, call, userData);
        }
    }

    private static long register(MemorySegment plugin, MemorySegment descriptor) {
        MemorySegment given = descriptor.reinterpret(FalconAbi.MiddlewareDescriptor.LAYOUT.byteSize());
        handler = given.get(ValueLayout.ADDRESS, FalconAbi.MiddlewareDescriptor.HANDLER);
        release = given.get(ValueLayout.ADDRESS, FalconAbi.MiddlewareDescriptor.RELEASE);
        userData = given.get(ValueLayout.ADDRESS, FalconAbi.MiddlewareDescriptor.USER_DATA);
        int count = given.get(ValueLayout.JAVA_INT, FalconAbi.MiddlewareDescriptor.PACKET_COUNT);
        int[] packets = given.get(ValueLayout.ADDRESS, FalconAbi.MiddlewareDescriptor.PACKETS)
                .reinterpret((long) count * Integer.BYTES).toArray(ValueLayout.JAVA_INT);
        described = Interop.string(given.get(ValueLayout.ADDRESS, FalconAbi.MiddlewareDescriptor.NAME)) + " "
                + given.get(ValueLayout.JAVA_INT, FalconAbi.MiddlewareDescriptor.STEP) + " "
                + java.util.Arrays.toString(packets) + " "
                + given.get(ValueLayout.JAVA_INT, FalconAbi.MiddlewareDescriptor.PRIORITY) + " "
                + given.get(ValueLayout.JAVA_INT, FalconAbi.MiddlewareDescriptor.ONCE) + " "
                + given.get(ValueLayout.JAVA_INT, FalconAbi.MiddlewareDescriptor.STATES);
        return refuse ? 0 : 7;
    }

    private static int settle(MemorySegment plugin, long token, int result, MemorySegment reason) {
        answers += token + ":" + result + ":" + (Interop.isNull(reason) ? "" : Interop.string(reason)) + ";";
        return 1;
    }

    private static long schedule(MemorySegment plugin, MemorySegment scheduled, MemorySegment data, long delay,
                                 long period) {
        taskData = data;
        task = scheduled;
        return 1;
    }

    private static MemorySegment playerEntity(MemorySegment player) {
        return MemorySegment.ofAddress(2);
    }

    private static long runtimeId(MemorySegment entity) {
        return 42;
    }

    private static void require(boolean condition, String message) {
        if (!condition) {
            throw new AssertionError(message);
        }
    }
}
