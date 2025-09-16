/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Purpose: IMPEXP common definitions

  ===========================================================================
 
\*****************************************************************************/


#ifndef _IMPEXP_COMMON_H_
#define _IMPEXP_COMMON_H_

/*****************************************************************************\
  \Include files
\*****************************************************************************/

/* system include files */

/* project include files */
#include "xdebug_ng.h"
#include "xtvser_common.h"
#include "xtv1_037.h"
#include "xt_t048.h"
#include "xinfo.h"
#include "ctlg.h"
#include "impexp.h"
#ifdef XTVSER_CONFIG_IMPEXP_MONITOR_ON 
#include "x1061_monitor.h"
#endif /*XTVSER_CONFIG_IMPEXP_MONITOR_ON*/

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

/*****************************************************************************/

/* XDEBUG goto Macro prints an error message, which we want to avoid */
#ifdef XERR_GOTO
#error "YA yadler: XERR_GOTO defined now twice! wasn't defined in XDEBUG at the presnt time. check if it's the same definition. if it is remove this one"
#endif
#define XERR_GOTO(expression) if ( ! (expression) ) goto __XDEBUG_EXIT_LABEL
#define XERR_OK_GOTO(stat)	XERR_GOTO((stat) == XSTATUS_OK)

/* XERR_OK_AB doesn't print the stat */
#define XERR_OK_AB_PRINT(stat)	XERR_AB_P(stat, XSTATUS_OK)

typedef enum _E_IMPEXP_MSG_TYPE {
	E_IMPEXP_MSG_TYPE_PP_DONE  = XNOTIFY_TYPE_IMPEXP_RANGE_START,
	E_IMPEXP_MSG_TYPE_PP_ABORTED,
	E_IMPEXP_MSG_TYPE_CONT_STOP,
	E_IMPEXP_MSG_TYPE_MD_STOP,
	E_IMPEXP_MSG_TYPE_PP_ERROR,
#ifdef XTVSER_CONFIG_IMPEXP_MONITOR_ON 	
	E_IMPEXP_MSG_TYPE_MONITOR_DOWNLOAD_PROGRESS,/* Download progress notification from CTM to IMPEXP*/
	E_IMPEXP_MSG_TYPE_MONITOR_DOWNLOAD_STARTED,/* Download started notification from CTM to IMPEXP */
	E_IMPEXP_MSG_TYPE_MONITOR_DOWNLOAD_STOPPED,/* Download stopped notification from CTM to IMPEXP */
	E_IMPEXP_MSG_TYPE_MONITOR_REGISTER,/* register monitor request from playdriver*/
	E_IMPEXP_MSG_TYPE_MONITOR_UNREGISTER,/* Unregister Monitor request from playdriver*/
#endif /*XTVSER_CONFIG_IMPEXP_MONITOR_ON*/		
	E_IMPEXP_MSG_TYPE_LAST
} E_IMPEXP_MSG_TYPE;

PKGFUNC char* IEType2strMsgType(E_IMPEXP_MSG_TYPE type);

#define IMPEXP_MSG_CLASS       XTVSER_MSG_CLASS /* impexp message class */
#define IMPEXP_MSG_PART1	info.l[0]
#define IMPEXP_MSG_PART2	info.l[1]
#define IMPEXP_MSG_HANDLE info.l[0]
#define IMPEXP_MSG_STATUS info.l[1]

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/
PKGFUNC void ImpexpDebug(void);
PKGFUNC XSTATUS IMPEXP_SendMessage (XMSG *msg);

#define MEM2STR_BATCH_SIZE 16
PKGFUNC void MEM2STR_PrintBuffer(XUCHAR* inBuff, int inBuffSize);

#endif /* _IMPEXP_COMMON_H_ */

