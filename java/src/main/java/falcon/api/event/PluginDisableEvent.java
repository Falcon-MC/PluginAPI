package falcon.api.event;

import falcon.api.internal.Interop;
import falcon.api.internal.PluginContext;

import java.lang.foreign.MemorySegment;

/** Another plugin was disabled. */
public final class PluginDisableEvent extends Event {
    PluginDisableEvent(PluginContext context, MemorySegment handle) {
        super(context, handle);
    }

    public String pluginName() {
        return eventCause();
    }

    public String pluginVersion() {
        return Interop.string(api().eventData(mHandle));
    }
}
