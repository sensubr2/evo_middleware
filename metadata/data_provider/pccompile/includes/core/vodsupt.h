/*****************************************************************************
*  Copyright (c) 1996-1999  : NDS Ltd.
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  VOD over IP
*  Task/Module Name    :  VODSUPT
*  File Name           :  vodsupt.h
*  Author              :  Felix J
*  Originated          :  May 05, 2006
*
*  Description         :  Contains APIs exposed by the VODSUPT module in CORE.
*                               
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  
*  $Revision:   1.0  $$Author:   aravindan  $$Date:   Feb 02 2007 21:09:12  $ 
*
******************************************************************************/
#ifndef VODSUPT_H_INCLUDED
#define VODSUPT_H_INCLUDED

typedef enum stream_state 
{
    ERROR_IN_STREAM,
	STOPPED,			/* Stopped */ 
	PLAYING,			/* Content being played. */
	PAUSED,             /* Paused */
	FAST_FORWARD,       /* Fast-Forward stream being played */
	FAST_BACKWARD,       /* Fast-Backward stream being played */
	BEGIN_OF_STREAM,
	END_OF_STREAM
} STREAM_STATE;

typedef enum vod_error
{
    VOD_NO_ERROR = 0x0,
    
    /* General errors */
    VOD_MEMORY_ERROR,    
    VOD_SOCKET_ERROR,
    
    /* Encryption error */
    VOD_CRYPTO_DISABLED       = 0x10,    
    VOD_CRYPTO_KEY_ERROR,    
    
    /* Server reponce error */
    VOD_SRV_RECONNECT         = 0x100,
    VOD_SRV_FIND_RETRIES_ERROR,   
    
    VOD_SRV_RESP_UNKNOWN       = 0x1000,
    VOD_SRV_RESP_TIMEOUT,
    VOD_SRV_REP_ERROR,
    VOD_SRV_HEADER_ERROR,   
    
    VOD_RTP_HEADER_ERROR,    
    VOD_DATA_RECV_TIMEOUT,
    
    /* Other errors */
    VOD_INTERN_ERROR          = 0x10000,
    VOD_PLAY_OVER_ERROR,

    /* Flag of critical error */
    VOD_CRITICAL_ERROR        = 0x8000000 
    
} VOD_ERROR;

STATUS VODInitialize(void);

STATUS VODClientCreate(void *data, ULONG *client_handle); 

STATUS VODSetPlayList(ULONG client_handle, UBYTE *plst_buffer, ULONG plst_len);

STATUS VODSetContentURL(ULONG client_handle, BYTE *url_string, UBYTE priority);

STATUS VODSetDataBuffer(ULONG client_handle, UBYTE *data_buffer, LONG size);

LONG VODGetBufferDataSize(ULONG client_handle);

LONG VODReadData(ULONG client_handle, UBYTE *buffer, ULONG size);

BOOLEAN VODIsEndOfPlayList(ULONG client_handle);

STREAM_STATE VODGetState(ULONG client_handle);

VOD_ERROR VODGetLastError(ULONG client_handle);

STATUS VODGetScale(ULONG client_handle, LONG *scale);

STATUS VODGetDuration(ULONG client_handle, ULONG *duration);

STATUS VODGetPlayPosition(ULONG client_handle, 
                           ULONG *position,
                           ULONG pts_32,
                           BOOLEAN by_pts);
                           
STATUS VODStartPlay(ULONG client_handle, UBYTE entry_num, ULONG start_position, ULONG end_position, UBYTE scale);

BOOLEAN VODIsDisContinuity(ULONG client_handle);

STATUS VODResetDiscontinuity(ULONG client_handle);

STATUS VODPause(ULONG client_handle);

STATUS VODContinue(ULONG client_handle, ULONG pts_32);

STATUS VODFastForward(ULONG client_handle, LONG scale, ULONG pts_32);

STATUS VODFastBackward(ULONG client_handle, LONG scale, ULONG pts_32);

STATUS VODSeek(ULONG client_handle, ULONG position);

STATUS VODStopPlay(ULONG client_handle);

STATUS VODClose(ULONG client_handle);

#endif /* VODSUPT_H_INCLUDED */

