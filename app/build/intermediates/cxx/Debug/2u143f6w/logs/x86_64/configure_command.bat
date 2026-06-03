@echo off
"C:\\PPProgam\\android_sdk\\cmake\\3.22.1\\bin\\cmake.exe" ^
  "-HC:\\Users\\incxiuefb\\Documents\\Files\\clone\\textidor\\app\\src\\main\\cpp" ^
  "-DCMAKE_SYSTEM_NAME=Android" ^
  "-DCMAKE_EXPORT_COMPILE_COMMANDS=ON" ^
  "-DCMAKE_SYSTEM_VERSION=33" ^
  "-DANDROID_PLATFORM=android-33" ^
  "-DANDROID_ABI=x86_64" ^
  "-DCMAKE_ANDROID_ARCH_ABI=x86_64" ^
  "-DANDROID_NDK=C:\\PPProgam\\android_sdk\\ndk\\29.0.14206865" ^
  "-DCMAKE_ANDROID_NDK=C:\\PPProgam\\android_sdk\\ndk\\29.0.14206865" ^
  "-DCMAKE_TOOLCHAIN_FILE=C:\\PPProgam\\android_sdk\\ndk\\29.0.14206865\\build\\cmake\\android.toolchain.cmake" ^
  "-DCMAKE_MAKE_PROGRAM=C:\\PPProgam\\android_sdk\\cmake\\3.22.1\\bin\\ninja.exe" ^
  "-DCMAKE_CXX_FLAGS=-std=c++17 -fexceptions -frtti" ^
  "-DCMAKE_LIBRARY_OUTPUT_DIRECTORY=C:\\Users\\incxiuefb\\Documents\\Files\\clone\\textidor\\app\\build\\intermediates\\cxx\\Debug\\2u143f6w\\obj\\x86_64" ^
  "-DCMAKE_RUNTIME_OUTPUT_DIRECTORY=C:\\Users\\incxiuefb\\Documents\\Files\\clone\\textidor\\app\\build\\intermediates\\cxx\\Debug\\2u143f6w\\obj\\x86_64" ^
  "-DCMAKE_BUILD_TYPE=Debug" ^
  "-BC:\\Users\\incxiuefb\\Documents\\Files\\clone\\textidor\\app\\.cxx\\Debug\\2u143f6w\\x86_64" ^
  -GNinja
