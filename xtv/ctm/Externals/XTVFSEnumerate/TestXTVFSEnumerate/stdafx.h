// stdafx.h : include file for standard system include files,
// or project specific include files that are used frequently, but
// are changed infrequently
//

#ifndef _TESTXTVFSENUMERATE_STDAFX_H_
#define _TESTXTVFSENUMERATE_STDAFX_H_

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
#include <windows.h>
//
// If required put other windows header files (e.g. WinSock2.h) here
//
#undef IN
#undef OUT
#include <bmock/bmock.hpp>
#include <bmock/bmock_util.hpp>

#include "config.h"
#include "ImpExpAdapter.hpp" // (for enum IMPEXP_AssetFileType)
#include "XTVFSEnumerate.hpp"
#include "HTTPFSEnumerate.hpp"

#endif /* _TESTXTVFSENUMERATE_STDAFX_H_ */
