// filepath: include/ui/core/Attributes.hpp
/**
 * @file Attributes.hpp
 * @brief Cross-compiler C++ safety and lifetime attribute macros for CPPUI.
 *        跨編譯器 C++ 安全性與生命週期屬性巨集定義。
 */

#pragma once

#include "compat/Compat.hpp"

// Cross-compiler lifetime-bound annotation for view-returning member functions
// 跨編譯器視圖回傳函式生命週期繫結標註，捕捉暫時物件或容器重設後之懸空視圖
#if defined(__clang__) && defined(__has_cpp_attribute)
#  if __has_cpp_attribute(clang::lifetimebound)
#    define CPPUI_LIFETIMEBOUND [[clang::lifetimebound]]
#  else
#    define CPPUI_LIFETIMEBOUND
#  endif
#elif defined(_MSC_VER) && (_MSC_VER >= 1929) && defined(__has_cpp_attribute)
#  if __has_cpp_attribute(msvc::lifetimebound)
#    define CPPUI_LIFETIMEBOUND [[msvc::lifetimebound]]
#  else
#    define CPPUI_LIFETIMEBOUND
#  endif
#else
#  define CPPUI_LIFETIMEBOUND
#endif

// Cross-compiler maybe_unused attribute macro compatible with C++14 through C++23
// 跨編譯器與跨 C++ 標準 (C++14~C++23) 之 maybe_unused 屬性巨集
#if (COMPAT_CPLUSPLUS >= COMPAT_CXX_17) && defined(__has_cpp_attribute)
#  if __has_cpp_attribute(maybe_unused)
#    define CPPUI_MAYBE_UNUSED [[maybe_unused]]
#  endif
#endif
#if !defined(CPPUI_MAYBE_UNUSED)
#  if defined(__clang__) || defined(__GNUC__)
#    define CPPUI_MAYBE_UNUSED __attribute__((unused))
#  else
#    define CPPUI_MAYBE_UNUSED
#  endif
#endif
