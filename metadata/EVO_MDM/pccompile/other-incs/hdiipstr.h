/*****************************************************************************
*  Copyright (c) 2001  : NDS Limited
*
*  P R O P R I E T A R Y	&	 C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name 	   : HDI TEST TOOL 4
*  Task/Module Name    	   : HDI/CORE
*  File Name		   : hdiipstr.h
*  Author		   : Yong-Hae Lee
*  Originated		   : 
*
*  Description		   : Data Type & HDI Functions for IP streaming
*			   :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.0  $$Author:   sundlee  $$Date:   Aug 16 2006 12:47:38  $
*
******************************************************************************/

#ifndef _HDIIPSTR_H_
#define _HDIIPSTR_H_

#include "hdidemux.h"

extern HDI_STATUS CORESetMemoryFrontEndsXt(UBYTE num_devices);
extern HDI_STATUS HDIGetAudioDecoderBufferSizeXt(DEVICE_NO decoder, ULONG *size);
extern HDI_STATUS HDIGetVideoDecoderBufferSizeXt(DEVICE_NO decoder, ULONG *size);
extern HDI_STATUS HDISetAudioDecoderThresholdXt(DEVICE_NO decoder, ULONG high_threshold, ULONG low_threshold);
extern HDI_STATUS COREAudioLowThresholdReachedXt(DEVICE_NO decoder);
extern HDI_STATUS COREAudioHighThresholdReachedXt(DEVICE_NO decoder);
extern HDI_STATUS HDISetVideoDecoderThresholdXt(DEVICE_NO decoder, ULONG high_threshold, ULONG low_threshold);
extern HDI_STATUS COREVideoLowThresholdReachedXt(DEVICE_NO decoder);
extern HDI_STATUS COREVideoHighThresholdReachedXt(DEVICE_NO decoder);
extern HDI_STATUS HDIGetDemuxInputBufferSizeXt(DEVICE_NO demux, ULONG *size);
extern HDI_STATUS HDISetDemuxInputThresholdXt(DEVICE_NO demux, ULONG high_threshold, ULONG low_threshold);
extern HDI_STATUS COREDemuxLowThresholdReachedXt(DEVICE_NO demux);
extern HDI_STATUS COREDemuxHighThresholdReachedXt(DEVICE_NO demux);
extern HDI_STATUS HDIFlushDemuxInputBufferXt(DEVICE_NO demux);
extern HDI_STATUS HDISendDataToDemuxXt(DEVICE_NO demux, UBYTE *data_buffer, ULONG size);
extern HDI_STATUS HDIGetAudioPTSXt(DEVICE_NO decoder, PTS *audeo_pts);
extern HDI_STATUS HDIGetVideoPTSXt(DEVICE_NO decoder, PTS *video_pts);

#endif /* _HDIIPSTR_H_ */


