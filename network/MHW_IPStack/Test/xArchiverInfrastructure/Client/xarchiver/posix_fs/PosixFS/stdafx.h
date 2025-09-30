// stdafx.h : include file for standard system include files,
// or project specific include files that are used frequently, but
// are changed infrequently
//

#pragma once


#define WIN32_LEAN_AND_MEAN		// Exclude rarely-used stuff from Windows headers
#define _CRT_SECURE_NO_DEPRECATE 
#define _SCL_SECURE_NO_DEPRECATE

#include <string.h>
#include <stdlib.h>

#include "posix_xtvfs.h"
#include "posix_file.h"
#include "posix_errno.h"
#include "posix_file_control.h"
#include "posix_file_table.h"
#include "DFSFile.h"
#include "VFSFile.h"
#include "FileSegment.h"

// TODO: reference additional headers your program requires here
