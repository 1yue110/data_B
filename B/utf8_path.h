#pragma once

#include <cstddef>
#include <string>

#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#endif

namespace IO{
namespace Detail{

#ifdef _WIN32
    // 控制台读入的路径是 UTF-8 字节串，Windows 的文件 API 需要宽字符路径。
    // io.cpp 与 display.cpp 共用这一份实现，避免各自维护一份副本。
    inline std::wstring Utf8ToWidePath(const std::string& path){
        if(path.empty())return std::wstring();
        const int size = MultiByteToWideChar(CP_UTF8,MB_ERR_INVALID_CHARS,
            path.data(),static_cast<int>(path.size()),nullptr,0);
        if(size <= 0)return std::wstring();
        std::wstring result(static_cast<std::size_t>(size),L'\0');
        MultiByteToWideChar(CP_UTF8,MB_ERR_INVALID_CHARS,
            path.data(),static_cast<int>(path.size()),&result[0],size);
        return result;
    }
#endif

} // namespace Detail
} // namespace IO
