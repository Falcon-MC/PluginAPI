package falcon.api.internal;

import falcon.api.Recipe;
import falcon.api.RecipeItem;
import falcon.api.RecipeTag;
import falcon.api.config.ConfigException;
import falcon.api.config.ConfigFile;
import falcon.api.config.ConfigFormat;
import falcon.api.config.ConfigKey;
import falcon.api.config.ConfigNode;

import java.lang.foreign.Arena;
import java.lang.foreign.MemorySegment;
import java.lang.foreign.ValueLayout;
import java.lang.invoke.MethodHandles;
import java.nio.file.Files;
import java.nio.file.Path;
import java.util.List;
import java.util.Map;
import java.util.Optional;

public final class ConfigFilesTest {
    private static final MethodHandles.Lookup LOOKUP = MethodHandles.lookup();

    private static String asked = "";
    private static String answer = "";

    private ConfigFilesTest() {
    }

    enum Goal { MINE, KILL_MOB }

    record Lot(String item, @ConfigKey(description = "how many", fallback = "1", min = 1, max = 64) int count) {
    }

    record Quest(@ConfigKey(description = "shown to the player") String name,
                 @ConfigKey(value = "objective.type", description = "what to do", fallback = "mine") Goal type,
                 @ConfigKey(optional = true) List<Lot> lots,
                 @ConfigKey(optional = true) Map<Integer, Lot> levels,
                 Optional<String> world,
                 @ConfigKey(optional = true) Delay delay) {
        record Delay(@ConfigKey(fallback = "5") double seconds) {
        }
    }

    /** The table is bound once per process: these entries go in the one of EventCallbacksTest. */
    static void fill(MemorySegment table) {
        table.set(ValueLayout.ADDRESS, FalconAbi.ServerApi.CONFIG_READ,
                Upcalls.stub(LOOKUP, "read", FalconAbi.ServerApi.CONFIG_READ_FUNCTION));
        table.set(ValueLayout.ADDRESS, FalconAbi.ServerApi.CONFIG_WRITE,
                Upcalls.stub(LOOKUP, "write", FalconAbi.ServerApi.CONFIG_WRITE_FUNCTION));
    }

    private static MemorySegment read(int format, MemorySegment text) {
        asked = format + ":" + Interop.string(text);
        return Arena.ofAuto().allocateFrom(answer);
    }

    private static MemorySegment write(int format, MemorySegment json) {
        asked = format + ":" + Interop.string(json);
        return Arena.global().allocateFrom("{\"text\":\"written\"}");
    }

    static void run() throws Exception {
        Path folder = Files.createTempDirectory("falcon-config-files");
        rawValues(folder);
        records(folder);
        recipes(folder);
        oldFormat(folder);
        refuses("a.txt: expected a .yml, .yaml, .json, .toml or .ini file",
                () -> new ConfigFile<>(Path.of("a.txt"), "a.txt", ConfigNode.class));
    }

    private static void rawValues(Path folder) throws Exception {
        Path path = folder.resolve("raw.yml");
        Files.writeString(path, "the text");
        answer = """
                {"value":{"name":"a \\"b\\" \\\\ \\u0007\\né","objective":{"amount":9007199254740993,"rate":0.5},\
                "a.b":true,"list":["x","y"],"none":null},"lines":[1,1,2,3,4,5,6,6,7,8]}""";
        ConfigFile<ConfigNode> file = new ConfigFile<>(path, "raw.yml", ConfigNode.class);
        require(file.load() && asked.equals("0:the text"), "the file was not given to the server");
        ConfigNode raw = file.value();
        require(raw.getString("name").equals("a \"b\" \\ \u0007\né"), "a text was not read back");
        require(raw.getLong("objective.amount") == 9007199254740993L, "a large number lost its precision");
        require(raw.getDouble("objective.rate", 1) == 0.5 && raw.getBool("a.b"), "a path was not found");
        require(raw.getInt("none", 7) == 7 && raw.getString("absent", "other").equals("other"), "a fallback");
        require(raw.getList("list", String.class).equals(List.of("x", "y")), "a list");
        refuses("raw.yml:3: objective.amount: 9007199254740993 is out of range", () -> raw.getInt("objective.amount"));
        refuses("raw.yml:4: objective.rate: expected a text, found a decimal number: put it between quotes",
                () -> raw.getString("objective.rate"));
        refuses("raw.yml:2: objective.type: missing", () -> raw.find("objective").getString("type"));
        refuses("raw.yml:2: objective: unknown key", () -> raw.onlyKeys(List.of("name")));

        asked = "";
        file.save();
        require(asked.isEmpty() && Files.readString(path).equals("the text"), "a file nobody changed was written");
        raw.set("objective.amount", 2);
        raw.set("new.deep.key", List.of(1, "b"));
        raw.remove("a.b");
        raw.remove("objective.rate");
        raw.remove("list");
        raw.remove("none");
        raw.set("name", "n");
        file.save();
        require(asked.equals("0:{\"value\":{\"name\":\"n\",\"objective\":{\"amount\":2},\"new\":{\"deep\":{\"key\":[1,\"b\"]}}},"
                + "\"comments\":[\"\",\"\",\"\",\"\",\"\",\"\",\"\",\"\",\"\"]}"), "written: " + asked);
        require(Files.readString(path).equals("written"), "the text was not written");
    }

