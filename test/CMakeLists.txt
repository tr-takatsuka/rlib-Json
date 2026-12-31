# test/CMakeLists.txt : テスト
#   ビルドして実行:  cmake -S . -B build && cmake --build build && ctest --test-dir build --output-on-failure
#   (CMake 3.20 より前は、build フォルダで ctest --output-on-failure)

# 単体テスト。(実行ファイル名を test にすると、CMake が予約している test ターゲットと衝突するので json_test にしている)
add_executable (json_test
	"./main.cpp"
	"./Json_test.cpp"
)
add_test(NAME json_test COMMAND json_test)
# tinytest は、テスト内の例外を捕まえて終了コード 0 で終わることがある。そのため、終了コードではなく出力で判定する。
#   最後まで実行されて ("all done")、失敗の表示 ("CHECK failed" や "test failed") がなければ成功。
set_tests_properties(json_test PROPERTIES
	PASS_REGULAR_EXPRESSION "all done"
	FAIL_REGULAR_EXPRESSION "failed"
)

# 適合テスト (C++17 が必要)。  cmake -DJSON5_CONFORMANCE=ON ..
#   テスト集はこのリポジトリに含まれない。次のように test の中に clone すると、ctest に登録される。(clone したあとで cmake をやり直すこと)
#     git clone --depth 1 https://github.com/nst/JSONTestSuite.git test/JSONTestSuite
#     git clone --depth 1 https://github.com/json5/json5-tests.git  test/json5-tests
#   単独で実行する場合:  json_conformance <JSONTestSuite の test_parsing フォルダ>、  json5_conformance <json5-tests のフォルダ>
option(JSON5_CONFORMANCE "Build the JSON / JSON5 conformance tools" OFF)
if(JSON5_CONFORMANCE)
	add_executable (json5_conformance "./json5_conformance.cpp")
	add_executable (json_conformance "./json_conformance.cpp")
	set_target_properties(json5_conformance json_conformance PROPERTIES CXX_STANDARD 17 CXX_STANDARD_REQUIRED ON)

	if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/JSONTestSuite/test_parsing")
		add_test(NAME json_conformance COMMAND json_conformance "${CMAKE_CURRENT_SOURCE_DIR}/JSONTestSuite/test_parsing")
	else()
		message(STATUS "JSONTestSuite not found in test/ : json_conformance is not added to ctest")
	endif()
	if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/json5-tests")
		add_test(NAME json5_conformance COMMAND json5_conformance "${CMAKE_CURRENT_SOURCE_DIR}/json5-tests")
	else()
		message(STATUS "json5-tests not found in test/ : json5_conformance is not added to ctest")
	endif()
endif()
