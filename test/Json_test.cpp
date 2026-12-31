#include "../Json.h"

#include "./tinytest.h"

#include <set>

#if defined(_MSC_VER)
#pragma warning(disable : 4566)
#endif

// 機能を個別に確認するときの土台。 JSON に、コメントと末尾のカンマだけを加えたもの (ParseOptions の既定は JSON5 の全機能が有効)
static rlib::Json::ParseOptions jsonOptions() {
	rlib::Json::ParseOptions o = rlib::Json::ParseOptions::json();
	o.comment = true;
	o.trailingComma = true;
	return o;
}

static rlib::TinyTest t("json_test", [] {

	{// version 表示
		const auto v = rlib::Json::version();
		const auto s = rlib::TinyTest::format("rlib::Json version %d.%d.%d", std::get<0>(v), std::get<1>(v), std::get<2>(v));
		TINYTEST_MESSAGE(s);
	}

	// example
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
			{ "a", 123 },										//	{	"a": 123,
			{ "b", Json::Array{ 456, "ABC", 0.5 } },			//		"b": [456, "ABC", 0.5],
			{ "c", Json::Map{								//		"c": {
				{ "d", true },								//			"d": true,
				{ "e", nullptr },								//			"e": null
			} },												//		}
		};													//	}
		std::map<Json, int> map{ { j,0 },{ j1,1 } };			// std::map, set などのキーにすることが可能です
		const Json& c = j1.at("f");							// at() で参照すると範囲外の場合に例外が発生します
	} catch (rlib::Json::ParseException& e) {				// パース 失敗
		std::cerr << e.what() << std::endl;
	} catch (std::out_of_range& e) {						// 範囲外参照
		std::cerr << e.what() << std::endl;
	}

	try {
		using Json = rlib::Json;

		{// set type
			TINYTEST_MESSAGE("set type");
			std::string str0("a");
			const std::string str1("a");
			bool b0 = true;
			const bool b1 = false;
			float f0 = 0;
			const float f1 = 1;
			double d0 = 0;
			const double d1 = 1;
			char c0 = 0;
			const char c1 = 1;
			unsigned char uc0 = 0;
			const unsigned char uc1 = 1;
			int i0 = 0;
			const int i1 = 1;
			unsigned int ui0 = 0;
			const unsigned int ui1 = 1;
			short s0 = 0;
			const short s1 = 1;
			unsigned short us0 = 0;
			const unsigned short us1 = 1;
			long long ll0 = 0;
			const long long ll1 = 1;
			unsigned long long  ull0 = 0;
			const unsigned long long  ull1 = 1;
			Json j = Json::Map{
				{ "null", Json::Array{ nullptr } },
				{ "bool", Json::Array{ true, false, b0, b1 } },
				{ "string", Json::Array{ "a", str0, str1 } },
				{ "string2",{ "a","b" } },
				{ "float", Json::Array{ 0.0, 1.0f, -123.456e+2, f0, f1, d0, d1 } },
				{ "int", Json::Array{
					0, -1, 123,
					c0,c1,uc0,uc1,
					i0,i1,ui0,ui1,
					s0,s1,us0,us1,
					ll0,ll1,ull0,ull1,
				} },
				{ "int2",{ 1,2,3,4 } },		// std::initializer_list
			};
			for (auto& i : j["null"].get<Json::Array>()) TINYTEST_CHECK(i.isType(Json::Type::Null));
			for (auto& i : j["bool"].get<Json::Array>()) TINYTEST_CHECK(i.isType(Json::Type::Bool));
			for (auto& i : j["string"].get<Json::Array>()) TINYTEST_CHECK(i.isType(Json::Type::String));
			for (auto& i : j["string2"].get<Json::Array>()) TINYTEST_CHECK(i.isType(Json::Type::String));
			for (auto& i : j["float"].get<Json::Array>()) TINYTEST_CHECK(i.isType(Json::Type::Float));
			for (auto& i : j["int"].get<Json::Array>()) TINYTEST_CHECK(i.isType(Json::Type::Int));
			for (auto& i : j["int2"].get<Json::Array>()) TINYTEST_CHECK(i.isType(Json::Type::Int));
		}

		{// singles
			TINYTEST_MESSAGE("singles");
			TINYTEST_CHECK(Json::parse(R"(null)").isType(Json::Type::Null));
			TINYTEST_CHECK(Json::parse(R"(true)").get<bool>() == true);
			TINYTEST_CHECK(Json::parse(R"(false)").get<bool>() == false);
			TINYTEST_CHECK(Json::parse(R"("abc")").get<std::string>() == "abc");
			TINYTEST_CHECK(Json::parse(R"(123)").get<int>() == 123);
			TINYTEST_CHECK_CLOSE(Json::parse(u8R"(456.789)").get<double>(), 456.789, 0.001);
			TINYTEST_CHECK(Json::parse(R"(" ")").get<std::string>() == " ");
			TINYTEST_CHECK_THROW(Json::parse(R"("	")", Json::ParseOptions::json()), Json::ParseException);		// エスケープなしのタブは不正 (JSON の仕様)
			TINYTEST_CHECK(Json::parse(R"("	")", Json::ParseOptions::json5()).get<std::string>() == "\t");	// JSON5 の仕様では許可
			TINYTEST_CHECK_THROW(Json::parse("\"\\\""), Json::ParseException);			// "\"
			TINYTEST_CHECK_THROW(Json::parse(R"("\a")", Json::ParseOptions::json()), Json::ParseException);		// 未定義のエスケープ文字
		}

		{// key name
			TINYTEST_MESSAGE("key name");
			const auto j = Json::parse(u8R"({"!\"#$%&'()=~|{}`_?>< +-@;:[]\\,./" : "!\"#$%&'()=~|{}`_?>< +-@;:[]\\,./"})");
			const auto s = R"(!"#$%&'()=~|{}`_?>< +-@;:[]\,./)";
			TINYTEST_CHECK(j[s].get<std::string>() == s);
#ifdef __cpp_lib_char8_t
			TINYTEST_CHECK(j[s].get<std::u8string>() == reinterpret_cast<const char8_t*>(s));
#endif
			const std::string jsonStr = j.stringify();
			TINYTEST_CHECK(j == Json::parse(jsonStr));
#ifdef __cpp_lib_string_view
			TINYTEST_CHECK(j == Json::parse(std::string_view(jsonStr)));
#endif
#ifdef __cpp_lib_char8_t
			const std::u8string jsonU8(reinterpret_cast<const char8_t*>(jsonStr.data()), jsonStr.size());
			TINYTEST_CHECK(j == Json::parse(jsonU8));
			TINYTEST_CHECK(j == Json::parse(std::u8string_view(jsonU8)));
#endif
		}

		{// etc
			TINYTEST_MESSAGE("etc");
			const auto j = Json::parse(
				u8R"([						// 配列
						123,				// 数字
						"abc",				// 文字列
						null,				// null
						true,				// true
						false,				// false
						{					/* オブジェクト */
							"a":			/*
											 * 複数行コメント
											 */
								456.789,
							"b": 555,
							"":"empty",		// 空文字キー
							" ":"space",	// 空白文字キー
							"\"":"dq",
							"\\":"bslash",
							"/":"slash",
							"\b":"bs",		// バックスペース
							"\f":"ff",		// 改ページ
							"\n":"cr",		// CR
							"\r":"lf",		// LF
							"\t":"tab",		// タブ
							"~":"tilde",
						}
					]						// 閉じる
				)");
			TINYTEST_CHECK(j[0].get<int>() == 123);
			TINYTEST_CHECK(j[1].get<std::string>() == "abc");
			TINYTEST_CHECK(j[2].isType(Json::Type::Null));
			TINYTEST_CHECK(j[3].get<bool>() == true);
			TINYTEST_CHECK(j[4].get<bool>() == false);
			TINYTEST_CHECK_CLOSE(j[5]["a"].get<double>(), 456.789, 0.001);
			TINYTEST_CHECK(j[5][""].get<std::string>() == "empty");
			TINYTEST_CHECK(j[5][" "].get<std::string>() == "space");
			TINYTEST_CHECK(j[5]["\""].get<std::string>() == "dq");
			TINYTEST_CHECK(j[5]["\\"].get<std::string>() == "bslash");
			TINYTEST_CHECK(j[5]["/"].get<std::string>() == "slash");
			TINYTEST_CHECK(j[5]["\b"].get<std::string>() == "bs");
			TINYTEST_CHECK(j[5]["\f"].get<std::string>() == "ff");
			TINYTEST_CHECK(j[5]["\n"].get<std::string>() == "cr");
			TINYTEST_CHECK(j[5]["\r"].get<std::string>() == "lf");
			TINYTEST_CHECK(j[5]["\t"].get<std::string>() == "tab");
			TINYTEST_CHECK(j[5]["~"].get<std::string>() == "tilde");
			// JSON Pointer
			TINYTEST_CHECK(j.at(Json::Pointer("")) == j);
			TINYTEST_CHECK(j.at(Json::Pointer(R"(/5/b)")).get<int>() == 555);
			TINYTEST_CHECK(j.at(Json::Pointer(R"(/5/)")).get<std::string>() == "empty");
			TINYTEST_CHECK(j.at(Json::Pointer(R"(/5/ )")).get<std::string>() == "space");
			TINYTEST_CHECK(j.at(Json::Pointer(R"(/5/\")")).get<std::string>() == "dq");
			TINYTEST_CHECK(j.at(Json::Pointer(R"(/5/\\)")).get<std::string>() == "bslash");
			TINYTEST_CHECK(j.at(Json::Pointer(R"(/5/~1)")).get<std::string>() == "slash");
			TINYTEST_CHECK(j.at(Json::Pointer(R"(/5/\b)")).get<std::string>() == "bs");
			TINYTEST_CHECK(j.at(Json::Pointer(R"(/5/\f)")).get<std::string>() == "ff");
			TINYTEST_CHECK(j.at(Json::Pointer(R"(/5/\n)")).get<std::string>() == "cr");
			TINYTEST_CHECK(j.at(Json::Pointer(R"(/5/\r)")).get<std::string>() == "lf");
			TINYTEST_CHECK(j.at(Json::Pointer(R"(/5/\t)")).get<std::string>() == "tab");
			TINYTEST_CHECK(j.at(Json::Pointer(R"(/5/~0)")).get<std::string>() == "tilde");
			TINYTEST_CHECK_THROW(j.at(Json::Pointer("/")), std::out_of_range);
			TINYTEST_CHECK_THROW(j.at(Json::Pointer("/5/b/")), std::out_of_range);
			TINYTEST_CHECK_THROW(j.at(Json::Pointer("/10/b/")), std::out_of_range);
			TINYTEST_CHECK_THROW(j.at(Json::Pointer("e/10/b/")), std::out_of_range);
			TINYTEST_CHECK_THROW(j.at(Json::Pointer("0/10/b/")), std::out_of_range);
			TINYTEST_CHECK_THROW(j.at(Json::Pointer(R"(/5/~)")), std::out_of_range);
			// stringify
			TINYTEST_CHECK(j == Json::parse(j.stringify()));
			TINYTEST_CHECK(Json::parse(j.stringify()) == Json::parse(j.stringify(Json::Stringify::standard)));
		}

		{// etc2
			TINYTEST_MESSAGE("etc2");
			const auto j = Json::parse(
				u8R"({
						"123": true			// 数字だけの文字列
					}
				)");
			TINYTEST_CHECK(j["123"].get<bool>());
			TINYTEST_CHECK(j.at(Json::Pointer(R"(/123)")).get<bool>());
			// stringify
			TINYTEST_CHECK(j == Json::parse(j.stringify()));
		}

		{// JSON Pointer
			TINYTEST_MESSAGE("JSON Pointer");
			const auto j = Json::parse(u8R"(
				{
					"foo": ["bar", "baz"] ,
					"" : 0,
					"a/b" : 1,
					"c%d" : 2,
					"e^f" : 3,
					"g|h" : 4,
					"i\\j" : 5,
					"k\"l" : 6,
					" " : 7,
					"m~n" : 8
				})");
			TINYTEST_CHECK(j.at(Json::Pointer(R"(/foo)")) == Json::parse(R"(["bar", "baz"])"));
			TINYTEST_CHECK(j.at(Json::Pointer(R"(/foo/0)")).get<std::string>() == "bar");
			TINYTEST_CHECK(j.at(Json::Pointer(R"(/)")).get<int>() == 0);
			TINYTEST_CHECK(j.at(Json::Pointer(R"(/a~1b)")).get<int>() == 1);
			TINYTEST_CHECK(j.at(Json::Pointer(R"(/c%d)")).get<int>() == 2);
			TINYTEST_CHECK(j.at(Json::Pointer(R"(/e^f)")).get<int>() == 3);
			TINYTEST_CHECK(j.at(Json::Pointer(R"(/g|h)")).get<int>() == 4);
			TINYTEST_CHECK(j.at(Json::Pointer(R"(/i\\j)")).get<int>() == 5);
			TINYTEST_CHECK(j.at(Json::Pointer(R"(/k\"l)")).get<int>() == 6);
			TINYTEST_CHECK(j.at(Json::Pointer(R"(/ )")).get<int>() == 7);
			TINYTEST_CHECK(j.at(Json::Pointer(R"(/m~0n)")).get<int>() == 8);
			TINYTEST_CHECK(j == Json::parse(j.stringify()));

			{
				const std::string s = "/";
				TINYTEST_CHECK(j.at(Json::Pointer(s.data())).get<int>() == 0);
				TINYTEST_CHECK(j.at(Json::Pointer(s)).get<int>() == 0);
#ifdef __cpp_lib_string_view
				TINYTEST_CHECK(j.at(Json::Pointer(std::string_view(s))).get<int>() == 0);
#endif
			}
#ifdef __cpp_lib_char8_t
			{
				const std::u8string s = u8"/";
				TINYTEST_CHECK(j.at(Json::Pointer(s.data())).get<int>() == 0);
				TINYTEST_CHECK(j.at(Json::Pointer(s)).get<int>() == 0);
				TINYTEST_CHECK(j.at(Json::Pointer(std::u8string_view(s))).get<int>() == 0);
			}
#endif
		}

		TINYTEST_MESSAGE("float");
		for (auto i : { "%8.5e","%lf" }) {
			std::vector<double> l = {
				-111.1, 0.0, 1.23456789, 123.456789, -1.23456789, -123.456789,
				(std::numeric_limits<double>::max)(),
				// (std::numeric_limits<double>::min)(),	← "2.22507e-308" となり stod() で例外が発生するので
			};
			for (auto n : l) {
				const auto s = rlib::TinyTest::format(rlib::TinyTest::format("%s", i), n);
				const auto json = Json::parse(s);
				auto r0 = json.get<double>();
				if (r0 > -0.01 && r0 < 0.01) {
					TINYTEST_CHECK_SMALL(n - r0, 0.001);
				} else {
					TINYTEST_CHECK_CLOSE(n, r0, 0.001);
				}
				auto r1 = json.get<intmax_t>();
				TINYTEST_CHECK(std::llroundl(n) == r1);
			}
		}

		{// int
			TINYTEST_MESSAGE("int");
			std::vector<std::intmax_t> l = {
				0, 1, 123, -1, -123, 0x7fffffffffffffff, 0xfffffffffffffff,
				(std::numeric_limits<std::intmax_t>::max)(),  (std::numeric_limits<std::intmax_t>::min)()
			};
			for (auto n : l) {
				const auto s = rlib::TinyTest::format(R"(
						{"a" : %lld}
					)", n);
				auto json = Json::parse(s);
				auto r0 = json["a"].get<double>();
				TINYTEST_CHECK_CLOSE(static_cast<double>(n), r0, 0.001);
				auto r1 = json["a"].get<intmax_t>();
				TINYTEST_CHECK(n == r1);
			}
		}

		{// 大きい整数(doubleで処理する)
			TINYTEST_MESSAGE("large int");
			const auto j = Json::parse(u8R"(123456789123456789123456789)");
			TINYTEST_CHECK_CLOSE(j.get<double>(), 123456789123456789123456789.0, 0.001);
		}

		{// parse error カンマ漏れ
			TINYTEST_MESSAGE("missing comma");
			TINYTEST_CHECK_THROW(Json::parse(
				u8R"({
					"a" : 1
					"b" : 2
				)")
				, Json::ParseException);
		}

		{// trailing comma 末尾のカンマ
			TINYTEST_MESSAGE("trailing comma");
			auto s = u8R"([
					{
						"a":1,
						"b":2,
					},
					[
						3,
						4,
					],
				])";
			const auto j = Json::parse(s);
			TINYTEST_CHECK(j[0]["b"].get<int>() == 2);
			TINYTEST_CHECK(j[0].get<Json::Map>().size() == 2);
			TINYTEST_CHECK(j[1][1].get<int>() == 4);
			TINYTEST_CHECK(j[1].get<Json::Array>().size() == 2);
			TINYTEST_CHECK(j.get<Json::Array>().size() == 2);
			TINYTEST_CHECK_THROW(Json::parse(s,
				[] {
				Json::ParseOptions opt;
				opt.trailingComma = false;
				return opt;
			}()), Json::ParseException);
		}

		{// サロゲートペア
			TINYTEST_MESSAGE("surrogate pair");
			const auto j = Json::parse(u8R"(
					["\ud83c\udf59","かんきせん\u306f\"換気扇\""]
				)");
			TINYTEST_CHECK(j[0].get<std::string>() == reinterpret_cast<const char*>(u8R"(🍙)"));
			TINYTEST_CHECK(j[1].get<std::string>() == reinterpret_cast<const char*>(u8R"(かんきせんは"換気扇")"));
		}

		{// stringify
			TINYTEST_MESSAGE("stringify");
			const auto j = Json::parse(u8R"(
					[
						123,"abc",null,true,false,
						{
							"a" : 456.789,
							"\ud83c\udf59" : "かんきせん\u306f\"換気扇\""
						}
					]
				)");
			const auto json = j.stringify();
			const auto j2 = Json::parse(json,
				[] {
				Json::ParseOptions opt;
				opt.comment = false;
				opt.trailingComma = false;
				return opt;
			}());
			TINYTEST_CHECK(j == j2);
		}

		{// stringify 文字列エスケープ
			TINYTEST_MESSAGE("stringify escape");
			const auto str = [](const std::string& s) { return Json(s).stringify(); };

			// エスケープが必要な文字
			TINYTEST_CHECK(str("\"") == R"("\"")");
			TINYTEST_CHECK(str("\\") == R"("\\")");
			TINYTEST_CHECK(str("/") == R"("\/")");
			TINYTEST_CHECK(str("\b\f\n\r\t") == R"("\b\f\n\r\t")");

			// その他の制御文字(0x00～0x1F)は \u00XX
			TINYTEST_CHECK(str(std::string(1, '\0')) == R"("\u0000")");
			TINYTEST_CHECK(str("\x01") == R"("\u0001")");
			TINYTEST_CHECK(str("\x07") == R"("\u0007")");
			TINYTEST_CHECK(str("\x0b") == R"("\u000b")");
			TINYTEST_CHECK(str("\x0e") == R"("\u000e")");
			TINYTEST_CHECK(str("\x1b") == R"("\u001b")");
			TINYTEST_CHECK(str("\x1f") == R"("\u001f")");

			// エスケープ不要な文字はそのまま (0x20～0x7e / DEL(0x7f) / UTF-8)
			TINYTEST_CHECK(str("") == R"("")");
			TINYTEST_CHECK(str("abc XYZ 123 !#$%&'()*+,-.:;<=>?@[]^_`{|}~") == R"("abc XYZ 123 !#$%&'()*+,-.:;<=>?@[]^_`{|}~")");
			TINYTEST_CHECK(str("\x7f") == "\"\x7f\"");
			TINYTEST_CHECK(str(reinterpret_cast<const char*>(u8"あ🍙")) == std::string("\"") + reinterpret_cast<const char*>(u8"あ🍙") + "\"");

			// 混在
			TINYTEST_CHECK(str("a\x01" "b\"c\n") == R"("a\u0001b\"c\n")");

			// 連想配列のキーも同じ
			{
				Json::Map m;
				m["k\x01\n/"] = 1;
				TINYTEST_CHECK(Json(m).stringify() == R"({"k\u0001\n\/":1})");
			}

			// NUL 以外の制御文字(0x01～0x1F)は、stringify -> parse で元に戻る
			{
				std::string s;
				for (int c = 1; c < 0x20; c++) s += static_cast<char>(c);
				s += "\"\\/ \x7f";
				const auto json = Json(s).stringify();
				for (const unsigned char c : json) {
					TINYTEST_CHECK(c >= 0x20);		// 出力に生の制御文字が残っていない
				}
				TINYTEST_CHECK(Json::parse(json).get<std::string>() == s);

				Json::Map m;
				m[s] = Json::Array{ s, 1 };
				const Json j = m;
				TINYTEST_CHECK(Json::parse(j.stringify()) == j);
			}
		}

		{// parse \u0000 (NUL)
			TINYTEST_MESSAGE("parse \\u0000");
			const std::string nul(1, '\0');

			// 単独
			{
				const auto j = Json::parse(R"(["\u0000"])");
				TINYTEST_CHECK(j[0].get<std::string>() == nul);
				TINYTEST_CHECK(j[0].get<std::string>().size() == 1);
			}
			// 文字列の途中・先頭・末尾・連続
			{
				const auto j = Json::parse(R"(["a\u0000b","\u0000x","x\u0000","\u0000\u0000","\u0001\u0000\u001f"])");
				TINYTEST_CHECK(j[0].get<std::string>() == std::string("a\0b", 3));
				TINYTEST_CHECK(j[1].get<std::string>() == std::string("\0x", 2));
				TINYTEST_CHECK(j[2].get<std::string>() == std::string("x\0", 2));
				TINYTEST_CHECK(j[3].get<std::string>() == std::string("\0\0", 2));
				TINYTEST_CHECK(j[4].get<std::string>() == std::string("\x01\0\x1f", 3));
			}
			// 大文字小文字、オブジェクトのキー
			{
				const auto j = Json::parse(u8R"({"k\u0000": "\u0000\u00e9\u00E9", "\u0000": 1})");
				TINYTEST_CHECK(j[std::string("k\0", 2)].get<std::string>() == std::string("\0\xc3\xa9\xc3\xa9", 5));
				TINYTEST_CHECK(j[nul].get<int>() == 1);
			}
			// 他の \u 表記は変わらない(日本語 / サロゲートペア)
			{
				const auto j = Json::parse(u8R"(["\u3042\u0000\ud83c\udf59"])");
				TINYTEST_CHECK(j[0].get<std::string>() == std::string(reinterpret_cast<const char*>(u8"あ")) + nul + reinterpret_cast<const char*>(u8"🍙"));
			}
			// 文字そのもの(UTF-8)と \u0000 の混在。u8 リテラルなので実行文字コードに依存しない
			{
				const auto j = Json::parse(u8R"(["あ\u0000🍙", "\u0000é", "é\u0000", {"キー\u0000": "値"}])");
				TINYTEST_CHECK(j[0].get<std::string>() == std::string(reinterpret_cast<const char*>(u8"あ")) + nul + reinterpret_cast<const char*>(u8"🍙"));
				TINYTEST_CHECK(j[1].get<std::string>() == nul + reinterpret_cast<const char*>(u8"é"));
				TINYTEST_CHECK(j[2].get<std::string>() == std::string(reinterpret_cast<const char*>(u8"é")) + nul);
				TINYTEST_CHECK(j[3][std::string(reinterpret_cast<const char*>(u8"キー")) + nul].get<std::string>() == reinterpret_cast<const char*>(u8"値"));
			}
			// stringify -> parse で元に戻る (NUL を含む)
			{
				std::string s;
				for (int c = 0; c < 0x20; c++) s += static_cast<char>(c);
				s += "\"\\/ \x7f";
				TINYTEST_CHECK(s.size() == 0x20 + 5);
				TINYTEST_CHECK(Json::parse(Json(s).stringify()).get<std::string>() == s);

				Json::Map m;
				m[s] = Json::Array{ s, 1 };
				const Json j = m;
				TINYTEST_CHECK(Json::parse(j.stringify()) == j);
			}
		}

		{// 空白・改行の扱い (行単位の処理に依存しないこと)
			TINYTEST_MESSAGE("whitespace");
			TINYTEST_CHECK(Json::parse("{\"a\":1}\n")["a"].get<int>() == 1);			// 末尾の改行
			TINYTEST_CHECK(Json::parse("[1]  \r\n\t \n")[0].get<int>() == 1);		// 末尾の空白と改行
			TINYTEST_CHECK(Json::parse("\n\n  [\r\n1\r\n,\n2\n]\n\n").get<Json::Array>().size() == 2);	// 複数行・空行
			TINYTEST_CHECK(Json::parse("[1]// end").get<Json::Array>().size() == 1);	// 改行のないコメントで終わる
			TINYTEST_CHECK(Json::parse("// c\n[1]").get<Json::Array>().size() == 1);
			TINYTEST_CHECK(Json::parse("/* a\nb */[1]/* c\n*/").get<Json::Array>().size() == 1);
			TINYTEST_CHECK_THROW(Json::parse(""), Json::ParseException);			// 空
			TINYTEST_CHECK_THROW(Json::parse(" \n\t "), Json::ParseException);		// 空白のみ
			TINYTEST_CHECK_THROW(Json::parse("[1] 2"), Json::ParseException);		// 末尾に余分な値
			TINYTEST_CHECK_THROW(Json::parse("[\"abc\n\"]"), Json::ParseException);	// 文字列内の生の改行は不可
			TINYTEST_CHECK_THROW(Json::parse("[\"abc\n]\n\"x\""), Json::ParseException);	// 未終了の文字列が次の行の " を拾わない
			// JSON5 の空白 (extendedWhitespace)
			Json::ParseOptions ows = jsonOptions();  ows.extendedWhitespace = true;
			TINYTEST_CHECK(Json::parse("[1,\v2,\f3]", ows).get<Json::Array>().size() == 3);			// VT, FF
			TINYTEST_CHECK(Json::parse("\xEF\xBB\xBF[1]", ows).get<Json::Array>().size() == 1);		// U+FEFF (BOM)
			TINYTEST_CHECK(Json::parse("[1,\xC2\xA0" "2]", ows).get<Json::Array>().size() == 2);		// U+00A0
			TINYTEST_CHECK(Json::parse("[1,\xE2\x80\xA8" "2]", ows).get<Json::Array>().size() == 2);	// U+2028
			TINYTEST_CHECK(Json::parse("[1,\xE2\x80\xA9" "2]", ows).get<Json::Array>().size() == 2);	// U+2029
			TINYTEST_CHECK(Json::parse("[1,\xE2\x80\x80" "2\xE2\x80\x8A]", ows).get<Json::Array>().size() == 2);	// U+2000, U+200A
			TINYTEST_CHECK(Json::parse("[1,\xE3\x80\x80" "2]", ows).get<Json::Array>().size() == 2);	// U+3000
			TINYTEST_CHECK_THROW(Json::parse("[1,\xC2\xA1" "2]", ows), Json::ParseException);			// U+00A1 (空白ではない)
			TINYTEST_CHECK_THROW(Json::parse("[1,\xE2\x80\x8B" "2]", ows), Json::ParseException);		// U+200B (空白ではない)
			TINYTEST_CHECK_THROW(Json::parse("[1,\xC2 2]", ows), Json::ParseException);				// 不正な UTF-8 (継続バイトがない)
			TINYTEST_CHECK_THROW(Json::parse("[1]\xC2", ows), Json::ParseException);					// 文末で途切れた UTF-8
			TINYTEST_CHECK_THROW(Json::parse("[1]\xE2\x80", ows), Json::ParseException);				// 同上 (3バイト文字の途中)
			// JSON の空白は SP, TAB, LF, CR だけ (extendedWhitespace が無効)
			for (const char* t : { "[1,\v2]", "[1,\f2]", "[1,\xC2\xA0" "2]", "[1,\xE2\x80\xA8" "2]", "[1,\xE2\x80\xA9" "2]", "[1,\xE3\x80\x80" "2]", "[1,\xEF\xBB\xBF" "2]", "\v[1]", "[1]\f" }) {
				TINYTEST_CHECK_THROW(Json::parse(t, jsonOptions()), Json::ParseException);
			}
			TINYTEST_CHECK(Json::parse("\xEF\xBB\xBF[1]", jsonOptions()).get<Json::Array>().size() == 1);		// 文書の先頭の BOM は読み飛ばす (extendedWhitespace が無効でも)
			TINYTEST_CHECK_THROW(Json::parse("\xEF\xBB\xBF\xEF\xBB\xBF[1]", jsonOptions()), Json::ParseException);	// 2つ目の BOM は不可
			TINYTEST_CHECK(Json::parse("[1,\t2,\r\n3\n]", jsonOptions()).get<Json::Array>().size() == 3);
			// 改行のない大きな1行
			{
				std::string a = "[";
				for (int n = 0; n < 20000; n++) a += (n ? ",1" : "1");
				a += "]";
				TINYTEST_CHECK(Json::parse(a).get<Json::Array>().size() == 20000);
			}
		}

		{// 長い文字列・コメント (正規表現の再帰でスタックが尽きないこと)
			TINYTEST_MESSAGE("long string / comment");
			for (const size_t n : { size_t(10000), size_t(100000), size_t(1000000) }) {
				const std::string a(n, 'a');
				TINYTEST_CHECK(Json::parse("\"" + a + "\"").get<std::string>() == a);					// 長い文字列
				TINYTEST_CHECK(Json::parse("{\"" + a + "\":1}")[a].get<int>() == 1);					// 長いキー
				std::string esc, expect;
				for (size_t k = 0; k < n / 2; k++) { esc += "\\n"; expect += '\n'; }
				TINYTEST_CHECK(Json::parse("[\"" + esc + "\"]")[0].get<std::string>() == expect);		// 長いエスケープ列
				TINYTEST_CHECK(Json::parse("[1]//" + a)[0].get<int>() == 1);						// 改行のない長い行コメント (文末で終わる)
				TINYTEST_CHECK(Json::parse("//" + a + "\n[1]")[0].get<int>() == 1);						// 改行で終わる行コメント
				TINYTEST_CHECK(Json::parse("/*" + a + "*/[1]")[0].get<int>() == 1);						// 長いブロックコメント
			}
		}

		{// コメント
			TINYTEST_MESSAGE("comment");
			TINYTEST_CHECK(Json::parse("/**/[1]")[0].get<int>() == 1);
			TINYTEST_CHECK(Json::parse("/***/[1]")[0].get<int>() == 1);
			TINYTEST_CHECK(Json::parse("/* a * b / c */[1]")[0].get<int>() == 1);
			TINYTEST_CHECK(Json::parse("[1,/* x */2]").get<Json::Array>().size() == 2);
			TINYTEST_CHECK(Json::parse("{/*a*/\"k\"/*b*/:/*c*/1/*d*/,/*e*/}")["k"].get<int>() == 1);	// 各位置のコメント
			TINYTEST_CHECK_THROW(Json::parse("/*/ [1]"), Json::ParseException);			// "/*/" では閉じない
			TINYTEST_CHECK_THROW(Json::parse("[1]/* "), Json::ParseException);			// 閉じていない
			TINYTEST_CHECK_THROW(Json::parse("[1]/"), Json::ParseException);			// 単独の /
			TINYTEST_CHECK_THROW(Json::parse("[1]/x"), Json::ParseException);
			Json::ParseOptions opt;
			opt.comment = false;
			TINYTEST_CHECK_THROW(Json::parse("[1]//x", opt), Json::ParseException);		// コメント無効
			TINYTEST_CHECK_THROW(Json::parse("/*x*/[1]", opt), Json::ParseException);
		}

		{// \u エスケープの変換
			// 注意: raw 文字列 R"(\u0041)" は GCC が UCN を実文字に置換することがあるため、通常の文字列で "\\u" と書く
			TINYTEST_MESSAGE("unicode escape");
			TINYTEST_CHECK(Json::parse("\"\\u0041\"").get<std::string>() == "A");
			TINYTEST_CHECK(Json::parse("\"\\u00e9\"").get<std::string>() == "\xC3\xA9");
			TINYTEST_CHECK(Json::parse("\"\\u00E9\"").get<std::string>() == "\xC3\xA9");
			TINYTEST_CHECK(Json::parse("\"\\u07FF\"").get<std::string>() == "\xDF\xBF");
			TINYTEST_CHECK(Json::parse("\"\\u0800\"").get<std::string>() == "\xE0\xA0\x80");
			TINYTEST_CHECK(Json::parse("\"\\u3042\"").get<std::string>() == "\xE3\x81\x82");
			TINYTEST_CHECK(Json::parse("\"\\uFFFF\"").get<std::string>() == "\xEF\xBF\xBF");
			TINYTEST_CHECK(Json::parse("\"\\uD83D\\uDE00\"").get<std::string>() == "\xF0\x9F\x98\x80");	// サロゲートペア
			TINYTEST_CHECK(Json::parse("\"\\ud83d\\ude00\"").get<std::string>() == "\xF0\x9F\x98\x80");
			TINYTEST_CHECK(Json::parse("\"\\uD800\\uDC00\"").get<std::string>() == "\xF0\x90\x80\x80");	// U+10000
			TINYTEST_CHECK(Json::parse("\"\\uDBFF\\uDFFF\"").get<std::string>() == "\xF4\x8F\xBF\xBF");	// U+10FFFF
			TINYTEST_CHECK(Json::parse("\"a\\uD83D\\uDE00b\\u0041\"").get<std::string>() == "a\xF0\x9F\x98\x80" "bA");	// 前後に文字
			TINYTEST_CHECK_THROW(Json::parse("\"\\uD83D\""), Json::ParseException);				// 上位サロゲート単独
			TINYTEST_CHECK_THROW(Json::parse("\"\\uD83Dx\""), Json::ParseException);			// 上位サロゲート + 通常文字
			TINYTEST_CHECK_THROW(Json::parse("\"a\\uD83D\""), Json::ParseException);			// 文字列末尾の上位サロゲート
			TINYTEST_CHECK_THROW(Json::parse("\"\\uDE00\""), Json::ParseException);				// 下位サロゲート単独
			TINYTEST_CHECK_THROW(Json::parse("\"\\uD83D\\u0041\""), Json::ParseException);		// 下位が続かない
			TINYTEST_CHECK_THROW(Json::parse("\"\\uD83D\\uD83D\""), Json::ParseException);		// 上位が続く
			TINYTEST_CHECK_THROW(Json::parse("\"\\uDE00\\uD83D\""), Json::ParseException);		// 逆順
			TINYTEST_CHECK_THROW(Json::parse("\"\\u12\""), Json::ParseException);				// 桁数不足
			TINYTEST_CHECK_THROW(Json::parse("\"\\u12G4\""), Json::ParseException);				// 16進数ではない
			TINYTEST_CHECK_THROW(Json::parse("\"\\u\""), Json::ParseException);
			TINYTEST_CHECK_THROW(Json::parse("\"\\"), Json::ParseException);					// 文末のバックスラッシュ
		}

		{// 制御文字 (U+0000～U+001F)
			TINYTEST_MESSAGE("control chars");
			const Json::ParseOptions json5 = Json::ParseOptions::json5();
			// 入力: エスケープされていない制御文字
			for (int c = 0; c < 0x20; c++) {
				const std::string raw = std::string("\"a") + static_cast<char>(c) + "b\"";
				const std::string expect = std::string("a") + static_cast<char>(c) + "b";
				TINYTEST_CHECK_THROW(Json::parse(raw, jsonOptions()), Json::ParseException);				// JSON: 全て不正
				TINYTEST_CHECK_THROW(Json::parse("{" + raw + ":1}", jsonOptions()), Json::ParseException);	// キーも同様
				if (c == '\n' || c == '\r') {
					TINYTEST_CHECK_THROW(Json::parse(raw, json5), Json::ParseException);	// JSON5 でも改行は不正
				} else {
					TINYTEST_CHECK(Json::parse(raw, json5).get<std::string>() == expect);	// JSON5: 許可
					TINYTEST_CHECK(Json::parse("{" + raw + ":1}", json5).get<Json::Map>().begin()->first == expect);
				}
			}
			TINYTEST_CHECK(Json::parse("\"a\x7f" "b\"").get<std::string>() == "a\x7f" "b");	// DEL (0x7F) は制御文字として扱わない (JSON の仕様)
			TINYTEST_CHECK(Json::parse("[1,\t2,\n3]").get<Json::Array>().size() == 3);			// 文字列の外のタブ・改行は空白
			TINYTEST_CHECK(Json::parse("\"a\\tb\\u0001\\u001f\"").get<std::string>() == "a\tb\x01\x1f");	// エスケープされていれば全て可
			// 出力: 制御文字は必ずエスケープされる
			for (int c = 0; c < 0x20; c++) {
				const std::string v = std::string("a") + static_cast<char>(c) + "b";
				const std::string out = Json(v).stringify();
				for (const char ch : out) TINYTEST_CHECK(static_cast<unsigned char>(ch) >= 0x20);	// 出力に制御文字が含まれない
				TINYTEST_CHECK(Json::parse(out).get<std::string>() == v);							// 既定 (JSON) でパースして元に戻る
				Json::Map m;
				m[v] = 1;
				const std::string outMap = Json(m).stringify();
				for (const char ch : outMap) TINYTEST_CHECK(static_cast<unsigned char>(ch) >= 0x20);	// キーも同様
				TINYTEST_CHECK(Json::parse(outMap).get<Json::Map>().begin()->first == v);
			}
			TINYTEST_CHECK(Json(std::string("a\tb")).stringify() == "\"a\\tb\"");
			TINYTEST_CHECK(Json(std::string("\x01")).stringify() == "\"\\u0001\"");
			TINYTEST_CHECK(Json(std::string("\x1f")).stringify() == "\"\\u001f\"");
			TINYTEST_CHECK(Json(std::string("\x08\x0c\n\r\t")).stringify() == "\"\\b\\f\\n\\r\\t\"");
		}

		{// 数値 (先頭のゼロ)
			TINYTEST_MESSAGE("number leading zero");
			const Json::ParseOptions json5 = Json::ParseOptions::json5();
			// 不正: 整数部が 0 以外で、先頭が 0
			for (const char* s : { "01", "-01", "00", "-00", "007", "01.5", "-01.5", "01e2", "01E+2", "00.5" }) {
				TINYTEST_CHECK_THROW(Json::parse(s), Json::ParseException);						// 単独の値
				TINYTEST_CHECK_THROW(Json::parse(s, json5), Json::ParseException);				// JSON5 でも不正
				TINYTEST_CHECK_THROW(Json::parse(std::string("[") + s + "]"), Json::ParseException);	// 配列の中
				TINYTEST_CHECK_THROW(Json::parse(std::string("[1,") + s + "]"), Json::ParseException);
				TINYTEST_CHECK_THROW(Json::parse(std::string("{\"a\":") + s + "}"), Json::ParseException);	// オブジェクトの中
			}
			// 正常
			TINYTEST_CHECK(Json::parse("0").isType(Json::Type::Int));
			TINYTEST_CHECK(Json::parse("0").get<int>() == 0);
			TINYTEST_CHECK(Json::parse("-0").get<int>() == 0);
			TINYTEST_CHECK(Json::parse("10").get<int>() == 10);
			TINYTEST_CHECK(Json::parse("100").get<int>() == 100);
			TINYTEST_CHECK(Json::parse("-10").get<int>() == -10);
			TINYTEST_CHECK(Json::parse("[0,0]").get<Json::Array>().size() == 2);
			TINYTEST_CHECK(Json::parse("0.5").isType(Json::Type::Float));
			TINYTEST_CHECK_CLOSE(Json::parse("0.5").get<double>(), 0.5, 0.001);
			TINYTEST_CHECK_CLOSE(Json::parse("-0.25").get<double>(), -0.25, 0.001);
			TINYTEST_CHECK_CLOSE(Json::parse("0e1").get<double>(), 0.0, 0.001);
			TINYTEST_CHECK_CLOSE(Json::parse("0.0e+2").get<double>(), 0.0, 0.001);
			TINYTEST_CHECK_CLOSE(Json::parse("10.5e1").get<double>(), 105.0, 0.001);
			TINYTEST_CHECK_CLOSE(Json::parse("1.5E3").get<double>(), 1500.0, 0.001);
			TINYTEST_CHECK(Json::parse("[0, 1, 20, 300]")[3].get<int>() == 300);
			TINYTEST_CHECK(Json::parse("{\"a\":0,\"b\":-0.5}")["a"].get<int>() == 0);
		}

		{// JSON Pointer (配列のインデックス、制御文字を含むキー)
			TINYTEST_MESSAGE("json pointer index");
			Json::Array big;
			for (int n = 0; n < 12; n++) big.push_back(n * 10);
			const Json j = Json::Map{
				{ "a", Json::Array{ 10, 11, 12 } },
				{ "b", Json::Map{ { "01", "zero-one" }, { "1", "one" } } },
				{ "big", big },
				{ "a\tb", 1 },
				{ std::string("x\x01y"), 2 },
			};
			TINYTEST_CHECK(j.at(Json::Pointer("/a/0")).get<int>() == 10);
			TINYTEST_CHECK(j.at(Json::Pointer("/a/1")).get<int>() == 11);
			TINYTEST_CHECK(j.at(Json::Pointer("/a/2")).get<int>() == 12);
			TINYTEST_CHECK(j.at(Json::Pointer("/big/10")).get<int>() == 100);
			TINYTEST_CHECK(j.at(Json::Pointer("/big/11")).get<int>() == 110);
			// 先頭ゼロのインデックスは不正 (RFC 6901)
			for (const char* s : { "/a/00", "/a/01", "/a/001", "/a/02", "/big/010", "/big/011" }) {
				TINYTEST_CHECK_THROW(j.at(Json::Pointer(s)), std::out_of_range);
				TINYTEST_CHECK(j[Json::Pointer(s)].isNull());								// operator[] は例外を出さず空を返す
			}
			TINYTEST_CHECK_THROW(j.at(Json::Pointer("/a/-1")), std::out_of_range);			// 負数
			TINYTEST_CHECK_THROW(j.at(Json::Pointer("/a/-")), std::out_of_range);			// "-" は存在しない末尾の次の要素
			TINYTEST_CHECK_THROW(j.at(Json::Pointer("/a/3")), std::out_of_range);			// 範囲外
			TINYTEST_CHECK_THROW(j.at(Json::Pointer("/a/1.0")), std::out_of_range);
			TINYTEST_CHECK_THROW(j.at(Json::Pointer("/a/+1")), std::out_of_range);
			// オブジェクトのキーは数字でも先頭ゼロが可
			TINYTEST_CHECK(j.at(Json::Pointer("/b/01")).get<std::string>() == "zero-one");
			TINYTEST_CHECK(j.at(Json::Pointer("/b/1")).get<std::string>() == "one");
			// キーに生の制御文字を含む場合
			TINYTEST_CHECK(j.at(Json::Pointer("/a\tb")).get<int>() == 1);
			TINYTEST_CHECK(j.at(Json::Pointer(std::string("/x\x01y"))).get<int>() == 2);
		}

		{// 値の後ろに余分な文字 (デバッグビルドの assert で落ちず、ParseException になること)
			TINYTEST_MESSAGE("trailing garbage");
			for (const char* s : { "1 :2", "1:2", "[1]:null", "{\"a\":1}:2", "true:false", "[1] : 2", "[]:\"\"", "1 ,", "1 }", "[1] ]", "[1]x", "1 2",
									"[1] [2]", "{} {}", "\"a\" \"b\"", "null null", "[1]]", "{}}", "[1],", "{},", "1,2", "null{}", "[]{}]" }) {
				TINYTEST_CHECK_THROW(Json::parse(s), Json::ParseException);
			}
			// 値の後ろが空白とコメントだけなら正常
			TINYTEST_CHECK(Json::parse("1 \n\t ").get<int>() == 1);
			TINYTEST_CHECK(Json::parse("[1] // c").get<Json::Array>().size() == 1);
			TINYTEST_CHECK(Json::parse("[1] /* c */ \n// d\n").get<Json::Array>().size() == 1);
			TINYTEST_CHECK(Json::parse("{\"a\":1}\n").get<Json::Map>().size() == 1);
		}

		{// 数値 (JSON5): 16進数, Infinity / NaN, 先頭の +, 先頭の小数点
			TINYTEST_MESSAGE("number json5");
			const double inf = std::numeric_limits<double>::infinity();
			Json::ParseOptions oHex = jsonOptions(), oInf = jsonOptions(), oPlus = jsonOptions(), oDot = jsonOptions();
			oHex.hexNumber = true;
			oInf.nonFinite = true;
			oPlus.plusSign = true;
			oDot.leadingDecimalPoint = true;
			const Json::ParseOptions o5 = Json::ParseOptions::json5();

			// JSON (全て無効)
			for (const char* s : { "0xFF", "-0x10", "Infinity", "-Infinity", "NaN", "+1", ".5", "-.5", "+.5" }) {
				TINYTEST_CHECK_THROW(Json::parse(s, jsonOptions()), Json::ParseException);
			}
			for (const char* s : { "5.", "1.e2", "-2.", "0.e1", "2.e+3", "[1.]" }) {		// 小数部のない小数点は JSON では不正
				TINYTEST_CHECK_THROW(Json::parse(s, jsonOptions()), Json::ParseException);
			}
			{
				Json::ParseOptions oTrail = jsonOptions();
				oTrail.trailingDecimalPoint = true;
				TINYTEST_CHECK(Json::parse("5.", oTrail).isType(Json::Type::Float));
				TINYTEST_CHECK_CLOSE(Json::parse("1.e2", oTrail).get<double>(), 100.0, 0.001);
				TINYTEST_CHECK_CLOSE(Json::parse("-2.", oTrail).get<double>(), -2.0, 0.001);
				TINYTEST_CHECK_CLOSE(Json::parse("0.e1", oTrail).get<double>(), 0.0, 0.001);
				TINYTEST_CHECK(Json::parse("[1.,2.5]", oTrail).get<Json::Array>().size() == 2);
				TINYTEST_CHECK_THROW(Json::parse(".5", oTrail), Json::ParseException);			// 整数部のない小数は別のオプション
				TINYTEST_CHECK_THROW(Json::parse(".", oTrail), Json::ParseException);
				TINYTEST_CHECK_THROW(Json::parse("1..", oTrail), Json::ParseException);
			}

			// 16進数
			TINYTEST_CHECK(Json::parse("0xFF", oHex).isType(Json::Type::Int));
			TINYTEST_CHECK(Json::parse("0xFF", oHex).get<int>() == 255);
			TINYTEST_CHECK(Json::parse("0XAB", oHex).get<int>() == 171);
			TINYTEST_CHECK(Json::parse("0xabcdef", oHex).get<int>() == 0xabcdef);
			TINYTEST_CHECK(Json::parse("-0x10", oHex).get<int>() == -16);
			TINYTEST_CHECK(Json::parse("0x0", oHex).get<int>() == 0);
			TINYTEST_CHECK(Json::parse("0x00ff", oHex).get<int>() == 255);
			TINYTEST_CHECK(Json::parse("[0x1,0xA,-0xB]", oHex)[2].get<int>() == -11);
			TINYTEST_CHECK(Json::parse("{\"a\":0x10}", oHex)["a"].get<int>() == 16);
			TINYTEST_CHECK(Json::parse("0x7FFFFFFFFFFFFFFF", oHex).isType(Json::Type::Int));
			TINYTEST_CHECK(Json::parse("0x7FFFFFFFFFFFFFFF", oHex).get<std::intmax_t>() == (std::numeric_limits<std::intmax_t>::max)());
			TINYTEST_CHECK(Json::parse("-0x7FFFFFFFFFFFFFFF", oHex).get<std::intmax_t>() == -(std::numeric_limits<std::intmax_t>::max)());
			TINYTEST_CHECK(Json::parse("-0x8000000000000000", oHex).isType(Json::Type::Int));
			TINYTEST_CHECK(Json::parse("-0x8000000000000000", oHex).get<std::intmax_t>() == (std::numeric_limits<std::intmax_t>::min)());
			TINYTEST_CHECK(Json::parse("0x8000000000000000", oHex).isType(Json::Type::Float));		// 整数に収まらない場合は浮動小数点数
			TINYTEST_CHECK_CLOSE(Json::parse("0x8000000000000000", oHex).get<double>(), 9223372036854775808.0, 0.0001);
			TINYTEST_CHECK_CLOSE(Json::parse("0xFFFFFFFFFFFFFFFF", oHex).get<double>(), 18446744073709551615.0, 0.0001);
			TINYTEST_CHECK_CLOSE(Json::parse("-0x10000000000000000", oHex).get<double>(), -18446744073709551616.0, 0.0001);	// 2^64
			TINYTEST_CHECK_CLOSE(Json::parse("0x1" + std::string(18, '0'), oHex).get<double>(), 4722366482869645213696.0, 0.0001);	// 16^18 = 2^72
			for (const char* s : { "0x", "0xG", "0x-1", "x10", "0x1.8", "0x 1", "0x1x", "-0x", "+0x10", "Infinity", ".5", "+1" }) {
				TINYTEST_CHECK_THROW(Json::parse(s, oHex), Json::ParseException);
			}

			// Infinity, NaN
			TINYTEST_CHECK(Json::parse("Infinity", oInf).isType(Json::Type::Float));
			TINYTEST_CHECK(Json::parse("Infinity", oInf).get<double>() == inf);
			TINYTEST_CHECK(Json::parse("-Infinity", oInf).get<double>() == -inf);
			TINYTEST_CHECK(std::isnan(Json::parse("NaN", oInf).get<double>()));
			TINYTEST_CHECK(Json::parse("NaN", oInf).isType(Json::Type::Float));
			TINYTEST_CHECK(std::isnan(Json::parse("-NaN", oInf).get<double>()));
			TINYTEST_CHECK(Json::parse("[Infinity,-Infinity,NaN]", oInf).get<Json::Array>().size() == 3);
			TINYTEST_CHECK(Json::parse("{\"a\":-Infinity}", oInf)["a"].get<double>() == -inf);
			for (const char* s : { "+Infinity", "infinity", "INFINITY", "nan", "Nan", "Inf", "Infinit", "NaNa", "Infinity1", "- Infinity", "--Infinity", "0xFF", ".5", "+1" }) {
				TINYTEST_CHECK_THROW(Json::parse(s, oInf), Json::ParseException);
			}

			// 先頭の +
			TINYTEST_CHECK(Json::parse("+1", oPlus).isType(Json::Type::Int));
			TINYTEST_CHECK(Json::parse("+1", oPlus).get<int>() == 1);
			TINYTEST_CHECK(Json::parse("+0", oPlus).get<int>() == 0);
			TINYTEST_CHECK(Json::parse("+123", oPlus).get<int>() == 123);
			TINYTEST_CHECK(Json::parse("+1.5", oPlus).isType(Json::Type::Float));
			TINYTEST_CHECK_CLOSE(Json::parse("+1.5", oPlus).get<double>(), 1.5, 0.001);
			TINYTEST_CHECK_CLOSE(Json::parse("+1e2", oPlus).get<double>(), 100.0, 0.001);
			TINYTEST_CHECK(Json::parse("[+1,-2,3]", oPlus)[1].get<int>() == -2);
			TINYTEST_CHECK(Json::parse("{\"a\":+7}", oPlus)["a"].get<int>() == 7);
			for (const char* s : { "++1", "+-1", "-+1", "+", "+ 1", "+x", "+01", "+0x10", "+Infinity", "+.5" }) {
				TINYTEST_CHECK_THROW(Json::parse(s, oPlus), Json::ParseException);
			}

			// 先頭の小数点
			TINYTEST_CHECK(Json::parse(".5", oDot).isType(Json::Type::Float));
			TINYTEST_CHECK_CLOSE(Json::parse(".5", oDot).get<double>(), 0.5, 0.001);
			TINYTEST_CHECK_CLOSE(Json::parse("-.5", oDot).get<double>(), -0.5, 0.001);
			TINYTEST_CHECK_CLOSE(Json::parse(".5e1", oDot).get<double>(), 5.0, 0.001);
			TINYTEST_CHECK_CLOSE(Json::parse(".25E-1", oDot).get<double>(), 0.025, 0.001);
			TINYTEST_CHECK(Json::parse(".0", oDot).get<double>() == 0.0);
			TINYTEST_CHECK(Json::parse("[.5,.25]", oDot)[1].get<double>() == 0.25);
			TINYTEST_CHECK_CLOSE(Json::parse("0.5", oDot).get<double>(), 0.5, 0.001);			// 通常の小数は今までどおり
			TINYTEST_CHECK(Json::parse("10", oDot).isType(Json::Type::Int));
			for (const char* s : { ".", ".e1", "-.", "..5", ".5.5", ". 5", "+.5", "-.e1" }) {
				TINYTEST_CHECK_THROW(Json::parse(s, oDot), Json::ParseException);
			}

			// json5() では全て有効 (組み合わせ)
			TINYTEST_CHECK(Json::parse("+0xFF", o5).get<int>() == 255);
			TINYTEST_CHECK(Json::parse("-0xFF", o5).get<int>() == -255);
			TINYTEST_CHECK(Json::parse("+Infinity", o5).get<double>() == inf);
			TINYTEST_CHECK(std::isnan(Json::parse("+NaN", o5).get<double>()));
			TINYTEST_CHECK_CLOSE(Json::parse("+.5", o5).get<double>(), 0.5, 0.001);
			TINYTEST_CHECK_CLOSE(Json::parse("-.5", o5).get<double>(), -0.5, 0.001);
			TINYTEST_CHECK(Json::parse("[0x10, +1, .5, -Infinity, NaN, 5.]", o5).get<Json::Array>().size() == 6);
			for (const char* s : { "01", "+01", "0x", ".", "+", "Infinit", "0xG", "1 2", "[1]]" }) {
				TINYTEST_CHECK_THROW(Json::parse(s, o5), Json::ParseException);				// 不正な数値は JSON5 でも不正
			}
		}

		{// 出力: NaN, Infinity
			TINYTEST_MESSAGE("stringify non-finite");
			const double nan = std::numeric_limits<double>::quiet_NaN();
			const double inf = std::numeric_limits<double>::infinity();
			const Json::Stringify::Format f5 = Json::Stringify::Format::json5();
			const Json::ParseOptions o5 = Json::ParseOptions::json5();

			// JSON (既定): JavaScript の JSON.stringify() と同様に null
			TINYTEST_CHECK(Json(nan).stringify() == "null");
			TINYTEST_CHECK(Json(inf).stringify() == "null");
			TINYTEST_CHECK(Json(-inf).stringify() == "null");
			TINYTEST_CHECK(Json(Json::Array{ nan, inf, -inf, 1.5, 2 }).stringify() == "[null,null,null,1.5,2]");
			TINYTEST_CHECK(Json(Json::Map{ { "a", nan }, { "b", -inf } }).stringify() == "{\"a\":null,\"b\":null}");
			{
				std::stringstream ss;
				ss << Json(nan);
				TINYTEST_CHECK(ss.str() == "null");									// operator<< も JSON
			}
			TINYTEST_CHECK(Json::parse(Json(Json::Array{ nan, inf }).stringify()).get<Json::Array>().size() == 2);	// 既定の設定でパースできる

			// JSON5: NaN, Infinity, -Infinity
			TINYTEST_CHECK(Json(nan).stringify(f5) == "NaN");
			TINYTEST_CHECK(Json(inf).stringify(f5) == "Infinity");
			TINYTEST_CHECK(Json(-inf).stringify(f5) == "-Infinity");
			TINYTEST_CHECK(Json(Json::Array{ nan, inf, -inf, 1.5, 2 }).stringify(f5) == "[NaN,Infinity,-Infinity,1.5,2]");
			TINYTEST_CHECK(Json(Json::Map{ { "a", nan }, { "b", -inf } }).stringify(f5) == "{\"a\":NaN,\"b\":-Infinity}");
			{
				const Json::Stringify::Format f(std::string("\n"), std::string("  "), std::string(": "), Json::Stringify::Format::Syntax::Json5);
				TINYTEST_CHECK(Json(Json::Array{ inf }).stringify(f) == "[\n  Infinity\n]");
			}
			{
				const Json j = Json::parse(Json(Json::Array{ nan, inf, -inf }).stringify(f5), o5);	// 出力を json5() でパースして戻る
				TINYTEST_CHECK(std::isnan(j[0].get<double>()));
				TINYTEST_CHECK(j[1].get<double>() == inf);
				TINYTEST_CHECK(j[2].get<double>() == -inf);
				TINYTEST_CHECK(j[0].isType(Json::Type::Float));
			}
			// 通常の数値は影響を受けない
			TINYTEST_CHECK(Json(1.5).stringify() == "1.5");
			TINYTEST_CHECK(Json(1.5).stringify(f5) == "1.5");
			TINYTEST_CHECK(Json(-2).stringify(f5) == "-2");
			TINYTEST_CHECK(Json("NaN").stringify(f5) == "\"NaN\"");							// 文字列の "NaN" はそのまま
		}

		{// NaN の比較 (NaN どうしは等しく、他のどの値よりも大きい)
			TINYTEST_MESSAGE("compare NaN");
			const double nan = std::numeric_limits<double>::quiet_NaN();
			const double inf = std::numeric_limits<double>::infinity();
			const Json::ParseOptions o5 = Json::ParseOptions::json5();
			const Json a = nan;
			const Json b = a;
			// ==
			TINYTEST_CHECK(a == a);
			TINYTEST_CHECK(a == b);
			TINYTEST_CHECK(!(a != a));
			TINYTEST_CHECK(Json(nan) == Json(-std::numeric_limits<double>::quiet_NaN()));	// 符号違いの NaN も等しい
			TINYTEST_CHECK(a != Json(1.0));
			TINYTEST_CHECK(a != Json(inf));
			TINYTEST_CHECK(a != Json(-inf));
			TINYTEST_CHECK(a != Json(0));								// Int の 0 とは型が違う
			TINYTEST_CHECK(a != Json(nullptr));
			TINYTEST_CHECK(Json(Json::Array{ 1, nan }) == Json(Json::Array{ 1, nan }));
			TINYTEST_CHECK(Json(Json::Array{ 1, nan }) != Json(Json::Array{ 1, 2.0 }));
			TINYTEST_CHECK(Json(Json::Map{ { "a", nan } }) == Json(Json::Map{ { "a", nan } }));
			{
				const Json j = Json::parse("[1,NaN,{\"k\":NaN}]", o5);
				TINYTEST_CHECK(j == Json::parse("[1,NaN,{\"k\":NaN}]", o5));
				TINYTEST_CHECK(j == Json::parse(j.stringify(Json::Stringify::Format::json5()), o5));	// 往復して等しい
			}
			// 通常の比較は今までどおり
			TINYTEST_CHECK(Json(1.5) == Json(1.5));
			TINYTEST_CHECK(Json(1.5) != Json(2.5));
			TINYTEST_CHECK(Json(0.0) == Json(-0.0));
			TINYTEST_CHECK(Json(inf) == Json(inf));
			TINYTEST_CHECK(Json(inf) != Json(-inf));
			// <  (NaN は最大)
			TINYTEST_CHECK(!(a < a));
			TINYTEST_CHECK(!(a > a));
			TINYTEST_CHECK(a <= a);
			TINYTEST_CHECK(a >= a);
			TINYTEST_CHECK(Json(1.0) < a);
			TINYTEST_CHECK(Json(inf) < a);
			TINYTEST_CHECK(Json(-inf) < a);
			TINYTEST_CHECK(a > Json(1.0));
			TINYTEST_CHECK(a > Json(inf));
			TINYTEST_CHECK(!(a < Json(1.0)));
			TINYTEST_CHECK(!(a < Json(inf)));
			TINYTEST_CHECK(a >= Json(1.0));
			TINYTEST_CHECK(Json(1.0) < Json(2.0));
			TINYTEST_CHECK(Json(Json::Array{ 1, 2.0 }) < Json(Json::Array{ 1, nan }));	// 配列の辞書順比較にも反映される
			TINYTEST_CHECK(!(Json(Json::Array{ 1, nan }) < Json(Json::Array{ 1, nan })));
			// std::map / std::set のキーにしても他のキーが壊れない
			{
				std::map<Json, int> m;
				m[Json(1.0)] = 10;
				m[Json(2.0)] = 20;
				m[Json(nan)] = 99;
				TINYTEST_CHECK(m.size() == 3);
				TINYTEST_CHECK(m[Json(1.0)] == 10);
				TINYTEST_CHECK(m[Json(2.0)] == 20);
				TINYTEST_CHECK(m[Json(nan)] == 99);
				m[Json(nan)] = 100;								// NaN は同じキー
				TINYTEST_CHECK(m.size() == 3);
				TINYTEST_CHECK(m[Json(nan)] == 100);
				TINYTEST_CHECK(m.rbegin()->first == Json(nan));	// NaN は最後
				TINYTEST_CHECK(m.find(Json(nan)) != m.end());
				std::set<Json> s;
				s.insert(a); s.insert(Json(nan)); s.insert(Json(1.0));
				TINYTEST_CHECK(s.size() == 2);
			}
			// ソート: NaN は末尾に並ぶ
			{
				std::vector<Json> v{ Json(3.0), Json(nan), Json(1.0), Json(-inf), Json(nan), Json(inf), Json(2.0) };
				std::sort(v.begin(), v.end());
				TINYTEST_CHECK(v[0] == Json(-inf));
				TINYTEST_CHECK(v[1] == Json(1.0));
				TINYTEST_CHECK(v[2] == Json(2.0));
				TINYTEST_CHECK(v[3] == Json(3.0));
				TINYTEST_CHECK(v[4] == Json(inf));
				TINYTEST_CHECK(v[5] == Json(nan));
				TINYTEST_CHECK(v[6] == Json(nan));
				TINYTEST_CHECK(std::find(v.begin(), v.end(), Json(nan)) != v.end());	// 検索できる
			}
		}

		{// JSON5 の文字列エスケープ (拡張エスケープ / 行継続)
			TINYTEST_MESSAGE("json5 string escape");
			Json::ParseOptions ext = jsonOptions();  ext.extendedEscape = true;
			Json::ParseOptions lc = jsonOptions();   lc.lineContinuation = true;
			const Json::ParseOptions o5 = Json::ParseOptions::json5();
			const auto P = [](const std::string& t, const Json::ParseOptions& o) { return Json::parse(t, o).get<std::string>(); };
			const auto bad = [](const std::string& t, const Json::ParseOptions& o) {
				try { Json::parse(t, o); } catch (Json::ParseException&) { return true; }
				return false;
			};
			// 既定では不可
			for (const char* t : { "\"\\'\"", "\"\\v\"", "\"\\0\"", "\"\\x41\"", "\"\\a\"", "\"\\\n\"", "\"\\\r\"", "\"\\\r\n\"", "\"\\\xE2\x80\xA8\"", "\"\\\xE2\x80\xA9\"" }) {
				TINYTEST_CHECK(bad(t, jsonOptions()));
				TINYTEST_CHECK(bad(t, lc) == (t[2] != '\n' && t[2] != '\r' && t[2] != '\xE2'));	// 行継続のみ有効: 改行系は可
			}
			// extendedEscape
			TINYTEST_CHECK(P("\"\\'\"", ext) == "'");
			TINYTEST_CHECK(P("\"\\v\"", ext) == "\x0b");
			TINYTEST_CHECK(P("\"\\0\"", ext) == std::string(1, '\0'));
			TINYTEST_CHECK(P("\"\\0a\"", ext) == std::string("\0a", 2));
			TINYTEST_CHECK(P("\"\\x41\"", ext) == "A");
			TINYTEST_CHECK(P("\"\\xe9\"", ext) == "\xC3\xA9");
			TINYTEST_CHECK(P("\"\\xFF\"", ext) == "\xC3\xBF");
			TINYTEST_CHECK(P("\"\\x7f\"", ext) == "\x7f");
			TINYTEST_CHECK(P("\"\\a\"", ext) == "a");
			TINYTEST_CHECK(P("\"\\z\\ \\U\\/\"", ext) == "z U/");
			TINYTEST_CHECK(P("\"\\\xC3\xA9\"", ext) == "\xC3\xA9");			// \é -> é
			TINYTEST_CHECK(P("\"\\\\\\\"\\n\\u0041\"", ext) == "\\\"\nA");		// 既存のエスケープは変わらない
			TINYTEST_CHECK(Json::parse("{\"\\x61\":1}", ext).get<Json::Map>().begin()->first == "a");
			for (const char* t : { "\"\\1\"", "\"\\9\"", "\"\\01\"", "\"\\08\"", "\"\\x\"", "\"\\x4\"", "\"\\x4G\"", "\"\\xG4\"", "\"\\", "\"\\\"", "\"\\\n\"", "\"\\\r\"", "\"\\\xE2\x80\xA8\"" }) {
				TINYTEST_CHECK(bad(t, ext));
			}
			TINYTEST_CHECK(bad("\"a\nb\"", o5));								// 生の改行は JSON5 でも不可
			TINYTEST_CHECK(bad("\"a\rb\"", o5));
			TINYTEST_CHECK(P("\"a\xE2\x80\xA8" "b\"", o5) == "a\xE2\x80\xA8" "b");	// 生の U+2028 は可
			TINYTEST_CHECK(P("\"a\xE2\x80\xA9" "b\"", o5) == "a\xE2\x80\xA9" "b");
			// lineContinuation
			TINYTEST_CHECK(P("\"a\\\nb\"", lc) == "ab");
			TINYTEST_CHECK(P("\"a\\\rb\"", lc) == "ab");
			TINYTEST_CHECK(P("\"a\\\r\nb\"", lc) == "ab");
			TINYTEST_CHECK(P("\"a\\\xE2\x80\xA8" "b\"", lc) == "ab");
			TINYTEST_CHECK(P("\"a\\\xE2\x80\xA9" "b\"", lc) == "ab");
			TINYTEST_CHECK(P("\"\\\n\\\n\\\r\n\"", lc) == "");
			TINYTEST_CHECK(P("\"\\\n\"", lc) == "");
			TINYTEST_CHECK(bad("\"\\\n\n\"", o5));								// 行継続の後でも生の LF は不可
			TINYTEST_CHECK(Json::parse("{\"a\\\nb\":1}", lc).get<Json::Map>().begin()->first == "ab");
			TINYTEST_CHECK(bad("\"\\a\"", lc));
			TINYTEST_CHECK(bad("\"a\\\xE2\x80\xAA\"", lc));						// U+202A は改行ではない
			TINYTEST_CHECK(bad("\"a\\\xE2\x80", lc));
			TINYTEST_CHECK(bad("\"a\\\n", lc));									// 閉じていない
			// json5() 全部
			TINYTEST_CHECK(P("\"\\'\\v\\0\\x41\\q\\\nZ\"", o5) == std::string("'\x0b\0AqZ", 6));
		}

		{// 生の UTF-8 を含む文字列 (入力側)
			TINYTEST_MESSAGE("raw utf-8 input");
			const Json::ParseOptions o5 = Json::ParseOptions::json5();
			const std::string a = "\xE3\x81\x82";				// あ
			const std::string rice = "\xF0\x9F\x8D\x99";		// 🍙
			const std::string e9 = "\xC3\xA9";					// é
			const auto P = [](const std::string& t, const Json::ParseOptions& o = jsonOptions()) { return Json::parse(t, o).get<std::string>(); };
			for (const Json::ParseOptions& o : { jsonOptions(), o5 }) {		// JSON でも JSON5 でも同じ
				TINYTEST_CHECK(P("\"" + a + "\"", o) == a);
				TINYTEST_CHECK(P("\"" + a + rice + e9 + "\"", o) == a + rice + e9);
				TINYTEST_CHECK(P("\"x" + a + "y\"", o) == "x" + a + "y");
				TINYTEST_CHECK(P("\"\xE2\x80\x80\xE2\x80\xAA\"", o) == "\xE2\x80\x80\xE2\x80\xAA");		// E2 80 xx (U+2028/2029 以外)
				TINYTEST_CHECK(P("\"\xFF\xFE\"", o) == "\xFF\xFE");										// 不正な UTF-8 も素通し(従来どおり)
				TINYTEST_CHECK(Json::parse("{\"" + a + "\":\"" + rice + "\"}", o).get<Json::Map>().begin()->first == a);
				TINYTEST_CHECK(Json::parse("[\"" + a + "\",\"" + rice + "\"]", o).get<Json::Array>().size() == 2);
				TINYTEST_CHECK(P("\"" + a + "\\n" + rice + "\\u0041" + e9 + "\\\"" + "\"", o) == a + "\n" + rice + "A" + e9 + "\"");	// エスケープと混在
			}
			// 長い文字列でも壊れない
			{
				std::string body;
				for (int i = 0; i < 20000; i++) body += a;
				TINYTEST_CHECK(P("\"" + body + "\"") == body);
			}
			// JSON5 のエスケープと隣り合う場合
			TINYTEST_CHECK(P("\"\\\n" + a + "\"", o5) == a);									// 行継続の直後
			TINYTEST_CHECK(P("\"" + a + "\\\n\"", o5) == a);									// 行継続の直前
			TINYTEST_CHECK(P("\"\\\xE2\x80\xA8" + a + "\"", o5) == a);						// U+2028 の行継続の直後
			TINYTEST_CHECK(P("\"\\" + a + "\"", o5) == a);									// \あ -> あ
			TINYTEST_CHECK(P("\"\\" + rice + "\"", o5) == rice);
			TINYTEST_CHECK(P("\"\\x41" + a + "\"", o5) == "A" + a);
			// 往復
			TINYTEST_CHECK(Json::parse(Json(a + rice).stringify()).get<std::string>() == a + rice);
		}

		{// JSON5 のシングルクォート文字列
			TINYTEST_MESSAGE("single quote");
			Json::ParseOptions sq = jsonOptions();  sq.singleQuote = true;
			const Json::ParseOptions o5 = Json::ParseOptions::json5();
			const auto P = [](const std::string& t, const Json::ParseOptions& o) { return Json::parse(t, o).get<std::string>(); };
			const auto bad = [](const std::string& t, const Json::ParseOptions& o) {
				try { Json::parse(t, o); } catch (Json::ParseException&) { return true; }
				return false;
			};
			// 既定では不可
			for (const char* t : { "'abc'", "''", "{'a':1}", "['a']", "{\"a\":'b'}" }) TINYTEST_CHECK(bad(t, jsonOptions()));
			// singleQuote のみ
			TINYTEST_CHECK(P("'abc'", sq) == "abc");
			TINYTEST_CHECK(P("''", sq) == "");
			TINYTEST_CHECK(P("\"abc\"", sq) == "abc");								// " も従来どおり
			TINYTEST_CHECK(P("'a\"b'", sq) == "a\"b");								// ' の中の " はそのまま
			TINYTEST_CHECK(P("\"a'b\"", sq) == "a'b");								// " の中の ' はそのまま
			TINYTEST_CHECK(P("'a\\'b'", sq) == "a'b");								// \' (extendedEscape が無効でも使える)
			TINYTEST_CHECK(P("'a\\\"b'", sq) == "a\"b");							// \" も可
			TINYTEST_CHECK(P("'\\n\\t\\u0041\\\\'", sq) == "\n\tA\\");				// 既存のエスケープ
			TINYTEST_CHECK(P("'\xE3\x81\x82'", sq) == "\xE3\x81\x82");				// 生の UTF-8
			TINYTEST_CHECK(bad("\"a\\'b\"", sq));									// " の中の \' は extendedEscape が必要
			TINYTEST_CHECK(bad("'abc", sq));										// 閉じていない
			TINYTEST_CHECK(bad("'abc\"", sq));										// 種類が違うクォートでは閉じない
			TINYTEST_CHECK(bad("\"abc'", sq));
			TINYTEST_CHECK(bad("'a\nb'", sq));										// 生の改行
			TINYTEST_CHECK(bad("'a\tb'", sq));										// 生のタブ (allowRawControlChars が無効)
			TINYTEST_CHECK(bad("'a\\", sq));
			TINYTEST_CHECK(bad("'a\\'", sq));
			TINYTEST_CHECK(bad("'a'b'", sq));										// 末尾に余り
			TINYTEST_CHECK(bad("'a' 'b'", sq));
			TINYTEST_CHECK(bad("'a\\v'", sq));										// 他の拡張エスケープは不可
			// キー・配列・入れ子
			{
				const Json j = Json::parse("{'a':'x', \"b\":'y', 'c\"d':[ 'p', \"q\", 'r\\'s' ], 'e':{'f':1}}", sq);
				TINYTEST_CHECK(j["a"].get<std::string>() == "x");
				TINYTEST_CHECK(j["b"].get<std::string>() == "y");
				TINYTEST_CHECK(j["c\"d"].get<Json::Array>().size() == 3);
				TINYTEST_CHECK(j["c\"d"][2].get<std::string>() == "r's");
				TINYTEST_CHECK(j["e"]["f"].get<int>() == 1);
			}
			TINYTEST_CHECK(bad("{'a' 1}", sq));
			TINYTEST_CHECK(bad("{'a':}", sq));
			TINYTEST_CHECK(bad("{'a':1,'b'}", sq));
			TINYTEST_CHECK(bad("[1 'a']", sq));
			// ' はコメント・数値の中などでは特別扱いしない
			TINYTEST_CHECK(Json::parse("[1, /* ' */ 2, // '\n 3]", sq).get<Json::Array>().size() == 3);
			TINYTEST_CHECK(bad("[1']", sq));
			// 他のオプションとの組み合わせ
			TINYTEST_CHECK(P("'a\\\nb'", o5) == "ab");								// 行継続
			TINYTEST_CHECK(P("'\\x41\\v\\0\\q\\''", o5) == std::string("A\x0b\0q'", 5));
			TINYTEST_CHECK(P("'a\tb'", o5) == "a\tb");								// 生のタブ (JSON5)
			// stringify は " で出力され、往復できる
			{
				const Json j = Json::parse("{'a':'it\\'s \"x\"'}", sq);
				TINYTEST_CHECK(j.stringify() == "{\"a\":\"it's \\\"x\\\"\"}");
				TINYTEST_CHECK(Json::parse(j.stringify()) == j);
			}
		}

		{// JSON5 の引用符なしキー
			TINYTEST_MESSAGE("unquoted key");
			Json::ParseOptions uk = jsonOptions();  uk.unquotedKey = true;
			const Json::ParseOptions o5 = Json::ParseOptions::json5();
			const auto bad = [](const std::string& t, const Json::ParseOptions& o) {
				try { Json::parse(t, o); } catch (Json::ParseException&) { return true; }
				return false;
			};
			const auto keys = [](const std::string& t, const Json::ParseOptions& o) {
				std::string r;
				const Json j = Json::parse(t, o);				// 一時オブジェクトの get<Map>() を range-for に直接渡さない (寿命が切れる)
				for (const auto& kv : j.get<Json::Map>()) r += kv.first + ",";
				return r;
			};
			// 既定では不可
			for (const char* t : { "{a:1}", "{_a:1}", "{$a:1}", "{a1:1}" }) TINYTEST_CHECK(bad(t, jsonOptions()));
			// 基本
			TINYTEST_CHECK(keys("{a:1}", uk) == "a,");
			TINYTEST_CHECK(keys("{abc:1,def:2}", uk) == "abc,def,");
			TINYTEST_CHECK(keys("{_a:1,$b:2,c_d:3,e$:4,F9:5}", uk) == "$b,F9,_a,c_d,e$,");
			TINYTEST_CHECK(keys("{ a : 1 }", uk) == "a,");						// 空白
			TINYTEST_CHECK(keys("{a/*c*/:1}", uk) == "a,");						// コメントとの境界
			TINYTEST_CHECK(keys("{\n  a: 1, // c\n  b: 2\n}", uk) == "a,b,");
			TINYTEST_CHECK(keys("{a:1,}", uk) == "a,");							// 末尾のカンマ
			TINYTEST_CHECK(keys("{true:1,null:2,false:3,Infinity:4,NaN:5}", uk) == "Infinity,NaN,false,null,true,");	// 予約語もキー
			TINYTEST_CHECK(Json::parse("{a:1}", uk)["a"].get<int>() == 1);
			TINYTEST_CHECK(keys("{\"a\":1,b:2,'c':3}", o5) == "a,b,c,");		// 引用符あり・なしの混在
			TINYTEST_CHECK(keys("{\"a\":1,b:2}", uk) == "a,b,");
			TINYTEST_CHECK(keys("{a:1,a:2}", uk) == "a,");						// 重複は後勝ち
			TINYTEST_CHECK(Json::parse("{a:1,a:2}", uk)["a"].get<int>() == 2);
			// 非 ASCII
			const std::string name = "\xE5\x90\x8D\xE5\x89\x8D";				// 名前
			TINYTEST_CHECK(keys("{" + name + ":1}", uk) == name + ",");
			TINYTEST_CHECK(keys("{a" + name + "1:1}", uk) == "a" + name + "1,");
			TINYTEST_CHECK(keys("{\xF0\x9F\x8D\x99:1}", uk) == "\xF0\x9F\x8D\x99,");
			TINYTEST_CHECK(keys("{" + name + "\xE3\x80\x80:1}", o5) == name + ",");		// 後ろの U+3000 は空白 (extendedWhitespace)
			TINYTEST_CHECK(keys("{\xC2\xA0" "a:1}", o5) == "a,");							// 前の NBSP は空白
			// 入れ子・配列
			{
				const Json j = Json::parse("{a:{b:[{c:1},{d:'x'}]}}", o5);
				TINYTEST_CHECK(j["a"]["b"][0]["c"].get<int>() == 1);
				TINYTEST_CHECK(j["a"]["b"][1]["d"].get<std::string>() == "x");
			}
			// 不正
			for (const char* t : { "{1a:1}", "{a-b:1}", "{a b:1}", "{a.b:1}", "{a:1,b}", "{a}", "{:1}", "{a:}", "{a::1}", "{a 1}", "{a:1 b:2}", "{@:1}", "{#a:1}", "{a:1,,}", "{,a:1}", "{a" }) {
				TINYTEST_CHECK(bad(t, uk));
			}
			TINYTEST_CHECK(bad("[a]", uk));										// 値には使えない
			TINYTEST_CHECK(bad("{a:b}", uk));
			TINYTEST_CHECK(bad("a", uk));
			// \uXXXX (識別子の中のエスケープ)
			TINYTEST_CHECK(keys("{a\\u0062:1}", uk) == "ab,");
			TINYTEST_CHECK(keys("{\\u0061:1}", uk) == "a,");
			TINYTEST_CHECK(keys("{sig\\u03A3ma:1}", uk) == "sig\xCE\xA3" "ma,");			// Σ
			TINYTEST_CHECK(keys("{\\u0041\\u0042:1,\\u005F:2,\\u0024:3,a\\u0031:4}", uk) == "$,AB,_,a1,");
			TINYTEST_CHECK(keys("{\\uD83C\\uDF59:1}", uk) == "\xF0\x9F\x8D\x99,");		// サロゲートペア
			TINYTEST_CHECK(keys("{x\\u3042y:1}", uk) == "x\xE3\x81\x82y,");
			for (const char* t : { "{\\u0031a:1}", "{a\\u002d:1}", "{\\u0020:1}", "{a\\u00:1}", "{a\\uZZZZ:1}", "{\\uD83C:1}", "{\\uDF59:1}", "{a\\x41:1}", "{a\\:1}", "{\\:1}", "{a\\u0000:1}" }) {
				TINYTEST_CHECK(bad(t, uk));
			}
			// 他の機能は変わらない
			TINYTEST_CHECK(bad("{'a':1}", uk));									// singleQuote が無効なら不可
			TINYTEST_CHECK(Json::parse("{\"a\":1}", uk)["a"].get<int>() == 1);
			// stringify はキーを " で囲んで出力し、往復できる
			{
				const Json j = Json::parse("{a:1,_b:[2],c:{d:'x'}}", o5);
				TINYTEST_CHECK(j.stringify() == "{\"_b\":[2],\"a\":1,\"c\":{\"d\":\"x\"}}");
				TINYTEST_CHECK(Json::parse(j.stringify()) == j);
			}
		}

		{// 行コメントの終端 (LF, CR, CRLF, U+2028, U+2029)
			TINYTEST_MESSAGE("line comment terminator");
			const Json::ParseOptions o5 = Json::ParseOptions::json5();
			for (const char* nl : { "\n", "\r", "\r\n", "\xE2\x80\xA8", "\xE2\x80\xA9" }) {
				const std::string n = nl;
				const Json::ParseOptions o = (n.size() == 3) ? o5 : jsonOptions();		// U+2028, U+2029 が空白として使われる箇所は extendedWhitespace が必要
				TINYTEST_CHECK(Json::parse("{" + n + "// c" + n + "\"a\":1}", o)["a"].get<int>() == 1);					// 改行までがコメント。その後は通常の入力
				TINYTEST_CHECK(Json::parse("[1,// c" + n + "2]", o).get<Json::Array>().size() == 2);
				TINYTEST_CHECK(Json::parse("[1]// c" + n, o).get<Json::Array>().size() == 1);							// 文末
				TINYTEST_CHECK(Json::parse("[1]// c" + n + "// d" + n, o).get<Json::Array>().size() == 1);			// 連続
				TINYTEST_CHECK(Json::parse("{// c" + n + "a: 'x'}", o5)["a"].get<std::string>() == "x");
			}
			TINYTEST_CHECK(Json::parse("[1]// c").get<Json::Array>().size() == 1);								// 改行なしで文末
			TINYTEST_CHECK(Json::parse("[1// \xE2\x80\xA7 \xE2\x80\xAA\n]").get<Json::Array>().size() == 1);	// U+2027, U+202A は改行ではない
			TINYTEST_CHECK(Json::parse("[1,// c\xE2\x80\n2]").get<Json::Array>().size() == 2);					// 途切れた E2 80 は改行ではない
			// 改行がコメントを終わらせるので、次の行は通常の入力として解釈される (エラーになる)
			for (const char* nl : { "\r", "\xE2\x80\xA8", "\xE2\x80\xA9" }) {
				try { Json::parse(std::string("[1,// c") + nl + "x]"); TINYTEST_CHECK(false); } catch (Json::ParseException&) {}
			}
		}

		{// ParseOptions::json() (厳密な JSON)
			TINYTEST_MESSAGE("strict json options");
			const Json::ParseOptions oj = Json::ParseOptions::json();
			const Json::ParseOptions od;
			// 設定内容
			TINYTEST_CHECK(!oj.comment && !oj.trailingComma);
			TINYTEST_CHECK(od.comment && od.trailingComma && od.allowRawControlChars && od.hexNumber && od.nonFinite && od.plusSign && od.leadingDecimalPoint && od.trailingDecimalPoint);	// 既定は JSON5 (全機能が有効)
			TINYTEST_CHECK(od.extendedWhitespace && od.extendedEscape && od.lineContinuation && od.singleQuote && od.unquotedKey);
			{
				const Json j = Json::parse("{a:'x', b:0x10, c:[.5, 1., +2, NaN, Infinity,], /* c */ \"d\":\"\\v\\x41\"}");	// オプションなしで JSON5 としてパース
				TINYTEST_CHECK(j["a"].get<std::string>() == "x");
				TINYTEST_CHECK(j["b"].get<int>() == 16);
				TINYTEST_CHECK(j["c"].get<Json::Array>().size() == 5);
				TINYTEST_CHECK(j["d"].get<std::string>() == "\vA");
			}
			TINYTEST_CHECK(Json::ParseOptions::json5().singleQuote && Json::ParseOptions::json5().unquotedKey);	// json5() は既定と同じ
			TINYTEST_CHECK(!oj.allowRawControlChars && !oj.hexNumber && !oj.nonFinite && !oj.plusSign && !oj.leadingDecimalPoint && !oj.trailingDecimalPoint);
			TINYTEST_CHECK(!oj.extendedWhitespace && !oj.extendedEscape && !oj.lineContinuation && !oj.singleQuote && !oj.unquotedKey);
			// 正しい JSON は通る
			TINYTEST_CHECK(Json::parse("{\"a\":[1,-2.5e3,true,false,null,\"x\\n\\u3042\"]}", oj)["a"].get<Json::Array>().size() == 6);
			TINYTEST_CHECK(Json::parse(" \t\r\n[1]\n", oj).get<Json::Array>().size() == 1);
			TINYTEST_CHECK(Json::parse("\xEF\xBB\xBF[1]", oj).get<Json::Array>().size() == 1);			// 先頭の BOM
			// JSON として不正なものは、全てエラー
			for (const char* t : {
				"[1,]", "{\"a\":1,}", "// c\n[1]", "/* c */[1]", "[1]// c", "[1,/* c */2]",			// 末尾のカンマ、コメント
				"[01]", "[1.]", "[.5]", "[+1]", "[0x10]", "[NaN]", "[Infinity]", "[-Infinity]",			// 数値
				"['a']", "{'a':1}", "{a:1}", "[\"a\tb\"]", "[\"a\\'b\"]", "[\"\\x41\"]", "[\"\\v\"]",	// 文字列、キー
				"[\"a\\\nb\"]", "[1,\v2]", "[1,\f2]", "[1,\xC2\xA0" "2]", "[1,\xE2\x80\xA8" "2]",		// 行継続、空白
			}) {
				TINYTEST_CHECK_THROW(Json::parse(t, oj), Json::ParseException);
			}
			// 同じ入力が json5() では通る (一部)
			const Json::ParseOptions o5 = Json::ParseOptions::json5();
			for (const char* t : { "[1,]", "// c\n[1]", "[1.]", "[.5]", "[+1]", "[0x10]", "['a']", "{a:1}" }) {
				TINYTEST_CHECK(Json::parse(t, o5).isType(Json::Type::Array) || Json::parse(t, o5).isType(Json::Type::Map));
			}
		}

		{// 入れ子の深さの制限 (maxDepth)
			TINYTEST_MESSAGE("max depth");
			const Json::ParseOptions od;
			TINYTEST_CHECK(od.maxDepth == 512);
			const auto nest = [](size_t n, const std::string& open, const std::string& close) {
				std::string r;
				for (size_t i = 0; i < n; i++) r += open;
				for (size_t i = 0; i < n; i++) r += close;
				return r;
			};
			const auto bad = [](const std::string& t, const Json::ParseOptions& o) {
				try { Json::parse(t, o); } catch (Json::ParseException&) { return true; }
				return false;
			};
			// 既定の深さ: 512 まで可、513 でエラー
			TINYTEST_CHECK(!bad(nest(512, "[", "]"), od));
			TINYTEST_CHECK(bad(nest(513, "[", "]"), od));
			{
				std::string o512, o513;
				for (int i = 0; i < 512; i++) o512 += "{\"a\":";
				o512 += "1";
				for (int i = 0; i < 512; i++) o512 += "}";
				o513 = "{\"a\":" + o512 + "}";
				TINYTEST_CHECK(!bad(o512, od));
				TINYTEST_CHECK(bad(o513, od));
			}
			{
				std::string m;																		// 配列とオブジェクトの混在
				for (int i = 0; i < 256; i++) m += "[{\"a\":";
				m += "1";
				for (int i = 0; i < 256; i++) m += "}]";
				TINYTEST_CHECK(!bad(m, od));														// 深さ 512
				TINYTEST_CHECK(bad("[" + m + "]", od));											// 深さ 513
			}
			// 深さ 512 のデータは、コピー・比較・出力・破棄ができる
			{
				const Json j = Json::parse(nest(512, "[", "]"), od);
				const Json c = j;
				TINYTEST_CHECK(c == j);
				TINYTEST_CHECK(j.stringify() == nest(512, "[", "]"));
			}
			// 指定した深さ
			Json::ParseOptions o3 = od;
			o3.maxDepth = 3;
			TINYTEST_CHECK(!bad("[[[1]]]", o3));
			TINYTEST_CHECK(bad("[[[[1]]]]", o3));
			TINYTEST_CHECK(!bad("{\"a\":{\"b\":{\"c\":1}}}", o3));
			TINYTEST_CHECK(bad("{\"a\":{\"b\":{\"c\":{\"d\":1}}}}", o3));
			TINYTEST_CHECK(!bad("[1,2,[3,4],[5,[6]]]", o3));									// 兄弟は深さに数えない
			o3.maxDepth = 0;
			TINYTEST_CHECK(!bad("1", o3));														// 0 なら、配列とオブジェクトは使えない
			TINYTEST_CHECK(bad("[]", o3));
			TINYTEST_CHECK(bad("{}", o3));
			Json::ParseOptions oBig = od;
			oBig.maxDepth = 2000;
			TINYTEST_CHECK(!bad(nest(1000, "[", "]"), oBig));									// 引き上げることもできる
			// 深い入力は、大量にたどる前にエラーになる (閉じていなくても、巨大でも)
			TINYTEST_CHECK(bad(std::string(100000, '['), od));
			TINYTEST_CHECK(bad(nest(100000, "[", "]"), od));
			TINYTEST_CHECK(bad(std::string(100000, '['), Json::ParseOptions::json()));
		}
		TINYTEST_MESSAGE("all done");		// 最後まで実行された目印 (ctest が成功の判定に使う。例外はテスト内で捕まえているので、終了コードだけでは判定できない)
	} catch (std::exception& e) {				// パース 失敗
		std::cerr << e.what() << std::endl;
	} catch (...) {
		std::cerr << "unknown exception." << std::endl;
	}

});


