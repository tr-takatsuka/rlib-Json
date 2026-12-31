#include "../Json.h"

// JSON の適合テストです。JSONTestSuite (https://github.com/nst/JSONTestSuite) を使います。C++17 以降が必要です。
//
//   使い方:  json_conformance <JSONTestSuite の test_parsing フォルダ>
//
// ファイル名の先頭が期待する結果を表します。
//   y_  JSON として正しい。 パースできるはず。
//   n_  JSON として不正。   エラーになるはず。
//   i_  実装依存 (受理しても拒否してもよい)。 結果を数えるだけで、不一致にはしない。 (-v を付けると一覧を表示)
// 厳密な JSON として確認するため、ParseOptions::json() (コメントと末尾のカンマも不可) で動かします。
// 期待と違うファイルがあれば表示し、終了コード 1 を返します。
//
// テスト集は同梱していません。次のように取得してください。
//   git clone --depth 1 https://github.com/nst/JSONTestSuite.git

#include <algorithm>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>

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
	bool verbose = false;
	const char* dir = nullptr;
	for (int i = 1; i < argc; i++) {
		if (std::string(argv[i]) == "-v") verbose = true;
		else dir = argv[i];
	}
	if (!dir) {
		std::cerr << "usage: " << argv[0] << " [-v] <JSONTestSuite test_parsing folder>" << std::endl;
		return 2;
	}
	const fs::path root = dir;
	if (!fs::is_directory(root)) {
		std::cerr << "not a folder: " << root.string() << std::endl;
		return 2;
	}

	std::vector<fs::path> files;
	for (const auto& e : fs::recursive_directory_iterator(root)) {
		if (!e.is_regular_file() || e.path().extension() != ".json") continue;
		const std::string name = e.path().filename().string();
		if (name.size() > 2 && name[1] == '_' && (name[0] == 'y' || name[0] == 'n' || name[0] == 'i')) files.push_back(e.path());
	}
	std::sort(files.begin(), files.end());
	if (files.empty()) {
		std::cerr << "no test files in " << root.string() << std::endl;
		return 2;
	}

	const rlib::Json::ParseOptions opt = rlib::Json::ParseOptions::json();		// 厳密な JSON

	int mismatch = 0, nY = 0, nN = 0, nIAccept = 0, nIReject = 0;
	for (const auto& path : files) {
		std::ifstream f(path, std::ios::binary);
		std::stringstream ss;
		ss << f.rdbuf();
		const char kind = path.filename().string()[0];
		const bool ok = parses(ss.str(), opt);
		const std::string rel = fs::relative(path, root).generic_string();
		if (kind == 'i') {
			(ok ? nIAccept : nIReject)++;
			if (verbose) std::cout << "  (i_) " << (ok ? "accept " : "reject ") << rel << std::endl;
			continue;
		}
		(kind == 'y' ? nY : nN)++;
		if (ok != (kind == 'y')) {
			std::cout << "MISMATCH " << rel << "  (expected " << (kind == 'y' ? "success" : "error") << ")" << std::endl;
			mismatch++;
		}
	}
	std::cout << "y_ " << nY << ", n_ " << nN << ", i_ " << (nIAccept + nIReject) << " (accept " << nIAccept << ", reject " << nIReject << ") : " << mismatch << " mismatch" << std::endl;
	return mismatch == 0 ? 0 : 1;
}
