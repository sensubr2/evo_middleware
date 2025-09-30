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
//#include <windows.h>
//#undef FAR
//#define FAR 
//#undef PASCAL
//#define PASCAL
//#define WINSOCK_API_LINKAGE
//#include <winsock2.h>

#include <winsock2.h>
#undef IN
#undef OUT
#include <bmock/bmock.hpp>
#include <bmock/bmock_util.hpp>

//#define bool obull
//#define class oclass
//#define private oprivate
//#define new onew
//
//#define RECORD_EXTENSIONS
//#define XTVSER_CONFIG_PLATFORM_PVR2
//#define XTVSER_CONFIG_PROJECT_SKY_PLUS
//#define XTVSER_CONFIG_XTV_ROADMAP_3
//#include <xtvfsapi.h>
//
//#undef ERROR
//#include <tftp.h>
//
//#undef new
//#undef private
//#undef class
//#undef bool

#include <posix_xtvfs.h>
#include <tftp_hpa.h>

#include "TFTPAdapter.h"
#include <messaging.h>
#include <MockSerialize.h>
#include <messageprinter.h>
