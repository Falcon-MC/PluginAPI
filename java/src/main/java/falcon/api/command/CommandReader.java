package falcon.api.command;

import java.util.Optional;

/** Turns what was typed for a parameter into its value. */
@FunctionalInterface
public interface CommandReader<T> {
    /** Empty refuses the line: the reader tells the sender why, or answers {@link CommandInput#refuse}. */
    Optional<T> read(CommandInput input);
}
