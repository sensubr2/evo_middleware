/*****************************************************************************\
  Copyright (C) 2007  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published, adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Purpose: Programming Utilities

  ===========================================================================
  \File       : pvr_utils.h
  \Created    : June 7, 2007
  \Author     : M.Pfeffer
  ===========================================================================
  \*****************************************************************************/
#ifndef PVR_UTILS_H
#define PVR_UTILS_H

#ifdef ENABLE_LP64_SUPPORT
#include <stdint.h>
#endif

/*-----------------------------------------------------------------------------------*/

/* Compile-time assert macro. */
/* Use this macro to check required compile-time "invariants". */

/* If the (expr) is not logically true at compile time, a compile time error will occur. */
/* If true at compile time, a compile-time warning may be produced for an unused typedef. */

/* Example use:
		 #define MAX_VALUE     10
		 #define MY_ARRAY_SIZE 11
		 STATIC_ASSERT(MY_ARRAY_SIZE <= MAX_VALUE, array_too_big);   -- Causes a compile time error
 */

#define STATIC_ASSERT(expr, unique_assert_name) typedef int unique_assert_name[(expr)];

/*-----------------------------------------------------------------------------------*/

/* Bitmask generator */

/* Portability requirement: "XULONG" is at least 32 bits */

/* Ensure that XULONG is large enough to hold 32 bits.			*/
/* Assert's assumption: at least 8-bit char.					*/
/* GLOBAL_ASSERT(sizeof(XULONG) >= 4)							*/

/* Maximum allowed bitcount: 32. Larger value truncated to 32.  */
/* The complexity of this macro is to prevent:
 * a) compiler warnings (when bitcount==32); and
 * b) unexpected results if some compiler does 1-fill
      on the high bit of the shifted value.
 */
#define bitmask(bitcount) ( ( (bitcount) < 32) ? \
							( (XULONG)0x7FFFFFFF >> (31-((bitcount%32))) ) : \
							( (XULONG)0xFFFFFFFF					   ) )

/*-----------------------------------------------------------------------------------*/

/* Unused Functions Warning Removal Utility. */
/* Usage:
		In the Global variable section of the file containing the function(s) write:

			DEFINE_UNUSED_FUNCTION_VARIABLE_NAME;  -- Don't forget the semicolon;

		In each function which is unused, put the following as an executable line of the function:
			REMOVE_UNUSED_FUNCTION_WARNING(<yourfunctionname>);  -- Don't forget the semicolon;
*/

#define UNUSED_FUNCTION_VARIABLE_NAME			__unused_function_warning_removal
#define DEFINE_UNUSED_FUNCTION_VARIABLE_NAME	static char *UNUSED_FUNCTION_VARIABLE_NAME = 0

/* assign the global, using the global itself in the expression to prevent a warning of "global variable unused." */
#ifdef ENABLE_LP64_SUPPORT
#define REMOVE_UNUSED_FUNCTION_WARNING(fname)	UNUSED_FUNCTION_VARIABLE_NAME = (char *)(fname) + (intptr_t) UNUSED_FUNCTION_VARIABLE_NAME
#else
#define REMOVE_UNUSED_FUNCTION_WARNING(fname)	UNUSED_FUNCTION_VARIABLE_NAME = (char *)(fname) + (int) UNUSED_FUNCTION_VARIABLE_NAME
#endif
/*-----------------------------------------------------------------------------------*/

/* Function Exit Macros */
/* Usage:
		In a function, define a single exit point (near the end of the function). Typically put resource
		cleanup after this point:

			XPVR_EXIT_POINT;

		Any where in the function put the following executable line to test an assertion and jump
		to the exit point if the assertion fails:

			XPVR_GO(#assertion);

		If the assertion evaluates to 0, flow will resume at the XPVR_EXIT_POINT. Otherwise, flow
		will continue normally.

		Alternatively, one may use the following which sets the variable "stat" and checks it for
		value "X_OK":
			XPVR_STAT_GO(#expression);

		If the value is not X_OK, flow will resume at the XPVR_EXIT_POINT. Otherwise
		flow will continue normally, with "stat" set to the result of the expression.

		If an alternate return value from a function should be interpreted as "X_OK", then use
			XPVR_STAT_OK_ALTERNATE, and flow will continue normally, with stat set to X_OK
			when the alternate value occurs. Here's an example:

				    Ignore RB_ERR_NOT_FOUND --
					XPVR_STAT_OK_ALTERNATE(RB_FindByXconn(xconn, &rbHandle), RB_ERR_NOT_FOUND);

		To update "stat" to another value, use XPVR_STAT_UPDATE. The value will be taken for
		"stat" only if "stat" is currently X_OK:
			XPVR_STAT_UPDATE(X_ERROR);   -- Update stat if no error so far.

		Finally, XPVR_STAT_VERIFY will check an expression. If the expression evaluates to true (nonzero),
		flow continues normally. If not, "stat" will be set the the given stat_value, and flow will continue
		at the exit point:
			XPVR_STAT_VERIFY(a>b, X_ERROR);

		NOTE: Semicolons are needed after the macros.

*/
#define XPVR_EXIT_POINT __XPVR_EXIT_POINT_LABEL:

#define XPVR_STAT_OK_ALTERNATE(__expression, __alternate) do { \
				stat = (__expression); \
				stat = (stat == (__alternate)) ? X_OK : stat; \
				XPVR_GO(stat == X_OK); \
		} while(0)

#define XPVR_STAT_GO(_expression) do { stat = (_expression); if (stat != X_OK) goto __XPVR_EXIT_POINT_LABEL; } while(0)
#define XPVR_STAT_VERIFY(_expression, _stat_val) do { if (!(_expression)) { stat = (_stat_val); goto __XPVR_EXIT_POINT_LABEL; } } while(0)
#define XPVR_STAT_UPDATE(_stat_val) do { if (stat == X_OK) { stat = (_stat_val); } } while(0)
#define XPVR_GO(_assertion) do { if (!(_assertion)) goto __XPVR_EXIT_POINT_LABEL; } while(0)
#endif
