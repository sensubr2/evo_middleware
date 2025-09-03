#if 0
#include <sys/types.h>
#include <fcntl.h>
#include<unistd.h>

#include <surface.h>    /*cdi_init.h*/
#include <iframedecoder.h>
#include <ucos.h>
#include <common.h>
#include <decoderstreamformat.h> /* Added for STREAM_FORMAT_MPEG_ES for CDI_ISSUE_6  */
#include "coretask.h"
#include "hditype.h"   /*For contig_mem.h*/
#include "contig_mem.h"
#include "davinci2d.h"
#include "davincidebug.h"
#include "davinciconfig.h"
#include "davinciglob.h"    /*DAVINCI_MUTEX_WRAP*/
#include "cdi_config.h"
#include "cdi.h"
#include "dal_init.h"
#include "drvvideoout.h"
#include "cdi_surface.h"
#include "api_cmm.h"
#include "davincianimagik.h"
#include "osdrenderingmode.h"
#include "cdi_animagik.h"
#include "davinci_compositor.h"
#include "davinci_iframedecoder.h"
#include "davinci_iframesurface.h"
#include "cdi_blitter.h"
#include "blit_init.h"
#include "genutil.h"
#include "cdi_init.h"
#include "cdi_viewport.h"
#include "cdi_blender.h"
#include "genutil.h"
#include "davinci_profiling.h"
#endif
#include <blitter.h>    /*cdi_init.h*/
#include "cdi_blitter.h"
#include "davinci2d.h"
#include "davinci_framegrabber.h"
#include "system_common.h"
#include "systemitc_api.h"
#include "systemconfig_common.h"
#include "systemutil_thread.h"
#include "systemconfig.h"
#include "memman.h"
#include "memman_api.h"
#include "semaphore.h"
#include "hdi2osd.h"
#include "rfb_if.h"
#include "rfb_gfx.h"
#include "rfb_debug.h"


static int capture_blit_video(int32_t context_id, VideoBlitParams  *video_params, BlitterBufferEx *vncbuffer, RFB_IF_ScreenInfo *vnc_fb) ;
static void vnc_fb_update_cb_blit (uint32_t fb_update_request_id,RFB_IF_ScreenInfo *vnc_fb);


static OS_EVENT *rfb_sync_sem;

static volatile uint32_t fb_request_id = -1;
static RFB_IF_ScreenInfo screen_info;

static int  rfb_graphics_only = 0;

static int rfb_video_status = 0;
static BlitterBufferEx vncBuffEx = {0};
static int rfb_port_nb = 0;
static unsigned int g_rfb_dirty_flag;
static DavinciCanvas *vnc_screen;
static DavinciCanvas *gfx_onscreenObj;
static STATUS* gfx_rfb_callback(void *data);

void rfb_set_video_icon(void *data, uint16_t x, uint16_t y, uint16_t width, uint16_t height, uint16_t color)
{
    int row,column;

    unsigned int offset;
    unsigned short *vnc_buf;

    for (column=y;column<(y+height);column++)
    {
        vnc_buf = (unsigned short *)data;
        vnc_buf+= (column*VNC_WIDTH);
        
        for (row=x;row<(x+width);row++)
        {
            vnc_buf[row] = color;
        }
    }
}

uint32_t get_rfb_buffer_size()
{
    return (VNC_HEIGHT * VNC_WIDTH * VNC_BYTES_PIXEL);
}


uint8_t * cdi_gfx_get_vnc_contigmem()
{
    return NULL;
}


unsigned int rfb_get_dirty_flag()
{
    return g_rfb_dirty_flag;
}



void gfx_rfb_init(uint8_t *contigmem_vncBuffEx)
{

    int rc=0;
    USHORT height, width;
    
    rc = APIDavinci_CreateCanvas((UBYTE*)"DYNAMIC_MEMORY", 0, 0, VNC_WIDTH, VNC_HEIGHT,&vnc_screen);
    if(rc != OK)
    {
        RFB_ERROR_MSG("Failed to create dynamic memory canvas \n");
        return ;
    }

    rfb_sync_sem = OSSemCreate(1);
    if(rfb_sync_sem == NULL)
    {
        RFB_ERROR_MSG("Unable to create semaphore rfb_sync_sem\n");
        return ;
    }
}


