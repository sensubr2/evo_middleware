/*****************************************************************************
*  Copyright (c) 1995  : DMV - DigiMedia Vision
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in DigiMedia Vision Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :
*  Task/Module Name    :  VOD Over IP
*  File Name           :  pfm.h
*  Author              :  Felix J
*  Originated          :  26/Oct/2005
*
*  Description         :  Play from Memory header file
*                      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  
*
******************************************************************************/
/* Newly Added  from CORE 3.1 */

#ifndef PFM_H
#define PFM_H

#define PFM_STOPPED     (0x01)
#define PFM_PAUSED      (0x02)
#define PFM_FAST_FWD    (0x04)
#define PFM_REWIND      (0x08)
#define PFM_SETPOSITION (0x10)

#define PFM_END_OF_STREAM   (0x20)
#define PFM_BEGIN_OF_STREAM (0x40)
#define PFM_STREAM_DISCONTINUITY (0x80)
#define PFM_AWAITING_CW_READY (0x100)
#define PFM_HIGH_THRESH_HOLD_REACHED (0x200)
#define PFM_LOW_THRESH_HOLD_REACHED (0x400)
#define PFM_STOP_SEND_TO_DEMUX (0x800)

#define PFM_HIGH_THRESHOLD_REACHED 			(0x20)
#define PFM_LOW_THRESHOLD_REACHED 			(0x30)

#define START_VIDEO_SPEED   (0xFF)

BOOLEAN IsIPStreamingOn(void);
USHORT GetPFMState(void);
void SetPFMState(USHORT state);


#endif /*!PFM_H*/



