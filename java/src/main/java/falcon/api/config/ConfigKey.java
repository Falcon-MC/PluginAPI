package falcon.api.config;

import java.lang.annotation.ElementType;
import java.lang.annotation.Retention;
import java.lang.annotation.RetentionPolicy;
import java.lang.annotation.Target;

/** The label of a component of a record a {@link ConfigFile} reads. Without one, the key is the component's name. */
@Retention(RetentionPolicy.RUNTIME)
@Target(ElementType.RECORD_COMPONENT)
public @interface ConfigKey {
    /** The key, "objective.type" to go through a map; empty for the component's name. */
    String value() default "";

    /** Written above the key. */
    String description() default "";

    /** The file may not have it: a list or a map is then empty, and a record has its own fallbacks. */
    boolean optional() default false;

    /** The value of a text, number or boolean the file does not have. Empty for none: see {@link #optional}. */
    String fallback() default "";

    /** The lowest number, on a list the lowest of each item. */
    double min() default Double.NEGATIVE_INFINITY;

    double max() default Double.POSITIVE_INFINITY;

    /** The texts it takes, on a list those of each item. */
    String[] choices() default {};
}
