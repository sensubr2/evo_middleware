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
#include "xdebug_ng.h"
#include "xtvser_common.h"


/*****************************************************************************\
  \Definitions
\*****************************************************************************/

#define _XUTILS_MODULE	3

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
const XDATA* XDATA_MakeConst (_in_ XDATA* pXdata_param);

const XCDATA* XCDATA_MakeConst (_in_ XCDATA* pXcdata_param);
/*!<
  \Description: 
  \Parameters: 
  \Returns: 
*/
/*===========================================================================*/

/*===========================================================================*/

const XLOCATOR* XLOCATOR_MakeConst (_in_ XLOCATOR* pXlocator_param);

/*===========================================================================*/
/*!<
  \Description: 
  \Parameters: 
  \Returns: 
*/
/*===========================================================================*/

const XLOCATOR_EVENT* XLOCATOR_EVENT_MakeConst (_in_ XLOCATOR_EVENT* pXlocator_param);
/*===========================================================================*/
/*!<
  \Description: 
  \Parameters: 
  \Returns: 
*/
/*===========================================================================*/

const char* XCHAR_MakeConst (_in_ XCHAR* pXchar_param);
/*!<
  \Description: 
  \Parameters: 
  \Returns: 
*/
/*===========================================================================*/

/*===========================================================================*/

int XmallocInit(void);

/*!<
  \Description: 
  \Parameters: 
  \Returns: 
*/
/*===========================================================================*/




#endif  /*_XUTILS_COMMON_H_*/
