/*****************************************************************************
*  Copyright (c) 1995  : DMV - DigiMedia Vision
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in DigiMedia Vision Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :
*  Task/Module Name    :  CA Interface: Finger print Task
*  File Name           :  ca_fprnt.c
*  Author              :  David Walton DMV / Nick Holt SSL
*  Originated          :  4th March 1996
*
*  Description         :  This file contains the fingerprinting functionality
*                      :  supported by the CASM wrapper layer. This
*                      :  functionality is dependant on the casmtask.c file,
*                      :  which calls all the interface functions. The use of
*                      :  a task for the interface allows automatic data
*                      :  integrity protection, as each event message will be
*                      :  completed before the next, so no two tasks can access
*                      :  data at the same instant.
*                      :  The file is divided into 6 sections:
*                      :  1) VERIFIER->CASM
*                      :       The first implements the verifier->CASM interface,
*                      :       which is used to send events to the CASM task.
*                      :  2) EVENT HANDLERS
*                      :       The second section houses the event handlers
*                      :       which relate to the fingerprinting and is the
*                      :       internal CASM interface.
*                      :  3) CORE->CASM
*                      :       The third contains the CORE->CASM interface
*                      :       function
*                      :  4) COVERT FINGERPRINTING (CASM->CORE)
*                      :       The fourth section holds the Covert fingerprinting
*                      :       functionality
*                      :  5) OVERT FINGERPRINTING (CASM->CORE)
*                      :       The fifth section the Overt fingerprinting
*                      :       functionality
*                      :  6) BITMAP MANIPULATION ROUTINES
*                      :       The sixth section holds common bitmap
*                      :       manipulation routines.
*
*  NOTES               :  CLUT = Colour Look Up Table i.e. indx into colour
*                      :  palette
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.20  $$Author:   prakashk  $$Date:   Dec 13 2006 19:22:56  $
*
******************************************************************************/
/* General includes */
#include <string.h>
#include <ctype.h>
#include "type.h"
#include <stdio.h>

/* API includes */
#include "apicagen.h"

/* Intermodule includes */
#include "ucos.h"

/* Intramodule includes */
#include "_n3t008.h"
#if defined (ENABLE_DRMSAC_SUPPORT) || defined (ENABLE_DRM_MAINTENANCE_OBJECT_SUPPORT)
#include "vgc_drm.h"
#include "vg_common.h"
#endif /* ENABLE_DRMSAC_SUPPORT || ENABLE_DRM_MAINTENANCE_OBJECT_SUPPORT */
#include "ca_core.h"
#include "gca_int.h"
#include "n3t044.h"
#include "fprnt.h"
#include "casm_ev.h"
#include "cafpapi.h"
#ifdef ENABLE_NEW_FINGER_PRINT_HANDLING
#include "vgc_api.h"
#endif
#ifdef  ENABLE_SAFEC_LIB_SUPPORT
/* safec library */
#include "safe_types.h"
#include "safe_lib_errno.h"
#include "safec_str_lib.h"
#include "safec_mem_lib.h"
#endif /* ENABLE_SAFEC_LIB_SUPPORT */
#ifdef COVERT_FP_EX
#include "covertfpapp.h"
#endif
#if CORE >= 40
#define CORE_4_USED
#endif
#ifdef CORE_4_USED
#include "apixdbg.h"
#include "coredbg.h"
#endif

#define CHARACTER_SIZE_BIT_OFFSET 0
#define CHARACTER_SIZE_SIZE_IN_BITS 1
#define TEXT_COLOUR_BIT_OFFSET 1
#define TEXT_COLOUR_SIZE_IN_BITS 8
#define HEIGHT_BIT_OFFSET 9
#define HEIGHT_SIZE_IN_BITS 10
#define WIDTH_BIT_OFFSET 19
#define WIDTH_SIZE_IN_BITS 10
#define BACKGROUND_COLOUR_BIT_OFFSET 29
#define BACKGROUND_COLOUR_SIZE_IN_BITS 8
#define XPOS_BIT_OFFSET 37
#define XPOS_SIZE_IN_BITS 10
#define YPOS_BIT_OFFSET 47
#define YPOS_SIZE_IN_BITS 10
#define TEXT_X_OFFSET_BIT_OFFSET 57
#define TEXT_X_OFFSET_SIZE_IN_BITS 10
#define TEXT_Y_OFFSET_BIT_OFFSET 67
#define TEXT_Y_OFFSET_SIZE_IN_BITS 10
#define DURATION_BIT_OFFSET 77
#define DURATION_SIZE_IN_BITS 10
#define TEXT_LENGTH_BIT_OFFSET 88
#define TEXT_LENGTH_SIZE_IN_BITS 8

#define MAX_APP_INFO_LENGTH  (200)
#define FP_DEFAULT_COLOR_DEPTH          16

#define MASK(num_bits)      ~(-1 << (num_bits))

static const BITFIELD FP_Scroll = { CHARACTER_SIZE_BIT_OFFSET, CHARACTER_SIZE_SIZE_IN_BITS };
static const BITFIELD FP_TextColour = { TEXT_COLOUR_BIT_OFFSET, TEXT_COLOUR_SIZE_IN_BITS };
static const BITFIELD FP_Height     = { HEIGHT_BIT_OFFSET, HEIGHT_SIZE_IN_BITS };
static const BITFIELD FP_Width      = { WIDTH_BIT_OFFSET, WIDTH_SIZE_IN_BITS };
static const BITFIELD FP_BGColour   = { BACKGROUND_COLOUR_BIT_OFFSET, BACKGROUND_COLOUR_SIZE_IN_BITS };
static const BITFIELD FP_XPos       = { XPOS_BIT_OFFSET, XPOS_SIZE_IN_BITS };
static const BITFIELD FP_YPos       = { YPOS_BIT_OFFSET, YPOS_SIZE_IN_BITS };
static const BITFIELD FP_TextXPos   = { TEXT_X_OFFSET_BIT_OFFSET, TEXT_X_OFFSET_SIZE_IN_BITS };
static const BITFIELD FP_TextYPos   = { TEXT_Y_OFFSET_BIT_OFFSET, TEXT_Y_OFFSET_SIZE_IN_BITS };
static const BITFIELD FP_Duration   = { DURATION_BIT_OFFSET, DURATION_SIZE_IN_BITS };

