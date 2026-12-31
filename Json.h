// rlib-Json https://github.com/tr-takatsuka/rlib-Json
// This software is released under the CC0.
/*
JSON パーサーです。C++11～C++20をサポートしています。

+ JSON 仕様に沿ったデータ構造クラスに、パース(parse)と出力(stringify)機能を付加したものです。
+ 1つのヘッダーファイルで動作します。boost などの外部ライブラリには依存していません。
+ JSON5 に対応しています。パースの既定は JSON5 です。(JSON5 は JSON の上位互換なので、正しい JSON もパースできます)
  + ParseOptions::json() で、厳密な JSON (コメントと末尾のカンマも不可) になります。機能ごとに切り替えることもできます。
  + ParseOptions::json() で、JSONTestSuite の全テスト(y_, n_)に合格します。(test/json_conformance.cpp で確認できます)
  + 既定 (JSON5) で、json5/json5-tests の全テストに合格します。(test/json5_conformance.cpp で確認できます)
  + 出力 (stringify) の既定は JSON です。NaN, Infinity は null になります。(JavaScript の JSON.stringify() と同じ)
    Stringify::Format::json5() を指定すると JSON5 (NaN, Infinity をそのまま出力) になります。
  + 詳細は後述の「JSON5 のオプション」を参照してください。
+ JSON Pointer を実装しています。
+ 初期化子リストでの構築が可能です。
+ 参照や編集等で例外は発生しない設計です。( at() 関数を除く)
  + 範囲外の読み込みはデフォルト値が取得され、書き込みの場合は要素を作成します。
+ javascript と違い、数値は浮動小数点数(double)と整数(std::intmax_t)に区別しています。
+ 入出力は std::string(UTF-8), std::u8string 及び std::string_view, std::u8string_view をサポートしています。
  + パース処理のストリーム入力には非対応です。

・使い方例
	try {
		using Json = rlib::Json;
		const Json j = Json::parse(							// JSON 文字列から構築
			u8R"({					// allows comments (JSON5)
				"n" : -123.456e+2,
				"list":[
					32,
					"ABC",			// allows Trailing comma (JSON5)
				],
				"b": true,
				"c": null
			})");
		double d0 = j["n"].get<double>();					// -123.456e+2 を取得
		double da = j.at("n").get<double>();				// at() で参照する記述です。（範囲外の場合に例外が発生します）
		double d1 = j["e"].get<double>();					// 0.0 を取得 (存在しない位置を指定したのでデフォルト値が取れる)
		std::intmax_t n1 = j["n"].get<std::intmax_t>();		// -12346 を取得 (double値を四捨五入した整数値が取れます)
		std::string s0 = j["list"][1].get<std::string>();	// "ABC" を取得
		std::string sa = j.at(Json::Pointer("/list/1")).get<std::string>();	// JSON Pointerで指定する記述です。
		std::string s1 = j["ary"][9].get<std::string>();	// 空文字を取得 (存在しない位置を指定したのでデフォルト値が取れる)
		Json list = j["list"];								// "list"以下をコピー(複製)
		list[10]["add"] = 123;								// [10]の位置に {"add":123} を 追加 ( 配列[2～9]の位置は null で埋められる)
		bool compare = list == j["list"];					// 比較です。false が返ります。
		std::string json = list.stringify();				// JSON 文字列を取得
		list[10].erase("add");								// [10]の位置の連想配列の要素({"add":123})を削除
		list.erase(9);										// [9]の位置の要素(null)を削除
		const Json j1 = Json::Map{							// 初期化子リストでの構築です
			{"a", 123},										//	{	"a": 123,
			{"b", Json::Array{456, "ABC", 0.5}},			//		"b": [456, "ABC", 0.5],
			{"c", Json::Map{								//		"c": {
				{"d", true},								//			"d": true,
				{"e", nullptr},								//			"e": null
			}},												//		}
		};													//	}
		std::map<Json, int> map{ {j,0},{j1,1} };			// std::map, set などのキーにすることが可能です
		const Json& c = j1.at("f");							// at() で参照すると範囲外の場合に例外が発生します
	} catch (rlib::Json::ParseException& e) {				// パース 失敗
		std::cerr << e.what() << std::endl;
	} catch (std::out_of_range& e) {						// 範囲外参照
		std::cerr << e.what() << std::endl;
	}

・JSON5 のオプション
	const Json j = Json::parse("{a: 'x', b: 0xFF, c: +.5,}");			// 既定は JSON5
	Json::ParseOptions oj = Json::ParseOptions::json();					// 厳密な JSON (コメントと末尾のカンマも不可)
	Json::ParseOptions o = Json::ParseOptions::json();					// 厳密な JSON を土台に、個別に有効にする場合
	o.singleQuote = true;
	std::string s = j.stringify(Json::Stringify::Format::json5());		// JSON5 で出力

	ParseOptions の既定 と json5() は、全機能が有効です。 json() は、全機能が無効です。
	オプション            内容
	comment               コメント (行コメントとブロックコメント)
	trailingComma         配列とオブジェクトの末尾のカンマ
	allowRawControlChars  文字列内の生の制御文字(タブなど)。改行 LF, CR は常に不可
	hexNumber             16進数 0xFF -0x10
	nonFinite             Infinity -Infinity NaN
	plusSign              数値の先頭の + (+1 +1.5)
	leadingDecimalPoint   整数部のない小数 (.5 -.5)
	trailingDecimalPoint  小数部のない小数点 (1. -2.e3)
	extendedWhitespace    JSON5 の空白 (VT, FF, NBSP, U+2028, U+2029, BOM など)。無効なら SP, TAB, LF, CR だけ (文書の先頭の BOM は読み飛ばす)
	extendedEscape        文字列内の \' \v \0 \xHH と、任意の文字のエスケープ (\a は a)
	lineContinuation      文字列内の \ + 改行 (LF, CR, CRLF, U+2028, U+2029) を行継続として無視
	singleQuote           ' で囲んだ文字列 (キーも)。' の中の \' は extendedEscape が無効でも使える
	unquotedKey           引用符なしのキー {name: 1, $a: 2, 名前: 3} (\uXXXX も可)

	maxDepth              配列とオブジェクトの入れ子の最大の深さ。超えたらエラー。 既定は 512  (json() も同じ)
	                      コピー・比較・出力・破棄は再帰処理なので、深すぎるデータでスタックを使い切って異常終了するのを防ぐための制限

	注意
	+ 以前のバージョン(1.0.x)では、既定は JSON 準拠(コメントと末尾のカンマだけ許可)でした。
	  パースの成功・失敗で JSON かどうかを判定している場合は、ParseOptions::json() を指定してください。
	+ 先頭が 0 の整数 01 は、JSON でも JSON5 でも不正なので、常にエラーです。
	+ 行コメント // は、LF, CR, U+2028, U+2029 で終わります。
	+ 引用符なしキーの非 ASCII 文字は、空白類以外を許可します。(JSON5 の仕様より寛容です)
	+ 数値の範囲を超える値(1e999 など)は、エラーです。(JSON5 では Infinity)
	+ NaN は、NaN どうしが等しく、他のどの値よりも大きいものとして比較します。(std::map, set のキーにするため)
*/
#pragma once

#include <algorithm>
#include <cassert>
#include <cmath>
#include <cstdint>
#include <functional>
#include <initializer_list>
#include <limits>
#include <map>
#include <regex>
#include <sstream>
#include <stdexcept>
#include <string>
#include <tuple>
#include <vector>
// #include <codecvt>			// std::wstring_convert版


