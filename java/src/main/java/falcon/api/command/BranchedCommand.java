package falcon.api.command;

import falcon.api.Translatable;
import falcon.api.internal.FalconAbi;
import falcon.api.internal.PluginContext;

import java.lang.annotation.Annotation;
import java.lang.reflect.Constructor;
import java.lang.reflect.InvocationTargetException;
import java.lang.reflect.Method;
import java.lang.reflect.ParameterizedType;
import java.lang.reflect.Type;
import java.util.ArrayList;
import java.util.Comparator;
import java.util.LinkedHashMap;
import java.util.List;
import java.util.Map;
import java.util.Optional;

/**
 * A command written as the player types it, one function per branch: the first branch that fits the line runs.
 * {@link Commands#create} and {@link Commands#register} make one.
 */
public final class BranchedCommand {
    // characters of the line the game's syntax error shows on each side of the argument
    private static final int ERROR_CONTEXT = 10;

    private final Commands mCommands;
    private final PluginContext mContext;
    private final CommandTypes mTypes;
    private final String mName;
    private final List<Branch> mBranches = new ArrayList<>();
    // branches the server was given
    private int mOverloads;

    record Parameter(CommandPart part, CommandTypes.Entry type, Type wanted, CommandParameter shown) {
    }

    /** node: empty for everyone who may run the command. */
    record Branch(String text, String node, List<Parameter> parameters, List<CommandRule> rules, Body body) {
    }

    @FunctionalInterface
    interface Body {
        boolean run(CommandContext context, Map<String, Object> values);
    }

    BranchedCommand(Commands commands, PluginContext context, CommandTypes types, String name) {
        mCommands = commands;
        mContext = context;
        mTypes = types;
        mName = name;
    }

    /**
     * Adds a branch, its text written as in {@link Command}. The rules are asked in order once the arguments are read.
     */
    public BranchedCommand branch(String text, BranchHandler handler, CommandRule... rules) {
        return branch(text, "", handler, rules);
    }

    /** A branch hidden from the players without the permission node, and refused to them. */
    public BranchedCommand branch(String text, String node, BranchHandler handler, CommandRule... rules) {
        String where = "/" + mName + ", branch \"" + text + "\"";
        add(new Branch(text, node, parameters(where, text, null), List.of(rules),
                (context, values) -> handler.handle(context, new CommandArguments(values))));
        return this;
    }

    /** The branches of the {@link Command} methods of an object, checked but not added yet. */
    List<Branch> branchesOf(Object command) {
        List<Branch> branches = new ArrayList<>();
        for (Method method : command.getClass().getDeclaredMethods()) {
            String where = command.getClass().getSimpleName() + "." + method.getName();
            Command label = method.getAnnotation(Command.class);
            List<CommandRule> rules = rules(where, method);
            Permission permission = method.getAnnotation(Permission.class);
            if (label != null) {
                branches.add(branchOf(where + ", \"" + label.value() + "\"", command, method, label.value(),
                        permission == null ? "" : permission.value(), rules));
            } else if (permission != null || !rules.isEmpty()) {
                throw new IllegalArgumentException(where + " has a permission or an attribute but no @Command");
            }
        }
        if (branches.isEmpty()) {
            throw new IllegalArgumentException(command.getClass().getSimpleName() + " has no @Command method");
        }

        // Java gives the methods of a class in no order: the narrower text goes first, a word before a choice before
        // an int before a string
        branches.sort(Comparator.comparing(BranchedCommand::order).thenComparing(Branch::text));
        return branches;
    }

    private static String order(Branch branch) {
        StringBuilder order = new StringBuilder();
        for (Parameter parameter : branch.parameters()) {
            order.append(parameter.part().isWord() ? '0' : switch (parameter.shown().type()) {
                case ENUM -> '1';
                case BOOL -> '2';
                case INT -> '3';
                case FLOAT -> '4';
                case POSITION, BLOCK_POSITION -> '5';
                case TARGET -> '6';
                case MESSAGE -> '8';
                default -> '7';
            });
        }
        return order.toString();
    }

