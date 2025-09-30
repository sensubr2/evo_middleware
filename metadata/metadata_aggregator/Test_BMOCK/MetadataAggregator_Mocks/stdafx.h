// stdafx.h : include file for standard system include files,
// or project specific include files that are used frequently, but
// are changed infrequently
//
#if 0
#pragma once

#include "targetver.h"

#define WIN32_LEAN_AND_MEAN             // Exclude rarely-used stuff from Windows headers
#endif

#pragma once
#define WIN32_LEAN_AND_MEAN //Exclude rarely-used stuff from Windows headers
#define _CRT_SECURE_NO_DEPRECATE
#define _SCL_SECURE_NO_DEPRECATE
//#include <vld.h> Ask Leonid
#pragma warning (push)
#pragma warning (disable: 4267)
#include <boost/test/auto_unit_test.hpp>
#pragma warning (pop)
#define BMOCK_USE_MOCKS
#include <bmock/bmock.hpp>
#include <bmock/bmock_util.hpp>


// TODO: reference additional headers your program requires here
