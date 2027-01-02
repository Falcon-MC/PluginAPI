package falcon.api.service;

import java.lang.foreign.Arena;
import java.lang.foreign.MemorySegment;
import java.lang.foreign.SegmentAllocator;

/**
 * The native memory of one call, on the server thread: a stack shared by nested calls, since an Arena for each of them
 * costs more than the call. What does not fit gets an Arena. The memory is not zeroed.
 */
final class CallMemory implements SegmentAllocator, AutoCloseable {
    private static final MemorySegment STACK = Arena.global().allocate(1 << 16, 16);
    private static long sTop;

    private final long mStart = sTop;
    private Arena mOverflow;

    @Override
    public MemorySegment allocate(long size, long alignment) {
        long start = (sTop + alignment - 1) & -alignment;
        if (alignment <= 16 && size <= STACK.byteSize() - start) {
            sTop = start + size;
            return STACK.asSlice(start, size);
        }
        if (mOverflow == null) {
            mOverflow = Arena.ofConfined();
        }
        return mOverflow.allocate(size, alignment);
    }

    @Override
    public void close() {
        sTop = mStart;
        if (mOverflow != null) {
            mOverflow.close();
        }
    }
}
