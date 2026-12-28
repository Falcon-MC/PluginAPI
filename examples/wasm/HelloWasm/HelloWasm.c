#include "falcon_branches.h"

#include <stdio.h>
#include <stdlib.h>
#include <time.h>

struct cooldown {
    falcon_player player;
    time_t ready;
};

static void welcome(void) {
    falcon_player player;
    if (falcon_event_player(&player))
        falcon_send(player, "Welcome! This message comes from WebAssembly.");
}

static bool hello(int argc, const char *const *argv) {
    falcon_reply("Hello from WebAssembly!");
    return true;
}

/* a parameter type of this plugin: <wait: duration> in the text of a branch, its value in seconds */
static bool readDuration(const char *text, void *value) {
    char *unit = NULL;
    const long count = strtol(text, &unit, 10);
    const int scale = *unit == 's' ? 1 : *unit == 'm' ? 60 : *unit == 'h' ? 3600 : 0;
    if (scale == 0 || unit[1] != '\0' || count <= 0 || count > 999999) {
        falcon_reply("This is not a duration: write 30s, 5m or 2h");
        return false;
    }
    *(int64_t *) value = (int64_t) count * scale;
    return true;
}

/* a rule of this plugin: a player waits this many seconds between two uses of the branch */
static bool cooldown(const falcon_call *call, void *data) {
    static struct cooldown *players;
    static size_t playerCount;
    falcon_player player;
    if (!falcon_sender_player(&player))
        return true;

    const time_t now = time(NULL);
    size_t index = 0;
    while (index < playerCount && players[index].player != player)
        index++;
    if (index < playerCount && players[index].ready > now) {
        char message[64];
        snprintf(message, sizeof(message), "Wait %ds before using this again", (int) (players[index].ready - now));
        falcon_reply(message);
        return false;
    }
    if (index == playerCount) {
        struct cooldown *larger = realloc(players, (playerCount + 1) * sizeof(*players));
        if (larger == NULL)
            return false;
        players = larger;
        playerCount++;
    }
    players[index] = (struct cooldown){player, now + *(const int *) data};
    return true;
}

static void replyForEach(const falcon_call *call, const char *text) {
    const falcon_player *targets;
    const uint32_t count = falcon_arg_players(call, "targets", &targets);
    for (uint32_t index = 0; index < count; index++) {
        char name[64];
        char message[320];
        snprintf(message, sizeof(message), "%s %s", falcon_player_name(targets[index], name, sizeof(name)), text);
        falcon_reply(message);
    }
}

static bool give(const falcon_call *call) {
    char text[64];
    snprintf(text, sizeof(text), "gets %d %s", (int) falcon_arg_int(call, "amount", 1),
             falcon_arg_text(call, "kit", ""));
    replyForEach(call, text);
    return true;
}

static bool addWait(const falcon_call *call) {
    char text[64];
    snprintf(text, sizeof(text), "waits %d seconds more", (int) *(const int64_t *) falcon_arg_value(call, "wait"));
    replyForEach(call, text);
    return true;
}

static bool ban(const falcon_call *call) {
    char text[256];
    snprintf(text, sizeof(text), "gets no more kits: %s", falcon_arg_text(call, "reason", "no reason"));
    replyForEach(call, text);
    return true;
}

static bool list(const falcon_call *call) {
    falcon_reply("Kits: starter, builder");
    return true;
}

bool falcon_enable(void) {
    falcon_on(FALCON_EVENT_PLAYER_JOIN, welcome);
    falcon_command("hellowasm", "Answers from a WebAssembly plugin", hello);

    static int seconds = 30;
    falcon_command_type("duration", FALCON_COMMAND_PARAM_STRING, sizeof(int64_t), readDuration);
    falcon_branched("kit", "Gives kits", FALCON_PLUGIN_TYPES_COMMAND_PERMISSION_ANY);
    falcon_branch_rule(falcon_branch("kit", "<targets: target> give <kit: starter|builder> [amount: int]", give),
                       cooldown, &seconds);
    falcon_branch("kit", "<targets: target> add <wait: duration>", addWait);
    falcon_branch_permission(falcon_branch("kit", "<targets: target> ban [reason: message]", ban), "kit.ban");
    falcon_branch("kit", "list", list);

    falcon_log("HelloWasm is enabled");
    return true;
}
