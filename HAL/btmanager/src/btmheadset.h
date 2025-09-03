/*****************************************************************************

        Copyright (c) Synamedia Limited 
 
    P R O P R I E T A R Y & C O N F I D E N T I A L
 
    The copyright of this code and related documentation together with
    any other associated intellectual property rights are vested in
    Synamedia Limited and may not be used except in accordance with the terms
    of the licence that you have entered into with Synamedia Limited.
    Use of this material without an express license from Synamedia Limited
    shall be an infringement of copyright and any other intellectual
    property rights that may be incorporated with this material.
****************************************************************************/

#ifndef BTM_HEADSET_SERVICE_H
#define BTM_HEADSET_SERVICE_H

STATUS BTMStartAudioStreaming(const char* address);
STATUS BTMStopAudioStreaming(const char* address);
STATUS BTMStartAudioStreamingForTimerReq(const char* address);
STATUS BTMStartTimerForA2DPSourceConnection(const char* address,const char* if_name,uint32_t req_id);

#endif /*!BTM_HEADSET_SERVICE_H*/
