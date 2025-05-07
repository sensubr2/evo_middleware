/*****************************************************************************
*  Copyright (c) 2008 : NDS Ltd
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  Core version 4.0
*  Task/Module Name    :  Teletext - STB Decoding
*  File Name           :  ttxt_if.c
*  Author              :  Arunagiri PL
*  Originated          :  24/04/2008
*
*  Description         :  Interfacing APIs to the Teletext Magazine Player
*                      :
*
******************************************************************************/

/* ANSI includes */
#include <string.h>

/*General  Include */
#include "ucos.h"

/* HDI includes */
#include "type.h"
#include "hditype.h"
#include "hdievent.h"

/* API includes */
#include "apitype.h"
#include "apigui.h"
#include "apievent.h"
#include "api_cmm.h"
#include "apirtc.h"
#include "apixdbg.h"

/* Intrer module includes */
#include "rtc.h"
#include "coretask.h"
#include "coredbg.h"
#include "pes.h"

/* Intra module includes */
#include "fusion2core.h"
#include "idp_general.h"
#include "gfx_common.h"
#include "cappres_magazine_friend.h"
#include "ttx_idp_page.h"
#include "ttxt_if.h"

#define NO_OF_DEFAULT_COLORS (256)

#define MILLI_SECS_PER_TIMER_TICKS (20)

void SetTeletextOSDAreaTag (TAG teletext_osd_tarea);
TAG GetTeletextOSDAreaTag (void);

static void* clientBitmapAlloc (void*   aDisplayContext,uint16_t width,uint16_t height,int32_t** aPtrData,int32_t* aNbBytePerLine);
static void  clientBitmapDestroy (void*   aDisplayContext,void*  aBitmap);
static void  clientBitmapDraw(void*   aDisplayContext,void*  aBitmap,int32_t x_src,int32_t y_src,uint16_t w_src,uint16_t h_src,int32_t x_dest,int32_t y_dest);
static void  clientFill  (void*   aDisplayContext,uint32_t pixel,int32_t start_x,int32_t start_y,uint16_t w,uint16_t h);

typedef struct DisplayContextTag
{
    GFX_PixelFormat     pixelFormat;
    BOOLEAN             transparent;
    BOOLEAN             conceal;
    BOOLEAN             rolling;
    int                 key_page_nbr[3];
    int                 cur_key;
}  DisplayContext;

static TAG                                  g_teletext_osd_tarea = NULL;
static CAPPRES_MAGAZINE_Player              g_cappres_magazine_player = NULL;
static DisplayContext                       g_context[1];
static CAPPRES_MAGAZINE_DISPLAY_Object      g_display[1];

/* teletext event queue */
OS_EVENT *TTXT_EV_QUEUE; 

static TAG blink_alarm_handle = NULL;
static TAG subt_alarm_handle = NULL;
static TAG subt_erase_handle = NULL;

static OSDYUVCOLOUR *gpstDefaultPalette = NULL;

/********** MAGAZINE Display callback implementation **********/

/*******************************************************************************
 *
 *  Function Name : clientBitmapAlloc
 *  Description   : callback function for teletext magazine player which is 
*                        used to allocate memory for teletext bitmap.
 * Parameters:
 *        void*   IN : display context and is not used.
 *        uint16_t  IN : The width of the teletext bitmap.
 *        uint16_t  IN : The height of the teletext bitmap.
 *        int32_t** OUT : Pointer to the allocated bitmap. 
 *        int32_t* OUT : Number of bytes per display line.
 *  Changes       :
 *  Returns       : void* - The allocated bitmap pointer.
 *
 ******************************************************************************/
static void* clientBitmapAlloc (void*   aDisplayContext,uint16_t width,uint16_t height,int32_t** aPtrData,int32_t* aNbBytePerLine)
{
    int *local_ptr;

    *aNbBytePerLine  =   width;
    local_ptr =   TTXT_IF_Malloc ( width * height );
    if (NULL == local_ptr )
    {
     TTXT_IF_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"clientBitmapAlloc", "Unable to Allocate memory width=%d height=%d", width, height));
        *aPtrData = NULL;
    }
    else
    {
        *aPtrData = local_ptr;
    }
    return *aPtrData;
}

