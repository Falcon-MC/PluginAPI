package falcon.api;

import falcon.api.internal.FalconAbi;

/** What goes around a player's name and before their messages in chat. */
public enum ChatStyle {
    NAME_PREFIX(FalconAbi.CHAT_NAME_PREFIX),
    NAME_SUFFIX(FalconAbi.CHAT_NAME_SUFFIX),
    MESSAGE_PREFIX(FalconAbi.CHAT_MESSAGE_PREFIX);

    private final int mValue;

    ChatStyle(int value) {
        mValue = value;
    }

    public int value() {
        return mValue;
    }

    public static ChatStyle of(int value) {
        for (ChatStyle entry : values()) {
            if (entry.mValue == value) {
                return entry;
            }
        }
        throw new IllegalArgumentException("Unknown value " + value);
    }
}
