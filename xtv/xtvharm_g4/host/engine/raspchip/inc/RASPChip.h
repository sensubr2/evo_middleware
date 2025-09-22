/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.
  
  P R O P R I E T A R Y        C O N F I D E N T I A L
  
  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.
  
  ===========================================================================
  \Purpose: 

  ===========================================================================
  VSS file:    $Workfile: RASPChip.h $    $Revision: 1 $
  VSS last change:    $Author: Obental $    $Date: 7/20/05 9:29p $    $Modtime: 2/08/05 11:21a $
*/

#ifndef _RASPCHIP_H_
#define _RASPCHIP_H_
  
/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */
#include <stdio.h>
#include "xtvtypes.h"
#include "xtvlite.h"


/* project include files */

/*****************************************************************************\
  \Definitions
\*****************************************************************************/
#define MAX_SECTION_FILTER  32
#define MAX_NUM_FILTERS     MAX_SECTION_FILTER /* Max number of software 
                                                  filters */
#define CWP_DETECTED        0x20000000


#if (!defined DSS_PLATFORM) && (!defined DVB_PLATFORM) && (!defined A3_PLATFORM)
#error ???_PLATFORM must be defined!!!
#endif


//--------------------------------------------------------------------------

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/
/*===========================================================================*/
XSTATUS RASP_SendPacket2RASP(XCONNECTION connectionHandle, XUCHAR *packet, XL_TRANSPORT_TYPE transport);
/*!<
  \Description: Sends a packet to the RASP simulation to be detected the RASP
                events. This function is used by the Record Driver simulation.
  \Parameters: 
      \- connectionHandle : Xconnection for the recording.
      \- packet : Pointer to the DSS packet payload.
  \Returns: 
\*===========================================================================*/

/*===========================================================================*/
XSTATUS RASP_OpenFile(XCHAR *MPEGFileName, XCHAR *F2PFileName, XCHAR *LowEventsFileName, 
						 FILE **fpin, FILE **fpout, FILE **fpLowEvents);
/*!<
  \Description: Open input and outpuf files 
  \Parameters: 
      \- MPEGFileName : Name of the MPEG input file (full transport stream)
      \- F2PFileName : Name of the F2P file
      \- LowEventsFileName : Name of the RASP event log file
      \- fpin : Pointer to the MPEG input file
      \- fpout : Pointer to the F2P file
      \- fpLowEvents : Pointer to the RASP event log file
  \Returns: \- X_OK
            \- X_ERROR failed opening a file.

\*===========================================================================*/

/*===========================================================================*/
XSTATUS RASP_CloseFiles(FILE **fpin, FILE **fpout, FILE **fpLowEvents);
/*!<
  \Description: Close all the input and output files.
  \Parameters: 
      \- fpin : Pointer to the MPEG input file
      \- fpout : Pointer to the F2P file
      \- fpLowEvents : Pointer to the RASP event log file
  \Returns: \- X_OK
            \- X_ERROR failed closing a file.
\*===========================================================================*/

XSTATUS RASP_createRaspldiStartSemaphore(void);

XSTATUS RASP_requestRaspldiStartSemaphore(void);
   
XSTATUS RASP_releaseRaspldiStartSemaphore(void);

#endif /* _DSSRASPCHIP_H_ */