/*******************************************************************************
 *
 *  Function Name : clientBitmapDestroy
 *  Description   : callback function for teletext magazine player which is 
*                        not used in MHCore (dummy function).
 * Parameters:
 *        void*   IN : display context
 *        void*   IN : The Teletext bitmap pointer
 *  Changes       :
 *  Returns       : Nothing
 *
 ******************************************************************************/
static void  clientBitmapDestroy (void*   aDisplayContext,void*  aBitmap)
{
    TTXT_IF_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"clientBitmapDestroy", "clientBitmapDestroy b=0x%p", aBitmap));
}

/*******************************************************************************
 *
 *  Function Name : clientBitmapDraw
 *  Description   : callback function for teletext magazine player which is 
*                        used to draw the teletext bitmap on OSD.
 * Parameters:
 *        void*   IN : display context and is not used.
 *        void*  IN : pointer to the teletext bitmap data
 *        int32_t IN : the start x position of the bitmap (not used)
 *        int32_t IN : the start y position of the bitmap (not used)
 *        uint16_t IN : the width of the bitmap
 *        uint16_t IN : the height of the bitmap
 *        int32_t IN : the start x position of OSD area
 *        int32_t IN : the start y position of OSD area
 *  Changes       :
 *  Returns       : Nothing.
 *
 ******************************************************************************/
static void  clientBitmapDraw(void*   aDisplayContext,void*  aBitmap,int32_t x_src,int32_t y_src,uint16_t w_src,uint16_t h_src,int32_t x_dest,int32_t y_dest)
{
  SYSTEM_STATUS     status = OK;
  BITMAP            stBitmap;

  if (aBitmap != NULL)
  {
    stBitmap.width = w_src;
    stBitmap.height = h_src;
    stBitmap.bits_per_pixel = BPP8;
    stBitmap.compression = BMP_CMPR_NONE;
    stBitmap.data = aBitmap;

    status = APIDrawBitmap(GetTeletextOSDAreaTag(), (USHORT)x_dest,(USHORT)y_dest,&stBitmap, NULL, SF_1_1);
    if (OK != status)
    {
     TTXT_IF_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"clientBitmapDraw", "clientBitmapDraw Can't Draw Bitmap"));
    }
  }
  return;
}

/*******************************************************************************
 *
 *  Function Name : clientFill
 *  Description   : callback function for teletext magazine player which is 
 *                        used to fill the OSD area with the specified color.
 * Parameters:
 *        void*   IN : display context and is not used.
 *        uint32_t IN : the color to be filled
 *        int32_t IN : the start x position of the OSD area
 *        int32_t IN : the start y position of the OSD area
 *        uint16_t IN : the width of the OSD area to be filled
 *        uint16_t IN : the height of the OSD area to be filled 
 *  Changes       :
 *  Returns       : Nothing.
 *
 ******************************************************************************/
static void  clientFill (void*   aDisplayContext,uint32_t pixel,int32_t start_x,int32_t start_y, uint16_t width,uint16_t height)
{
  SYSTEM_STATUS   status = OK;

  /* APIDrawRectangle takes parameters as start x, end x , start y and Endy, but the internal implementation of 
  API is not in this way, so start_x+width-1 and start_y+height-1, is replaced by start_x+width, start_y+height*/
  status = APIDrawRectangle(GetTeletextOSDAreaTag(), start_x, start_x+width, start_y, start_y+height, pixel);
  if (OK != status)
  {
    TTXT_IF_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"clientFill", "clientFill Can't Draw Rectangle"));
  }
  return;
}

/********** MAGAZINE Display Interface implementation **********/

/*******************************************************************************
 *
 *  Function Name : TeletextMagazineStart
 *  Description   : An interface function for the Core to start Teletext Magazine Player.
 *
 * Parameters:
 *        TAG IN : The OSD area TAG inwhich the teletext is to be drawn.
 *  Changes       :
 *  Returns       : Nothing.
 *
 ******************************************************************************/
