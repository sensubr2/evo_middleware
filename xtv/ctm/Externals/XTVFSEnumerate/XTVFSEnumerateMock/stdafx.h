
#ifndef _XTVFSENUMERATEMOCK_STDAFX_H_
#define _XTVFSENUMERATEMOCK_STDAFX_H_

#define WIN32
#define _LIB
#define WIN32_LEAN_AND_MEAN		// Exclude rarely-used stuff from Windows headers
#define _CRT_SECURE_NO_DEPRECATE 
#define _SCL_SECURE_NO_DEPRECATE
#pragma warning (disable: 4267)
#include <boost/test/auto_unit_test.hpp>
#pragma warning (default: 4267)
#include <windows.h>
//
// If required put other windows header files (e.g. WinSock2.h) here
//
#undef IN
#undef OUT
#include <bmock/bmock.hpp>
#include <bmock/bmock_util.hpp>


#include "config.h"
//#include "ImpExp.h"
#include "XTVFSEnumerate.hpp"

#endif /* _XTVFSENUMERATEMOCK_STDAFX_H_ */
