package falcon.api.event;

import falcon.api.Item;
import falcon.api.Player;
import falcon.api.internal.PluginContext;

import java.lang.foreign.MemorySegment;

/** A player edits a book and quill. */
public final class PlayerEditBookEvent extends Event {
    PlayerEditBookEvent(PluginContext context, MemorySegment handle) {
        super(context, handle);
    }

    public Player player() {
        return eventPlayer();
    }

    /** A copy of the book before the edit. */
    public Item book() {
        return eventItem();
    }

    /** The book after the edit. Borrowed for the event. */
    public Item result() {
        return eventResult();
    }

    public void setResult(Item item) {
        eventSetResult(item);
    }

    /** The edit: 0 replace page, 1 add page, 2 delete page, 3 swap pages, 4 sign. */
    public int action() {
        return (int) eventAmount();
    }

    /** The page edited. */
    public int page() {
        return eventChunkX();
    }

    /** The other page of a swap. */
    public int secondaryPage() {
        return eventChunkZ();
    }
}
