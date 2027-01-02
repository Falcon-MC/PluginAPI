# Native service values

A proposal: nothing here is implemented yet.

Plugins call each other through `services()`, with one text as the request and one as the answer. This adds a second
kind of call that passes numbers, texts, arrays and C++ objects as they are. The text call stays as it is.

## Why

Asking an economy plugin whether a player can pay 50 coins takes one name, one integer and a yes or a no. Today:

1. The caller writes them in a text, usually JSON.
2. The server copies the request.
3. The provider parses it, checks the types by hand, then writes its answer as a text.
4. The server copies the answer twice, and the C++ or Java binding once more.
5. The caller parses the answer.

None of that work is the service. It costs the most where services are the most useful: in an event or a task that runs
every tick, for every player.

It is also easy to get wrong. C++ has no JSON parser in this API and neither has Java, so each plugin brings its own or
cuts the text by hand. A name with a quote in it, a decimal comma or a missing field is found at run time, in the
other plugin. A text also ends at its first zero byte: binary data needs base64.

With native values:

- A number stays a number: nothing is written to a text, nothing is parsed.
- The server allocates nothing for a call: it passes a pointer to the values of the caller.
- An array of numbers is passed by address. C++ reads it in place, Java copies it once.
- The type comes with the value, so a wrong one is an empty optional, not a misread text.

## In C++

```cpp
services().provideValues("economy:pay", [this](const falcon::ServiceArguments &arguments) {
    const auto player = arguments.get<std::string_view>(0);
    const auto amount = arguments.get<int64_t>(1);
    return player && amount && pay(*player, *amount);
});

const std::optional<bool> paid = services().call<bool>("economy:pay", "Steve", 50);
```

`call<Result>` names the type of the answer, which keeps it apart from `call(name, request)`. It is empty when there is
no such service, or when the answer has another type.

## In Java

```java
services().provideValues("economy:pay", arguments ->
        pay(arguments.get(0, String.class).orElseThrow(), arguments.integer(1).orElseThrow()));

Optional<Boolean> paid = services().call("economy:pay", Boolean.class, "Steve", 50);
```

Either side can be in either language.

## What can be passed

| Value | C++ | Java |
|---|---|---|
| Nothing | `void` answer | `null` |
| Boolean | `bool` | `Boolean` |
| Integer, 64 bits | every integer type | `Byte` to `Long` |
| Number | `float`, `double` | `Float`, `Double` |
| Text, with its length | `std::string`, `std::string_view` | `String` |
| Array of numbers | `std::vector` and `std::array` of `uint8_t`, `int32_t`, `int64_t`, `float`, `double` | `byte[]`, `int[]`, `long[]`, `float[]`, `double[]` |
| List of texts | `std::vector<std::string>` | `String[]` |
| Object | any other class or STL container, by reference | cannot be read |

An object is the address of the caller's own, valid during the call, with its size and a hash of its type name. The
provider gets `nullptr` when it asks for another type. That catches mistakes, it is not a guarantee: both plugins must
be built with the same compiler, the same standard library and the same definition of the class. Plugins that cannot
promise that use the other values, which do not depend on the compiler.

## In the C API

Two functions at the end of the table:

```c
typedef struct FalconServiceValue {
    uint32_t type;
    /* bytes of a text, elements of an array, size of an object */
    uint32_t count;
    int64_t integer;
    double number;
    const void *data;
} FalconServiceValue;

/* value and what it points to are read before this returns */
typedef void (*FalconServiceReply)(const FalconServiceValue *value, void *replyData);
typedef void (*FalconServiceValueHandler)(const FalconServiceValue *arguments, uint32_t count, FalconServiceReply reply,
                                          void *replyData, void *userData);

int (*registerServiceValues)(FalconPlugin *plugin, const char *name, FalconServiceValueHandler handler,
                             void *userData);
int (*callServiceValues)(const char *name, const FalconServiceValue *arguments, uint32_t count,
                         FalconServiceReply reply, void *replyData);
```

The provider answers by calling `reply` while its values still exist, so the answer needs no storage in the server
either. WebAssembly gets the same two functions and an optional `on-service-values` export; its values are copied in and
out of the sandbox, and objects do not enter it.

## Compatibility

Existing plugins keep working without a rebuild, and both kinds of call reach both kinds of service:

| | Text service | Value service |
|---|---|---|
| **Text call** | as today | the request is one text argument, the answer is written as a text |
| **Value call** | one text is passed as it is, other arguments as a JSON array | native |

Only the two mixed cases convert anything. An object cannot be written as a text: that call finds no service.

## Open questions

- Should objects be there at all? They are the only part that depends on how both plugins were built. Without them, a
  `std::map` or a class has to be passed field by field.
- Is the JSON array of a value call to a text service worth it, or should that call be refused?
- The gain is not measured yet. The implementation should come with the time and the allocations of a call, as text and
  as values, in C++ and in Java.