    private Branch branchOf(String where, Object command, Method method, String text, String node,
                            List<CommandRule> rules) {
        if (method.getReturnType() != boolean.class) {
            throw new IllegalArgumentException(where + ": the method must return a boolean");
        }
        Type[] types = method.getGenericParameterTypes();
        if (types.length == 0 || types[0] != CommandContext.class) {
            throw new IllegalArgumentException(where + ": the first parameter of the method must be a CommandContext");
        }

        List<Parameter> parameters = parameters(where, text, List.of(types).subList(1, types.length));
        method.setAccessible(true);
        return new Branch(text, node, parameters, rules, (context, values) -> {
            List<Object> arguments = new ArrayList<>();
            arguments.add(context);
            for (Parameter parameter : parameters) {
                if (!parameter.part().isWord()) {
                    Object value = values.get(parameter.part().name());
                    arguments.add(parameter.part().optional() ? Optional.ofNullable(value) : value);
                }
            }
            return invoke(where, command, method, arguments);
        });
    }

    private static boolean invoke(String where, Object command, Method method, List<Object> arguments) {
        try {
            return (boolean) method.invoke(command, arguments.toArray());
        } catch (InvocationTargetException exception) {
            throw new IllegalStateException(where + " threw an exception", exception.getCause());
        } catch (IllegalAccessException exception) {
            throw new IllegalStateException(where + " cannot be called", exception);
        }
    }

    private static List<CommandRule> rules(String where, Method method) {
        List<CommandRule> rules = new ArrayList<>();
        for (Annotation annotation : method.getAnnotations()) {
            CommandAttribute attribute = annotation.annotationType().getAnnotation(CommandAttribute.class);
            if (attribute == null) {
                continue;
            }
            Class<? extends CommandRule> type = attribute.value();
            try {
                Constructor<? extends CommandRule> constructor;
                Object[] arguments = {annotation};
                try {
                    constructor = type.getDeclaredConstructor(annotation.annotationType());
                } catch (NoSuchMethodException exception) {
                    constructor = type.getDeclaredConstructor();
                    arguments = new Object[0];
                }
                constructor.setAccessible(true);
                rules.add(constructor.newInstance(arguments));
            } catch (NoSuchMethodException exception) {
                throw new IllegalArgumentException(where + ": " + type.getSimpleName() + " needs a constructor that "
                                                   + "takes @" + annotation.annotationType().getSimpleName()
                                                   + ", or one without parameters");
            } catch (InvocationTargetException exception) {
                throw new IllegalArgumentException(where + ": " + type.getSimpleName() + " could not be created",
                        exception.getCause());
            } catch (ReflectiveOperationException exception) {
                throw new IllegalArgumentException(where + ": " + type.getSimpleName() + " could not be created",
                        exception);
            }
        }
        return rules;
    }

    // wanted: the types of the method after its context, null for a branch without a method
    private List<Parameter> parameters(String where, String text, List<Type> wanted) {
        List<CommandPart> parts;
        try {
            parts = CommandPart.parse(text);
        } catch (IllegalArgumentException exception) {
            throw new IllegalArgumentException(where + ": " + exception.getMessage());
        }

        List<Parameter> parameters = new ArrayList<>();
        int count = 0;
        for (CommandPart part : parts) {
            if (part.isWord()) {
                parameters.add(new Parameter(part, null, null, CommandParameter.choice(part.name(),
                        List.of(part.name()))));
                continue;
            }

            String parameter = where + ", parameter \"" + part.name() + "\"";
            CommandTypes.Entry type = mTypes.of(part);
            if (type == null) {
                throw new IllegalArgumentException(parameter + ": unknown command type \"" + part.type() + "\"");
            }
            if (wanted != null && count >= wanted.size()) {
                throw new IllegalArgumentException(parameter + ": the method has no parameter for it");
            }
            Type given = wanted == null ? type.accepted().getFirst()
                    : checkedType(parameter, part, type, wanted.get(count));
            parameters.add(new Parameter(part, type, given, new CommandParameter(part.name(),
                    type.values().isEmpty() ? type.type() : CommandParamType.ENUM, part.optional(), type.values())));
            count++;
        }
        if (wanted != null && count < wanted.size()) {
            throw new IllegalArgumentException(where + ": the method takes " + wanted.size()
                                               + " parameters after the context, the text has " + count);
        }
        return parameters;
    }

    private static Type checkedType(String parameter, CommandPart part, CommandTypes.Entry type, Type written) {
        Type wanted = written;
        boolean optional = wanted == Optional.class;
        if (wanted instanceof ParameterizedType generic && generic.getRawType() == Optional.class) {
            optional = true;
            wanted = generic.getActualTypeArguments()[0];
        }
        if (optional != part.optional()) {
            throw new IllegalArgumentException(parameter + ": [name: type] goes with Optional, <name: type> without, "
                                               + "the method takes " + written.getTypeName());
        }
        if (wanted instanceof Class<?> plain) {
            wanted = CommandTypes.boxed(plain);
        }
        if (!type.accepts(wanted)) {
            throw new IllegalArgumentException(parameter + ": the type " + part.type() + " gives "
                                               + type.acceptedNames() + ", the method takes " + written.getTypeName());
        }
        return wanted;
    }

