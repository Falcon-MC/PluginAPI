#include "falcon_branches.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { WORLD_LIMIT = 30000000, ERROR_CONTEXT = 10, MAX_ERROR = 512 };

enum kind {
    KIND_INT,
    KIND_FLOAT,
    KIND_BOOL,
    KIND_TEXT,
    KIND_MESSAGE,
    KIND_PLAYERS,
    KIND_ITEM,
    KIND_BLOCK_POS,
    KIND_CUSTOM,
};

struct choices {
    char **values;
    uint32_t count;
};

struct type {
    char *name;
    enum kind kind;
    uint32_t shown;
    // of an enum parameter
    struct choices choices;
    size_t size;
    falcon_type_reader reader;
};

struct part {
    char *name;
    bool word;
    bool optional;
    // choices written in the text belong to the part, those of a type to the type
    struct type type;
};

struct rule {
    falcon_branch_rule_handler handler;
    void *data;
};

struct falcon_branch_entry {
    struct command *command;
    struct part *parts;
    uint32_t partCount;
    // empty for everyone who may run the command
    char *node;
    struct rule *rules;
    uint32_t ruleCount;
    falcon_branch_handler handler;
    int32_t overload;
};

struct command {
    char *name;
    falcon_branch_entry **branches;
    uint32_t branchCount;
    // branches the server was given
    int32_t overloads;
};

struct value {
    bool given;
    int64_t integer;
    double number;
    char *text;
    falcon_player *players;
    uint32_t playerCount;
    falcon_plugin_types_block_pos_t position;
    void *custom;
};

struct falcon_call {
    const falcon_branch_entry *branch;
    // one per part, words included
    struct value *values;
};

static struct command **commands;
static uint32_t commandCount;
static struct type *types;
static uint32_t typeCount;

// the line being run: commands run on the main thread, one inside another at most
static struct {
    const char *command;
    int argc;
    const char *const *argv;
    int argument;
} running;

static bool grow(void **array, uint32_t count, size_t size) {
    void *larger = realloc(*array, (count + 1) * size);
    if (larger == NULL)
        return false;
    *array = larger;
    return true;
}

static char *copyRange(const char *text, size_t length) {
    char *copy = malloc(length + 1);
    if (copy != NULL) {
        memcpy(copy, text, length);
        copy[length] = '\0';
    }
    return copy;
}

static char *copyText(const char *text) {
    return copyRange(text, strlen(text));
}

static char lower(char character) {
    return character >= 'A' && character <= 'Z' ? (char) (character - 'A' + 'a') : character;
}

static bool sameWord(const char *left, const char *right) {
    while (*left != '\0' && lower(*left) == lower(*right)) {
        left++;
        right++;
    }
    return *left == *right;
}

static bool readInteger(const char *text, int64_t *out) {
    const bool negative = *text == '-';
    if (*text == '-' || *text == '+')
        text++;
    if (*text == '\0')
        return false;
    int64_t value = 0;
    for (; *text != '\0'; text++) {
        const int digit = *text - '0';
        // counted below zero: the lowest value has no opposite
        if (digit < 0 || digit > 9 || value < (INT64_MIN + digit) / 10)
            return false;
        value = value * 10 - digit;
    }
    if (!negative && value == INT64_MIN)
        return false;
    *out = negative ? value : -value;
    return true;
}

static bool readNumber(const char *text, double *out) {
    if (*text == '\0' || strspn(text, "+-.0123456789") != strlen(text))
        return false;
    char *end = NULL;
    *out = strtod(text, &end);
    return *end == '\0' && end != text && __builtin_isfinite(*out);
}

