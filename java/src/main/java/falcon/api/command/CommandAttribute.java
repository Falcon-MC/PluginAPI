package falcon.api.command;

import java.lang.annotation.ElementType;
import java.lang.annotation.Retention;
import java.lang.annotation.RetentionPolicy;
import java.lang.annotation.Target;

/**
 * Makes an annotation of a plugin an attribute of its branches: a rule asked before the method runs. The rule is
 * created once for each branch, by its constructor that takes the annotation or by the one without parameters. The
 * annotation needs {@code @Retention(RetentionPolicy.RUNTIME)}: without it Java drops it, and the rule with it.
 */
@Retention(RetentionPolicy.RUNTIME)
@Target(ElementType.ANNOTATION_TYPE)
public @interface CommandAttribute {
    Class<? extends CommandRule> value();
}
