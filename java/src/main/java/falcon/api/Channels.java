package falcon.api;

import falcon.api.internal.Interop;
import falcon.api.internal.PluginContext;

import java.lang.foreign.Arena;
import java.util.ArrayList;
import java.util.List;

/**
 * Named audiences, such as a faction or the staff: a message sent to a channel reaches the players that hold its
 * permission and the ones added to it. {@link Player#setChatChannel} makes a player chat in one.
 */
public final class Channels {
    private final PluginContext mContext;

    Channels(PluginContext context) {
        mContext = context;
    }

    public boolean add(String name, String permission) {
        return add(name, permission, "");
    }

    /**
     * An empty permission leaves only the players added; one nobody registered belongs to the operators. The prefix goes
     * before the names in the channel's chat. False for an empty name or one already taken.
     */
    public boolean add(String name, String permission, String prefix) {
        try (Arena arena = Arena.ofConfined()) {
            return Interop.api().registerChannel(mContext.handle(), Interop.text(arena, name),
                    Interop.text(arena, permission), Interop.text(arena, prefix)) != 0;
        }
    }

    /** Only a channel of this plugin; the ones left go when it is disabled. */
    public boolean remove(String name) {
        try (Arena arena = Arena.ofConfined()) {
            return Interop.api().unregisterChannel(mContext.handle(), Interop.text(arena, name)) != 0;
        }
    }

    /** The channels of every plugin. */
    public List<String> names() {
        int count = Interop.api().channelCount();
        List<String> names = new ArrayList<>(count);
        for (int index = 0; index < count; index++) {
            names.add(Interop.string(Interop.api().channelName(index)));
        }
        return names;
    }

    /** Until the player leaves the server; false for an unknown channel. */
    public boolean addPlayer(String channel, Player player) {
        try (Arena arena = Arena.ofConfined()) {
            return Interop.api().channelAddPlayer(Interop.text(arena, channel), player.handle()) != 0;
        }
    }

    /** Takes {@link #addPlayer} back: the permission still opens the channel. */
    public boolean removePlayer(String channel, Player player) {
        try (Arena arena = Arena.ofConfined()) {
            return Interop.api().channelRemovePlayer(Interop.text(arena, channel), player.handle()) != 0;
        }
    }

    public boolean hasPlayer(String channel, Player player) {
        try (Arena arena = Arena.ofConfined()) {
            return Interop.api().channelHasPlayer(Interop.text(arena, channel), player.handle()) != 0;
        }
    }

    /** How many players it reached, -1 for an unknown channel. */
    public int send(String channel, String message) {
        try (Arena arena = Arena.ofConfined()) {
            return Interop.api().channelSendMessage(Interop.text(arena, channel), Interop.text(arena, message));
        }
    }

    /** As {@link #send}, each player in their language. */
    public int sendTranslated(String channel, Translatable message) {
        try (Arena arena = Arena.ofConfined()) {
            List<Translatable> parts = message.parts();
            return Interop.api().channelSendTranslated(Interop.text(arena, channel),
                    Interop.messageParts(arena, parts), parts.size());
        }
    }
}
