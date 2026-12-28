package falcon.api.command;

import falcon.api.Server;
import falcon.api.internal.FalconAbi;
import falcon.api.internal.Interop;
import falcon.api.internal.PluginContext;
import falcon.api.internal.Upcalls;

import java.lang.foreign.Arena;
import java.lang.foreign.MemorySegment;
import java.lang.foreign.ValueLayout;
import java.lang.invoke.MethodHandles;
import java.util.ArrayList;
import java.util.List;
import java.util.Objects;

public final class Commands {
    private static final MemorySegment DISPATCH =
            Upcalls.stub(MethodHandles.lookup(), "dispatch", FalconAbi.COMMAND_HANDLER);

    private final PluginContext mContext;
    private final CommandTypes mTypes;

    public Commands(PluginContext context, Server server) {
        mContext = context;
        mTypes = new CommandTypes(server);
    }

    /** A command made of branches, for operators. The server keeps it: the object itself may go away. */
    public BranchedCommand create(String name, String description) {
        return create(name, description, CommandPermission.OPERATOR);
    }

    public BranchedCommand create(String name, String description, CommandPermission permission) {
        return create(name, description, permission, "", null);
    }

    /** A command hidden from the players without the permission node, and refused to them. */
    public BranchedCommand create(String name, String description, String node) {
        return create(name, description, CommandPermission.ANY, node, null);
    }

    /**
     * A command whose branches are the {@link Command} methods of an object. Its class says who may run it with
     * {@link Permission}; without one it is for operators. More branches can be added to the result.
     *
     * @throws IllegalArgumentException when a text does not go with its method
     */
    public BranchedCommand register(String name, String description, Object command) {
        Permission permission = command.getClass().getAnnotation(Permission.class);
        return permission == null ? create(name, description, CommandPermission.OPERATOR, "", command)
                : create(name, description, CommandPermission.ANY, permission.value(), command);
    }

    public BranchedCommand register(String name, String description, CommandPermission permission, Object command) {
        if (command.getClass().isAnnotationPresent(Permission.class)) {
            throw new IllegalArgumentException(command.getClass().getSimpleName()
                                               + " has a @Permission: register it without a CommandPermission");
        }
        return create(name, description, permission, "", command);
    }

    /**
     * Adds a parameter type to the branches of this plugin, before the commands that use it: {@code name} is what their
     * text says, as in {@code <time: name>}, and {@code shown} what the client shows and completes.
     */
    public <T> void addType(Class<T> valueType, String name, CommandParamType shown, CommandReader<T> reader) {
        switch (shown) {
            case ENUM, MESSAGE, JSON, RAWTEXT ->
                    throw new IllegalArgumentException("The command type " + name + " cannot be shown as " + shown);
            default -> mTypes.add(valueType, name, shown, List.of(), reader);
        }
    }

    /** A parameter type the client shows as a list of choices, the only words the server lets through. */
    public <T> void addType(Class<T> valueType, String name, List<String> values, CommandReader<T> reader) {
        if (values.isEmpty()) {
            throw new IllegalArgumentException("The command type " + name + " has no values");
        }
        mTypes.add(valueType, name, CommandParamType.ENUM, values, reader);
    }

    // methods: the object that carries the branches, null for a command without one
    private BranchedCommand create(String name, String description, CommandPermission permission, String node,
                                   Object methods) {
        BranchedCommand branched = new BranchedCommand(this, mContext, mTypes, name);
        List<BranchedCommand.Branch> branches = methods == null ? List.of() : branched.branchesOf(methods);
        add(name, description, "/" + name, context -> {
            if (node.isEmpty() || context.hasPermission(node)) {
                return branched.run(context);
            }
            branched.replyNoPermission(context);
            return false;
        }, permission);
        if (!node.isEmpty()) {
            setPermission(name, node);
        }
        branches.forEach(branched::add);
        return branched;
    }

    public boolean add(String name, String description, String usage, CommandHandler handler) {
        return add(name, description, usage, handler, CommandPermission.OPERATOR);
    }

    public boolean add(String name, String description, String usage, CommandHandler handler,
                       CommandPermission permission) {
        Objects.requireNonNull(handler, "handler");
        MemorySegment userData = Upcalls.register(new Registration(mContext, handler));
        try (Arena arena = Arena.ofConfined()) {
            MemorySegment descriptor = arena.allocate(FalconAbi.CommandDescriptor.LAYOUT);
            descriptor.set(ValueLayout.ADDRESS, FalconAbi.CommandDescriptor.NAME, Interop.text(arena, name));
            descriptor.set(ValueLayout.ADDRESS, FalconAbi.CommandDescriptor.DESCRIPTION,
                    Interop.text(arena, description));
            descriptor.set(ValueLayout.ADDRESS, FalconAbi.CommandDescriptor.USAGE, Interop.text(arena, usage));
            descriptor.set(ValueLayout.JAVA_INT, FalconAbi.CommandDescriptor.PERMISSION, permission.value());
            descriptor.set(ValueLayout.ADDRESS, FalconAbi.CommandDescriptor.HANDLER, DISPATCH);
            descriptor.set(ValueLayout.ADDRESS, FalconAbi.CommandDescriptor.USER_DATA, userData);

            boolean added = Interop.api().registerCommand(mContext.handle(), descriptor) != 0;
            if (!added) {
                Upcalls.release(userData, Registration.class);
            }
            return added;
        }
    }

