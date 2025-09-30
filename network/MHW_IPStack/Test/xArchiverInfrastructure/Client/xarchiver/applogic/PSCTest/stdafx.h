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
#include <bmock/bmock.hpp>
#include <bmock/bmock_util.hpp>

#define bool obull
#define class oclass
#define private oprivate
#define new onew

#undef HIWORD
#undef LOWORD
#undef HIBYTE
#undef LOBYTE
#undef FILE_READ_DATA
#undef FILE_WRITE_DATA
#undef DI_MASK
#undef ERROR

#define RECORD_EXTENSIONS
#define XTVSER_CONFIG_PLATFORM_PVR2
#define XTVSER_CONFIG_PROJECT_SKY_PLUS
#define XTVSER_CONFIG_XTV_ROADMAP_5

#include <xtv1_037.h>
#include <xtvser_common.h>
#include <xinfo.h>
#include <ctlg.h>

#undef new
#undef private
#undef class
#undef bool

#include "pscadapter.h"