namespace rlib
{
	template <class T = void> class JsonT {
	public:
		// version (major, minor, patch)
		static std::tuple<int, int, int> version() {
			return std::make_tuple(1, 1, 0);
		}
		enum class Type {
			Null,		// null (デフォルト)
			Bool,		// bool
			Float,		// double
			Int,		// std::intmax_t
			String,		// std::string
			Array,		// 配列
			Map,		// 連想配列(オブジェクト)
		};
		typedef std::vector<JsonT> Array;
		typedef std::map<std::string, JsonT> Map;
	private:
		Type				m_type;
		union {
			bool			m_bool;
			double			m_float;
			std::intmax_t	m_int;
			std::string		m_string;
			Array			m_array;
			Map				m_map;
		};
		static const JsonT			m_emptyJson;
		static const std::string	m_emptyString;
		static const Array			m_emptyArray;
		static const Map			m_emptyMap;
#ifdef __cpp_lib_string_view
		using stringtype = std::string_view;
#else
		using stringtype = std::string;
#endif
	public:
		JsonT()
			:m_type(Type::Null)
		{}
		JsonT(std::nullptr_t)
			:m_type(Type::Null)
		{}
		template<class U> JsonT(U n, typename std::enable_if<std::is_same<U, bool>::value>::type* = nullptr)
			: m_type(Type::Bool), m_bool(n)
		{}
		template<class U> JsonT(U s, typename std::enable_if<std::is_floating_point<U>::value>::type* = nullptr)
			: m_type(Type::Float), m_float(s)
		{}
		template<class U> JsonT(U n, typename std::enable_if<std::is_integral<U>::value && !std::is_same<U, bool>::value>::type* = nullptr)
			: m_type(Type::Int), m_int(n)
		{}
		template<class U> JsonT(U s, typename std::enable_if<std::is_same<typename std::remove_reference<U>::type, std::string>::value || std::is_same<U, const char*>::value>::type* = nullptr)
			: m_type(Type::String), m_string(std::move(s))
		{}
#ifdef __cpp_lib_string_view
		template<class U> JsonT(U s, typename std::enable_if<std::is_same<typename std::remove_reference<U>::type, std::string_view>::value>::type* = nullptr)
			: m_type(Type::String), m_string(s)
		{}
#endif
#ifdef __cpp_lib_char8_t
		template<class U> JsonT(U s, typename std::enable_if<std::is_same<typename std::remove_reference<U>::type, std::u8string>::value>::type* = nullptr)
			: m_type(Type::String), m_string(std::string(reinterpret_cast<const char*>(s.data()), s.size()))
		{}
		template<class U> JsonT(U s, typename std::enable_if<std::is_same<U, const char8_t*>::value>::type* = nullptr)
			: m_type(Type::String), m_string(std::string(reinterpret_cast<const char*>(s)))
		{}
#endif
		JsonT(const Array& s)
			:m_type(Type::Array), m_array(s)
		{}
		JsonT(Array&& s)
			:m_type(Type::Array), m_array(std::move(s))
		{}
		template<class U> JsonT(const std::initializer_list<U>& s)
			: m_type(Type::Array), m_array(s.begin(), s.end())
		{}
		JsonT(const Map& s)
			:m_type(Type::Map), m_map(s)
		{}
		JsonT(Map&& s)
			:m_type(Type::Map), m_map(std::move(s))
		{}
		JsonT(const JsonT& s)
			:m_type(Type::Null)
		{
			*this = s;
		}
		JsonT(JsonT&& s)
			:m_type(s.m_type)
		{
			switch (m_type) {
			case Type::Null:																break;
			case Type::Bool:	m_bool = s.m_bool;											break;
			case Type::Float:	m_float = s.m_float;										break;
			case Type::Int:		m_int = s.m_int;											break;
			case Type::String:	new(&m_string) decltype(m_string)(std::move(s.m_string));	break;
			case Type::Array:	new(&m_array) decltype(m_array)(std::move(s.m_array));		break;
			case Type::Map:		new(&m_map) decltype(m_map)(std::move(s.m_map));			break;
			default:			assert(false);
			}
		}

		~JsonT() {
			clear();
		}

		// 比較について
		//   浮動小数点数の NaN は、NaN どうしを等しいものとして扱い (NaN == NaN は true)、他のどの値よりも大きいものとして扱う。
		//   (double の通常の比較では NaN == NaN が false になり、std::map / std::set のキーにしたときに順序が壊れる(他のキーが上書きされる)ため。
		//    JavaScript の Map / Set の NaN の扱い(SameValueZero)と同様)
		bool operator==(const JsonT& s) const {
			if (m_type == s.m_type) {
				switch (m_type) {
				case Type::Null:	return true;
				case Type::Bool:	return m_bool == s.m_bool;
				case Type::Float:	return m_float == s.m_float || (std::isnan(m_float) && std::isnan(s.m_float));	// NaN どうしは等しい
				case Type::Int:		return m_int == s.m_int;
				case Type::String:	return m_string == s.m_string;
				case Type::Array:	return m_array == s.m_array;
				case Type::Map:		return m_map == s.m_map;
				}
				assert(false);
			}
			return false;
		}
		bool operator!=(const JsonT& s) const {
			return !(*this == s);
		}

		bool operator<(const JsonT& s) const {
			if (m_type == s.m_type) {
				switch (m_type) {
				case Type::Null:	return false;
				case Type::Bool:	return m_bool < s.m_bool;
				case Type::Float:	// NaN は最大 (NaN どうしは等しい)
					if (std::isnan(m_float)) return false;
					if (std::isnan(s.m_float)) return true;
					return m_float < s.m_float;
				case Type::Int:		return m_int < s.m_int;
				case Type::String:	return m_string < s.m_string;
				case Type::Array:	return m_array < s.m_array;
				case Type::Map:		return m_map < s.m_map;
				}
				assert(false);
			}
			return m_type < s.m_type;
		}
		bool operator<=(const JsonT& s) const {
			return !(s < *this);
		}
		bool operator>(const JsonT& s) const {
			return s < *this;
		}
		bool operator>=(const JsonT& s) const {
			return !(*this < s);
		}

		template <typename S> JsonT& operator=(const S& s) {
			*this = JsonT(s);
			return *this;
		}

		JsonT& operator=(const JsonT& s) {
			if (this != &s) {
				clear();
				switch (s.m_type) {
				case Type::Null:	new(this) JsonT(nullptr);	break;
				case Type::Bool:	new(this) JsonT(s.m_bool);	break;
				case Type::Float:	new(this) JsonT(s.m_float);	break;
				case Type::Int:		new(this) JsonT(s.m_int);	break;
				case Type::String:	new(this) JsonT(s.m_string); break;
				case Type::Array:	new(this) JsonT(s.m_array);	break;
				case Type::Map:		new(this) JsonT(s.m_map);	break;
				default:		assert(false);
				}
			}
			return *this;
		}
		JsonT& operator=(JsonT&& s) {
			if (this != &s) {
				clear();
				new(this) JsonT(std::move(s));
			}
			return *this;
		}

		void clear() {
			typedef std::string TypeString;
			switch (m_type) {
			case Type::String:	m_string.~TypeString();	break;
			case Type::Array:	m_array.~Array();		break;
			case Type::Map:		m_map.~Map();			break;
			default:								break;
			}
			m_type = Type::Null;
		}

		// 連想配列を取得 (typeがMapではない場合、Mapに変更した上で返す。連想配列(map)を直接操作したい場合に使うべし)
		Map& ensureMap() {
			if (m_type != Type::Map) {
				clear();
				m_type = Type::Map;
				new(&m_map) decltype(m_map)();
			}
			return m_map;
		}

		// 連想配列から要素を取得 (存在しないキーを指定されたら空実体を返す。例外発生しない)
		const JsonT& operator[](const stringtype& key) const {
			const auto& m = get<Map>();
			const auto i = m.find(std::string(key));
			return i != m.end() ? i->second : m_emptyJson;
		}

		// 連想配列から要素(参照)を取得 (取得出来るようキーを追加する)
		JsonT& operator[](const stringtype& key) {
			return ensureMap()[std::string(key)];
		}

		// 連想配列から要素を取得 (存在しないキーを指定されたら throw std::out_of_range)
		const JsonT& at(const stringtype& key) const noexcept(false) {
			return const_cast<typename std::remove_const<typename std::remove_pointer<decltype(this)>::type>::type*>(this)->at(key);
		}
		JsonT& at(const stringtype& key) noexcept(false) {
			if (m_type != Type::Map) throw std::out_of_range("not map:" + std::string(key));
			const auto i = m_map.find(std::string(key));
			if (i == m_map.end()) throw std::out_of_range("invalid key:" + std::string(key));
			return i->second;
		}

		// 連想配列から指定のキーを削除 (存在しないキーを指定されたら何もしないでfalseを返す)
		// 戻り値 true:削除した false:対象のキーが存在しなかった
		bool erase(const stringtype& key) {
			return m_type == Type::Map ? m_map.erase(std::string(key)) > 0 : false;
		}

#ifdef __cpp_lib_char8_t
		const JsonT& operator[](const std::u8string_view& key) const {
			return (*this)[std::string(reinterpret_cast<const char*>(key.data()), key.size())];
		}
		JsonT& operator[](const std::u8string_view& key) {
			return (*this)[std::string(reinterpret_cast<const char*>(key.data()), key.size())];
		}
		const JsonT& at(const std::u8string_view& key) const noexcept(false) {
			return this->at(std::string(reinterpret_cast<const char*>(key.data()), key.size()));
		}
		JsonT& at(const std::u8string_view& key) noexcept(false) {
			return this->at(std::string(reinterpret_cast<const char*>(key.data()), key.size()));
		}
		bool erase(const std::u8string_view& key) {
			return this->erase(std::string(reinterpret_cast<const char*>(key.data()), key.size()));
		}
#endif

		// 配列を取得 (typeがArrayではない場合、Arrayに変更した上で返す。配列(vector)を直接操作したい場合に使うべし)
		Array& ensureArray() {
			if (m_type != Type::Array) {
				clear();
				m_type = Type::Array;
				new(&m_array) decltype(m_array)();
			}
			return m_array;
		}

		// 配列から要素を取得 (範囲外指定は空実体を返す。例外発生しない)
		const JsonT& operator[](size_t index) const {
			const auto& a = get<Array>();
			return index < a.size() ? a[index] : m_emptyJson;
		}

		// 配列から要素(参照)を取得 (取得出来るよう必要に応じて配列を拡張する)
		JsonT& operator[](size_t index) {
			auto& a = ensureArray();
			if (index >= a.size()) a.resize(index + 1);		// 足りないなら作る
			return a[index];
		}

		// 配列から要素を取得 (範囲外指定は throw std::out_of_range)
		const JsonT& at(size_t index) const noexcept(false) {
			return const_cast<typename std::remove_const<typename std::remove_pointer<decltype(this)>::type>::type*>(this)->at(index);
		}
		JsonT& at(size_t index) noexcept(false) {
			if (m_type != Type::Array) throw std::out_of_range("not array");
			if (index >= m_array.size()) throw std::out_of_range("invalid index");
			return m_array[index];
		}

		// 配列から要素を削除 (存在しないindexを指定されたら何もしないでfalseを返す)
		// 戻り値 true:削除した false:対象のindexが存在しなかった
		bool erase(size_t index) {
			if (m_type != Type::Array || index >= m_array.size()) return false;
			m_array.erase(m_array.begin() + index);
			return true;
		}

		Type type() const noexcept {
			return m_type;
		}
		bool isType(Type t) const noexcept {
			return type() == t;
		}
		bool isNull() const noexcept {
			return isType(Type::Null);
		}

		// bool
		template<class U> U get(typename std::enable_if<std::is_same<U, bool>::value>::type* = nullptr) const noexcept {
			switch (m_type) {
			case Type::Bool:	return m_bool;
				//case Type::Int:	return static_cast<T>(m_bool);
			default:			break;
			}
			return decltype(m_bool)();
		}
		// 浮動小数点数
		template<class U> U get(typename std::enable_if<std::is_floating_point<U>::value>::type* = nullptr) const noexcept {
			switch (m_type) {
			case Type::Float:	return static_cast<U>(m_float);
			case Type::Int:		return static_cast<U>(m_int);
			default:			break;
			}
			return decltype(m_float)();
		}
		// 整数
		template<class U> U get(typename std::enable_if<std::is_integral<U>::value && !std::is_same<U, bool>::value >::type* = nullptr) const noexcept {
			switch (m_type) {
			case Type::Bool:	return m_bool;
			case Type::Float:	return static_cast<U>(std::llroundl(m_float));
			case Type::Int:		return static_cast<U>(m_int);
			default:			break;
			}
			return decltype(m_int)();
		}
		// 文字列
		template<class U> const U& get(typename std::enable_if<std::is_same<U, std::string>::value >::type* = nullptr) const noexcept {
			return m_type == Type::String ? m_string : m_emptyString;
		}
#ifdef __cpp_lib_char8_t
		template<class U> const U get(typename std::enable_if<std::is_same<U, std::u8string>::value >::type* = nullptr) const noexcept {
			return m_type == Type::String
				? std::u8string(reinterpret_cast<const char8_t*>(m_string.data()), m_string.size())
				: std::u8string(reinterpret_cast<const char8_t*>(m_emptyString.data()), m_emptyString.size());
		}
#endif
		// 配列
		template<class U> const U& get(typename std::enable_if<std::is_same<U, Array>::value >::type* = nullptr) const noexcept {
			return m_type == Type::Array ? m_array : m_emptyArray;
		}
		// 連想配列(オブジェクト)
		template<class U> const U& get(typename std::enable_if<std::is_same<U, Map>::value >::type* = nullptr) const noexcept {
			return m_type == Type::Map ? m_map : m_emptyMap;
		}

		// JSON Pointer
		struct Pointer {
			const stringtype& text;	// 使わないが参照用に残しておく
			const std::pair<bool, std::vector<std::string>> tokens;
			explicit Pointer(const stringtype& s)
				: text(s)
				, tokens(
					[&s]()->decltype(tokens) {
				using std::string;
				try {
					if (s.empty()) return { true,{} };
					const auto tokens = [&] {					// "/" で分割したトークン配列
						static const std::regex re("/");
						const auto t = std::string(s) + "/";	// 末尾の情報も必要なのでセパレータ追加
						return std::vector<string>{ std::sregex_token_iterator(t.cbegin(), t.cend(), re, -1), std::sregex_token_iterator() };
					}();
					auto j = parse(							// jsonパース処理を使う
						[&tokens] {
						string json;
						for (auto& s : tokens) {
							string r;
							for (auto it = s.cbegin(); it != s.cend();) {
								std::smatch m;
								static const std::regex re(R"(\~.?)");
								if (!regex_search(it, s.cend(), m, re)) {		// "~" escape
									r += string(it, s.cend());
									break;
								}
								static const std::map<string, string> mapReplace{
									{ R"(~0)",	R"(~)" },
									{ R"(~1)",	R"(\/)" },
								};
								const auto i = mapReplace.find(m[0].str());
								if (i == mapReplace.end()) throw std::out_of_range("invalid key");
								r += string(it, m[0].first) + i->second;
								it = m[0].second;
							}
							json += "\"" + r + "\",";
						}
						return "[" + json + "]";
					}(), ParseOptions::json5());				// 参照トークンは任意の文字を含み得る (生の制御文字も許可する)
					if (!j.isType(Type::Array) || j.template get<Array>().size() <= 0) throw std::out_of_range("invalid key");	// failsae
					const auto& a = j.template get<Array>();
					if (!a[0].template get<string>().empty()) throw std::out_of_range("invalid key");	// 先頭の/の前に文字がある場合はNG
					std::vector<string> v;
					for (size_t i = 1; i < a.size(); i++) {
						v.push_back(a[i].template get<string>());
					}
					return { true,v };
				} catch (...) {
				}
				return { false,{} };
			}())
			{}
#ifdef __cpp_lib_char8_t
			Pointer(const std::u8string_view& s)
				: Pointer(std::string(reinterpret_cast<const char*>(s.data()), s.size()))
			{}
#endif
		};

		// 連想配列から要素を取得 (存在しないキーを指定されたら空実体を返す。例外発生しない)
		const JsonT& operator[](const Pointer& pointer) const {
			try {
				return at(pointer);
			} catch (std::out_of_range&) {
			}
			return m_emptyJson;
		}
		//// 連想配列から要素(参照)を取得 (取得出来るようキーを追加する)
		// JsonT& operator[](const Pointer& pointer);	JsonPointer 版の実装はナシ(例外ナシを担保出来ない)

		// 連想配列から要素を取得 (存在しないキーを指定されたら throw std::out_of_range)
		const JsonT& at(const Pointer& pointer) const noexcept(false) {
			return const_cast<typename std::remove_const<typename std::remove_pointer<decltype(this)>::type>::type*>(this)->at(pointer);
		}
		JsonT& at(const Pointer& pointer) noexcept(false) {
			if (!pointer.tokens.first) throw std::out_of_range("invalid key");
			auto* p = this;
			try {
				for (const auto& s : pointer.tokens.second) {
					switch (p->type()) {
					case Type::Array:
					{
						std::smatch m;
						static const std::regex re("^(0|[1-9][0-9]*)$");		// RFC 6901 の array-index (先頭ゼロは不可)
						if (!regex_search(s, m, re)) throw std::out_of_range("invalid key");	// 整数以外はthrow
						const auto n = std::stoull(s);
						if (n > (std::numeric_limits<size_t>::max)()) throw std::out_of_range("invalid key");
						p = &(p->at(static_cast<size_t>(n)));
					}
					break;
					case Type::Map:
						p = &(p->at(s));
						break;
					default:
						throw std::out_of_range("invalid key");
					}
				}
			} catch (std::out_of_range&) {
				throw;
			} catch (...) {
				throw std::out_of_range("invalid key");
			}
			return *p;
		}

	public:
		// parse error
		struct ParseException : public std::runtime_error {
			const size_t position;
			ParseException(const std::string& msg, const stringtype& json, const stringtype::const_iterator& it)
				: std::runtime_error(msg + std::string(it, json.cend()).substr(0, 16))
				, position(it - json.cbegin())
			{}
		};

		// parse 設定
		struct ParseOptions {
			bool comment;				// true:コメント有効
			bool trailingComma;			// true:末尾のカンマを許可
			bool allowRawControlChars;	// true:文字列内のエスケープされていない制御文字(U+0000～U+001F。タブなど)を許可 (JSON5 の仕様)  false:不正としてエラー (JSON の仕様)  ※ 改行(LF, CR)はどちらでも不正
			bool hexNumber;				// true:16進数を許可 (JSON5)  例: 0xFF -0x10  (整数の範囲を超える場合は浮動小数点数)
			bool nonFinite;				// true:Infinity, -Infinity, NaN を許可 (JSON5)  (浮動小数点数になる)
			bool plusSign;				// true:数値の先頭の + を許可 (JSON5)  例: +1 +1.5 (nonFinite が有効なら +Infinity も)
			bool leadingDecimalPoint;	// true:整数部のない小数を許可 (JSON5)  例: .5 -.5
			bool trailingDecimalPoint;	// true:小数部のない小数点を許可 (JSON5)  例: 1. -2.e3  (JSON では不正)
			bool extendedWhitespace;	// true:JSON5 の空白を許可 (JSON5)  VT, FF, NBSP, U+2028, U+2029, BOM(U+FEFF) と Unicode の空白類。  false:SP, TAB, LF, CR だけ (JSON の仕様。先頭の BOM は読み飛ばす)
			bool extendedEscape;		// true:文字列内の拡張エスケープを許可 (JSON5)  \'  \v  \0  \xHH  と、任意の文字のエスケープ(\a は a になる)  ※ \1～\9 や \0 の直後の数字は不可
			bool lineContinuation;		// true:文字列内の行継続を許可 (JSON5)  "\" の直後の改行(LF, CR, CRLF, U+2028, U+2029)は無視されて、文字列が次の行に続く
			bool singleQuote;			// true:シングルクォート ' で囲んだ文字列(キーも)を許可 (JSON5)  例: 'abc'  "a'b" 'a"b'  ※ ' で囲んだ中の \' は、extendedEscape が無効でも使える
			bool unquotedKey;			// true:引用符なしのオブジェクトのキーを許可 (JSON5)  例: {name:1, $a:2, _b:3, 名前:4} キーに使える文字: 英数字(先頭は数字以外), '_', '$', 非ASCII文字(空白類を除く)。予約語(true, null など)も可。  \uXXXX によるエスケープも可
			size_t maxDepth;			// 配列とオブジェクトの入れ子の最大の深さ。超えたらエラー  (破棄・比較・出力は再帰処理なので、深すぎるとスタックを使い切って異常終了するのを防ぐ。 JSON の仕様には制限はない)
			// 既定は JSON5 (全機能が有効)。 JSON として不正なものも受理する。 厳密な JSON は json() を使う
			ParseOptions()
				: comment(true)
				, trailingComma(true)
				, allowRawControlChars(true)
				, hexNumber(true)
				, nonFinite(true)
				, plusSign(true)
				, leadingDecimalPoint(true)
				, trailingDecimalPoint(true)
				, extendedWhitespace(true)
				, extendedEscape(true)
				, lineContinuation(true)
				, singleQuote(true)
				, unquotedKey(true)
				, maxDepth(512)
			{}
			// 厳密な JSON の設定 (コメントと末尾のカンマも不可。全機能が無効)
			static ParseOptions json() {
				ParseOptions o;
				o.comment = false;
				o.trailingComma = false;
				o.allowRawControlChars = false;
				o.hexNumber = false;
				o.nonFinite = false;
				o.plusSign = false;
				o.leadingDecimalPoint = false;
				o.trailingDecimalPoint = false;
				o.extendedWhitespace = false;
				o.extendedEscape = false;
				o.lineContinuation = false;
				o.singleQuote = false;
				o.unquotedKey = false;
				return o;
			}
			// JSON5 の仕様に合わせた設定 (既定と同じ)
			static ParseOptions json5() {
				return ParseOptions();
			}
		};

		// JSON文字列をパース
		static JsonT parse(const stringtype& sJson, const ParseOptions& opt = ParseOptions()) noexcept(false) {
			using std::string;
			struct State {
				const stringtype& json;
				const ParseOptions& opt;
				JsonT				result;
				union {									// 次トークン情報
					struct {
						uint16_t	bFinish : 1;		// 文末
						uint16_t	bBegin : 1;			// 開始(オブジェクトあるいは配列の開始)
						uint16_t	end : 3;			// 終了 1:オブジェクト終了 2:オブジェクト終了あるいはカンマ 3:配列終了 4:配列終了あるいはカンマ
						uint16_t	objectKey : 2;		// オブジェクトのキー 1:キー(文字列) 2:キーの後のコロン
						uint16_t	value : 2;			// 値 1:オブジェクトの中の値 2:配列の中の値 3:それ以外の値
					};
					uint16_t		all = 0;
				}flags;
				std::vector<JsonT*>		parents;
				stringtype::const_iterator	it;
				std::map<string, std::regex>	regexCache;	// std::regexのキャッシュ

				State(const stringtype& s, const ParseOptions& o)
					:json(s), opt(o), parents{ &result }, it(json.cbegin())
				{
					flags.bBegin = true;
					flags.value = 3;
				}

				// 値セット共通処理
				void setValue(JsonT&& value) {
					auto& parent = **parents.rbegin();
					switch (flags.value) {						// 値
					case 1:											// オブジェクトの中の値
						assert(parent.isNull());
						parent = std::move(value);
						parents.pop_back();
						flags.all = 0;								// 次トークン
						flags.end = 2;								// オブジェクト終了あるいはカンマ
						return;
					case 2:										// 配列の値
						if (!parent.isType(Type::Array)) throw ParseException("", json, it);
						parent[parent.m_array.size()] = std::move(value);
						flags.all = 0;								// 次トークン
						flags.end = 4;								// 配列終了あるいはカンマ
						return;
					case 3:										// それ以外の値
						parent = std::move(value);
						flags.all = 0;								// 次トークン
						flags.bFinish = true;						// 文末
						return;
					}
					throw ParseException("", json, it);
				};

				// 終了共通処理
				void setEnd() {
					if (parents.size() <= 1) {
						flags.all = 0;							// 次トークン
						flags.bFinish = true;					// 文末
					} else {
						parents.pop_back();
						switch ((*parents.rbegin())->type()) {
						case Type::Map:
							flags.all = 0;						// 次トークン
							flags.end = 2;						// オブジェクト終了あるいはカンマ
							break;
						case Type::Array:
							flags.all = 0;						// 次トークン
							flags.end = 4;						// 配列終了あるいはカンマ
							break;
						default:
							throw ParseException("", json, it);
						}
					}
				};

				// 位置 it の "\uXXXX" (UTF-16 のサロゲートペアを含む) を読み、UTF-8 にして返す。it は次の位置に進む
				string readUnicodeEscape() {
					const auto end = json.cend();
					// "\u" の後の4桁の16進数を読む (不正なら -1)
					const auto hex4 = [&](stringtype::const_iterator p) -> int {
						if (end - p < 4) return -1;
						int v = 0;
						for (int i = 0; i < 4; i++) {
							const char c = p[i];
							int d;
							if (c >= '0' && c <= '9')		d = c - '0';
							else if (c >= 'a' && c <= 'f')	d = c - 'a' + 10;
							else if (c >= 'A' && c <= 'F')	d = c - 'A' + 10;
							else return -1;
							v = v * 16 + d;
						}
						return v;
					};

					char16_t u[2];
					size_t n = 0;
					const int cp = hex4(it + 2);
					if (cp < 0) throw ParseException("", json, it);
					u[n++] = static_cast<char16_t>(cp);
					it += 6;
					if (cp >= 0xD800 && cp <= 0xDBFF) {		// 上位サロゲート: 下位サロゲートが続く必要がある
						if (end - it < 6 || it[0] != '\\' || it[1] != 'u') throw ParseException("", json, it);
						const int lo = hex4(it + 2);
						if (lo < 0xDC00 || lo > 0xDFFF) throw ParseException("", json, it);
						u[n++] = static_cast<char16_t>(lo);
						it += 6;
					} else if (cp >= 0xDC00 && cp <= 0xDFFF) {	// 下位サロゲート単独は不正
						throw ParseException("", json, it);
					}
					// ここまでで u[] は正しい UTF-16 (1文字か、サロゲートペア)。

					// UTF-16 → UTF-8 変換 (不正なサロゲートは throw std::range_error)
					auto utf16ToUtf8 = [](const char16_t* p, size_t n) noexcept(false) {
#if 0	// std::wstring_convert
#ifdef _MSC_VER
#pragma warning(push)
#pragma warning(disable : 4996)
						return std::wstring_convert<std::codecvt_utf8_utf16<uint16_t>, uint16_t>().to_bytes(reinterpret_cast<const uint16_t*>(p), reinterpret_cast<const uint16_t*>(p + n));	// 範囲指定。c_str() だと \u0000 で終端と見なされて空になる
#pragma warning(pop)
#else
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wdeprecated-declarations"
						return std::wstring_convert<std::codecvt_utf8_utf16<char16_t>, char16_t>().to_bytes(p, p + n);	// 範囲指定。c_str() だと \u0000 で終端と見なされて空になる
#pragma GCC diagnostic pop
#endif
#else	// 自前処理
						std::string r;
						for (size_t i = 0; i < n; i++) {
							std::uint32_t cp = p[i];
							if (cp >= 0xD800 && cp <= 0xDBFF) {						// 上位サロゲート: 下位サロゲートが続く必要がある
								if (i + 1 >= n || p[i + 1] < 0xDC00 || p[i + 1] > 0xDFFF) throw std::range_error("invalid utf-16");
								cp = 0x10000 + ((cp - 0xD800) << 10) + (p[i + 1] - 0xDC00);
								i++;
							} else if (cp >= 0xDC00 && cp <= 0xDFFF) {				// 下位サロゲート単独は不正
								throw std::range_error("invalid utf-16");
							}
							if (cp < 0x80) {
								r += static_cast<char>(cp);
							} else if (cp < 0x800) {
								r += static_cast<char>(0xC0 | (cp >> 6));
								r += static_cast<char>(0x80 | (cp & 0x3F));
							} else if (cp < 0x10000) {
								r += static_cast<char>(0xE0 | (cp >> 12));
								r += static_cast<char>(0x80 | ((cp >> 6) & 0x3F));
								r += static_cast<char>(0x80 | (cp & 0x3F));
							} else {
								r += static_cast<char>(0xF0 | (cp >> 18));
								r += static_cast<char>(0x80 | ((cp >> 12) & 0x3F));
								r += static_cast<char>(0x80 | ((cp >> 6) & 0x3F));
								r += static_cast<char>(0x80 | (cp & 0x3F));
							}
						}
						return r;
#endif
					};
					return utf16ToUtf8(u, n);
				}

				// 位置 p が空白ならそのバイト数、空白でなければ 0
				//   extended が false なら JSON の空白 (SP, TAB, LF, CR) だけ。ただし文書の先頭の BOM は空白として扱う
				size_t whitespaceLen(stringtype::const_iterator p, bool extended) const {
					if (!extended) {
						const size_t rest = static_cast<size_t>(json.cend() - p);
						if (rest == 0) return 0;
						if (*p == '\x20' || *p == '\x09' || *p == '\x0A' || *p == '\x0D') return 1;
						static const stringtype::value_type bom[] = { '\xEF', '\xBB', '\xBF' };	// U+FEFF BOM
						if (p == json.cbegin() && rest >= sizeof(bom) && std::equal(bom, bom + sizeof(bom), p)) return sizeof(bom);
						return 0;
					}
					static const std::initializer_list<stringtype::value_type> tbl[] = {	// 空白テーブル
						{ '\x20' },{ '\x09' },{ '\x0A' },{ '\x0B' },{ '\x0C' },{ '\x0D' },	// SP \t \n \v \f \r
						{ '\xC2', '\xA0' },			// U+00A0 NBSP
						{ '\xE1', '\x9A', '\x80' },	// U+1680
						{ '\xE2', '\x80', '\x80' },	// U+2000
						{ '\xE2', '\x80', '\x81' },	// U+2001
						{ '\xE2', '\x80', '\x82' },	// U+2002
						{ '\xE2', '\x80', '\x83' },	// U+2003
						{ '\xE2', '\x80', '\x84' },	// U+2004
						{ '\xE2', '\x80', '\x85' },	// U+2005
						{ '\xE2', '\x80', '\x86' },	// U+2006
						{ '\xE2', '\x80', '\x87' },	// U+2007
						{ '\xE2', '\x80', '\x88' },	// U+2008
						{ '\xE2', '\x80', '\x89' },	// U+2009
						{ '\xE2', '\x80', '\x8A' },	// U+200A
						{ '\xE2', '\x80', '\xA8' },	// U+2028 LS
						{ '\xE2', '\x80', '\xA9' },	// U+2029 PS
						{ '\xE2', '\x80', '\xAF' },	// U+202F
						{ '\xE2', '\x81', '\x9F' },	// U+205F
						{ '\xE3', '\x80', '\x80' },	// U+3000
						{ '\xEF', '\xBB', '\xBF' },	// U+FEFF BOM
					};
					const size_t rest = static_cast<size_t>(json.cend() - p);
					for (const auto& w : tbl) {
						if (w.size() <= rest && std::equal(w.begin(), w.end(), p)) return w.size();	// 一致?
					}
					return 0;
				}

				// 空白を読み飛ばす
				void skipWhitespace() {
					while (it != json.cend()) {
						const size_t n = whitespaceLen(it, opt.extendedWhitespace);
						if (n == 0) break;									// 空白ではない
						it += n;
					}
				}

				// 位置 it が引用符なしのキー(識別子)なら、それを読んで out に設定し、it を次の位置に進めて true を返す。識別子でなければ false (it は動かない)
				// 先頭: 英字, '_', '$', 非ASCII文字(空白類を除く), \uXXXX   2文字目以降: 先頭に使える文字と数字
				bool readIdentifier(string& out) {
					const auto start = it;
					string r;
					auto p = start;
					while (p != json.cend()) {
						unsigned char c = static_cast<unsigned char>(*p);
						if (c == '\\') {											// \uXXXX
							if (json.cend() - p < 2 || p[1] != 'u') break;
							it = p;
							const string d = readUnicodeEscape();					// 不正なら throw
							p = it;
							it = start;
							if (d.size() == 1) c = static_cast<unsigned char>(d[0]);	// ASCII は直接書いた場合と同じ規則で判定する
							else { r += d; continue; }
							const bool ok = (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || c == '_' || c == '$' || (c >= '0' && c <= '9' && !r.empty());
							if (!ok) throw ParseException("", json, p);
							r += d;
							continue;
						}
						const bool ascii = (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || c == '_' || c == '$';
						const bool digit = (c >= '0' && c <= '9');
						if (!(ascii || (digit && !r.empty()) || (c >= 0x80 && whitespaceLen(p, true) == 0))) break;
						r += *p;
						++p;
					}
					if (p == start) return false;
					out = r;
					it = p;
					return true;
				}

				// 文字列を読み込んだときの共通処理 (オブジェクトのキーならキーとして、そうでなければ値として設定する)
				void setString(const string& text) {
					if (flags.objectKey == 1) {							// オブジェクトのキーなら
						auto& parent = **parents.rbegin();
						assert(parent.isType(Type::Map));
						auto& v = parent[text];
						v.clear();										// 2度目以降の登場は後勝ち(JSONの仕様)
						parents.push_back(&v);
						flags.all = 0;									// 次トークン
						flags.objectKey = 2;							// オブジェクトのキーの後のコロン
						return;
					}
					setValue(JsonT(text));
				}

				// コメントを読み飛ばす (opt.comment が有効で、現在位置がコメントの開始のとき)
				// 戻り値 true:コメントを読み飛ばした false:コメントではない
				bool skipComment() {
					if (!opt.comment) return false;
					const size_t rest = static_cast<size_t>(json.cend() - it);
					static const stringtype::value_type lineOpen[] = { '/', '/' };	// "//" 行コメントの開始
					if (rest >= sizeof(lineOpen) && std::equal(lineOpen, lineOpen + sizeof(lineOpen), it)) {
						// 行コメントは、改行 (LF, CR, U+2028, U+2029) で終わる
						auto p = it + sizeof(lineOpen);
						while (p != json.cend()) {
							if (*p == '\n' || *p == '\r') { ++p; break; }
							if (json.cend() - p >= 3 && p[0] == '\xE2' && p[1] == '\x80' && (p[2] == '\xA8' || p[2] == '\xA9')) { p += 3; break; }	// U+2028, U+2029
							++p;
						}
						it = p;
						return true;
					}
					static const stringtype::value_type blockOpen[] = { '/', '*' };	// "/*" ブロックコメントの開始
					if (rest >= sizeof(blockOpen) && std::equal(blockOpen, blockOpen + sizeof(blockOpen), it)) {
						static const stringtype::value_type close[] = { '*', '/' };	// "*/" ブロックコメントの終了
						const auto p = std::search(it + sizeof(blockOpen), json.cend(), close, close + sizeof(close));
						if (p == json.cend()) throw ParseException("", json, it + sizeof(blockOpen));	// 閉じていない
						it = p + sizeof(close);
						return true;
					}
					return false;
				}
			}state(sJson, opt);

			try {
				while (true) {
					if (state.flags.all == 0) throw ParseException("", state.json, state.it);
					if (state.parents.empty()) throw ParseException("", state.json, state.it);

					state.skipWhitespace();							// 空白を読み飛ばす
					if (state.skipComment()) continue;			// コメントを読み飛ばす

					// 終了?
					if (state.it == state.json.cend()) {
						if (!state.flags.bFinish) throw ParseException("", state.json, state.it);
						break;
					}
					if (state.flags.bFinish) throw ParseException("", state.json, state.it);	// 文末の後(値が完結した後)に、空白とコメント以外の文字がある

					// 引用符なしのキー
					if (state.opt.unquotedKey && state.flags.objectKey == 1) {
						string key;
						if (state.readIdentifier(key)) {
							state.setString(key);
							continue;
						}
					}

					std::match_results<stringtype::const_iterator> m;

					// トークン取得
					const string sToken = [&] {
						string s;
						const string quote = state.opt.singleQuote ? "[\"']" : "\\\"";		// 文字列の開始(" あるいは ' )
						if (state.flags.bBegin)	s += "\\{|\\["		"|";			// オブジェクトあるいは配列の開始
						switch (state.flags.end) {
						case 0:									break;
						case 1:		s += "\\}"				"|"; break;		// オブジェクト終了
						case 2:		s += "\\}|\\,"			"|"; break;		// オブジェクト終了あるいはカンマ
						case 3:		s += "\\]"				"|"; break;		// 配列終了
						case 4:		s += "\\]|\\,"			"|"; break;		// 配列終了あるいはカンマ
						default:	assert(false);
						}
						switch (state.flags.objectKey) {
						case 0:									break;
						case 1:		s += quote + "|";			break;		// オブジェクトのキー(の最初の " あるいは ' )
						case 2:		s += ":"				"|"; break;		// オブジェクトのキーの後のコロン
						default:	assert(false);
						}
						if (state.flags.value) {
							// 数値 (整数部の先頭が0の数値(01など)は不正。選択肢は先に書いたものが優先されるので、16進数は10進数より前に置く)
							string number;
							if (state.opt.hexNumber)	number += "0[xX][0-9a-fA-F]+|";				// 16進数
							if (state.opt.nonFinite)	number += "Infinity|NaN|";					// 無限大、非数
							const string frac = state.opt.trailingDecimalPoint ? "\\.[0-9]*" : "\\.[0-9]+";	// 小数部 (1. を許可するか)
							number += state.opt.leadingDecimalPoint
								? "(?:(?:0|[1-9][0-9]*)(?:" + frac + ")?|\\.[0-9]+)(?:[eE][+-]?[0-9]+)?"	// 10進数 (.5 を許可)
								: "(?:0|[1-9][0-9]*)(?:" + frac + ")?(?:[eE][+-]?[0-9]+)?";				// 10進数
							s +=
								quote + "|"	// 値 文字列(の最初の " あるいは ' )
								"true|false|null"							"|"	// 値 true|false|null
								"(" + string(state.opt.plusSign ? "[+-]?" : "-?") + "(?:" + number + "))" + "|";	// 値 数値
						}
						s.pop_back();	// 末尾の "|" を取る
						auto ic = state.regexCache.find(s);
						if (ic == state.regexCache.end()) ic = state.regexCache.insert(std::make_pair(s, std::regex("(" + s + ")"))).first;
						if (regex_search(state.it, state.json.cend(), m, ic->second, std::regex_constants::match_continuous)) {
							state.it = m[0].second;		// 次の位置
							return m[1].str();
						}
						return string();
					}();

					// 文字列を読み込む (開始の " あるいは ' は読み込み済み)
					static const std::function<void(State&)> parseString = [](State& state) {
						const string sText = [&]() {			// 文字列デコード (開始のクォートは読み込み済み)
							string result;
							auto& it = state.it;
							const char quote = *(it - 1);			// 開始のクォート (" あるいは ' )。同じ文字で終わる
							const auto end = state.json.cend();
							const bool allowRawCtl = state.opt.allowRawControlChars;
							const bool allowExt = state.opt.extendedEscape;
							const bool allowLineCont = state.opt.lineContinuation;
							while (true) {
								const auto begin = it;
								while (it != end && *it != quote && *it != '\\' && *it != '\n' && *it != '\r' && (allowRawCtl || static_cast<unsigned char>(*it) >= 0x20)) ++it;	// 通常の文字をまとめて取得
								result.append(begin, it);
								if (it == end) throw ParseException("", state.json, it);		// 文字列が閉じていない
								if (*it == quote) {								// 文字列終了
									++it;
									break;
								}
								if (*it != '\\') throw ParseException("", state.json, it);	// 文字列内の生の改行、あるいはエスケープされていない制御文字
								if (end - it < 2) throw ParseException("", state.json, it);

								{// 行継続 "\" + 改行 (LF, CR, CRLF, U+2028, U+2029)
									const auto before = it;
									if (it[1] == '\n') {		// LF
										it += 2;					// 次の位置
									} else if (it[1] == '\r') {	// CR,CRLF
										it += ((end - it >= 3 && it[2] == '\n') ? 3 : 2);		// 次の位置
									} else if (end - it >= 4 && it[1] == '\xE2' && it[2] == '\x80' && (it[3] == '\xA8' || it[3] == '\xA9')) {	// U+2028, U+2029
										it += 4;					// 次の位置
									}
									if (before != it) {
										if (!allowLineCont) throw ParseException("", state.json, it);
										continue;
									}
								}

								// 単純なエスケープ
								if ([&] {
									switch (it[1]) {
									case '"':	result += '"';	break;
									case '\\':	result += '\\';	break;
									case '/':	result += '/';	break;
									case 'b':	result += '\b';	break;
									case 'f':	result += '\f';	break;
									case 'n':	result += '\n';	break;
									case 'r':	result += '\r';	break;
									case 't':	result += '\t';	break;
									default: return false;	// それ以外
									}
									it += 2;	// 次の位置
									return true;	// continue
								}()) continue;

								if (it[1] == 'u') {		// "\uXXXX" UTF-16 → UTF-8
									result += state.readUnicodeEscape();
									continue;
								}

								// ' で囲んだ文字列の中の \' は、extendedEscape が無効でも使える (そうでないと ' を書けない)
								if (it[1] == '\'' && quote == '\'') {
									result += '\'';
									it += 2;
									continue;
								}

								// これ以降はJSON5（allowExt）の処理のみ
								if (!allowExt) throw ParseException("", state.json, it);

								if (it[1] == '\'') {
									result += '\'';
									it += 2;
									continue;
								}
								if (it[1] == 'v') {
									result += '\v';
									it += 2;
									continue;
								}
								if (it[1] == '0') {	// "\0" (直後に数字が続く場合は不可)
									if (end - it >= 3 && it[2] >= '0' && it[2] <= '9') throw ParseException("", state.json, it);
									result += '\0';
									it += 2;
									continue;
								}
								if (it[1] == 'x') {	// "\xHH" (U+00HH)
									if (end - it < 4) throw ParseException("", state.json, it);
									int cp = 0;
									for (int k = 2; k < 4; k++) {
										const char c = it[k];
										int d;
										if (c >= '0' && c <= '9')		d = c - '0';
										else if (c >= 'a' && c <= 'f')	d = c - 'a' + 10;
										else if (c >= 'A' && c <= 'F')	d = c - 'A' + 10;
										else throw ParseException("", state.json, it);
										cp = cp * 16 + d;
									}
									if (cp < 0x80) {									// UTF-8 に変換
										result += static_cast<char>(cp);
									} else {
										result += static_cast<char>(0xC0 | (cp >> 6));
										result += static_cast<char>(0x80 | (cp & 0x3F));
									}
									it += 4;
									continue;
								}

								// その他
								if (it[1] >= '1' && it[1] <= '9') throw ParseException("", state.json, it); // 数字は不可 ("\0" 以外)
								++it;												// "\" だけ読み飛ばす。次の文字は通常の文字として取り込まれる (\a は a)
								continue;
							}
							return result;
						}();

						state.setString(sText);
					};

					static const std::map<string, std::function<void(State&)>> mapToken{

						{ "{", [](State& state) {		// オブジェクト開始
							auto& parent = **state.parents.rbegin();
							if (parent.isType(Type::Array)) {				// 配列の中の要素なら
								auto& v = parent[parent.m_array.size()];	// 要素を追加
								v.ensureMap();								// オブジェクトに設定
								state.parents.push_back(&v);				// 親リストに自身を追加
							} else {
								if (!parent.isNull()) throw ParseException("", state.json, state.it);
								parent.ensureMap();							// オブジェクトに設定
							}
							if (state.parents.size() > state.opt.maxDepth) throw ParseException("", state.json, state.it);	// 入れ子が深すぎる
							state.flags.all = 0;
							state.flags.objectKey = 1;						// 次トークン(オブジェクトのキー)
							state.flags.end = 1;							// 次トークン(オブジェクト終了)
						} },

						{ ":", [](State& state) {		// オブジェクトのキーの後のコロン
							state.flags.all = 0;						// 次トークン
							state.flags.bBegin = true;					// オブジェクトあるいは配列の開始
							state.flags.value = 1;						// オブジェクトの中の値
						} },

						{ "}", [](State& state) {		// オブジェクト終了
							auto& parent = **state.parents.rbegin();
							if (!parent.isType(Type::Map)) throw ParseException("", state.json, state.it);
							state.setEnd();
						} },

						{ "[", [](State& state) {		// 配列開始
							auto& parent = **state.parents.rbegin();
							if (parent.isType(Type::Array)) {				// 配列の中の要素なら
								auto& v = parent[parent.m_array.size()];	// 要素を追加
								v.ensureArray();							// 配列に設定
								state.parents.push_back(&v);
							} else {
								if (!parent.isNull()) throw ParseException("", state.json, state.it);
								parent.ensureArray();					// 配列に設定
							}
							if (state.parents.size() > state.opt.maxDepth) throw ParseException("", state.json, state.it);	// 入れ子が深すぎる
							state.flags.all = 0;						// 次トークン
							state.flags.bBegin = true;					// オブジェクトあるいは配列の開始
							state.flags.value = 2;						// 配列の中の値
							state.flags.end = 3;						// 配列終了
						} },

						{ "]", [](State& state) {		// 配列終了
							auto& parent = **state.parents.rbegin();
							if (!parent.isType(Type::Array)) throw ParseException("", state.json, state.it);
							state.setEnd();
						} },

						{ ",", [](State& state) {		// カンマ
							switch (state.flags.end) {
							case 2:										// オブジェクト終了あるいはカンマ
								state.flags.all = 0;								// 次トークン
								state.flags.objectKey = 1;							// オブジェクトのキー
								if (state.opt.trailingComma) state.flags.end = 1;	// オブジェクト終了
								return;
							case 4:										// 配列終了あるいはカンマ
								state.flags.all = 0;								// 次トークン
								state.flags.bBegin = true;							// オブジェクトあるいは配列の開始
								state.flags.value = 2;								// 配列の中の値
								if (state.opt.trailingComma) state.flags.end = 3;	// 配列終了
								return;
							}
							throw ParseException("", state.json, state.it);
						} },

						{ "true", [](State& state) {		// true
							state.setValue(JsonT(true));
						} },

						{ "false", [](State& state) {	// false
							state.setValue(JsonT(false));
						} },

						{ "null", [](State& state) {		// null
							state.setValue(JsonT(nullptr));
						} },

						{ "\"", parseString },		// 文字列
						{ "'", parseString },		// 文字列 (singleQuote 有効時のみ、トークンとして現れる)

					};
					const auto i = mapToken.find(sToken);
					if (i != mapToken.end()) {
						i->second(state);
						continue;
					}

					// それ以外は数値
					state.setValue(
						[&] {
						const bool neg = sToken[0] == '-';
						const string body = (sToken[0] == '-' || sToken[0] == '+') ? sToken.substr(1) : sToken;	// 符号を除いた部分
						if (body == "Infinity") return JsonT(neg ? -std::numeric_limits<double>::infinity() : std::numeric_limits<double>::infinity());
						if (body == "NaN") return JsonT(std::numeric_limits<double>::quiet_NaN());
						if (body.size() > 2 && body[0] == '0' && (body[1] == 'x' || body[1] == 'X')) {	// 16進数
							std::uintmax_t n = 0;
							double d = 0;
							bool overflow = false;
							for (size_t i = 2; i < body.size(); i++) {
								const unsigned v = body[i] <= '9' ? static_cast<unsigned>(body[i] - '0') : static_cast<unsigned>((body[i] | 0x20) - 'a' + 10);
								d = d * 16 + v;
								if (n > ((std::numeric_limits<std::uintmax_t>::max)() - v) / 16) overflow = true;
								else n = n * 16 + v;
							}
							if (!overflow) {				// 整数に収まるなら整数
								const auto imax = static_cast<std::uintmax_t>((std::numeric_limits<std::intmax_t>::max)());
								if (!neg && n <= imax) return JsonT(static_cast<std::intmax_t>(n));
								if (neg && n <= imax) return JsonT(-static_cast<std::intmax_t>(n));
								if (neg && n == imax + 1) return JsonT((std::numeric_limits<std::intmax_t>::min)());
							}
							return JsonT(neg ? -d : d);		// 収まらないなら double
						}
						std::smatch m;
						static const std::regex r("^[+-]?[0-9]+$");
						if (regex_search(sToken, m, r)) {	// 整数なら
							try {
								return JsonT(static_cast<intmax_t>(stoll(sToken)));
							} catch (const std::exception&) {
							}
						}
						return JsonT(stod(sToken));			// doubleで処理
					}());

				}//while(true)
			} catch (const std::exception& e) {
				throw ParseException(e.what(), state.json, state.it);
			} catch (...) {
				throw;
			}
			return std::move(state.result);
		}
#ifdef __cpp_lib_char8_t
		static JsonT parse(const std::u8string_view& sJson, const ParseOptions& opt = ParseOptions()) noexcept(false) {
			return parse(std::string(reinterpret_cast<const char*>(sJson.data()), sJson.size()), opt);
		}
#endif

		// JSON文字列を出力
		struct Stringify {
			struct Format {
				// 出力する構文
				//   Json :	JSON。JavaScript の JSON.stringify() に合わせる。
				//			NaN, Infinity, -Infinity は表現できないので null を出力する。
				//   Json5 :	JSON5。NaN, Infinity, -Infinity をそのまま出力する。
				enum class Syntax {
					Json,
					Json5,
				};
				std::string	lf;
				std::string	indent;
				std::string	colon = ":";
				Syntax		syntax = Syntax::Json;

				Format() {}
				Format(const std::string& lf_, const std::string& indent_, const std::string& colon_, Syntax syntax_ = Syntax::Json) :lf(lf_), indent(indent_), colon(colon_), syntax(syntax_) {}
				// JSON5 で出力する (改行・インデントなし)
				static Format json5() {
					Format f;
					f.syntax = Syntax::Json5;
					return f;
				}
			};
			static const Format standard;

			const JsonT& json;
			const Format& format;
			Stringify(const JsonT& j, const Format& f = Stringify::standard)
				:json(j), format(f)
			{}
		};
		std::string stringify() const {
			return stringify(typename Stringify::Format());
		}
		std::string stringify(const typename Stringify::Format& sf) const {
			std::stringstream ss;
			ss << Stringify(*this, sf);
			return ss.str();
		}
		friend std::ostream& operator<<(std::ostream& os, const JsonT& json) {
			os << Stringify(json, typename Stringify::Format());
			return os;
		}
		friend std::ostream& operator<<(std::ostream& os, const Stringify& t) {
			using std::string;
			struct F {
				static string escape(const string& s) {	// 文字列エスケープ処理
					if (std::none_of(s.begin(), s.end(), [](char c) { return static_cast<unsigned char>(c) < 0x20 || c == '"' || c == '\\' || c == '/'; })) return s;	// エスケープが必要な文字がなければそのまま返す(高速化)
					string r;
					r.reserve(s.size());
					for (const char c : s) {
						switch (c) {
						case '"':	r += R"(\")";	break;
						case '\\':	r += R"(\\)";	break;
						case '/':	r += R"(\/)";	break;
						case '\b':	r += R"(\b)";	break;
						case '\f':	r += R"(\f)";	break;
						case '\n':	r += R"(\n)";	break;
						case '\r':	r += R"(\r)";	break;
						case '\t':	r += R"(\t)";	break;
						default:
							if (static_cast<unsigned char>(c) < 0x20) {	// その他の制御文字(0x00～0x1F)は \u00XX
								static const char hex[] = "0123456789abcdef";
								r += R"(\u00)";
								r += hex[(static_cast<unsigned char>(c) >> 4) & 0xf];
								r += hex[static_cast<unsigned char>(c) & 0xf];
							} else {
								r += c;
							}
							break;
						}
					}
					return r;
				};

				static void f(std::ostream& os, const JsonT& j, const typename Stringify::Format& f, const std::string& depth) {
					switch (j.type()) {
					case Type::Null:
						os << "null";
						break;
					case Type::Bool:
						os << std::boolalpha << j.m_bool;
						break;
					case Type::Float:
						if (std::isfinite(j.m_float)) {
							os << j.m_float;
						} else if (f.syntax == Stringify::Format::Syntax::Json5) {		// JSON5: NaN, Infinity, -Infinity
							os << (std::isnan(j.m_float) ? "NaN" : (j.m_float < 0 ? "-Infinity" : "Infinity"));
						} else {												// JSON: 表現できないので null (JavaScript の JSON.stringify() と同じ)
							os << "null";
						}
						break;
					case Type::Int:
						os << j.m_int;
						break;
					case Type::String:
						os << "\"" + escape(j.m_string) + "\"";
						break;
					case Type::Array:
						os << "[" << f.lf;
						for (auto it = j.m_array.cbegin(); it != j.m_array.cend(); it++) {
							if (it != j.m_array.cbegin()) os << "," << f.lf;
							os << depth << f.indent;
							F::f(os, *it, f, depth + f.indent);
						}
						os << f.lf << depth << "]";
						break;
					case Type::Map:
						os << "{" << f.lf;
						for (auto it = j.m_map.cbegin(); it != j.m_map.cend(); it++) {
							if (it != j.m_map.cbegin()) os << "," << f.lf;
							os << depth << f.indent;
							os << "\"" + escape(it->first) + "\"" + f.colon;
							F::f(os, it->second, f, depth + f.indent);
						}
						os << f.lf << depth << "}";
						break;
					default:
						assert(false);
					}
				}
			};
			F::f(os, t.json, t.format, "");
			return os;
		}

	};
	template <class T> const JsonT<T>					JsonT<T>::m_emptyJson;
	template <class T> const std::string				JsonT<T>::m_emptyString;
	template <class T> const typename JsonT<T>::Array	JsonT<T>::m_emptyArray;
	template <class T> const typename JsonT<T>::Map		JsonT<T>::m_emptyMap;
	template <class T> const typename JsonT<T>::Stringify::Format	JsonT<T>::Stringify::standard("\n", "  ", ": ");
	typedef JsonT<> Json;
}

#undef RLIB_JSON_UTF16_CODECVT
