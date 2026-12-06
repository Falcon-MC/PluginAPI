package falcon.api;

import java.util.List;

/** A block passes when it is one of the types or has one of the tags; exclude turns that around. */
public record BlockFilter(List<String> types, List<String> tags, boolean exclude) {
    public static final BlockFilter ANY = new BlockFilter(List.of(), List.of(), false);

    public BlockFilter {
        types = List.copyOf(types);
        tags = List.copyOf(tags);
    }
}
