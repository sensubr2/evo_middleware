/*****************************************************************************
*  Copyright (c) 2001  : NDS Ltd.
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without whose
*  prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : XTV 
*  Task/Module Name    : HDI/CORE
*  File Name           : hx_vcr.h
*  Author              : 
*  Originated          :
*
*  Description         : Play and Record driver interface
*                      :
*  
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.12  $$Author:   OTTAWAN  $$Date:   Nov 16 2004 10:03:44  $
*
******************************************************************************/

#ifndef _HX_VCR_H
#define _HX_VCR_H


typedef enum 
{
    FILE_START = 0,
    FILE_CURRENT = 1,
    FILE_END = 2
}OFFSET_TYPE;

typedef enum 
{
    FILE_LINEAR_NEW = 0,
    FILE_LINEAR_APPEND = 1
} FILE_OPEN_MODE;


extern HDI_STATUS CORESetPlaySpeedLimitsXt(LONG minspeed,
                                          LONG maxspeed,
                                          ULONG step_granularity);

extern HDI_STATUS COREResolveXconnectionXt (XCONNECTION xconnection,
                                           DEVICE_NO *demux_device_p,
                                           PRODUCER_DEV_TYPE *prod_type_p, 
                                           DEVICE_NO *prod_device_p,
                                           CONSUMER_DEV_TYPE *cons_type_p,
                                           DEVICE_NO *cons_device_p);

extern HDI_STATUS COREPmtTransferXt(XCONNECTION xconnection,
                                    USHORT data_length,
                                    UBYTE *PmtData);

extern HDI_STATUS HDIOpenRecordXt(XCONNECTION xconnection,
                                  UBYTE *path,
                                  FILE_OPEN_MODE mode,
                                  TAG *tag_p);

extern HDI_STATUS HDIStartRecordXt(TAG handle);

extern HDI_STATUS HDIStopRecordXt(TAG handle);

extern HDI_STATUS HDISkipRecordXt (TAG handle, 
                                   ULONG *last_written_offset_p, 
                                   ULONG *last_buffered_offset_p);

extern HDI_STATUS HDIOpenPlayXt(XCONNECTION xconnection,
                                UBYTE *path_p, 
                                TAG *tag_p);

extern HDI_STATUS HDIStartPlayXt (TAG handle);


extern HDI_STATUS HDISetPlaySpeedXt(TAG tag,
                                  LONG speed);

extern HDI_STATUS HDISetPlayPositionXt (TAG tag, 
                                      OFFSET_TYPE offset_type,
                                      LONG offset);

extern HDI_STATUS HDIGetPlayPositionXt (TAG tag, 
                                      ULONG *offset_p);

extern HDI_STATUS HDIGetFileDurationXt (TAG tag, 
                                      ULONG *duration_p);

extern HDI_STATUS HDIStopPlayXt(TAG tag);

extern HDI_STATUS HDICloseFileXt(TAG tag);

extern HDI_STATUS CORESetAVDecodersXt (DEVICE_NO  av_decoders);

extern HDI_STATUS CORESetDecoderCapabilitiesXt(DEVICE_NO device_no,
                                               DECODER_CAPABILITY *capabilities);

extern HDI_STATUS HDIEnableDecoderXt (XCONNECTION xconnection,
                                      DEVICE_NO decoder);

extern HDI_STATUS HDIDisableDecoderXt (DEVICE_NO decoder);

extern HDI_STATUS HDISavePmtDataXt (XCONNECTION xconnection, USHORT data_length, UBYTE *PmtData);

#endif /* _HX_VCR_H */
