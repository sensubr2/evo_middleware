#ifndef __VNCDESIGN__
#define __VNCDESIGN__

#include "stdbool.h"
#include "system_common.h"
#include <sys/socket.h>



typedef struct VNC_IF_Rectangle_t
{
	uint32_t co_x;     /* starting co-ordinate x */
	uint32_t co_y;     /* Starting co-ordinate y */
	uint32_t height;   /* Height of the rectangle */
	uint32_t width;    /* Width of the rectangle */
}VNC_IF_Rectangle;

typedef struct VNC_IF_KeyEvents_t
{
	bool     isKeydown;  /* true (1) if key is pressed  */
	uint32_t key_value;  /* Key event received over VNC */ 
}VNC_IF_KeyEvents;


typedef enum
{
	VNC_IP_FAMILY_UNDEF = 0,
	VNC_IP_FAMILY_IPV4 = 1,
	VNC_IP_FAMILY_IPV6 = 2
}VNC_IP_FAMILY;

typedef struct VNC_IF_SessionID_t
{
	uint32_t        sesion_id; /* Session id */
	VNC_IP_FAMILY   ip_family; /* Ip family used */
	union {
	uint8_t  ipv4_address[4];
	uint8_t  ipv6_address[16];
	}ip_address;               /* client's ip address */
}VNC_IF_SessionID;


typedef struct VNC_IF_PixelFormat_t
{
	uint8_t  bits_per_pixel;
	uint8_t  depth;
	uint8_t  big_endian_flag;
	uint8_t  true_color_flag;
	uint16_t red_max;
	uint16_t green_max;
	uint16_t blue_max;
	uint8_t  red_shift;
	uint8_t  green_shift;
	uint8_t  blue_shift;
}VNC_IF_PixelFormat;


typedef struct VNC_IF_RGBColor_t
{
	uint8_t red;
	uint8_t green;
	uint8_t blue;
	uint8_t padding;
}VNC_IF_RGBColor;


typedef struct VNC_IF_PaletteInfo_t
{
	uint8_t   nb_entries;  /* number of palette entries. Shall be 0 if CLUT is unused */
	VNC_IF_RGBColor *clut_entry; /* CLUT table */ 
}VNC_IF_PaletteInfo;


typedef struct VNC_IF_ScreenInfo_t
{
	void          *screen_buffer;/* Memory used for storing frame buffer by vnc. Allocated by RUM (user of VNC lib) */
	VNC_IF_Rectangle screen_rect;   /* Height, width, co-ordinates of the frame to be shared over vnc */
	uint32_t      pitch;         /* nb of bytes per row in the frame buffer */
	VNC_IF_PixelFormat  pixel_fmt;     /* pixel format associated with the frame buffer */
	VNC_IF_PaletteInfo  palette;       /* palette used  */
}VNC_IF_ScreenInfo;



/* The callback function shall not block, the memory for key_events will be allocated and freed by vnc lib */
typedef void (*VNC_KeyEventCallback)(VNC_IF_SessionID session_id, VNC_IF_KeyEvents *vnc_keyevents);

/* If session_id is 0 then the notification is for all the sessions */
typedef void (*VNC_SessionStartCallback)(VNC_IF_SessionID session_id); 
typedef void (*VNC_SessionStopCallback)(VNC_IF_SessionID session_id); 

typedef void (*VNC_FBUpdateRequestCallback)(uint32_t fb_update_request_id,VNC_IF_ScreenInfo *vnc_fb);


typedef struct VNC_IF_Callback_t
{
	VNC_KeyEventCallback      key_notify_fn;   /* On receiving a key from remote client */
	VNC_SessionStartCallback  session_start_fn;/* callback to notify, If a client has accepted */
	VNC_SessionStopCallback   session_stop_fn; /* callback to notify, If a client connection has closed/Rejected */
	VNC_FBUpdateRequestCallback     fb_update_fn;    /* callback to get the required frame buffer from RUM */
}VNC_IF_Callback;