void TeletextMagazineStart ( TAG osd_tag )
{
    SYSTEM_STATUS   status;
    OSDRGBCOLOUR    astRGB[255];
    OSDYUVCOLOUR    astYUV[255];
    extern UBYTE GetTeletextTransparencyLevel(void);
    OSDYUVCOLOUR    *pstLocDefPal;

    TTXT_IF_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"TeletextMagazineStart", " "));
    gpstDefaultPalette = TTXT_IF_Malloc(NO_OF_DEFAULT_COLORS*sizeof(OSDYUVCOLOUR));

    if(NULL != gpstDefaultPalette)
    {
        status = APIGetAreaPalette(osd_tag, &pstLocDefPal );
        if (OK != status)
        {
            TTXT_IF_Free(gpstDefaultPalette);
            gpstDefaultPalette = NULL;

            TTXT_IF_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"TeletextMagazineStart", "ERROR Can't Get the Default OSD palette"));
        }
        else
        {
            memcpy(gpstDefaultPalette, pstLocDefPal, NO_OF_DEFAULT_COLORS*sizeof(OSDYUVCOLOUR));
            SetTeletextOSDAreaTag (osd_tag);
        
            CAPPRES_MAGAZINE_Init( );
        
            /* Initialise the display interface for MAGAZINE player */
            g_display ->bitmapAlloc     = clientBitmapAlloc;
            g_display ->bitmapDestroy   = clientBitmapDestroy;
            g_display ->bitmapDraw      = clientBitmapDraw ;
            g_display ->bitmapDrawEnd   = NULL;
            g_display ->fill            = clientFill ;
            g_display ->displayContext  = g_context;
        
            {
                /* Set the player's colormap */
                uint8_t*        clut;
                uint32_t        nbColors,count;
                GFX_ClutFormat  format;
                CAPPRES_MAGAZINE_Player_Tag stPlayerTemp = {0};
        
                status = CAPPRES_MAGAZINE_PLAYER_GetClut(&stPlayerTemp,&clut,&nbColors,&format);
                if(!(SYSTEM_STATUS_IS_OK (status)))
                {
                    TTXT_IF_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"TeletextMagazineStart", "ERROR Can't get teletext magazine clut"));
                }
                else
                {
                    for(count=0;count < nbColors;count++)
                    {
                        astRGB[count].r = clut[4*count + 1];
                        astRGB[count].g = clut[4*count + 2];
                        astRGB[count].b = clut[4*count + 3];
                        APIRgb2Yuv(&astRGB[count], &astYUV[count]);
                        if (TRANSPARENT==count)
                        {
                            astYUV[count].transp = 0;
                        }
                        else 
                        {
                            astYUV[count].transp = GetTeletextTransparencyLevel( );
                        }
                    }
                    status = APISetAreaPalette(osd_tag, astYUV);
                    if (OK != status)
                    {
                 TTXT_IF_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"TeletextMagazineStart", "ERROR Can't set palette for teletext"));  
                    }
                }
                /* Starting the MAGAZINE player in teletext mode*/
                status = CAPPRES_MAGAZINE_PLAYER_Start ( GFX_PIXEL_FORMAT_CLUT8,
                                                        g_display,
                                                        &g_cappres_magazine_player);
                if((SYSTEM_STATUS_IS_OK (status)))
                {
                    status = CAPPRES_MAGAZINE_PLAYER_ActivateDisplay(g_cappres_magazine_player,1);
                }
            }
            if(!(SYSTEM_STATUS_IS_OK (status)))
            {
                TTXT_IF_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"TeletextMagazineStart", "### ERROR Can't Start the teletext player"));
            }
            else
            {
            TTXT_IF_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"TeletextMagazineStart", "Teletext Magazine Player started successfully!"));
            }
        }
    }
}

/*******************************************************************************
 *
 *  Function Name : TeletextMagazineStop
 *  Description   : An interface function for the Core to stop Teletext Magazine Player.
 *
 * Parameters: None
 *  Changes       :
 *  Returns       : Nothing.
 *
 ******************************************************************************/
void TeletextMagazineStop ( void )
{
    CAPPRES_MAGAZINE_PLAYER_Stop(g_cappres_magazine_player);
    g_cappres_magazine_player = NULL;
    CAPPRES_MAGAZINE_Term();

    if(NULL != gpstDefaultPalette)
    {
        APISetAreaPalette( GetTeletextOSDAreaTag(), gpstDefaultPalette);
        TTXT_IF_Free(gpstDefaultPalette);
        gpstDefaultPalette = NULL;
    }
    TTXT_IF_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"TeletextMagazineStop", "Teletext Magazine Player stopped successfully!"));
}

