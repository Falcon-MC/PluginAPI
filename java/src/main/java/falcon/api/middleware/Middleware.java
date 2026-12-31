package falcon.api.middleware;

import falcon.api.event.EventPriority;

import java.util.Objects;

/** Work to finish before a player goes on, given to {@link Middlewares#add}. */
public final class Middleware {
    private final String mName;
    private final MiddlewareStep mStep;
    private final int[] mPackets;
    private final MiddlewareHandler mHandler;
    private EventPriority mPriority = EventPriority.NORMAL;
    private boolean mOnce;
    private boolean mWhileLoading;
    private boolean mWhileSpawned = true;

    private Middleware(String name, MiddlewareStep step, int[] packets, MiddlewareHandler handler) {
        mName = Objects.requireNonNull(name, "name");
        mStep = step;
        mPackets = packets;
        mHandler = Objects.requireNonNull(handler, "handler");
    }

    /** Holds the login: the account is checked and has no resource packs yet. */
    public static Middleware beforeLogin(String name, MiddlewareHandler handler) {
        return new Middleware(name, MiddlewareStep.LOGIN, new int[0], handler);
    }

    /** Holds the player on the loading screen: what it loads is there in PlayerJoinEvent. */
    public static Middleware beforeSpawn(String name, MiddlewareHandler handler) {
        return new Middleware(name, MiddlewareStep.SPAWN, new int[0], handler);
    }

    /** Holds the packets with these ids. */
    public static Middleware onPackets(String name, MiddlewareHandler handler, int... packets) {
        return new Middleware(name, MiddlewareStep.PACKET, packets.clone(), handler);
    }

    public Middleware priority(EventPriority priority) {
        mPriority = Objects.requireNonNull(priority, "priority");
        return this;
    }

    /** A single time for each session, for packets. */
    public Middleware once() {
        mOnce = true;
        return this;
    }

    /** Which players a packet is held for: those still loading the world, those in it. */
    public Middleware during(boolean loading, boolean spawned) {
        if (!loading && !spawned) {
            throw new IllegalArgumentException("A middleware needs a state to run in");
        }
        mWhileLoading = loading;
        mWhileSpawned = spawned;
        return this;
    }

    String name() {
        return mName;
    }

    MiddlewareStep step() {
        return mStep;
    }

    int[] packets() {
        return mPackets;
    }

    MiddlewareHandler handler() {
        return mHandler;
    }

    EventPriority priority() {
        return mPriority;
    }

    boolean runsOnce() {
        return mOnce;
    }

    boolean whileLoading() {
        return mWhileLoading;
    }

    boolean whileSpawned() {
        return mWhileSpawned;
    }
}