#define	VNC_IF_CALLBACK_BITMASK_UNDEF     0x0
#define	VNC_IF_CALLBACK_KEY_EVENTS     	 0x01 /* Notification for Key event */
#define	VNC_IF_CALLBACK_SESSION_START  0x02  /* Client connected notification */
#define	VNC_IF_CALLBACK_SESSION_STOP    0x04  /* Client disconnected notification */
#define	VNC_IF_CALLBACK_REQUEST_FB_UPDATE  0x08   /* Frame buffer update callback - The callback shall update the frame buffer 
	                                            and give a completion notification via VNC_NotifyFBUpdateComplete() */





typedef enum
{
	VNC_IF_AUTHENTICATION_UNDEF = 0,
	VNC_IF_AUTHENTICATION_NONE    = 1,  /* No username/Password required to authenticate*/
	VNC_IF_AUTHENTICATION_ENABLED = 2   /* username and password required to authenticate */
}VNC_IF_AUTHENTICATION;


typedef enum
{
	VNC_PASSTHRU_KEY_EVENTS,
	VNC_PROCESS_KEY_EVENTS
}VNC_KEY_EVENT_HANDLING;


typedef struct VNC_IF_InitParams_t
{
	VNC_IF_ScreenInfo screen;              /* frame buffer parameters */
	uint16_t    port_nb;             /* port number, on which server shall wait on */
	uint16_t    max_session;         /* max number of sessions allowed */
	uint32_t    connection_timeout;  /* Timeout for a connection in ms */
	VNC_IF_AUTHENTICATION auth;         /* Authentication configuration */
}VNC_IF_InitParams;


typedef enum
{
	VNC_IF_SERVER_STATUS_UNDEF = 0, /* undefined server status */
	VNC_IF_SERVER_INITIALIZED = 1, /* Server is initialised */
	VNC_IF_SERVER_RUNNING     = 2, /* Server is Running and no clients are connected */
	VNC_IF_SERVER_CONNECTED   = 3, /* Server is connected to vnc clients */
	VNC_IF_SERVER_STOPPED     = 4, /* Server is stopped */
	VNC_IF_SERVER_TERMINATED  = 5  /* Server is un-initialised */
}VNC_IF_SERVER_STATUS;


typedef enum 
{
	VNC_NO_ERROR = 0, /* No error returned */
	VNC_BAD_PARAMETER = 1,
	VNC_BAD_STATE = 2,
	VNC_ERROR = 3     /* VNC Server API has failed */
}VNC_STATUS;



SYSTEM_STATUS VNC_IF_ServerInit(VNC_IF_InitParams *init_params_p); 
SYSTEM_STATUS VNC_IF_ServerStart(void); 
SYSTEM_STATUS VNC_IF_ServerStop(void);
SYSTEM_STATUS VNC_IF_GetServerStatus(VNC_IF_SERVER_STATUS *server_status);
SYSTEM_STATUS VNC_IF_GetSessionStatus(uint16_t *nb_session,VNC_IF_SessionID *session_id); 
/* the valid_callback_flags shall have the or-ed values of the enums defined in VNC_CALLBACK_BITMASK */
SYSTEM_STATUS VNC_IF_RegisterCallback(uint32_t valid_callback_flags, VNC_IF_Callback *callback);

SYSTEM_STATUS VNC_IF_UpdateDirtyRectangles(uint32_t nb_rectangles, VNC_IF_Rectangle *rect);

 
 SYSTEM_STATUS VNC_IF_SendBellMsg(VNC_IF_SessionID session_id); 
 SYSTEM_STATUS VNC_IF_SendServerCutMsg(char *server_cut_msg);
 SYSTEM_STATUS VNC_IF_ServerTerm(void);

 SYSTEM_STATUS  VNC_IF_UpdateScreenInfo(VNC_IF_ScreenInfo screen_info);
#endif
