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
 *  File Name           :  shim_muxer.h
 *  Author               :
 *  Originated          :  07/Mar/2013
 *
 *  Description         :  Implementation of muxer
 *
 ******************************************************************************
 *  Modification History  (Ref. Clearcase for Modification History)
 *  ---------------------------------------------------------------------------
 *  $Revision:   1.0  $$Author:Sivakumar Arumugam                             $$Date:        $
 *******************************************************************************/
/*CQ=>ULive01741319 - Initial SHIM transcoding changes CI_373
 CQ=>ULive01741115  - using this to remove warnings.
CQ=>ULive01506568 - Transcoding support in SHIM CI_397
CQ=>ULive01942310 -  using this CQ to remove warning CI_440
*/
#ifndef _SHIM_MUXER_H_
#define _SHIM_MUXER_H_

#include "hditype.h"
#include "muxer.h"

typedef struct _shim_port_caps
{
      MuxerPortCaps  portcaps;
      char**               sourcenames;
      unsigned char                    IsUsed;
}SHIM_PORT_CAPS;

typedef struct _muxer_caps
{
    uint32_t  features;
    uint8_t   numPorts;
    uint8_t   numElementaryFiltersMax;
    uint32_t  containerTypes;
} SHIM_MUXER_CAPS;



typedef struct _muxer_port_config
{
   UBYTE                               num_streams;
   MUXER_MPEG2_STREAM  streams[MAX_NUM_OF_TRANSCODE_COMPONENTS];

}MUXER_CONFIG_PORT;



 typedef struct _shim_muxer
 {
   int fd;
   char  devName[NDS_MAX_DEV_LENGTH];
   MUXER_STATES      state;/*Muxer states*/
   SHIM_MUXER_CAPS   muxercaps; /*muxer capabilities*/
   SHIM_PORT_CAPS *shimportcaps;
   int                           num_ports_used; /*number of port under use*/
   uint32_t versions;
   MuxerContainerTypeCaps  containertypecaps; /*Currently only supporing the MPEGTS*/
   MuxerConfigure                 muxerconfig;     /*Muxer Configuration params*/
   MUXER_CONFIG_PORT       portconfig; /*Configuration params for port*/
   int                                    transcodernumber; /*which transcoder is using this muxer*/

 }SHIM_MUXER;


HDI_STATUS SHIM_DetachMuxerPorts( XCONNECTION xcon, TRANSCODER_STREAM_COMPS streamcomp );

#endif  /*_SHIM_MUXER_H_*/



