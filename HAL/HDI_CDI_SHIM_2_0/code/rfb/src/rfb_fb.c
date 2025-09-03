
#include <netinet/in.h>
#include <sys/socket.h>
#include <sys/fcntl.h>

#include "system_common.h"
#include "systemitc_api.h"
#include "systemconfig_common.h"
#include "systemutil_thread.h"
#include "systemconfig.h"
#include "memman.h"
#include "memman_api.h"
#include "semaphore.h"

#include "rfb_if.h"
#include "rfb_interface.h"
#include "rfb_fb.h"
#include "rfb_common.h"
#include "rfb_config.h"
#include "rfb_client.h"
#include "rfb_server.h"
#include "hdi2osd.h"
#include "rfb_gfx.h"
#include<fcntl.h>
#include<unistd.h>


//#define RFB_NO_MEMCPY_WHILE_TX 
extern RFB_ServerInfo   g_rfb_server_data;

char buffer_vnc[0x200000];

SYSTEM_STATUS handle_fb_updation_complete(RFB_EventData *event_info)
{

    SYSTEM_STATUS sys_status = SYSTEM_STATUS_OK;
    SYSTEM_STATUS rfb_status = RFB_IF_STATUS_OK;

    RFB_INT_ENTRY_MSG("\n");
    
    if ( (*(RFB_FBUpdateStatus *)event_info->event_data).fb_update_status == 0)
    {

        if (g_rfb_server_data.nb_pending_fb_requests > 0)
        {
            rfb_send_fb_to_client();
        }
    }
    else
    {
        RFB_ERROR_MSG("Mismatch in params passed to RFB_IF_NotifyFBUpdateComplete()");
    }
    
    /* Free event_data and event_info */
    sys_status = MEMMAN_API_FreeStaticP ( g_rfb_server_data.rfb_mem_pool, event_info->event_data );

    if (MEMMAN_API_STATUS_OK  !=  sys_status)
    {
        RFB_ERROR_MSG("MEMMAN_API_FreeStaticP failed while freeing event_info->event_data , ErrorCode : %#x\n",sys_status);
        rfb_status = RFB_IF_RESOURCE_ERROR;
    }
    
    sys_status = MEMMAN_API_FreeStaticP ( g_rfb_server_data.rfb_mem_pool, event_info );

    if (MEMMAN_API_STATUS_OK  !=  sys_status)
    {
        RFB_ERROR_MSG("MEMMAN_API_FreeStaticP failed while freeing event_info , ErrorCode : %#x\n",sys_status);
        rfb_status = RFB_IF_RESOURCE_ERROR;
    }
    RFB_INT_EXIT_MSG("Status : %s\n",rfb_get_error_string(rfb_status));
    
    return rfb_status;
}

void remove_pending_requests(void)
{

    g_rfb_server_data.nb_pending_fb_requests = 0;
}

SYSTEM_STATUS add_pending_requests(int32_t set_request_id)
{
    static uint32_t request_id = 1;
    RFB_FBUpdateRequestInfo *pending_requests = &g_rfb_server_data.pending_fb_requests;
    SYSTEM_STATUS rfb_status = RFB_IF_STATUS_OK;
    
    if (g_rfb_server_data.nb_pending_fb_requests > 0)
    {
        RFB_DBG_LOW_MSG("Pending request\n");

        rfb_status = RFB_IF_RESOURCE_ERROR;
    }
    else
    {
        if (set_request_id == 0)
        {
            pending_requests->fb_update_request_id = 0;
        }
        else
        {
            pending_requests->fb_update_request_id = request_id;
        }
        request_id++;
        g_rfb_server_data.nb_pending_fb_requests++;
        RFB_DBG_LOW_MSG("Pending requests : %d\n",g_rfb_server_data.nb_pending_fb_requests);
    }
    
    return rfb_status;
}

SYSTEM_STATUS rfb_handle_fb_update_request( int32_t set_request_id)
{
    SYSTEM_STATUS rfb_status = RFB_IF_STATUS_OK;

    RFB_INT_ENTRY_MSG("\n");
    do
    {
        rfb_status = add_pending_requests(set_request_id);
        if (rfb_status != RFB_IF_STATUS_OK)
        {
            rfb_send_fb_to_client();
        }
        else
        {
            service_fb_update_request();
        }
    }while(0);

    RFB_INT_EXIT_MSG(" ");
    return rfb_status;
}

void service_fb_update_request(void)
{
    RFB_IF_ScreenInfo screen = {0};

    RFB_INT_ENTRY_MSG("\n ");

    if (g_rfb_server_data.fb_update_fn)
    {
        screen = g_rfb_server_data.screen;
        RFB_DBG_LOW_MSG("Requesting graphics for updating x:%u  y: %u  width : %u  height : %u, port : %d\n ",
                        screen.screen_rect.start_x,screen.screen_rect.start_y,screen.screen_rect.width,screen.screen_rect.height, screen.port_nb);
                        
        g_rfb_server_data.fb_update_fn(g_rfb_server_data.pending_fb_requests.fb_update_request_id,
                                        &screen);
    }
     RFB_INT_EXIT_MSG("Exiting from service_update_requests \n");
}



