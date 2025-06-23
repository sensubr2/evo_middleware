/******************************************************************************
*           Copyright (c) 2012       : NDS - News Digital Systems             *
*                                                                             *
*            P R O P R I E T A R Y       C O N F I D E N T I A L              *
*******************************************************************************
* The copyright of this document is vested in News Digital Systems Ltd.       *
* without whose prior written permission its contents must not be published,  *
* adapted or reproduced in any form or disclosed or issued to any third party.*
*******************************************************************************
*                                                                             *
*  Project Name        :  AppEngine                                           *
*  Task/Module Name    :  Stream stub Module                                  *
*  File Name           :  selector_api_stub.h                                 *
*  Author              :  Akash R                                             *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  Stream State stub Header File                       *
*                      :                                                      *
*                                                                             *
*******************************************************************************
*                                                                             *
*  Last Modification  (Ref. PVCS for Modification History)                    *
*  -------------------------------------------------------                    *
*  $Revision:   1.00  $$Author:   akashr   $$Date:  June 14 2013 11:29:00   $ *
*                                                                             *
******************************************************************************/

#ifndef _STREAM_SERVER_H_
#define _STREAM_SERVER_H_

/*******************************************************************************
 *  Function    : ENGAPIStreamGetComponentEsInfo_Stub
 *  Description : server stub for ENGAPIStreamGetComponentEsInfo
 *
 *  Parameters  :
 *  Returns     : void.
 ******************************************************************************/
SYSTEM_STATUS ENGAPIStreamGetComponentEsInfo_Stub( uint32_t msg_id, uint8_t *pl,
                                                   uint32_t pl_sz, IPCUtil_Message *msg);

/******************************************************************************
Function    :   ENGAPIStreamGetActiveAudioTrack_Stub

Description :   Stub

Parameters  :

Returns     :  SYSTEM_STATUS_OK on success, Other IPCUTIL_STATUS value if an error occurred
*******************************************************************************/
SYSTEM_STATUS ENGAPIStreamGetActiveAudioTrack_Stub(uint32_t msg_id,
                                             uint8_t *pl,
                                             uint32_t pl_sz,
                                             IPCUtil_Message *msg);


/******************************************************************************
Function    :   ENGAPIStreamSetActiveAudioTrack_Stub

Description :   Stub

Parameters  :

Returns     :  SYSTEM_STATUS_OK on success, Other IPCUTIL_STATUS value if an error occurred
*******************************************************************************/
SYSTEM_STATUS ENGAPIStreamSetActiveAudioTrack_Stub(uint32_t msg_id,
                                             uint8_t *pl,
                                             uint32_t pl_sz,
                                             IPCUtil_Message *msg);


/******************************************************************************
Function    :   ENGAPIStreamGetAudioTrackDesc_Stub

Description :   Stub

Parameters  :

Returns     :  SYSTEM_STATUS_OK on success, Other IPCUTIL_STATUS value if an error occurred
*******************************************************************************/
SYSTEM_STATUS ENGAPIStreamGetAudioTrackDesc_Stub(uint32_t msg_id,
                                             uint8_t *pl,
                                             uint32_t pl_sz,
                                             IPCUtil_Message *msg);


/******************************************************************************
Function    :   ENGAPIStreamGetAudioTrackCount_Stub

Description :   Stub

Parameters  :

Returns     :  SYSTEM_STATUS_OK on success, Other IPCUTIL_STATUS value if an error occurred
*******************************************************************************/
SYSTEM_STATUS ENGAPIStreamGetAudioTrackCount_Stub(uint32_t msg_id,
                                             uint8_t *pl,
                                             uint32_t pl_sz,
                                             IPCUtil_Message *msg);

#ifdef FEATURE_ALL_SUBTITLING_SERVICES
/******************************************************************************
Function    :   ENGAPIStreamGetSubtitleTrackCount_Stub

Description :   Stub

Parameters  :

Returns     :  SYSTEM_STATUS_OK on success, Other IPCUTIL_STATUS value if an error occurred
*******************************************************************************/

SYSTEM_STATUS ENGAPIStreamGetSubtitleTrackCount_Stub(uint32_t msg_id,
                                                uint8_t *pl,
                                                uint32_t pl_sz,
                                                IPCUtil_Message *msg);

/******************************************************************************
Function    :   ENGAPIStreamGetActiveSubtitleTrack_Stub

Description :   Stub

Parameters  :

Returns     :  SYSTEM_STATUS_OK on success, Other IPCUTIL_STATUS value if an error occurred
*******************************************************************************/

SYSTEM_STATUS ENGAPIStreamGetActiveSubtitleTrack_Stub(uint32_t msg_id,
                                                 uint8_t *pl,
                                                 uint32_t pl_sz,
                                                 IPCUtil_Message *msg);


