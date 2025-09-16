/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Purpose: The panel record include file

  ===========================================================================
  VSS file:    $Workfile: PvP_rec.h $    $Revision: 2 $
  VSS last change:    $Author: Ymirsky $    $Date: 6/29/04 5:48p $    $Modtime: 6/24/04 2:52p $

\*****************************************************************************/


#ifndef _PVP_REC_H_
#define _PVP_REC_H_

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
PUBFUNC void PANEL_StoreStartRecordDataInterruption
									   (_in_  META_CONTEXT           contextHandle,
                                        _in_  XCONNECTION            meta_xcon,
                                        _out_ char                  *pDataBuffer,
                                        _in_  unsigned int           bufferLength,
                                        _out_ unsigned int          *pDataLength);
/*!<
  \Description: Called by the metadata to inform of record begin (or append after gap)
                Called on Metadata variable for gaps (PSC_APP_ID)
  \Parameters:
      \- contextHandle : The metadata context
      \- meta_xcon :     The MW xconnection (NOTE: This is not the reguler 48 XCONNECTION)
      \- pDataBuffer :   The Data Buffer to fill
      \- bufferLength :  The Maximum length of the data buffer
      \- pDataLength :   The actuall length filled
  \Returns: None
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC void PANEL_StoreStartRecordDataEvent
									   (_in_  META_CONTEXT           contextHandle,
                                        _in_  XCONNECTION            meta_xcon,
                                        _out_ char                  *pDataBuffer,
                                        _in_  unsigned int           bufferLength,
                                        _out_ unsigned int          *pDataLength);
/*!<
  \Description: Called by the metadata to inform of record begin (or append after gap)
                Called on Metadata variable for event changes (PSC_REVIEW_BUFFER_ID)
  \Parameters:
      \- contextHandle : The metadata context
      \- meta_xcon :     The MW xconnection (NOTE: This is not the reguler 48 XCONNECTION)
      \- pDataBuffer :   The Data Buffer to fill
      \- bufferLength :  The Maximum length of the data buffer
      \- pDataLength :   The actuall length filled
  \Returns: None
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC void PANEL_CheckMdiFilesState (_in_ unsigned short con_entry);
/*!<
  \Description: Called by FSM when a reset is requested because of Remux overflow
  \Parameters:
      \- con_entry : The internal Panel entry index
  \Returns: None
\*===========================================================================*/

PUBFUNC void PANEL_HandleInternalMdiClosedFile(_in_ XMSG * pMsg,
											   _in_ unsigned short con_entry);
/*!<
  \Description: Handles the internal panel msg mdi files closed
  \Parameters:
      \- pMsg : The panel internal msg
  \Returns: None
\*===========================================================================*/


PUBFUNC XSTATUS PANEL_RecOnActive(_in_ XUSHORT con_entry);
/*!<
  \Description: the post the parental rating
  \Parameters:
      \- con_entry : Record xconnection
   \Returns: X_OK
\*---------------------------------------------------------------------------*/

PUBFUNC XSTATUS PANEL_RecordAllowRelease(_in_  XCONNECTION    xcon);
/*!<
  \Description: Allows the release of record to avoid the sharing of this panel entry
                with some other connection
  \Parameters:
      \- xcon : Record xconnection
   \Returns: X_OK
\*---------------------------------------------------------------------------*/


#endif /* _PVP_REC_H_ */
