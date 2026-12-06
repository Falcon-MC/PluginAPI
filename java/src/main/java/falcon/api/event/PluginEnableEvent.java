package falcon.api.event;

import falcon.api.internal.Interop;
import falcon.api.internal.PluginContext;

import java.lang.foreign.MemorySegment;

/** Another plugin was enabled. */
public final class PluginEnableEvent extends Event {
    PluginEnableEvent(PluginContext context, MemorySegment handle) {
        super(context, handle);
    }

    public String pluginName() {
        return eventCause();
    }

    public String pluginVersion() {
        return Interop.string(api().eventData(mHandle));
    }
}
