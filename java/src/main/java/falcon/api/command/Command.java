package falcon.api.command;

import java.lang.annotation.ElementType;
import java.lang.annotation.Retention;
import java.lang.annotation.RetentionPolicy;
import java.lang.annotation.Target;

/**
 * The branch of a command that runs this method, written as the player types it without the name of the command:
 * {@code @Command("<targets: target> give <kit: starter|builder> [amount: int]")}. A word is typed as it is,
 * {@code <name: type>} is a parameter and {@code [name: type]} one that may be left out.
 *
 * <p>The method returns a boolean and takes the {@link CommandContext}, then one parameter for each of the text:
 * {@code int} is an int or a long, {@code float} a float or a double, {@code bool} a boolean, {@code string},
 * {@code message} (the rest of the line) and the choices {@code a|b|c} a String, {@code target} a {@code List<Player>},
 * {@code item} an {@code Item}, {@code block_pos} a {@code BlockPos}. An optional one is an {@code Optional}. A plugin
 * adds its own types with {@link Commands#addType}.
 */
@Retention(RetentionPolicy.RUNTIME)
@Target(ElementType.METHOD)
public @interface Command {
    String value();
}
