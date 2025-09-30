/* ***** COMPILE.H file intended to carry any compiler switches ***** */
/* This file should always be included in each C file */

#ifndef H_COMPILE
#define H_COMPILE

/* prevents Visual C compiler from giving "unknown pragma warning"
which happend when compiling SGS' ST20 include files */

#ifdef _MSC_VER
#ifdef OS20
#pragma warning( disable : 4068 )
#endif
#endif

#ifdef _MSC_VER
#ifdef C_DVERSCRT
#pragma warning( disable : 4090 )
#endif
#endif

#ifndef CDI_IOCTL_DEFINITIONS
#define CDI_IOCTL_DEFINITIONS   "nds/ioctl_magic.h"
#endif

#include "cdi_dbg.h"

#ifdef WINDOWS_SIMULATOR_SUPPORT
#include "cdi_sim.h"
#endif

#define P7401

#endif
