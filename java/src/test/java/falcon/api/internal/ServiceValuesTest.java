package falcon.api.internal;

import falcon.api.service.ServiceArguments;
import falcon.api.service.Services;

import java.lang.foreign.Arena;
import java.lang.foreign.Linker;
import java.lang.foreign.MemorySegment;
import java.lang.foreign.ValueLayout;
import java.lang.invoke.MethodHandle;
import java.lang.invoke.MethodHandles;
import java.util.Arrays;
import java.util.HashMap;
import java.util.Map;
import java.util.Optional;

public final class ServiceValuesTest {
    private static final MethodHandles.Lookup LOOKUP = MethodHandles.lookup();
    private static final MethodHandle RUN = Linker.nativeLinker().downcallHandle(FalconAbi.SERVICE_VALUE_HANDLER);
    private static final Map<String, Provider> PROVIDERS = new HashMap<>();
    private static ServiceArguments kept;
    private static MemorySegment keptObject;

    private ServiceValuesTest() {
    }

    private record Provider(MemorySegment handler, MemorySegment userData) {
    }

    /** The table is bound once per process: these entries go in the one of EventCallbacksTest. */
    static void fill(MemorySegment table) {
        table.set(ValueLayout.ADDRESS, FalconAbi.ServerApi.REGISTER_SERVICE_VALUES,
                Upcalls.stub(LOOKUP, "register", FalconAbi.ServerApi.REGISTER_SERVICE_VALUES_FUNCTION));
        table.set(ValueLayout.ADDRESS, FalconAbi.ServerApi.CALL_SERVICE_VALUES,
                Upcalls.stub(LOOKUP, "call", FalconAbi.ServerApi.CALL_SERVICE_VALUES_FUNCTION));
    }

    static void run() throws Throwable {
        Services services = new Services(new PluginContext(MemorySegment.ofAddress(1), "service-values-test"));
        plainValues(services);
        arrays(services);
        nestedCalls(services);
        objects(services);
    }

    private static void plainValues(Services services) {
        require(services.provideValues("pay", arguments -> arguments.size() == 4
                && arguments.get(0, String.class).equals(Optional.of("Stève\0")) && arguments.integer(1).orElse(0) == 50
                && arguments.number(2).orElse(0) == 1.5 && arguments.get(3, Boolean.class).orElse(false)
                && arguments.get(4, String.class).isEmpty() && arguments.integer(-1).isEmpty()), "refused");
        require(services.call("pay", Boolean.class, "Stève\0", 50, 1.5f, true).equals(Optional.of(true)),
                "the plain values were misread");
        require(services.call("pay", Integer.class).isEmpty() && services.call("nobody", Boolean.class).isEmpty(),
                "the absence of an answer");

        services.provideValues("echo", arguments -> arguments.get(0, Long.class).orElse(null));
        require(services.call("echo", Long.class, Long.MIN_VALUE).equals(Optional.of(Long.MIN_VALUE)), "a long");
        require(services.call("echo", Byte.class, 200).isEmpty()
                && services.call("echo", Short.class, 200).equals(Optional.of((short) 200)), "an integer that fits not");
        require(services.call("echo", Double.class, 3).equals(Optional.of(3.0))
                && services.call("echo", Long.class, 3.0).isEmpty()
                && services.call("echo", Long.class, (Object) null).isEmpty(), "a value of another type");
        fails(() -> services.call("echo", Long.class, new Object()), "an argument without a type was taken");
        fails(() -> services.call("echo", Object.class, 1), "an answer without a type was read");
        require(services.call("echo", Long.class, 1).equals(Optional.of(1L)), "a failed call broke the next one");
    }

