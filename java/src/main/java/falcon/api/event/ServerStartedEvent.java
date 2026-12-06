package falcon.api.event;

import falcon.api.internal.PluginContext;

import java.lang.foreign.MemorySegment;

/** The server listens and the startup worlds and scripts are loaded. */
public final class ServerStartedEvent extends Event {
    ServerStartedEvent(PluginContext context, MemorySegment handle) {
        super(context, handle);
    }
}