// ~ counts from origin
static bool readCoordinate(const char *text, int32_t origin, int32_t *out) {
    const bool relative = *text == '~';
    int64_t value = 0;
    if ((!relative || text[1] != '\0') && !readInteger(relative ? text + 1 : text, &value))
        return false;
    if (value < -2LL * WORLD_LIMIT || value > 2LL * WORLD_LIMIT)
        return false;
    value += relative ? origin : 0;
    if (value < -WORLD_LIMIT || value > WORLD_LIMIT)
        return false;
    *out = (int32_t) value;
    return true;
}

static void replyKey(const char *key, const char *const *parameters, uint32_t count) {
    falcon_plugin_messages_message_part_t parts[4];
    parts[0].kind = FALCON_PLUGIN_MESSAGES_MESSAGE_PART_KIND_CLIENT_KEY;
    parts[0].parameter_count = count;
    falcon_plugin_string_set(&parts[0].text, key);
    for (uint32_t index = 0; index < count; index++) {
        parts[index + 1].kind = FALCON_PLUGIN_MESSAGES_MESSAGE_PART_KIND_TEXT;
        parts[index + 1].parameter_count = 0;
        falcon_plugin_string_set(&parts[index + 1].text, parameters[index]);
    }
    struct {
        falcon_plugin_messages_message_part_t *ptr;
        size_t len;
    } message = {parts, count + 1};
    falcon_plugin_commands_sender_send_translated((void *) &message);
}

static void replyNoPermission(const char *command) {
    replyKey("commands.generic.error.permissions", &command, 1);
}

// the game's syntax error: ten characters on each side of the argument, none when it is missing
static void replySyntaxError(int argument) {
    size_t size = strlen(running.command) + 3;
    for (int index = 0; index < running.argc; index++)
        size += strlen(running.argv[index]) + 1;
    char *before = calloc(1, size);
    char *after = calloc(1, size);
    if (before != NULL && after != NULL) {
        strcat(strcpy(before, "/"), running.command);
        for (int index = 0; index < running.argc; index++) {
            if (index != argument)
                strcat(strcat(index < argument ? before : after, " "), running.argv[index]);
        }
        const bool missing = argument >= running.argc;
        if (!missing)
            strcat(before, " ");
        const size_t length = strlen(before);
        if (strlen(after) > ERROR_CONTEXT)
            after[ERROR_CONTEXT] = '\0';
        const char *parameters[] = {before + (length > ERROR_CONTEXT ? length - ERROR_CONTEXT : 0),
                                    missing ? "" : running.argv[argument], after};
        replyKey("commands.generic.syntax", parameters, 3);
    }
    free(before);
    free(after);
}

bool falcon_refuse(void) {
    if (running.command != NULL)
        replySyntaxError(running.argument);
    return false;
}

static struct command *findCommand(const char *name) {
    for (uint32_t index = 0; index < commandCount; index++) {
        if (strcmp(commands[index]->name, name) == 0)
            return commands[index];
    }
    return NULL;
}

static bool addType(struct type type, const char *name) {
    for (uint32_t index = 0; index < typeCount; index++) {
        if (strcmp(types[index].name, name) == 0)
            return false;
    }
    type.name = copyText(name);
    if (type.name == NULL || !grow((void **) &types, typeCount, sizeof(*types)))
        return false;
    types[typeCount++] = type;
    return true;
}

static void addOwnTypes(void) {
    if (typeCount > 0)
        return;
    addType((struct type){.kind = KIND_INT, .shown = FALCON_COMMAND_PARAM_INT}, "int");
    addType((struct type){.kind = KIND_FLOAT, .shown = FALCON_COMMAND_PARAM_FLOAT}, "float");
    addType((struct type){.kind = KIND_BOOL, .shown = FALCON_COMMAND_PARAM_BOOL}, "bool");
    addType((struct type){.kind = KIND_TEXT, .shown = FALCON_COMMAND_PARAM_STRING}, "string");
    addType((struct type){.kind = KIND_MESSAGE, .shown = FALCON_COMMAND_PARAM_MESSAGE}, "message");
    addType((struct type){.kind = KIND_PLAYERS, .shown = FALCON_COMMAND_PARAM_TARGET}, "target");
    addType((struct type){.kind = KIND_ITEM, .shown = FALCON_COMMAND_PARAM_STRING}, "item");
    addType((struct type){.kind = KIND_BLOCK_POS, .shown = FALCON_COMMAND_PARAM_BLOCK_POSITION}, "block_pos");
}

