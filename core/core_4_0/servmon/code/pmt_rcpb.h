/*****************************************************************************
*  Copyright (c) 2001  : NDS
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in DigiMedia Vision Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : Xtv
*  Task/Module Name    : SI Enquiry for PMT storage
*  File Name           : pmt_rcpb.h - pmt record and playback header
*  Author              : Chris Power
*  Originated          : 24/8/01
*
*  Description         : This file is the header file for the PMT record and
*                      : playback functionality in the Service Monitor
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.2  $$Author:   CERQUEIA  $$Date:   May 21 2003 09:28:38  $
*
******************************************************************************/
#ifndef __PMT_RCPB_H__
#define __PMT_RCPB_H__

/* how do i decide on this value??? */
#define MAX_NUMBER_OF_ES_PIDS           (50)

#define INSTANCE_VOID_MASK              (0x8000)
#define NONE_X_CONNECTION               (0xFFFF)

/* Multiple stream information */
typedef struct pmt_record_stream_info
{
    ESDESC *es_desc;    /* Driver Stream Info */
    CURRENT_STREAM_INFO *xtv_stream; /* XTV Stream Info */

}PMT_RECORD_STREAM_INFO;


void InitialisePmtPlaybackArray(void);
STATUS LockPmtPlayBuff(XCONNECTION xconnection, UBYTE ** p_pmt);
STATUS UnlockPmtPlayBuff(XCONNECTION xconnection);
void XconnectionCreatedPlaybackPmt(XCONNECTION xconnection);
void XconnectionDestroyedPlaybackPmt(XCONNECTION xconnection);
STATUS ActionNewPlayPmt(void * payload);

STATUS SelectStreamsForRecording(XCONNECTION xconnection);

void ProcessPmtForRecordedDescriptors(XCONNECTION xconnection,
                                             UBYTE *p_partial_pmt,
                                             UBYTE *p_full_pmt,
                                             USHORT full_pmt_size,
                                             PMT_RECORD_STREAM_INFO *rec_stream,
                                             USHORT *bytes_processed_partial_pmt,
                                             UBYTE  service_type);
#endif /* __PMT_RCPB_H__ */