    void add(Branch branch) {
        mBranches.add(branch);
        if (!mCommands.addOverload(mName, branch.parameters().stream().map(Parameter::shown).toList())) {
            mContext.log(FalconAbi.LOG_ERROR, "The server refused the branch \"" + branch.text() + "\" of /" + mName);
            return;
        }
        if (!branch.node().isEmpty()) {
            mCommands.setPermission(mName, branch.node(), mOverloads);
        }
        mOverloads++;
    }

    boolean run(CommandContext context) {
        List<String> words = context.arguments();
        int furthest = 0;
        boolean refused = false;
        for (Branch branch : mBranches) {
            boolean held = branch.node().isEmpty() || context.hasPermission(branch.node());
            Map<Parameter, CommandInput> inputs = new LinkedHashMap<>();
            int next = 0;
            boolean fits = true;
            for (Parameter parameter : branch.parameters()) {
                int count = next < words.size() ? taken(parameter.shown(), words, next) : 0;
                if (count == 0 && !(parameter.part().optional() && next >= words.size())) {
                    fits = false;
                    break;
                }
                if (!parameter.part().isWord()) {
                    inputs.put(parameter, new CommandInput(context, mName, parameter.part(), next));
                }
                next += count;
            }
            fits &= next == words.size();
            if (!held) {
                refused |= fits;
                continue;
            }
            if (fits) {
                return run(branch, context, inputs);
            }
            furthest = Math.max(furthest, next);
        }
        if (refused) {
            replyNoPermission(context);
        } else {
            replySyntaxError(context, mName, furthest);
        }
        return false;
    }

    void replyNoPermission(CommandContext context) {
        context.replyTranslated(Translatable.vanilla("commands.generic.error.permissions", mName));
    }

    private static boolean run(Branch branch, CommandContext context, Map<Parameter, CommandInput> inputs) {
        Map<String, Object> values = new LinkedHashMap<>();
        for (Map.Entry<Parameter, CommandInput> entry : inputs.entrySet()) {
            Parameter parameter = entry.getKey();
            Object value = null;
            if (entry.getValue().isGiven()) {
                Optional<?> read = parameter.type().reader().read(entry.getValue(), parameter.wanted());
                if (read.isEmpty()) {
                    return false;
                }
                value = read.get();
            }
            values.put(parameter.part().name(), value);
        }
        for (CommandRule rule : branch.rules()) {
            if (!rule.allows(context)) {
                return false;
            }
        }
        return branch.body().run(context, values);
    }

    // arguments the parameter takes, 0 when they do not fit it
    private static int taken(CommandParameter shown, List<String> words, int first) {
        String word = words.get(first);
        boolean fits = switch (shown.type()) {
            case ENUM -> shown.values().stream().anyMatch(word::equalsIgnoreCase);
            case INT -> CommandTypes.integer(word).isPresent();
            case FLOAT -> CommandTypes.number(word).isPresent();
            case BOOL -> word.equalsIgnoreCase("true") || word.equalsIgnoreCase("false");
            default -> true;
        };
        return switch (shown.type()) {
            case MESSAGE -> words.size() - first;
            case POSITION, BLOCK_POSITION -> first + 3 <= words.size() ? 3 : 0;
            default -> fits ? 1 : 0;
        };
    }

    // the argument past the last one is missing: the error points at the end
    static void replySyntaxError(CommandContext context, String command, int argument) {
        List<String> words = context.arguments();
        String before = "/" + String.join(" ", concat(command, words.subList(0, Math.min(argument, words.size()))));
        String token = "";
        String after = "";
        if (argument < words.size()) {
            before += " ";
            token = words.get(argument);
            for (String word : words.subList(argument + 1, words.size())) {
                after += " " + word;
            }
        }
        context.replyTranslated(Translatable.vanilla("commands.generic.syntax",
                before.substring(Math.max(0, before.length() - ERROR_CONTEXT)), token,
                after.substring(0, Math.min(ERROR_CONTEXT, after.length()))));
    }

    private static List<String> concat(String first, List<String> rest) {
        List<String> all = new ArrayList<>();
        all.add(first);
        all.addAll(rest);
        return all;
    }
}
