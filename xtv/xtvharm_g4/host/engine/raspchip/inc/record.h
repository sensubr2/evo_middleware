/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.
  
  P R O P R I E T A R Y        C O N F I D E N T I A L
  
  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.
  
  ===========================================================================
  \Purpose: 

  ===========================================================================
  VSS file:    $Workfile: record.h $    $Revision: 1 $
  VSS last change:    $Author: Obental $    $Date: 7/20/05 9:29p $    $Modtime: 2/08/05 11:21a $
  
\*****************************************************************************/


#ifndef _RECORD_H_
#define _RECORD_H_
/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */


/* project include files */


/*****************************************************************************\
  \Definitions
\*****************************************************************************/
#define INVALID_PID_INDEX				MAX_SECTION_FILTER +1

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/
/*===========================================================================*/
XSTATUS REC_GetClockRate(XULONG *ClockRate);
/*!<
  \Description: Gets the internal clock rate
  \Parameters: 
      \- ClockRate : Pointer to the clock rate value
  \Returns: X_OK or X_ERROR
\*===========================================================================*/

/*===========================================================================*/
XSTATUS REC_GetPacketCounter(XULONG *packetCounter);
/*!<
  \Description: Get the current recorded packet counter value.
  \Parameters: 
      \- packetCounter : pointer to packet counter _out_
  \Returns: X_OK or X_ERROR
\*===========================================================================*/

/*===========================================================================*/
XSTATUS REC_SetPacketCounter(XULONG packetCounter);
/*!<
  \Description: Set the value of the recorded packet number. It should be used
                when skipping to a specific packet counter in the recorded 
                stream.
  \Parameters: 
      \- packetCounter : recorded packet counter value. _in_
  \Returns: X_OK or X_ERROR
\*===========================================================================*/

/*===========================================================================*/
XSTATUS REC_IncrementPacketCounter(void);
/*!<
  \Description: Increments the recorded packet number by one.
  \Parameters: 
      \- void : N/A
  \Returns: X_OK or X_ERROR
\*===========================================================================*/

/*===========================================================================*/
XSTATUS REC_GetTimer(XULONG *Timer);
/*!<
  \Description: Gets the current record driver timer
  \Parameters: 
      \- Timer : Pointer to timer _out_
  \Returns: X_OK or X_ERROR
\*===========================================================================*/

/*===========================================================================*/
XSTATUS REC_SetTimer(XULONG Timer);
/*!<
  \Description: Set a specific value to the record driver timer.
  \Parameters: 
      \- Timer : Value of the Timer to be set _in_
  \Returns: X_OK or X_ERROR
\*===========================================================================*/

/*===========================================================================*/
XSTATUS REC_IncrementTimer(void);
/*!<
  \Description: Increments the record driver timer by the time that takes to a 
                DSS packet to be received by the 'STB'. The time required for 
                a packet to be recieved depends on the general bit rate 
                of the input stream (see the define value).
  \Parameters: 
      \- void : N/A
  \Returns: X_OK or X_ERROR
\*===========================================================================*/

/*===========================================================================*/
XSTATUS REC_InitTimer(XL_TRANSPORT_TYPE transport);
/*!<
  \Description: Init the Record driver timer.
  \Parameters: 
      \- void : N/A
  \Returns: X_OK or X_ERROR
\*===========================================================================*/

/*===========================================================================*/
XSTATUS REC_GetPID(XUCHAR *packet, XUSHORT *pid, XL_TRANSPORT_TYPE transport);
/*!<
  \Description: Gets the SCID value of a DSS packet
  \Parameters: 
      \- packet : pointer to the packet _in_
      \- scid : Packet SCID _out_
  \Returns: X_OK or X_ERROR
\*===========================================================================*/

/*===========================================================================*/
XSTATUS REC_Init(void);
/*!<
  \Description: Init the Record driver 
  \Parameters: 
      \- void : N/A
  \Returns: X_OK or X_ERROR
\*===========================================================================*/


/*===========================================================================*/
XSTATUS REC_GetPIDByIndex(int idx, XUSHORT *pid);
/*!<
  \Description: get the scid value for the filter in index i 
  \Parameters: 
      \- idx	: the index of the filter to get.
	  \- scid	: the scid returned.
  \Returns: X_OK or X_ERROR
\*===========================================================================*/
#endif /* _RECORD_H_ */

