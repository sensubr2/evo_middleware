/*****************************************************************************\
  Copyright (C) 2004  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Purpose: EPG related bridge functions definitions

  ===========================================================================
  VSS file:    $Workfile: xtv1_037_old.h $    $Revision: 7 $
  VSS last change:    $Author: Rnimrod $    $Date: 7/26/04 2:40p $    $Modtime: 7/26/04 2:31p $

\*****************************************************************************/


#ifndef _EPG_BRIDGE_H_
#define _EPG_BRIDGE_H_


/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */


/* project include files */
#include "xt_t048.h"
#include "xdebug_osd.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/
/*****************************************************************************/

/*#ifndef PRIORITIES_DEFINED
typedef enum E_XPRIORITY_ {
    E_XPRIORITY_NULL=0,
	E_XPRIORITY_RESERVED_1=1,
	E_XPRIORITY_PVOD=2,
    E_XPRIORITY_LIVE=3,
	E_XPRIORITY_LOW=4,
	E_XPRIORITY_MID=5,
	E_XPRIORITY_HIGH=6,

	E_XPRIORITY_LAST
} E_XPRIORITY;*/

#ifndef E_XPRIORITY_IDLE
#define E_XPRIORITY_IDLE	E_XPRIORITY_LIVE
#endif

/*#define PRIORITIES_DEFINED*/

/*#endif *//* PRIORITIES_DEFINED */

#define MSG_ID       info.l[0]
#define MSG_ID_CHAR_1 info.c[0]
#define MSG_ID_CHAR_2 info.c[1]
#define MSG_ID_CHAR_3 info.c[2]
#define MSG_ID_CHAR_4 info.c[3]


#define MSG_RESULT_LONG info.l[1]
#define MSG_RESULT_SHORT_1 info.s[2]
#define MSG_RESULT_SHORT_2 info.s[3]
#define MSG_RESULT_CHAR_1 info.c[4]
#define MSG_RESULT_CHAR_2 info.c[5]
#define MSG_RESULT_CHAR_3 info.c[6]
#define MSG_RESULT_CHAR_4 info.c[7]



/* epg2epg notifications range */
#define E_XNOTIFY_TYPE_SKY_EPG_RANGE_START  0xFF9B
#define E_XNOTIFY_TYPE_SKY_EPG_RANGE_END  0xFFFE

/*action types on finish process with do_commit= XFALSE*/
typedef enum XACTION_ON_FINISH_PROCESS_FALSE_ {

	E_XCATALOG_NO_ACTION,
	E_XCATALOG_ACTION_DELETE,
	E_XCATALOG_ACTION_STOP_REC
#ifdef ENABLE_LP64_SUPPORT
   ,E_XCATALOG_ACTION_64BIT_LAST = 0xFFFFFFFFFFFFFFFFUL
#endif /* ENABLE_LP64_SUPPORT */
}XACTION_ON_FINISH_PROCESS_FALSE;


/*===========================================================================*/
PKGFUNC XSTATUS BRIDGE_GetConnIdFromMWTag ( _in_  XCONN_MW_TAG tag,
										    _out_ XCONNID *pConnId) ;
/*!<
  \Description: Returns the corresponding connection ID to a specific tag.
  \Parameters:
      \- XCONN_MW_TAG : IN xconnection tag
      \- XCONNID*	  : OUT the conn ID corresponding to the tag.
  \Returns:
      XSTATUS_OK             	upon successful completion
      other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
XSTATUS XDEBUG_getEPGDebugLevel(XULONG *debugLevel, XULONG *epg_sub_g_mask);
/*!<
  \Description: get an EPG level mask and sub mask
  \Parameters:
      \- debugLevel 	: IN current mask for EPG level and flags
      \- epg_sub_g_mask	: IN current masg for EPG sub groups
  \Returns:
      XSTATUS_OK             	upon successful completion
      other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS BridgeSetEPGActive (XBOOL epg_active);
/*!<
  \Description: called by EPG upon EPG init\exit
  \Parameters:
  \Returns:
      XSTATUS_OK             	upon successful completion
      other XSTATUS value if error occured
\*===========================================================================*/



#endif /* _EPG_BRIDGE_H_ */
