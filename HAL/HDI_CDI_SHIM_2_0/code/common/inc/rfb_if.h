/*****************************************************************************
*  Copyright (c) 2011       : NDS
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        		: Evolution
*  Task/Module Name    	    : RFB Server
*  File Name           		: vnc_if.h
*  Author              		: Karthik S & Sivakumar A
*  Originated          		: 16/09/2011
*
*  Description         		: Data structures, enumerations and function declarations for RFB Server 
*                             are given here
******************************************************************************/

#ifndef __RFB_IF_H__
#define __RFB_IF_H__

#include <stdbool.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <errno.h>
#include <unistd.h>
#include <poll.h>
#include <netinet/in.h>


/**
 * @defgroup RFB_SERVER_API RFB_SERVER_API
 */


 /**
 * @addtogroup RFB_SERVER_API
 * @{
 *
 * Virtual Network Computing (RFB) is a graphical desktop sharing system that uses the RFB protocol
 * to remotely control another computer. It transmits the keyboard and mouse events from one computer to another,
 * relaying the graphical screen updates back in the other direction, over a network.
 * The RFB_SERVER_API library provides interfaces to manage the RFB server.
 */

 
/*!
 *  \brief  Component ID for RFB .
 */
#define RFB_COMP_ID         0x80


/*!
 *  \brief  Interface ID for RFB server.
 */
#define RFB_IF_ID           0x81


/*!
 *  \brief  The error status is given by the following enumeration.
 */
typedef enum 
{
    RFB_NO_ERROR       = 0, /*!< No error returned */
    RFB_BAD_PARAMETER  = 1, /*!< Bad parameter */
    RFB_BAD_STATE      = 2, /*!< Invalid state */
    RFB_RESOURCE_ERROR = 3, /*!< Resource Error */
    RFB_ERROR          = 4  /*!< RFB Server API has failed */
}RFB_STATUS;


/*!
 *  \brief  This definition indicates the succesful execution of the RFB Server API
 */
#define RFB_IF_STATUS_OK    (SYSTEM_MAKE_COMPONENT_STATUS(RFB_COMP_ID, RFB_IF_ID, \
                            SEVERITY_NONE, RFB_NO_ERROR))

/*!
 *  \brief  This definition indicates that the parameter provided to the RFB Server API is invalid
 */
#define RFB_IF_BAD_PARAM    (SYSTEM_MAKE_COMPONENT_STATUS(RFB_COMP_ID, RFB_IF_ID, \
                            SEVERITY_NONE, RFB_BAD_PARAMETER))

/*!
 *  \brief  This indicates that the RFB Server API is called when the system is invalid
 */
#define RFB_IF_BAD_STATE    (SYSTEM_MAKE_COMPONENT_STATUS(RFB_COMP_ID, RFB_IF_ID, \
                            SEVERITY_NONE, RFB_BAD_STATE))

/*!
 *  \brief  This indicates that the RFB Server API has failed due to resource availability
 */
#define RFB_IF_RESOURCE_ERROR   (SYSTEM_MAKE_COMPONENT_STATUS(RFB_COMP_ID, RFB_IF_ID, \
                            SEVERITY_NONE, RFB_RESOURCE_ERROR))

/*!
 *  \brief  This indicates that the RFB Server API has failed for unknown reasons
 */
#define RFB_IF_STATUS_NOT_OK    (SYSTEM_MAKE_COMPONENT_STATUS(RFB_COMP_ID, RFB_IF_ID, \
                            SEVERITY_NONE, RFB_ERROR))

/*
 *  The below macros RFB_IF_CALLBACK_* shall be used as a parameter to RFB_RegisterCallback(), 
 *  which informs the API about the valid callbacks that’s intended to be modified by the caller.
*/

/*!
 *  \brief  callback Notification for Key event. Shall be registered by RFB_RegisterCallback()
 */

#define     RFB_IF_CALLBACK_KEY_EVENTS       0x01