/*******************************************************************************
 *
 *  Function Name : SetTeletextTransparencyLevel
 *  Description   : Function to set the transparency level dynamically when Teletext Magazine is displayed.
 *
 * Parameters: 
 *        UBYTE IN : The level of transparency (0x00 - 0xFF, where 0x00 - Fully transparent, 0xFF - Opaque)
 *  Changes       :
 *  Returns       : Nothing.
 *
 ******************************************************************************/
void SetTeletextTransparencyLevel( UBYTE transparency_level)
{
    uint8_t*            clut;
    uint32_t            nbColors,count;
    GFX_ClutFormat      format;
    OSDRGBCOLOUR        astRGB[255];
    OSDYUVCOLOUR        astYUV[255];
    SYSTEM_STATUS       status;

    status = CAPPRES_MAGAZINE_PLAYER_GetClut(g_cappres_magazine_player,&clut,&nbColors,&format);

    if(!(SYSTEM_STATUS_IS_OK (status)))
    {
     TTXT_IF_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"SetTeletextTransparencyLevel", "ERROR Can't get teletext magazine CLUT"));
    }
    else
    {
        for(count=0;count < nbColors;count++)
        {
            astRGB[count].r = clut[4*count + 1];
            astRGB[count].g = clut[4*count + 2];
            astRGB[count].b = clut[4*count + 3];
            APIRgb2Yuv(&astRGB[count], &astYUV[count]);
            if (TRANSPARENT== count)
            {
                astYUV[count].transp = 0;
            }
            else
            {
                astYUV[count].transp = transparency_level;
            }
        }
        status = APISetAreaPalette(GetTeletextOSDAreaTag(), astYUV);
        if (OK == status)
        {
            status = RedrawCurrentPage(g_cappres_magazine_player);
            if (!SYSTEM_STATUS_IS_OK (status))
            {
              status = NOT_OK;
            }
        }
        if (OK != status)
        {
            TTXT_IF_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"SetTeletextTransparencyLevel", "RROR Can't set the palette"));
        }
    }
}

/*******************************************************************************
 *
 *  Function Name : HandleTeletextKey
 *  Description   : An interface function for the Core to handle the key navigation in teletext.
 *
 * Parameters:
 *        ULONG IN : The APP key event which is posted from EPG to core.
 *  Changes       :
 *  Returns       : Nothing.
 *
 ******************************************************************************/
void HandleTeletextKey (ULONG key)
{
    Ttxt_Select_page(g_cappres_magazine_player, key );
}

/*******************************************************************************
 *
 *  Function Name : CallbackFromPESTask
 *  Description   : An interface API for sending the teletext PES data from PES task to teletext module.
 *
 * Parameters:
 *        UBYTE* IN : The start pointer of the PES data.
 *        ULONG IN : The length of the PES data received
 *  Changes       :
 *  Returns       : Nothing.
 *
 ******************************************************************************/
void CallbackFromPESTask(UBYTE*  aPes,ULONG data_len)
{
    PCR PCR_data_structure;
    UBYTE *PCR_data = PCR_data_structure.pcr_value;
    HDI_STATUS hdi_status;
    ClockValue stc = {0};

    hdi_status = PesGetPcr(&PCR_data_structure);

    if (hdi_status == OK)
    {
        stc.high = (Int32) (PCR_data[4] & 0x01);

        stc.low = (Card32) ( (((ULONG)PCR_data[3]) << 24 ) 
                                | (((ULONG)PCR_data[2]) << 16 ) 
                                | (((ULONG)PCR_data[1]) << 8 ) 
                                | ((ULONG)PCR_data[0])); 
    }
    /* send this pes data to player */
    CAPPRES_MAGAZINE_PLAYER_SendPES(g_cappres_magazine_player, aPes,(unsigned char*)((ULONG)aPes + data_len - 1),stc );
}

/*******************************************************************************
 *
 *  Function Name : SetTeletextOSDAreaTag
 *  Description   : function to store the OSD area TAG locally.
 *
 * Parameters:
 *        TAG IN : The osd area TAG
 *  Changes       :
 *  Returns       : Nothing.
 *
 ******************************************************************************/
