# JSON parser

[日本語](/README.ja.md)

## Description

JSON parser implemented in C++. Supports C++11 to C++20.

+ It is a data structure class that conforms to the JSON specification, with parse and output (stringify) functions added.
+ Works with one header file. It does not depend on external libraries.
+ It supports JSON5. Each parsing feature can be switched by an option (see "JSON5").
  + The default for parsing is JSON5. `ParseOptions::json()` gives strict JSON, and with it the library passes all tests of the JSON test suite [JSONTestSuite](https://github.com/nst/JSONTestSuite). (See "JSON conformance test".)
  + With all features enabled, it passes all tests of the official JSON5 test suite, [json5/json5-tests](https://github.com/json5/json5-tests). (See "JSON5 conformance test".)
+ Implements JSON Pointer.
+ It can be built with an initializer list.
+ It is designed so that exceptions do not occur when referencing or editing. (Excluding the at() function)
  + For out-of-range reads, the default value is taken, and for writes, an element is created.
+ Unlike javascript, numbers are divided into floating point numbers (double) and integers (std::intmax_t).
+ Input/output is supported only for std::string (UTF-8), std::u8string, std::string_view, std::u8string_view.
  + It does not support the parsing process of stream input.


## Requirement

Works in the C++11 to c++20 environment. Nothing is required for operation.

We have confirmed the operation in the following environment.
+ linux g++
+ windows VisualStudio 2015,2017,2019,2022,2026

## Usage

It can be used by including Json.h.

## example

```c++

#include "Json.h"

try {
    using Json = rlib::Json;
    const Json j = Json::parse(                         // Build with a JSON string
        u8R"({                  // allows comments (JSON5)
            "n" : -123.456e+2,
            "list":[
                32,
                "ABC",          // allows Trailing comma (JSON5)
            ],
            "b": true,
            "c": null
        })");
    double d0 = j["n"].get<double>();                   // get -123.456e+2
    double da = j.at("n").get<double>();                // This is the description referenced by at(). (An exception will be thrown if it is out of range)
    double d1 = j["e"].get<double>();                   // get 0.0 (Since a position that does not exist is specified, the default value can be taken.)
    std::intmax_t n1 = j["n"].get<std::intmax_t>();     // get -12346 (You can take rounded integer values)
    std::string s0 = j["list"][1].get<std::string>();   // get "ABC"
    std::string sa = j.at(Json::Pointer("/list/1")).get<std::string>(); // It is a description specified by JSON Pointer.
    std::string s1 = j["ary"][9].get<std::string>();    // get empty string (Since a position that does not exist is specified, the default value can be taken.)
    Json list = j["list"];                              // duplicate (deep copy) from "list"
    list[10]["add"] = 123;                              // Added {"add": 123} to position [10] (positions of array [2-9] are padded with null)
    bool compare = list == j["list"];                   // It is a comparison. get false.
    std::string json = list.stringify();                // get JSON string
    list[10].erase("add");                              // Removed associative array element ({"add": 123}) at position [10]
    list.erase(9);                                      // Removed element (null) at position [9]
    const Json j1 = Json::Map{                          // Build with initializer list
        {"a", 123},                                     //  {   "a": 123,
        {"b", Json::Array{456, "ABC", 0.5}},            //      "b": [456, "ABC", 0.5],
        {"c", Json::Map{                                //      "c": {
            {"d", true},                                //          "d": true,
            {"e", nullptr},                             //          "e": null
        }},                                             //      }
    };                                                  //  }
    std::map<Json, int> map{ {j,0},{j1,1} };            // Can be keys such as std::map, set
    const Json& c = j1.at("f");                         // Referenced with at() raises an exception if out of range
} catch (rlib::Json::ParseException& e) {       // perse failure
    std::cerr << e.what() << std::endl;
} catch (std::out_of_range& e) {                // Out-of-range
    std::cerr << e.what() << std::endl;
}
```


## JSON5

**The default for parsing is JSON5.** Input that is invalid as JSON (comments, trailing commas, single quotes, unquoted keys, hexadecimal numbers, `NaN` and so on) is accepted. JSON5 is a superset of JSON, so valid JSON parses as it is.
Pass `ParseOptions::json()` to treat the input as strict JSON. Each feature can also be switched individually.

```c++
const Json j = Json::parse("{a: 'x', b: 0xFF, c: +.5, /* comment */}");     // default (JSON5)
const Json k = Json::parse("[1, 2]", Json::ParseOptions::json());            // strict JSON (no comments or trailing commas)
std::string s = j.stringify(Json::Stringify::Format::json5());              // output as JSON5 (NaN, Infinity are written as they are)

Json::ParseOptions o = Json::ParseOptions::json();                          // start from strict JSON and enable features individually
o.singleQuote = true;
```

`ParseOptions::json5()` is the same as the default (everything enabled).

| Option | Default / `json5()` | `json()` | Description |
|---|---|---|---|
| `comment` | true | false | Comments `//` and `/* */` |
| `trailingComma` | true | false | Trailing commas in arrays and objects |
| `allowRawControlChars` | true | false | Unescaped control characters (such as tab) in strings. LF and CR are never allowed |
| `hexNumber` | true | false | Hexadecimal numbers `0xFF` `-0x10` |
| `nonFinite` | true | false | `Infinity` `-Infinity` `NaN` |
| `plusSign` | true | false | Leading `+` of a number (`+1` `+1.5`) |
| `leadingDecimalPoint` | true | false | Fractions without an integer part (`.5` `-.5`) |
| `trailingDecimalPoint` | true | false | A decimal point without a fraction part (`1.` `-2.e3`) |
| `extendedWhitespace` | true | false | JSON5 whitespace (VT, FF, NBSP, U+2028, U+2029, BOM and so on). If disabled, only SP, TAB, LF and CR (a BOM at the start of the document is skipped) |
| `extendedEscape` | true | false | `\'` `\v` `\0` `\xHH` in strings, and escaping of any character (`\a` is `a`) |
| `lineContinuation` | true | false | `\` followed by a line terminator (LF, CR, CRLF, U+2028, U+2029) in a string is ignored |
| `singleQuote` | true | false | Strings (and keys) enclosed in `'`. `\'` inside `'...'` works even if `extendedEscape` is off |
| `unquotedKey` | true | false | Unquoted keys `{name: 1, $a: 2}` (non-ASCII and `\uXXXX` also allowed) |

`ParseOptions::maxDepth` is the maximum nesting depth of arrays and objects (default 512, also for `json()`). Deeper input is an error.
Copying, comparing, outputting and destroying are recursive, so this limit prevents a crash from exhausting the stack on very deep data. It can be raised if needed.

### Notes

- **In earlier versions (1.0.x) the default followed JSON (only comments and trailing commas were allowed).** Because the default is now JSON5, input that is invalid as JSON no longer causes an error. If you use success or failure of parsing to decide whether the input is JSON, pass `ParseOptions::json()`.
- Integers with a leading zero (`01`) are invalid in both JSON and JSON5, so they are always errors.
- A line comment `//` ends at LF, CR, U+2028 or U+2029.
- Non-ASCII characters in unquoted keys are accepted except for whitespace. (More lenient than the JSON5 specification.)
- Numbers out of range (such as `1e999`) are errors. (`Infinity` in JSON5.)
- `-0` becomes the integer `0`.
- `stringify` outputs JSON by default: `NaN` and `Infinity` become `null` (same as JavaScript's `JSON.stringify()`).
  With `Stringify::Format::json5()`, `NaN`, `Infinity` and `-Infinity` are written as they are.
- `NaN` compares equal to `NaN` and greater than every other value, so that it can be used as a key of `std::map` / `std::set`.

### Tests

The tests are in the `test` folder. `test/Json_test.cpp` is the unit test.

```sh
g++ -std=c++11 test/main.cpp test/Json_test.cpp -o json_test
./json_test
```

With CMake, `ctest` runs the tests (the unit test, and the conformance tests below if the test suites are in `test/`).

```sh
cmake -S . -B build -DJSON5_CONFORMANCE=ON
cmake --build build
ctest --test-dir build --output-on-failure
```

### JSON conformance test

`test/json_conformance.cpp` is a tool that checks the behavior with `ParseOptions::json()` (strict JSON: no comments or trailing commas) using the JSON test suite [JSONTestSuite](https://github.com/nst/JSONTestSuite). (Requires C++17.)
`y_` files must be accepted and `n_` files must be rejected. `i_` files (implementation defined) are only counted.

```sh
git clone --depth 1 https://github.com/nst/JSONTestSuite.git test/JSONTestSuite
g++ -std=c++17 test/json_conformance.cpp -o json_conformance
./json_conformance test/JSONTestSuite/test_parsing
# y_ 95, n_ 188, i_ 35 (accept 15, reject 20) : 0 mismatch
```

With CMake, `cmake -DJSON5_CONFORMANCE=ON` builds it together with `json5_conformance`. If the suite is cloned into `test/` (as above), it is also registered in `ctest` (run `cmake` again after cloning).

### JSON5 conformance test

`test/json5_conformance.cpp` is a tool that checks the behavior of `json5()` with the official JSON5 test suite. (Requires C++17.)
The test suite is not bundled. Clone it and pass its folder.

```sh
git clone --depth 1 https://github.com/json5/json5-tests.git test/json5-tests
g++ -std=c++17 test/json5_conformance.cpp -o json5_conformance
./json5_conformance test/json5-tests
# 114 files, 0 mismatch
```

With CMake, build it with `cmake -DJSON5_CONFORMANCE=ON`. Files with an unexpected result are listed, and the exit code is 1.

## Feature and Limitations

- The test code is in the `test` folder.

## Licence

[LICENSE](/LICENSE)