static bool addPluginType(const char *name, struct type type) {
    addOwnTypes();
    if (*name == '\0' || strpbrk(name, " <>[]|") != NULL || !addType(type, name)) {
        char message[MAX_ERROR];
        snprintf(message, sizeof(message), "The command type \"%s\" is taken or not a valid name", name);
        falcon_error(message);
        return false;
    }
    return true;
}

bool falcon_command_type(const char *name, uint32_t shown, size_t size, falcon_type_reader reader) {
    if (shown > FALCON_COMMAND_PARAM_TARGET) {
        falcon_error("A command type is shown as one word: an int, a float, a string, a bool or a target");
        return false;
    }
    return addPluginType(name, (struct type){.kind = KIND_CUSTOM, .shown = shown, .size = size, .reader = reader});
}

bool falcon_command_choices(const char *name, const char *const *values, uint32_t count, size_t size,
                            falcon_type_reader reader) {
    struct choices choices = {calloc(count, sizeof(char *)), count};
    if (count == 0 || choices.values == NULL)
        return false;
    for (uint32_t index = 0; index < count; index++) {
        choices.values[index] = copyText(values[index]);
        if (choices.values[index] == NULL)
            return false;
    }
    return addPluginType(name, (struct type){.kind = KIND_CUSTOM, .shown = FALCON_COMMAND_PARAM_ENUM,
                                             .choices = choices, .size = size, .reader = reader});
}

static bool runCommand(void *data, int argc, const char *const *argv);

bool falcon_branched(const char *name, const char *description, falcon_plugin_types_command_permission_t level) {
    addOwnTypes();
    struct command *command = calloc(1, sizeof(*command));
    if (command == NULL || (command->name = copyText(name)) == NULL
        || !grow((void **) &commands, commandCount, sizeof(*commands))
        || !falcon_command_with(name, description, level, runCommand, command)) {
        if (command != NULL)
            free(command->name);
        free(command);
        return false;
    }
    commands[commandCount++] = command;
    return true;
}

static void trim(const char **begin, const char **end) {
    while (*begin < *end && **begin == ' ')
        (*begin)++;
    while (*end > *begin && (*end)[-1] == ' ')
        (*end)--;
}

static char *trimmed(const char *begin, const char *end) {
    trim(&begin, &end);
    return copyRange(begin, (size_t) (end - begin));
}

static bool splitChoices(const char *text, struct choices *out) {
    while (true) {
        const char *end = strchr(text, '|');
        char *value = trimmed(text, end == NULL ? text + strlen(text) : end);
        if (value == NULL || !grow((void **) &out->values, out->count, sizeof(char *)))
            return false;
        out->values[out->count++] = value;
        if (end == NULL)
            return true;
        text = end + 1;
    }
}

