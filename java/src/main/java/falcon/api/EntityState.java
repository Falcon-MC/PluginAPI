package falcon.api;

import falcon.api.internal.FalconAbi;

/** Jumping and emoting are always false for an entity that is not a player. */
public enum EntityState {
    SNEAKING(FalconAbi.ENTITY_STATE_SNEAKING),
    SPRINTING(FalconAbi.ENTITY_STATE_SPRINTING),
    SWIMMING(FalconAbi.ENTITY_STATE_SWIMMING),
    GLIDING(FalconAbi.ENTITY_STATE_GLIDING),
    ON_GROUND(FalconAbi.ENTITY_STATE_ON_GROUND),
    IN_WATER(FalconAbi.ENTITY_STATE_IN_WATER),
    SLEEPING(FalconAbi.ENTITY_STATE_SLEEPING),
    CLIMBING(FalconAbi.ENTITY_STATE_CLIMBING),
    FALLING(FalconAbi.ENTITY_STATE_FALLING),
    JUMPING(FalconAbi.ENTITY_STATE_JUMPING),
    EMOTING(FalconAbi.ENTITY_STATE_EMOTING);

    private final int mValue;

    EntityState(int value) {
        mValue = value;
    }

    public int value() {
        return mValue;
    }

    public static EntityState of(int value) {
        for (EntityState entry : values()) {
            if (entry.mValue == value) {
                return entry;
            }
        }
        throw new IllegalArgumentException("Unknown value " + value);
    }
}
