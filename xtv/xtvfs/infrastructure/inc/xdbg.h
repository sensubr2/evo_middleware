/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.
  
  P R O P R I E T A R Y        C O N F I D E N T I A L
  
  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.
  
  ===========================================================================
  \Purpose: debug output control

  ===========================================================================
  VSS file:    $Workfile: xdbg.h $    $Revision: 1 $
  VSS last change:    $Author: Szak $    $Date: 4/28/03 2:39p $    $Modtime: 2/19/03 1:02p $
  
\*****************************************************************************/


#ifndef _XDBG_H_
#define _XDBG_H_


/*****************************************************************************\
  \Include files
\*****************************************************************************/


/*****************************************************************************\
  \Definitions
\*****************************************************************************/
typedef enum{
	E_LOG_MEMORY,
	E_LOG_FILE,
	E_LOG_SERIALPORT
} LOG_TYPE; 

typedef enum{
	E_LOG_APPEND,
	E_LOG_TRUNCATE
} LOG_ATTRIBUTE ; 

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

/*===========================================================================*/
void XDBG_SetLog(LOG_TYPE logType, char*  logFileName, LOG_ATTRIBUTE attribute);
/*!<
  \Description: Defines, were to put the debug log
  \Parameters: 
      \- logType : 
      \- LogFileName : if LogType==FILE && LogFileName==NULL create automated filename:
						log_0, log_1, ..., log_9
      \- Attribute : 
\*===========================================================================*/

/*===========================================================================*/
void XDBG_LogClose(void);
/*!<
  \Description: Flush RAM buffer to file and close it
\*===========================================================================*/


/*===========================================================================*/
void XDBG_PrintLog(char* LogFileName);
/*!<
  \Description: Shutdown the module
  \Parameters:
      \- LogFileName : 
  \Returns: XSTATUS_OK if ok, other if error
\*===========================================================================*/


#endif  /* _XDBG_H_ */
