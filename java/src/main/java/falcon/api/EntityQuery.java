package falcon.api;

/**
 * What {@link Level#queryEntities} matches; empty strings leave a filter out. The location is only read for the
 * radius (negative for no limit) and the sort; a limit of 0 keeps every match.
 */
public record EntityQuery(String type, String family, String tag, String name, Vec3 location, double radius,
                          EntitySort sort, int limit, boolean includeItems) {
    public static EntityQuery all() {
        return new EntityQuery("", "", "", "", new Vec3(0, 0, 0), -1.0, EntitySort.NONE, 0, false);
    }

    public EntityQuery withType(String value) {
        return new EntityQuery(value, family, tag, name, location, radius, sort, limit, includeItems);
    }

    public EntityQuery withFamily(String value) {
        return new EntityQuery(type, value, tag, name, location, radius, sort, limit, includeItems);
    }

    public EntityQuery withTag(String value) {
        return new EntityQuery(type, family, value, name, location, radius, sort, limit, includeItems);
    }

    public EntityQuery withName(String value) {
        return new EntityQuery(type, family, tag, value, location, radius, sort, limit, includeItems);
    }

    public EntityQuery near(Vec3 center, double maxDistance) {
        return new EntityQuery(type, family, tag, name, center, maxDistance, sort, limit, includeItems);
    }

    public EntityQuery sorted(EntitySort value, int count) {
        return new EntityQuery(type, family, tag, name, location, radius, value, count, includeItems);
    }

    public EntityQuery withItems(boolean value) {
        return new EntityQuery(type, family, tag, name, location, radius, sort, limit, value);
    }
}
