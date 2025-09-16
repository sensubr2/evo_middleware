/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Purpose:

  ===========================================================================
  VSS file:    $Workfile: xutils_common.h $    $Revision: 6 $
  VSS last change:    $Author: Dkharito $    $Date: 5/20/04 4:52p $    $Modtime: 5/05/04 9:53a $

\*****************************************************************************/


#ifndef _XUTILS_COMMON_H_
#define _XUTILS_COMMON_H_

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */


/* project include files */
#include "xtvser_common.h"


/*****************************************************************************\
  \Definitions
\*****************************************************************************/

#define _XUTILS_MODULE	3

/* XDEBUG group id - for filtering of debug output for this component */
//XDEBUG_DEFINE_GROUP_INFO(XDEBUG_G_XUTL, "XUTILS");
#define _GROUP_ID_ XDEBUG_G_XUTL

/* XDEBUG file ids - for filtering of debug output for specific source files */
typedef enum XUTILS_FILE_ID_ {
	E_XDEBUG_XUTILS_ALARM_FILE_ID = 1,
	E_XDEBUG_XUTILS_CONST_FILE_ID,
	E_XDEBUG_XUTILS_FSM_FILE_ID,
	E_XDEBUG_XUTILS_TDATE_FILE_ID,
	E_XDEBUG_XUTILS_XMALLOC_FILE_ID,

	E_XDEBUG_XUTILS_XSTRING_FILE_ID,
	E_XDEBUG_XUTILS_STATICLIST_FILE_ID,
    E_XDEBUG_XUTILS_BIDIRECT_LIST_FILE_ID,
    E_XDEBUG_XUTILS_CLIENTTRACE_FILE_ID,
	E_XDEBUG_XUTILS_XKEYWORDS_FILE_ID,
	E_XDEBUG_XUTILS_HANDLES_MANAGER_FILE_ID,
	E_XDEBUG_XUTILS_DISK_FILE_ID,
	E_XDEBUG_XUTILS_TYPE_2_STR_FILE_ID,
	E_XDEBUG_XUTILS_XUTILS_FILE_ID,
	E_XDEBUG_XUTILS_PSC_ERRORS_FILE_ID

} XUTILS_FILE_ID;

#define XUTILS_MSG_CLASS       XTVSER_MSG_CLASS /* utils message class */

/* If this enum has changed please correct type2str.c file */
typedef enum E_XUTILS_NOTIFY_INTERNAL_ {


	E_XUTILS_NOTIFY_INTERNAL_START = XNOTIFY_TYPE_XUTILS_RANGE_START,

	/*XUTILS*/
	E_XUTILS_NOTIFY_INTERNAL_XUTILS_MODULE_START = E_XUTILS_NOTIFY_INTERNAL_START,
	E_XUTILS_NOTIFY_INTERNAL_XUTILS_MODULE_END = E_XUTILS_NOTIFY_INTERNAL_START + 39,

	/*XUTILS_DISK*/
	E_XUTILS_NOTIFY_INTERNAL_XUTIL_DISK_MODULE_START = E_XUTILS_NOTIFY_INTERNAL_START + 40,
	E_XUTILS_NOTIFY_INTERNAL_XUTIL_DISK_MODULE_END = E_XUTILS_NOTIFY_INTERNAL_START + 59,

	/*ALARM*/
	E_XUTILS_NOTIFY_INTERNAL_ALARM_MODULE_START = E_XUTILS_NOTIFY_INTERNAL_START + 60,
	E_XUTILS_NOTIFY_INTERNAL_ALARM_MODULE_END = E_XUTILS_NOTIFY_INTERNAL_START + 79,


	E_XUTILS_NOTIFY_INTERNAL_END = XNOTIFY_TYPE_XUTILS_RANGE_START + 256

}XUTILS_NOTIFY_INTERNAL;


#define XTYPE  type


/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/
/*===========================================================================*/
PUBFUNC XSTATUS XUTIL_Lock(void);
/*!<
  \Description:
  \Parameters:
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS XUTIL_UnLock(void);
/*!<
  \Description:
  \Parameters:
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
PKGFUNC XSTATUS XUTIL_HIGH_DevicePowerON(void);
/*!<
  \Description: This function is used to request Power on for this module
  \Parameters:
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
PKGFUNC XSTATUS XUTIL_HIGH_DevicePowerOFF(void);
/*!<
  \Description: This function is used to request Power off for this module
  \Parameters:
  \Returns:
\*===========================================================================*/
#ifdef XTVSER_FEATURE_HDD_EXTENDER
PUBFUNC XSTATUS XUTILS_DeleteGhostFile(XUCHAR *disk_label);
PUBFUNC XSTATUS XUTIL_DISK_StartCleanMsg(XMSG *pMsg);
PUBFUNC XSTATUS XUTIL_DISK_DeleteExternalGhostFile(void);
PUBFUNC XSTATUS XUTIL_DiskStopGhostCleanup(void);
#endif
#endif  /*_XUTILS_COMMON_H_*/
