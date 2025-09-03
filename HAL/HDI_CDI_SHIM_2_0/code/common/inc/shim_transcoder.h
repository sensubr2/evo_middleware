/*****************************************************************************
 *  Copyright (c) 2013  : NDS Ltd
 *
 *  P R O P R I E T A R Y    &    C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  MOR
 *  Task/Module Name    :  HDI to CDI Conversion Layer
 *  File Name           :  hdishim_transcoder.h
 *  Author               :
 *  Originated          :  01/03/2013
 *
 *  Description         :  Implementation of Video decoder module
 *
 ******************************************************************************
 *  Modification History  (Ref. Clearcase for Modification History)
 *  ---------------------------------------------------------------------------
 *  $Revision:   1.0  $$Author:   Sivakumar Arumugam $$Date:   Mar 01 2013 14:51:00   $
 *******************************************************************************/
/*CQ=>Changes to remove CDI inclusion dependency to CORE - cq used - ULive01931354 - CI_425  */

#ifndef SHIM_TRANSCODER_H
#define SHIM_TRANSCODER_H

typedef struct _shim_transcodoutput_caps
{
    uint32_t  features;
    uint8_t   numSourceConnections;
    size_t    lengthMax;
    uint32_t  dataTypes;
    uint16_t  numMetadataDataBlocksMax;
} SHIM_TRANSCODE_OUTPUT_CAPS;


typedef struct
{
   char  devName[NDS_MAX_DEV_LENGTH];
   int transcoder; /*Transcoder associated with this transcode output buffer*/
   SHIM_TRANSCODE_OUTPUT_CAPS   transcaps;
   char **source; /*Source names which can be attached to this transcoder output buffer*/

}TRANSCODE_OUTPUT_BUFFER_INFO;

#endif/* SHIM_TRANSCODER_H */

