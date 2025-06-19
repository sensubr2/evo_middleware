// stdafx.h : include file for standard system include files,
// or project specific include files that are used frequently, but
// are changed infrequently
//

#ifndef _STDAFX_H
#define _STDAFX_H

#ifndef WIN32
#include <bmock/bmock.hpp>
#else
#define WIN32_LEAN_AND_MEAN		// Exclude rarely-used stuff from Windows headers
#define _CRT_SECURE_NO_DEPRECATE 
#define _SCL_SECURE_NO_DEPRECATE
#pragma warning (disable: 4267)
#include <boost/test/auto_unit_test.hpp>
#pragma warning (default: 4267)
//
// If required put other windows header files (e.g. WinSock2.h) here
//
#undef IN
#undef OUT
//#define BMOCK_USE_MOCKS
//#define BMOCK_GENERATE_CODE
#include <bmock/bmock.hpp>
#endif

// TODO: reference additional headers your program requires here
#endif