void SetTeletextOSDAreaTag (TAG teletext_osd_tarea)
{
    g_teletext_osd_tarea = teletext_osd_tarea;
}

/*******************************************************************************
 *
 *  Function Name : GetTeletextOSDAreaTag
 *  Description   : function to get the OSD area tag stored locally
 *
 * Parameters: nothing
 *  Changes       :
 *  Returns       : Nothing.
 *
 ******************************************************************************/
TAG GetTeletextOSDAreaTag (void)
{
    return g_teletext_osd_tarea;
}

/********** Teletext Memory Interfaces**********/

/*******************************************************************************
 *
 *  Function Name : TTXT_IF_Malloc
 *  Description   : An interface function to allocate memory for the teletext decoder.
 *
 * Parameters:
 *        size_t IN : The size of memory required
 *  Changes       :
 *  Returns       : the start address of the allocated memory block.
 *
 ******************************************************************************/
void* TTXT_IF_Malloc(size_t size)
{
    void *alloc_ptr;
    
    alloc_ptr = APIPseudoMalloc( size);
    if (NULL == alloc_ptr)
    {
     TTXT_IF_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"TTXT_IF_Malloc", "APIPseudoMalloc failed"));
    }
    else
    {
        /* initialize to zero */
        memset( alloc_ptr,0,size);
    }
    return alloc_ptr;
}

/*******************************************************************************
 *
 *  Function Name : TTXT_IF_Realloc
 *  Description   : An interface function to re-allocate memory for the teletext decoder.
 *
 * Parameters:
 *        void * IN : the start address of the previously allocated block 
 *        size_t IN : the size to be allocated newly
 *  Changes       :
 *  Returns       : the start address of the newly allocated memory block.
 *
 ******************************************************************************/
void* TTXT_IF_Realloc(void *ptr,size_t newsize)
{
    void *alloc_ptr;

    alloc_ptr = APIPseudoRealloc(ptr, newsize);

    if (NULL == alloc_ptr)
    {
     TTXT_IF_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"TTXT_IF_Realloc", "APIPseudoMalloc failed"));
    }
    else
    {
        /* initialize to zero */
        memset( alloc_ptr,0,newsize);
    }
    return alloc_ptr;
}

/*******************************************************************************
 *
 *  Function Name : TTXT_IF_Free
 *  Description   : An interface function to de-allocate memory allocated by the teletext decoder.
 *
 * Parameters:
 *        void * IN : the start address of the allocated block 
 *  Changes       :
 *  Returns       : Nothing.
 *
 ******************************************************************************/
void TTXT_IF_Free(void *ptr)
{
    APIPseudoFree(ptr);
}

/********** Interfaces for OS calls**********/

/*******************************************************************************
 *
 *  Function Name : TTXT_IF_OSSemPend
 *  Description   : An interface function for mutex lock
 *
 * Parameters:
 *        OS_EVENT ** OUT : the OS event
 *  Changes       :
 *  Returns       : OS_STATUS.
 *
 ******************************************************************************/
OS_STATUS TTXT_IF_OSSemPend(OS_EVENT **evt)
{
    UBYTE mutex_error;
    OSSemPend(*evt,OS_NO_TIMEOUT, &mutex_error);
    return OK;
}

/*******************************************************************************
 *
 *  Function Name : TTXT_IF_OSSemPost
 *  Description   : An interface function for mutex unlock
 *
 * Parameters:
 *        OS_EVENT ** IN : the OS event
 *  Changes       :
 *  Returns       : OS_STATUS.
 *
 ******************************************************************************/
OS_STATUS TTXT_IF_OSSemPost(OS_EVENT **evt)
{
    return OSSemPost(*evt);
}

/*******************************************************************************
 *
 *  Function Name : TTXT_IF_OSSemCreate
 *  Description   : An interface function to create mutex
 *
 * Parameters:
 *        USHORT IN : the semaphore count
 *  Changes       :
 *  Returns       : pointer to the OS_EVENT
 *
 ******************************************************************************/
OS_EVENT *TTXT_IF_OSSemCreate(USHORT cnt)
{
    return OSSemCreate(cnt);;
} 

