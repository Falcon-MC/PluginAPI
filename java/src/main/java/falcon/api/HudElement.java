package falcon.api;

import falcon.api.internal.FalconAbi;

public enum HudElement {
    PAPER_DOLL(FalconAbi.HUD_PAPER_DOLL),
    ARMOR(FalconAbi.HUD_ARMOR),
    TOOL_TIPS(FalconAbi.HUD_TOOL_TIPS),
    TOUCH_CONTROLS(FalconAbi.HUD_TOUCH_CONTROLS),
    CROSSHAIR(FalconAbi.HUD_CROSSHAIR),
    HOTBAR(FalconAbi.HUD_HOTBAR),
    HEALTH(FalconAbi.HUD_HEALTH),
    PROGRESS_BAR(FalconAbi.HUD_PROGRESS_BAR),
    HUNGER(FalconAbi.HUD_HUNGER),
    AIR_BUBBLES(FalconAbi.HUD_AIR_BUBBLES),
    HORSE_HEALTH(FalconAbi.HUD_HORSE_HEALTH),
    STATUS_EFFECTS(FalconAbi.HUD_STATUS_EFFECTS),
    ITEM_TEXT(FalconAbi.HUD_ITEM_TEXT);

    private final int mValue;

    HudElement(int value) {
        mValue = value;
    }

    public int value() {
        return mValue;
    }

    public static HudElement of(int value) {
        for (HudElement entry : values()) {
            if (entry.mValue == value) {
                return entry;
            }
        }
        throw new IllegalArgumentException("Unknown value " + value);
    }
}