// the next piece of the text, taken off its front; what is wrong with it, or NULL
static const char *parsePart(const char **text, const falcon_branch_entry *branch, struct part *part, char *detail) {
    const char open = **text;
    if (open != '<' && open != '[') {
        const size_t length = strcspn(*text, " ");
        part->word = true;
        part->name = copyRange(*text, length);
        *text += length;
        if (part->name == NULL)
            return "no memory left";
        if (strpbrk(part->name, "<>[]:|") != NULL)
            return "a word holds one of < > [ ] : |";
        part->type.shown = FALCON_COMMAND_PARAM_ENUM;
        part->type.choices = (struct choices){&part->name, 1};
    } else {
        const char *end = strchr(*text, open == '<' ? '>' : ']');
        const char *colon = strchr(*text, ':');
        if (end == NULL || colon == NULL || colon > end)
            return "a parameter is written <name: type> or [name: type]";
        part->optional = open == '[';
        part->name = trimmed(*text + 1, colon);
        char *type = trimmed(colon + 1, end);
        *text = end + 1;
        if (part->name == NULL || type == NULL)
            return "no memory left";
        if (*part->name == '\0' || *type == '\0')
            return "a parameter needs a name and a type";
        snprintf(detail, MAX_ERROR / 2, " \"%s\" of the parameter \"%s\"", type, part->name);
        if (strchr(type, '|') != NULL) {
            part->type = (struct type){.kind = KIND_TEXT, .shown = FALCON_COMMAND_PARAM_ENUM};
            if (!splitChoices(type, &part->type.choices))
                return "no memory left";
        } else {
            uint32_t index = 0;
            while (index < typeCount && strcmp(types[index].name, type) != 0)
                index++;
            free(type);
            if (index == typeCount)
                return "unknown command type";
            part->type = types[index];
        }
        for (uint32_t index = 0; index < branch->partCount; index++) {
            if (!branch->parts[index].word && strcmp(branch->parts[index].name, part->name) == 0)
                return "two parameters have the same name";
        }
    }

    detail[0] = '\0';
    const struct part *last = branch->partCount == 0 ? NULL : &branch->parts[branch->partCount - 1];
    if (last != NULL && !last->word && last->type.kind == KIND_MESSAGE)
        return "a message takes the rest of the line: nothing may follow it";
    if (last != NULL && last->optional && !part->optional)
        return "only optional parameters may follow an optional one";
    return NULL;
}

static bool addOverload(const falcon_branch_entry *branch) {
    falcon_plugin_commands_command_parameter_t *parameters = calloc(branch->partCount + 1, sizeof(*parameters));
    falcon_plugin_string_t **values = calloc(branch->partCount + 1, sizeof(*values));
    bool ready = parameters != NULL && values != NULL;
    for (uint32_t index = 0; ready && index < branch->partCount; index++) {
        const struct part *part = &branch->parts[index];
        const struct choices *choices = &part->type.choices;
        // the name of a word is also its only choice; the array of a moved part is not where it was
        char *const *names = part->word ? &part->name : choices->values;
        values[index] = calloc(choices->count + 1, sizeof(**values));
        ready = values[index] != NULL;
        for (uint32_t value = 0; ready && value < choices->count; value++)
            falcon_plugin_string_set(&values[index][value], names[value]);
        falcon_plugin_string_set(&parameters[index].name, part->name);
        parameters[index].kind = part->type.shown;
        parameters[index].optional = part->optional;
        parameters[index].values.ptr = values[index];
        parameters[index].values.len = choices->count;
    }

    falcon_plugin_string_t name;
    falcon_plugin_string_set(&name, branch->command->name);
    struct {
        falcon_plugin_commands_command_parameter_t *ptr;
        size_t len;
    } list = {parameters, branch->partCount};
    const bool added = ready && falcon_plugin_commands_command_add_overload(&name, (void *) &list);

    for (uint32_t index = 0; values != NULL && index < branch->partCount; index++)
        free(values[index]);
    free(values);
    free(parameters);
    return added;
}

