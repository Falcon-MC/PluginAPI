package falcon.examples.hello.commands;

import falcon.api.command.CommandAttribute;

import java.lang.annotation.ElementType;
import java.lang.annotation.Retention;
import java.lang.annotation.RetentionPolicy;
import java.lang.annotation.Target;

/** An attribute of this plugin: a player waits this many seconds between two uses of a branch. */
@CommandAttribute(CooldownRule.class)
@Retention(RetentionPolicy.RUNTIME)
@Target(ElementType.METHOD)
public @interface Cooldown {
    int value();
}
