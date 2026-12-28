package falcon.api.command;

@FunctionalInterface
public interface BranchHandler {
    boolean handle(CommandContext context, CommandArguments arguments);
}
