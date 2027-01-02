package falcon.api.service;

@FunctionalInterface
public interface ServiceValueHandler {
    /** Returns null for no value, or one of the types of {@link ServiceArguments#get}. */
    Object handle(ServiceArguments arguments);
}