    private static void arrays(Services services) {
        services.provideValues("join", arguments -> {
            String[] names = arguments.get(0, String[].class).orElseThrow();
            return String.join("|", names) + Arrays.toString(arguments.get(1, byte[].class).orElseThrow())
                    + Arrays.toString(arguments.get(2, int[].class).orElseThrow())
                    + Arrays.toString(arguments.get(3, long[].class).orElseThrow())
                    + Arrays.toString(arguments.get(4, float[].class).orElseThrow())
                    + Arrays.toString(arguments.get(5, double[].class).orElseThrow());
        });
        require(services.call("join", String.class, new String[]{"a", "", "é"}, new byte[]{1}, new int[]{2, 3},
                new long[]{4}, new float[]{0.5f}, new double[0]).equals(Optional.of("a||é[1][2, 3][4][0.5][]")),
                "the arrays were misread");

        // more than the shared stack holds
        services.provideValues("numbers", arguments -> arguments.get(0, int[].class).orElseThrow());
        int[] many = new int[100_000];
        Arrays.setAll(many, index -> index);
        require(Arrays.equals(services.call("numbers", int[].class, (Object) many).orElseThrow(), many),
                "a large array was cut");
    }

    private static void nestedCalls(Services services) {
        services.provideValues("countdown", arguments -> {
            long left = arguments.integer(0).orElseThrow();
            String rest = left == 0 ? "" : services.call("countdown", String.class, left - 1, "padding").orElseThrow();
            return arguments.integer(0).orElseThrow() + rest;
        });
        require(services.call("countdown", String.class, 5).equals(Optional.of("543210")),
                "a nested call changed the arguments of the outer one");
    }

    private static void objects(Services services) throws Throwable {
        services.provideValues("position", arguments -> {
            kept = arguments;
            keptObject = arguments.object(0).orElseThrow();
            MemorySegment changed = arguments.object(1).orElseThrow();
            require(keptObject.byteSize() == 16 && keptObject.isReadOnly() && arguments.object(2).isEmpty(),
                    "the object has no bounds");
            changed.set(ValueLayout.JAVA_DOUBLE, 8, keptObject.get(ValueLayout.JAVA_DOUBLE, 8) + 1);
            return null;
        });
        try (Arena arena = Arena.ofConfined()) {
            MemorySegment position = arena.allocateFrom(ValueLayout.JAVA_DOUBLE, 1.5, 64);
            long size = FalconAbi.ServiceValue.LAYOUT.byteSize();
            MemorySegment values = arena.allocate(FalconAbi.ServiceValue.LAYOUT, 3);
            for (int index = 0; index < 2; index++) {
                values.set(ValueLayout.JAVA_INT, index * size + FalconAbi.ServiceValue.TYPE,
                        index == 0 ? FalconAbi.SERVICE_VALUE_OBJECT : FalconAbi.SERVICE_VALUE_MUTABLE_OBJECT);
                values.set(ValueLayout.JAVA_INT, index * size + FalconAbi.ServiceValue.COUNT, 16);
                values.set(ValueLayout.ADDRESS, index * size + FalconAbi.ServiceValue.DATA, position);
            }
            Provider provider = PROVIDERS.get("position");
            MemorySegment ignore = Upcalls.stub(LOOKUP, "ignore", FalconAbi.SERVICE_REPLY);
            RUN.invokeExact(provider.handler(), values, 3, ignore, MemorySegment.NULL, provider.userData());
            require(position.get(ValueLayout.JAVA_DOUBLE, 8) == 65, "the object was not changed");
        }
        fails(() -> kept.integer(0), "the arguments outlived the call");
        fails(() -> keptObject.get(ValueLayout.JAVA_DOUBLE, 0), "the object outlived the call");
    }

    private static int register(MemorySegment plugin, MemorySegment name, MemorySegment handler,
                                MemorySegment userData) {
        PROVIDERS.put(Interop.string(name), new Provider(handler, userData));
        return 1;
    }

    private static int call(MemorySegment name, MemorySegment values, int count, MemorySegment reply,
                            MemorySegment replyData) {
        Provider provider = PROVIDERS.get(Interop.string(name));
        if (provider == null) {
            return 0;
        }
        try {
            RUN.invokeExact(provider.handler(), values, count, reply, replyData, provider.userData());
        } catch (Throwable throwable) {
            throw new AssertionError(throwable);
        }
        return 1;
    }

    private static void ignore(MemorySegment value, MemorySegment replyData) {
    }

    private static void fails(Runnable action, String message) {
        try {
            action.run();
        } catch (IllegalArgumentException | IllegalStateException expected) {
            return;
        }
        throw new AssertionError(message);
    }

    private static void require(boolean condition, String message) {
        if (!condition) {
            throw new AssertionError(message);
        }
    }
}
