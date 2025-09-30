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


/*****************************************************************************\
  \Definitions
\*****************************************************************************/
/*****************************************************************************/
/* event priority values */

#ifndef PRIORITIES_DEFINED
typedef enum E_XPRIORITY_ {
    E_XPRIORITY_NULL=0,
	E_XPRIORITY_RESERVED_1=1,
	E_XPRIORITY_RESERVED_2=2,
    E_XPRIORITY_LIVE=3,
	E_XPRIORITY_LOW=4,	/*For APP usage*/
	E_XPRIORITY_MID=5,	/*For APP usage*/
	E_XPRIORITY_HIGH=6,	/*For APP usage*/

	E_XPRIORITY_LAST	 /* dummy - last enum value */
} E_XPRIORITY;

#define E_XPRIORITY_IDLE	E_XPRIORITY_LIVE
#endif /* PRIORITIES_DEFINED */

#define MSG_ID       info.l[0]
#define MSG_RESULT_LONG info.l[1]
#define MSG_RESULT_SHORT_1 info.s[2]
#define MSG_RESULT_SHORT_2 info.s[3]

PUBFUNC XSTATUS PSC_NotifyExtraSchedule(XBOOL is_available);


#endif /* _EPG_BRIDGE_H_ */
