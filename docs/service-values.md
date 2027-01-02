# Service values

Plugins call each other through `services()`. `provide` and `call(name, request)` pass one text each way.
`provideValues` and the `call` that names its result pass numbers, texts, arrays and C++ objects as they are.

## Calling and providing

```cpp
services().provideValues("economy:pay", [this](const falcon::ServiceArguments &arguments) {
    const auto player = arguments.get<std::string_view>(0);
    const auto amount = arguments.get<int64_t>(1);
    return player && amount && pay(*player, *amount);
});

const std::optional<bool> paid = services().call<bool>("economy:pay", "Steve", 50);
```

```java
services().provideValues("economy:pay", arguments ->
        pay(arguments.get(0, String.class).orElseThrow(), arguments.integer(1).orElseThrow()));

Optional<Boolean> paid = services().call("economy:pay", Boolean.class, "Steve", 50);
```

Either side can be in either language. The answer is empty when there is no such service, when it failed, and when the
answer has another type or does not fit: a 300 is never read as a byte. In C++ `call<void>` returns whether the service
answered. Up to 255 arguments, on the server thread.

| Value | C++ | Java |
|---|---|---|
| Nothing | `void`, `nullptr`, an empty `std::optional` | `null` |
| Boolean | `bool` | `Boolean` |
| Integer, 64 bits | every integer type and `enum` | `Byte` to `Long` |
| Number | `float`, `double`; reads an integer too | `Float`, `Double` |
| Text, with its length | `std::string`, `std::string_view` | `String` |
| Array of numbers | `std::vector`, `std::array` and C arrays of `uint8_t`, `int32_t`, `int64_t`, `float`, `double` | `byte[]`, `int[]`, `long[]`, `float[]`, `double[]` |
| List of texts | the same of `std::string`, `std::string_view` | `String[]` |
| Object | any other `struct`, `class` or container, by reference | its memory, as a `MemorySegment` |

In C++, `get<std::string_view>` and `get<falcon::ServiceArray<int64_t>>` read where the caller has the value, without a
copy, and are valid during the call only. Java copies texts and arrays once. Give the optional a name before a loop:
before C++23, `for (int64_t number : *arguments.get<...>(0))` reads it after it is gone.

What a call costs, with a name and an integer as arguments and a boolean as the answer. On a Ryzen 9 5900X with GCC 16
and JDK 27, through the server; the C++ service reads its text with the JSON parser of the server, the Java one with a
regular expression:

| Call | Text | Values |
|---|---|---|
| C++ to C++ | 460 ns, 12 allocations | 59 ns, none |
| C++ to C++, an array of 1000 integers | 86 µs, 1024 allocations | 0.18 µs, none |
| Java to C++ | 540 ns | 146 ns |
| Java to Java | 430 ns | 220 ns |

## Objects

```cpp
struct Payment {
    std::string player;
    int64_t amount;
};

services().provideValues("economy:pay-all", [this](const falcon::ServiceArguments &arguments) {
    const auto *payments = arguments.object<std::vector<Payment>>(0);
    return payments != nullptr && payAll(*payments);
});

const std::vector<Payment> payments = {{"Steve", 50}, {"Alex", 20}};
const std::optional<bool> paid = services().call<bool>("economy:pay-all", payments);
```

An object is the address of the caller's own, with its size and a hash of its type name. The provider gets `nullptr`
when it asks for another type. That catches mistakes, it is not a guarantee: both plugins must be built with the same
compiler, the same standard library and the same definition of the type. Plugins that cannot promise that pass the
fields as values, which do not depend on the compiler.

### Changing the caller's object

`object<T>` gives a `const T *`. With `std::ref` the caller lets the provider change its object, and only then does
`mutableObject<T>` give a `T *`:

```cpp
services().provideValues("ranks:decorate", [](const falcon::ServiceArguments &arguments) {
    if (auto *profile = arguments.mutableObject<Profile>(0))
        profile->title = "Knight";
});

Profile profile;
services().call<void>("ranks:decorate", std::ref(profile));
```

### Keeping an object after the call

The pointers above end with the call. To keep the object, copy it or pass a smart pointer:

```cpp
services().provideValues("profiles:keep", [this](const falcon::ServiceArguments &arguments) {
    if (const auto *shared = arguments.object<std::shared_ptr<Profile>>(0))
        mProfile = *shared;
});

services().call<void>("profiles:keep", std::make_shared<Profile>());
```

| Pointer | How to pass it | What the provider can do |
|---|---|---|
| `std::shared_ptr` | as it is | copy it to keep the object |
| `std::weak_ptr` | as it is | copy it, then `lock()` it before each use |
| `std::unique_ptr` | as it is | read the object during the call |
| `std::unique_ptr` | with `std::ref` | take the object with `std::move` |

The type has to be the same on both sides: a `std::shared_ptr<Profile>` is not read as a
`std::shared_ptr<const Profile>` or as a pointer to a base class.

The code that destroys the object belongs to the plugin that created it. Drop every pointer you kept, a `std::weak_ptr`
as well, when that plugin is disabled (`PluginDisableEvent`) and in your own `onDisable`. One kept until the server
unloads the libraries can crash it.

### Reading an object in Java

Java gets a `MemorySegment` of the size of the object, and reads it at the offsets the C++ type gives:

```java
// struct Position { double x, y, z; int32_t dimension; float yaw; };
services().provideValues("teleport:to", arguments -> {
    MemorySegment position = arguments.object(0).orElseThrow();
    return teleport(position.get(ValueLayout.JAVA_DOUBLE, 8), position.get(ValueLayout.JAVA_INT, 24));
});
```

Only a `struct` of plain numbers has a layout to rely on: the one of `std::string`, `std::vector` or `std::shared_ptr`
changes with the standard library. Java knows the size of the object, not its type, and a wrong offset reads garbage.
The segment is closed when the handler returns, and read only unless the caller used `std::ref`.

## Text calls and value calls

Both kinds of call reach both kinds of service, which share their names:

| | `provide` | `provideValues` |
|---|---|---|
| `call(name, request)` | the text | the request is the one argument; an answer that is no text is written as JSON |
| `call<Result>(name, ...)` | a lone text as it is, no argument as an empty text, anything else as a JSON array; the answer is a text | the values |

Only the mixed cases convert anything. An object cannot be written as a text: that call finds no service.

## In C and WebAssembly

`registerServiceValues` and `callServiceValues` in `falcon_api.h`. The provider answers by calling `reply` while its
values still exist: the server stores neither the arguments nor the answer.

A Wasm plugin imports `register-service-values` and `call-service-values` and exports `on-service-values`. Values are
copied in and out of the sandbox, and an object arrives as `none`.
