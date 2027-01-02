<p align="center">
	<picture>
		<source media="(prefers-color-scheme: dark)" srcset="https://raw.githubusercontent.com/Falcon-MC/Falcon/main/.github/logo-white.png">
		<img src="https://raw.githubusercontent.com/Falcon-MC/Falcon/main/.github/logo.png" alt="Falcon" width="200">
	</picture>
	<br>
	<b>Falcon Plugin API</b>
	<br>
	Plugin API for the Falcon Minecraft: Bedrock Edition server
</p>

<p align="center">
	<a href="https://github.com/Falcon-MC/PluginAPI/actions/workflows/ci.yml"><img src="https://github.com/Falcon-MC/PluginAPI/actions/workflows/ci.yml/badge.svg" alt="CI"></a>
	<img src="https://img.shields.io/badge/api-v1.2.0-blue" alt="API">
	<img src="https://img.shields.io/badge/language-C%2B%2B17%20%7C%20Java%20%7C%20Wasm-00599C" alt="Languages">
	<img src="https://img.shields.io/badge/platform-Windows%20%7C%20Linux%20%7C%20macOS-lightgrey" alt="Platform">
</p>

## What is this?

The API plugins use to extend [Falcon](https://github.com/Falcon-MC/Falcon). Every language sits on top of
the same stable C ABI. WebAssembly omits `runAsync` because a plugin instance runs on a single thread.

- **`native/`** - the C ABI (`falcon_api.h`) and header-only C++ classes built on top of it
- **`internal/`** - support for internal plugins, which use the server's own C++ classes
- **`java/`** - the `falcon-plugin-api` Maven artifact for Java plugins: bindings generated from `falcon_api.h`
  at build time with the Foreign Function & Memory API, Java classes mirroring the C++ ones, and the loader the
  server runs in its embedded Java virtual machine
- **`wasm/`** - the API for WebAssembly plugins: `falcon.wit`, which mirrors `falcon_api.h`, and a small C
  helper (`wasm/c/falcon_wasm.h`) over the bindings `wit-bindgen` generates from it
- **`examples/`** - complete plugins. CI builds the native and Java ones on every supported platform; the Wasm
  one builds with its own `build.sh` and the internal one against a server SDK
- **`tools/check_bindings.py`** - run by CI: fails when a function or an event of `falcon_api.h` is missing from
  the C++ classes, the Java API or `falcon.wit`

The C++ headers only talk to the server through the C ABI, so a plugin built with any compiler runs on any
Falcon build of the same API major version whose API version is at least the one in its `plugin.json`, and whose
function table is at least as large as the header it was built with (the C++ entry point checks it).

### Native and internal plugins

| | Native (`"runtime": "native"`) | Internal (`"runtime": "internal"`) |
|---|---|---|
| Talks to the server through | the C ABI | the server's own headers and classes |
| Can do | what the API exposes | anything a fork of Falcon can do |
| Runs on | a server of the same major version, at least as new as its `api-version` | only the exact server build it was compiled against |
| Compiler | any | the one that built the server, same version |

An internal plugin includes headers such as `World/Level/Block/Block.h` or `World/Actor/Mob/MobActor.h` (the
server build also forwards the older paths, such as `Block/Block.h`, which the example still uses), subclasses `Block`,
`Item`, `MobActor`, `Goal` or `Command`, registers them with `FALCON_REGISTER_BLOCK`, `FALCON_REGISTER_ITEM`
and `FALCON_REGISTER_ACTOR`, and calls any public function of the server. A lower priority number overrides a
vanilla class.

The server refuses an internal plugin built against another commit, build number or compiler, and logs why.
Rebuild the plugin for every server update. Keep its classes in a namespace so their names never collide
with the server's.

## New in V1.1.5

The following read-only methods are available in C++, Java, C and WebAssembly.
In C, prefix the method with the type, as in `playerViewDistance`. Wasm uses `player-view-distance`.

| Type | C++ and Java methods | Result |
| --- | --- | --- |
| Player | `viewDistance()`, `saturation()`, `exhaustion()` | Effective view radius in chunks and current hunger attributes |
| Item | `maxStackSize()`, `maxDurability()` | Limits including custom components. Non-durable items have zero durability. |
| Level | `minHeight()`, `maxHeight()` | Inclusive build limits for this dimension |
| Level | `topBlockY(x, z, solidOnly)` | Highest solid or non-air block on layer zero. An empty column or unloaded chunk returns no value. |
| Entity | `distanceSquared(other)`, `width()`, `height()` | Squared distance in blocks and collision dimensions. Distance is −1 across levels or for an invalid handle. |

For a radius of 10 blocks, check that the squared distance is between 0 and 100 inclusive.
Terrain queries never load chunks. Check the optional result before using it, since negative heights are valid.

## Usage

The API is a header-only CMake target named `Falcon::PluginAPI`. `falcon_add_plugin` creates the shared
library. Pin the [API tag](https://github.com/Falcon-MC/PluginAPI/tags) your server supports.
For example, API 1.1.2 uses `GIT_TAG V1.1.2` and `"api-version": "1.1.2"` in `plugin.json`.
The uppercase V belongs only to the Git tag. The server release number can differ from the API version.

When upgrading, update both values, configure in a fresh build directory and rebuild your plugin.
Deleting the build folder alone keeps the same pinned version. For an older server build, you can
also copy the PluginAPI revision from that build's top-level `CMakeLists.txt`.

```cmake
include(FetchContent)

FetchContent_Declare(
    falcon_plugin_api
    GIT_REPOSITORY https://github.com/Falcon-MC/PluginAPI.git
    GIT_TAG V1.2.0
)
FetchContent_MakeAvailable(falcon_plugin_api)

falcon_add_plugin(MyPlugin MyPlugin.cpp)
```

```cpp
#include <falcon/Falcon.hpp>

class MyPlugin : public falcon::Plugin {
public:
    bool onEnable() override {
        events().on<falcon::PlayerJoinEvent>([](falcon::PlayerJoinEvent &event) {
            event.player().sendMessage("Welcome!");
        });
        return true;
    }
};

FALCON_PLUGIN(MyPlugin)
```

Put the library next to a `plugin.json` in `plugins/<name>/` on the server:

```json
{
  "name": "MyPlugin",
  "version": "1.0.0",
  "api-version": "1.2.0",
  "main": "MyPlugin"
}
```

`api-version` is the oldest server API the plugin accepts: the server refuses a plugin that asks for a newer one
(another major version, a newer minor, or a newer patch of the same minor). Native and Java plugins need it; the
other runtimes don't read it.

For `FALCON_PLUGIN`, set `api-version` to the version in the `falcon_api.h` used for compilation. The C++
wrapper checks the server's function table size before constructing your plugin. Changing only the manifest
cannot make a binary built with newer headers work with a smaller table.

### Rules every language shares

These come from the C ABI and hold in C++, Java and Wasm alike; `falcon_api.h` states them in full.

- **One thread.** Plugin code runs on the server thread: events, commands, tasks, services. The work part of an
  async job runs on one worker thread shared by every plugin: it must not touch players, entities, levels, items
  or events, only its own data, then hand the result to the done callback, which runs on the server thread.
- **Owned and borrowed items.** An item you create, copy or read from an inventory is yours: close it (`Item`
  is closed by its destructor in C++ and `close()` in Java; Java also frees forgotten ones
  some time after the garbage collector finds them). An item an event or a custom item handler gives you belongs
  to the server: use it during the handler only.
- **Short-lived handles.** A player or an entity can leave between two ticks. Keep its runtime id and look it up
  again (`Server::entity(id)` in C++, `server().entity(id)` in Java); `valid()` only says the handle is not null.
  Wasm plugins only ever see ids, so a stale one is simply not found.
- **Strings.** The language bindings copy every string they receive. In C, a returned string lives until 32 more
  strings were returned on the same thread.
- **Events.** Handlers run from the lowest priority to `Monitor`. A `Monitor` handler can read but not change
  anything. Setters that don't apply to an event do nothing.
- **Registration window.** Custom blocks and entities register while the plugin loads (`onLoad`); custom items
  until the end of `onEnable`. The rest registers at any time and goes away when the plugin is disabled.

### Services and custom events

Plugins talk to each other through the server, whatever language they are written in. A plugin provides a
named service and any other plugin calls it with a text request, usually JSON. Custom events work like the
server's events, with priorities and cancellation:

```cpp
services().provide("economy:balance", [](const std::string &request) {
    return std::string("{\"balance\":250}");
});

std::optional<std::string> balance = services().call("economy:balance", "{\"player\":\"Steve\"}");

services().on("quests:completed", [](falcon::CustomEvent &event) {
    event.setData(event.data() + " rewarded");
});

falcon::CustomEventResult result = services().fire("quests:completed", "{\"quest\":\"miner\"}", true);
```

A service belongs to the plugin that provided it and disappears when that plugin is disabled. Call services and
fire custom events from the main thread. Custom events are matched by name: subscribe with `services().on(name,
...)`; `events().on<CustomEvent>` is refused at compile time in C++ and throws in Java.

A service called often takes values instead of a text: numbers, texts and arrays go from one plugin to the other as they
are, with nothing to write or parse, between C++, Java and Wasm. `call` then names the type of the answer:

```cpp
services().provideValues("economy:pay", [this](const falcon::ServiceArguments &arguments) {
    const auto player = arguments.get<std::string_view>(0);
    const auto amount = arguments.get<int64_t>(1);
    return player && amount && pay(*player, *amount);
});

std::optional<bool> paid = services().call<bool>("economy:pay", "Steve", 50);
```

```java
Optional<Boolean> paid = services().call("economy:pay", Boolean.class, "Steve", 50);
```

Two C++ plugins can also pass a `struct`, a `class` or an STL container by reference.
[docs/service-values.md](docs/service-values.md) has the types, the rules for objects and pointers, and how text calls
and value calls reach each other.

### Players behind a proxy

With `proxy-mode` on, players join through a proxy. The server checks that the login comes from one of
`trusted-proxies`, then asks a plugin who the player is, because every proxy writes the address and the XUID its own
way. `Player::address` and `Player::xuid`, the bans, the operators and the saves then use the answer:

```cpp
services().readProxyLogins([](const falcon::ProxyLogin &login) -> std::optional<falcon::ProxyPlayer> {
    const MyProxyFields fields = parse(login.clientData);
    if (fields.address.empty())
        return std::nullopt;
    return falcon::ProxyPlayer{fields.address, fields.accountChecked ? fields.xuid : ""};
});
```

One plugin reads them, and a login without an answer is refused. Give an XUID only when the proxy checked the Xbox
account, and parse the JSON: a client can write fields of the same name deeper in it. In Java the reader returns an
`Optional<ProxyPlayer>`. In Wasm, register the service `falcon:proxy-login`: the request is the XUID of the login token
or an empty line, then the client data; the answer is the address, then the XUID on the next line.

### Effects, attributes, sounds and particles

Potion effects and attributes work on players and entities alike, through `Entity`. A duration is in ticks,
`falcon::Effect::INFINITE` for an endless effect, and an effect weaker or shorter than the running one is refused
as in the game. Attributes are the ones the entity has, by identifier, such as `minecraft:movement`; a value
outside the attribute's range is refused.

```cpp
const falcon::Entity body = player.entity();
body.addEffect(falcon::EffectType::Speed, 200, 1);
std::optional<falcon::Attribute> speed = body.attribute("minecraft:movement");
body.setAttribute("minecraft:movement", 0.15f);

player.playSound("random.levelup", body.position());
body.level().playSound("mob.wolf.bark", body.position(), 1.0f, 1.2f);
body.level().spawnParticle("minecraft:heart_particle", body.position());
```

A sound or particle sent through a `Player` reaches only that player; through a `Level`, every player in it.

### Scoreboard

`falcon::Scoreboard` is the server's own scoreboard, the one `/scoreboard` and scripts use, saved with the default
world. A participant is an entity, a player through `player.entity()`, or a fake player named by text:

```cpp
falcon::Scoreboard::addObjective("kills", "Kills");
falcon::Scoreboard::setDisplay(falcon::DisplaySlot::Sidebar, "kills");
falcon::Scoreboard::setScore("kills", player.entity(), 3);
falcon::Scoreboard::setScore("kills", "Herobrine", 99);

for (const falcon::Score &score: falcon::Scoreboard::scores("kills"))
    logger().info(score.name + ": " + std::to_string(score.value));
```

#### Personal sidebars

Call `sendScoreboard` to show a title and up to 15 lines to one player. The first line has index 0.
Use `setScoreboardLine` to change one existing line. Sending the same value again sends no packets.
To add, remove or reorder lines, send the complete list again.

```cpp
player.sendScoreboard("Profile", {"Player: " + player.name(), "Coins: 0"});
if (player.hasScoreboard())
    player.setScoreboardLine(1, "Coins: " + std::to_string(coins));
```

```java
player.sendScoreboard("Profile", List.of("Player: " + player.name(), "Coins: 0"));
if (player.hasScoreboard()) {
    player.setScoreboardLine(1, "Coins: " + coins);
}
```

| C++ and Java | C function table | WebAssembly `players` |
| --- | --- | --- |
| `sendScoreboard` | `playerSendScoreboard` | `player-send-scoreboard` |
| `hasScoreboard` | `playerHasScoreboard` | `player-has-scoreboard` |
| `setScoreboardLine` | `playerSetScoreboardLine` | `player-set-scoreboard-line` |
| `removeScoreboard` | `playerRemoveScoreboard` | `player-remove-scoreboard` |

Use a nonempty title. Each string may contain up to 1024 UTF-8 bytes without embedded NULs.
Blank lines are allowed. A line update returns false if the row is missing, the text is invalid,
the player has no spawned client or your plugin no longer owns the sidebar. `hasScoreboard` checks
ownership for the calling plugin. You can also use the return value of `setScoreboardLine` directly.

The last plugin to send a sidebar owns it. Calling `player.removeScoreboard()` or disabling that plugin restores the current
server sidebar, including changes made while it was hidden. Removal returns false if another plugin owns
the sidebar or none is active. Personal sidebars disappear on disconnect and never enter the saved scoreboard.
The player list and below-name display stay global.

### Containers and signs

Any container block of a level, chests, barrels, furnaces, hoppers and the rest, is read and written by slot.
A player's ender chest is its own inventory, the same in every ender chest block. Players looking into a container
see the change at once:

```cpp
const falcon::BlockPos chest{10, 64, 10};
for (uint32_t slot = 0; slot < level.containerSize(chest); ++slot) {
    if (std::optional<falcon::Item> item = level.containerItem(chest, slot))
        logger().info(item->identifier());
}
level.setContainerItem(chest, 0, *falcon::Item::create("minecraft:diamond", 3));
player.inventory().setEnderChestItem(0, *falcon::Item::create("minecraft:elytra"));

level.setSignText({12, 64, 10}, "Welcome!");
```

A plugin can also open a container window that belongs to no block, such as a chest menu, with
`Player::openWindow` (`playerOpenWindow` in C): the client draws it from a block or an entity it knows, the items
are the plugin's, moves in it fire `InventoryTransactionEvent` and a callback runs when it closes.

From 1.26.70 on the game has a chest style screen of its own, without a block or an entity behind it. A `Container`
opens there, or as a window for older game versions, and several players can share its slots:

```cpp
std::optional<falcon::Container> menu = falcon::Container::create(27);
menu->setItem(13, *falcon::Item::create("minecraft:diamond"));
menu->open(player, "Menu", [](const falcon::Player &viewer, falcon::ContainerCloseReason) {
    viewer.sendMessage("See you!");
});
```

Keep the container as long as it has to stay open: its destructor closes the screens. A move is refused by cancelling
its `InventoryTransactionEvent`.

### Persistent data

A plugin keeps text on entities, players and items, saved with them. The keys belong to the plugin: two plugins
using the same key never see each other's values. A copy of an inventory item has to be put back for its change
to stay:

```cpp
player.entity().setData("rank", "builder");
std::optional<std::string> rank = player.entity().data("rank");

falcon::PlayerInventory inventory = player.inventory();
if (std::optional<falcon::Item> held = inventory.item(inventory.selectedSlot())) {
    held->setData("owner", player.uuid());
    inventory.setItem(inventory.selectedSlot(), *held);
}
```

Java plugins reach the same store through `plugin.data()`. `Item::nbt` and `Item::setNbt` read and replace an
item's whole tag as little-endian NBT, the game's own format. `Entity::nbt` returns what the server would save
for an entity, and `Entity::setNbt` loads a mob or any other non-player entity back from such data.

### Configuration files

`openConfig` reads a `.yml`, `.yaml`, `.json`, `.toml` or `.ini` file of the data folder, into a struct whose fields carry
their key as a label:

```cpp
struct Quest : falcon::ConfigStruct<Quest> {
    struct Objective : falcon::ConfigStruct<Objective> {
        FALCON_CONFIG(type, "type", "what to do", falcon::Choices{"mine", "kill"})
        std::string type;

        FALCON_CONFIG(amount, "amount", "how many times", falcon::Default{1}, falcon::Range{1, 10000})
        int amount = 1;
    };

    FALCON_CONFIG(name, "name", "shown to the player")
    std::string name;

    FALCON_CONFIG(objective, "objective", nullptr)                // no description
    Objective objective;
};

falcon::ConfigFile<Quest> quest = openConfig<Quest>("quests/first.yml");
quest->objective.amount = 64;
quest.save();
```

```java
public record Quest(@ConfigKey(description = "shown to the player") String name,
                    @ConfigKey(value = "objective.type", choices = {"mine", "kill"}) String type,
                    @ConfigKey(value = "objective.amount", fallback = "1", min = 1) int amount) {
}

ConfigFile<Quest> quest = openConfig("quests/first.yml", Quest.class);
```

or, without a type, into a map to read freely:

```cpp
falcon::ConfigFile<> file = openConfig("messages.yml");
int amount = file->get("objective.amount", 1);                  // 1 when it is missing
auto lore = file->get<std::vector<std::string>>("lore");        // an error when it is missing
for (const auto &[key, value]: file->entries()) { /* ... */ }
```

- **Errors.** Everything wrong is a `ConfigError` (`ConfigException` in Java) that says where:
  `quests/first.yml:4: objective.amount: expected a number from 1 to 10000`. A key no label has is one too, and so is a
  value of another type, even where there is a default. Catch it for each file to go on with the others; `configNames`
  lists the ones of a folder.
- **Types.** Numbers, `bool`, `std::string`, `std::optional`, `std::vector`, `std::map` and `std::unordered_map` with a
  text or a whole number as the key, `ConfigNode`, other labelled structs, and all of these in each other. An enum needs
  its names, before the struct: `FALCON_CONFIG_ENUM(Goal, {Goal::Mine, "mine"}, {Goal::KillMob, "kill-mob"})`. Specialize
  `falcon::ConfigType` for your own type and `falcon::ConfigKey` for your own key. Java reads records, enums, `List`,
  `Map` and `Optional`.
- **Defaults.** A field without a `Default` has to be in the file. `Default{}` keeps what the struct starts with. When
  there is no file the value is the defaults, and `save()` makes the file.
- **Saving.** `save()` writes only when something changed. It then writes the whole file again: the descriptions of the
  labels become comments (JSON has none), the comments someone added by hand are lost.
- **Formats.** INI holds texts, numbers and booleans in one level of sections, and TOML no empty value: saving anything
  else there is an error. YAML follows 1.2, where `yes` and `no` are texts; a `bool` takes them anyway. Anchors and `<<`
  work, a file has one document. Dates are texts, and infinite numbers are refused. A file always starts with keys.
- **Wasm** plugins call `config-read` and `config-write`, which turn a text into JSON and back.

`config()` is still the flat `config.yml` of before, read line by line. Not all of those files mean the same in YAML:
`message: Hello: you` is an error there and `color: #ff0000` a comment. To read one into a struct or a map, ask for the
old format: `openConfig<Settings>("config.yml", falcon::ConfigFormat::Old)`, or `ConfigFormat.OLD` in Java. It has no
lists. `examples/native/QuestPlugin` is a complete plugin.

### Typed commands, running commands and recipes

An overload gives a command typed parameters that the client shows and completes; enum parameters list their
choices. The handler still gets its arguments as text. Commands run as the console or as a player:

```cpp
commands().add("warp", "Teleports to a warp", "/warp <name>", handler, falcon::CommandPermission::Any);
commands().addOverload("warp", {{"name", falcon::CommandParamType::Enum, false, {"spawn", "shop", "arena"}},
                                {"target", falcon::CommandParamType::Target, true}});

commands().execute("time set day");
player.executeCommand("me waves");
```

A command can also be written as the player types it, one function per branch. A word is typed as it is,
`<name: type>` is a parameter and `[name: type]` one that may be left out. The line is checked and its arguments are
converted before the function runs:

```cpp
class KitCommand : public falcon::LabelledCommand<KitCommand> {
public:
    explicit KitCommand(const falcon::Plugin &plugin)
            : LabelledCommand(plugin, "kit", "Gives kits", falcon::CommandPermission::Any) {}

    FALCON_COMMAND(give, "<targets: target> give <kit: starter|builder> [amount: int]")
    bool give(falcon::CommandContext &context, const std::vector<falcon::Player> &targets, const std::string &kit,
              std::optional<int32_t> amount);

    // hidden from the players without the node, and refused to them
    FALCON_COMMAND(ban, "<targets: target> ban [reason: message]", falcon::Permission{"kit.ban"})
    bool ban(falcon::CommandContext &context, const std::vector<falcon::Player> &targets,
             const std::optional<std::string> &reason);
};

// without a class
falcon::BranchedCommand(plugin, "coin", "Flips a coin", falcon::Permission{"coin.use"})
        .branch("bet <side: heads|tails>", [](falcon::CommandContext &context, const std::string &side) {
            context.reply("You bet on " + side);
            return true;
        });
```

| Type | C++ | Java | C (Wasm) |
| --- | --- | --- | --- |
| `int` | `int32_t`, `int64_t` | `int`, `long` | `falcon_arg_int` |
| `float` | `float`, `double` | `float`, `double` | `falcon_arg_float` |
| `bool` | `bool` | `boolean` | `falcon_arg_bool` |
| `string`, `message` (the rest of the line), `a\|b\|c` | `std::string` | `String` | `falcon_arg_text` |
| `target` (a name, `@s` or `@a`) | `std::vector<falcon::Player>` | `List<Player>` | `falcon_arg_players` |
| `item` | `falcon::Item` | `Item` | `falcon_arg_item` |
| `block_pos` | `falcon::BlockPos` | `BlockPos` | `falcon_arg_block_pos` |

An optional parameter is a `std::optional` or an `Optional`. A plugin adds its own types, and attributes that are asked
before a branch runs, such as a cooldown: `examples/native/KitPlugin` has one of each. The client shows a type of a
plugin as one of the game's or as a list of choices. The text is checked while compiling in C++20, when the command is
registered otherwise.

Java writes the branches as annotations, and `commands().create(...)` as a builder:

```java
commands().addType(Duration.class, "duration", CommandParamType.STRING, input -> readDuration(input));
commands().register("kit", "Gives kits", CommandPermission.ANY, new KitCommand());

@Command("<targets: target> add <wait: duration>")
@Permission("kit.wait")
boolean addWait(CommandContext context, List<Player> targets, Duration wait) { ... }
```

C plugins add `falcon_branches.c` to their build and read the arguments by name:

```c
falcon_branched("kit", "Gives kits", FALCON_PLUGIN_TYPES_COMMAND_PERMISSION_ANY);
falcon_branch_permission(falcon_branch("kit", "<targets: target> ban [reason: message]", ban), "kit.ban");
```

Recipes are those of crafting tables, furnaces and brewing stands; players online get the new recipe book at once. A
recipe of the game is removed by its identifier until the plugin is disabled:

```cpp
falcon::Recipes::addShaped("myplugin:emerald_block", 2, 2,
                           {"minecraft:emerald", "minecraft:emerald", "minecraft:emerald", "minecraft:emerald"},
                           "minecraft:emerald_block");
falcon::Recipes::addShapeless("myplugin:dye", {"minecraft:dandelion"}, "minecraft:yellow_dye", 2);
falcon::Recipes::remove("myplugin:dye");
```

The tags of a recipe are the blocks that make it, and any tag of your own to find it again. A block of the game only
reads its own tag, and only on its type of recipe: a furnace tag is refused on a potion. Recipes are found by tag, by
the name of a block or by identifier, and the ones of the game can be given tags too:

```cpp
using namespace falcon;

Recipes::addFurnace("myplugin:ruby", "myplugin:ruby_ore", "myplugin:ruby",
                    {RecipeTag::Furnace, RecipeTag::BlastFurnace, "myplugin:forge"}, 1, 1.0f);
// an awkward potion and a ruby give a potion of strength
Recipes::addBrewing("myplugin:rage", {"minecraft:potion", 4}, "myplugin:ruby", {"minecraft:potion", 31});

Recipes::addTag("minecraft:furnace_beef", RecipeTag::BlastFurnace);
Recipes::removeTag("minecraft:furnace_beef", RecipeTag::Smoker);
for (const Recipe &recipe: Recipes::withTag("myplugin:forge"))
    logger().info(recipe.identifier);
```

`Recipe` is a labelled struct, and a record in Java: a [configuration file](#configuration-files) can hold recipes.

```yaml
recipes:
  - identifier: myplugin:ruby
    type: furnace                     # shaped, shapeless, furnace or brewing
    tags: [furnace, blast_furnace, "myplugin:forge"]
    input: {item: "myplugin:ruby_ore"}
    result: {item: "myplugin:ruby", count: 2}
    experience: 1.0
  - identifier: myplugin:ruby_pickaxe
    type: shaped
    tags: [crafting_table]
    pattern: ["XXX", " # ", " # "]
    key:
      X: {item: "myplugin:ruby"}
      "#": {item: "minecraft:stick"}
    result: {item: "myplugin:ruby_pickaxe"}
```

Each type takes the fields it has in a behavior pack: `pattern` and `key` when it is shaped, `ingredients` when it is
shapeless, `input` for a furnace, `input` (the potion) and `reagent` for brewing. The result is always `result`. The
size of a shaped recipe is the one of its pattern, a shorter row is filled with spaces and a space is an empty cell. A
symbol the key does not have is an error.

```cpp
struct RecipeList : falcon::ConfigStruct<RecipeList> {
    FALCON_CONFIG(recipes, "recipes", nullptr, falcon::Default{})
    std::vector<falcon::Recipe> recipes;
};

falcon::ConfigFile<RecipeList> file = openConfig<RecipeList>("recipes.yml");
for (const falcon::Recipe &recipe: file->recipes)
    falcon::Recipes::add(recipe);
```

### World

Levels expose the rules and state of their world: game rules, the biome at a position, rays, entities in a box,
structures and ticking areas. The difficulty belongs to the server:

```cpp
level.setGameRule("keepinventory", "true");
std::string biome = level.biome({0, 64, 0});

const falcon::Entity eyes = player.entity();
if (std::optional<falcon::BlockHit> hit = level.raycastBlock(eyes.position(), {0, -1, 0}, 16.0))
    player.sendMessage("standing over " + level.blockName(hit->block));

for (const falcon::Entity &nearby: level.entitiesInBox({-8, 60, -8}, {8, 70, 8}))
    nearby.setOnFire(60);

// Load once per world. Pass true as the third argument to keep it after a restart.
level.loadStructureFile("mystructure:house", "structures/house.mcstructure");
level.placeStructure("mystructure:house", {100, 64, 100}, 1);
level.addTickingArea("spawn", {-16, 0, -16}, {16, 0, 16});
falcon::Server::setDifficulty(falcon::Difficulty::Hard);
```

### World generators

A plugin can make the terrain of its own worlds. It lists the blocks and biomes it places, then fills one chunk per
call:

```cpp
falcon::WorldGenerator generator("myplugin:floor");
const uint16_t stone = generator.block("minecraft:stone");
generator.biome("minecraft:plains");
generator.generate = [=](falcon::GeneratedChunk &chunk) {
    for (int32_t x = chunk.minX(); x < chunk.minX() + 16; x++)
        for (int32_t z = chunk.minZ(); z < chunk.minZ() + 16; z++)
            chunk.fill(x, 0, 3, z, stone);
};
falcon::Server::registerGenerator(std::move(generator));

if (!falcon::Server::loadWorld("floor"))
    falcon::Server::createWorld("floor", "myplugin:floor", "a seed");
```

- **Threads.** The handler runs on the server's chunk threads, several at once: it calls nothing of the server but the
  log, and its result only depends on the seed and the chunk. A Wasm plugin exports `on-generate-chunk` instead, which
  runs in separate instances of the module: nothing the plugin stored elsewhere is there. Each has the plugin's memory
  limit and ten times its fuel.
- **Worlds.** The generator makes the overworld; the Nether and the End stay the game's. The world keeps the
  generator's name in its `level.dat`, and does not load while no plugin registers it. Register in `onEnable`: the
  worlds of `worlds-autoload` load right after. The world of `level-name` opens before the plugins, so it cannot use one.
- **Blocks.** Vanilla blocks and those plugins register, not those of behavior packs, which load later. Nothing is
  added to the terrain: no ores, trees or structures.
- **Failures.** A handler that throws, or places a block or a biome it did not list, makes no chunk: the log says why,
  nothing is saved and the server asks again a second later. The server cannot stop native or Java code that never
  returns.

`examples/native/IslandsPlugin` is a complete one.

### Middlewares

A middleware makes a player wait while the plugin loads their data, without blocking the server:

```cpp
falcon::Middleware profile;
profile.name = "profile";
profile.step = falcon::MiddlewareStep::Spawn;
profile.handle = [this](const falcon::MiddlewareContext &context) {
    // any library, any thread: the answer comes back to the server thread by itself
    mDatabase.load(context.playerId(), [context](bool found) {
        found ? context.next() : context.disconnect("Your data could not be loaded");
    });
};
middlewares().add(std::move(profile));
```

```java
middlewares().add(Middleware.beforeSpawn("profile", context ->
        CompletableFuture.supplyAsync(() -> load(context.playerId()), executor)));
```

- **Steps.** `Login` holds a player whose account passed every check and who has no resource packs yet. `Spawn` holds
  them on the loading screen: what it loads is there in `PlayerJoinEvent`. `Packet` holds the packets listed in
  `packets`, which the server handles after.
- **Order.** From `LOWEST` to `MONITOR`, then as they were added; one starts once the one before let the player go on.
- **Answers.** `next`, `drop` or `disconnect`, from any thread; in Java the stage completes, or fails with a
  `MiddlewareRefusal` whose message the player reads. A Wasm plugin exports `on-middleware` and calls
  `middleware-settle`. An exception drops the packet, and disconnects at `Login` and `Spawn`. So do 30 seconds without
  an answer and a plugin that is disabled: a check that did not finish never lets anyone in.
- **Packets.** The other packets of the player go on meanwhile, those of the same kind wait behind, 64 at most. The
  packets of the login, of the resource packs and of the terrain, `PlayerAuthInput` and `NetworkStackLatency` cannot be
  held. `once` runs it a single time for each session.
- **One player.** `add(player, middleware)` lasts until that player leaves.
- **Threads.** `scheduler().async` has one worker shared by every plugin: a slow query there delays the others. A plugin
  that waits on a database is better off with threads of its own.

`examples/native/ProfilePlugin` is a complete one.

### Custom item components

Set `CustomItem.components` to a JSON object with the same keys as the `components` object in a
behavior-pack item. Falcon applies the components it supports for packs. Explicit component values
override the corresponding descriptor defaults.

```cpp
falcon::CustomItem snack;
snack.identifier = "example:snack";
snack.displayName = "Snack";
snack.components = R"({
    "minecraft:food": {"nutrition": 4, "saturation_modifier": 0.5},
    "minecraft:use_modifiers": {"use_duration": 1.6},
    "minecraft:use_animation": "eat"
})";
content().item(std::move(snack));
```

Java exposes the same setting through `CustomItem.components(String)`. In C, use
`FalconCustomItemDescriptorV2` with `registerCustomItemWithComponents` and pass the JSON byte length in
`componentsSize`. In Wasm, use `register-custom-item-with-components` with the existing item descriptor
and its JSON text. The JSON limit is 64 KiB.

### Custom entity components

`CustomEntity.components` does the same for an entity: every entity of the type has these components from its spawn on,
without a behavior pack. The keys are those of the `components` object in a behavior-pack entity. A `minecraft:health`
or a `minecraft:collision_box` there goes over `maxHealth`, `width` and `height`:

```cpp
falcon::CustomEntity guard;
guard.identifier = "example:guard";
guard.components = R"({
    "minecraft:health": {"value": 60, "max": 60},
    "minecraft:collision_box": {"width": 0.8, "height": 2.2},
    "minecraft:type_family": {"family": ["guard", "mob"]},
    "minecraft:physics": {},
    "minecraft:movement": {"value": 0.25},
    "minecraft:movement.basic": {},
    "minecraft:navigation.walk": {},
    "minecraft:behavior.random_stroll": {"priority": 6}
})";
content().entity(std::move(guard));
```

Only the components Falcon supports for packs do something, and there are no component groups or events. Clients still
need a resource pack to draw the entity. A width and a height of 0 are a size too: nobody can hit such an entity, which
suits floating text. To change one entity and not its whole type, see [Components for one mob](#components-for-one-mob).

| Language | Register with components |
|---|---|
| C | `registerCustomEntityWithComponents`, with a `FalconCustomEntityDescriptorV2` and the JSON byte length in `componentsSize` |
| C++, Java | `CustomEntity.components` |
| Wasm | `register-custom-entity-with-components` |
| Internal | `EntityDefinitions::addPluginDefinition`, for a class the plugin registers itself |

The JSON limit is 64 KiB.

### Entities and players

Mobs expose their equipment, riding, tags and attack target; players their spawn point, language, platform, skin,
camera and item cooldowns. `Player::setSkin` gives a player a classic skin of at most 128 by 128 pixels.
`Server::spawnSimulatedPlayer` brings in a player the server plays, as the game's simulated players: it joins
with the usual message, shows in the player list and leaves with `Player::removeSimulated`:

```cpp
zombie.setEquipment(falcon::EquipmentSlot::Head, *falcon::Item::create("minecraft:diamond_helmet"));
player.entity().mount(horse);
zombie.addTag("boss");
zombie.setAttackTarget(player.entity());

player.setSpawnPoint(level, {0, 80, 0});
player.sendMessage("Your language: " + player.language());
player.setCamera("minecraft:free", {0, 100, 0}, {30, 90, 0}, 2.0f, falcon::CameraEase::InOutSine);
player.fadeCamera(0.5f, 1.0f, 0.5f, 0x000000);

if (std::optional<falcon::Player> bot = falcon::Server::spawnSimulatedPlayer("Steve", level, {0, 80, 0}))
    bot->removeSimulated();
```

### Components for one mob

A mob behaves as its definition says, vanilla's or a behavior pack's, the same for all of its kind. A plugin can give one
mob, or one player, a component of its own, without a pack: a cow that can be ridden, a zombie boss, a villager that
stays where it is. The json is the component as an entity file writes it. It is saved with the mob and stays after a
restart, even without the plugin:

```cpp
cow.setComponent("minecraft:rideable", R"({"seat_count":1,"family_types":["player"],"seats":{"position":[0,1.1,0]}})");

boss.setComponent("minecraft:scale", R"({"value":2.0})");
boss.setComponent("minecraft:health", R"({"value":200,"max":200})");

merchant.setComponent("minecraft:movement", R"({"value":0.0})");
merchant.hideComponent("minecraft:behavior.panic");
merchant.removeComponent("minecraft:movement");
```

`hideComponent` takes a component of the definition away from this mob; `removeComponent` undoes either, and the
definition counts again. Only the components Falcon supports for packs do something. Use it for settings, not for a value
that changes all the time: every different text is kept until the server stops. For text of your own, use
[persistent data](#persistent-data).

| Language | Give, hide | Undo | Read |
|---|---|---|---|
| C | `entitySetComponent`, with a `NULL` json to hide | `entityRemoveComponent` | `entityHasComponent`, `entityOwnComponent`, `entityOwnComponentCount`, `entityOwnComponentName` |
| C++, Java | `Entity.setComponent`, `hideComponent` | `removeComponent` | `hasComponent`, `ownComponent`, `ownComponents` |
| Wasm | `entity-set-component`, with `none` to hide | `entity-remove-component` | `entity-has-component`, `entity-own-component`, `entity-own-component-count`, `entity-own-component-name` |
| Internal | `giveComponent` of `MobActor` and `ServerPlayer`, with `"null"` to hide | `takeComponentBack` | `MobActor::getComponent`, `getOwnComponents` |

### Blocks for one player

A plugin can show a block to one player, such as a glass wall around the spawn during a fight. The world keeps its own
block and nobody else sees the other one. The player's movement follows what it is shown: it is stopped by the glass
instead of being pulled back. The real block returns with `resetBlock`, and by itself when the server sends it again: it
changes, the player clicks or breaks it, or its chunk leaves the view:

```cpp
player.sendBlock({10, 64, 10}, "minecraft:glass");
player.sendBlock({10, 65, 10}, "minecraft:oak_log", R"({"pillar_axis":"x"})");
player.resetBlock({10, 64, 10});
```

| Language | Show | Put back |
|---|---|---|
| C | `playerSendBlock` | `playerResetBlock` |
| C++, Java | `Player.sendBlock`, `sendBlockAtLayer` | `Player.resetBlock` |
| Wasm | `player-send-block` | `player-reset-block` |
| Internal | `BlockActionHandler::sendBlockTo` | `BlockActionHandler::resetBlockFor` |

An `UpdateBlock` or `UpdateSubChunkBlocks` packet sent with `sendPacket` is followed the same way.

### Hit immunity

A hit leaves its target immune for 10 ticks: meanwhile only a stronger hit lands, for the difference. The damage event
says how long this hit leaves it, for players and mobs alike, and a plugin can change it; `Entity` reads and sets what is
left of the last one. 0 is no immunity:

```cpp
events().on<falcon::EntityDamageEvent>([](falcon::EntityDamageEvent &event) {
    event.setImmunityTicks(8);
});

player.entity().setImmunityTicks(0);
```

| Language | On the damage event | On an entity or a player |
|---|---|---|
| C | `eventImmunityTicks`, `eventSetImmunityTicks` | `entityImmunityTicks`, `entitySetImmunityTicks` |
| C++, Java | `EntityDamageEvent.immunityTicks`, `setImmunityTicks` | `Entity.immunityTicks`, `setImmunityTicks` |
| Wasm | `event-immunity-ticks`, `event-set-immunity-ticks` | `entity-immunity-ticks`, `entity-set-immunity-ticks` |
| Internal | `mImmunityTicks` of `ActorDamageBeforeEvent` | `Actor::getNoDamageTicks`, `setNoDamageTicks` |

### Messages in each player's language

A plugin gives the server its texts once per language, then sends a key and parameters: each player reads the message in
their own language. A parameter is a text or another message. The texts are the content of a `.lang` file; a language
without the text falls back to its main variant, then to `en_US`. The server's `languages` folder goes before a plugin's
texts, so an administrator can reword them:

```cpp
translations().add("en_US", "factions.joined=%1$s joined %2$s\nfactions.created=Faction %1$s created\n");
translations().add("fr_FR", "factions.joined=%1$s a rejoint %2$s\nfactions.created=Faction %1$s créée\n");

using falcon::Translatable;
falcon::Server::broadcastTranslated(Translatable::server("factions.joined", {player.name(), "Reds"}));
player.sendTranslated(Translatable::vanilla("commands.give.successRecipient",
                                            {Translatable::vanilla("item.apple.name"), "3"}));
std::string title = Translatable::server("factions.created", {"Reds"}).translate(player.language());
```

`server` keys are translated by the server, `vanilla` keys by the client. In C and Wasm a message is a flat list of parts,
the key first and then its parameters (`FalconMessagePart`, `message-part`).

| Language | Texts | Send | As text |
|---|---|---|---|
| C | `registerTranslations` | `playerSendTranslated`, `senderSendTranslated`, `broadcastTranslated` | `translate` |
| C++, Java | `translations().add` | `Player.sendTranslated`, `CommandContext.replyTranslated`, `Server.broadcastTranslated` | `Translatable.translate` |
| Wasm | `register-translations` | `player-send-translated`, `sender-send-translated`, `broadcast-translated` | `translate` |
| Internal | `Localization::openSource`, `registerSource` | `ServerPlayer::sendTranslatable`, `CommandOrigin::sendTranslatable`, `ServerNetworkHandler::broadcastTranslated` | `Localization::resolveTranslatable` |

### Channels

A channel is a named audience: a faction, a team, the staff. A message sent to it reaches the players that hold its
permission and the ones the plugin adds. The server keeps the list of players of each channel, so sending only walks that
list. A player can also chat in a channel, away from the public chat:

```cpp
permissions().add("factions.12.chat", falcon::PermissionDefault::False);
channels().add("factions:12", "factions.12.chat", "[Reds] ");

player.setPermission("factions.12.chat", true);
channels().send("factions:12", "The base is under attack!");
channels().sendTranslated("factions:12", Translatable::server("factions.joined", {player.name(), "Reds"}));

commands().add("f", "Faction chat", "/f chat", [](falcon::CommandContext &context) {
    std::optional<falcon::Player> sender = context.player();
    return sender && sender->setChatChannel(sender->chatChannel().empty() ? "factions:12" : "");
}, falcon::CommandPermission::Any);
```

A player who loses the permission while chatting there never talks to everybody by mistake: the next message is not sent,
they are told, and their chat is public again. `PlayerChatEvent` comes for channels too, and its `channel` names the one:
a plugin that copies the chat elsewhere, to Discord for example, has to look at it.

| Language | Channel | Players | Send | Chat in it |
|---|---|---|---|---|
| C | `registerChannel`, `unregisterChannel`, `channelCount`, `channelName` | `channelAddPlayer`, `channelRemovePlayer`, `channelHasPlayer` | `channelSendMessage`, `channelSendTranslated` | `playerSetChatChannel`, `playerChatChannel`, `eventChatChannel` |
| C++, Java | `channels().add`, `remove`, `names` | `addPlayer`, `removePlayer`, `hasPlayer` | `send`, `sendTranslated` | `Player.setChatChannel`, `chatChannel`, `PlayerChatEvent.channel` |
| Wasm | `register-channel`, `unregister-channel`, `channel-count`, `channel-name` | `channel-add-player`, `channel-remove-player`, `channel-has-player` | `channel-send-message`, `channel-send-translated` | `player-set-chat-channel`, `player-chat-channel`, `event-chat-channel` |
| Internal | `ServerNetworkHandler::getChannels`: `add`, `remove`, `names` | `addPlayer`, `removePlayer`, `reaches`, `audience` | `send` | `setChat`, `chatOf`, `mChannel` of `PlayerChatBeforeEvent` |

### Administration

`falcon::Server` reaches the mute and ban lists, the allow list, the server list entry, the tick rate and the other plugins:

```cpp
falcon::Server::mute("Alex", 1800, "Spam"); // 30 minutes, or pass 0 for a permanent mute
if (falcon::Server::isMuted("Alex"))
    falcon::Server::unmute("Alex");
falcon::Server::ban("Griefer", "Breaking the spawn");
falcon::Server::allowListAdd("Friend");
falcon::Server::setMotd("Falcon - event tonight");
if (falcon::Server::tps() < 15.0)
    falcon::Server::broadcast("The server is under load");
for (const std::string &name: falcon::Server::plugins())
    logger().info(name + " " + falcon::Server::pluginVersion(name).value_or("?"));
```

### More events

| Event | Cancellable | Carries |
|---|---|---|
| `PlayerTeleportEvent` | yes | from, to (can change), cause: `command`, `ender_pearl`, `chorus_fruit`, `end_gateway`, `plugin` |
| `PlayerItemUseEvent` | yes | a copy of the held item, for any item used in the air |
| `PlayerBucketFillEvent`, `PlayerBucketEmptyEvent` | yes | the bucket and the block it takes from or fills |
| `PlayerFishEvent` | yes | the hook and the entity it holds, or a caught fish |
| `PlayerArmorChangeEvent` | no | the slot, the new and the previous item |
| `PlayerEmoteEvent` | yes | the emote id |
| `EntityEffectAddEvent` | yes | the effect |
| `EntityHealEvent` | yes | the amount (can change), cause: `heal`, `regeneration`, `self_heal`, `totem` |
| `EntityBreedEvent` | yes | both parents and the baby's type |
| `EntityTameEvent` | yes | the mob and its tamer |
| `EntityMountEvent`, `EntityDismountEvent` | mount only | the rider and the vehicle |
| `EntityTeleportEvent` | yes | from, to (can change), cause: `end_gateway`, `follow_owner`, `plugin` |

World events:

| Event | Cancellable | Carries |
|---|---|---|
| `HopperTransferEvent` | yes | the hopper, the item it moves and whether it pushes or pulls |
| `BlockDispenseEvent` | yes | the dispenser or dropper and the item |
| `BrewEvent` | yes | the brewing stand and its ingredient |
| `AnvilUseEvent` | no | the player, the anvil and the levels it cost |
| `ItemSpawnEvent` | yes | the item and where it appears |
| `PortalCreateEvent` | yes | the nether portal blocks |
| `WorldSaveEvent` | no | the world, before it is written |

```cpp
events().on<falcon::PlayerTeleportEvent>([](falcon::PlayerTeleportEvent &event) {
    if (event.cause() == "ender_pearl" && event.to().y > 200)
        event.cancel();
});
```

### Java plugins

A Java plugin is a Java 22 jar that depends on `falcon-plugin-api` with the `provided` scope:

```xml
<dependency>
    <groupId>io.github.falcon-mc</groupId>
    <artifactId>falcon-plugin-api</artifactId>
    <version>1.2.0</version>
    <scope>provided</scope>
</dependency>
```

```java
package myplugin;

import falcon.api.Plugin;
import falcon.api.event.PlayerJoinEvent;

public final class MyPlugin extends Plugin {
    @Override
    public boolean onEnable() {
        events().on(PlayerJoinEvent.class, event -> {
            event.player().sendMessage("Welcome!");
        });
        return true;
    }
}
```

Put the jar next to a `plugin.json` in `plugins/<name>/`. The manifest uses the `java` runtime, `main` is the
full class name and `jar` defaults to `<name>.jar`:

```json
{
  "name": "MyPlugin",
  "version": "1.0.0",
  "api-version": "1.2.0",
  "main": "myplugin.MyPlugin",
  "runtime": "java",
  "jar": "MyPlugin.jar"
}
```

The server needs Java 22 or newer. It looks for it in `FALCON_JAVA_HOME`, then in `JAVA_HOME`, and passes the
options in `FALCON_JAVA_OPTIONS` (for example `-Xmx1G`) to the virtual machine. All Java plugins share one
virtual machine and one `falcon-plugin-api-<version>.jar`, which the server loads from `plugins/.java/`: keep it
at least as new as the one the plugins were built against and not newer than the server: the server picks the
newest jar its API version allows. Each plugin gets its own class loader, and objects that own native memory, such
as a created `Item`, are `AutoCloseable`. Unsigned C values (counts, ticks, runtime ids) are Java `int` and `long`:
read a runtime id with `Long.toUnsignedString`, and pass no negative tick count (the scheduler refuses one).

A plugin can compile against another plugin's jar (`provided` scope) and call its classes directly, with the
same classes on both sides, as long as it lists that plugin in `depend` or `softdepend`: its class loader then
looks in that plugin's jar before its own, so a class is never loaded twice.

### Wasm plugins

A Wasm plugin is a core WebAssembly module (not a component) built from `wasm/falcon.wit` with `wit-bindgen`:
`examples/wasm/HelloWasm/build.sh` shows the C build with wasi-sdk. `wasm/c/falcon_wasm.h` wraps the common calls
(events, commands, tasks) in plain C callbacks; the generated `falcon_plugin.h` reaches everything else, and the
callbacks the helper doesn't use are weak so a plugin can define its own.

```json
{
  "name": "HelloWasm",
  "version": "1.0.0",
  "runtime": "wasm",
  "main": "HelloWasm.wasm"
}
```

- **Versions.** The imports name the package version, `falcon:plugin@1.2.0`. The server accepts modules built for
  1.0.5 and later of the same major version; a newer module fails to link with the names it misses.
- **Handles.** Players and entities are runtime ids, checked on every call. Levels and items are resources: drop
  them when done. Items an event or a handler gives are only valid during that call.
- **Sandbox.** Each plugin has its own store. `server.properties` sets `wasm-plugin-memory-mb` (64),
  `wasm-plugin-fuel` (instructions per call into the plugin, 10000000) and `wasm-plugin-disk-mb` (64, checked every
  few seconds: over it the data folder turns read-only). WASI sees only the plugin's data folder, at `/`; standard
  output and error go to the server log. There are no threads, so no `runAsync`.
- **Traps.** A bad pointer or length, invalid UTF-8, a NaN or infinite coordinate, an unknown enum value, running
  out of fuel or a trap in the plugin's own code stops the plugin for good: the server logs why, drops its event
  subscriptions, tasks and services, and never calls it again.

### Internal plugins

`falcon_add_internal_plugin` builds the library against one server release. It adds the server's include
directories, links against the server executable and compiles in the server's build identity. Every Falcon
release publishes the matching SDK, `FalconSDK-<platform>.tar.gz`:

```cmake
falcon_add_internal_plugin(MyPlugin MyPlugin.cpp)
```

```cpp
#include "World/Level/Block/BlockClassRegistry.h"
#include "World/Level/Block/SaplingBlock.h"

#include <falcon/internal/InternalPlugin.hpp>

namespace myplugin {
    class CustomSaplingBlock : public SaplingBlock {
    public:
        using SaplingBlock::SaplingBlock;

        static bool matches(const std::string &identifier) {
            return SaplingBlock::matches(identifier);
        }
    };

    FALCON_REGISTER_BLOCK(CustomSaplingBlock, 10);

    class MyPlugin : public falcon::internal::Plugin {
    public:
        bool onEnable() override {
            subscribe(getServer().getEventBus().after().mPlayerJoin, [](PlayerJoinAfterEvent &event) {
                event.mPlayer.sendMessage("Welcome!");
            });
            return true;
        }
    };
}

FALCON_INTERNAL_PLUGIN(myplugin::MyPlugin)
```

The manifest uses the `internal` runtime and needs no `api-version`:

```json
{
  "name": "MyPlugin",
  "version": "1.0.0",
  "main": "MyPlugin",
  "runtime": "internal"
}
```

Register classes with the macros or in `onLoad`: the server applies them after every plugin has loaded, and
removes them when the plugin is disabled. The library itself stays loaded until the server exits.

On Windows the plugin imports its symbols from `FalconServer.exe`, so the server executable must keep that
name.

## Building

Only CMake 3.16+ and a C++17 compiler are required. The example plugins are built when the project is the
top level project (`FALCON_PLUGIN_API_BUILD_EXAMPLES`).

```
cmake -B build -G Ninja
cmake --build build
```

Internal plugins are built against one server release, with the compiler named in the SDK's `README.txt`.
Extract the `FalconSDK-<platform>.tar.gz` of that release and point `FALCON_SDK_DIR` at it:

```
cmake -B build -G Ninja -DFALCON_SDK_DIR=/path/to/FalconSDK-linux -DFALCON_PLUGIN_API_BUILD_INTERNAL_EXAMPLES=ON
cmake --build build
```

For a server built from source with `FALCON_EXPORT_SYMBOLS` (on by default), point `FALCON_BUILD_DIR` at its
build directory instead, or build the plugins inside the server's build tree with
`-DFALCON_BUILD_INTERNAL_PLUGINS=ON`.

The Java artifact and its example need JDK 22 and Maven. The bindings are generated from `falcon_api.h` on every
build, and the build fails when the artifact version does not match the API version of that header:

```
mvn -B -f java/pom.xml install
mvn -B -f examples/java/HelloPlugin/pom.xml package
```

## Related repositories

- [Falcon](https://github.com/Falcon-MC/Falcon) - the server
- [Falcon.Protocol](https://github.com/Falcon-MC/Falcon/tree/dev/Falcon.Protocol) - packets and network types
- [Falcon.Network](https://github.com/Falcon-MC/Falcon/tree/dev/Falcon.Network) - RakNet and NetherNet transport

## Licensing information

Falcon Plugin API is licensed under the [GNU Lesser General Public License v3.0](LICENSE), which supplements
the [GNU General Public License v3.0](COPYING). Plugins can use it under any license, as long as changes to
the API itself stay under the same license.

Falcon is not affiliated with Mojang. All brands and trademarks belong to their respective owners.
