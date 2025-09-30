/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Purpose:

  ===========================================================================
  VSS file:    $Workfile: xlive_p.h $    $Revision: 11 $
  VSS last change:    $Author: Rnimrod $    $Date: 7/26/04 2:42p $    $Modtime: 7/19/04 12:55p $

\*****************************************************************************/

#ifndef _XLIVE_P_H_
#define _XLIVE_P_H_

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */


/* project include files */


/*****************************************************************************\
  \Definitions
\*****************************************************************************/


/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

/*===========================================================================*/
PUBFUNC XSTATUS Live_Init(void);
/*!<
  \Description: Initilize XLIVE
  \Parameters:
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS Live_Term(void);
/*!<
  \Description:
  \Parameters:
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*===========================================================================*/


/*===========================================================================*/
PUBFUNC XSTATUS Live_Start(
					XLOCATOR *src,
					XLOCATOR *dest,
					XULONG action,
					XULONG strategy,
			        XPRIORITY priority,
					XCONNECTION *live_handle,
					XPROGRAM_ID *pConflict_prog_id
					);
/*!<
  \Description:
  \Parameters:
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS Live_Stop(XCONNECTION   live_handle);
/*!<
  \Description:
  \Parameters:
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS Live_Snatch(XCONNECTION   live_handle);
/*!<
  \Description: Snatch the live tuner from the EPG
  \Parameters:
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS Live_GetLiveTunerInternal(XULONG *TunerNumber);
/*!<
  \Description:
  \Parameters:
  \Returns:
\*===========================================================================*/


/*============================================================================*/
PUBFUNC XSTATUS Live_StopAllLiveConnections(_in_ XSTOP_MODE stop_mode);
/*!<
  \Description: Stops all the live xconnections
  \Parameters:
      \- stop_mode : stopping mode
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*===========================================================================*/



/*===========================================================================*/
PUBFUNC XSTATUS Live_Notify(_in_ E_PSC_EVENT event, _in_ PSC_EVENT_DATA * pEventData);
/*===========================================================================*/



#endif /* #ifndef _XLIVE_P_H_ */
