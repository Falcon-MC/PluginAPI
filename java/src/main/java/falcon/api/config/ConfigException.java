package falcon.api.config;

/** What is wrong in a configuration file, and where: "quests/first.yml:12: objective.amount: ..." */
public final class ConfigException extends RuntimeException {
    private final String mFile;
    private final int mLine;
    private final String mPath;

    public ConfigException(String message) {
        this(message, "", 0, "");
    }

    public ConfigException(String message, String file, int line, String path) {
        super(where(file, line, path) + message);
        mFile = file;
        mLine = line;
        mPath = path;
    }

    public String file() {
        return mFile;
    }

    /** From 1, 0 when it is not known. */
    public int line() {
        return mLine;
    }

    public String path() {
        return mPath;
    }

    private static String where(String file, int line, String path) {
        String text = file;
        if (line > 0) {
            text += (text.isEmpty() ? "line " : ":") + line;
        }
        if (!path.isEmpty()) {
            text += (text.isEmpty() ? "" : ": ") + path;
        }
        return text.isEmpty() ? text : text + ": ";
    }
}