/*!
 *  \brief  callback Notification for session start. Shall be registered by RFB_RegisterCallback()
 */

#define     RFB_IF_CALLBACK_SESSION_START   0x02 

/*!
 *  \brief  callback Notification for session disconnect. Shall be registered by RFB_RegisterCallback()
 */
  
#define     RFB_IF_CALLBACK_SESSION_STOP    0x04


/*!
 *  \brief  callback Notification for FB update. Shall be registered by RFB_RegisterCallback()
 *   The callback shall update the frame buffer and give a completion notification via RFB_NotifyFBUpdateComplete()
 */
#define     RFB_IF_CALLBACK_REQUEST_FB_UPDATE  0x08   


#define RFB_SD_PORT_SELECT (0xA001)
#define RFB_HD_PORT_SELECT (0xA002)

/*!
 *  \brief  The rectangle parameters are stored as given in below structure
 */


typedef struct RFB_IF_Rectangle_t
{
    uint32_t start_x;     /*!< starting co-ordinate x */
    uint32_t start_y;     /*!< Starting co-ordinate y */
    uint32_t height;      /*!< Height of the rectangle */
    uint32_t width;       /*!< Width of the rectangle */
}RFB_IF_Rectangle;


/*!
 *  \brief  The key events shall be sent to clients of RFB lib, using the below interface
 */

typedef struct RFB_IF_KeyEvents_t
{
    bool     key_status;  /*!< - true (1) if key is pressed  */
    uint32_t key_value;  /*!< Key event received over RFB */ 
}RFB_IF_KeyEvents;


/*!
 *  \brief  The below structure defines the pixel format of the frame buffer 
 */
typedef struct RFB_IF_PixelFormat_t
{
    uint8_t  bits_per_pixel;   /*!<  Bits per Pixel of the frame buffer */
    uint8_t  depth;            /*!<  Depth */ 
    uint8_t  big_endian_flag;  /*!<  Is the pixel data represented as big endian */
    uint8_t  true_color_flag;  /*!<  Is the pixel format true colour or pallete based */
    uint16_t red_max;          /*!<  max red value */
    uint16_t green_max;        /*!<  max green value */
    uint16_t blue_max;         /*!<  max blue value */
    uint8_t  red_shift;        /*!<  How many bytes is red color shifted left */
    uint8_t  green_shift;      /*!<  How many bytes is Green color shifted left */
    uint8_t  blue_shift;       /*!<  How many bytes is blue color shifted left */
}RFB_IF_PixelFormat;



/*!
*  \brief  The rgb color format needed for CLUT table shall use the below structure.
*/
typedef struct RFB_IF_RGBColor_t
{
    uint8_t red;      /*!<  Red Color Pixel data */
    uint8_t green;    /*!<  Green Color Pixel data */
    uint8_t blue;     /*!<  Blue color pixel data */
    uint8_t padding;  /*!<  Padding data */
}RFB_IF_RGBColor;

/*!
*  \brief  The palette entry  shall use the below structure
*/
typedef struct RFB_IF_PaletteInfo_t
{
    uint8_t          nb_entries;  /*!<  number of palette entries. Shall be 0 if CLUT is unused */
    RFB_IF_RGBColor  *clut_entry; /*!<  CLUT table */ 
}RFB_IF_PaletteInfo;

/*!
*  \brief  The frame buffer parameters shall  be stored in the below structure
*/
typedef struct RFB_IF_ScreenInfo_t
{
    void                *screen_buffer;/*!<  Memory used for storing frame buffer by vnc. Allocated by RUM (user of RFB lib) */
    RFB_IF_Rectangle    screen_rect;   /*!<  Height, width, co-ordinates of the frame to be shared over vnc */
    uint32_t            pitch;         /*!<  nb of bytes per row in the frame buffer */
    RFB_IF_PixelFormat  pixel_fmt;     /*!<  pixel format associated with the frame buffer */
    RFB_IF_PaletteInfo  palette;       /*!<  palette used  */
    uint32_t port_nb;
}RFB_IF_ScreenInfo;


