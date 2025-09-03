#ifndef __RFB_FB_H__
#define __RFB_FB_H__


#include "rfb_if.h"

#define RFB_FRAME_BUFFER_RESPONSE 0
#define RFB_RAW_ENCODING_TYPE     0
#define RFB_HEXTILE_ENCODING_TYPE 5
#define RFB_ZLIB_ENCODING_TYPE     6
#define RFB_RAW_DESKTOPSIZE_PSEUDO_ENCODING (-223)

#define RFB_MINIMUM_DISTANCE_FOR_MERGING  (20)
#define RFB_MAX_WRITE_BYTES (5000)
#if 0
typedef struct RFB_Rectangle_Coord_t
{
    uint32_t start_x;     /*!< starting co-ordinate x */
    uint32_t start_y;     /*!< Starting co-ordinate y */
    uint32_t end_x;      /*!<  ending  co-ordinate x  */
    uint32_t end_y;       /*!<  ending co-ordinate y  */
}RFB_Rectangle_Coord;


/*
RFB_FBUpdateRequest
The information regarding FB updates from clients are stored using this type
*/
typedef struct RFB_FBUpdateRequest_t
{
    uint32_t           time;         /* time in units of ticks */
    RFB_IF_Rectangle   rect;         /* rectangle */
}RFB_FBUpdateRequest;
#endif
typedef struct RFB_FBUpdateStatus_t
{
    uint32_t fb_update_request_id;
    uint32_t fb_update_status;
}RFB_FBUpdateStatus;

typedef struct RFB_FBUpdateResponse_t
{
    uint8_t message_type;
    uint8_t padding;
    uint16_t nb_rectangles;
}RFB_FBUpdateResponse;

typedef struct RFB_PixelResponse_t
{
    uint16_t start_x;
    uint16_t start_y;
    uint16_t width;
    uint16_t height;
    int32_t  encoding_type;
}RFB_PixelResponse;

SYSTEM_STATUS handle_fb_updation_complete(RFB_EventData *event_info);

void remove_pending_requests(void);

void service_fb_update_request(void);
//void clean_servers_dirty_rectangle(void);
void handle_screen_info_updates(RFB_EventData *event_info);
void clean_pending_fb_updates(void);
SYSTEM_STATUS add_pending_requests(int32_t set_request_id);

unsigned long send_pixel_data_to_client(int32_t client_fd,RFB_PixelResponse *pixel_response,
                                uint32_t nb_responses);
int32_t rfb_write_pixel_data(int32_t client_fd,RFB_PixelResponse *pixel_response);
uint32_t rfb_write_to_client(int32_t fd,void *buff,uint32_t nb_bytes);

int32_t rfb_load_pixel_data(int32_t client_fd,void *buf,RFB_PixelResponse *pixel_response);


#endif



