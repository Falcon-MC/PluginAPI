package falcon.api.command;

/** Asked once the arguments of a branch are read and before it runs. */
@FunctionalInterface
public interface CommandRule {
    /** False refuses the line: the rule tells the sender why. */
    boolean allows(CommandContext context);
}