/*!
*  \brief  This enumeration classifies the connection as IPV4 or IPV6
*/
typedef enum
{
    RFB_IP_FAMILY_UNDEF = 0,  /*!< Invalid entry */
    RFB_IP_FAMILY_IPV4  = 1,  /*!< IPV4 connection */
    RFB_IP_FAMILY_IPV6  = 2   /*!< IPV6 Connection */
}RFB_IP_FAMILY;


/*!
*  \brief  The client details are manages using this struucture
*/
typedef struct RFB_IF_SessionID_t
{
    uint32_t        session_id; /*!< Session id */
    RFB_IP_FAMILY   ip_family;  /*!< Ip family used */
    union 
    {
        uint8_t  ipv4_address[4];  /*!< If IPV4 address is used */
        uint8_t  ipv6_address[16]; /*!< If IPV6 Address is used */
    }ip_address;               /*!< client's ip address */
}RFB_IF_SessionID;


/*!
*  \brief  This enumeration shall be used to indicate if authentication is required or not.
*/
typedef enum
{
    RFB_IF_AUTHENTICATION_UNDEF = 0,    /*!< Invalid security type */
    RFB_IF_AUTHENTICATION_NONE    = 1,  /*!< No username/Password required to authenticate*/
    RFB_IF_AUTHENTICATION_ENABLED = 2   /*!< username and password required to authenticate */
}RFB_IF_AUTHENTICATION;



/*!
*  \brief  The server status is given by the following enumeration
*/
typedef enum
{
    RFB_IF_SERVER_STATUS_UNDEF = 0, /*!< undefined server status */
    RFB_IF_SERVER_INITIALIZED = 1,  /*!< Server is initialised */
    RFB_IF_SERVER_RUNNING     = 2,  /*!< Server is Running and no clients are connected */
    RFB_IF_SERVER_CONNECTED   = 3,  /*!< Server is connected to vnc clients */
    RFB_IF_SERVER_STOPPED     = 4,  /*!< Server is stopped */
    RFB_IF_SERVER_TERMINATED  = 5   /*!< Server is un-initialised */
}RFB_IF_SERVER_STATUS;



/*!
*  \brief  The initialization parameters of RFB server is passed using this structure
*/
typedef struct RFB_IF_InitParams_t
{
    RFB_IF_ScreenInfo     screen;              /*!< frame buffer parameters */
    uint32_t              connection_timeout;  /*!< Timeout for a connection in ms */
    RFB_IF_AUTHENTICATION auth;                /*!< Authentication configuration */
}RFB_IF_InitParams;


/*===========================================================================*/
/**  @brief  - The RFB server shall make this callback with the keys received from the clients. 
  * The callback function shall not be blocked and the memory for vnc_keyevents will be allocated and 
  * freed by RFB server.
  *
  *  @param[in] session_id       #RFB_IF_SessionID* - Session id for which Key is received
  *  @param[out] vnc_keyevents   #RFB_IF_KeyEvents* - Key event received
  *
  *  @sa RFB_IF_RegisterCallback
  */
/*===========================================================================*/

typedef void (*RFB_KeyEventCallback)(RFB_IF_SessionID *session_id, RFB_IF_KeyEvents *vnc_keyevents);



/*===========================================================================*/
/**  @brief The RFB server shall make the callback notification if any client is connected to  it.  
  *
  *  @param[in] session_id  #RFB_IF_SessionID*  - Session information for the connected client 
  *
  *  @pre  The RFB server shall connect to a client succesfully  
  *
  *  @sa RFB_IF_ServerStart, RFB_IF_RegisterCallback
  */
/*===========================================================================*/
typedef void (*RFB_SessionStartCallback)(RFB_IF_SessionID *session_id); 