/*******************************************************************************
 *
 *  Function Name : TTXT_IF_PostEvent
 *  Description   : An interface function for posting an event to the message queue
 *
 * Parameters:
 *        OS_EVENT * IN: the event queue to which the message to be posted
 *        CAPPRES_Event * IN: a pointer to the event to be posted into the message queue
 *  Changes       :
 *  Returns       : SYSTEM_STATUS
 *
 ******************************************************************************/
SYSTEM_STATUS TTXT_IF_PostEvent ( OS_EVENT *ev_queue, CAPPRES_Event* anEvent)
{
   SYSTEM_STATUS    status;
   status = OSQEasyPost (anEvent, sizeof(*anEvent), ev_queue,
                    OSGetTaskID(), TTXT_TASK, (ULONG)anEvent->type);
    if (OK != status )
    {
          TTXT_IF_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"TTXT_IF_PostEvent", "Couldn't Post the message\n"));
    }
    return status;
}

/*******************************************************************************
 *
 *  Function Name : TTXT_IF_GetEvent
 *  Description   : An interface function for getting an event from the message queue
 *
 * Parameters:
 *        OS_EVENT * IN: the event queue from which the messaea to be received
 *        CAPPRES_Event * OUT: a pointer to the event received from the queue
 *  Changes       :
 *  Returns       : SYSTEM_STATUS
 *
 ******************************************************************************/
SYSTEM_STATUS TTXT_IF_GetEvent( OS_EVENT *ev_queue, CAPPRES_Event* anEvent)
{
    OSMsg *msg;
    UBYTE error;
    SYSTEM_STATUS status = FALSE;

    msg = OSQPend(ev_queue,OS_NO_TIMEOUT, &error);
    if (OS_NO_ERR != error)
    {
       status = TRUE;
    }
    else
    {
       if (msg->msg_ev == TTXT_EV_PAGE_NUMBER_TIME_OUT)
       {
          anEvent->type = TTXT_EV_PAGE_NUMBER_TIME_OUT;
       }
       else
       {
          memcpy(anEvent, msg->msg_pl, sizeof(CAPPRES_Event));
       }
      OSFreeMsgBuffer(msg);
    }
    return status;
}

/*******************************************************************************
 *
 *  Function Name : TeletextMagazineAlarmSet
 *  Description   : An interface function for setting the timer event for FLASHING text
 *
 * Parameters:
 *        SYSTEMALARM_ALARM_INFO * IN: the alarm info to set 
 *        SYSTEMALARM_ALARM_HANDLE * OUT: the id of the alarm set
 *  Changes       :
 *  Returns       : SYSTEM_STATUS
 *
 ******************************************************************************/
SYSTEM_STATUS TeletextMagazineAlarmSet(SYSTEMALARM_ALARM_INFO *alarm_info, SYSTEMALARM_ALARM_HANDLE *alarm_id)
{
    if ( BLINKING_ALARM_ID == alarm_info->alarm_id )
    {
        if (blink_alarm_handle)/* ie alarm set */
        {
            /* clear the old alarm */    
            CancelAlarm(blink_alarm_handle);
            blink_alarm_handle = NULL;
        }
        blink_alarm_handle = SetAlarm((ULONG)(TIMER_TICKS_PER_SEC / 2 ), alarm_info->AlarmCallback);
        *alarm_id = alarm_info->alarm_id;
    }
    else if ( SUBT_ALARM_ID == alarm_info->alarm_id )
    {
        if (subt_alarm_handle)/* ie alarm set */
        {
            /* clear the old alarm */    
            CancelAlarm(subt_alarm_handle);
            subt_alarm_handle = NULL;
        }
        subt_alarm_handle = SetAlarm(alarm_info->alarm_duration/MILLI_SECS_PER_TIMER_TICKS, alarm_info->AlarmCallback);
        *alarm_id = alarm_info->alarm_id;
    }
    else if ( SUBT_ERASE_ALARM_ID == alarm_info->alarm_id )
    {
        if (subt_erase_handle)/* ie alarm set */
        {
            /* clear the old alarm */    
            CancelAlarm(subt_erase_handle);
            subt_erase_handle = NULL;
        }
        subt_erase_handle = SetAlarm(alarm_info->alarm_duration/MILLI_SECS_PER_TIMER_TICKS, alarm_info->AlarmCallback);
        *alarm_id = alarm_info->alarm_id;
    }

    return OK;
}