falcon_branch_entry *falcon_branch(const char *command, const char *text, falcon_branch_handler handler) {
    falcon_branch_entry *branch = calloc(1, sizeof(*branch));
    char detail[MAX_ERROR / 2] = "";
    const char *wrong = NULL;
    if (branch == NULL)
        return NULL;
    branch->command = findCommand(command);
    branch->handler = handler;
    if (branch->command == NULL)
        wrong = "falcon_branched did not make this command";

    for (const char *rest = text + strspn(text, " "); wrong == NULL && *rest != '\0'; rest += strspn(rest, " ")) {
        struct part part = {0};
        wrong = parsePart(&rest, branch, &part, detail);
        if (wrong == NULL && !grow((void **) &branch->parts, branch->partCount, sizeof(part)))
            wrong = "no memory left";
        if (wrong == NULL)
            branch->parts[branch->partCount++] = part;
    }
    if (wrong == NULL && !grow((void **) &branch->command->branches, branch->command->branchCount, sizeof(branch)))
        wrong = "no memory left";
    if (wrong == NULL && !addOverload(branch))
        wrong = "the server refused it";
    if (wrong != NULL) {
        char message[MAX_ERROR];
        snprintf(message, sizeof(message), "/%s, branch \"%s\": %s%s", command, text, wrong, detail);
        falcon_error(message);
        // the plugin is wrong, not the player: what was read of the text is left where it is
        return NULL;
    }

    branch->overload = branch->command->overloads++;
    branch->command->branches[branch->command->branchCount++] = branch;
    return branch;
}

bool falcon_branch_permission(falcon_branch_entry *branch, const char *node) {
    char *copy = branch == NULL ? NULL : copyText(node);
    if (copy == NULL)
        return false;
    free(branch->node);
    branch->node = copy;

    falcon_plugin_string_t command;
    falcon_plugin_string_t permission;
    falcon_plugin_string_set(&command, branch->command->name);
    falcon_plugin_string_set(&permission, node);
    return falcon_plugin_commands_command_set_permission(&command, branch->overload, &permission);
}

bool falcon_branch_rule(falcon_branch_entry *branch, falcon_branch_rule_handler rule, void *data) {
    if (branch == NULL || !grow((void **) &branch->rules, branch->ruleCount, sizeof(*branch->rules)))
        return false;
    branch->rules[branch->ruleCount++] = (struct rule){rule, data};
    return true;
}

static bool readPlayers(const char *text, struct value *value) {
    falcon_player player;
    if (strcmp(text, "@a") == 0) {
        const uint32_t count = falcon_plugin_server_online_player_count();
        value->players = calloc(count + 1, sizeof(player));
        for (uint32_t index = 0; value->players != NULL && index < count; index++) {
            if (falcon_plugin_server_online_player(index, &player))
                value->players[value->playerCount++] = player;
        }
    } else {
        falcon_plugin_string_t name;
        falcon_plugin_string_set(&name, text);
        const bool found = strcmp(text, "@s") == 0 ? falcon_sender_player(&player)
                                                   : falcon_plugin_server_find_player(&name, &player);
        value->players = found ? malloc(sizeof(player)) : NULL;
        if (value->players != NULL)
            value->players[value->playerCount++] = player;
    }
    if (value->playerCount == 0)
        replyKey("commands.generic.noTargetMatch", NULL, 0);
    return value->playerCount > 0;
}

static bool readItem(const char *text) {
    falcon_plugin_string_t identifier;
    falcon_plugin_items_own_item_t item;
    falcon_plugin_string_set(&identifier, text);
    if (!falcon_plugin_items_item_create(&identifier, 1, &item)) {
        replyKey("commands.give.item.notFound", &text, 1);
        return false;
    }
    falcon_plugin_types_item_drop_own(item);
    return true;
}

static bool readPosition(int first, falcon_plugin_types_block_pos_t *position) {
    falcon_player player;
    falcon_plugin_types_entity_t entity;
    falcon_plugin_types_vec3_t origin = {0, 0, 0};
    if (falcon_sender_player(&player) && falcon_plugin_players_player_entity(player, &entity))
        falcon_plugin_entities_entity_position(entity, &origin);
    return (readCoordinate(running.argv[first], (int32_t) __builtin_floor(origin.x), &position->x)
            && readCoordinate(running.argv[first + 1], (int32_t) __builtin_floor(origin.y), &position->y)
            && readCoordinate(running.argv[first + 2], (int32_t) __builtin_floor(origin.z), &position->z))
           || falcon_refuse();
}

