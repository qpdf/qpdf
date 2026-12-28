# Code in the Library

This page is about code in `libqpdf` and `libtests`, which is built with access to the library's internal API. The `qpdf` command and the examples are built with only the public API, just as other people's programs are.

## The Internal API
<!-- public-api.md links to this section -->

This section describes the shape of the internal API and how qpdf keeps it internal. It is important to understand this when modifying or extending code inside the library.

The internal API is declared in the headers in `libqpdf/qpdf`. Headers from that directory aren't installed, and they aren't in the include path for items in the source tree that are restricted to the public API.

If other code in the library needs something that is internal to a public class, don't make it public. Put it in a private header, and hide it behind an opaque type. For example, `QPDF.hh` only declares the class `QPDF::Doc` and the function `doc()`, and `QPDF_private.hh` defines them. `QPDFWriter.cc` includes that private header and calls `doc()` to reach parts of `QPDF` that other programs can't. This leaves us free to change those parts, because nobody outside the library depends on them. The `QPDF::Doc` class and the `doc()` function are declared in the public header, but they are not exported from the shared library, and they have no public API themselves. No external caller would have any use for them, and a program that calls `doc()` wouldn't be able to link with the shared library.

Put new classes in the `qpdf` namespace, or in one inside it, so that their names can't clash with names in the programs that use the library. In source files, put `using namespace qpdf;` after the includes, so that you don't have to repeat the prefix. Leave the older classes, such as `QPDFWriter`, where they are. They are bound by qpdf's compatibility contract: we don't break the public API unless truly necessary.

## Typed Handles

A `QPDFObjectHandle` can hold any kind of PDF object. When you call one of its methods on the wrong kind, it issues a warning and makes up a result, such as 0. The library also has a class for each of the common kinds: `Array`, `Dictionary`, `Integer`, `Name`, `Stream` and `String`. They are in `QPDFObjectHandle_private.hh`. Use them in new code and in code that you're changing. You check the kind of object once, and after that, the type of the variable says what it is. Leave other code alone, even if it uses the older methods. The intention is to eventually make typed handles part of the public API as an alternative to the traditional `QPDFObjectHandle`, but they are still incubating.

If you make a typed handle from the wrong kind of object, the handle is empty, and it is false in a condition. This lets you convert and check in one step:

```cpp
if (Dictionary font = resources["/F1"]) {
    // font is a dictionary here.
}

for (Dictionary kid: Array(node["/Kids"])) {
    if (kid) {
        // This item is a dictionary.
    }
}
```

Convert an object once and keep the result. There is no need to call `isDictionary()` first, because the conversion is the check. If the code for the wrong kind of object is short and leaves the function, put it first, so that the rest isn't indented:

```cpp
Dictionary font = resources["/F1"];
if (!font) {
    return;
}
```

## What to Watch For

The newer methods don't always do the same thing as the older ones, and the compiler doesn't tell you when it matters. A damaged file can have any kind of object anywhere, so think about what happens when an object isn't what you expect.

* **The wrong kind of object throws an exception.** `Integer(obj).value()` throws `std::invalid_argument` if `obj` isn't an integer, where `getIntValue()` issues a warning and returns 0. `Name` and `String` work the same way. Functions that change an array, such as `push_back`, throw if it isn't one, and so does `Stream(obj).getDict()` if `obj` isn't a stream. Check the handle before you use it. Comparing with `==`, as in `Name(obj) == "/Page"`, is always safe.

* **Use `null()` and not `isNull()`.** When there is nothing to find, `obj[key]` and `obj[n]` return an empty handle, which isn't the same as a PDF null object. `null()` is true for both, but `isNull()` is false for an empty handle. Using a `QPDFObjectHandle` as a condition doesn't work either, because one that holds a PDF null object is true.

* **One object can stand for an array.** In many places, PDF allows a single object where there would otherwise be an array with one item. On a `QPDFObjectHandle`, `size()` and `obj[n]` allow for this: anything that isn't an array acts like an array with one item, and null acts like an empty one. `Array(obj)` doesn't. If `obj` isn't an array, it's empty. So where a single object is allowed, loop like this:

  ```cpp
  for (size_t i = 0; i < obj.size(); ++i) {
      auto item = obj[i];
  }
  ```

* **A dictionary can contain null values.** In PDF, a key whose value is null is the same as a missing key. `contains()` treats it that way, but a loop over a `Dictionary` includes those keys. Skip the ones whose value is `null()`.

* **`at()` adds a missing key.** To read from a dictionary, use `obj[key]`. This is the opposite of the rule for `std::string` and `std::vector`.

* **`replace()` doesn't check where the value came from.** `replaceKey()` throws an exception if the value belongs to a different `QPDF` object, but `replace()` stores it. If the value may come from another file, copy it with `QPDF::copyForeignObject` first.

* **Don't add or remove items inside a loop.** A loop over an `Array` or a `Dictionary` works directly on its contents, so changing them can make the loop use memory that is no longer valid. The same is true of a reference that you got from `[]`.

## Old and New Methods

This table shows what to use in place of the older `QPDFObjectHandle` methods. Read it together with "[What to Watch For](#what-to-watch-for)".

| Older                       | Newer                                    |
|-----------------------------|------------------------------------------|
| `appendItem(item)`          | `Array(obj).push_back(item)`             |
| `aitems()`                  | `for (auto const& item: Array(obj))`     |
| `ditems()`                  | `for (auto& [k, v]: Dictionary(obj))`    |
| `eraseItem(n)`              | `Array(obj).erase(n)`                    |
| `getArrayAsVector()`        | `Array(obj)`                             |
| `getArrayItem(n)`           | `obj[n]`                                 |
| `getArrayNItems()`          | `obj.size()`                             |
| `getDict()`                 | `Stream(obj).getDict()`                  |
| `getDictAsMap()`            | `Dictionary(obj)`                        |
| `getIntValue()`             | `Integer(obj).value()`                   |
| `getIntValueAsInt()`        | `Integer(obj).value<int>()`              |
| `getKey(key)`               | `obj[key]`                               |
| `getKeys()`                 | `Dictionary(obj)`                        |
| `getName()`                 | `Name(obj).value()`                      |
| `getStringValue()`          | `String(obj).value()`                    |
| `getTypeCode()`             | `obj.type_code()`                        |
| `getUTF8Value()`            | `String(obj).utf8_value()`               |
| `hasKey(key)`               | `obj.contains(key)`                      |
| `insertItem(n, item)`       | `Array(obj).insert(n, item)`             |
| `isArray()`                 | `if (Array a = obj)`                     |
| `isDictionary()`            | `if (Dictionary d = obj)`                |
| `isIndirect()`              | `obj.indirect()`                         |
| `isInteger()`               | `if (Integer n = obj)`                   |
| `isName()`                  | `if (Name n = obj)`                      |
| `isNameAndEquals(name)`     | `Name(obj) == name`                      |
| `isNull()`                  | `obj.null()`                             |
| `isSameObjectAs(other)`     | `obj == other`                           |
| `isStream()`                | `if (Stream s = obj)`                    |
| `isString()`                | `if (String s = obj)`                    |
| `removeKey(key)`            | `obj.erase(key)`                         |
| `replaceKey(key, value)`    | `obj.replace(key, value)`                |
| `setArrayFromVector(items)` | `Array(obj).setFromVector(items)`        |
| `setArrayItem(n, item)`     | `Array(obj).set(n, item)`                |

If you need a copy rather than a loop, `Array(obj).getAsVector()` returns one, and `Dictionary(obj).getKeys()` returns the keys whose values aren't null.
