#ifndef HARMVER_H_
#define HARMVER_H_

/* XTV Harmonizer version */
#include "xtvlite.h" // just for version
#define HARM_VERSION MODULE_VER

/* XTV Harmonizer system */
#ifdef A3_PLATFORM
#define SYSTEM "A3 MULTI-TRANSPORT"
#elif defined(DSS_PLATFORM)
	#if (defined ST5528)
		#define SYSTEM "DSS (132)"
	#else
		#define SYSTEM "DSS (130)"
	#endif
#else
#define SYSTEM "DVB"
#endif

#ifndef WIN32
/* working on target */
/* XTV Harmonizer library */
#if (defined HARM_FS)
#define LIB_NAME		"XHarmonizerFS"
#elif (defined HARM_RASP)
#define LIB_NAME		"XHarmonizerRASP"
#elif (defined HARM_PLAYREC_CLR)
#define LIB_NAME		"XHarmonizerPlayRecClr"
#elif (defined HARM_PLAYREC_SCR)
#define LIB_NAME		"XHarmonizerPlayRecScr"
#else
#error No Harmonizer library type is defined!
#endif

#else
 /* working on host */
#define LIB_NAME	"XHarmonizer : HOST RASP simulation"
#endif

/* XTV Harmonizer compilation date */
#define BUILD_DATE		__DATE__" " __TIME__

/* XTV Harmonizer WHAT.COM version string */
#ifndef HARMONIZER_CONFIG_NO_COMMUNICATION
static const char *HarmWhatString = "@(#)"LIB_NAME" "SYSTEM" "HARM_VERSION" "BUILD_DATE;
#endif
#endif /*#ifndef HARMVER_H_*/


