#include <stdio.h>    
#include <fcntl.h>

#include "system_common.h"
#include "systemitc_api.h"
#include "systemconfig_common.h"
#include "systemutil_thread.h"
#include "systemconfig.h"
#include "memman.h"
#include "memman_api.h"
#include "semaphore.h"
#include "rfb_if.h"

#include "rfb_debug.h"


#define RFB_HEIGHT  432
#define RFB_WIDTH   540

#define BYTES_PER_PIXEL  2
#define RFB_PITCH   RFB_WIDTH*BYTES_PER_PIXEL




#ifdef RFB_PIX_FORMAT_ARGB4444

     RFB_IF_InitParams g_rfb_init_params={
                                .screen={.screen_buffer = NULL,.screen_rect={0,0,RFB_HEIGHT,RFB_WIDTH},
                                        .pitch = RFB_PITCH,.pixel_fmt =
                    {.bits_per_pixel = 16,.depth =16,.big_endian_flag=0,
                                        .true_color_flag=1,.red_max=0x0F,.green_max=0x0F,.blue_max=0x0F,
                                        .red_shift=8,.green_shift=4,.blue_shift=0}, 
                                        .palette={0},.port_nb=0},
                                .connection_timeout = -1,
                                .auth = RFB_IF_AUTHENTICATION_NONE};
    

#elif defined RFB_PIX_FORMAT_RGB565

     RFB_IF_InitParams g_rfb_init_params={
                                .screen={.screen_buffer = NULL,.screen_rect={0,0,RFB_HEIGHT,RFB_WIDTH},
                                        .pitch = RFB_PITCH,.pixel_fmt =
                    {.bits_per_pixel = 16,.depth =16,.big_endian_flag=0,
                                        .true_color_flag=1,.red_max=0x1F,.green_max=0x3F,.blue_max=0x1F,
                                        .red_shift=11,.green_shift=5,.blue_shift=0}, 
                                        .palette={0},.port_nb=0},
                                .connection_timeout = -1,
                                .auth = RFB_IF_AUTHENTICATION_NONE};
#endif                                
   


#define HDI_EV_IR_KEY_ZERO              0x80001060UL
void rfb_testcases (void);
void key_event_cb(RFB_IF_SessionID *session_id, RFB_IF_KeyEvents *rfb_keyevents);
void rfb_server_setup(void);
void rfb_test_cases(unsigned int ir_key_val);

static int fifo_fd = -1;

void key_event_cb(RFB_IF_SessionID *session_id, RFB_IF_KeyEvents *rfb_keyevents)
{
    unsigned int key_value = 0;
    RFB_IF_ScreenInfo t_screen_info;


    key_value = rfb_get_ir_key(rfb_keyevents->key_value);

    if (key_value == 0)
    {
        return;
    }
    else if (RFB_HD_PORT_SELECT == key_value)
    {
            memcpy(&t_screen_info ,&g_rfb_init_params.screen, sizeof (RFB_IF_ScreenInfo));
            t_screen_info.port_nb = 0;
            RFB_IF_UpdateScreenInfo(&t_screen_info);
    }
    else if (RFB_SD_PORT_SELECT ==key_value)
    {
            memcpy(&t_screen_info ,&g_rfb_init_params.screen, sizeof (RFB_IF_ScreenInfo));
            t_screen_info.port_nb = 1;
            RFB_IF_UpdateScreenInfo(&t_screen_info);
    }
    else
    {

        key_value |= (rfb_keyevents->key_status == 1)?(0x00010000):0;


        RFB_DBG_LOW_MSG("Writting to Fifo : %#x , FD: %d\n",key_value,fifo_fd);  
        
        if (write(fifo_fd,&key_value,sizeof(key_value)) < 0)
        {
            RFB_ERROR_MSG("Write to fifo failed, fd: %d\n",fifo_fd);
        }
    }
}


void rfb_server_setup()
{

    extern void rfb_fb_update_cb (uint32_t fb_update_request_id,RFB_IF_ScreenInfo *rfb_fb);
    extern uint8_t * cdi_gfx_get_vnc_contigmem();
    
    RFB_IF_SERVER_STATUS server_status;


    RFB_IF_Callback cb = {.key_notify_fn = &key_event_cb, .session_start_fn=NULL, .session_stop_fn=NULL, .fb_update_fn= rfb_fb_update_cb};

    gfx_rfb_init();
    g_rfb_init_params.screen.screen_buffer =  cdi_gfx_get_vnc_contigmem();
    RFB_IF_ServerInit(&g_rfb_init_params);
    
    RFB_IF_GetServerStatus(&server_status);
       
    RFB_IF_RegisterCallback(RFB_IF_CALLBACK_KEY_EVENTS|RFB_IF_CALLBACK_REQUEST_FB_UPDATE,&cb);


    if (fifo_fd == -1)
    {
        fifo_fd = open (rfb_get_fifo_name(),O_WRONLY);
    
        if (fifo_fd == -1)
        {
            RFB_ERROR_MSG("Fifo (%s) Open failed , errno : %d\n",rfb_get_fifo_name(),errno);
        }
    }
    sleep (1);
    
    RFB_IF_ServerStart();
    
}


