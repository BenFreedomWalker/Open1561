/*
    Open1560 - An Open Source Re-Implementation of Midtown Madness 1 Beta
    Copyright (C) 2020 Brick

    This program is free software: you can redistribute it and/or modify
    it under the terms of the GNU General Public License as published by
    the Free Software Foundation, either version 3 of the License, or
    (at your option) any later version.
*/

#pragma once

// Minimal COM/Win32 type surface required by the vendored DirectInput headers.
// This is a compile-time compatibility layer, not a Win32 runtime replacement.
#if !defined(_WIN32)

#include <cstddef>
#include <cstdint>

#include "guid.h"

using BOOL = std::int32_t;
using BYTE = std::uint8_t;
using CHAR = char;
using DWORD = std::uint32_t;
using LONG = std::int32_t;
using ULONG = std::uint32_t;
using WORD = std::uint16_t;
using WCHAR = wchar_t;
using HRESULT = std::int32_t;

using HANDLE = void*;
using HINSTANCE = void*;
using HWND = void*;
using LPVOID = void*;
using LPCVOID = const void*;
using LPSTR = CHAR*;
using LPCSTR = const CHAR*;
using LPWSTR = WCHAR*;
using LPCWSTR = const WCHAR*;
using LPDWORD = DWORD*;
using LPLONG = LONG*;
using LPGUID = GUID*;
using REFGUID = const GUID&;
using REFIID = const GUID&;

class IUnknown
{
public:
    virtual HRESULT QueryInterface(REFIID riid, LPVOID* object) = 0;
    virtual ULONG AddRef() = 0;
    virtual ULONG Release() = 0;
protected:
    virtual ~IUnknown() = default;
};

using LPUNKNOWN = IUnknown*;

#define STDMETHODCALLTYPE
#define STDMETHOD(method) virtual HRESULT STDMETHODCALLTYPE method
#define STDMETHOD_(type, method) virtual type STDMETHODCALLTYPE method
#define THIS
#define THIS_
#define PURE = 0
#define DECLARE_INTERFACE_(interface_name, base_interface) struct interface_name : public base_interface

#ifndef MAX_PATH
#    define MAX_PATH 260
#endif

#ifndef FAR
#    define FAR
#endif
#ifndef PASCAL
#    define PASCAL
#endif
#ifndef WINAPI
#    define WINAPI
#endif
#ifndef CALLBACK
#    define CALLBACK
#endif

#ifndef MAKEWORD
#    define MAKEWORD(low, high) ((WORD)(((BYTE)(low)) | ((WORD)((BYTE)(high))) << 8))
#endif
#ifndef LOBYTE
#    define LOBYTE(value) ((BYTE)(value))
#endif
#ifndef HIBYTE
#    define HIBYTE(value) ((BYTE)(((WORD)(value)) >> 8))
#endif
#ifndef LOWORD
#    define LOWORD(value) ((WORD)(value))
#endif

#ifndef S_OK
#    define S_OK ((HRESULT)0)
#endif
#ifndef E_NOTIMPL
#    define E_NOTIMPL ((HRESULT)0x80004001L)
#endif
#ifndef E_NOINTERFACE
#    define E_NOINTERFACE ((HRESULT)0x80004002L)
#endif
#ifndef E_POINTER
#    define E_POINTER ((HRESULT)0x80004003L)
#endif
#ifndef E_FAIL
#    define E_FAIL ((HRESULT)0x80004005L)
#endif

#endif // !_WIN32
