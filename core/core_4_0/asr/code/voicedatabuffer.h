/*****************************************************************************
*  Copyright (c) 2012  : NDS
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in DigiMedia Vision Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
*****************************************************************************
*
*  Project Name        :  Core
*  Task/Module Name    :  ASR
*  File Name           :  voicedatabuffer.h
*  Author              :  Vasundhara Kamat
*  Originated          :  20/02/2017
*
*  Description         :  Header file for the functions related to
*                      :  the buffer management for voice recognition.
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*
*  $Revision:   1.0  $$Author:   vasundhara  $$Date:   Feb 20 2017 11:41:34  $
*
******************************************************************************/
#ifndef VOICEDATABUFF_HEADER
#define VOICEDATABUFF_HEADER

/* Supressing PCLint from header file */
/*lint -e19 -e10 -e612 -e49 -e601 -e652 -e129 -e132 -e101 -e132 -e652*/

#define RF4CE_GENERIC_RW_DATA_BUFFER_MAX        (100) /* No of packets per sec */

typedef struct rf4ce_generic_rw_data_buffer
{
    USHORT                          read_offset;
    USHORT                          write_offset;
    OS_EVENT                        *buffer_sync_sem;
    HDISHIM_RF4CE_GENERICRW_DATA    data[RF4CE_GENERIC_RW_DATA_BUFFER_MAX];
} RF4CE_GENERIC_RW_DATA_BUFFER;

void VoiceDataBufferInitalize(void);
STATUS ProcessRf4ceBufferData(void);
STATUS CopyRF4CEGernericRWDataToBuffer(HDISHIM_RF4CE_GENERICRW_DATA *rf4ce_genrw);

#endif /* VOICEDATABUFF_HEADER */