void auto_frame_buffer_tx(void)
{

    VideoBlitParams disp_params;
    int vid_status;
    
    if (g_rfb_server_data.session_info == NULL)
    {
        RFB_DBG_LOW_MSG("No client connected\n");
         return;
    }

    HDI2OSDGetVideoStatus(0,NULL,&vid_status, g_rfb_server_data.screen.port_nb);

    if ((vid_status != g_rfb_server_data.vid_status) || (rfb_get_dirty_flag()))
    {
        rfb_handle_fb_update_request(0U);
        g_rfb_server_data.vid_status = vid_status;
    }
    else
    {

        if (g_rfb_server_data.nb_pending_fb_requests > 0)
        {
            /* Do not perform operations till RFB_IF_NotifyFBUpdateComplete() is 
               received for previous request */
             RFB_DBG_LOW_MSG("Pending requests are already n queue. Handling it will be delayed\n");
             return;
        }

        rfb_handle_fb_update_request(-1U);
    }


}

void handle_screen_info_updates(RFB_EventData *event_info)
{
    RFB_PixelResponse pixel_response;
    
    RFB_SessionList *client_session = g_rfb_server_data.session_info;
    
    g_rfb_server_data.screen = *(RFB_IF_ScreenInfo *)event_info->event_data;
    
    pixel_response.start_x = g_rfb_server_data.screen.screen_rect.start_x;
    pixel_response.start_y = g_rfb_server_data.screen.screen_rect.start_y;
    pixel_response.width = g_rfb_server_data.screen.screen_rect.width;
    pixel_response.height = g_rfb_server_data.screen.screen_rect.height;
    pixel_response.encoding_type = RFB_RAW_DESKTOPSIZE_PSEUDO_ENCODING;

    clean_pending_fb_updates();

    rfb_handle_fb_update_request( 0);
}

void clean_pending_fb_updates()
{
    g_rfb_server_data.nb_pending_fb_requests = 0;
}
//#define ZLIB_ENCODING
#define HEXTILE_ENCODING_RFB
//#define TIME_PROFILE

