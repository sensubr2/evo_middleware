/********
*********************************************************************\
  Copyright (C) 2003  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  Description:
  ~~~~~~~~~~~~
  

  =======================================
\*****************************************************************************/
#ifndef _NDS_CDL_DEBUG_H_
#define _NDS_CDL_DEBUG_H_

/* DEBUG Levels */
typedef enum 
{
	CDL_NORM = 0,
	CDL_WARN,
	CDL_ERR
}eDebugLevel;

/* Max string length*/
#define MAX_CDL_TRACE_STR_LEN 200



/* Print debug ouput message 
 * 
 * _in_ level   - one level from enum eDebugLevel
 * _in_ format  - format string like printf (max length - MAX_CDL_TRACE_STR_LEN)
 *
 * return  0 - on Success, other on failure 
 */
int CDL_TRACE(eDebugLevel level,const char *format,...);


#endif /* _NDS_CDL_DEBUG_H_*/

