package falcon.api.event;

import falcon.api.internal.PluginContext;

import java.lang.foreign.MemorySegment;

/** A client asks to log in, before any player exists. */
public final class PlayerLoginAttemptEvent extends Event {
    PlayerLoginAttemptEvent(PluginContext context, MemorySegment handle) {
        super(context, handle);
    }

    public String kickReason() {
        return eventMessage();
    }

    public void setKickReason(String text) {
        eventSetMessage(text);
    }

    public boolean requiresAuthentication() {
        return eventState() || eventAmount() != 0.0;
    }

    /** Requires Xbox authentication for this login; a plugin can require it, never waive it. */
    public void requireAuthentication() {
        eventSetAmount(1.0);
    }

    /** The client port. */
    public int port() {
        return (int) eventPreviousAmount();
    }

    /** The client data the login carried, read only. */
    public byte[] clientData() {
        return eventPacketData();
    }

    /** JSON [name, identity, xuid, language, address, skin id, skin image], every field base64. */
    public String identity() {
        return eventData();
    }
}
