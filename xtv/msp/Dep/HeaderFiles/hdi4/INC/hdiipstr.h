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

/* HDI Memory FrontEnd */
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

/* It is now obsolete and is replaced by the function HDIGetNumberOfDevices(HDI_DEVICE_MEMORY_FRONT_END,) */
extern HDI_STATUS CORESetMemoryFrontEndsXt(UBYTE num_devices); 


/* IP FrontEnd */

#define MAX_IP_ADDRESSES_NUM    16

typedef enum
{
    ADD,
    REMOVE,
    REMOVE_ALL
} ACTION_TYPE;

typedef enum
{
    IP_VERSION_4 = 0x0,
    IP_VERSION_6 = 0x1
}IP_VERSION;

typedef enum
{
    IP_FILTER_MASK_SRC      = 0x0,
    IP_FILTER_MASK_DST      = 0x1,
    IP_FILTER_MASK_SRC_DST  = 0x2
}IP_FILTER_MASK;

typedef struct
{
    IP_FILTER_MASK mask;
    UBYTE src_ip_addr [4];    /* array of list elements */
    UBYTE dst_ip_addr [4];    /* array of list elements */
    USHORT src_port_num;    
    USHORT dst_port_num;
}IPV4_ADDRESS_FILTER;

typedef struct
{
    IP_VERSION version;
    ULONG list_num;     /* number of list element */
    union
    {
        IPV4_ADDRESS_FILTER ipv4_list[MAX_IP_ADDRESSES_NUM];
    }ip_address;
}IP_ADDRESS_FILTER_LIST;

typedef enum  
{ 
   IP_FRONT_END_NOT_LOCKED = 0, 
   IP_FRONT_END_LOCKED     = 1 
} IPFE_LOCK_STATUS;

typedef struct
{
    IPV4_ADDRESS_FILTER ipv4_address;
    ULONG num_of_pkts_rx_since_last_lock;   
    ULONG reserved;
}IPV4_FE_STATUS;

typedef struct
{
    IP_VERSION version;
    ULONG list_num;     /* number of list elements */
    union
    {
        IPV4_FE_STATUS ipvr_fe_status_list[MAX_IP_ADDRESSES_NUM];
    }filters_and_diag;
} IPFE_RUNNING_STATUS;


extern HDI_STATUS HDIRequestIPFrontEndStatusXt(DEVICE_NO device_no,
                                               IPFE_LOCK_STATUS *lock_status_p,
                                               IPFE_RUNNING_STATUS *locked_info_p);

extern HDI_STATUS HDIRequestIPLockXt(DEVICE_NO ipfe_no,
                                     ACTION_TYPE action,
                                     IP_ADDRESS_FILTER_LIST * addr_filter_list_p);

#endif /* _HDIIPSTR_H_ */


