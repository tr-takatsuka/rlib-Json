# JSON パーサー

[ENGLISH](/README.md)

## Description

JSON パーサーです。C++11～C++20をサポートしています。

+ JSON 仕様に沿ったデータ構造クラスに、パース(parse)と出力(stringify)機能を付加したものです。
+ 1つのヘッダーファイルで動作します。外部ライブラリには依存していません。
+ JSON5 に対応しています。パースの挙動はオプションで機能ごとに切り替えられます。(詳細は「JSON5」を参照)
  + パースの既定は JSON5 です。`ParseOptions::json()` で厳密な JSON になり、その設定で JSON の適合テスト集 [JSONTestSuite](https://github.com/nst/JSONTestSuite) の全テストに合格しています。(確認方法は「JSON 適合テスト」を参照)
  + 全機能を有効にした状態で、JSON5 公式のテスト集 [json5/json5-tests](https://github.com/json5/json5-tests) の全テストに合格しています。(確認方法は「JSON5 適合テスト」を参照)
+ JSON Pointer を実装しています。
+ 初期化子リストでの構築が可能です。
+ 参照や編集等で例外は発生しない設計です。( at() 関数を除く)
  + 範囲外の読み込みはデフォルト値が取得され、書き込みの場合は要素を作成します。
+ javascript と違い、数値は浮動小数点数(double)と整数(std::intmax_t)に区別しています。
+ 入出力は std::string(UTF-8), std::u8string 及び std::string_view, std::u8string_view をサポートしています。
  + パース処理のストリーム入力には非対応です。


## Requirement

c++11～C++20 環境で動作します。動作に必要なものは特にありません。

以下の環境で動作確認しています。
+ linux g++
+ windows VisualStudio 2015,2017,2019,2022,2026

## Usage

Json.h をインクルードすることで使用可です。

## example

```c++

#include "Json.h"

try {
    using Json = rlib::Json;
    const Json j = Json::parse(                         // JSON 文字列から構築
        u8R"({                  // allows comments (JSON5)
            "n" : -123.456e+2,
            "list":[
                32,
                "ABC",          // allows Trailing comma (JSON5)
            ],
            "b": true,
            "c": null
        })");
    double d0 = j["n"].get<double>();                   // -123.456e+2 を取得
    double da = j.at("n").get<double>();                // at() で参照する記述です。（範囲外の場合に例外が発生します）
    double d1 = j["e"].get<double>();                   // 0.0 を取得 (存在しない位置を指定したのでデフォルト値が取れる)
    std::intmax_t n1 = j["n"].get<std::intmax_t>();     // -12346 を取得 (double値を四捨五入した整数値が取れます)
    std::string s0 = j["list"][1].get<std::string>();   // "ABC" を取得
    std::string sa = j.at(Json::Pointer("/list/1")).get<std::string>(); // JSON Pointerで指定する記述です。
    std::string s1 = j["ary"][9].get<std::string>();    // 空文字を取得 (存在しない位置を指定したのでデフォルト値が取れる)
    Json list = j["list"];                              // "list"以下をコピー(複製)
    list[10]["add"] = 123;                              // [10]の位置に {"add":123} を 追加 ( 配列[2～9]の位置は null で埋められる)
    bool compare = list == j["list"];                   // 比較です。false が返ります。
    std::string json = list.stringify();                // JSON 文字列を取得
    list[10].erase("add");                              // [10]の位置の連想配列の要素({"add":123})を削除
    list.erase(9);                                      // [9]の位置の要素(null)を削除
    const Json j1 = Json::Map{                          // 初期化子リストでの構築です
        {"a", 123},                                     //  {   "a": 123,
        {"b", Json::Array{456, "ABC", 0.5}},            //      "b": [456, "ABC", 0.5],
        {"c", Json::Map{                                //      "c": {
            {"d", true},                                //          "d": true,
            {"e", nullptr},                             //          "e": null
        }},                                             //      }
    };                                                  //  }
    std::map<Json, int> map{ {j,0},{j1,1} };            // std::map, set などのキーにすることが可能です
    const Json& c = j1.at("f");                         // at() で参照すると範囲外の場合に例外が発生します
} catch (rlib::Json::ParseException& e) {               // パース 失敗
    std::cerr << e.what() << std::endl;
} catch (std::out_of_range& e) {                        // 範囲外参照
    std::cerr << e.what() << std::endl;
}
```


## JSON5

**パースの既定は JSON5 です。** JSON として不正なもの (コメント、末尾のカンマ、シングルクォート、引用符なしキー、16進数、`NaN` など) も受理します。JSON5 は JSON の上位互換なので、正しい JSON は、そのままパースできます。
厳密な JSON として扱いたい場合は、`ParseOptions::json()` を指定します。機能ごとに切り替えることもできます。

```c++
const Json j = Json::parse("{a: 'x', b: 0xFF, c: +.5, /* comment */}");     // 既定 (JSON5)
const Json k = Json::parse("[1, 2]", Json::ParseOptions::json());            // 厳密な JSON (コメントと末尾のカンマも不可)
std::string s = j.stringify(Json::Stringify::Format::json5());              // JSON5 で出力 (NaN, Infinity をそのまま出力)

Json::ParseOptions o = Json::ParseOptions::json();                          // 厳密な JSON を土台に、個別に有効にする場合
o.singleQuote = true;
```

`ParseOptions::json5()` は、既定と同じ (全機能が有効) です。

| オプション | 既定 / `json5()` | `json()` | 内容 |
|---|---|---|---|
| `comment` | true | false | コメント `//` と `/* */` |
| `trailingComma` | true | false | 配列とオブジェクトの末尾のカンマ |
| `allowRawControlChars` | true | false | 文字列内の生の制御文字(タブなど)。改行 LF, CR は常に不可 |
| `hexNumber` | true | false | 16進数 `0xFF` `-0x10` |
| `nonFinite` | true | false | `Infinity` `-Infinity` `NaN` |
| `plusSign` | true | false | 数値の先頭の `+` (`+1` `+1.5`) |
| `leadingDecimalPoint` | true | false | 整数部のない小数 (`.5` `-.5`) |
| `trailingDecimalPoint` | true | false | 小数部のない小数点 (`1.` `-2.e3`) |
| `extendedWhitespace` | true | false | JSON5 の空白 (VT, FF, NBSP, U+2028, U+2029, BOM など)。無効なら SP, TAB, LF, CR だけ (文書の先頭の BOM は読み飛ばす) |
| `extendedEscape` | true | false | 文字列内の `\'` `\v` `\0` `\xHH` と、任意の文字のエスケープ (`\a` は `a`) |
| `lineContinuation` | true | false | 文字列内の `\` + 改行 (LF, CR, CRLF, U+2028, U+2029) を行継続として無視 |
| `singleQuote` | true | false | `'` で囲んだ文字列 (キーも)。`'` の中の `\'` は `extendedEscape` が無効でも使える |
| `unquotedKey` | true | false | 引用符なしのキー `{name: 1, $a: 2, 名前: 3}` (`\uXXXX` も可) |

`ParseOptions::maxDepth` は、配列とオブジェクトの入れ子の最大の深さです (既定は 512。`json()` も同じ)。超えるとエラーになります。
コピー・比較・出力・破棄は再帰処理なので、深すぎるデータでスタックを使い切って異常終了するのを防ぐための制限です。必要なら引き上げられます。

### 注意

- **以前のバージョン (1.0.x) では、既定は JSON 準拠 (コメントと末尾のカンマだけ許可) でした。** 既定が JSON5 になったので、JSON として不正な入力がエラーにならなくなります。パースの成功・失敗で JSON かどうかを判定している場合は、`ParseOptions::json()` を指定してください。
- 先頭が 0 の整数 (`01`) は、JSON でも JSON5 でも不正なので、常にエラーです。
- 行コメント `//` は、LF, CR, U+2028, U+2029 で終わります。
- 引用符なしキーの非 ASCII 文字は、空白類以外を許可します。(JSON5 の仕様より寛容です)
- 数値の範囲を超える値 (`1e999` など) は、エラーです。(JSON5 では `Infinity`)
- `-0` は整数の `0` になります。
- 出力 (`stringify`) の既定は JSON です。`NaN` と `Infinity` は `null` を出力します。(JavaScript の `JSON.stringify()` と同じ)
  `Stringify::Format::json5()` を指定すると、`NaN` `Infinity` `-Infinity` を出力します。
- `NaN` は、`NaN` どうしが等しく、他のどの値よりも大きいものとして比較します。(`std::map`, `std::set` のキーにするため)

### テスト

テストは `test` フォルダにあります。`test/Json_test.cpp` が単体テストです。

```sh
g++ -std=c++11 test/main.cpp test/Json_test.cpp -o json_test
./json_test
```

CMake では、`ctest` でテストを実行できます (単体テストと、`test/` にテスト集があれば、下の適合テストも実行されます)。

```sh
cmake -S . -B build -DJSON5_CONFORMANCE=ON
cmake --build build
ctest --test-dir build --output-on-failure
```

### JSON 適合テスト

`test/json_conformance.cpp` は、JSON の適合テスト集 [JSONTestSuite](https://github.com/nst/JSONTestSuite) を使って、`ParseOptions::json()` (厳密な JSON。コメントと末尾のカンマも不可) の動作を確認するツールです。(C++17 が必要です)
`y_` は受理、`n_` は拒否が期待値です。`i_` (実装依存) は数えるだけで、不一致にはしません。

```sh
git clone --depth 1 https://github.com/nst/JSONTestSuite.git test/JSONTestSuite
g++ -std=c++17 test/json_conformance.cpp -o json_conformance
./json_conformance test/JSONTestSuite/test_parsing
# y_ 95, n_ 188, i_ 35 (accept 15, reject 20) : 0 mismatch
```

CMake では `cmake -DJSON5_CONFORMANCE=ON` で、`json5_conformance` と一緒にビルドされます。上のように `test/` にクローンしてあれば、`ctest` にも登録されます (クローンしたあとで、`cmake` をやり直してください)。

### JSON5 適合テスト

`test/json5_conformance.cpp` は、JSON5 公式のテスト集を使って、`json5()` の動作を確認するツールです。(C++17 が必要です)
テスト集は同梱していないので、取得して、そのフォルダを指定します。

```sh
git clone --depth 1 https://github.com/json5/json5-tests.git test/json5-tests
g++ -std=c++17 test/json5_conformance.cpp -o json5_conformance
./json5_conformance test/json5-tests
# 114 files, 0 mismatch
```

CMake では `cmake -DJSON5_CONFORMANCE=ON` でビルドできます。期待と違うファイルがあれば表示し、終了コード 1 を返します。

## Feature and Limitations

- テストコードは `test` フォルダにあります。

## Licence

[LICENSE](/LICENSE)