void register_gfx_callback(int enable)
{
    if (enable)
    {
        APIDavinci_SetFrameGrabberCB(gfx_rfb_callback);
    }
    else
    {
        APIDavinci_SetFrameGrabberCB(NULL);
    }
}

void *rfb_get_data_ptr()
{
    Blitter_GetBlitBufferExFromCanvas(vnc_screen,&vncBuffEx);

    return vncBuffEx.buffer.bitmap.data;
}


void rfb_release_data_ptr()
{
    Blitter_ReleaseCanvas(vnc_screen);
}
void rfb_fb_update_cb (uint32_t fb_update_request_id,RFB_IF_ScreenInfo *vnc_fb)
{
    UBYTE error = 0;
    int rc;
    USHORT height, width;
    OSSemPend(rfb_sync_sem, OS_NO_TIMEOUT, &error);
    fb_request_id = fb_update_request_id;
    screen_info = *vnc_fb;
    OSSemPost(rfb_sync_sem);
    
    if (fb_update_request_id == 0)
    {
        width = APIDavinci_GetCurrentOSDWidth();
        height = APIDavinci_GetCurrentOSDHeight();
        height-=4;

        rc = APIDavinci_CreateCanvas((UBYTE*)"VISIBLE_SCREEN", 0, 0, width,height, &gfx_onscreenObj);
        if(rc != OK)
        {
            RFB_ERROR_MSG("Failed to create onscreen canvas : %#x\n",rc);  
            return;
        }
        rc = APIDavinci_UpdateSurface(gfx_onscreenObj,0,0,width,height);
        if(rc != OK)
        {
            RFB_ERROR_MSG("Failed to APIDavinci_UpdateSurface : %#x\n",rc);  
            return;
        }

        rc =  APIDavinci_DestroyCanvas(&gfx_onscreenObj);
        if(rc != OK)
        {
            RFB_ERROR_MSG("Failed to APIDavinci_DestroyCanvas : %#x\n",rc);  
            return;
        }
        
    }
    
}


static const DavinciRect OutputRect = {0,0,VNC_WIDTH,VNC_HEIGHT};
static STATUS* gfx_rfb_callback(void *data)
{
    static int32_t vid_status_count = 0;
    int vid_status = rfb_video_status;
    VideoBlitParams VidBlitParams ;
    UBYTE error = 0;
    USHORT height, width;
    DavinciRect input_rect;
    int rv=0;

    g_rfb_dirty_flag = TRUE;
    
    OSSemPend(rfb_sync_sem, OS_NO_TIMEOUT, &error);
    
    if (fb_request_id != -1U)
    {
        fb_request_id = -1U;
        OSSemPost(rfb_sync_sem);
        input_rect.x = 0;
        input_rect.y = 0;
        
        input_rect.width = APIDavinci_GetCurrentOSDWidth();
        input_rect.height = APIDavinci_GetCurrentOSDHeight();
#ifdef  RFB_PIX_FORMAT_ARGB4444

        rv = APIDavinci_GetBackBufferContentEx(input_rect,OutputRect, vnc_screen,PIXEL_FORMAT_ARGB_4444_PACKED_PREMULT,RFB_BYTES_PER_LINE);
#elif RFB_PIX_FORMAT_RGB565
        rv = APIDavinci_GetBackBufferContentEx(input_rect,OutputRect, vnc_screen,PIXEL_FORMAT_RGB_565_PACKED,RFB_BYTES_PER_LINE);
#endif
        if (rv != 0)
        {
            RFB_ERROR_MSG("APIDavinci_GetBackBufferContent failed with error: %#x\n",rv);
        }
#ifdef RENDER_VIDEO
#error  TBD - Not Supported Now
#endif
        g_rfb_dirty_flag = FALSE;
        
        RFB_IF_NotifyFBUpdateComplete(fb_request_id,0);
    }
    else
    {
        OSSemPost(rfb_sync_sem);
    }
}
                    