static char *restOfLine(int first) {
    falcon_plugin_string_t rest;
    if (!falcon_plugin_commands_sender_argument_text((uint32_t) first, &rest))
        return NULL;
    char *copy = copyRange((const char *) rest.ptr, rest.len);
    falcon_plugin_string_free(&rest);
    return copy;
}

static bool readValue(const struct part *part, int first, struct value *value) {
    const char *text = running.argv[first];
    running.argument = first;
    value->given = true;
    switch (part->type.kind) {
        case KIND_INT:
            return readInteger(text, &value->integer) || falcon_refuse();
        case KIND_FLOAT:
            return readNumber(text, &value->number) || falcon_refuse();
        case KIND_BOOL:
            value->integer = sameWord(text, "true");
            return true;
        case KIND_MESSAGE:
            value->text = restOfLine(first);
            return value->text != NULL;
        case KIND_PLAYERS:
            return readPlayers(text, value);
        case KIND_BLOCK_POS:
            return readPosition(first, &value->position);
        case KIND_CUSTOM:
            value->custom = calloc(1, part->type.size + 1);
            return value->custom != NULL && part->type.reader(text, value->custom);
        default:
            value->text = copyText(text);
            if (value->text == NULL)
                return false;
            // a choice reads the same whatever was typed
            for (char *character = value->text; part->type.choices.count > 0 && *character != '\0'; character++)
                *character = lower(*character);
            return part->type.kind != KIND_ITEM || readItem(text);
    }
}

// arguments the parameter takes, 0 when they do not fit it
static int taken(const struct part *part, int first) {
    const char *text = running.argv[first];
    int64_t integer;
    double number;
    switch (part->type.shown) {
        case FALCON_COMMAND_PARAM_ENUM:
            if (part->word)
                return sameWord(text, part->name);
            for (uint32_t index = 0; index < part->type.choices.count; index++) {
                if (sameWord(text, part->type.choices.values[index]))
                    return 1;
            }
            return 0;
        case FALCON_COMMAND_PARAM_INT:
            return readInteger(text, &integer);
        case FALCON_COMMAND_PARAM_FLOAT:
            return readNumber(text, &number);
        case FALCON_COMMAND_PARAM_BOOL:
            return sameWord(text, "true") || sameWord(text, "false");
        case FALCON_COMMAND_PARAM_MESSAGE:
            return running.argc - first;
        case FALCON_COMMAND_PARAM_BLOCK_POSITION:
            return first + 3 <= running.argc ? 3 : 0;
        default:
            return 1;
    }
}

// whether the whole line fits; next: where it stopped, starts: the argument of each part, -1 when left out
static bool fits(const falcon_branch_entry *branch, int *next, int *starts) {
    *next = 0;
    for (uint32_t index = 0; index < branch->partCount; index++) {
        const struct part *part = &branch->parts[index];
        const int count = *next < running.argc ? taken(part, *next) : 0;
        if (count == 0 && !(part->optional && *next >= running.argc))
            return false;
        starts[index] = count == 0 ? -1 : *next;
        *next += count;
    }
    return *next == running.argc;
}

static bool runBranch(const falcon_branch_entry *branch, const int *starts) {
    struct value *values = calloc(branch->partCount + 1, sizeof(*values));
    bool ready = values != NULL;
    for (uint32_t index = 0; ready && index < branch->partCount; index++) {
        if (!branch->parts[index].word && starts[index] >= 0)
            ready = readValue(&branch->parts[index], starts[index], &values[index]);
    }

    const falcon_call call = {branch, values};
    for (uint32_t index = 0; ready && index < branch->ruleCount; index++)
        ready = branch->rules[index].handler(&call, branch->rules[index].data);
    const bool handled = ready && branch->handler(&call);

    for (uint32_t index = 0; values != NULL && index < branch->partCount; index++) {
        free(values[index].text);
        free(values[index].players);
        free(values[index].custom);
    }
    free(values);
    return handled;
}

