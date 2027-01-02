package falcon.api.config;

import falcon.api.internal.FalconAbi;

public enum ConfigFormat {
    YAML(FalconAbi.CONFIG_YAML),
    JSON(FalconAbi.CONFIG_JSON),
    TOML(FalconAbi.CONFIG_TOML),
    INI(FalconAbi.CONFIG_INI),
    /**
     * The config.yml of Plugin.config(): everything after the first colon of a line is a text, "Hello: you" or #ff0000,
     * and becomes the number or the boolean it is asked for. No list. Only when you ask for it: the same file may mean
     * something else in YAML.
     */
    OLD(FalconAbi.CONFIG_OLD),
    /** By the extension: .yml, .yaml, .json, .toml or .ini. */
    AUTO(-1);

    private final int mValue;

    ConfigFormat(int value) {
        mValue = value;
    }

    public int value() {
        return mValue;
    }
}
