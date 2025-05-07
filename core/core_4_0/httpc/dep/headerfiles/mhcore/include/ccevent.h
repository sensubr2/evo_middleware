/*****************************************************************************
*  Copyright (c) 1995 - 2004  : NDS Limited
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this code and related documentation is vested in NDS Limited 
*  and may not be used except in accordance with the terms of the licence that you 
*  have entered into with NDS Limited. 
*  Use of this material without an express licence from NDS Limited shall be an  
*  infringement of copyright and any other intellectual property rights that may
*  be incorporated with this material.
******************************************************************************
*
*  Project Name:            A3   
*  Task/Module Name:   ClosedCaptionStack
*  File Name:                 ccevent.h
*  Author:                      Andy Bolt
*  Creation Date:           11 April 2005
*
*  Description:
*  Header file for closed caption stack events.
*
******************************************************************************/

#ifndef CCEVENT_INCLUDED
#define CCEVENT_INCLUDED

#define CC_EV_OFFSET                    (0x60000100UL)

/* ********************************************* */
/* Closed Captioning subtitle data filter events */
/* ********************************************* */

#define SDF_EV_CC_RESET                 (CC_EV_OFFSET)
#define SDF_EV_CC_SERVICE_ID            (CC_EV_OFFSET + 0x01UL)
#define SDF_EV_CC_VUSER_DATA_READY      (CC_EV_OFFSET + 0x02UL)
#define SDF_EV_CC_LINE21_DATA_READY     (CC_EV_OFFSET + 0x03UL)
#define SDF_EV_CC_TRANSPORT_TIMER_EXPIRED (CC_EV_OFFSET + 0x04UL)
#define SDF_EV_CC_TIMER_EXPIRED         (CC_EV_OFFSET + 0x05UL)
#define SDF_EV_CC_ASPECT_RATIO          (CC_EV_OFFSET + 0x06UL)

/* Close Caption Stack event declarations. */
#define CC_EV_CODING_DATA_READY         (CC_EV_OFFSET + 0x10UL)
#define CC_EV_RESET                     (CC_EV_OFFSET + 0x11UL)
#define CC_EV_CONFIGURE_CURRENT_FONT    (CC_EV_OFFSET + 0x12UL)
#define CC_EV_CONFIGURE_PEN_SIZE        (CC_EV_OFFSET + 0x13UL)
#define CC_EV_CONFIGURE_BG_COLOUR       (CC_EV_OFFSET + 0x14UL)
#define CC_EV_CONFIGURE_FG_COLOUR       (CC_EV_OFFSET + 0x15UL)
#define CC_EV_CONFIGURE_WND_COLOUR      (CC_EV_OFFSET + 0x16UL)
#define CC_EV_CONFIGURE_BG_OPACITY      (CC_EV_OFFSET + 0x17UL)
#define CC_EV_CONFIGURE_FG_OPACITY      (CC_EV_OFFSET + 0x18UL)
#define CC_EV_CONFIGURE_WND_OPACITY     (CC_EV_OFFSET + 0x19UL)
#define CC_EV_CONFIGURE_BORDER          (CC_EV_OFFSET + 0x1AUL)
#define CC_EV_SIBUF_TIMER_EXPIRED       (CC_EV_OFFSET + 0x1BUL)
#define CC_EV_FLASH_TIMER_EXPIRED       (CC_EV_OFFSET + 0x1CUL)
#define CC_EV_RENDER_OSD                (CC_EV_OFFSET + 0x1DUL)
#define CC_EV_RENDER_EPG_NOTIFY         (CC_EV_OFFSET + 0x1EUL)
#define CC_EV_DISABLE_ALL_OVERRIDES     (CC_EV_OFFSET + 0x1FUL)
#define SUBTITLE_EV_CCS_DECODER_SERVICE_TIMER_EXPIRED (CC_EV_OFFSET + 0x20UL)
#define CC_EV_AUTO_DELETE_TIMER_EXPIRED (CC_EV_OFFSET + 0x21UL)

#define CC_TYPE_DISABLED                (0u)
#define CC_TYPE_DTVCC                   (1u)
#define CC_TYPE_LINE21                  (2u)

typedef struct sdf_pl_cc_vuser_data_ready
{
    VIDEO_USER_DATA_BUFFER buffer_params;
} SDF_PL_CC_VUSER_DATA_READY;

typedef struct sdf_pl_cc_service_id
{
    UBYTE service_id;
    UBYTE type;
    UBYTE ubAspectRatio;
    /* CQ91469 */
    UBYTE service_id_708;
    UBYTE service_id_608;
} SDF_PL_CC_SERVICE_ID;

typedef struct sdf_pl_cc_aspect_ratio
{
    UBYTE ubAspectRatio;
} SDF_PL_CC_ASPECT_RATIO;

#endif

