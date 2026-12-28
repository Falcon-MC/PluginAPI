package falcon.api.command;

import java.util.Map;
import java.util.NoSuchElementException;
import java.util.Optional;

/**
 * The values of a branch by the name of their parameter, of the types {@link Command} lists: an {@code int} is an
 * Integer and a {@code float} a Double.
 */
public final class CommandArguments {
    // the value null: an optional parameter left out
    private final Map<String, Object> mValues;

    CommandArguments(Map<String, Object> values) {
        mValues = values;
    }

    public <T> T get(String name) {
        T value = value(name);
        if (value == null) {
            throw new NoSuchElementException("The optional parameter " + name + " was left out: read it with optional");
        }
        return value;
    }

    public <T> Optional<T> optional(String name) {
        return Optional.ofNullable(value(name));
    }

    @SuppressWarnings("unchecked")
    private <T> T value(String name) {
        if (!mValues.containsKey(name)) {
            throw new NoSuchElementException("The branch has no parameter " + name);
        }
        return (T) mValues.get(name);
    }
}
