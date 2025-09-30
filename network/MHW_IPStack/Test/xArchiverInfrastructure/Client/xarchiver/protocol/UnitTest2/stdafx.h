// stdafx.h : include file for standard system include files,
// or project specific include files that are used frequently, but
// are changed infrequently
//
#pragma once
#define WIN32
#define _CONSOLE
#define WIN32_LEAN_AND_MEAN		// Exclude rarely-used stuff from Windows headers
#define _CRT_SECURE_NO_DEPRECATE 
#define _SCL_SECURE_NO_DEPRECATE
#include <vld.h>
#pragma warning (push)
#pragma warning (disable: 4267)
#include <boost/test/auto_unit_test.hpp>
#pragma warning (pop)
#if _MSC_VER == 1400
	#define BOOST_LIB_COMP_VERSION "vc80"
#else
	#error "Unsupported Version of Complier"
#endif
// disable dllimport for winsock declarations
#include <windows.h>
#undef FAR
#define FAR 
#undef PASCAL
#define PASCAL
#define WINSOCK_API_LINKAGE
#include <winsock2.h>
#include <bmock/bmock.hpp>
#include <bmock/bmock_util.hpp>

#include <encoding.h>
#include <message.h>
#include <messaging.h>
#include <msgformat.h>
#include <propbag.h>
#include <messageprinter.h>
#include <xar_porting.h>

#undef TRACE
#define TRACE(m)