/*===========================================================================*/
/**  @brief The RFB server shall make the callback notification if any client is disconnected. 
  *
  *  @param[in] session_id  #RFB_IF_SessionID*  - Session information for the disconnected client 
  *
  *  @pre  The RFB server shall disconnect to a client succesfully  
  *
  *  @sa RFB_IF_ServerStart, RFB_IF_RegisterCallback
  */
/*===========================================================================*/

typedef void (*RFB_SessionStopCallback)(RFB_IF_SessionID *session_id); 


/*===========================================================================*/
/**  @brief The RFB server shall request for the frame buffer whenever the 
  *  vnc clients request for the same using the below callback.
  *  The RFB server shall manage a list of dirty rectangles and identify that if 
  *  the requested rectangles are dirty or not. If the requested rectangle is dirty 
  *  then RFB server shall request for frame buffer update.
  *  
  *   Note: - The above callback will be unused for first phase. So the implementation shall not be done.
  *
  *  @param[in] fb_update_request_id  #uint32_t - Identifier for FB Update request
  *  @param[out] vnc_fb  #RFB_IF_ScreenInfo* - Screen params which needs an update
  *
  *  @retval             #RFB_IF_STATUS_OK if request is successful,
  *  @retval             #RFB_IF_BAD_PARAM Bad Parameter.
  *  @retval             #RFB_IF_BAD_STATE Server is in incorrect state for performing this operation,
  *  @retval             #RFB_IF_RESOURCE_ERROR Unable to get the required resources.
  *  @retval             #RFB_IF_STATUS_NOT_OK Failed for unknown reasons.
  *
  *  @pre  The RFB server shall be started and connected to clients. And client shall request for FB update   
  *  @post The server waits for RFB_IF_NotifyFBUpdateComplete() to send out the buffer to the clients
  *
  *  @sa RFB_IF_ServerStart,RFB_IF_UpdateDirtyRectangles,RFB_IF_NotifyFBUpdateComplete,RFB_IF_RegisterCallback
  */
/*===========================================================================*/
typedef void (*RFB_FBUpdateRequestCallback)(uint32_t fb_update_request_id,RFB_IF_ScreenInfo *vnc_fb);

/*!
*  \brief  The structure which manages the callbacks registered. Its used by RFB_IF_RegisterCallback()
*/
typedef struct RFB_IF_Callback_t
{
    RFB_KeyEventCallback         key_notify_fn;   /*!<  On receiving a key from remote client */
    RFB_SessionStartCallback     session_start_fn;/*!<  callback to notify, If a client has accepted */
    RFB_SessionStopCallback      session_stop_fn; /*!<  callback to notify, If a client connection has closed/Rejected */
    RFB_FBUpdateRequestCallback  fb_update_fn;    /*!<  callback to get the required frame buffer from RUM */
}RFB_IF_Callback;


/*===========================================================================*/
/**  @brief It initializes the server with the init parameters supplied.
  *  It also creates the vnc server task if its called for the first time.
  *
  *  @param[in] init_params_p  #RFB_IF_InitParams* - Initialisation parameters
  *
  *  @retval             #RFB_IF_STATUS_OK if request is successful,
  *  @retval             #RFB_IF_BAD_PARAM Bad Parameter.
  *  @retval             #RFB_IF_BAD_STATE Server is in incorrect state for performing this operation,
  *  @retval             #RFB_IF_RESOURCE_ERROR Unable to get the required resources.
  *  @retval             #RFB_IF_STATUS_NOT_OK Failed for unknown reasons.
  *
  *  @pre  The RFB server shall be terminated or uninitialised
  *  @post The resources, tasks needed for RFB server's operation shall be created
  *
  *  @sa RFB_IF_ServerTerm
  */
/*===========================================================================*/
SYSTEM_STATUS RFB_IF_ServerInit(RFB_IF_InitParams *init_params_p); 


