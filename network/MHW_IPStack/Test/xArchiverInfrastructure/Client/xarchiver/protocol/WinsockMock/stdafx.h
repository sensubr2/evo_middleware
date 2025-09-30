#pragma once
#define WIN32
#define _LIB
#define WIN32_LEAN_AND_MEAN		// Exclude rarely-used stuff from Windows headers
#define _CRT_SECURE_NO_DEPRECATE 
#define _SCL_SECURE_NO_DEPRECATE
#pragma warning (disable: 4267)
#include <boost/test/auto_unit_test.hpp>
#pragma warning (default: 4267)

// disable dllimport for winsock declarations
#include <windows.h>
#undef FAR
#define FAR 
#undef PASCAL
#define PASCAL
#define WINSOCK_API_LINKAGE
#include <winsock2.h>
#undef IN
#undef OUT
#include <bmock/bmock.hpp>
#include <bmock/bmock_util.hpp>