/*******************************************************************************
 *
 *  Function Name : TeletextMagazineAlarmCancel
 *  Description   : An interface function for resetting the timer event 
 *
 * Parameters: 
 *        SYSTEMALARM_ALARM_HANDLE IN: the id of the alarm to be cancelled 
 *  Changes       :
 *  Returns       : SYSTEM_STATUS
 *
 ******************************************************************************/
SYSTEM_STATUS TeletextMagazineAlarmCancel(SYSTEMALARM_ALARM_HANDLE alarm_id)
{
    if ( BLINKING_ALARM_ID == alarm_id )
    {
        if (blink_alarm_handle)
        { 
            CancelAlarm(blink_alarm_handle);
            blink_alarm_handle = NULL;
        }
    }
    else if ( SUBT_ALARM_ID == alarm_id )
    {
        if (subt_alarm_handle)
        { 
            CancelAlarm(subt_alarm_handle);
            subt_alarm_handle = NULL;
        }
    }
    else if ( SUBT_ERASE_ALARM_ID == alarm_id )
    {
        if (subt_erase_handle)
        { 
            CancelAlarm(subt_erase_handle);
            subt_erase_handle = NULL;
        }
    }

    return OK;
}

void ClearAlarm(SYSTEMALARM_ALARM_HANDLE alarm_id)
{
    if ( alarm_id == SUBT_ALARM_ID )
    {
        subt_alarm_handle = NULL;
    }
    else if ( alarm_id == SUBT_ERASE_ALARM_ID )
    {
        subt_erase_handle = NULL;
    }
    else if ( BLINKING_ALARM_ID == alarm_id )
    {
        blink_alarm_handle = NULL;
    }
}

/*******************************************************************************
 *
 *  Function Name : pes_get_pts
 *  Description   : It gets the PTS data from the given PES packet. The implementation is taken from the french driver code. 
 *
 * Parameters: None
 *        const unsigned char*  IN: start address of the PES packet
 *        size_t                IN: size of the PES packet
 *        size_t             * OUT: the high word (32 bit) of the PTS data
 *        size_t             * OUT: the low word (32 bit) of the PTS data
 *  Returns       : int
 *
 ******************************************************************************/
CAPPRES_APIDEF(int)
pes_get_pts( const unsigned char*  pes_packet,
             size_t                pes_packet_len,
             size_t               *aPTS_hi,
             size_t               *aPTS_lo )
{
  const unsigned char*  p = pes_packet + 6;

  *aPTS_hi = (size_t)0;
  *aPTS_lo = (size_t)0;

 /*
  *  technical note on encoding PTS in PES packets
  *
  *  if we write the PTS as:
 *
  *    PTS.hi = 0000000000000000000000000000000a
  *    PTS.lo = bbbbbbbbccccccccddddddddeeeeeeee
 *
  *  p[3] = ....abb.
  *  p[4] = bbbbbbcc
  *  p[5] = ccccccd.
  *  p[6] = ddddddde
  *  p[7] = eeeeeee.
 *
  */

  if ( pes_packet_len < (size_t)9 )
    {goto BadPacket;}

  if ( p[1] & (unsigned char)0x80 )
{

    if ( p[2] < (unsigned char)5 )
      {goto BadPacket;}

    *aPTS_hi = ((size_t) p[3] & (size_t)8) >> 3;

    *aPTS_lo = ( ((size_t)(p[3] & (unsigned int)0x06) << 29) |
                 ((size_t) p[4]         << 22) |
                 ((size_t)(p[5] & (unsigned int)0xFE) << 14) |
                 ((size_t) p[6]         <<  7) |
                 ((size_t)(p[7] & (unsigned int)0xFE) >>  1) );
                 
  }
  return 0;

BadPacket:
  return -1;
}

SYSTEM_STATUS TTXT_IF_HasEvents( OS_EVENT *ev_queue, bool* has_events)
{
    OS_STATUS ret = NOT_OK;
    UBYTE event_count;

    ret = OSQGetQueueEntryCount(ev_queue, &event_count);

    if (OS_NO_ERR == ret)
    {
        if (event_count  != 0)
        {
            *has_events = TRUE;
        }
        else
        {
            *has_events = FALSE;
        }
        ret = OK;
    }

    return ret;
}
