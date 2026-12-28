package falcon.examples.hello.commands;

import falcon.api.Player;
import falcon.api.command.CommandContext;
import falcon.api.command.CommandRule;

import java.time.Duration;
import java.time.Instant;
import java.util.HashMap;
import java.util.Map;
import java.util.Optional;

public final class CooldownRule implements CommandRule {
    private final int mSeconds;
    private final Map<String, Instant> mReady = new HashMap<>();

    public CooldownRule(int seconds) {
        mSeconds = seconds;
    }

    CooldownRule(Cooldown cooldown) {
        this(cooldown.value());
    }

    @Override
    public boolean allows(CommandContext context) {
        Optional<Player> player = context.player();
        if (player.isEmpty()) {
            return true;
        }

        Instant now = Instant.now();
        Instant ready = mReady.getOrDefault(player.get().uuid(), now);
        if (ready.isAfter(now)) {
            long left = Duration.between(now, ready).plusMillis(999).toSeconds();
            context.reply("Wait " + left + "s before using this again");
            return false;
        }
        mReady.put(player.get().uuid(), now.plusSeconds(mSeconds));
        return true;
    }
}
