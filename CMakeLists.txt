# CMakeLists.txt : rlib-json のルート。Json.h はヘッダだけで使えるので、ここでビルドするものはありません。
# テストは test フォルダにあります。
#
cmake_minimum_required (VERSION 3.8)

project ("rlib_json")

# デフォルトは Release ビルド
if(NOT CMAKE_BUILD_TYPE)
	set(CMAKE_BUILD_TYPE "Release" CACHE STRING
	"Choose the type of build, options are: None Debug Release RelWithDebInfo MinSizeRel."
	FORCE)
endif()

set(CMAKE_CXX_STANDARD 11)
set(CMAKE_CXX_EXTENSIONS OFF)

# テスト (ctest で実行できる)
enable_testing()
add_subdirectory (test)