/*===========================================================================*/
/**  @brief It informs the RFB server task to create a socket and listen on it for client interaction. 
  *
  *  @retval             #RFB_IF_STATUS_OK if request is successful,
  *  @retval             #RFB_IF_BAD_PARAM Bad Parameter.
  *  @retval             #RFB_IF_BAD_STATE Server is in incorrect state for performing this operation,
  *  @retval             #RFB_IF_RESOURCE_ERROR Unable to get the required resources.
  *  @retval             #RFB_IF_STATUS_NOT_OK Failed for unknown reasons.
  *
  *  @pre  The RFB server shall be initialized or it shall be stopped.
  *  @post The server will create sockets and listen on it for any client activity.
  *
  *  @sa RFB_IF_ServerInit, RFB_IF_ServerStop
  */
/*===========================================================================*/
SYSTEM_STATUS RFB_IF_ServerStart(void); 



/*===========================================================================*/
/**  @brief It informs the RFB server to post the pending key events, clear all the outstanding
  *  frame buffer update requests from clients and close the sockets 
  *
  *  @retval             #RFB_IF_STATUS_OK if request is successful,
  *  @retval             #RFB_IF_BAD_PARAM Bad Parameter.
  *  @retval             #RFB_IF_BAD_STATE Server is in incorrect state for performing this operation,
  *  @retval             #RFB_IF_RESOURCE_ERROR Unable to get the required resources.
  *  @retval             #RFB_IF_STATUS_NOT_OK Failed for unknown reasons.
  *
  *  @pre  The RFB server shall be started.
  *  @post The server close all client connections and close the server sockets.
  *
  *  @sa RFB_IF_ServerInit, RFB_IF_ServerStart, RFB_IF_ServerTerm
  */
/*===========================================================================*/
SYSTEM_STATUS RFB_IF_ServerStop(void); 

/*===========================================================================*/
/**  @brief It provides the current status of the RFB server. 
  *  This API shall block till the RFB server handles all the pending requests. 
  *
  *  @param[in] server_status   #RFB_IF_SERVER_STATUS* - Pointer to the server_status
  *  @param[out] server_status  #RFB_IF_SERVER_STATUS* - Server Status
  *  @retval             #RFB_IF_STATUS_OK if request is successful,
  *  @retval             #RFB_IF_BAD_PARAM Bad Parameter.
  *  @retval             #RFB_IF_RESOURCE_ERROR Unable to get the required resources.
  *  @retval             #RFB_IF_STATUS_NOT_OK Failed for unknown reasons.
  *
  *  @post The server status is returned
  *
  *  @sa RFB_IF_GetSessionInfo
  */
/*===========================================================================*/
SYSTEM_STATUS RFB_IF_GetServerStatus(RFB_IF_SERVER_STATUS *server_status);



/*===========================================================================*/
/**  @brief It retrieves the current status and details of the RFB clients if any. 
  *  The memory for session_id shall be allocated by caller and the size of which shall
  *  be max_session given during initialisation.   
  *  Note:- This API shall block the caller till the RFB server handles all the pending requests. 
  *
  *  @param[in] nb_session  #uint16_t* - number of sessions for which memory is allocated
  *  @param[out] nb_session  #uint16_t* - Number of active sessions
  *  @param[in] session_id  #RFB_IF_SessionID*  - pointer to the session list 
  *  @param[out] session_id  #RFB_IF_SessionID*  - Session information for all the active sessions 
  *
  *  @retval             #RFB_IF_STATUS_OK if request is successful,
  *  @retval             #RFB_IF_BAD_PARAM Bad Parameter.
  *  @retval             #RFB_IF_BAD_STATE Server is in incorrect state for performing this operation,
  *  @retval             #RFB_IF_RESOURCE_ERROR Unable to get the required resources.
  *  @retval             #RFB_IF_STATUS_NOT_OK Failed for unknown reasons.
  *
  *  @pre  The RFB server shall be initialised.   
  *  @post The server returns the details of clients if any.
  *
  *  @sa RFB_IF_ServerStart,RFB_IF_GetServerStatus
  */