static bool holds(const char *node) {
    falcon_plugin_string_t text;
    falcon_plugin_string_set(&text, node);
    return falcon_plugin_commands_sender_has_permission(&text);
}

static bool runCommand(void *data, int argc, const char *const *argv) {
    const struct command *command = data;
    running.command = command->name;
    running.argc = argc;
    running.argv = argv;

    int furthest = 0;
    bool refused = false;
    for (uint32_t index = 0; index < command->branchCount; index++) {
        const falcon_branch_entry *branch = command->branches[index];
        int *starts = calloc(branch->partCount + 1, sizeof(*starts));
        if (starts == NULL)
            return false;
        int next = 0;
        const bool fitting = fits(branch, &next, starts);
        const bool held = branch->node == NULL || holds(branch->node);
        if (fitting && held) {
            const bool handled = runBranch(branch, starts);
            free(starts);
            running.command = NULL;
            return handled;
        }
        free(starts);
        refused |= fitting;
        if (held && next > furthest)
            furthest = next;
    }

    if (refused)
        replyNoPermission(command->name);
    else
        replySyntaxError(furthest);
    running.command = NULL;
    return false;
}

static const struct value *argument(const falcon_call *call, const char *name, uint32_t kinds) {
    for (uint32_t index = 0; index < call->branch->partCount; index++) {
        const struct part *part = &call->branch->parts[index];
        if (part->word || strcmp(part->name, name) != 0)
            continue;
        if ((kinds & 1u << part->type.kind) != 0)
            return &call->values[index];
        break;
    }
    char message[MAX_ERROR];
    snprintf(message, sizeof(message), "/%s has no parameter \"%s\" of the type it was read as",
             call->branch->command->name, name);
    falcon_error(message);
    static const struct value none;
    return &none;
}

bool falcon_arg_given(const falcon_call *call, const char *name) {
    return argument(call, name, ~0u)->given;
}

int64_t falcon_arg_int(const falcon_call *call, const char *name, int64_t fallback) {
    const struct value *value = argument(call, name, 1u << KIND_INT);
    return value->given ? value->integer : fallback;
}

double falcon_arg_float(const falcon_call *call, const char *name, double fallback) {
    const struct value *value = argument(call, name, 1u << KIND_FLOAT);
    return value->given ? value->number : fallback;
}

bool falcon_arg_bool(const falcon_call *call, const char *name, bool fallback) {
    const struct value *value = argument(call, name, 1u << KIND_BOOL);
    return value->given ? value->integer != 0 : fallback;
}

const char *falcon_arg_text(const falcon_call *call, const char *name, const char *fallback) {
    const struct value *value = argument(call, name, 1u << KIND_TEXT | 1u << KIND_MESSAGE | 1u << KIND_ITEM);
    return value->given ? value->text : fallback;
}

uint32_t falcon_arg_players(const falcon_call *call, const char *name, const falcon_player **players) {
    const struct value *value = argument(call, name, 1u << KIND_PLAYERS);
    *players = value->players;
    return value->playerCount;
}

bool falcon_arg_item(const falcon_call *call, const char *name, uint32_t count, falcon_plugin_items_own_item_t *item) {
    const struct value *value = argument(call, name, 1u << KIND_ITEM);
    if (!value->given)
        return false;
    falcon_plugin_string_t identifier;
    falcon_plugin_string_set(&identifier, value->text);
    return falcon_plugin_items_item_create(&identifier, count, item);
}

bool falcon_arg_block_pos(const falcon_call *call, const char *name, falcon_plugin_types_block_pos_t *position) {
    const struct value *value = argument(call, name, 1u << KIND_BLOCK_POS);
    if (value->given)
        *position = value->position;
    return value->given;
}

const void *falcon_arg_value(const falcon_call *call, const char *name) {
    return argument(call, name, 1u << KIND_CUSTOM)->custom;
}
