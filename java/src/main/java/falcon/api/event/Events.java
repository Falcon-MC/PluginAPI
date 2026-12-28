package falcon.api.event;

import falcon.api.internal.FalconAbi;
import falcon.api.internal.Interop;
import falcon.api.internal.PluginContext;
import falcon.api.internal.Upcalls;

import java.lang.foreign.MemorySegment;
import java.lang.invoke.MethodHandles;
import java.util.Objects;
import java.util.function.Consumer;

public final class Events {
    private static final MemorySegment DISPATCH =
            Upcalls.stub(MethodHandles.lookup(), "dispatch", FalconAbi.EVENT_HANDLER);

    private final PluginContext mContext;

    public Events(PluginContext context) {
        mContext = context;
    }

    public <T extends Event> long on(Class<T> type, Consumer<? super T> handler) {
        return on(type, handler, EventPriority.NORMAL, false);
    }

    public <T extends Event> long on(Class<T> type, Consumer<? super T> handler, EventPriority priority) {
        return on(type, handler, priority, false);
    }

    public <T extends Event> long on(Class<T> type, Consumer<? super T> handler, EventPriority priority,
                                     boolean ignoreCancelled) {
        Objects.requireNonNull(handler, "handler");
        if (type == CustomEvent.class) {
            // custom events are matched by name: an unnamed subscription would never fire
            throw new IllegalArgumentException("Subscribe to custom events with services().on(name, handler)");
        }
        EventType<T> eventType = EventType.of(type);
        return mContext.subscribe(new Subscription<>(mContext, eventType, handler),
                token -> Interop.api().subscribe(mContext.handle(), eventType.id(), priority.value(),
                        ignoreCancelled ? 1 : 0, DISPATCH, token));
    }

    /** Ends a standard or custom event subscription of this plugin on the server thread. */
    public void off(long subscription) {
        mContext.unsubscribe(subscription);
    }

    private static void dispatch(MemorySegment event, MemorySegment userData) {
        try {
            Interop.releaseCollected();
            Subscription<?> subscription = Upcalls.target(userData, Subscription.class);
            if (subscription != null) {
                subscription.fire(event);
            }
        } catch (Throwable ignored) {
        }
    }

    private record Subscription<T extends Event>(PluginContext context, EventType<T> type,
                                                 Consumer<? super T> handler) {
        void fire(MemorySegment event) {
            context.guard("An event handler threw an exception", () -> handler.accept(type.create(context, event)));
        }
    }
}
