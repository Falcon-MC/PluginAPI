package falcon.api.service;

import falcon.api.internal.FalconAbi;

import java.lang.foreign.MemorySegment;
import java.lang.foreign.SegmentAllocator;
import java.lang.foreign.ValueLayout;
import java.nio.charset.StandardCharsets;

/** FalconServiceValue, from and to what Java has. */
final class ServiceValues {
    static final long SIZE = FalconAbi.ServiceValue.LAYOUT.byteSize();
    private static final long TEXT_SIZE = FalconAbi.ServiceText.LAYOUT.byteSize();

    private ServiceValues() {
    }

    static MemorySegment write(SegmentAllocator memory, Object... values) {
        MemorySegment array = memory.allocate(SIZE * values.length, FalconAbi.ServiceValue.LAYOUT.byteAlignment());
        for (int index = 0; index < values.length; index++) {
            write(memory, array, index * SIZE, values[index]);
        }
        return array;
    }

    private static void write(SegmentAllocator memory, MemorySegment array, long at, Object value) {
        switch (value) {
            case null -> set(array, at, FalconAbi.SERVICE_VALUE_NULL, 0, 0, 0, MemorySegment.NULL);
            case Boolean flag -> set(array, at, FalconAbi.SERVICE_VALUE_BOOL, 0, flag ? 1 : 0, 0, MemorySegment.NULL);
            case Long number -> integer(array, at, number);
            case Integer number -> integer(array, at, number);
            case Short number -> integer(array, at, number);
            case Byte number -> integer(array, at, number);
            case Double number -> set(array, at, FalconAbi.SERVICE_VALUE_NUMBER, 0, 0, number, MemorySegment.NULL);
            case Float number -> set(array, at, FalconAbi.SERVICE_VALUE_NUMBER, 0, 0, number, MemorySegment.NULL);
            case String text -> {
                byte[] bytes = text.getBytes(StandardCharsets.UTF_8);
                list(array, at, FalconAbi.SERVICE_VALUE_TEXT, bytes.length, bytes(memory, bytes));
            }
            case byte[] bytes -> list(array, at, FalconAbi.SERVICE_VALUE_BYTES, bytes.length, bytes(memory, bytes));
            case int[] numbers -> list(array, at, FalconAbi.SERVICE_VALUE_INTS, numbers.length,
                    copy(memory, MemorySegment.ofArray(numbers)));
            case long[] numbers -> list(array, at, FalconAbi.SERVICE_VALUE_LONGS, numbers.length,
                    copy(memory, MemorySegment.ofArray(numbers)));
            case float[] numbers -> list(array, at, FalconAbi.SERVICE_VALUE_FLOATS, numbers.length,
                    copy(memory, MemorySegment.ofArray(numbers)));
            case double[] numbers -> list(array, at, FalconAbi.SERVICE_VALUE_DOUBLES, numbers.length,
                    copy(memory, MemorySegment.ofArray(numbers)));
            case String[] texts -> list(array, at, FalconAbi.SERVICE_VALUE_TEXTS, texts.length, texts(memory, texts));
            default -> throw new IllegalArgumentException("A service cannot take a " + value.getClass().getName());
        }
    }

    private static void integer(MemorySegment array, long at, long value) {
        set(array, at, FalconAbi.SERVICE_VALUE_INTEGER, 0, value, 0, MemorySegment.NULL);
    }

    private static void list(MemorySegment array, long at, int type, int count, MemorySegment data) {
        set(array, at, type, count, 0, 0, data);
    }

    private static void set(MemorySegment array, long at, int type, int count, long integer, double number,
                            MemorySegment data) {
        array.set(ValueLayout.JAVA_INT, at + FalconAbi.ServiceValue.TYPE, type);
        array.set(ValueLayout.JAVA_INT, at + FalconAbi.ServiceValue.COUNT, count);
        array.set(ValueLayout.JAVA_LONG, at + FalconAbi.ServiceValue.INTEGER, integer);
        array.set(ValueLayout.JAVA_DOUBLE, at + FalconAbi.ServiceValue.NUMBER, number);
        array.set(ValueLayout.ADDRESS, at + FalconAbi.ServiceValue.DATA, data);
    }

    private static MemorySegment bytes(SegmentAllocator memory, byte[] bytes) {
        return copy(memory, MemorySegment.ofArray(bytes));
    }

    private static MemorySegment copy(SegmentAllocator memory, MemorySegment source) {
        return memory.allocate(source.byteSize(), 8).copyFrom(source);
    }

    private static MemorySegment texts(SegmentAllocator memory, String[] texts) {
        MemorySegment array = memory.allocate(TEXT_SIZE * texts.length, FalconAbi.ServiceText.LAYOUT.byteAlignment());
        for (int index = 0; index < texts.length; index++) {
            byte[] bytes = texts[index].getBytes(StandardCharsets.UTF_8);
            array.set(ValueLayout.ADDRESS, index * TEXT_SIZE + FalconAbi.ServiceText.DATA, bytes(memory, bytes));
            array.set(ValueLayout.JAVA_INT, index * TEXT_SIZE + FalconAbi.ServiceText.SIZE, bytes.length);
        }
        return array;
    }

