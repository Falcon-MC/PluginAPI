package falcon.api.internal;

import falcon.api.Plugin;
import falcon.api.event.Events;
import falcon.api.event.ServerTickEvent;
import falcon.api.service.ProxyLogin;
import falcon.api.service.ProxyPlayer;
import falcon.api.service.Services;
import falcon.api.world.WorldGenerator;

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
    private static MemorySegment generatorHandler;
    private static MemorySegment generatorData;
    private static String palette = "";
    private static String created = "";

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
            table.set(ValueLayout.ADDRESS, FalconAbi.ServerApi.REGISTER_GENERATOR,
                    Upcalls.stub(LOOKUP, "registerGenerator", FalconAbi.ServerApi.REGISTER_GENERATOR_FUNCTION));
            table.set(ValueLayout.ADDRESS, FalconAbi.ServerApi.SERVER_CREATE_WORLD,
                    Upcalls.stub(LOOKUP, "createWorld", FalconAbi.ServerApi.SERVER_CREATE_WORLD_FUNCTION));
            MiddlewaresTest.fill(table);
            ServiceValuesTest.fill(table);
            ConfigFilesTest.fill(table);
            Interop.bind(table);
            runCases();
            failedActivationReleasesCallbacks(arena, table);
            generatorsFillChunks();
            MiddlewaresTest.run();
            ServiceValuesTest.run();
            ConfigFilesTest.run();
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
            WorldGenerator generator = new WorldGenerator("test:terrain");
            int stone = generator.block("minecraft:stone");
            int log = generator.block("minecraft:oak_log", "{\"pillar_axis\":\"x\"}");
            generator.biome("minecraft:plains");
            int desert = generator.biome("minecraft:desert");
            generator.onGenerate(chunk -> {
                if (chunk.seed() == 13) {
                    chunk.setBlock(chunk.minX() + 16, 0, chunk.minZ(), stone);
                }
                chunk.fill(chunk.minX() + 2, chunk.minY(), chunk.minY() + 3, chunk.minZ() + 1, stone);
                chunk.setBlock(chunk.minX() + 15, chunk.maxY(), chunk.minZ() + 15, log);
                chunk.setBiome(chunk.minX() + 1, chunk.minZ(), desert);
            });
            require(server().registerGenerator(generator), "the generator was refused");
            require(server().createWorld("sky", "test:terrain", null) && created.equals("sky//test:terrain"),
                    "createWorld lost a value");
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

    /** Off the server thread, as the server's chunk threads do. */
    private static void generatorsFillChunks() throws Throwable {
        require(palette.equals("minecraft:stone;minecraft:oak_log{\"pillar_axis\":\"x\"};"),
                "wrong palette " + palette);
        MethodHandle generate = Linker.nativeLinker().downcallHandle(FalconAbi.CHUNK_HANDLER);
        try (Arena arena = Arena.ofShared()) {
            MemorySegment request = arena.allocate(FalconAbi.ChunkRequest.LAYOUT);
            request.set(ValueLayout.JAVA_LONG, FalconAbi.ChunkRequest.SEED, 12);
            request.set(ValueLayout.JAVA_INT, FalconAbi.ChunkRequest.CHUNK_X, -2);
            request.set(ValueLayout.JAVA_INT, FalconAbi.ChunkRequest.CHUNK_Z, 3);
            request.set(ValueLayout.JAVA_INT, FalconAbi.ChunkRequest.MIN_Y, -64);
            request.set(ValueLayout.JAVA_INT, FalconAbi.ChunkRequest.HEIGHT, 384);
            MemorySegment blocks = arena.allocate(ValueLayout.JAVA_SHORT, 256 * 384);
            MemorySegment biomes = arena.allocate(256);
            Throwable[] failure = {null};
            Thread worker = new Thread(() -> {
                try {
                    require((int) generate.invokeExact(generatorHandler, request, blocks, biomes, generatorData) == 1,
                            "a good chunk was given up");
                    request.set(ValueLayout.JAVA_LONG, FalconAbi.ChunkRequest.SEED, 13);
                    require((int) generate.invokeExact(generatorHandler, request, blocks, biomes, generatorData) == 0,
                            "a generator wrote outside its chunk");
                } catch (Throwable throwable) {
                    failure[0] = throwable;
                }
            });
            worker.start();
            worker.join();
            if (failure[0] != null) {
                throw failure[0];
            }
            long column = (2 * 16 + 1) * 384;
            require(blocks.getAtIndex(ValueLayout.JAVA_SHORT, column) == 1
                    && blocks.getAtIndex(ValueLayout.JAVA_SHORT, column + 3) == 1
                    && blocks.getAtIndex(ValueLayout.JAVA_SHORT, column + 4) == 0
                    && blocks.getAtIndex(ValueLayout.JAVA_SHORT, 256 * 384 - 1) == 2
                    && biomes.get(ValueLayout.JAVA_BYTE, 16) == 1 && biomes.get(ValueLayout.JAVA_BYTE, 1) == 0,
                    "blocks or biomes went astray");
        }
    }

    private static int registerGenerator(MemorySegment plugin, MemorySegment descriptor) {
        MemorySegment given = descriptor.reinterpret(FalconAbi.GeneratorDescriptor.LAYOUT.byteSize());
        generatorHandler = given.get(ValueLayout.ADDRESS, FalconAbi.GeneratorDescriptor.HANDLER);
        generatorData = given.get(ValueLayout.ADDRESS, FalconAbi.GeneratorDescriptor.USER_DATA);
        long size = FalconAbi.GeneratorBlock.LAYOUT.byteSize();
        int count = given.get(ValueLayout.JAVA_INT, FalconAbi.GeneratorDescriptor.BLOCK_COUNT);
        MemorySegment blocks = given.get(ValueLayout.ADDRESS, FalconAbi.GeneratorDescriptor.BLOCKS)
                .reinterpret(count * size);
        for (int index = 0; index < count; index++) {
            palette += Interop.string(blocks.get(ValueLayout.ADDRESS, index * size + FalconAbi.GeneratorBlock.NAME))
                       + Interop.string(blocks.get(ValueLayout.ADDRESS,
                               index * size + FalconAbi.GeneratorBlock.STATES_JSON)) + ";";
        }
        return 1;
    }

    private static int createWorld(MemorySegment name, MemorySegment seed, MemorySegment generator) {
        created = Interop.string(name) + "/" + Interop.string(seed) + "/" + Interop.string(generator);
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
