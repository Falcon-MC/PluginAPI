package falcon.api.event;

import falcon.api.Item;
import falcon.api.Player;
import falcon.api.internal.PluginContext;

import java.lang.foreign.MemorySegment;
import java.util.List;

public final class CraftItemEvent extends Event {
    CraftItemEvent(PluginContext context, MemorySegment handle) {
        super(context, handle);
    }

    public Player player() {
        return eventPlayer();
    }

    public Item result() {
        return eventItem();
    }

    public int times() {
        return (int) api().eventAmount(mHandle);
    }

    public int recipeId() {
        return (int) eventPreviousAmount();
    }

    /** Input stacks borrowed for the duration of the event. */
    public List<Item> inputs() {
        return eventDrops();
    }

    /** JSON [grid width, recipe width (0 for shapeless), [[slot, count per repetition], ...]]. */
    public String grid() {
        return eventData();
    }
}
