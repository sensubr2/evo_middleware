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

#include <winsock2.h>
#undef IN
#undef OUT

#define BMOCK_CONSOLE_MODE
#include <bmock/bmock.hpp>
#include <boost/program_options.hpp>

extern void set_options(int argc, char * argv[]);

// TODO: reference additional headers your program requires here
#include <xarRunner.h>
#undef ERROR
#include <xtvfsapi.h>
#include <tftp.h>
#include <XTVFSAdapter.h>
#include <TFTPAdapter.h>
#include <PSCAdapter.h>
#include <xar_porting.h>