    /**
     * Adds a typed signature to a command of this plugin; the client shows it and completes its arguments. The handler
     * still receives the arguments as text, one per word. The first overload replaces the default one.
     */
    public boolean addOverload(String command, List<CommandParameter> parameters) {
        try (Arena arena = Arena.ofConfined()) {
            long size = FalconAbi.CommandParameter.LAYOUT.byteSize();
            MemorySegment array = arena.allocate(FalconAbi.CommandParameter.LAYOUT, Math.max(parameters.size(), 1));
            for (int index = 0; index < parameters.size(); index++) {
                CommandParameter parameter = parameters.get(index);
                MemorySegment entry = array.asSlice(index * size, size);
                MemorySegment values = arena.allocate(ValueLayout.ADDRESS, Math.max(parameter.values().size(), 1));
                for (int value = 0; value < parameter.values().size(); value++) {
                    values.setAtIndex(ValueLayout.ADDRESS, value, Interop.text(arena, parameter.values().get(value)));
                }
                entry.set(ValueLayout.ADDRESS, FalconAbi.CommandParameter.NAME, Interop.text(arena, parameter.name()));
                entry.set(ValueLayout.JAVA_INT, FalconAbi.CommandParameter.TYPE, parameter.type().value());
                entry.set(ValueLayout.JAVA_INT, FalconAbi.CommandParameter.OPTIONAL, parameter.optional() ? 1 : 0);
                entry.set(ValueLayout.ADDRESS, FalconAbi.CommandParameter.VALUES, values);
                entry.set(ValueLayout.JAVA_INT, FalconAbi.CommandParameter.VALUE_COUNT, parameter.values().size());
            }
            return Interop.api().commandAddOverload(mContext.handle(), Interop.text(arena, command), array,
                    parameters.size()) != 0;
        }
    }

    /**
     * The node a sender needs for a command of this plugin: without it the client is not shown it and the server
     * refuses the line. An empty one takes it off.
     */
    public boolean setPermission(String command, String node) {
        return setPermission(command, node, -1);
    }

    /** The node of one overload, counted from 0 in the order they were added. */
    public boolean setPermission(String command, String node, int overload) {
        try (Arena arena = Arena.ofConfined()) {
            return Interop.api().commandSetPermission(mContext.handle(), Interop.text(arena, command), overload,
                    Interop.text(arena, node)) != 0;
        }
    }

    /**
     * Sets the other names a command of this plugin answers to, in place of the ones set before.
     */
    public boolean setAliases(String command, List<String> aliases) {
        try (Arena arena = Arena.ofConfined()) {
            MemorySegment names = arena.allocate(ValueLayout.ADDRESS, Math.max(aliases.size(), 1));
            for (int index = 0; index < aliases.size(); index++) {
                names.setAtIndex(ValueLayout.ADDRESS, index, Interop.text(arena, aliases.get(index)));
            }
            return Interop.api().commandSetAliases(mContext.handle(), Interop.text(arena, command), names,
                    aliases.size()) != 0;
        }
    }

    /**
     * Runs a command line, without the slash, as the server console.
     */
    public boolean execute(String commandLine) {
        try (Arena arena = Arena.ofConfined()) {
            return Interop.api().serverExecuteCommand(Interop.text(arena, commandLine)) != 0;
        }
    }

    private static int dispatch(MemorySegment sender, MemorySegment arguments, int argumentCount,
                                MemorySegment userData) {
        try {
            Registration registration = Upcalls.target(userData, Registration.class);
            if (registration == null) {
                return 0;
            }

            int count = Math.max(argumentCount, 0);
            MemorySegment array = arguments.reinterpret(ValueLayout.ADDRESS.byteSize() * count);
            List<String> values = new ArrayList<>(count);
            for (int index = 0; index < count; index++) {
                values.add(Interop.string(array.getAtIndex(ValueLayout.ADDRESS, index)));
            }

            CommandContext context = new CommandContext(registration.context(), sender, values);
            String where = "A command handler threw an exception";
            return registration.context().test(where, () -> registration.handler().handle(context)) ? 1 : 0;
        } catch (Throwable ignored) {
            return 0;
        }
    }

    private record Registration(PluginContext context, CommandHandler handler) {
    }
}
