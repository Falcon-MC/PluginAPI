package falcon.api.command;

import java.util.Optional;

/** What was typed for one parameter of a branch. */
public final class CommandInput {
    private final CommandContext mContext;
    private final String mCommand;
    private final CommandPart mPart;
    private final int mFirst;

    CommandInput(CommandContext context, String command, CommandPart part, int first) {
        mContext = context;
        mCommand = command;
        mPart = part;
        mFirst = first;
    }

    public CommandContext context() {
        return mContext;
    }

    public String text() {
        return mContext.arguments().get(mFirst);
    }

    /** Shows the game's syntax error at this argument. */
    public <T> Optional<T> refuse() {
        BranchedCommand.replySyntaxError(mContext, mCommand, mFirst);
        return Optional.empty();
    }

    CommandPart part() {
        return mPart;
    }

    int first() {
        return mFirst;
    }

    boolean isGiven() {
        return mFirst < mContext.arguments().size();
    }
}
