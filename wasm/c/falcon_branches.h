#ifndef FALCON_BRANCHES_H
#define FALCON_BRANCHES_H

/* commands written as the player types them, one function per branch: the first branch that fits the line runs

       falcon_branched("kit", "Gives kits", FALCON_PLUGIN_TYPES_COMMAND_PERMISSION_ANY);
       falcon_branch("kit", "<targets: target> give <kit: starter|builder> [amount: int]", give);

   A word is typed as it is, <name: type> is a parameter and [name: type] one that may be left out. The types are int,
   float, bool, string, message (the rest of the line), target, item, block_pos, the choices a|b|c and those the plugin
   adds with falcon_command_type.

   Memory: every text given at registration is copied. What a call gives, texts, players and values, belongs to the
   helper and is freed when the handler returns: copy what must stay. */

#include "falcon_wasm.h"

/* the line being run, only valid inside its handler and its rules */
typedef struct falcon_call falcon_call;

typedef struct falcon_branch_entry falcon_branch_entry;

typedef bool (*falcon_branch_handler)(const falcon_call *call);

/* asked once the arguments are read and before the handler; answers the sender itself when it returns false */
typedef bool (*falcon_branch_rule_handler)(const falcon_call *call, void *data);

/* writes the value of text; answers the sender itself, or with falcon_refuse, when it returns false */
typedef bool (*falcon_type_reader)(const char *text, void *value);

/* a command that takes branches; for a permission node, call falcon_command_permission after it */
bool falcon_branched(const char *name, const char *description, falcon_plugin_types_command_permission_t level);

/* NULL, with the reason in the server log, for a text that is not valid, an unknown type or command */
falcon_branch_entry *falcon_branch(const char *command, const char *text, falcon_branch_handler handler);

/* hides the branch from the players without the node, and refuses it to them; false for a NULL branch */
bool falcon_branch_permission(falcon_branch_entry *branch, const char *node);

/* data is handed to the rule as it is and must live as long as the plugin; false for a NULL branch */
bool falcon_branch_rule(falcon_branch_entry *branch, falcon_branch_rule_handler rule, void *data);

/* a parameter type of this plugin, added before the branches that use it. shown: the FALCON_COMMAND_PARAM_* value the
   client shows, one word long; size: bytes of its value */
bool falcon_command_type(const char *name, uint32_t shown, size_t size, falcon_type_reader reader);

/* the same, shown as a list of choices, the only words the server lets through */
bool falcon_command_choices(const char *name, const char *const *values, uint32_t count, size_t size,
                            falcon_type_reader reader);

/* the game's syntax error at the argument a type reader is given; always false */
bool falcon_refuse(void);

/* The arguments by the name of their parameter. fallback is for an optional parameter left out; a name the branch does
   not have, or of another type, is written to the server log and gives the fallback too. */
bool falcon_arg_given(const falcon_call *call, const char *name);

int64_t falcon_arg_int(const falcon_call *call, const char *name, int64_t fallback);

double falcon_arg_float(const falcon_call *call, const char *name, double fallback);

bool falcon_arg_bool(const falcon_call *call, const char *name, bool fallback);

/* a string, a message, a choice in lower case, or the identifier of an item */
const char *falcon_arg_text(const falcon_call *call, const char *name, const char *fallback);

/* how many players a target gives: a name, @s or @a, at least one; 0 when it was left out */
uint32_t falcon_arg_players(const falcon_call *call, const char *name, const falcon_player **players);

/* a new stack, which the caller owns; false when it was left out */
bool falcon_arg_item(const falcon_call *call, const char *name, uint32_t count, falcon_plugin_items_own_item_t *item);

/* false when it was left out */
bool falcon_arg_block_pos(const falcon_call *call, const char *name, falcon_plugin_types_block_pos_t *position);

/* the value a type of this plugin wrote, NULL when it was left out */
const void *falcon_arg_value(const falcon_call *call, const char *name);

#endif