    private static void records(Path folder) throws Exception {
        Path path = folder.resolve("quests/first.toml");
        ConfigFile<Quest> file = new ConfigFile<>(path, "quests/first.toml", Quest.class);
        require(!file.load() && file.value().type() == Goal.MINE && file.value().delay().seconds() == 5,
                "the fallbacks without a file");
        file.set(new Quest("First", Goal.KILL_MOB, List.of(new Lot("stone", 2)), Map.of(), Optional.empty(),
                new Quest.Delay(1)));
        file.save();
        require(asked.equals("2:{\"value\":{\"name\":\"First\",\"objective\":{\"type\":\"kill-mob\"},"
                + "\"lots\":[{\"item\":\"stone\",\"count\":2}],\"levels\":{},\"delay\":{\"seconds\":1.0}},"
                + "\"comments\":[\"\",\"shown to the player\",\"\",\"what to do: mine, kill-mob\",\"\",\"\",\"\","
                + "\"how many\",\"\",\"\",\"\"]}"), "written: " + asked);
        require(Files.readString(path).equals("written"), "the folder was not made");

        answer = "{\"value\":{\"name\":\"N\",\"lots\":[{\"item\":\"dirt\"}],\"levels\":{\"-5\":{\"item\":\"a\"}},"
                + "\"world\":\"w\"},\"lines\":[1,1,2,3,3,4,5,5,6]}";
        file.load();
        Quest quest = file.value();
        require(quest.lots().get(0).count() == 1 && quest.levels().get(-5).item().equals("a")
                && quest.world().equals(Optional.of("w")) && quest.delay().seconds() == 5, "a record was not filled");

        refused(file, "{\"lots\":[]}", "[1,1]", ":1: name: missing");
        refused(file, "{\"name\":\"N\",\"nmae\":1}", "[1,1,2]", ":2: nmae: unknown key");
        refused(file, "{\"name\":\"N\",\"objective\":{\"tpye\":1}}", "[1,1,2,3]", ":3: objective.tpye: unknown key");
        refused(file, "{\"name\":\"N\",\"objective\":{\"type\":\"run\"}}", "[1,1,2,3]",
                ":3: objective.type: expected mine, kill-mob, found the text \"run\"");
        refused(file, "{\"name\":\"N\",\"lots\":[{\"item\":\"a\",\"count\":65}]}", "[1,1,2,3,3,4]",
                ":4: lots[0].count: expected a number from 1 to 64");
        refused(file, "{\"name\":\"N\",\"levels\":{\"ten\":{\"item\":\"a\"}}}", "[1,1,2,3,4]",
                ":3: levels.ten: this key is not a whole number in range");
        answer = "{\"error\":\"the text is broken\",\"line\":9}";
        refuses("quests/first.toml:9: the text is broken", file::load);
        require(file.value().equals(quest), "a refused file replaced the value");
        file.set(new Quest("N", Goal.MINE, List.of(new Lot("a", 100)), Map.of(), Optional.empty(), new Quest.Delay(1)));
        refuses("quests/first.toml: lots: count: expected a number from 1 to 64", file::save);
    }

    record RecipeList(List<Recipe> recipes) {
    }

