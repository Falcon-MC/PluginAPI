package falcon.api.event;

import falcon.api.internal.PluginContext;

import java.lang.foreign.MemorySegment;

/** The server is stopping, before plugins are disabled. */
public final class ServerStoppingEvent extends Event {
    ServerStoppingEvent(PluginContext context, MemorySegment handle) {
        super(context, handle);
    }
}