int32_t rfb_send_fb_to_client()
{
    RFB_PixelResponse pixel_response;
    static unsigned long frame_count = 0;    
    static unsigned long prevtime;    
    unsigned long ulmillsec,currtime;    
    static unsigned long data_len = 0;

    int vid_status;
    RFB_SessionList *client_session = g_rfb_server_data.session_info;


    RFB_INT_ENTRY_MSG("\n");


#ifdef TIME_PROFILE
    if (frame_count == 0)
    {
        rfb_DbgOSGetClockTime(&prevtime);
    }
    else if (frame_count %100 == 0)
    {
        rfb_DbgOSGetClockTime(&currtime);

        ulmillsec = currtime-prevtime;

        printf("FPS ==>  %f, avg frame size : %d Bytes \n",100.0*1000/ulmillsec, data_len/100);

        prevtime = currtime;

        frame_count = -1U;

        data_len = 0;
    }

    frame_count ++;
#endif

    g_rfb_server_data.screen.screen_buffer = rfb_get_data_ptr();

    HDI2OSDGetVideoStatus(0,NULL,&vid_status, g_rfb_server_data.screen.port_nb);

    if (vid_status)
    {
        rfb_set_video_icon(g_rfb_server_data.screen.screen_buffer,g_rfb_server_data.screen.screen_rect.width-GREEN_RECT_WIDTH-5,5,GREEN_RECT_WIDTH,GREEN_RECT_HEIGHT, RFB_RED_RECT_COLOR);
    }

    g_rfb_server_data.vid_status = vid_status;
    
    while (client_session)
    {

        pixel_response.start_x =g_rfb_server_data.screen.screen_rect.start_x;
        pixel_response.start_y = g_rfb_server_data.screen.screen_rect.start_y;
        pixel_response.width = g_rfb_server_data.screen.screen_rect.width;
        pixel_response.height = g_rfb_server_data.screen.screen_rect.height;
#ifdef ZLIB_ENCODING

        pixel_response.encoding_type = RFB_ZLIB_ENCODING_TYPE;
        RFB_DBG_LOW_MSG("Sending FB to client x: %#x,  y: %#x   w:%#x  h: %#x, encoding : %#x\n",
                                            pixel_response.start_x,pixel_response.start_y,pixel_response.width,
                                             pixel_response.height, pixel_response.encoding_type);    

        data_len += rfbSendOneRectEncodingZlib(client_session->session.client_sock_fd, &pixel_response);
        
#elif defined HEXTILE_ENCODING_RFB
        pixel_response.encoding_type = RFB_HEXTILE_ENCODING_TYPE;


        RFB_DBG_LOW_MSG("Sending FB to client x: %#x,  y: %#x   w:%#x  h: %#x, encoding : %#x\n",
                                            pixel_response.start_x,pixel_response.start_y,pixel_response.width,
                                             pixel_response.height, pixel_response.encoding_type);    

        data_len += send_pixel_data_hextile_enc_to_client(client_session->session.client_sock_fd, &pixel_response);

#else
        pixel_response.encoding_type = RFB_RAW_ENCODING_TYPE;


        RFB_DBG_LOW_MSG("Sending FB to client x: %#x,  y: %#x   w:%#x  h: %#x, encoding : %#x\n",
                                            pixel_response.start_x,pixel_response.start_y,pixel_response.width,
                                             pixel_response.height, pixel_response.encoding_type);    
        
        data_len += send_pixel_data_to_client(client_session->session.client_sock_fd,
                                  &pixel_response,
                                  1);
#endif

        client_session = client_session->next_session;
    }

    rfb_release_data_ptr();

    remove_pending_requests();

    RFB_INT_EXIT_MSG("Send Complete\n");
    
    return 0;
}
unsigned long send_pixel_data_to_client(int32_t client_fd,RFB_PixelResponse *pixel_response,
                                uint32_t nb_responses)
{
    RFB_FBUpdateResponse fbresponse;
    uint32_t i=0;
    RFB_PixelResponse temp_pixel_response;
    uint32_t buf_len = 0;
    fbresponse.message_type =   RFB_FRAME_BUFFER_RESPONSE;
    fbresponse.nb_rectangles = rfb_host_nwbyteorder_conv16( nb_responses);

    RFB_DBG_LOW_MSG("Msg to client: %d  nb rectangle : %#x\n",fbresponse.message_type,fbresponse.nb_rectangles);
    
    memcpy(buffer_vnc,&fbresponse,sizeof(RFB_FBUpdateResponse)) ;
    buf_len+= sizeof(RFB_FBUpdateResponse);


    for (i=0;i< nb_responses;i++)
    {


        RFB_DBG_LOW_MSG("Planning to send the rect x:%u  y: %u   width: %u  height : %u\n",
                pixel_response[i].start_x,pixel_response[i].start_y,pixel_response[i].width,pixel_response[i].height);
        temp_pixel_response.start_x =rfb_host_nwbyteorder_conv16(pixel_response[i].start_x);
        temp_pixel_response.start_y = rfb_host_nwbyteorder_conv16(pixel_response[i].start_y);
        temp_pixel_response.width    = rfb_host_nwbyteorder_conv16(pixel_response[i].width);
        temp_pixel_response.height   = rfb_host_nwbyteorder_conv16(pixel_response[i].height);
        temp_pixel_response.encoding_type = rfb_host_nwbyteorder_conv32 (pixel_response[i].encoding_type);

        
        memcpy(buffer_vnc+buf_len,&temp_pixel_response,sizeof (RFB_PixelResponse));
        buf_len+= sizeof (RFB_PixelResponse);

        buf_len += rfb_load_pixel_data(client_fd,buffer_vnc+buf_len,&pixel_response[i]);

    }

    rfb_write_to_client(client_fd,buffer_vnc,buf_len);
    RFB_DBG_LOW_MSG("Written the Pixel data to client \n");

    return buf_len;

}            

int32_t rfb_write_pixel_data(int32_t client_fd,RFB_PixelResponse *pixel_response)
{
    return 0;
}

int32_t rfb_load_pixel_data(int32_t client_fd,void *buf,RFB_PixelResponse *pixel_response)
{

    char *line_buff = (char *)g_rfb_server_data.screen.screen_buffer;
    uint32_t buf_len = 0;
    RFB_INT_ENTRY_MSG("x: %u   y: %u   height : %u, Width : %u\n",pixel_response->start_x, pixel_response->start_y,pixel_response->height,pixel_response->width);
    RFB_DBG_LOW_MSG("Loading pixel data to the buffer\n");
    
    buf_len = pixel_response->height * pixel_response->width *  (g_rfb_server_data.screen.pixel_fmt.bits_per_pixel >> 3);
    memcpy(buf,line_buff,buf_len);
    RFB_INT_EXIT_MSG("\n");
    return buf_len;
}

uint32_t  rfb_write_to_client(int32_t fd,void *buff,uint32_t nb_bytes)
{
    uint32_t  bytes_written = 0;
    int32_t   write_status = 0;

    while (nb_bytes > bytes_written)
    {

        write_status = write(fd,buff,nb_bytes-bytes_written);

        if (write_status == -1)
        {
            bytes_written = -1;
            break;
        }
        else
        {
            bytes_written += write_status;
        }
    }
    
    return bytes_written;
}