    private static void recipes(Path folder) throws Exception {
        Path path = folder.resolve("recipes.yml");
        Files.writeString(path, "the text");
        answer = "{\"value\":{\"recipes\":[{\"identifier\":\"a:gem\",\"type\":\"furnace\",\"tags\":[\"furnace\",\"a:forge\"],"
                + "\"input\":{\"item\":\"a:ore\"},\"result\":{\"item\":\"a:gem\",\"count\":2}}]},"
                + "\"lines\":[1,1,2,2,3,4,4,4,5,5,6,6,6]}";
        ConfigFile<RecipeList> file = new ConfigFile<>(path, "recipes.yml", RecipeList.class);
        Recipe expected = Recipe.furnace("a:gem", List.of(RecipeTag.FURNACE, "a:forge"), new RecipeItem("a:ore"),
                new RecipeItem("a:gem", RecipeItem.ANY_DATA, 2), 0);
        require(file.load() && file.value().recipes().equals(List.of(expected)),
                "a recipe was not filled: " + file.value());

        answer = "{\"value\":{\"recipes\":[{\"identifier\":\"a:pick\",\"type\":\"shaped\",\"tags\":[\"crafting_table\"],"
                + "\"pattern\":[\"XXX\",\" #\"],\"key\":{\"X\":{\"item\":\"a:gem\"},\"#\":{\"item\":\"stick\"}},"
                + "\"result\":{\"item\":\"a:pick\"}}]},\"lines\":[1,1,2,2,3,4,4,5,5,5,6,6,6,6,6,7,7]}";
        file.load();
        Recipe shaped = file.value().recipes().get(0);
        RecipeItem empty = new RecipeItem("");
        RecipeItem gem = new RecipeItem("a:gem");
        require(shaped.width() == 3 && shaped.height() == 2
                        && shaped.slots().equals(List.of(gem, gem, gem, empty, new RecipeItem("stick"), empty)),
                "the size does not come from the pattern: " + shaped.slots());
        answer = answer.replace("\"#\":", "\"Y\":");
        refuses("recipes.yml:2: recipes[0]: the key has no \"#\"", file::load);
    }

    record Old(String color, @ConfigKey(min = 1, max = 9) int id, double rate, boolean on) {
    }

    private static void oldFormat(Path folder) throws Exception {
        Path path = folder.resolve("config.yml");
        Files.writeString(path, "the text");
        answer = "{\"value\":{\"color\":\"#ff0000\",\"id\":\"007\",\"rate\":\"0.100000\",\"on\":\"yes\"},\"lines\":[1,1,2,3,4]}";
        ConfigFile<Old> file = new ConfigFile<>(path, "config.yml", Old.class, ConfigFormat.OLD);
        require(file.load() && asked.equals("4:the text")
                && file.value().equals(new Old("#ff0000", 7, 0.1, true)), "the old format: " + file.value());
        ConfigFile<ConfigNode> raw = new ConfigFile<>(path, "config.yml", ConfigNode.class, ConfigFormat.OLD);
        raw.load();
        require(raw.value().getString("id").equals("007") && raw.value().getInt("id") == 7, "a text that is a number");
        refuses("config.yml:1: color: expected a whole number, found the text \"#ff0000\"", () -> raw.value().getInt("color"));

        answer = answer.replace("007", "7");
        file.load();
        asked = "";
        file.save();
        require(asked.isEmpty(), "a file nobody changed was written: " + asked);
        answer = answer.replace("\"7\"", "\"10\"");
        refuses("config.yml:2: id: expected a number from 1 to 9", file::load);
    }

    private static void refused(ConfigFile<Quest> file, String value, String lines, String message) {
        answer = "{\"value\":" + value + ",\"lines\":" + lines + "}";
        refuses("quests/first.toml" + message, file::load);
    }

    private static void refuses(String expected, Runnable action) {
        try {
            action.run();
        } catch (ConfigException exception) {
            require(exception.getMessage().equals(expected),
                    "expected <" + expected + ">, got <" + exception.getMessage() + ">");
            return;
        }
        throw new AssertionError("nothing refused, expected <" + expected + ">");
    }

    private static void require(boolean condition, String message) {
        if (!condition) {
            throw new AssertionError(message);
        }
    }
}