/*===========================================================================*/
SYSTEM_STATUS RFB_IF_GetSessionInfo(uint16_t *nb_session,RFB_IF_SessionID *session_id); 

/*===========================================================================*/
/**  @brief It registers/unregisters the interested callbacks with the server. 
  *   The valid_callback_flags shall have the or-ed values of RFB_IF_CALLBACK_**   
  *   To unregister the callbacks, the valid_callback_flags shall have the 
  *   appropriate bitmasks set and those callback functions shall be NULL.
  *
  *  @param[in] valid_callback_flags  #uint32_t - Flags that indicates the callbacks 
  *                                               whether it needs to be registered/unregistered
  *  @param[in] callback              #RFB_IF_Callback* - Actual callback functions 
  *  
  *
  *  @retval             #RFB_IF_STATUS_OK if request is successful,
  *  @retval             #RFB_IF_BAD_PARAM Bad Parameter.
  *  @retval             #RFB_IF_BAD_STATE Server is in incorrect state for performing this operation,
  *  @retval             #RFB_IF_RESOURCE_ERROR Unable to get the required resources.
  *  @retval             #RFB_IF_STATUS_NOT_OK Failed for unknown reasons.
  *
  *  @pre  The RFB server shall be initialised.   
  *  @post The server registers the callbacks.
  *
  *  @sa RFB_IF_ServerStart,RFB_SessionStopCallback, RFB_SessionStartCallback, RFB_KeyEventCallback
  */
/*===========================================================================*/
SYSTEM_STATUS RFB_IF_RegisterCallback(uint32_t valid_callback_flags, RFB_IF_Callback *callback);

/*===========================================================================*/
/**  @brief The completion of frame buffer update request by vnc server using registered callback 
  *  (RFB_FBUpdateRequestCallback  )  be signaled using this API. 
  *  The fb_update_request_id shall be the same given during callback. 
  *  The fb_update_status flag shall be 0 for success and non-zero for failure of FB updation.
  *
  *  @param[in] fb_update_request_id  #uint32_t - FB update request Id given in RFB_FBUpdateRequestCallback()
  *  @param[in] fb_update_status      #uint32_t - status of completion (0=Failure, 1=Success)  
  *  
  *
  *  @retval             #RFB_IF_STATUS_OK if request is successful,
  *  @retval             #RFB_IF_BAD_PARAM Bad Parameter.
  *  @retval             #RFB_IF_BAD_STATE Server is in incorrect state for performing this operation,
  *  @retval             #RFB_IF_RESOURCE_ERROR Unable to get the required resources.
  *  @retval             #RFB_IF_STATUS_NOT_OK Failed for unknown reasons.
  *
  *  @pre  The RFB server shall be started and clients are connected to it. 
  *        And the server has called RFB_FBUpdateRequestCallback()
  *  @post Updated frame buffer shall be sent to the client.
  *
  *  @sa RFB_IF_ServerStart,RFB_FBUpdateRequestCallback,RFB_IF_UpdateDirtyRectangles
  */
/*===========================================================================*/

SYSTEM_STATUS RFB_IF_NotifyFBUpdateComplete(uint32_t fb_update_request_id, uint32_t fb_update_status);

/*===========================================================================*/
/**  @brief Any updates in the frame buffer and its parameters shall be updated using this API.
  *  This API shall inform the RFB client to update the frame buffer parameters. 
  *  The caller shall free up the memory allocated for the previous frame buffer after invoking this API.
  *
  *  @param[in] screen_info  #RFB_IF_ScreenInfo* - New screen parameters
  *
  *  @retval             #RFB_IF_STATUS_OK if request is successful,
  *  @retval             #RFB_IF_BAD_PARAM Bad Parameter.
  *  @retval             #RFB_IF_BAD_STATE Server is in incorrect state for performing this operation,
  *  @retval             #RFB_IF_RESOURCE_ERROR Unable to get the required resources.
  *  @retval             #RFB_IF_STATUS_NOT_OK Failed for unknown reasons.
  *
  *  @pre  The RFB server shall be started and clients are connected to it
  *  @post The desktop size encoding shall be sent to all the clients to update the Screen resolution
  *
  *  @sa RFB_IF_ServerStart
  */
