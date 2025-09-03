#ifndef __GFX_RFB_H__
#define __GFX_RFB_H__

#include "system_common.h"
#include "systemitc_api.h"
#include "systemconfig_common.h"
#include "systemutil_thread.h"
#include "systemconfig.h"
#include "memman.h"
#include "memman_api.h"
#include "semaphore.h"
#include "rfb_if.h"
void gfx_rfb_update(int gfx_buff_updated);
void gfx_rfb_init(uint8_t *contigmem_vncBuffEx);
uint8_t * cdi_gfx_get_vnc_contigmem();
unsigned int rfb_get_dirty_flag();
void rfb_fb_update_cb (uint32_t fb_update_request_id,RFB_IF_ScreenInfo *vnc_fb);

#define VNC_HEIGHT  432
#define VNC_WIDTH   540
#define VNC_BYTES_PIXEL  2
#define RFB_BYTES_PER_LINE  (VNC_WIDTH*VNC_BYTES_PIXEL)

#define GREEN_RECT_HEIGHT 20
#define GREEN_RECT_WIDTH 20

#ifdef RFB_PIX_FORMAT_ARGB4444
#define RFB_RED_RECT_COLOR 0x0F00
#else
#define RFB_RED_RECT_COLOR 0xF100
#endif
uint32_t get_rfb_buffer_size();

#endif