/******************************************************************************
Function    :   ENGAPIStreamSetActiveSubtitleTrack_Stub

Description :   Stub

Parameters  :

Returns     :  SYSTEM_STATUS_OK on success, Other IPCUTIL_STATUS value if an error occurred
*******************************************************************************/
SYSTEM_STATUS ENGAPIStreamSetActiveSubtitleTrack_Stub(uint32_t msg_id,
                                                 uint8_t *pl,
                                                 uint32_t pl_sz,
                                                 IPCUtil_Message *msg);

/******************************************************************************
Function    :   ENGAPIStreamGetSubtitleTrackProperties_Stub

Description :   Stub

Parameters  :

Returns     :  SYSTEM_STATUS_OK on success, Other IPCUTIL_STATUS value if an error occurred
*******************************************************************************/
SYSTEM_STATUS ENGAPIStreamGetSubtitleTrackProperties_Stub(uint32_t msg_id,
                                                     uint8_t *pl,
                                                     uint32_t pl_sz,
                                                     IPCUtil_Message *msg);
#endif  /* FEATURE_ALL_SUBTITLING_SERVICES */

/******************************************************************************
Function    :   ENGAPIStreamGetVideoParameter_Stub

Description :   Stub

Parameters  :

Returns     :  SYSTEM_STATUS_OK on success, Other IPCUTIL_STATUS value if an error occurred
*******************************************************************************/
SYSTEM_STATUS ENGAPIStreamGetVideoParameter_Stub(uint32_t msg_id,
                                                 uint8_t *pl,
                                                 uint32_t pl_sz,
                                                 IPCUtil_Message *msg);

/******************************************************************************
Function    :   ENGAPIStreamEnableAVDecoding_Stub

Description :   Stub

Parameters  :

Returns     :  SYSTEM_STATUS_OK on success, Other IPCUTIL_STATUS value if an error occurred
*******************************************************************************/
SYSTEM_STATUS ENGAPIStreamEnableAVDecoding_Stub(uint32_t msg_id,
                                                 uint8_t *pl,
                                                 uint32_t pl_sz,
                                                 IPCUtil_Message *msg);

/******************************************************************************
Function    :   ENGAPIStreamStartAVDecoding_Stub

Description :   Stub

Parameters  :

Returns     :  SYSTEM_STATUS_OK on success, Other IPCUTIL_STATUS value if an error occurred
*******************************************************************************/
SYSTEM_STATUS ENGAPIStreamStartAVDecoding_Stub(uint32_t msg_id,
                                                 uint8_t *pl,
                                                 uint32_t pl_sz,
                                                 IPCUtil_Message *msg);

/******************************************************************************
Function    :   ENGAPIStreamStopAVDecoding_Stub

Description :   Stub

Parameters  :

Returns     :  SYSTEM_STATUS_OK on success, Other IPCUTIL_STATUS value if an error occurred
*******************************************************************************/
SYSTEM_STATUS ENGAPIStreamStopAVDecoding_Stub(uint32_t msg_id,
                                                 uint8_t *pl,
                                                 uint32_t pl_sz,
                                                 IPCUtil_Message *msg);

/******************************************************************************
Function    :   ENGAPIStreamSelectOverrideLanguage_Stub

Description :   Get selected audio/subtitle language by type of index

Parameters  :

Returns     :  SYSTEM_STATUS_OK on success, Other IPCUTIL_STATUS value if an error occurred
*******************************************************************************/
SYSTEM_STATUS ENGAPIStreamSelectOverrideLanguage_Stub(uint32_t msg_id,
                                             uint8_t *pl,
                                             uint32_t pl_sz,
                                             IPCUtil_Message *msg);

/******************************************************************************
 * Function    :   ENGAPITriggerStreamRefresh_Stub
 *
 * Description :   Trigger a Flush in Mediastreamer and CDI of a particular stream type
 *
 * Parameters  :
 *
 * Returns     :  SYSTEM_STATUS_OK on success, Other IPCUTIL_STATUS value if an error occurred
 ********************************************************************************/
SYSTEM_STATUS ENGAPITriggerStreamRefresh_Stub(uint32_t msg_id,
                                             uint8_t *pl,
                                             uint32_t pl_sz,
                                             IPCUtil_Message *msg);

/******************************************************************************
 * Function    :   ENGAPIUpdateAudioEncodingFormat_Stub
 *
 * Description :   Change the Audio Encoding format for NONTS/FrameInjection
 *
 * Parameters  :
 *
 * Returns     :  SYSTEM_STATUS_OK on success, Other IPCUTIL_STATUS value if an error occurred
 ********************************************************************************/
SYSTEM_STATUS ENGAPIUpdateAudioEncodingFormat_Stub(uint32_t msg_id,
                                             uint8_t *pl,
                                             uint32_t pl_sz,
                                             IPCUtil_Message *msg);

#endif /* _STREAM_SERVER_H_ */

