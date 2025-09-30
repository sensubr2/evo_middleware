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
#include <winsock2.h>
#undef IN
#undef OUT
#include <bmock/bmock.hpp>
#include <bmock/bmock_util.hpp>
#include <messageprinter.h>
#include <uploadModel.h>
#include <uploadView.h>
#include <messageSM.h>
#include <xarController.h>
#include <downloadController.h>
#include <uploadController.h>
#include <upRequestController.h>
#include <message.h>
#include <mockSerialize.h>
#include <TransferMonitor.h>
#include <pscadapter.h>

#include "ControllerTester.h"
#include "upRequestController.h"
#include "uploadController.h"
#include "downloadController.h"
#include "uploadModel.h"
#include "uploadView.h"
