package falcon.api.event;

import falcon.api.internal.PluginContext;

import java.lang.foreign.MemorySegment;

/** A newer Falcon release was found. Not cancellable. */
public final class UpdateNotifyEvent extends Event {
    UpdateNotifyEvent(PluginContext context, MemorySegment handle) {
        super(context, handle);
    }

    /** The release name. */
    public String release() {
        return eventData();
    }
}
