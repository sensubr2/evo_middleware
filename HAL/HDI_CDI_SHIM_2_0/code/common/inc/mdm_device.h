/*****************************************************************************
*  Copyright (c) 2005  : NDS
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
*****************************************************************************/

/**
 * \mainpage Device Manager mdm_device.h
 *
 * This file specifies the API that the Service Information Manager offers to
 * application clients.
 *
 * Resolves CDI device ID and name for a given connection handle.
 *
 * \author Anxo Cerqueiro
 * \version Draft A
 * \date 08 November 05
 *
 *
 *  Last Modification
 *  -------------------------------------------------------
 *  $Revision:   1.0  $$Author:   ravis  $$Date:   Jul 24 2006 14:14:02  $
 *
*/
/*CQ=>ULive01741319 - Initial SHIM transcoding changes CI_373*/

#ifndef __iMDM_DEVICE__
#define __iMDM_DEVICE__

/* Include stdint.h before this file for types uint32_t and uint8_t */

#ifndef _in_
#define _in_
#endif

#ifndef _out_
#define _out_
#endif

#ifndef _out_array_
#define _out_array_
#endif

/**
 * \defgroup types Declarations of basic types
 *
 * \{
 */

/**
 Media Device Type
*/
typedef enum mdm_device_type
{
    MDM_DEVICE_UNKNOWN,                 /*!< Invalid device type */ /*0*/
    MDM_DEVICE_DEMUX,                   /*!< Demux *//*1*/
    MDM_DEVICE_DEMUX_TS_CHANNEL,        /*!< TS Channel *//*2*/
    MDM_DEVICE_DEMUX_DESCRAMBLER,       /*!< Descrambler *//*3*/
    MDM_DEVICE_DEMUX_SECTION_FILTER,    /*!< Section Filter *//*4*/
    MDM_DEVICE_DEMUX_FRAME_FILTER,      /*!< Frame Filter (DTV) *//*5*/
    MDM_DEVICE_DEMUX_ELEMENTARY_FILTER, /*!< Elementary Filter *//*6*/
    MDM_DEVICE_DEMUX_CLOCK_FILTER,      /*!< Clock Filter *//*7*/
    MDM_DEVICE_DEMUX_REMUX,             /*!< Remux *//*8*/
    MDM_DEVICE_DEMUX_INPUT,             /*!< Demux Input *//*9*/
    MDM_DEVICE_DEMUX_OUTPUT,            /*!< Demux Output *//*10*/
    MDM_DEVICE_DEMUX_CHUNK_INPUT,       /*!< Demux Chunk Input *//*11*/
    MDM_DEVICE_DEMUX_EMM_FILTER,        /*!< EMM Filter *//*12*/
    MDM_DEVICE_DEMUX_ECM_FILTER,        /*!< ECM Filter *//*13*/
    MDM_DEVICE_DEMUX_CAP_FILTER,        /*!< CAP Filter (DTV) *//*14*/
    MDM_DEVICE_DEMUX_CWP_FILTER,        /*!< CWP Filter (DTV) *//*15*/
    MDM_DEVICE_DEMUX_A3_ECM_FILTER,     /*!< A3 ECM Filter (DTV) *//*16*/
    MDM_DEVICE_DEMUX_ECM_CORRUPTOR,     /*!< ECM Corruptor *//*17*/
    MDM_DEVICE_DEMUX_RASP,              /*!< RASP *//*18*/
    MDM_DEVICE_SMART_CARD,              /*!< Smart Card *//*19*/
    MDM_DEVICE_SECONDARY_SCRAMBLING,    /*!< Secondary Scrambling *//*20*/
    MDM_DEVICE_VIDEO_DECODER,           /*!< Video Decoder *//*21*/
    MDM_DEVICE_AUDIO_DECODER,           /*!< Audio Decoder */    /*22*/
    MDM_DEVICE_CLOCK_SYNC,              /*!< Clock Sync *//*23*/
    MDM_DEVICE_AVCHIP,                  /*!< AV CHIP (DTV) *//*24*/
    MDM_DEVICE_IP_FRONTEND,        /*!< IP FRONTEND device *//*25*/
    MDM_DEVICE_IP_DGREADER,       /*!< IP Datagram reader device */      /*26*/
    MDM_DEVICE_SECONDAR_SCRAMBLING_DEVICE, /*27*/
    MDM_DEVICE_VIDEO_ENCODER,   /*!< Video Encoder*//*28*/
    MDM_DEVICE_AUDIO_ENCODER,   /*!< Audio Encoder*//*29*/
    MDM_DEVICE_MUXER,  /*!< Muxer*/  /*30*/
    MDM_DEVICE_TRANSCODE_OUTPUT_BUFFER, /*!< Transcode Output buffer*/    /*31*/
    MDM_DEVICE_TTML_SUBTITLE_DECODER,           /*!< Ttml Subtitle Decoder */    /*32*/
    MDM_DEVICE_DVBCI_CONTROLLER,     /*33*/
    MDM_DEVICE_LAST                     /*!< Last Device - New ones could be added later */
} MDM_DEVICE_TYPE;

/* \} */


/******************************************************************************/

/**
 * \defgroup Functions prototypes
 * \{
 */


/*===========================================================================*/
int iMDM_DEVICE_OpenTtmlDevice(void);

int iMDM_DEVICE_ResolveID(_in_ uint32_t h_media_connection,
                          _in_ MDM_DEVICE_TYPE device_type,
                          _out_ uint32_t *device_id);
/*!<
   This function allows other components to find the id for a device type on an
   media connection. It would be used for connecting to other devices (e.g.
   required by TPID filters to connect to a Tschannel).

   \param  h_media_connection IN   - The Media Connection Handle
   \param  device_type IN          - The type of device requested
   \param  device_id OUT           - A pointer for the return value of the id of
                                     the requested device.

   \return 0 upon successful completion
   \return !0 Error
\*===========================================================================*/


/*===========================================================================*/
int iMDM_DEVICE_ResolveName(_in_ uint32_t h_media_connection,
                            _in_ MDM_DEVICE_TYPE device_type,
                            _out_array_ char *device_name);
/*!<
   Same as iMDM_DEVICE_ResolveName to obtain device name.

   \param  h_media_connection IN   - The Media Connection Handle
   \param  device_type IN          - The type of device requested
   \param  device_name OUT         - pointer to array with device name (whole path)

   \return 0 upon successful completion
   \return !0 Error
\*===========================================================================*/

/* \} */


#endif  /* __iMDM_DEVICE__ */



