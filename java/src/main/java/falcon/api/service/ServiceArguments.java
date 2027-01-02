package falcon.api.service;

import falcon.api.internal.FalconAbi;

import java.lang.foreign.Arena;
import java.lang.foreign.MemorySegment;
import java.util.Optional;
import java.util.OptionalDouble;
import java.util.OptionalLong;

/** What a caller passed to a service of provideValues. Readable during the handler only, on its thread. */
public final class ServiceArguments {
    private final int mCount;
    private MemorySegment mValues;
    private Arena mObjects;

    ServiceArguments(MemorySegment values, int count) {
        mValues = values.reinterpret(count * ServiceValues.SIZE);
        mCount = count;
    }

    public int size() {
        return mCount;
    }

    /**
     * Empty without that argument, for another type, and for an integer that type cannot hold. The types: Boolean,
     * Byte to Long, Float, Double, String, byte[], int[], long[], float[], double[] and String[].
     */
    public <T> Optional<T> get(int index, Class<T> type) {
        return has(index) ? Optional.ofNullable(ServiceValues.read(mValues, index * ServiceValues.SIZE, type))
                : Optional.empty();
    }

    /** get(index, Long.class) without an object for the number. */
    public OptionalLong integer(int index) {
        long at = index * ServiceValues.SIZE;
        return has(index) && ServiceValues.type(mValues, at) == FalconAbi.SERVICE_VALUE_INTEGER
                ? OptionalLong.of(ServiceValues.integer(mValues, at)) : OptionalLong.empty();
    }

    /** get(index, Double.class) without an object for the number. */
    public OptionalDouble number(int index) {
        long at = index * ServiceValues.SIZE;
        return has(index) && ServiceValues.isNumber(ServiceValues.type(mValues, at))
                ? OptionalDouble.of(ServiceValues.asDouble(mValues, at)) : OptionalDouble.empty();
    }

    /**
     * The memory of a C++ object, to read at the offsets its compiler gave the fields: Java knows its size, not its
     * type. Only a struct of plain numbers has a layout to rely on. Read only unless the caller passed it with std::ref,
     * and closed when the handler returns.
     */
    public Optional<MemorySegment> object(int index) {
        if (!has(index)) {
            return Optional.empty();
        }
        long at = index * ServiceValues.SIZE;
        int type = ServiceValues.type(mValues, at);
        if (type != FalconAbi.SERVICE_VALUE_OBJECT && type != FalconAbi.SERVICE_VALUE_MUTABLE_OBJECT) {
            return Optional.empty();
        }
        if (mObjects == null) {
            mObjects = Arena.ofConfined();
        }
        MemorySegment object = ServiceValues.data(mValues, at)
                .reinterpret(ServiceValues.count(mValues, at), mObjects, null);
        return Optional.of(type == FalconAbi.SERVICE_VALUE_OBJECT ? object.asReadOnly() : object);
    }

    private boolean has(int index) {
        if (mValues == null) {
            throw new IllegalStateException("The arguments of a service are gone once its handler returned");
        }
        return index >= 0 && index < mCount;
    }

    void close() {
        mValues = null;
        if (mObjects != null) {
            mObjects.close();
        }
    }
}