#define GET_FP_UBYTE(field, fp_params)\
    /* check for parameter spanning two bytes */\
    (field##_BIT_OFFSET % 8 + field##_SIZE_IN_BITS) > 8 ?\
    /* for those fields that span two bytes */\
    ((((int)(*((UBYTE *)fp_params + field##_BIT_OFFSET / 8) &\
    MASK(8 - field##_BIT_OFFSET % 8)) << 8) + (*((UBYTE *)fp_params +\
    field##_BIT_OFFSET / 8 + 1))) >> (8 - ((field##_BIT_OFFSET +\
    field##_SIZE_IN_BITS) % 8))) :\
    /* for those fields that are aligned and occupy a single byte */\
    *((UBYTE *)fp_params + field##_BIT_OFFSET / 8)

#define GET_FP_USHORT(field, fp_params)\
    /* check for parameter spanning three bytes */\
    (field##_BIT_OFFSET % 8 + field##_SIZE_IN_BITS) > 16 ?\
    /* for those fields that span three bytes */\
    ((((int)(*((UBYTE *)fp_params + field##_BIT_OFFSET / 8) &\
    MASK(8 - field##_BIT_OFFSET % 8)) << 16) + (*((UBYTE *)fp_params +\
    field##_BIT_OFFSET / 8 + 1) << 8) + (*((UBYTE *)fp_params + field##_BIT_OFFSET / 8 + 2)))\
    >> (8 - ((field##_BIT_OFFSET + field##_SIZE_IN_BITS) % 8))) :\
    /* for those fields that span just two bytes */\
    ((((int)(*((UBYTE *)fp_params + field##_BIT_OFFSET / 8) &\
    MASK(8 - field##_BIT_OFFSET % 8)) << 8) + (*((UBYTE *)fp_params +\
    field##_BIT_OFFSET / 8 + 1))) >> (8 - ((field##_BIT_OFFSET +\
    field##_SIZE_IN_BITS) % 8)))

const OSDYUVCOLOUR fingerprint_colour_lookup[] =
 {
    FP_TRANS,
    FP_WHITE,
    FP_RED,
    FP_BLUE,
    FP_BLUE,/* Make sure there are no transparent entries after the zeroth,
               as the HDI does not allow this for OSD areas. */
    FP_BLUE,
    FP_BLUE,
    FP_BLUE,
    FP_BLUE,
    FP_BLUE,
    FP_BLUE,
    FP_BLUE,
    FP_BLUE,
    FP_BLUE,
    FP_BLUE,
    FP_BLUE,
};

/* Registered Overt FP CLUT */
static OSDYUVCOLOUR f_registered_fp_clut[FP_CLUT_TWO_FIFTY_FIVE_COLORS];
static BOOLEAN f_clut_registered_flag = FALSE;
static USHORT f_fp_registered_clut_depth;
static BOOLEAN f_fp_scroll_config_available = FALSE;
static FP_ANIM_PROPS f_fp_anim_props;

#ifdef COVERT_FP_EX
/* size is defined for 1280*720 resolution
max FP data 1280 pixel = 160bytes
max memory = 160 + additional parameters memory */
#define COV_FP_MAX_MEMORY_FOR_1280_PIXEL 200
static UBYTE f_covert_fp_data[COV_FP_MAX_MEMORY_FOR_1280_PIXEL];
static ULONG f_covert_fp_alarm_tag = 0;
/* This is flag introduced to enable or disable covert FP graphics activity. By default it shall be TRUE */
static BOOLEAN f_enable_covert_fp = TRUE;
typedef struct tag_COVERT_FP_DISPLAY_REQUEST
{
    int property_length ;
    unsigned char property_buf[COV_FP_MAX_MEMORY_FOR_1280_PIXEL];
    unsigned char fp_request_state;
}COVERT_FP_DISPLAY_REQUEST;

#define COVERT_FP_DISPLAY_REQUEST_SLOT_FREE 0x00
#define COVERT_FP_DISPLAY_REQUEST_SLOT_DATA_UPDATED 0x01
#define COVERT_FP_DISPLAY_REQUEST_SLOT_DATA_DISPLAYED 0x02

#define COV_FP_MAX_DISPLAY_REQUEST_COUNT 2
COVERT_FP_DISPLAY_REQUEST cfp_display_request_slot[COV_FP_MAX_DISPLAY_REQUEST_COUNT];
static OS_EVENT * f_covert_fp_lock = NULL;

static void CovertfpDisplayTimerExpired(HANDLE alarm_id);
static void  CovertfpStartTimer();
static COVERT_FP_DISPLAY_REQUEST* CovertfpGetRequestSlot();
static COVERT_FP_DISPLAY_REQUEST* CovertfpGetTimerIdSlot(ULONG timer_id);
static void CovertfpClearSlot(COVERT_FP_DISPLAY_REQUEST *display_slot);
static COVERT_FP_DISPLAY_REQUEST* CovertfpGetDataUpdateSlot();
static COVERT_FP_DISPLAY_REQUEST* CovertfpGetDisplayedSlot();
#endif

/* covert fingerprinting prototypes */
static int CovertDisplayFingerprint(UBYTE *fp_params);
static ULONG CovertGetBufferSize(UBYTE *p_fp_params);
static int CovertGenerateDisplay(UBYTE *p_fp_params);
static TAG CovertGenerateDisplayOne(BITMAP_PATTERN *pattern, UBYTE *p_bitmap);
static TAG CovertGenerateDisplayTwo(BITMAP_PATTERN *pattern, UBYTE *p_bitmap);
static TAG CovertGenerateDisplayThree(BITMAP_PATTERN *pattern, UBYTE *p_bitmap);
static void CovertDisplayCallback(HANDLE alarm_id);
static void CovertGenerateHorizontalBWBitmap(BITMAP_PATTERN *bitmap_pattern, UBYTE *p_bitmap);
static void CovertGenerateVerticalBWBitmap(BITMAP_PATTERN *bitmap_pattern, UBYTE *p_bitmap);
static void CovertGenerateHorizontalColourBitmap(BITMAP_PATTERN *bitmap_pattern, UBYTE *p_bitmap);

/* overt fingerprinting prototypes */
static int OvertGenerateDisplay(FP_PARAMS *fp_params);
static void OvertDisplayTimerAlarm(HANDLE alarm_id);
static void OvertDisplayCallback(HANDLE alarm_id);
static void SendCancelFPToApp(TAG fingerprint_obj);
static void CreateAndSendObjectToAPP(FP_PARAMS *fp_params);
static void CancelFPTimerAndNotifyAPP(void); /* CQ 795489 */
static BOOLEAN IsNativeFPEnabled(void);

/* bitmap manipulation prototypes */
static void Expand1BBPto2BPP(UBYTE *p_out_buffer, UBYTE *p_in_buffer, USHORT *length_of_in_buffer);
static void BitmapGenerateHeader(UBYTE *p_bitmap, USHORT height, USHORT width, UBYTE flags, UBYTE transp_colour, UBYTE *clut, USHORT *bits_processed);
static void fill1BPPBitMap(UBYTE * bitmap, USHORT width, USHORT height,
                USHORT text_x_offset, USHORT text_y_offset,
                UBYTE * text, USHORT text_length, BOOLEAN invert);

/* Helper functions */
ULONG GetUlongFromBitstream(BITFIELD field, UBYTE * fp_params);
void GraphicObjectDetailsFromParm( USHORT * xorg, USHORT * yorg,
                                   USHORT * width, USHORT * height,
                                   UBYTE * parms);

BOOLEAN CA_FingerPrintActive(void);

/* fingerprinting states */
#define NO_FINGERPRINT          (0)
#define FINGERPRINT_DISPLAYED   (1)
#define FINGERPRINT_PREEMPTED   (2)

/* This data must only be manipulated
   from within the CASM thread !!! */
USHORT f_fingerprint_status = NO_FINGERPRINT;
COVERT_DATA f_covert_data;
FP_PARAMS f_fp_params;

TAG fingerprint_area_tag = NULL;
TAG fingerprint_object   = NULL;
UBYTE fp_type = FP_OVERT; /* Assuming Overt as default */

ULONG fingerprint_alarm_tag = 0;

#ifdef CI_SUPPORT
/* CA OSD buffer. */
typedef struct
{
   ULONG event;
   TAG cmmtag;
   USHORT size;
   USHORT maxsize;
   UBYTE valid;
} CAOSD_MESSAGE;

static UBYTE f_lastCaOsdMessage = CA_MSG_CARD;
static CAOSD_MESSAGE CaOsdMessage[CAOSD_TYPES] =
{
  { 0, NULL, 0, 0, 0 },
  { 0, NULL, 0, 0, 0 }
};
#endif    /*CI_SUPPORT*/

/* bitmap font used for Overt fingerprinting */
extern UBYTE *fp_font[];

extern OS_EVENT *CASM_EV_QUEUE;
/* convert ms to ticks 1 tick == 10ms */
#define MS_TO_TICKS(ms)     ((ULONG)((ms) / 10))

/******************************************************************************
 *
 *                              Verifier Interface routines
 *
 ******************************************************************************/

/*******************************************************************************
 *
 *  Function Name : GetFrameTime
 *  Description   : This function will return the current frame time to the
 *                : verifier.
 *
 *  Parameters    : NDS_BYTE *frame_time    OUT
 *
 *  Changes       :
 *
 *  Returns       : void
 *
 ******************************************************************************/

void GetFrameTime(NDS_BYTE *frame_time)
{
    *frame_time = (NDS_BYTE)CORE_GetFrameTime( );

    return;
}

#ifndef ENABLE_NEW_FINGER_PRINT_HANDLING
/*******************************************************************************
 *
 *  Function Name : DisplayFingerprint
 *  Description   : This function is called by the verifier to display a
 *                : fingerprint on the OSD.
 *
 *  Parameters    : NDS_BYTE fp_type        IN
 *                : NDS_BYTE *fp_params     IN
 *
 *  Changes       :
 *
 *  Returns       : NDS_STATUS
 *
 ******************************************************************************/
NDS_STATUS DisplayFingerprint(NDS_BYTE fprnt_type, NDS_BYTE *fp_params)
{
    int status = OK;


    if(fp_params)
    {
        switch(fprnt_type)
        {
            case FP_OVERT:
                    OSQPostPayload(CASM_EV_QUEUE, CASM_EV_FP_DISPLAY_OVERT,
                        fp_params, sizeof(FP_PARAMS));
                     fp_type = FP_OVERT;
                break;
            case FP_COVERT:
                status = CovertDisplayFingerprint((UBYTE *)fp_params);
                    fp_type = FP_COVERT;
                break;
            default:
                /* status is already set to NOT_OK */
            break;
        }
    }
    else
    {
        status = NOT_OK;
    }

    return((NDS_STATUS)status);
}

/*******************************************************************************
 *
 *  Function Name : CancelFingerprint
 *  Description   : This function is called by the verifier to display a
 *                : fingerprint on the OSD.
 *
 *  Parameters    : void
 *
 *  Changes       : None.
 *
 *  Returns       : NDS_STATUS
 *
 ******************************************************************************/
NDS_STATUS CancelFingerprint(void)
{
    return((NDS_STATUS)SendCasmEvent(CASM_EV_FP_CANCEL,
                                     NULL,
                                     0));
}
#endif

/******************************************************************************
 *
 *                              Fingerprint Event Handlers
 *
 ******************************************************************************/

/*******************************************************************************
 *
 *  Function Name : ActionCasm_FP_CovertFingerprint
 *  Description   : The verifier has requested an Covert fingerprint be displayed.
 *
 *  Parameters    : void *payload   IN
 *
 *  Changes       : f_fingerprint_status
 *
 *  Returns       : void
 *
 ******************************************************************************/
void ActionCasm_FP_CovertFingerprint(void *payload)
{
    UBYTE *p_fp_params;

    if(f_fingerprint_status == NO_FINGERPRINT)
    {
        memcpy(&f_covert_data,
               payload,
               sizeof(COVERT_DATA));

        if((p_fp_params = CORE_MLock(f_covert_data.t_fp_params)) != NULL)
        {
            if(CovertGenerateDisplay(p_fp_params) == OK)
                f_fingerprint_status = FINGERPRINT_DISPLAYED;

            CORE_MUnlock(f_covert_data.t_fp_params);
        }
    }
}

/*******************************************************************************
 *
 *  Function Name : ActionCasm_FP_OvertFingerprint
 *  Description   : The verifier has requested an Overt fingerprint be displayed.
 *
 *  Parameters    : void *payload   IN
 *
 *  Changes       : f_fingerprint_status
 *
 *  Returns       : void
 *
 ******************************************************************************/
void ActionCasm_FP_OvertFingerprint(FP_PARAMS *fp_params)
{
    int status;

#ifdef CI_SUPPORT
    /* Cancel OSD payload */
    PL_CA_OSD_MSG ca_msg_payload = {0, 0, 0, 0};
#endif   /*CI_SUPPORT*/

#ifdef ENABLE_FP_MONITORING
    PL_CA_FP_MSG fp_msg_payload = {0, 0, 0, 0, FP_REMOVED};
#endif /* ENABLE_FP_MONITORING */

    if(f_fingerprint_status == NO_FINGERPRINT)
    {
#ifdef CI_SUPPORT
        if( CA_MSG_Present(CA_MSG_CA_OSD) || CA_MSG_Present(CA_MSG_CARD) )
        {
            /* Kill OSD if present (but not a card osd) */
            CORE_PostApplicationEvent( EV_CA_MSG_DISPLAY,
                                       &ca_msg_payload,
                                       sizeof(ca_msg_payload) );
        }
#endif   /*CI_SUPPORT*/

#ifdef ENABLE_FP_MONITORING
        fp_msg_payload.x = GET_FP_USHORT(XPOS, fp_params->region_data);
        fp_msg_payload.y = GET_FP_USHORT(YPOS, fp_params->region_data);
        fp_msg_payload.width = GET_FP_USHORT(WIDTH, fp_params->region_data);
        fp_msg_payload.height = GET_FP_USHORT(HEIGHT, fp_params->region_data);
        fp_msg_payload.fp_display_status = FP_RECEIVED;
        CORE_PostApplicationEvent( EV_CA_OVERT_FINGER_PRINT_DISPLAY_STATUS,
                                   &fp_msg_payload,
                                   sizeof(fp_msg_payload) );
#endif /* ENABLE_FP_MONITORING */

        if((status = OvertGenerateDisplay(fp_params)) == OK)
        {
            f_fingerprint_status = FINGERPRINT_DISPLAYED;
        }
        else if (status == 2)
        {
            f_fingerprint_status = FINGERPRINT_PREEMPTED;
        }

        f_fp_params = *fp_params; /* keep fingerprint params */
    }
}

/*******************************************************************************
 *
 *  Function Name : ActionCasm_FP_CancelFingerprint
 *  Description   : The verifier has requested that the current fingerprint
 *                : should be canceled.
 *
 *  Parameters    : void *payload   IN
 *
 *  Changes       : f_fingerprint_status
 *
 *  Returns       : void
 *
 ******************************************************************************/
void ActionCasm_FP_CancelFingerprint(void)
{
#ifdef CI_SUPPORT
    PL_CA_FP_MSG fp_msg_payload = {0, 0, 0, 0, FP_REMOVED};
#endif   /*CI_SUPPORT*/

    if(f_fingerprint_status != NO_FINGERPRINT)
    {
        f_fingerprint_status = NO_FINGERPRINT;
#ifdef ENABLE_ANDROID_SUPPORT
        PostFPDataToAndroid(NULL, NULL, NULL, NULL, NULL, NULL, NULL);
#else
        if(f_covert_data.t_fp_params)
        {
            if(f_covert_data.display_tag)
            {
                CORE_ClearBitmap(f_covert_data.display_tag);
            }
            CORE_MFree(f_covert_data.t_fp_params);

            memset(&f_covert_data,
                   0x00,
                   sizeof(COVERT_DATA));
        }
        else
        {
            /* If native fp is enabled then cancel fp */
            if (IsNativeFPEnabled() || CORE_IsInteractiveAppRunning())
            {
                /* Send event to app to kill fingerprint. */
                SendCancelFPToApp(fingerprint_object);
            }
            else
            {
               if(fingerprint_area_tag)
               {
                  CORE_ClearBitmap(fingerprint_area_tag);
#ifdef CI_SUPPORT
                     CORE_PostApplicationEvent( EV_CA_OVERT_FINGER_PRINT_DISPLAY_STATUS,
                                             &fp_msg_payload,
                                             sizeof(fp_msg_payload) );
#endif   /*CI_SUPPORT*/
               }
            }

            /* zero fp_params struct */
            memset(&f_fp_params, 0x00, sizeof(FP_PARAMS));
        }
#endif
    }
}

/*******************************************************************************
 *
 *  Function Name : ActionCasm_FP_BitmapRemoved
 *  Description   : The fingerprint was removed by the screen manager, this is
 *                : probably because the app has requested the area, so reattempt
 *                : display, or cancel, etc.
 *
 *  Parameters    : void *payload   IN
 *
 *  Changes       : f_fingerprint_status
 *
 *  Returns       : void
 *
 ******************************************************************************/
void ActionCasm_FP_BitmapRemoved(void *payload)
{
    TAG *tag = (TAG *)payload;

    if(f_fingerprint_status == FINGERPRINT_DISPLAYED)
    {
      if((f_covert_data.t_fp_params) &&
         (f_covert_data.display_tag == *tag))
      {
          UBYTE *p_fp_params = CORE_MLock(f_covert_data.t_fp_params);

          /* reset the covert sequence */
          f_covert_data.display_tag = NULL;
          f_covert_data.offset_to_next_bitmap = CA_NDS_FP_COVERT_HEADER_LEN;
          f_covert_data.bitmaps_parsed = 0;

          if(CovertGenerateDisplay(p_fp_params) == OK)
          {
              CORE_MUnlock(f_covert_data.t_fp_params);
              f_fingerprint_status = FINGERPRINT_DISPLAYED;
          }
          else
          {
              f_fingerprint_status = FINGERPRINT_PREEMPTED;
              f_covert_data.alarm_id = (ULONG)CORE_SetAlarm(TICKS_PER_HALF_SECOND, CovertDisplayCallback);
          }
      }
      else if(fingerprint_area_tag == *tag)
      {
          fingerprint_area_tag = NULL;

          /* restart the overt fingerprinting */
          if(OvertGenerateDisplay(&f_fp_params) == OK)
            f_fingerprint_status = FINGERPRINT_DISPLAYED;
          else
            f_fingerprint_status = FINGERPRINT_PREEMPTED;
      }
    }
}

/*******************************************************************************
 *
 *  Function Name : ActionCasm_FP_CovertTimerAlarm
 *  Description   : The current fingerprinting routine has completed display
 *                : the next bitmap in the covert sequence.
 *
 *  Parameters    : void *payload   IN
 *
 *  Changes       : f_fingerprint_status
 *
 *  Returns       : void
 *
 ******************************************************************************/
 void ActionCasm_FP_CovertTimerAlarm(void *payload)
{
    if(f_fingerprint_status != NO_FINGERPRINT)
    {
        ULONG *alarm_id = (ULONG *)payload;

        if(f_covert_data.alarm_id == *alarm_id)
        {
            if(f_covert_data.t_fp_params)
            {
                UBYTE *p_fp_params;

                if((p_fp_params = CORE_MLock(f_covert_data.t_fp_params)) != NULL)
                {
                    if(CovertGenerateDisplay(p_fp_params) == OK)
                      f_fingerprint_status = FINGERPRINT_DISPLAYED;
                    else
                      f_fingerprint_status = FINGERPRINT_PREEMPTED;

                    CORE_MUnlock(f_covert_data.t_fp_params);
                }
            }
            else
              f_fingerprint_status = NO_FINGERPRINT;
        }
    }
}

/*******************************************************************************
 *
 *  Function Name : ActionCasm_FP_OvertTimerAlarm
 *  Description   : The fingerprinting routine has completed, change
 *                : state and inform the verifier
 *
 *  Parameters    : void *payload   IN
 *
 *  Changes       : f_fingerprint_status
 *
 *  Returns       : void
 *
 ******************************************************************************/
void ActionCasm_FP_OvertTimerAlarm(void *payload)
{
    ULONG *alarm_id = (ULONG *)payload;

    if(fingerprint_alarm_tag == *alarm_id)
    {
        fingerprint_alarm_tag = 0;
        ActionCasm_FP_CancelFingerprint();
#ifndef ENABLE_NEW_FINGER_PRINT_HANDLING
        FingerprintCanceled(DISPLAY_EXPIRED);
#endif
    }
}

/*******************************************************************************
 *
 *  Function Name : ActionCasm_FP_OvertBitmapCallback
 *  Description   : Event Handler for Overt bitmap callback, redisplay, or
 *                : cancel the whole thing.
 *
 *  Parameters    : void *payload   IN
 *
 *  Changes       : f_fingerprint_status
 *
 *  Returns       : void
 *
 ******************************************************************************/
void ActionCasm_FP_OvertBitmapCallback(void *payload)
{
    ULONG *alarm_id = (ULONG *)payload;

    if((fingerprint_alarm_tag == *alarm_id) &&
        /**** not applicable when in IAPP ***
        (!IsInteractiveAppRunning()) &&
        ****/
        (f_fingerprint_status == FINGERPRINT_PREEMPTED) &&
        (OvertGenerateDisplay(&f_fp_params) == OK))
    {
        f_fingerprint_status = FINGERPRINT_DISPLAYED;
    }
}

/******************************************************************************
 *
 *                              CORE->Fingerprint Interface
 *
 ******************************************************************************/

/****************************************************************************
 *
 *  Function Name : CA_BitmapRemoved
 *  Description   : This function is called by the Screen Manager telling CASM
 *                : that the bitmap (tag) has been removed from the screen by a
 *                : higher priority area so we need to set a timer then retry
 *                : the display from the beginning of the sequence. what a
 *                : nightmare.
 *                : We will try a delay period of 0.5 seconds.
 *
 *  Parameters    : TAG tag   IN
 *
 *  Changes       :
 *
 *  Returns       : void
 *
 ******************************************************************************/
void CA_BitmapRemoved(TAG tag)
{
    TAG pld = tag;

    SendCasmEvent(CASM_EV_FP_BITMAP_REMOVED,
                  &pld,
                  sizeof(TAG));
}

/******************************************************************************
 *
 *                                  Covert Fingerprint Routines
 *
 ******************************************************************************/

/*******************************************************************************
 *
 *  Function Name : CovertDisplayFingerprint
 *  Description   : This function will initialte the Covert fingerprinting display
 *
 *  Parameters    : UBYTE *fp_params    IN
 *
 *  Changes       :
 *
 *  Returns       : int (status)
 *
 ******************************************************************************/
static int CovertDisplayFingerprint(UBYTE *fp_params)
{
    int status = NOT_OK;
    UBYTE *p_fp_params;
    COVERT_DATA covert_data;

    covert_data.display_tag = NULL;

    if((covert_data.t_fp_params = CORE_MAlloc(CovertGetBufferSize(fp_params))) != NULL)
    {
        if((p_fp_params = CORE_MLock(covert_data.t_fp_params)) != NULL)
        {
            USHORT bits_processed = 0;

            memcpy(p_fp_params,
                   fp_params,
                   CovertGetBufferSize(fp_params));

            covert_data.algorithm_id = ReadUbyte(p_fp_params, &bits_processed);

            covert_data.display_type = ReadUbyte(p_fp_params, &bits_processed);

            covert_data.num_of_bitmap_patterns = ReadUbyte(p_fp_params, &bits_processed);

            covert_data.offset_to_next_bitmap = bits_processed >> CA_BITS_TO_BYTES;
            covert_data.bitmaps_parsed = 0;

            CORE_MUnlock(covert_data.t_fp_params);
            status = SendCasmEvent(CASM_EV_FP_DISPLAY_COVERT, &covert_data, sizeof(covert_data));
            if(status == OS_NO_ERR)
            {
                status = OK;
            }
            else
            {
                status = NOT_OK;
            }
        }
    }
    else
    {
#ifndef ENABLE_NEW_FINGER_PRINT_HANDLING
        FingerprintCanceled(INVALID_PARAMETERS);
#endif
    }
    return(status);
}

/*******************************************************************************
 *
 *  Function Name : CovertGetBufferSize(UBYTE *fp_params)
 *  Description   : This function will calculate the length of the buffer
 *                : required to copy the verifier supplied data.
 *
 *  Parameters    : UBYTE *fp_params  IN
 *
 *  Changes       :
 *
 *  Returns       : ULONG - size of required buffer
 *
 ******************************************************************************/
static ULONG CovertGetBufferSize(UBYTE *p_fp_params)
{
    USHORT bits_processed;
    USHORT num_of_bitmaps;
    USHORT bitmap_data_length;
    USHORT i;

    bits_processed = (CA_NDS_FP_COVERT_ALGORITHM_ID_LEN +
                     CA_NDS_FP_COVERT_DISPLAY_TYPE_LEN) *
                     CA_BITS_IN_BYTE;


    num_of_bitmaps = ReadUbyte(p_fp_params, &bits_processed);

    for(i = 0; i < num_of_bitmaps; i++)
    {
        bits_processed += (CA_NDS_FP_COVERT_INTERVAL_OR_DURATION_LEN +
                          CA_NDS_FP_COVERT_START_POINT_LEN) *
                          CA_BITS_IN_BYTE;

        bitmap_data_length = ReadUbyte(p_fp_params, &bits_processed);

        bits_processed += (USHORT)(bitmap_data_length * CA_BITS_IN_BYTE);
    }

    return((ULONG)(bits_processed >> CA_BITS_TO_BYTES));
}

/*******************************************************************************
 *
 *  Function Name : CovertGenerateDisplay
 *  Description   : This function will initiate the covert display, selecting
 *                : the display type.
 *
 *  Parameters    : UBYTE *p_fp_params    IN
 *
 *  Changes       :
 *
 *  Returns       : int
 *
 ******************************************************************************/
static int CovertGenerateDisplay(UBYTE *p_fp_params)
{
    int status = OK;

    if(f_covert_data.bitmaps_parsed < f_covert_data.num_of_bitmap_patterns)
    {
        USHORT bits_processed = 0;
        UBYTE *p_new_fp_data;
        UBYTE interval_or_duration;
        UBYTE start_point;
        UBYTE data_length;
        TAG t_bitmap;
        UBYTE *p_bitmap;
        USHORT buffer_size = 0;

        p_new_fp_data = &p_fp_params[f_covert_data.offset_to_next_bitmap];

        interval_or_duration = ReadUbyte(p_new_fp_data, &bits_processed);
        start_point = ReadUbyte(p_new_fp_data, &bits_processed);
        data_length = ReadUbyte(p_new_fp_data, &bits_processed);


        buffer_size = sizeof(NDS_BITMAP_HEADER);

#ifdef FP_DEBUG
        CaInfo("CovertGenerateDisplay: Interval = %d,St_pt=%d, lengh=%d",interval_or_duration,
                                                                    start_point,data_length);
#endif

        switch(f_covert_data.display_type)
        {
            case DISPLAY_TYPE_ONE:
                buffer_size += data_length *
                               DISPLAY_TYPE_ONE_MULTIPLIER;
                break;

            case DISPLAY_TYPE_TWO:
                buffer_size += data_length *
                               DISPLAY_TYPE_TWO_MULTIPLIER;
                break;

            case DISPLAY_TYPE_THREE:
                buffer_size += data_length *
                               DISPLAY_TYPE_THREE_MULTIPLIER;
                break;
            default:
                status = NOT_OK;
                break;
        }

        if((status == OK) &&
           ((t_bitmap = CORE_MAlloc(buffer_size)) != NULL))
        {
            if((p_bitmap = CORE_MLock(t_bitmap)) != NULL)
            {
                UBYTE delay;
                BITMAP_PATTERN pattern;

                memset(p_bitmap,
                       0x00,
                       buffer_size);

                pattern.interval_or_duration = interval_or_duration;
                pattern.start_point = start_point;
                pattern.data_length = data_length;

                pattern.data = &p_new_fp_data[bits_processed >> CA_BITS_TO_BYTES];

                switch(f_covert_data.display_type)
                {
                    case DISPLAY_TYPE_ONE:
                        f_covert_data.display_tag = CovertGenerateDisplayOne(&pattern,
                                                                             p_bitmap);
                        break;

                    case DISPLAY_TYPE_TWO:
                        f_covert_data.display_tag = CovertGenerateDisplayTwo(&pattern,
                                                                             p_bitmap);
                        break;

                    case DISPLAY_TYPE_THREE:
                        f_covert_data.display_tag = CovertGenerateDisplayThree(&pattern,
                                                                               p_bitmap);
                        break;
                    default:
                        break;
                }
#ifndef   CI_SUPPORT
                if(NULL != f_covert_data.display_tag)
                {
#endif   /*! CI_SUPPORT */
                    if(f_covert_data.bitmaps_parsed == 0)
                    {
                        GetFrameTime(&delay);
                        delay = MS_TO_TICKS(delay);
                    }
                    else
                    {
                        switch(f_covert_data.display_type)
                        {
                            case DISPLAY_TYPE_THREE:
                               delay = (UBYTE)(pattern.interval_or_duration *
                                      CA_NDS_COVERT_COLOUR_DELAY_FACTOR);
                               break;
                            case DISPLAY_TYPE_ONE:
                            case DISPLAY_TYPE_TWO:
                            default:
                               delay = pattern.interval_or_duration;
                               break;
                        }
                    }
                    f_covert_data.alarm_id = (ULONG)CORE_SetAlarm(delay,
                                                              CovertDisplayCallback);

                    /* set the covert data offset to the next bitmap */
                    f_covert_data.bitmaps_parsed++;

                    f_covert_data.offset_to_next_bitmap = f_covert_data.offset_to_next_bitmap +
                                                      (bits_processed >> CA_BITS_TO_BYTES) +
                                                      data_length;
#ifdef FP_DEBUG
                    CaInfo("CovertGenerateDisplay: (if) alm_id=%d,bim_par=%d,off_to_next=%d",
                    f_covert_data.alarm_id,f_covert_data.bitmaps_parsed,f_covert_data.offset_to_next_bitmap);
#endif
#ifndef     CI_SUPPORT
                    /* Store the tag to the global object which will be used while exiting interative */
                    fingerprint_object = f_covert_data.display_tag;
                }
#endif    /*! CI_SUPPORT */
                CORE_MUnlock(t_bitmap);
            }

            CORE_MFree(t_bitmap);
        }
    }
    else
    {
        USHORT delay;
        /* there are no more bitmaps in the list
           so we have to wait for the delay, then
           restart the sequence */

        f_covert_data.bitmaps_parsed = 0;
        f_covert_data.offset_to_next_bitmap = CA_NDS_FP_COVERT_HEADER_LEN;

#ifndef ENABLE_NEW_FINGER_PRINT_HANDLING
        GetFingerprintDelay(f_covert_data.algorithm_id, &delay);
#endif

        /* convert the seconds delay into milliseconds */
        delay *= SECONDS_TO_MILLISECONDS;

        f_covert_data.alarm_id = (ULONG)CORE_SetAlarm((ULONG)MS_TO_TICKS(delay),
                                                      CovertDisplayCallback);
#ifdef FP_DEBUG
        CaInfo("CovertGenerateDisplay: (else) alm_id=%d,bim_par=%d,off_to_next=%d",
                            f_covert_data.alarm_id,f_covert_data.bitmaps_parsed,f_covert_data.offset_to_next_bitmap);
#endif

    }

    return(status);
}

/*******************************************************************************
 *
 *  Function Name : CovertGenerateDisplayOne
 *  Description   : This function will display the covert display type one bitmap
 *
 *  Parameters    : BITMAP_PATTERN *pattern   IN
 *                : UBYTE *p_bitmap           IN/OUT
 *
 *  Changes       :
 *
 *  Returns       : TAG - TAG of the bitmap displayed
 *
 ******************************************************************************/
static TAG CovertGenerateDisplayOne(BITMAP_PATTERN *pattern, UBYTE *p_bitmap)
{
    CovertGenerateHorizontalBWBitmap(pattern, p_bitmap);

    /* request Core to display bitmap */
    return(CORE_DisplayBitmap(pattern->start_point,
                              0,
                              p_bitmap));
}

/*******************************************************************************
 *
 *  Function Name : CovertGenerateDisplayTwo
 *  Description   : This function will display the covert display type two bitmap
 *
 *  Parameters    : BITMAP_PATTERN *pattern   IN
 *                : UBYTE *p_bitmap           IN/OUT
 *
 *  Changes       :
 *
 *  Returns       : TAG - TAG of the bitmap displayed
 *
 ******************************************************************************/
static TAG CovertGenerateDisplayTwo(BITMAP_PATTERN *pattern, UBYTE *p_bitmap)
{
    CovertGenerateVerticalBWBitmap(pattern, p_bitmap);

    /* request Core to display bitmap */
    if(CORE_DisplayBitmap(0,
                          pattern->start_point,
                          p_bitmap) != NULL)
    {
        return(CORE_DisplayBitmap(MAX_OSD_WIDTH,
                                  pattern->start_point,
                                  p_bitmap));
    }
    return(NULL);
}

/*******************************************************************************
 *
 *  Function Name : CovertGenerateDisplayThree
 *  Description   : This function will display the covert display type three
 *                : bitmap
 *
 *  Parameters    : BITMAP_PATTERN *pattern   IN
 *                : UBYTE *p_bitmap           IN/OUT
 *
 *  Changes       :
 *
 *  Returns       : TAG - TAG of the bitmap displayed
 *
 ******************************************************************************/
static TAG CovertGenerateDisplayThree(BITMAP_PATTERN *pattern, UBYTE *p_bitmap)
{
    CovertGenerateHorizontalColourBitmap(pattern, p_bitmap);

    /* request Core to display bitmap */
    return(CORE_DisplayBitmap((pattern->start_point % 4),
                              0,
                              p_bitmap));
}

/*******************************************************************************
 *
 *  Function Name : CovertDisplayTypeOneCallBack
 *  Description   : This is the timer callback function for display type one
 *                : it will either continue or restart the display sequence.
 *
 *  IMPORTANT     : THIS FUNCTION MUST ONLY POST A CASM EVENT, ANYTHING MORE
 *                : MAY SLOW THE RTC TASK!
 *
 *  Parameters    : HANDLE alarm_id   IN
 *
 *  Changes       : None.
 *
 *  Returns       : void
 *
 ******************************************************************************/
static void CovertDisplayCallback(HANDLE alarm_id)
{
    ULONG id = (ULONG)alarm_id;

    SendCasmEvent(CASM_EV_FP_COVERT_TIMER_ALARM,
                  &id,
                  sizeof(ULONG));
}

/*******************************************************************************
 *
 *  Function Name : CovertGenerateHorizontalBWBitmap
 *  Description   : This function will generate a covert black and white
 *                : horizontal bitmap for the BITMAP_PATTERN passed to it. The
 *                : bitmap will be of the NDS CA Bitmap form.
 *
 *  Parameters    : BITMAP_PATTERN *bitmap_pattern  IN
 *                : UBYTE *p_bitmap                 OUT
 *
 *  Changes       :
 *
 *  Returns       : void
 *
 ******************************************************************************/
static void CovertGenerateHorizontalBWBitmap(BITMAP_PATTERN *bitmap_pattern,
                                             UBYTE *p_bitmap)
{
    OSDYUVCOLOUR clut[16] = {  FP_WHITE, FP_BLACK,FP_TRANS, FP_TRANS,
                                           	FP_TRANS, FP_TRANS, FP_TRANS, FP_TRANS,
                                           	FP_TRANS, FP_TRANS, FP_TRANS, FP_TRANS,
                                           	FP_TRANS, FP_TRANS, FP_TRANS, FP_TRANS};

    USHORT bits_processed = 0;
    USHORT bitmap_data_length;
    USHORT offset_to_start_of_bitmap;
    UBYTE *p_1bpp_data;


    BitmapGenerateHeader(p_bitmap,
                         (0x0002),
                         (bitmap_pattern->data_length << CA_BITS_TO_BYTES),
                         (FP_2BPP_BITMAP | YUV_FLAG),  /*Upper nibble = nature of the bitmap lower nibble = color depth */
                         0x00,
                         (UBYTE *)&clut[0],
                         &bits_processed);


    p_1bpp_data = bitmap_pattern->data;

    /* expand the bitmap data to 2BPP rather than 1BPP */
    bitmap_data_length = bitmap_pattern->data_length;

    Expand1BBPto2BPP(&p_bitmap[bits_processed >> CA_BITS_TO_BYTES],
                     p_1bpp_data,
                     &bitmap_data_length);

    offset_to_start_of_bitmap = bits_processed >> CA_BITS_TO_BYTES;

    /* Duplicate the scan line */
    memcpy(&p_bitmap[offset_to_start_of_bitmap+bitmap_data_length],
           &(p_bitmap[offset_to_start_of_bitmap]),
           bitmap_data_length);


    /*
     * Perform runlength coding here if we use it
     */
}


/*******************************************************************************
 *
 *  Function Name : CovertGenerateVerticalBWBitmap
 *  Description   : This function will generate a covert black and white
 *                : vertical bitmap for the BITMAP_PATTERN passed to it. The
 *                : bitmap will be of the NDS CA Bitmap form.
 *
 *  Parameters    : BITMAP_PATTERN *bitmap_pattern  IN
 *                : UBYTE *p_bitmap                 OUT
 *
 *  Changes       :
 *
 *  Returns       : void
 *
 ******************************************************************************/
static void CovertGenerateVerticalBWBitmap(BITMAP_PATTERN *bitmap_pattern,
                                           UBYTE *p_bitmap)
{
    OSDYUVCOLOUR clut[16] = {  FP_WHITE, FP_BLACK,FP_TRANS, FP_TRANS,
                                           	FP_TRANS, FP_TRANS, FP_TRANS, FP_TRANS,
                                           	FP_TRANS, FP_TRANS, FP_TRANS, FP_TRANS,
                                           	FP_TRANS, FP_TRANS, FP_TRANS, FP_TRANS};
    USHORT bits_processed = 0;
    USHORT indx = 0;
    USHORT i;
    USHORT length = 1;
    UBYTE new_bytes[SIZE_OF_NEW_BYTES];

    /* multiply the length as it is representative
       of the raw data in 1bpp form not the actual bitmap */
    BitmapGenerateHeader(p_bitmap,
                         (bitmap_pattern->data_length * PIXELS_PER_BYTE_1BPP),
                         (0x0001),
                         (FP_2BPP_BITMAP | YUV_FLAG),  /*Upper nibble = nature of the bitmap lower nibble = color depth */
                         0x00,
                         (UBYTE *)&clut[0],
                         &bits_processed);

    /* expand the bitmap data to 2BPP rather than 1BPP
       and repeat each byte of 1bpp data 4 times */
    while(indx < bitmap_pattern->data_length)
    {
        length = 1;

        Expand1BBPto2BPP(&new_bytes[0], &bitmap_pattern->data[indx], &length);

        /* repeat each byte 4 times */
        for(i = 0; i < CA_VERTICAL_REPEAT_COUNT; i++)
        {
            p_bitmap[bits_processed >> CA_BITS_TO_BYTES] = new_bytes[0];
            bits_processed += CA_BITS_IN_BYTE;
            p_bitmap[bits_processed >> CA_BITS_TO_BYTES] = new_bytes[1];
            bits_processed += CA_BITS_IN_BYTE;
        }

        indx++;
    }

    /*
     * Perform runlength coding here if we use it
     */
}

/*******************************************************************************
 *
 *  Function Name : CovertGenerateHorizontalColourBitmap
 *  Description   : This function will generate a covert colour horizontal
 *                : bitmap for the BITMAP_PATTERN passed to it. The bitmap will
 *                : be of the NDS CA Bitmap form.
 *
 *  Parameters    : BITMAP_PATTERN *bitmap_pattern  IN
 *                : UBYTE *p_bitmap                 OUT
 *
 *  Changes       :
 *
 *  Returns       : void
 *
 ******************************************************************************/
static void CovertGenerateHorizontalColourBitmap(BITMAP_PATTERN *bitmap_pattern,
                                                 UBYTE *p_bitmap)
{
    OSDYUVCOLOUR clut[16] = {  FP_BLACK, FP_GREEN,FP_RED, FP_YELLOW,
                                       	FP_TRANS, FP_TRANS, FP_TRANS, FP_TRANS,
                                       	FP_TRANS, FP_TRANS, FP_TRANS, FP_TRANS,
                                       	FP_TRANS, FP_TRANS, FP_TRANS, FP_TRANS};
    USHORT bits_processed = 0;

    BitmapGenerateHeader(p_bitmap,
                         (0x0002),
                         (bitmap_pattern->data_length * PIXELS_PER_BYTE_2BPP),
                         (FP_2BPP_BITMAP | YUV_FLAG),  /*Upper nibble = nature of the bitmap lower nibble = color depth */
                         0x00,
                         (UBYTE *)&clut[0],
                         &bits_processed);
    /* cop the 2bpp data to the bitmap */
    memcpy(&p_bitmap[bits_processed >> CA_BITS_TO_BYTES],
           bitmap_pattern->data,
           bitmap_pattern->data_length);

    bits_processed += (USHORT)(bitmap_pattern->data_length * CA_BITS_IN_BYTE);

    /* duplicate the scan line */
    memcpy(&p_bitmap[bits_processed >> CA_BITS_TO_BYTES],
           bitmap_pattern->data,
           bitmap_pattern->data_length);

    /*
     * Perform runlength coding here if we use it
     */
}

/******************************************************************************
 *
 *                              Overt Fingerprinting Routines
 *
 *****************************************************************************/


/*******************************************************************************
 *
 *  Function Name : OvertGenerateDisplay
 *  Description   : This function will generate the display for the string
 *                : specified in the f_fp_params structure.
 *
 *  Parameters    : void
 *
 *  Changes       :
 *
 *  Returns       : int
 *
 ******************************************************************************/
#define CHAR_START_LINE 6
#define CHAR_PIXEL_HEIGHT 14
/*#define CHAR_PIXEL_HEIGHT 17*/
#define CHAR_PIXEL_WIDTH 13
/*#define CHAR_PIXEL_WIDTH 16*/
#define CHAR_WIDTH_IN_BYTES ((CHAR_PIXEL_WIDTH + 7) / 8)
static int OvertGenerateDisplay(FP_PARAMS *fp_params)
{
    BOOLEAN move_transparent_to_first_slot;
    int status = NOT_OK;
    USHORT xpos = GET_FP_USHORT(XPOS, fp_params->region_data);
    USHORT ypos = GET_FP_USHORT(YPOS, fp_params->region_data);
    USHORT text_x_offset = GET_FP_USHORT(TEXT_X_OFFSET, fp_params->region_data);
    USHORT text_y_offset = GET_FP_USHORT(TEXT_Y_OFFSET, fp_params->region_data);
    USHORT width = GET_FP_USHORT(WIDTH, fp_params->region_data);
    USHORT height = GET_FP_USHORT(HEIGHT, fp_params->region_data);

    USHORT i, line;
    USHORT bitmap_width_in_bytes, char_index, rounded_x_start;
    USHORT char_x_indent, char_y_indent;
    USHORT duration = GET_FP_USHORT(DURATION, fp_params);
    UBYTE text_colour, background_colour;

    TAG t_bitmap = NULL;
    TAG t_area = NULL;
    ULONG sizeof_bitmap;
    NDS_BITMAP_HEADER *nds_bitmap;
    UBYTE *p_bitmap;
#ifdef     CI_SUPPORT
    PL_CA_FP_MSG fp_msg_payload = {0, 0, 0, 0, FP_REMOVED};
#endif    /*CI_SUPPORT*/

    /* condition x_offset and region_width fields of fp_params */
    xpos &= ~0x07; /* round x_offset down nearest byte */
    width += 7;
    width &= ~0x07; /* round region_width up nearest byte */
    /*
     * also condition y_offset and region_height, because some drivers only
     * allow accept even y-coords.
     */
    ypos &= ~0x01; /* round down to nearest even coord.*/
    height++;
    height &= ~0x01; /* round up to nearest even coord. */

    /* get the size of the bitmap in bytes */
    bitmap_width_in_bytes = width >> 3; /* division by 8 */
#ifdef ENABLE_LP64_SUPPORT
    sizeof_bitmap = (uintptr_t)(height * bitmap_width_in_bytes);
#else
    sizeof_bitmap = height * bitmap_width_in_bytes;
#endif /*ENABLE_LP64_SUPPORT*/
    if(CORE_IsFullScreenOSD())
    {
        /* We are here, as epg has set the full screen osd state as TRUE !*/
        CancelFPTimerAndNotifyAPP();
        /* Set the status to 2, as this will be considered as preempted. */
        status = FINGERPRINT_PREEMPTED;
    }
   /* If native fp is enabled then casm shall always go for fp display */
    else if( (IsNativeFPEnabled()) || ((CORE_IsInteractiveAppRunning()) && !(CORE_IsFullScreenOSD())))
    {
       CreateAndSendObjectToAPP(fp_params);

       if(duration)
       {
          if(fingerprint_alarm_tag)
          {
             CORE_CancelAlarm((HANDLE)fingerprint_alarm_tag);
             fingerprint_alarm_tag = 0;
          }
          fingerprint_alarm_tag = (ULONG)CORE_SetAlarm(duration*TICKS_PER_SECOND,
                                                       OvertDisplayTimerAlarm);
       }

       status = OK;
    }
    else
    if ((t_bitmap = CORE_MAlloc(sizeof(NDS_BITMAP_HEADER) + sizeof_bitmap))
        != NULL)
    {
        if((p_bitmap = CORE_MLock(t_bitmap)) != NULL)
        {
            text_colour = GET_FP_UBYTE(TEXT_COLOUR, fp_params->region_data);
            if(text_colour == 0/*Transparent*/)
            {
                move_transparent_to_first_slot = TRUE;
            }
            else
            {
                move_transparent_to_first_slot = FALSE;
            }
            background_colour = GET_FP_UBYTE(BACKGROUND_COLOUR, fp_params->region_data);

            nds_bitmap = (NDS_BITMAP_HEADER *)p_bitmap;
            nds_bitmap->signature[0] = 'N';
            nds_bitmap->signature[1] = 'D';
            nds_bitmap->signature[2] = 'S';
            nds_bitmap->version = 1;
            nds_bitmap->width[0] = width >> 8;
            nds_bitmap->width[1] = width & 0xFF;
            nds_bitmap->height[0] = height >> 8;
            nds_bitmap->height[1] = height & 0xFF;
            nds_bitmap->flags = YUV_FLAG; /* 2 colours indexed with 1 bit per pixel */
            /* nds_bitmap->background = NOT USED; */

            if (f_clut_registered_flag)
            {
                if(move_transparent_to_first_slot)
                {/* Swap round colours.  We is logical NOT every single bit in the bitmap later */
                    memcpy(&nds_bitmap->colour_table[sizeof(OSDYUVCOLOUR)], &f_registered_fp_clut[background_colour],
                        sizeof(OSDYUVCOLOUR));
                    memcpy(nds_bitmap->colour_table, &f_registered_fp_clut[text_colour],
                        sizeof(OSDYUVCOLOUR));
                }
                else
                {
                    memcpy(nds_bitmap->colour_table, &f_registered_fp_clut[background_colour],
                        sizeof(OSDYUVCOLOUR));
                    memcpy(&nds_bitmap->colour_table[sizeof(OSDYUVCOLOUR)], &f_registered_fp_clut[text_colour],
                        sizeof(OSDYUVCOLOUR));
                }
                memcpy(&nds_bitmap->colour_table[sizeof(OSDYUVCOLOUR)*2], &f_registered_fp_clut[2], 14 * sizeof(OSDYUVCOLOUR));
            }
            else
            {
                if(move_transparent_to_first_slot)
                {/* Swap round colours.  We is logical NOT every single bit in the bitmap later */
                    memcpy(&nds_bitmap->colour_table[sizeof(OSDYUVCOLOUR)], &fingerprint_colour_lookup[background_colour],
                        sizeof(OSDYUVCOLOUR));
                    memcpy(nds_bitmap->colour_table, &fingerprint_colour_lookup[text_colour],
                        sizeof(OSDYUVCOLOUR));
                }
                else
                {
                    memcpy(nds_bitmap->colour_table, &fingerprint_colour_lookup[background_colour],
                        sizeof(OSDYUVCOLOUR));
                    memcpy(&nds_bitmap->colour_table[sizeof(OSDYUVCOLOUR)], &fingerprint_colour_lookup[text_colour],
                        sizeof(OSDYUVCOLOUR));
                }
                memcpy(&nds_bitmap->colour_table[sizeof(OSDYUVCOLOUR)*2], &fingerprint_colour_lookup[2], 14 * sizeof(OSDYUVCOLOUR));
            }


           /* zero will indx background colour unless we have to swap to move transparent to palette slot 0 */
            memset(&nds_bitmap[1], 0, sizeof_bitmap);

            char_y_indent = text_y_offset + CHAR_START_LINE;
            rounded_x_start = (text_x_offset + 4) / 8; /* bytes into bitmap */

            for (i = 0; ((i < MAX_TEXT_LENGTH) && (fp_params->text[i])) ; i++)
            {
                if (isxdigit(fp_params->text[i]))
                {
                    if (isdigit(fp_params->text[i]))
                    {
                        char_index = fp_params->text[i] - '0';
                    }
                    else
                    {
                        /* convert all alpha'a to uppercase */
                        char_index = 0x09 + (fp_params->text[i] & 0x0F);
                    }
                    if (char_y_indent <= height - CHAR_PIXEL_HEIGHT)
                    {
                        for (
                            line = 0;
                            line < CHAR_PIXEL_HEIGHT;
                            line++
                        )
                        {
                            char_x_indent = rounded_x_start + i * CHAR_WIDTH_IN_BYTES;
                            if (char_x_indent <= bitmap_width_in_bytes - CHAR_WIDTH_IN_BYTES)
                            {
#if 0 /* CHAR_WIDTH_IN_BYTES == 2 */
                                *(USHORT *)(((UBYTE *)&nds_bitmap[1]) + (line + char_y_indent) * bitmap_width_in_bytes + char_x_indent) =
                                    *(USHORT *)(fp_font[char_index] + line * CHAR_WIDTH_IN_BYTES);
#else
                                memcpy(((UBYTE *)&nds_bitmap[1]) + (line + char_y_indent) * bitmap_width_in_bytes + char_x_indent,
                                    fp_font[char_index] + line * CHAR_WIDTH_IN_BYTES,
                                    CHAR_WIDTH_IN_BYTES);
#endif
                            }
                        }
                    }
                }
            }

            if(move_transparent_to_first_slot)
            {/* We have to swap round colours to force transparent to the first
                palette slot.  Thus we have to swap the pixel values too... */
                UBYTE *btmp = (UBYTE *)&nds_bitmap[1];
                for(i = 0; i < sizeof_bitmap; i++)
                {
                    btmp[i] = ~btmp[i];
                }
            }

            if ((ULONG)(t_area = CORE_DisplayBitmap(xpos, ypos, p_bitmap)) > 1)
            {
                fingerprint_area_tag = t_area;
                /*value already assigned*/
                duration = GET_FP_USHORT(DURATION, fp_params);
                if(duration)
                {
                    if(fingerprint_alarm_tag)
                    {
                       CORE_CancelAlarm((HANDLE)fingerprint_alarm_tag);
                       fingerprint_alarm_tag = 0;
                    }
                    fingerprint_alarm_tag = (ULONG)CORE_SetAlarm(duration * TICKS_PER_SECOND,
                    OvertDisplayTimerAlarm);
                }
                status = OK;
#ifdef   CI_SUPPORT
                fp_msg_payload.x = GET_FP_USHORT(XPOS, fp_params->region_data);
                fp_msg_payload.y = GET_FP_USHORT(YPOS, fp_params->region_data);
                fp_msg_payload.width = GET_FP_USHORT(WIDTH, fp_params->region_data);
                fp_msg_payload.height = GET_FP_USHORT(HEIGHT, fp_params->region_data);
                fp_msg_payload.fp_display_status = FP_DISPLAYED;

            CORE_PostApplicationEvent( EV_CA_OVERT_FINGER_PRINT_DISPLAY_STATUS,
                                           &fp_msg_payload,
                                              sizeof(fp_msg_payload) );
#endif    /*CI_SUPPORT*/
            }
            else if ((ULONG)t_area > 0)/* failed to display fingerprint this time around => try later */
            {
                if(fingerprint_alarm_tag)
                {
                   CORE_CancelAlarm((HANDLE)fingerprint_alarm_tag);
                   fingerprint_alarm_tag = 0;
                }
                fingerprint_alarm_tag = (ULONG)CORE_SetAlarm(TICKS_PER_HALF_SECOND,
                    OvertDisplayCallback);
                status  = 2;
            }
            CORE_MUnlock(t_bitmap);
        }

        CORE_MFree(t_bitmap);
    }

    return(status);
}


/*******************************************************************************
 *
 *  Function Name : OvertGenerateDisplay
 *  Description   : This function will generate the display for the string
 *                : specified in the f_fp_params structure. This function
 *                  used by the core module to generate finger print string
 *                  and sent it to companion device.
 *
 *  Parameters    : input finger print data, output as string
 *
 *  Changes       :
 *
 *  Returns       : void
 *
 ******************************************************************************/

void CA_GetFprintDatainString(OVERT_FINGER_PRINT_INFO * ofp_info, char * dest_string)
{
    USHORT xpos = 0;
    USHORT ypos = 0;
    USHORT text_x_offset = 0;
    USHORT text_y_offset = 0;
    USHORT width = 0;
    USHORT height = 0;
    UBYTE text_colour = 0, background_colour = 0;


    if(dest_string != NULL)
    {

#ifdef  ENABLE_SAFEC_LIB_SUPPORT
                memset_s(dest_string,(rsize_t)MAX_APP_INFO_LENGTH, 0x00,(rsize_t)MAX_APP_INFO_LENGTH);
#else
                memset(dest_string,0x00,MAX_APP_INFO_LENGTH);
#endif /* ENABLE_SAFEC_LIB_SUPPORT */

        if(ofp_info->ofp_active == TRUE)
        {
            xpos = GET_FP_USHORT(XPOS, ofp_info->region_data);
            ypos = GET_FP_USHORT(YPOS, ofp_info->region_data);
            text_x_offset = GET_FP_USHORT(TEXT_X_OFFSET, ofp_info->region_data);
            text_y_offset = GET_FP_USHORT(TEXT_Y_OFFSET, ofp_info->region_data);
            width = GET_FP_USHORT(WIDTH, ofp_info->region_data);
            height = GET_FP_USHORT(HEIGHT, ofp_info->region_data);
            text_colour = GET_FP_UBYTE(TEXT_COLOUR, ofp_info->region_data);
            background_colour = GET_FP_UBYTE(BACKGROUND_COLOUR, ofp_info->region_data);

            sprintf(
                   dest_string,
                   "FP_IS_SHOW=%d,FP_TEXT=%s,FP_START_X=%d,FP_START_Y=%d,FP_TEXT_X_OFFSET=%d,FP_TEXT_Y_OFFSET=%d,FP_WIDTH=%d,FP_HEIGHT=%d,FP_FG_COLOR=%d,FP_BG_COLOR=%d;",
                   ofp_info->ofp_active,
                   ofp_info->text,
                   xpos,
                   ypos,
                   text_x_offset,
                   text_y_offset,
                   width,
                   height,
                   text_colour,
                   background_colour);
        }
        else
        {
            sprintf(
                   dest_string,
                   "FP_IS_SHOW=%d;",
                   ofp_info->ofp_active);

        }
    }

}



/*******************************************************************************
 *
 *  Function Name : OvertDisplayTimerAlarm
 *  Description   : This function will handle the covert callback function by
 *                : clearing the current bitmaps, and informing the verifier of
 *                : this.
 *
 *  IMPORTANT     : THIS FUNCTION MUST ONLY POST A CASM EVENT, ANYTHING MORE
 *                : MAY SLOW THE RTC TASK!
 *
 *  Parameters    : HANDLE alarm_id   IN
 *
 *  Changes       :
 *
 *  Returns       : void
 *
 ******************************************************************************/
static void OvertDisplayTimerAlarm(HANDLE alarm_id)
{
    ULONG id = (ULONG)alarm_id;

    SendCasmEvent(CASM_EV_FP_OVERT_TIMER_ALARM,
                  &id,
                  sizeof(HANDLE));
}

/*******************************************************************************
 *
 *  Function Name : OvertDisplayCallback
 *  Description   : Callback from RtcTask for Overt fingerprinting.
 *
 *  IMPORTANT     : THIS FUNCTION MUST ONLY POST A CASM EVENT, ANYTHING MORE
 *                : MAY SLOW THE RTC TASK!
 *
 *  Parameters    : HANDLE alarm_id   IN
 *
 *  Changes       : None.
 *
 *  Returns       : void
 *
 ******************************************************************************/
static void OvertDisplayCallback(HANDLE alarm_id)
{
    ULONG id = (ULONG)alarm_id;

    SendCasmEvent(CASM_EV_FP_OVERT_PREEMPTED,
                  &id,
                  sizeof(ULONG));
}

/****************************************************************************
 *
 *                          Bitmap Manipulation Routines
 *
 ***************************************************************************/

/****************************************************************************
 *
 *  Function Name : Expand1BBPto2BPP
 *  Description   : This function will expand a 1 bit per pixel raw data
 *                : stream to a two bits per pixel raw data stream
 *
 *  Parameters    : UBYTE *p_out_buffer         OUT
 *                : UBYTE *p_in_buffer          IN
 *                : USHORT *length_of_in_buffer IN/OUT
 *
 *  Changes       : inbytes
 *
 *  Returns       : void
 *
 ******************************************************************************/
static void Expand1BBPto2BPP(UBYTE *p_out_buffer,
                             UBYTE *p_in_buffer,
                             USHORT *length_of_in_buffer)
{
    USHORT in_offset = 0;
    USHORT out_offset = 0;
    USHORT bit = 0;
    UBYTE in_nibble;
    UBYTE out_val = 0x00;
    static const UBYTE in_nibble_mask[] = {0x08, 0x04, 0x02, 0x01};
    UBYTE rotate_mask;

    for(in_offset = 0; in_offset < length_of_in_buffer[0]; in_offset++)
    {
        out_val = 0x00;
        rotate_mask = 3;
        in_nibble = MSN(p_in_buffer[in_offset]);

        for(bit = 0; bit < CA_BITS_IN_NIBBLE; bit++)
        {
            out_val |= ((in_nibble & in_nibble_mask[bit]) << rotate_mask--);
        }

        WriteUbyte(p_out_buffer, &out_offset, out_val);

        /* reste all velues for the next nibble */
        out_val = 0x00;
        rotate_mask = 3;
        in_nibble = LSN(p_in_buffer[in_offset]);

        for(bit = 0; bit < CA_BITS_IN_NIBBLE; bit++)
        {
            out_val |= ((in_nibble & in_nibble_mask[bit]) << rotate_mask--);
        }

        WriteUbyte(p_out_buffer, &out_offset, out_val);
    }

    length_of_in_buffer[0] *= CA_NDS_TWO_BITS_PER_PIXEL;
}

/*******************************************************************************
 *
 *  Function Name : BitmapGenerateHeader
 *  Description   : This function will generate the bitmap header structure for
 *                : NDS Version 01 bitmaps. The structure is written to
 *                : *p_bitmap and *bits_processed is increased by the length of
 *                : the bitmap header
 *
 *  Parameters    : UBYTE *p_bitmap         IN/OUT
 *                : USHORT height           IN
 *                : USHORT width            IN
 *                : UBYTE flags             IN
 *                : UBYTE transp_colour     IN
 *                : UBYTE *clut             IN
 *                : USHORT *bits_processed  IN/OUT
 *
 *  Changes       : bits_processed
 *                : p_bitmap
 *
 *  Returns       : void
 *
 ******************************************************************************/
static void BitmapGenerateHeader(UBYTE *p_bitmap, USHORT height, USHORT width,
    UBYTE flags, UBYTE transp_colour, UBYTE *clut, USHORT *bits_processed)
{
        NDS_BITMAP_HEADER *nds_bitmap;

        transp_colour = transp_colour;

        nds_bitmap = (NDS_BITMAP_HEADER *)(void*)p_bitmap;
        nds_bitmap->signature[0] = 'N';
        nds_bitmap->signature[1] = 'D';
        nds_bitmap->signature[2] = 'S';
        nds_bitmap->version = 1;
        nds_bitmap->width[0] = width >> 8;
        nds_bitmap->width[1] = width & 0xFF;
        nds_bitmap->height[0] = height >> 8;
        nds_bitmap->height[1] = height & 0xFF;
        nds_bitmap->flags = flags;
        /* nds_bitmap->background = 1;
        nds_bitmap->align_unused = 0; */
        memcpy(nds_bitmap->colour_table,clut,16*sizeof(OSDYUVCOLOUR));
        (*bits_processed) +=  (sizeof(NDS_BITMAP_HEADER) * CA_BITS_IN_BYTE);
}


/********************** Functions for Inter.app *****************************/

/****************************************************************************
 *
 *  Function Name : GetUlongFromBitstream
 *  Description   : This function takes a bit field from array of bytes
 *                : and converts it to a unsigned long.
 *
 *  Parameters    : BITFIELD                     IN
 *                :      .bitoffset offset of bit field in string
 *                :      .bitlength lenght of the bit field to be exacted.
 *
 *  Changes       : none
 *
 *  Returns       : bits requested as a unsigned long
 ******************************************************************************/
ULONG GetUlongFromBitstream(BITFIELD field, UBYTE * fp_params)
{
    ULONG temp;

    UBYTE shifts, byteoffset = field.bitoffset / 8;

    /* Get the four bytes starting from the one with the first bit. */
    temp = (ULONG)fp_params[byteoffset  ] * 256UL * 256UL * 256UL +
           (ULONG)fp_params[byteoffset+1] * 256UL * 256UL +
           (ULONG)fp_params[byteoffset+2] * 256UL +
           (ULONG)fp_params[byteoffset+3];

    shifts = (field.bitoffset%8)+field.bitlength;

    /* Shift it left till the first bit is at bit0. */
    temp = temp >> (32 - shifts);

    /* Remove the remaining bits at the top. */
    temp = temp &  (0xFFFFFFFFUL >> (32 - field.bitlength));

    return temp;
}

/****************************************************************************
 *
 *  Function Name : ActionCasm_ChangeInteractiveState
 *  Description   : This handles the change of interactive state and updates
 *                  the fingerprint display as a result.
 *
 *  Parameters    : state - the new interactive state
 *
 *  Changes       : none
 *
 *  Returns       : none
 ******************************************************************************/
void ActionCasm_ChangeInteractiveState(BOOLEAN * state)
{
      BOOLEAN interactiveapprunning = *state;
      BOOLEAN fingerprintactive     = (f_fingerprint_status!=NO_FINGERPRINT);
      BOOLEAN fingerprintdisplayed  = (((ULONG)fingerprint_area_tag) > 1);


      /* Active fingerprint and inter.app just started. */
      if( interactiveapprunning  && fingerprintactive )
      {
          CORE_ClearBitmap( fingerprint_area_tag );

          fingerprint_area_tag = NULL;

          /* If the fingerprint is not displayed there will be a timer event
             with in 500ms to display it. */
          if( fingerprintdisplayed )
          {
            CreateAndSendObjectToAPP(&f_fp_params);
          }
      }

      /* Active fingerprint and inter.app just ended. */
#ifdef   CI_SUPPORT
      if( !interactiveapprunning && fingerprintactive )
#else
      if( !interactiveapprunning && fingerprintactive && (NULL != fingerprint_object))
#endif   /*CI_SUPPORT*/
      {
          if(FP_OVERT == fp_type)
          {
              /* Remove the fingerprint object if we still own it. */
              SendCancelFPToApp(fingerprint_object);

              /* restart the overt fingerprinting */
              if(OvertGenerateDisplay(&f_fp_params) == OK)
                f_fingerprint_status = FINGERPRINT_DISPLAYED;
              else
                f_fingerprint_status = FINGERPRINT_PREEMPTED;
          }
      }
}

/****************************************************************************
 *  CQ795489
 *  Function Name : ActionCasm_ChangeInFullScreenState
 *  Description   : This handles the change of epg screen state and updates
 *                  the fingerprint display as a result.
 *
 *  Parameters    : state - the new full screen epg state
 *
 *  Changes       : none
 *
 *  Returns       : none
 ******************************************************************************/
void ActionCasm_ChangeInFullScreenState(BOOLEAN * state)
{
     if((f_fingerprint_status == FINGERPRINT_DISPLAYED) && (TRUE == *state ))
     {
         /* Blindly cancel the FP timer here.!
          * And notify APP to cancel FP*/
         CancelFPTimerAndNotifyAPP();
     }
     else if(FALSE == *state)
     {
        /* On full screen video display the finger print.send
         * object to application, only if it is preempted earlier.*/
        if((f_fingerprint_status == FINGERPRINT_PREEMPTED) &&
         (OvertGenerateDisplay(&f_fp_params) == OK))
        {
            f_fingerprint_status = FINGERPRINT_DISPLAYED;
        }
     }
}

/****************************************************************************
 *  CQ795489
 *  Function Name : CancelFPTimerAndNotifyAPP
 *  Description   : This cancels the timer and sends notification to application
 *
 *  Parameters    : none
 *
 *  Changes       : none
 *
 *  Returns       : none
 ******************************************************************************/
static void CancelFPTimerAndNotifyAPP(void)
{
    if((fingerprint_alarm_tag) && (NULL != fingerprint_object))
    {
       /* Remove the fingerprint object if we still own it. */
      SendCancelFPToApp(fingerprint_object);

      CORE_CancelAlarm((HANDLE)fingerprint_alarm_tag);
      f_fingerprint_status = FINGERPRINT_PREEMPTED;
      fingerprint_alarm_tag = 0;
    }
}

/****************************************************************************
 *  Function Name : CancelFPTimer
 *  Description   : This cancels the FP timer
 *  Parameters    : none
 *
 *  Changes       : none
 *
 *  Returns       : none
 ******************************************************************************/
void CancelFPTimer(void)
{
    if(fingerprint_alarm_tag)
    {
      CASM_DBG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE, "CancelFPTimer", "CORE_CancelAlarm"));
      CORE_CancelAlarm((HANDLE)fingerprint_alarm_tag);
      fingerprint_alarm_tag = 0;
    }
}

/****************************************************************************
 *
 *  Function Name : SendCancelFPToApp
 *  Description   : Sends the cancel message to the app for a given object.
 *
 *  Parameters    : fingerprint_object - object to remove from app display.
 *
 *  Changes       : none
 *
 *  Returns       : none
 ******************************************************************************/
void SendCancelFPToApp(TAG fingerprint_obj)
{
    CORE_GuiRemoveGraphicObject(fingerprint_obj);
}

/****************************************************************************
 *
 *  Function Name : GraphicObjectDetailsFromParm
 *  Description   : This function unpacks data from the CA parameter string.
 *
 *  Parameters    : OUT xorg - pointer to x start of bitmap
 *                  OUT yorg - pointer to x start of bitmap
 *                  OUT width - pointer to width of bitmap
 *                  OUT height - pointer to height of bitmap
 *                  IN parms - bit packed data string from CA.
 *
 *  Changes       : none
 *
 *  Returns       : none
 ******************************************************************************/
void GraphicObjectDetailsFromParm( USHORT * xorg, USHORT * yorg,
                                   USHORT * width, USHORT * height,
                                   UBYTE * parms)
{
      *xorg = (USHORT)GetUlongFromBitstream(FP_XPos,      parms);
      *yorg = (USHORT)GetUlongFromBitstream(FP_YPos,      parms);

      *width   = (USHORT)GetUlongFromBitstream(FP_Width,  parms);
      *height  = (USHORT)GetUlongFromBitstream(FP_Height, parms);

      /* condition x_offset and region_width fields of fp_params */
      *xorg &= ~0x07; /* round x_offset down nearest byte */
    /* round region_width up nearest byte */
      *width = (*width+7) & ~0x07;

      /*
      * also condition y_offset and region_height, because some drivers only
      * allow accept even y-coords.
      */
      *yorg &= ~0x01; /* round down to nearest even coord.*/
      *height = (*height+1) & ~0x01; /* round up to nearest even coord. */
}

/****************************************************************************
 *
 *  Function Name : fill1BPPBitMap
 *  Description   : This take an empty bitmap and given a text string
 *                  fills it with a 1BPP bitmap of the text.
 *
 *  Parameters    : bitmap - area of bitmap to fill.
 *                  width - width of bitmap in pixels.
 *                  height - height of bitmap in pixels.
 *                  text_x_offset - x offset of text from upper-top bitmap
 *                  text_y_offset - y offset of text from upper-top bitmap
 *                  text - pointer to text string
 *                  text_length - text lenght including null terminator.
 *                  invert - flag to indicate whether the bitmap should be inverted.
 *
 *  Changes       : none
 *
 *  Returns       : none
 ******************************************************************************/
void fill1BPPBitMap(UBYTE * bitmap, USHORT width, USHORT height,
                    USHORT text_x_offset, USHORT text_y_offset,
                    UBYTE * text, USHORT text_length, BOOLEAN invert)
{
   UBYTE * charstart;
   USHORT * tempptr;
   USHORT char_index, i, char_x_indent, char_y_indent, rounded_x_start, line;
   USHORT bitmap_width_in_bytes = width / 8;
#ifdef ENABLE_LP64_SUPPORT
   memset(bitmap, 0, (size_t)(bitmap_width_in_bytes*height));
#else
   memset(bitmap, 0, bitmap_width_in_bytes*height);
#endif /* ENABLE_LP64_SUPPORT*/

   char_y_indent = text_y_offset + CHAR_START_LINE;
   rounded_x_start = (text_x_offset + 4) / 8; /* bytes into bitmap */

   for (i = 0; (text[i] != 0) && (i < text_length); i++)
   {
      if( isxdigit(text[i]) )
      {
         if( isdigit(text[i]) )
         {
           char_index = text[i] - '0';
         }
         else
         {
            /* convert all alpha'a to uppercase */
            char_index = 0x09 + (text[i] & 0x0F);
         }
      }
      else
      {
         char_index = 16; /* '?' - unknown character */
      }

      char_x_indent = rounded_x_start + i * CHAR_WIDTH_IN_BYTES;

      if( (char_y_indent <= (height-CHAR_PIXEL_HEIGHT)) &&
          (char_x_indent <= (bitmap_width_in_bytes-CHAR_WIDTH_IN_BYTES)) )
       {
          charstart = bitmap + char_x_indent+
                         char_y_indent * bitmap_width_in_bytes;

          for (line = 0; line < CHAR_PIXEL_HEIGHT; line++)
          {
              memcpy(charstart+line*bitmap_width_in_bytes,
                     fp_font[char_index]+line*CHAR_WIDTH_IN_BYTES,
                     CHAR_WIDTH_IN_BYTES);
          }
       }
   }

   if(invert)
   {
       /* There must be an even number of bytes 'cos of alignment.*/
       tempptr = (USHORT *)bitmap;

       for(i = 0; i < (bitmap_width_in_bytes*height)/2; i++)
       {
          *tempptr = ~(*tempptr);
          tempptr++;
       }
   }
}

/****************************************************************************
 *
 *  Function Name : CreateAndSendObjectToAPP
 *  Description   : This function takes the CA data already stored in f_fp_params
 *                  and produced a graphic object to send to the app.
 *                  This is dispatched to the app.
 *
 *  Parameters    : none
 *
 *  Changes       : none
 *
 *  Returns       : none
 *
 ******************************************************************************/
void CreateAndSendObjectToAPP(FP_PARAMS *fp_params)
{
   TAG t_bitmap;
   UBYTE * bitmap;
   USHORT parms[4];
   USHORT width, height, xoffset, yoffset;

   UBYTE text_colour_index = (UBYTE)GetUlongFromBitstream(FP_TextColour, fp_params->region_data);
   UBYTE background_colour_index = (UBYTE)GetUlongFromBitstream(FP_BGColour,  fp_params->region_data);
   UBYTE text_xoffset = (UBYTE)GetUlongFromBitstream(FP_TextXPos, fp_params->region_data);
   UBYTE text_yoffset = (UBYTE)GetUlongFromBitstream(FP_TextYPos,  fp_params->region_data);
   UBYTE fp_scroll = (UBYTE)GetUlongFromBitstream(FP_Scroll, fp_params->region_data);
   OSDYUVCOLOUR text_colour = {0}, background_colour = {0};

   fp_scroll = fp_scroll && IsScrollFPEnabled();
#ifdef FP_DEBUG
   CaInfo("CreateAndSendObjectToAPP: fp_scroll = %d",fp_scroll);
#endif
   GraphicObjectDetailsFromParm( &xoffset, &yoffset, &width, &height, fp_params->region_data);

   parms[0] = width;
   parms[1] = height;
   parms[2] = xoffset;
   parms[3] = yoffset;

   /* Create an object using CA parameters. */
#ifdef ENABLE_ANDROID_SUPPORT
    PostFPDataToAndroid(fp_params->text, xoffset, yoffset, width, height, text_colour_index, background_colour_index);
#else
   CORE_GuiAddSimpleGraphicObjectToListFromParms(&fingerprint_object, parms, fp_scroll, &f_fp_anim_props);

   t_bitmap = CORE_GuiGetGraphicObjectMemory(fingerprint_object);

   /* CORE_MLock should handle bad errors. */
   if((bitmap = CORE_MLock(t_bitmap)) != NULL)
   {    /*Currently using FP_BLUE as the default bag color and FP_WHITE as the default text color. This can be
        changed to client config in future if needed*/
#ifdef FP_DEBUG
        CaInfo("CreateAndSendObjectToAPP: BG color index = %d, Text color index = %d \n",
            background_colour_index, text_colour_index);
#endif
        if (f_clut_registered_flag)
        {
            if (background_colour_index < f_fp_registered_clut_depth)
            {
                background_colour = f_registered_fp_clut[background_colour_index];
            }
            else
            {
                background_colour = (OSDYUVCOLOUR)FP_BLUE;
            }
            if (text_colour_index < f_fp_registered_clut_depth)
            {
                text_colour = f_registered_fp_clut[text_colour_index];
            }
            else
            {
                text_colour = (OSDYUVCOLOUR)FP_WHITE;
            }
        }
        else
        {
            if (background_colour_index < FP_DEFAULT_COLOR_DEPTH)
            {
                background_colour = fingerprint_colour_lookup[background_colour_index];
            }
            else
            {
                background_colour = (OSDYUVCOLOUR)FP_BLUE;
            }
            if (text_colour_index < FP_DEFAULT_COLOR_DEPTH)
            {
                text_colour = fingerprint_colour_lookup[text_colour_index];
            }
            else
            {
                text_colour = (OSDYUVCOLOUR)FP_WHITE;
            }
        }

        memcpy(bitmap, &background_colour,
              sizeof(OSDYUVCOLOUR));
        memcpy(bitmap+sizeof(OSDYUVCOLOUR), &text_colour,
              sizeof(OSDYUVCOLOUR));

        bitmap += 2*sizeof(OSDYUVCOLOUR);

        fill1BPPBitMap( bitmap, width, height, text_xoffset, text_yoffset,
                      fp_params->text, fp_params->text_length, FALSE );

        CORE_MUnlock(t_bitmap);
   }

   /* Send message to app.*/
   CORE_GuiDisplayGraphicObject(fingerprint_object);
#endif
}

/*******************************************************************************
 *
 *  Function Name : CaRegisterCLUT
 *  Description   : This function will registers the CLUT for Overt FP display.
 *                :
 *  Parameters    : overt_fp_clut - pointer to the CLUT.
 *                	fp_clut_color_depth - size of the CLUT
 *  Changes       : None
 *
 *  Returns       : GCA_OK - if successful
 *                  GCA_INVALID_PARAMETERS - if NULL pointer is passsed
 ******************************************************************************/
GCA_STATUS CaRegisterCLUT(const OSDYUVCOLOUR *overt_fp_clut, UBYTE fp_clut_color_depth)
{
    GCA_STATUS status;

    if (overt_fp_clut != NULL && fp_clut_color_depth <= FP_CLUT_TWO_FIFTY_FIVE_COLORS)
    {
        memcpy(f_registered_fp_clut, overt_fp_clut, fp_clut_color_depth * sizeof(OSDYUVCOLOUR));
        f_clut_registered_flag = TRUE;
        f_fp_registered_clut_depth = fp_clut_color_depth;
        status = GCA_OK;
    }
    else
    {
        status = GCA_INVALID_PARAMETERS;
    }

    return status;
}
GCA_STATUS APISetFPAnimProperties(FP_ANIM_PROPS *fp_anim_props)
{
    CASM_DBG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE, "APISetFPAnimProperties", "anim_duration = %d start(%d,%d) end(%d,%d)",
        fp_anim_props->anim_duration, fp_anim_props->start_pos.xPos, fp_anim_props->start_pos.yPos, fp_anim_props->end_pos.xPos,
        fp_anim_props->end_pos.yPos));
    f_fp_anim_props.anim_duration = fp_anim_props->anim_duration;
    f_fp_anim_props.start_pos.xPos = fp_anim_props->start_pos.xPos;
    f_fp_anim_props.start_pos.yPos = fp_anim_props->start_pos.yPos;
    f_fp_anim_props.end_pos.xPos = fp_anim_props->end_pos.xPos;
    f_fp_anim_props.end_pos.yPos = fp_anim_props->end_pos.yPos;
    f_fp_anim_props.width = fp_anim_props->width;
    f_fp_anim_props.height = fp_anim_props->height;
    f_fp_scroll_config_available = TRUE;
    return GCA_OK;
}
/*******************************************************************************
 *
 *  Function Name : IsScrollFPEnabled
 *  Description   : Function checks scroll FP feature enable status based on
 *                  whether FP animation properties are set or not.
 *                :
 *  Parameters    : None.
 *
 *  Changes       : None
 *
 *  Returns       : TRUE - if feature is enabled
 *                	FALSE - if feature is not enabled.
 ******************************************************************************/
BOOLEAN IsScrollFPEnabled(void)
{
    return f_fp_scroll_config_available;
}

/*******************************************************************************
 *
 *  Function Name : IsNativeFPEnabled
 *  Description   : Function check native FP feature enable status.
 *                :
 *  Parameters    : None.
 *
 *  Changes       : None
 *
 *  Returns       : TRUE - if feature is enabled
 *                	FALSE - if feature is not enabled.
 ******************************************************************************/
static BOOLEAN IsNativeFPEnabled(void)
{
    BOOLEAN enabled;
#ifdef ENABLE_NATIVE_FP_SUPPORT
    enabled = TRUE;
#else
    enabled = FALSE;
#endif
    return enabled;
}

#ifdef CI_SUPPORT
/***********************************************************************
 *
 *    Function: CA_MSG_Store
 *
 *    Inputs:  buffer    buffer to use
 *             event     event number for message
 *             msgptr    pointer to message
 *             msgsize   message size to store
 *
 *    Discription: Stores (and allocations memory for) the given message.
 *
 *    Returns: none
 *
 ***********************************************************************/
void CA_MSG_Store(CA_MSG_BUFFER_TYPE buffer, ULONG event, void * msgptr, ULONG msgsize)
{
    TAG tag;
    void * ptr = NULL;

    /* Buffer too small (or first time), so create a new one... */
    if( (CaOsdMessage[buffer].maxsize < msgsize) ||
        (CaOsdMessage[buffer].maxsize == 0) )
    {
       if(CaOsdMessage[buffer].cmmtag != NULL)
       {
          CORE_MFree(CaOsdMessage[buffer].cmmtag);
       }

       tag = CORE_MAlloc(msgsize);
       CaOsdMessage[buffer].cmmtag = tag;
       CaOsdMessage[buffer].maxsize = msgsize;
    }
    else
    {
       tag = CaOsdMessage[buffer].cmmtag;
    }

    if(tag != NULL)
    {
        ptr = CORE_MLock(tag);
        if(ptr != NULL)
        {
            memcpy(ptr, msgptr, msgsize);
            CORE_MUnlock(tag);

            CaOsdMessage[buffer].event = event;
            CaOsdMessage[buffer].size = msgsize;
            CaOsdMessage[buffer].valid = 1;

            f_lastCaOsdMessage = buffer;
        }
    }
}

/***********************************************************************
 *
 *    Function: CA_MSG_Send
 *
 *    Inputs: buffer         buffer to use
 *
 *    Discription: Sends the message in the message store.
 *
 *    Returns: none
 *
 ***********************************************************************/
void CA_MSG_Send(CA_MSG_BUFFER_TYPE buffer)
{
    void * ptr = NULL;

    if( CA_MSG_Present(buffer) )
    {
        ptr = CORE_MLock(CaOsdMessage[buffer].cmmtag);
        if(ptr != NULL)
        {
            CORE_PostApplicationEvent( CaOsdMessage[buffer].event, ptr,
                                       CaOsdMessage[buffer].size );

            CORE_MUnlock(ptr);
        }
    }
}

/***********************************************************************
 *
 *    Function:
 *
 *    Inputs: buffer         buffer to use
 *
 *    Discription: Destroy any message stored and reset the message
 *                 structure.
 *
 *    Returns: none
 *
 ***********************************************************************/
void CA_MSG_Null(CA_MSG_BUFFER_TYPE buffer)
{
    if( CA_MSG_Present(buffer) )
    {
        CaOsdMessage[buffer].event = 0;
        CaOsdMessage[buffer].valid = 0;
        CaOsdMessage[buffer].size = 0;
    }
}

/***********************************************************************
 *
 *    Function:CA_MSG_Present
 *
 *    Inputs: buffer         buffer to use
 *
 *    Discription: Test to see if the store contains a valid message.
 *
 *    Returns: int
 *
 ***********************************************************************/
SHORT CA_MSG_Present(CA_MSG_BUFFER_TYPE buffer)
{
    return (CaOsdMessage[buffer].valid != 0);
}
/***********************************************************************
 *
 *    Function:CA_FingerPrintActive
 *
 *    Inputs: none
 *
 *    Discription: Test to see if a fingerprint is being displayed.
 *
 *    Returns: BOOLEAN
 *
 ***********************************************************************/
BOOLEAN CA_FingerPrintActive(void)
{
    return (f_fingerprint_status != NO_FINGERPRINT);
}
#endif   /*CI_SUPPORT*/

#ifdef COVERT_FP_EX
/***********************************************************************
 *
 *
 *  Function Name : CovertfpDisplay
 *  Description   : This function is called to render FP.
 *                  This funtion is executed under Verifier task , hence critical data fp_request_state
                    is protected , other members are dependent on fp_request_state
                    In order to keep critical region small and avoid other operations
                    fp_request_state alone is protcted, other COVERT_FP_DISPLAY_REQUEST members
                    are not shared across threds and also they are dependednt/controlled through fp_request_state
                    If already CASM_EV_HD_FP_DISPLAY_COVERT was sent , but event is yet to be executed
                    by CASM than update the same slot with new data , since latest data need to be shown.
                    If previous CFP is being displayed, new CFP request comes.
                    Update data in FREE slot and send CASM_EV_HD_FP_DISPLAY_COVERT event.
 *
 *  Parameters    : IN :
 *                  property_length --> length of the payload buffer
                    property_buf --> payload buffer with FP data
 *                : OUT
                    response_length --> unused
                    response_buf --> unused
 *  Returns       : NDS_STATUS
 *
 ***********************************************************************/
NDS_STATUS CovertfpDisplay(int property_length,unsigned char * property_buf,int *response_length,unsigned char *response_buf)
{
    NDS_STATUS rc = OK;
    OS_STATUS os_status = OS_NO_ERR;
    COVERT_FP_DISPLAY_REQUEST *display_request_slot;
    UBYTE err = 0;
    CASM_DBG((CORE_SEVERITY_LEVEL_API, INS_FILE_LINE, "CovertfpDisplay", "ENTER CovertfpDisplay"));
    *response_length = 0;
    if(property_length > COV_FP_MAX_MEMORY_FOR_1280_PIXEL)
    {
        rc = NOT_OK;
        CASM_DBG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, "CovertfpDisplay", " CovertfpDisplay Input Data is more than allocated memory :rc =%d",rc));
        return rc;
    }
    /* Check if lock is created , if not return error , since CFP is handled 
        between CASM and VF task and sempahore is to protect shared data */
    if(f_covert_fp_lock == NULL)
    {
        rc = NOT_OK;
        CASM_DBG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, "CovertfpDisplay", " CovertfpDisplay invalid f_covert_fp_lock :rc =%d",rc));
        return rc;
    }
    OSSemPend(f_covert_fp_lock, 0, (UBYTE *) &err);
    if(f_enable_covert_fp == FALSE)
    {
        CASM_DBG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, "CovertfpDisplay", " CovertfpDisplay f_enable_covert_fp : %d rc =%d", f_enable_covert_fp, rc));
        OSSemPost(f_covert_fp_lock);
    }
    else
    {
        display_request_slot = CovertfpGetRequestSlot();
        memcpy(display_request_slot->property_buf, property_buf, property_length);
        display_request_slot->property_length = property_length;
        /*If CovertfpGetRequestSlot returns a slot with state as COVERT_FP_DISPLAY_REQUEST_SLOT_DATA_UPDATED 
        then overwrite the new data on same slot. No need to post event here as CASM is yet to handle
        the previous request posted. If CovertfpGetRequestSlot returns COVERT_FP_DISPLAY_REQUEST_SLOT_FREE, 
        then copy data and post event to CASM.
        Release the semaphore before posting , so in case of task switch on posting to CASM task,
        it gets the semaphore 
        */
        if(display_request_slot->fp_request_state == COVERT_FP_DISPLAY_REQUEST_SLOT_FREE)
        {
            display_request_slot->fp_request_state = COVERT_FP_DISPLAY_REQUEST_SLOT_DATA_UPDATED;
            OSSemPost(f_covert_fp_lock);
            os_status = OSQPostPayload(CASM_EV_QUEUE, CASM_EV_HD_FP_DISPLAY_COVERT,NULL, 0);
            if (os_status != OS_NO_ERR)
            {
                CASM_DBG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, "CovertfpDisplay", " CovertfpDisplay:OSQPostPayload failed os_status=%d",os_status));
                rc = NOT_OK;
            }
        }
        else
        {
            OSSemPost(f_covert_fp_lock);
        }
    }
    CASM_DBG((CORE_SEVERITY_LEVEL_API, INS_FILE_LINE, "CovertfpDisplay", "EXIT CovertfpDisplay rc=%d",rc));
    return rc;
}

/***********************************************************************
 *
 *
 *  Function Name : CovertfpGetRequestSlot
 *  Description   : This function checks if there is any slot .in COVERT_FP_DISPLAY_REQUEST_SLOT_DATA_UPDATED
 *                  If available
 *                     return the same , so latest CFP data is updated in same slot.
 *                  else
 *                     return a FREE slot
 *                  Search for COVERT_FP_DISPLAY_REQUEST_SLOT_DATA_UPDATED on priority through all slots,
                    so if CASM task has not yet consumed slot , it can be updated with new CFP data.
                    In case slot with COVERT_FP_DISPLAY_REQUEST_SLOT_DATA_UPDATED is not found 
                    then return COVERT_FP_DISPLAY_REQUEST_SLOT_FREE so request event can be sent.
                    If slot with COVERT_FP_DISPLAY_REQUEST_SLOT_DATA_UPDATED is found break the loop
                    since there is pending event and same event can show latest CFP.
 *  Parameters    : IN :
 *                  NONE
 *                : OUT
 *                  NONE
 *  Returns       : COVERT_FP_DISPLAY_REQUEST or NULL
 *
 ***********************************************************************/

static COVERT_FP_DISPLAY_REQUEST* CovertfpGetRequestSlot()
{
    USHORT slot_count = 0;
    COVERT_FP_DISPLAY_REQUEST *display_slot = NULL;
    do
    {
       /*Search for COVERT_FP_DISPLAY_REQUEST_SLOT_DATA_UPDATED on priority through all slots,
         so if CASM task has not yet consumed slot , it can be updated with new CFP data.
         In case slot with COVERT_FP_DISPLAY_REQUEST_SLOT_DATA_UPDATED is not found 
         then return COVERT_FP_DISPLAY_REQUEST_SLOT_FREE so request event can be sent.
         If slot with COVERT_FP_DISPLAY_REQUEST_SLOT_DATA_UPDATED is found break the loop
         since there is pending event and same event can show latest CFP.
       */
        if(cfp_display_request_slot[slot_count].fp_request_state == COVERT_FP_DISPLAY_REQUEST_SLOT_DATA_UPDATED)
        {
            display_slot = &cfp_display_request_slot[slot_count];
            break;
        }
        else if (cfp_display_request_slot[slot_count].fp_request_state == COVERT_FP_DISPLAY_REQUEST_SLOT_FREE)
        {
            display_slot = &cfp_display_request_slot[slot_count];
        }
        slot_count++;
    }while(slot_count < COV_FP_MAX_DISPLAY_REQUEST_COUNT);
    return display_slot;
}

/***********************************************************************
 *
 *
 *  Function Name : CovertfpGetSlotType
 *  Description   : This function returns slot depend on request slot_type.
 *
 *  Parameters    : IN :
 *                  slot_type
 *                : OUT
 *                  NONE
 *  Returns       : COVERT_FP_DISPLAY_REQUEST or NULL
 *
 ***********************************************************************/
static COVERT_FP_DISPLAY_REQUEST* CovertfpGetSlotType(UBYTE slot_type)
{
    USHORT slot_count = 0;
    COVERT_FP_DISPLAY_REQUEST *display_slot = NULL;
    do
    {
        if(cfp_display_request_slot[slot_count].fp_request_state == slot_type)
        {
            display_slot = &cfp_display_request_slot[slot_count];
            break;
        }
        slot_count++;
    }while(slot_count < COV_FP_MAX_DISPLAY_REQUEST_COUNT);
    return display_slot;
}
/***********************************************************************
 *
  *
 *  Function Name : ActionCovertfpDisplay
 *  Description   : This function is called to render FP under CASM Task.
 *                  Before first CFP is timed out , there can be request to show
 *                  new CFP , hence clear first CFP if it is already displayed
 *                  Move from UPDATE to DISPLAY if CFP display is successfull
 *                  Move from UPDATE to FREE if CFP display fails.
 *                  Since f_covert_fp_alarm_tag is accessed completley under CASM task
 *                  Protection is not required
 *
 *  Parameters    : IN :
 *                  payload for FP Data
 *                : OUT
                    NONE
 *  Returns       : NDS_STATUS
 *
 ***********************************************************************/
void ActionCovertfpDisplay(void *payload)
{
    NDS_STATUS rc = NOT_OK;
    COVERT_FP_DISPLAY_REQUEST *display_slot = NULL;
    UBYTE err = 0;

    CASM_DBG((CORE_SEVERITY_LEVEL_API, INS_FILE_LINE, "ActionCovertfpDisplay", "ENTER ActionCovertfpDisplay"));
    OSSemPend(f_covert_fp_lock, 0, (UBYTE *) &err);
    if(f_enable_covert_fp == FALSE)
    {
        CASM_DBG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, "ActionCovertfpDisplay", " f_enable_covert_fp : %d ", f_enable_covert_fp));
        OSSemPost(f_covert_fp_lock);
    }
    else
    {
        display_slot = CovertfpGetSlotType(COVERT_FP_DISPLAY_REQUEST_SLOT_DATA_DISPLAYED);
        if(display_slot)
        {
            //when a new request comes, existing CFP needs to be removed
            display_slot->fp_request_state = COVERT_FP_DISPLAY_REQUEST_SLOT_FREE;
        }
        display_slot = CovertfpGetSlotType(COVERT_FP_DISPLAY_REQUEST_SLOT_DATA_UPDATED);
        if(display_slot)
        {
            display_slot->fp_request_state = COVERT_FP_DISPLAY_REQUEST_SLOT_DATA_DISPLAYED;
        }
        OSSemPost(f_covert_fp_lock);
        /* Clear Alarm of existing CFP and start new alarm for new CFP */
        if(f_covert_fp_alarm_tag)
        {
            rc = CovertfpClear(); // Code duplication
            CORE_CancelAlarm(f_covert_fp_alarm_tag);
            f_covert_fp_alarm_tag = 0;
        }
        if(display_slot == NULL)
        {
            CASM_DBG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, "ActionCovertfpDisplay", "Invalid display Slot"));
            return rc;
        }
        rc = CovertfpRender (display_slot->property_length ,display_slot->property_buf); 
        if(rc == OK)
        {
            CovertfpStartTimer();
        }
        else
        {
            OSSemPend(f_covert_fp_lock, 0, (UBYTE *) &err);
            display_slot->fp_request_state = COVERT_FP_DISPLAY_REQUEST_SLOT_FREE;
            OSSemPost(f_covert_fp_lock);
        }
    }
    CASM_DBG((CORE_SEVERITY_LEVEL_API, INS_FILE_LINE, "ActionCovertfpDisplay", "EXIT ActionCovertfpDisplay "));
}

/***********************************************************************
 *
  *
 *  Function Name : CovertfpStartTimer
 *  Description   : This function is called to start timer
                     for a duration for which FP to be shown
*
 *  Parameters    : IN :
 *                  NONE
 *                : OUT
                    NONE
 *  Returns       : NDS_STATUS
 *
 ***********************************************************************/
static void  CovertfpStartTimer()
{
    USHORT fp_duration = 0;
    CASM_DBG((CORE_SEVERITY_LEVEL_API, INS_FILE_LINE, "CovertfpStartTimer", "ENTER  CovertfpDisplayTimerExpired "));
    fp_duration = CovertfpGetPresentationDuration();
    /* fp_duration is in unit of 10msec , ex:1 = 10ms , 3 =30 ms
       RTC 1 tick is 20ms , hence round it to multiple of 20ms and covert to RTC ticks*/
    fp_duration = fp_duration + ( fp_duration % 2);
    fp_duration = fp_duration /2 ;
    f_covert_fp_alarm_tag = (ULONG)CORE_SetAlarm(fp_duration, CovertfpDisplayTimerExpired);
    CASM_DBG((CORE_SEVERITY_LEVEL_API, INS_FILE_LINE, "CovertfpStartTimer", "EXIT  CovertfpDisplayTimerExpired fp_duration=%d ",fp_duration ));
}

/***********************************************************************
 *
  *
 *  Function Name : CovertfpDisplayTimerExpired
 *  Description   : This function is called on FP timer expiry.
 .                  Post to CASM task to handle expiry under CASM Task
*
 *  Parameters    : IN :
 *                  alarm_id
 *                : OUT
                    NONE
 *  Returns       : NONE
 *
 ***********************************************************************/
static void CovertfpDisplayTimerExpired(HANDLE alarm_id)
{
    ULONG id = (ULONG)alarm_id;
    CASM_DBG((CORE_SEVERITY_LEVEL_API, INS_FILE_LINE, "CovertfpDisplayTimerExpired", "ENTER CovertfpDisplayTimerAlarm "));
    SendCasmEvent(CASM_EV_HD_FP_COVERT_TIMER_ALARM,
                  &id,
                  sizeof(HANDLE));
   CASM_DBG((CORE_SEVERITY_LEVEL_API, INS_FILE_LINE, "CovertfpDisplayTimerExpired", "EXIT CovertfpDisplayTimerAlarm "));
}

/***********************************************************************
 *
  *
 *  Function Name : ActionCovertfpDisplayTimerExpired
 *  Description   : FP Timer has expired , clear FP Data
*
 *  Parameters    : IN :
 *                  NONE
 *                : OUT
                    NONE
 *  Returns       : NONE
 *
 ***********************************************************************/
void ActionCovertfpDisplayTimerExpired(void *payload)
{
    ULONG *alarm_id = (ULONG*)payload;
    COVERT_FP_DISPLAY_REQUEST *display_slot = NULL;
    UBYTE err = 0;
    NDS_STATUS rc = OK;
    CASM_DBG((CORE_SEVERITY_LEVEL_API, INS_FILE_LINE, "ActionCovertfpDisplayTimerExpired", "ENTER ActionCovertfpDisplayTimerExpired "));

    if(*alarm_id == f_covert_fp_alarm_tag)
    {
        f_covert_fp_alarm_tag = 0;
        OSSemPend(f_covert_fp_lock, 0, (UBYTE *) &err);
        display_slot = CovertfpGetSlotType(COVERT_FP_DISPLAY_REQUEST_SLOT_DATA_DISPLAYED);
        if(display_slot)
        {
            display_slot->fp_request_state = COVERT_FP_DISPLAY_REQUEST_SLOT_FREE;
        }
        OSSemPost(f_covert_fp_lock);
        if(display_slot)
        {
            rc = CovertfpClear();
        }
    }
    CASM_DBG((CORE_SEVERITY_LEVEL_API, INS_FILE_LINE, "ActionCovertfpDisplayTimerExpired", "EXIT ActionCovertfpDisplayTimerExpired f_covert_fp_alarm_tag=%d",f_covert_fp_alarm_tag));
}


/***********************************************************************
 *
 *
 *  Function Name : CovertfpInit
 *  Description   : Init CFP data members
*
 *  Parameters    : IN :
 *                  NONE
 *                : OUT
                    NONE
 *  Returns       : NONE
 *
 ***********************************************************************/

void CovertfpInit()
{
    USHORT slot_count = 0;

    do
    {
        cfp_display_request_slot[slot_count].property_length = 0;
        memset(&cfp_display_request_slot[slot_count].property_buf , 0 , COV_FP_MAX_MEMORY_FOR_1280_PIXEL );
        cfp_display_request_slot[slot_count].fp_request_state = COVERT_FP_DISPLAY_REQUEST_SLOT_FREE;
        f_covert_fp_alarm_tag = 0;
        slot_count++;
    }while(slot_count < COV_FP_MAX_DISPLAY_REQUEST_COUNT);
    f_covert_fp_lock = OSSemCreate(1);
    /* This check helps in debug mode if there is failure to create semaphore and because of which 
    there will be no CFP shown , since CFP works in multi thread env */
    if(f_covert_fp_lock == NULL)
    {
        CASM_DBG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, "CovertfpInit", "EXIT CovertfpInit failed to create f_covert_fp_lock"));
    }
}

/***********************************************************************
 *
  *
 *  Function Name : ActionCovertfpInputResolutionUpdate
 *  Description   : App resolution has changed , sync CFP to same resolution
*
 *  Parameters    : IN :
 *                  NONE
 *                : OUT
                    NONE
 *  Returns       : NONE
 *
 ***********************************************************************/
void ActionCovertfpInputResolutionUpdate()
{
    NDS_STATUS rc = OK;
    BOOLEAN res_change = NOT_OK;
    NDS_ULONG id_value = VOP_GRAPHICAL_LAYER_UPDATED;
    NDS_UBYTE input_data[] = {T008_GRAPHICAL_LAYER_DIMENSION_TAG,0x04,0x00,0x00,0x00,0x00};
    UBYTE output_data[4] = {0,0,0,0};
    NDS_ULONG out_data_len = 0;
    UBYTE err = 0;

    CASM_DBG((CORE_SEVERITY_LEVEL_API, INS_FILE_LINE, "ActionCovertfpInputResolutionUpdate", "ENTER ActionCovertfpInputResolutionUpdate "));
    OSSemPend(f_covert_fp_lock, 0, (UBYTE *) &err);
    if(f_enable_covert_fp == FALSE)
    {
        CASM_DBG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, "ActionCovertfpInputResolutionUpdate", " f_enable_covert_fp : %d ", f_enable_covert_fp));
        OSSemPost(f_covert_fp_lock);
    }
    else
    {
        OSSemPost(f_covert_fp_lock);
        rc = CovertfpInputResolutionUpdate(&res_change);
        if(res_change == OK)
        {
            rc = X_PerformVerifierOperation((NDS_ULONG)VOP_GRAPHICAL_LAYER_UPDATED,input_data,sizeof(input_data),NULL,&out_data_len);
        }
    }
    CASM_DBG((CORE_SEVERITY_LEVEL_API, INS_FILE_LINE, "ActionCovertfpInputResolutionUpdate", "EXIT ActionCovertfpInputResolutionUpdate res_change =%d rc=%d",res_change,rc));
}

/***********************************************************************
 *
 *
 *  Function Name : ActionEnableCovertFP
 *  Description   : This function is called by casm task to
 *                  suspend/resume the graphics activity for covertFP
 *
 *  Parameters    : IN : payload for FP Data
 *                : OUT : None
 *  Returns       : OK if success, NOT_OK if failure
 *
 ***********************************************************************/
int ActionEnableCovertFP(void *payload)
{
    USHORT slot_count = 0;
    NDS_STATUS rc = OK;
    UBYTE err = 0;
    CA_PL_ENABLE_COVERT_FP *pld_covert_fp = (CA_PL_ENABLE_COVERT_FP *)payload;

    CASM_DBG((CORE_SEVERITY_LEVEL_API, INS_FILE_LINE, "ActionEnableCovertFP", "ENTRY "));

    OSSemPend(f_covert_fp_lock, 0, (UBYTE *) &err);
    f_enable_covert_fp = pld_covert_fp->enable_covertfp;
    CASM_DBG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE, "ActionEnableCovertFP", "f_enable_covert_fp = %d",f_enable_covert_fp));

    if(f_enable_covert_fp == FALSE)
    {
        /* Clear all the FP slots */
        do
        {
            cfp_display_request_slot[slot_count].property_length = 0;
#ifdef  ENABLE_SAFEC_LIB_SUPPORT
            memset_s(&cfp_display_request_slot[slot_count].property_buf, (rsize_t)COV_FP_MAX_MEMORY_FOR_1280_PIXEL, 0, (rsize_t)COV_FP_MAX_MEMORY_FOR_1280_PIXEL);
#else
            memset(&cfp_display_request_slot[slot_count].property_buf , 0 , COV_FP_MAX_MEMORY_FOR_1280_PIXEL);
#endif /* ENABLE_SAFEC_LIB_SUPPORT */
            cfp_display_request_slot[slot_count].fp_request_state = COVERT_FP_DISPLAY_REQUEST_SLOT_FREE;
            slot_count++;
        }while(slot_count < COV_FP_MAX_DISPLAY_REQUEST_COUNT);

        OSSemPost(f_covert_fp_lock);

        /* Clear Alarm of existing CFP */
        if(f_covert_fp_alarm_tag)
        {
            rc = CovertfpClear();
            CASM_DBG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE, "ActionEnableCovertFP", "CovertfpClear status = %d",rc));
            CORE_CancelAlarm(f_covert_fp_alarm_tag);
            f_covert_fp_alarm_tag = 0;
        }

        /* Destroy graphics FP region */
        rc = CovertfpDestroy();
        CASM_DBG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE, "ActionEnableCovertFP", "CovertfpDestroy status = %d",rc));
    }
    else
    {
        OSSemPost(f_covert_fp_lock);
    }

    CASM_DBG((CORE_SEVERITY_LEVEL_API, INS_FILE_LINE, "ActionEnableCovertFP", "EXIT status %d ", rc));
    return rc;
}

#endif

/***********************************************************************
 *
  *
 *  Function Name : ActionCasm_FP_ResolutionUpdate
 *  Description   : Input resolution change which currently happens during
 *                  iTV launch
*
 *  Parameters    : IN :
 *                  NONE
 *                : OUT
                    NONE
 *  Returns       : NONE
 *
 ***********************************************************************/
void ActionCasm_FP_ResolutionUpdate()
{
    UBYTE fp_scroll = 0;

    if(FP_OVERT == fp_type)
    {
        fp_scroll = (UBYTE)GetUlongFromBitstream(FP_Scroll, f_fp_params.region_data);
        if (fp_scroll == 1)
        {
            /* Remove the fingerprint object if we still own it. */
            SendCancelFPToApp(fingerprint_object);
            /* restart the overt fingerprinting */
            if(OvertGenerateDisplay(&f_fp_params) == OK)
              f_fingerprint_status = FINGERPRINT_DISPLAYED;
            else
              f_fingerprint_status = FINGERPRINT_PREEMPTED;
        }
    }
    return;
}


