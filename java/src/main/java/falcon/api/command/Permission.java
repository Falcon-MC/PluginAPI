package falcon.api.command;

import java.lang.annotation.ElementType;
import java.lang.annotation.Retention;
import java.lang.annotation.RetentionPolicy;
import java.lang.annotation.Target;

/**
 * The permission node a branch needs, or on the class the whole command in place of its {@link CommandPermission}.
 * Without it the client is not shown the branch and the line is refused. An operator holds a node nobody gave another
 * default with {@code permissions().add}.
 */
@Retention(RetentionPolicy.RUNTIME)
@Target({ElementType.METHOD, ElementType.TYPE})
public @interface Permission {
    String value();
}