/*===========================================================================*/
SYSTEM_STATUS RFB_IF_UpdateScreenInfo(RFB_IF_ScreenInfo *screen_info);

/*===========================================================================*/
/**  @brief This API sends the bell message to the specific client as given in session_id
  *
  *  @param[in] session_id  #RFB_IF_SessionID* - Session ID to which the bell msg has to be sent
  *
  *  @retval             #RFB_IF_STATUS_OK if request is successful,
  *  @retval             #RFB_IF_BAD_PARAM Bad Parameter.
  *  @retval             #RFB_IF_BAD_STATE Server is in incorrect state for performing this operation for performing this operation,
  *  @retval             #RFB_IF_RESOURCE_ERROR Unable to get the required resources.
  *  @retval             #RFB_IF_STATUS_NOT_OK Failed for unknown reasons.
  *
  *  @pre  The RFB server shall be started and clients are connected to it
  *  @post The bell message will be sent to the specified client
  *
  *  @sa RFB_IF_ServerStart
  */
/*===========================================================================*/

SYSTEM_STATUS RFB_IF_SendBellMsg(RFB_IF_SessionID *session_id); 

/*===========================================================================*/
/**  @brief It provides the text message copied by server application. 
  *  The same shall be sent to all the clients
  *
  *  @param[in] server_cut_msg  #char* - Text message thats to be sent to all clients
  *
  *  @retval             #RFB_IF_STATUS_OK if request is successful,
  *  @retval             #RFB_IF_BAD_PARAM Bad Parameter.
  *  @retval             #RFB_IF_BAD_STATE Server is in incorrect state for performing this operation for performing this operation,
  *  @retval             #RFB_IF_RESOURCE_ERROR Unable to get the required resources.
  *  @retval             #RFB_IF_STATUS_NOT_OK Failed for unknown reasons.
  *
  *  @pre  The RFB server shall be started and clients are connected to it
  *  @post The text message will be sent to all the connected clients
  *
  *  @sa RFB_IF_ServerStart
  */
/*===========================================================================*/

SYSTEM_STATUS RFB_IF_SendServerCutMsg(char *server_cut_msg);


/*===========================================================================*/
/**  @brief It provides the current version of the RFB component 
  *
  *  @param[in] pStaticVersionString   #char* - Memory for storing version string
  *  @param[out] pStaticVersionString  #char* - Actual version string
  *
  *  @retval             #RFB_IF_STATUS_OK if request is successful,
  *  @retval             #RFB_IF_BAD_PARAM Bad Parameter.
  *
  */
/*===========================================================================*/
SYSTEM_STATUS RFB_GetVersionString(char* pStaticVersionString);


/*===========================================================================*/
/**  @brief It frees up all the resources used by the RFB server and de-initialises it.
  *
  *  @retval             #RFB_IF_STATUS_OK if request is successful,
  *  @retval             #RFB_IF_BAD_PARAM Bad Parameter.
  *  @retval             #RFB_IF_BAD_STATE Server is in incorrect state for performing this operation,
  *  @retval             #RFB_IF_RESOURCE_ERROR Unable to get the required resources.
  *  @retval             #RFB_IF_STATUS_NOT_OK Failed for unknown reasons.
  *
  *  @pre  The server shall be stopped .
  *  @post The server shall be terminated and all dynamic resources will be freed up.
  *
  *  @sa RFB_IF_ServerInit, RFB_IF_ServerStop
  */
/*===========================================================================*/
SYSTEM_STATUS RFB_IF_ServerTerm(void);

 /** @} RFB_SERVER_API */


 char *rfb_get_fifo_name();

 
#endif /* __RFB_IF_H__ */

