package falcon.examples.hello.commands;

import falcon.api.Player;
import falcon.api.Plugin;
import falcon.api.command.Command;
import falcon.api.command.CommandContext;
import falcon.api.command.CommandInput;
import falcon.api.command.CommandParamType;
import falcon.api.command.CommandPermission;
import falcon.api.command.Permission;

import java.time.Duration;
import java.util.List;
import java.util.Optional;
import java.util.regex.Matcher;
import java.util.regex.Pattern;

public final class KitCommand {
    private static final Pattern DURATION = Pattern.compile("([1-9]\\d{0,5})([smh])");

    public static void registerTo(Plugin plugin) {
        // a parameter type of this plugin: <wait: duration> in the text of a branch
        plugin.commands().addType(Duration.class, "duration", CommandParamType.STRING, KitCommand::readDuration);

        plugin.commands().register("kit", "Gives kits", CommandPermission.ANY, new KitCommand())
                .branch("list", (context, arguments) -> {
                    context.reply("Kits: starter, builder");
                    return true;
                });

        // the same writing without a class
        plugin.commands().create("coin", "Flips a coin", CommandPermission.ANY)
                .branch("flip [times: int]", (context, arguments) -> {
                    int times = arguments.<Integer>optional("times").orElse(1);
                    context.reply("Flipped " + times + " times");
                    return true;
                }, new CooldownRule(5))
                .branch("bet <side: heads|tails>", (context, arguments) -> {
                    String side = arguments.get("side");
                    context.reply("You bet on " + side);
                    return true;
                });
    }

    @Command("<targets: target> give <kit: starter|builder> [amount: int]")
    @Cooldown(30)
    private boolean give(CommandContext context, List<Player> targets, String kit, Optional<Integer> amount) {
        for (Player target : targets) {
            context.reply(target.name() + " gets " + amount.orElse(1) + " " + kit);
        }
        return true;
    }

    @Command("<targets: target> add <wait: duration>")
    private boolean addWait(CommandContext context, List<Player> targets, Duration wait) {
        for (Player target : targets) {
            context.reply(target.name() + " waits " + wait.toSeconds() + " seconds more");
        }
        return true;
    }

    /** Hidden from the players without the node. */
    @Command("<targets: target> ban [reason: message]")
    @Permission("kit.ban")
    private boolean ban(CommandContext context, List<Player> targets, Optional<String> reason) {
        for (Player target : targets) {
            context.reply(target.name() + " gets no more kits" + reason.map(text -> ": " + text).orElse(""));
        }
        return true;
    }

    private static Optional<Duration> readDuration(CommandInput input) {
        Matcher matcher = DURATION.matcher(input.text());
        if (!matcher.matches()) {
            input.context().reply("\"" + input.text() + "\" is not a duration: write 30s, 5m or 2h");
            return Optional.empty();
        }
        long count = Long.parseLong(matcher.group(1));
        return Optional.of(switch (matcher.group(2)) {
            case "h" -> Duration.ofHours(count);
            case "m" -> Duration.ofMinutes(count);
            default -> Duration.ofSeconds(count);
        });
    }
}