    static int type(MemorySegment array, long at) {
        return array.get(ValueLayout.JAVA_INT, at + FalconAbi.ServiceValue.TYPE);
    }

    static long integer(MemorySegment array, long at) {
        return array.get(ValueLayout.JAVA_LONG, at + FalconAbi.ServiceValue.INTEGER);
    }

    static double number(MemorySegment array, long at) {
        return array.get(ValueLayout.JAVA_DOUBLE, at + FalconAbi.ServiceValue.NUMBER);
    }

    static long count(MemorySegment array, long at) {
        return Integer.toUnsignedLong(array.get(ValueLayout.JAVA_INT, at + FalconAbi.ServiceValue.COUNT));
    }

    static MemorySegment data(MemorySegment array, long at) {
        return array.get(ValueLayout.ADDRESS, at + FalconAbi.ServiceValue.DATA);
    }

    /** Null when the value has another type, or does not fit. */
    @SuppressWarnings("unchecked")
    static <T> T read(MemorySegment array, long at, Class<T> wanted) {
        int type = type(array, at);
        Object value;
        if (wanted == Boolean.class) {
            value = type == FalconAbi.SERVICE_VALUE_BOOL ? integer(array, at) != 0 : null;
        } else if (wanted == Long.class) {
            value = type == FalconAbi.SERVICE_VALUE_INTEGER ? integer(array, at) : null;
        } else if (wanted == Integer.class) {
            value = fits(array, at, Integer.MIN_VALUE, Integer.MAX_VALUE) ? (int) integer(array, at) : null;
        } else if (wanted == Short.class) {
            value = fits(array, at, Short.MIN_VALUE, Short.MAX_VALUE) ? (short) integer(array, at) : null;
        } else if (wanted == Byte.class) {
            value = fits(array, at, Byte.MIN_VALUE, Byte.MAX_VALUE) ? (byte) integer(array, at) : null;
        } else if (wanted == Double.class) {
            value = isNumber(type) ? asDouble(array, at) : null;
        } else if (wanted == Float.class) {
            value = isNumber(type) ? (float) asDouble(array, at) : null;
        } else if (wanted == String.class) {
            value = type == FalconAbi.SERVICE_VALUE_TEXT ? text(data(array, at), count(array, at)) : null;
        } else if (wanted == byte[].class) {
            value = type == FalconAbi.SERVICE_VALUE_BYTES
                    ? elements(array, at, Byte.BYTES).toArray(ValueLayout.JAVA_BYTE) : null;
        } else if (wanted == int[].class) {
            value = type == FalconAbi.SERVICE_VALUE_INTS
                    ? elements(array, at, Integer.BYTES).toArray(ValueLayout.JAVA_INT) : null;
        } else if (wanted == long[].class) {
            value = type == FalconAbi.SERVICE_VALUE_LONGS
                    ? elements(array, at, Long.BYTES).toArray(ValueLayout.JAVA_LONG) : null;
        } else if (wanted == float[].class) {
            value = type == FalconAbi.SERVICE_VALUE_FLOATS
                    ? elements(array, at, Float.BYTES).toArray(ValueLayout.JAVA_FLOAT) : null;
        } else if (wanted == double[].class) {
            value = type == FalconAbi.SERVICE_VALUE_DOUBLES
                    ? elements(array, at, Double.BYTES).toArray(ValueLayout.JAVA_DOUBLE) : null;
        } else if (wanted == String[].class) {
            value = type == FalconAbi.SERVICE_VALUE_TEXTS ? texts(array, at) : null;
        } else {
            throw new IllegalArgumentException("A service value is never a " + wanted.getName());
        }
        return (T) value;
    }

    static boolean isNumber(int type) {
        return type == FalconAbi.SERVICE_VALUE_NUMBER || type == FalconAbi.SERVICE_VALUE_INTEGER;
    }

    static double asDouble(MemorySegment array, long at) {
        return type(array, at) == FalconAbi.SERVICE_VALUE_NUMBER ? number(array, at) : integer(array, at);
    }

    private static boolean fits(MemorySegment array, long at, long minimum, long maximum) {
        long value = integer(array, at);
        return type(array, at) == FalconAbi.SERVICE_VALUE_INTEGER && value >= minimum && value <= maximum;
    }

    private static MemorySegment elements(MemorySegment array, long at, long size) {
        return data(array, at).reinterpret(count(array, at) * size);
    }

    private static String text(MemorySegment data, long size) {
        return new String(data.reinterpret(size).toArray(ValueLayout.JAVA_BYTE), StandardCharsets.UTF_8);
    }

    private static String[] texts(MemorySegment array, long at) {
        MemorySegment entries = elements(array, at, TEXT_SIZE);
        String[] texts = new String[(int) count(array, at)];
        for (int index = 0; index < texts.length; index++) {
            texts[index] = text(entries.get(ValueLayout.ADDRESS, index * TEXT_SIZE + FalconAbi.ServiceText.DATA),
                    Integer.toUnsignedLong(
                            entries.get(ValueLayout.JAVA_INT, index * TEXT_SIZE + FalconAbi.ServiceText.SIZE)));
        }
        return texts;
    }
}
