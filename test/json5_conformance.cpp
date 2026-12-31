#include "../Json.h"

// JSON5 公式テスト集 (https://github.com/json5/json5-tests) を使った適合テストです。C++17 以降が必要です。
//
//   使い方:  json5_conformance <json5-tests のフォルダ>
//
// ファイルの拡張子が期待する結果を表します。
//   .json   JSON として正しい。  json5() でも、JSON の設定 (json() にコメントと末尾のカンマを許可したもの) でも、パースできる。
//   .json5  JSON5 として正しい。 json5() でパースできる。
//   .js     JavaScript としては正しいが、JSON5 では不正。 json5() でもエラー。
//   .txt    どこでも不正。       json5() でも、JSON の設定でも、エラー。
// 期待と違うファイルがあれば表示し、終了コード 1 を返します。
//
// テスト集は同梱していません。次のように取得してください。
//   git clone --depth 1 https://github.com/json5/json5-tests.git

#include <algorithm>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <sstream>

namespace fs = std::filesystem;

static bool parses(const std::string& text, const rlib::Json::ParseOptions& opt) {
	try {
		rlib::Json::parse(text, opt);
		return true;
	} catch (std::exception&) {
		return false;
	}
}

int main(int argc, char** argv) {
	if (argc != 2) {
		std::cerr << "usage: " << argv[0] << " <json5-tests folder>" << std::endl;
		return 2;
	}
	const fs::path root = argv[1];
	if (!fs::is_directory(root)) {
		std::cerr << "not a folder: " << root.string() << std::endl;
		return 2;
	}

	std::vector<fs::path> files;
	for (const auto& e : fs::recursive_directory_iterator(root)) {
		if (!e.is_regular_file()) continue;
		const std::string ext = e.path().extension().string();
		if (ext == ".json" || ext == ".json5" || ext == ".js" || ext == ".txt") {
			if (e.path().filename() == "README.txt") continue;
			files.push_back(e.path());
		}
	}
	std::sort(files.begin(), files.end());
	if (files.empty()) {
		std::cerr << "no test files in " << root.string() << std::endl;
		return 2;
	}

	const rlib::Json::ParseOptions opt5 = rlib::Json::ParseOptions::json5();
	rlib::Json::ParseOptions optJson = rlib::Json::ParseOptions::json();
	optJson.comment = true;							// 公式テスト集の comments/irregular-block-comment.json は、.json だがコメントを含むため、コメントは許可する
	optJson.trailingComma = true;
	int mismatch = 0;
	for (const auto& path : files) {
		std::ifstream f(path, std::ios::binary);
		std::stringstream ss;
		ss << f.rdbuf();
		const std::string text = ss.str();
		const std::string ext = path.extension().string();
		const bool expect = (ext == ".json" || ext == ".json5");		// パースできるはずか

		const auto check = [&](const char* mode, const rlib::Json::ParseOptions& opt) {
			if (parses(text, opt) != expect) {
				std::cout << "MISMATCH [" << mode << "] " << fs::relative(path, root).generic_string() << "  (expected " << (expect ? "success" : "error") << ")" << std::endl;
				mismatch++;
			}
		};
		check("json5()", opt5);
		if (ext == ".json" || ext == ".txt") check("json()+comment", optJson);	// JSON として同じ結果になるはず
	}
	std::cout << files.size() << " files, " << mismatch << " mismatch" << std::endl;
	return mismatch == 0 ? 0 : 1;
}
