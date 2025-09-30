/*
Copyright (c) NDS Limited 2008

P R O P R I E T A R Y  &  C O N F I D E N T I A L

The copyright of this code and related documentation together with
any other associated intellectual property rights are vested in
NDS Limited and may not be used except in accordance with the terms
of the license that you have entered into with NDS Limited.
Use of this material without an express license from NDS Limited
shall be an infringement of copyright and any other intellectual
property rights that may be incorporated with this material.
*/

#ifndef IBIP_API_H
#define IBIP_API_H

/**************************************************************************//**
@file ibip_api.h
@brief Integrated Broadcast IP solution (IBIP) Module API
@addtogroup IBIP_API_COMPONENT
* The following component interface belongs to the IBIP API component.\n
* This file contains the definitions and functions of the 
* Integrated Broadcast IP solution (IBIP) API.\n
* This API is external and used by the native application.\n
*
* \n author: Grumbach Mikael
* \n date: 01/08/2008
* \n version: 1.0.0 Draft A
* \n file: ibip_api.h
*
* Read document VERN3-API-1016-Session Management for Pre-Encrypted Content - CA API.
* @{
******************************************************************************/

/******************************************************************************
*   Constant definitions.
******************************************************************************/
/** @addtogroup IBIP_API_CONSTANT Definition of constants
* @{
*/
#define MAX_DESCRIPTORS_BUF_LENGTH  256 /*!< @brief Maximum length of descriptors. 
                                             This is only for constant allocation, if size is greater
                                             than this, the verifier will use additional buffers */
#define MAX_NUM_OF_ENTRIES           10 /*!< @brief Max number of registered function in table.
                                             This is only for constant allocation, if size is greater
                                             than this, the verifier will use additional buffers */
#define TEMP_X_CONNECTION      80000000 /*!< @brief This value will be used when the native application can not generate x_connection*/
#define TEMP_SESSION_ID               0 /*!< @brief This value will be used when the native application can not generate unique session id.
                                             If this value is being used than no other sessions can be created*/

#define MAX_SERVER_URL_LENGTH       256

#define NDS_POS_NO_CHANGE    0xFFFFFFFF
/** @}
*/
/* End of IBIP_API_CONSTANT group belonging */

/*******************************************************************
*   Statuses and Enums definitions.
********************************************************************/
     
/** @addtogroup IBIP_API_STATUSES Definition of IBIP API return statuses
* @{
*/
#define IBIP_STATUS_OK                      0   /*!< @brief IBIP status success */
#define IBIP_STATUS_FAIL                    1   /*!< @brief IBIP status failure */
#define IBIP_STATUS_NO_FREE_CONTEXT         2   /*!< @brief IBIP status no free context */
#define IBIP_STATUS_INVALID_POSITION        3   /*!< @brief IBIP status Invalid position in VOD*/
#define IBIP_STATUS_INVALID_PARAMETER       4   /*!< @brief IBIP status if the input descriptor was not parsed correctly.*/
/** @}
*/
/* End of IBIP_API_STATUSES group belonging */
      
/** @addtogroup IBIP_API_OECM_STATUSES Definition of OECM statuses returned in notification function
* @{
*/
#define NDS_IPTV_STATUS_OK                                           0x00 /*!< @brief IBIP status OK */
#define NDS_IPTV_STATUS_ERR_INVALID_TICKET_SIGNATURE                 0x01 /*!< @brief IBIP status invalid ticket signature */
#define NDS_IPTV_STATUS_ERR_CARD_PURCHASE_NOT_VALIDATED              0x02 /*!< @brief IBIP status smart card purchase not validated */
#define NDS_IPTV_STATUS_ERR_NDS_HEADEND_PURCHASE_NOT_VALIDATED       0x03 /*!< @brief IBIP status NDS head end purchase not validated */
#define NDS_IPTV_STATUS_ERR_NON_NDS_HEADEND_PURCHASE_NOT_VALIDATED   0x04 /*!< @brief IBIP status non NDS head end purchase not validated */
#define NDS_IPTV_STATUS_ERR_PAS_INTERNAL_ERROR                       0x05 /*!< @brief IBIP status PAS internal error */
#define NDS_IPTV_STATUS_ERR_PARSE_PROBLEM                            0x06 /*!< @brief IBIP status parse problem */
#define NDS_IPTV_STATUS_ERR_INVALID_SIGNATURE                        0x07 /*!< @brief IBIP status invalid signature */
#define NDS_IPTV_STATUS_ERR_FAIL_TO_GET_METADATA                     0x08 /*!< @brief IBIP status fail to get metadata */
#define NDS_IPTV_STATUS_ERR_NO_OECMS_FOR_RECEIVED_ASSET_ID           0x09 /*!< @brief IBIP status no OECMs received */
#define NDS_IPTV_STATUS_ERR_INVALID_CW                               0x0A /*!< @brief IBIP status invalid CW */
#define NDS_IPTV_STATUS_ERR_OECM_FILE_EXPIRED                        0x0B /*!< @brief IBIP status Oecm File Expired */
#define NDS_IPTV_STATUS_ERR_NO_MATCHING_CASID                        0x0C /*!< @brief IBIP status no matching CASID found in the OECM Bundle */
#define NDS_IPTV_STATUS_ERR_INVALID_OECM_FILE                        0x0D /*!< @brief IBIP status the OECM file doesn't correspond to the asset */
/** @}
*/
/* End of IBIP_API_OECM_STATUSES group belonging */

/*! Types for registered functions */
enum FunctionType{
    NDS_IPTV_SESSION_STATUS = 0,  /*!< @brief session status function */
    NDS_IPTV_POSITION_STATUS = 1, /*!< @brief position status function */
    NDS_IPTV_FILE_SAVING = 2      /*!< @brief file saving function */
};

/*! Types of session */
enum SessionType{
    NDS_IPTV_PULL_VOD = 0, /*!< @brief session type PULL VOD */
    NDS_IPTV_PDL = 1,      /*!< @brief session type PDL */
    NDS_IPTV_NPVR = 2,     /*!< @brief session type NPVR */
    NDS_IPTV_BDL = 3,      /*!< @brief session type BDL */
    NDS_IPTV_PUSH_VOD = 4,  /*!< @brief session type PUSH VOD */
	NDS_IPTV_INVALID_SESSION = 5	/*!< @brief session type INVALID */
};

/*! Types of configuration actions */
enum ActionType{
    NDS_IPTV_SET_CFG_PARAM = 0,     /*!< @brief action type SET: this action set configuration values */
    NDS_IPTV_APPEND_CFG_PARAM = 1,  /*!< @brief action type APPEND: this action append new configuration values to the existing ones*/
    NDS_IPTV_RESET_CFG_PARAM = 2    /*!< @brief action type RESET: this action reset the values of the configuration */
};

/*! HTTP method */
enum HttpMethod{
    NDS_IPTV_GET = 0,   /*!< @brief HTTP send method GET */
    NDS_IPTV_POST = 1   /*!< @brief HTTP send method POST */
};

/*! Communication Protocol */
enum ComProtocol{
    NDS_IPTV_UDP = 0,   /*!< @brief Communication Protocol UDP */
    NDS_IPTV_HTTP = 1   /*!< @brief Communication Protocol HTTP */
};

/*! OECM File Type*/
enum FileType{
    NDS_IPTV_OECM_FILE_TYPE_POINTER = 0,
    NDS_IPTV_OECM_FILE_TYPE_BUFFER = 1
};

/*! OECM File Saving flags*/
enum FileSaving{
    NDS_IPTV_OECM_FILE_SAVING = 1
};

/*! Time Unit flags*/
enum TimeUnit{
    NDS_IPTV_TIME_IN_MILLISECONDS = 0,
    NDS_IPTV_TIME_IN_SECONDS = 1
};

/*! Time Format flags*/
enum TimeFormat{
    NDS_IPTV_TIME_IN_RELATIVE_POSITION = 0,
    NDS_IPTV_TIME_IN_ABSOLUTE_POSITION = 1
};

/*******************************************************************
*   Data Structures.
********************************************************************/

/* holds the registered function. See the defined enum for available types*/
typedef void (*PVOID_FUNC) ( void );
typedef struct _NOTIFY_FUNCTION_ENTRY
{
    int type;
    PVOID_FUNC func;
}NOTIFY_FUNCTION_ENTRY;

typedef void (*VOD_NOTIFY_FUNC_0)(NDS_ULONG session_context_handle,
                                  NDS_ULONG status,
                                  void*     client_info);

typedef void (*VOD_NOTIFY_FUNC_1)(NDS_ULONG session_context_handle,
                                  NDS_ULONG status,
                                  NDS_UBYTE *file_buffer,
                                  NDS_ULONG file_buffer_length,
                                  int       next_file_chunk,
                                  NDS_UBYTE *descriptors,
                                  NDS_ULONG descriptors_length,
                                  void*     client_info);

/* struct for session status notify function */
typedef struct _NOTIFY_FUNCTION_ENTRY_0
{
    int type;
    VOD_NOTIFY_FUNC_0 func;
}NOTIFY_FUNCTION_ENTRY_0;

typedef struct _NOTIFY_FUNCTION_ENTRY_1
{
    int type;
    VOD_NOTIFY_FUNC_1 func;
}NOTIFY_FUNCTION_ENTRY_1;


/* holds all the entries of the registered functions.*/
typedef struct _NOTIFY_FUNCTION_TABLE
{
    unsigned int num_of_entries;
    NOTIFY_FUNCTION_ENTRY entry[MAX_NUM_OF_ENTRIES];
}NOTIFY_FUNCTION_TABLE;

/*******************************************************************
*   Descriptors.
********************************************************************/

/** @addtogroup IBIP_API_DESCRIPTORS Definition of IBIP API Descriptor Tags
The descriptor data is an array of bytes whose composite length is defined by the descriptor_length field.\n
When the value of the length byte is zero, the actual length is placed in the next four bytes immediately\n
after the descriptor length byte, where the most significant byte is first.\n
These four bytes indicate the length of the data that follows, not including these four bytes themselves.\n\n
Here is the normal structure of descriptors
<TABLE>
<TR><TD>Description</TD><TD>Length in bytes</TD><TD>Value</TD><TD>Treat as</TD><TD>Notes</TD></TR>
<TR><TD>Tag Value</TD><TD>1</TD><TD>variable</TD><TD>uint8_t</TD><TD>-</TD></TR>
<TR><TD>Length</TD><TD>1</TD><TD>variable</TD><TD>uint8_t</TD><TD>In bytes</TD></TR>
<TR><TD>Content</TD><TD>Variable</TD><TD>variable</TD><TD>uint8_t</TD><TD>-</TD></TR>
</TABLE>\n
Here is the normal structure of extended descriptors
<TABLE>
<TR><TD>Description</TD><TD>Length in bytes</TD><TD>Value</TD><TD>Treat as</TD><TD>Notes</TD></TR>
<TR><TD>Tag Value</TD><TD>1</TD><TD>variable</TD><TD>uint8_t</TD><TD>-</TD></TR>
<TR><TD>Length</TD><TD>1</TD><TD>0</TD><TD>uint8_t</TD><TD>In bytes</TD></TR>
<TR><TD>Extended length</TD><TD>4</TD><TD>variable</TD><TD>uint8_t</TD><TD>In bytes (most significant first)</TD></TR>
<TR><TD>Content</TD><TD>Variable</TD><TD>variable</TD><TD>uint8_t</TD><TD>-</TD></TR>
</TABLE>
*  @{
*/

/* holds the descriptors which are passed to configure the session.*/
typedef struct _DESCRIPTOR
{
    unsigned char tag;
    unsigned char length;
    unsigned char content[MAX_DESCRIPTORS_BUF_LENGTH];
}DESCRIPTOR;

/**  @brief Session ID Descriptor:\n
Identifies the session ID for the configuration parameters.

NULL value means that the configuration will apply to all subsequent sessions.\n
Giving a specific session_id changes the values only for the specific session configuration.\n
For every session there should be a unique number at any given time.\n
"Session ID" uniquely identifies a pre-encrypted content playback session at any given time.\n
Using only one session in the system at a time when there is no component produces a unique session_id for each session.\n
In this case, the Session ID may be set to a constant predefined value for each type of session.\n

<TABLE>
<TR><TD>Description</TD><TD>Length in bytes</TD><TD>Value</TD><TD>Treat as</TD><TD>Notes</TD></TR>
<TR><TD>Tag Value</TD><TD>1</TD><TD>IPTV_SESSION_ID_TAG</TD><TD>uint8_t</TD><TD>-</TD></TR>
<TR><TD>Length</TD><TD>1</TD><TD>Variable</TD><TD>uint8_t</TD><TD>In bytes</TD></TR>
<TR><TD>Session ID</TD><TD>Variable</TD><TD>Variable</TD><TD>uint8_t</TD><TD>(MSB first)</TD></TR>
</TABLE>
*/
#define IPTV_SESSION_ID_TAG                     0x4D

/**  @brief Application ID Descriptor:\n
Supplies the application properties.

This parameter is for future use. Current value should be NULL.\n

<TABLE>
<TR><TD>Description</TD><TD>Length in bytes</TD><TD>Value</TD><TD>Treat as</TD><TD>Notes</TD></TR>
<TR><TD>Tag Value</TD><TD>1</TD><TD>IPTV_CONTEXT_ID_DESCRIPTOR_TAG</TD><TD>uint8_t</TD><TD>-</TD></TR>
<TR><TD>Length</TD><TD>1</TD><TD>Variable</TD><TD>uint8_t</TD><TD>In bytes</TD></TR>
<TR><TD>Application id</TD><TD>variable</TD><TD>Variable</TD><TD>uint8_t</TD><TD>(MSB first)</TD></TR>
</TABLE>
*/
#define IPTV_CONTEXT_ID_DESCRIPTOR_TAG          0x44

/** @addtogroup IBIP_API_SPEC_DESCRIPTORS Definition of IBIP API Specific Descriptor Tags
  @brief Session-specific descriptors

  They are used to set the relevant parameters for the  pre-encrypted content session\n
  They are optional (beside assetID / OECM FILE and content attribute which are mandatory)\n
  They can be sent in any order. A NULL value means that there are no descriptors.
* @{
*/

/**  @brief Asset ID Descriptor:(mandatory)\n
Defines the characteristics of the requested asset.

<TABLE>
<TR><TD>Description</TD><TD>Length in bytes</TD><TD>Value</TD><TD>Treat as</TD><TD>Notes</TD></TR>
<TR><TD>Tag Value</TD><TD>1</TD><TD>IPTV_ASSET_ID_TAG</TD><TD>uint8_t</TD><TD>-</TD></TR>
<TR><TD>Length</TD><TD>1</TD><TD>Variable</TD><TD>uint8_t</TD><TD>In bytes</TD></TR>
<TR><TD>Content</TD><TD>Variable</TD><TD>Variable</TD><TD>uint8_t</TD><TD>-</TD></TR>
</TABLE>
*/
#define IPTV_ASSET_ID_TAG                       0x49

/**  @brief Content Attributes Descriptor:(mandatory)\n
Supplies the content attributes.

<TABLE>
<TR><TD>Description</TD><TD>Length in bytes</TD><TD>Value</TD><TD>Treat as</TD><TD>Notes</TD></TR>
<TR><TD>Tag Value</TD><TD>1</TD><TD>IPTV_CONTENT_ATTRIBUTES_DESCRIPTOR_TAG</TD><TD>uint8_t</TD><TD>-</TD></TR>
<TR><TD>Length</TD><TD>1</TD><TD>Variable</TD><TD>uint8_t</TD><TD>In bytes</TD></TR>
<TR><TD>Primary Asset Type</TD><TD>variable</TD><TD>Variable</TD><TD>uint8_t</TD><TD>Bit 0 = 1: clear \n Bit 0 = 0: scrambled</TD></TR>
</TABLE>
*/
#define IPTV_CONTENT_ATTRIBUTES_DESCRIPTOR_TAG  0x48


/**  @brief PAS Connection Descriptor:\n
Defines the PAS communication parameters.

The PAS IP and PORT or the URL should be in a NULL-terminated string.\n
If the IP address of the PAS is 192.168.1.5 and the port number is 5555, the string should be "192.168.1.5:5555".\n
The passing URL should be, for example, "http://nds.com:1234".\n

<TABLE>
<TR><TD>Description</TD><TD>Length in bytes</TD><TD>Value</TD><TD>Treat as</TD><TD>Notes</TD></TR>
<TR><TD>Tag Value</TD><TD>1</TD><TD>IPTV_SERVER_CONNECTION_DESCRIPTOR_TAG</TD><TD>uint8_t</TD><TD>-</TD></TR>
<TR><TD>Length</TD><TD>1</TD><TD>Variable</TD><TD>uint8_t</TD><TD>-</TD></TR>
<TR><TD>PAS IP and port \n or URL length</TD><TD>2</TD><TD>Variable</TD><TD>uint8_t</TD><TD>MSB first</TD></TR>
<TR><TD>PAS IP and port \n or URL</TD><TD>variable</TD><TD>Variable</TD><TD>uint8_t</TD><TD>NULL terminated string</TD></TR>
</TABLE>
*/
#define IPTV_SERVER_CONNECTION_DESCRIPTOR_TAG   0x46

/**  @brief Communication Settings Descriptor:\n
Defines the communication parameters.

For HTTP protocol fields, timeout and retries are ignored, but field method is used (GET or POST).\n

<TABLE>
<TR><TD>Description</TD><TD>Length in bytes</TD><TD>Value</TD><TD>Treat as</TD><TD>Notes</TD></TR>
<TR><TD>Tag Value</TD><TD>1</TD><TD>IPTV_SERVER_COMMUNICATION_PARAMS_DESCRIPTOR_TAG</TD><TD>uint8_t</TD><TD>-</TD></TR>
<TR><TD>Length</TD><TD>1</TD><TD>Variable</TD><TD>uint8_t</TD><TD>-</TD></TR>
<TR><TD>Protocol</TD><TD>1</TD><TD>Variable</TD><TD>uint8_t</TD><TD>UDP=0 \n HTTP=1</TD></TR>
<TR><TD>Timeout</TD><TD>1</TD><TD>Variable</TD><TD>uint8_t</TD><TD>In seconds</TD></TR>
<TR><TD>Retries</TD><TD>1</TD><TD>Variable</TD><TD>uint8_t</TD><TD>-</TD></TR>
<TR><TD>Method</TD><TD>1</TD><TD>Variable</TD><TD>uint8_t</TD><TD>GET=0 \n POST=1</TD></TR>
</TABLE>
*/
#define IPTV_SERVER_COMMUNICATION_PARAMS_DESCRIPTOR_TAG 0x47

/**  @brief FECM Descriptor:\n
Defines the FECM payload to be used

<TABLE>
<TR><TD>Description</TD><TD>Length in bytes</TD><TD>Value</TD><TD>Treat as</TD><TD>Notes</TD></TR>
<TR><TD>Tag Value</TD><TD>1</TD><TD>FECM_PAYLOAD_DESCRIPTOR_TAG</TD><TD>uint8_t</TD><TD>-</TD></TR>
<TR><TD>Length</TD><TD>1</TD><TD>Variable</TD><TD>uint8_t</TD><TD>In bytes</TD></TR>
<TR><TD>Content</TD><TD>Variable</TD><TD>Variable</TD><TD>uint8_t</TD><TD>-</TD></TR>
</TABLE>
*/
#define FECM_PAYLOAD_DESCRIPTOR_TAG             0x45

/**  @brief Ticket ID Descriptor:\n
Defines the information relevant to the specific project.

<TABLE>
<TR><TD>Description</TD><TD>Length in bytes</TD><TD>Value</TD><TD>Treat as</TD><TD>Notes</TD></TR>
<TR><TD>Tag Value</TD><TD>1</TD><TD>IPTV_TICKET_ID_TAG</TD><TD>uint8_t</TD><TD>-</TD></TR>
<TR><TD>Length</TD><TD>1</TD><TD>Variable</TD><TD>uint8_t</TD><TD>In bytes</TD></TR>
<TR><TD>Content</TD><TD>Variable</TD><TD>Variable</TD><TD>uint8_t</TD><TD>-</TD></TR>
</TABLE>
*/
#define IPTV_TICKET_ID_TAG                      0x4F

/**  @brief Ticket Data Descriptor:\n
Defines the information relevant to the specific project.

<TABLE>
<TR><TD>Description</TD><TD>Length in bytes</TD><TD>Value</TD><TD>Treat as</TD><TD>Notes</TD></TR>
<TR><TD>Tag Value</TD><TD>1</TD><TD>IPTV_TICKET_DATA_TAG</TD><TD>uint8_t</TD><TD>-</TD></TR>
<TR><TD>Length</TD><TD>1</TD><TD>Variable</TD><TD>uint8_t</TD><TD>In bytes</TD></TR>
<TR><TD>Content</TD><TD>Variable</TD><TD>Variable</TD><TD>uint8_t</TD><TD>-</TD></TR>
</TABLE>
*/
#define IPTV_TICKET_DATA_TAG                    0x4E

/**  @brief Ticket Type Descriptor:\n
Defines the type of ticket to create.

<TABLE>
<TR><TD>Description</TD><TD>Length in bytes</TD><TD>Value</TD><TD>Treat as</TD><TD>Notes</TD></TR>
<TR><TD>Tag Value</TD><TD>1</TD><TD>IPTV_TICKET_TYPE_TAG</TD><TD>uint8_t</TD><TD>-</TD></TR>
<TR><TD>Length</TD><TD>1</TD><TD>Variable</TD><TD>uint8_t</TD><TD>-</TD></TR>
<TR><TD>Ticket type</TD><TD>1</TD><TD>Variable</TD><TD>uint8_t</TD><TD>SC ticket=0x01 \n HE ticket=0x02</TD></TR>
</TABLE>
*/
#define IPTV_TICKET_TYPE_TAG                    0x50

/**  @brief OECM file Descriptor:\n
Defines the OECM file to be used.

<TABLE>
<TR><TD>Description</TD><TD>Length in bytes</TD><TD>Value</TD><TD>Treat as</TD><TD>Notes</TD></TR>
<TR><TD>Tag Value</TD><TD>1</TD><TD>IPTV_OECM_FILE_DESCRIPTOR_TAG</TD><TD>uint8_t</TD><TD>-</TD></TR>
<TR><TD>Length</TD><TD>1</TD><TD>Variable</TD><TD>uint8_t</TD><TD>In bytes</TD></TR>
<TR><TD>OECM File buffer type</TD><TD>1</TD><TD>Variable</TD><TD>uint8_t</TD><TD>pointer=0 \n buffer=1</TD></TR>
<TR><TD>OECM File buffer length</TD><TD>4</TD><TD>Variable</TD><TD>uint8_t</TD><TD>In bytes</TD></TR>
<TR><TD>OECM File pointer or buffer</TD><TD>Variable</TD><TD>Variable</TD><TD>uint8_t</TD><TD>-</TD></TR>
</TABLE>
*/
#define IPTV_OECM_FILE_DESCRIPTOR_TAG           0x64

/**  @brief 3rd party Descriptor:\n
Defines the 3rd party data payload to be used

<TABLE>
<TR><TD>Description</TD><TD>Length in bytes</TD><TD>Value</TD><TD>Treat as</TD><TD>Notes</TD></TR>
<TR><TD>Tag Value</TD><TD>1</TD><TD>IPTV_3RD_PARTY_PAYLOAD_DESCRIPTOR_TAG</TD><TD>uint8_t</TD><TD>-</TD></TR>
<TR><TD>Length</TD><TD>1</TD><TD>Variable</TD><TD>uint8_t</TD><TD>In bytes</TD></TR>
<TR><TD>Content</TD><TD>Variable</TD><TD>Variable</TD><TD>uint8_t</TD><TD>-</TD></TR>
</TABLE>
*/
#define IPTV_3RD_PARTY_PAYLOAD_DESCRIPTOR_TAG   0x6C

/**  @brief event Descriptor:\n
Defines the event data to be used

<TABLE>
<TR><TD>Description</TD><TD>Length in bytes</TD><TD>Value</TD><TD>Treat as</TD><TD>Notes</TD></TR>
<TR><TD>Tag Value</TD><TD>1</TD><TD>IPTV_EVENT_DESCRIPTOR_TAG</TD><TD>uint8_t</TD><TD>-</TD></TR>
<TR><TD>Length</TD><TD>1</TD><TD>12</TD><TD>uint8_t</TD><TD>In bytes</TD></TR>
<TR><TD>Channel ID</TD><TD>4</TD><TD>Variable</TD><TD>uint8_t</TD><TD>In bytes</TD></TR>
<TR><TD>Start time</TD><TD>4</TD><TD>Variable</TD><TD>uint8_t</TD><TD>In bytes</TD></TR>
<TR><TD>End time</TD><TD>4</TD><TD>Variable</TD><TD>uint8_t</TD><TD>In bytes</TD></TR>
</TABLE>
*/
#define IPTV_EVENT_DESCRIPTOR_TAG   0x6D

/**  @brief Expiration Time Descriptor:\n

<TABLE>
<TR><TD>Description</TD><TD>Length in bytes</TD><TD>Value</TD><TD>Treat as</TD><TD>Notes</TD></TR>
<TR><TD>Tag Value</TD><TD>1</TD><TD>IPTV_EXPIRATION_TIME_DESCRIPTOR_TAG</TD><TD>uint8_t</TD><TD>-</TD></TR>
<TR><TD>Length</TD><TD>1</TD><TD>4</TD><TD>uint8_t</TD><TD>In bytes</TD></TR>
<TR><TD>content</TD><TD>4</TD><TD>Variable</TD><TD>uint8_t</TD><TD>MSB first</TD></TR>
</TABLE>
*/
#define IPTV_EXPIRATION_TIME_DESCRIPTOR_TAG   0x6E


/**  @brief File Save Descriptor:\n
Defines the file save flag to work with

<TABLE>
<TR><TD>Description</TD><TD>Length in bytes</TD><TD>Value</TD><TD>Treat as</TD><TD>Notes</TD></TR>
<TR><TD>Tag Value</TD><TD>1</TD><TD>IPTV_FILE_SAVE_DESCRIPTOR_TAG</TD><TD>uint8_t</TD><TD>-</TD></TR>
<TR><TD>Length</TD><TD>1</TD><TD>1</TD><TD>uint8_t</TD><TD>In bytes</TD></TR>
<TR><TD>content</TD><TD>1</TD><TD>Variable</TD><TD>uint8_t</TD><TD>1 = file save</TD></TR>
</TABLE>
*/
#define IPTV_FILE_SAVE_DESCRIPTOR_TAG   0x6F


/**  @brief Time Settings Descriptor:\n
Defines the time settings to work with

<TABLE>
<TR><TD>Description</TD><TD>Length in bytes</TD><TD>Value</TD><TD>Treat as</TD><TD>Notes</TD></TR>
<TR><TD>Tag Value</TD><TD>1</TD><TD>IPTV_TIME_UNIT_DESCRIPTOR_TAG</TD><TD>uint8_t</TD><TD>-</TD></TR>
<TR><TD>Length</TD><TD>1</TD><TD>Variable</TD><TD>uint8_t</TD><TD>In bytes</TD></TR>
<TR><TD>time unit</TD><TD>1</TD><TD>Variable</TD><TD>uint8_t</TD><TD>milliseconds=0 \n seconds=1</TD></TR>
<TR><TD>time format</TD><TD>1</TD><TD>Variable</TD><TD>uint8_t</TD><TD>relative=0 \n absolute=1</TD></TR>
</TABLE>
*/
#define IPTV_TIME_SETTINGS_DESCRIPTOR_TAG   0x74


/**  @brief Offer ID Descriptor:\n
Defines the offer ID to be used in the ticket

<TABLE>
<TR><TD>Description</TD><TD>Length in bytes</TD><TD>Value</TD><TD>Treat as</TD><TD>Notes</TD></TR>
<TR><TD>Tag Value</TD><TD>1</TD><TD>IPTV_OFFER_ID_DESCRIPTOR_TAG</TD><TD>uint8_t</TD><TD>-</TD></TR>
<TR><TD>Length</TD><TD>1</TD><TD>Variable</TD><TD>uint8_t</TD><TD>In bytes</TD></TR>
<TR><TD>Content</TD><TD>Variable</TD><TD>Variable</TD><TD>uint8_t</TD><TD>-</TD></TR>
</TABLE>
*/
#define IPTV_OFFER_ID_DESCRIPTOR_TAG   0x7A

/** @}
*/
/* End of  IBIP_API_SPEC_DESCRIPTORS group belonging
*/

/** @}
*/
/* End of  IBIP_API_DESCRIPTORS group belonging
*/


/******************************************************************************
*   IBIP_API functions
******************************************************************************/

/** @addtogroup IBIP_API_FUNCTIONS Definition of IBIP_API functions
* The following functions belongs to the IBIP_API interface
* Functions of this interface are used by the native application to 
* create a new session in the system, configure it, start and stop.
* @{
*/

/**************************************************************************//**
@brief NDS_IPTV_SetSessionConfig function of the IBIP_API component.
This function will be called by the native component to start the VOD session.

The Verifier will start to process the session and when the process finishes the Verifier
will call the function NDS_IPTV_NotifySessionStatus that is registered in the session context
(defined in the notify_functions_table).

@param[in] application_id_descriptor - supplies information regarding the application who initiated this function.
@param[in] session_id_descriptor - supplies a unique session ID to define a unique configuration for this session.
@param[in] session_specific_descriptors - supplies the information for the configuration.
@param[in] session_specific_descriptors_length - length of session_specific_descriptors
@param[in] action - action for the configuration.

@retval #IBIP_STATUS_OK if the operation completed successfully, or
@retval #IBIP_STATUS_FAIL if the operation failed.
******************************************************************************/
int NDS_IPTV_SetSessionConfig(NDS_UBYTE *application_id_descriptor,
                              NDS_UBYTE *session_id_descriptor,
                              NDS_UBYTE *session_specific_descriptors,
                              NDS_ULONG session_specific_descriptors_length,
                              NDS_ULONG action);

/**************************************************************************//**
@brief NDS_IPTV_OpenSessionContext function of the IBIP_API component.
A native component calls this function to create a new context for the session. 

More detailed description.

@param[out] session_context_handle - Handle to a specific VOD context.  If the value is NULL,
            it means that the Verifier could not allocate a new context, probably due to many other open contexts.

@retval #IBIP_STATUS_OK if the operation completed successfully, or
@retval #IBIP_STATUS_FAIL if the operation failed.
******************************************************************************/
int NDS_IPTV_OpenSessionContext(NDS_ULONG *session_context_handle);

/**************************************************************************//**
@brief NDS_IPTV_SetContextParams function of the IBIP_API component.
A native component calls this function to set the context parameters. 

More detailed description.

@param[in] session_context_handle - Handle to a specific VOD context.
@param[in] type - Defines the type of the session.
@param[in] notify_function_table - Points to the Native Component’s callback functions table, 
                                   which the Verifier will use to call for events notifications.  
                                   If the value is NULL then the Verifier will not notify the 
                                   Native Component on any event.

@retval #IBIP_STATUS_OK if the operation completed successfully, or
@retval #IBIP_STATUS_FAIL if the operation failed.
******************************************************************************/
int NDS_IPTV_SetContextParams(NDS_ULONG             session_context_handle,
                              NDS_ULONG             type,
                              NOTIFY_FUNCTION_TABLE *notify_function_table);


/**************************************************************************//**
@brief NDS_IPTV_CreateCaSessionToken function of the IBIP_API component.
A native component calls this function to set the context parameters. 

More detailed description.

@param[in] application_id_descriptor - supplies information regarding the application who initiated this function.
@param[in] session_id_descriptor - supplies a unique session ID to define a unique configuration for this session.
@param[in] input_descriptors - Input parameters to create the token.
@param[in] input_descriptors_length - The length of input_descriptors.

@param[out] output_descriptors - Holds the token that was created. 
@param[out] output_descriptors_length - The length of output_descriptors.   
                                        Equals to 0 if the token was not created.

@retval #IBIP_STATUS_OK if the operation completed successfully, or
@retval #IBIP_STATUS_FAIL if the operation failed.
******************************************************************************/
int NDS_IPTV_CreateCaSessionToken(NDS_UBYTE *application_id_descriptor,
                                  NDS_UBYTE *session_id_descriptor,
                                  NDS_UBYTE *input_descriptors,
                                  NDS_ULONG input_descriptors_length,
                                  NDS_UBYTE *output_descriptors,
                                  NDS_ULONG *output_descriptors_length);

/**************************************************************************//**
@brief NDS_IPTV_StartSession function of the IBIP_API component.
This function will be called by the native component to start the VOD session. 

The Verifier will start to process the session and when the process finishes the Verifier
will call the function NDS_IPTV_SessionStatus that is registered in the session context
(defined in the notify_functions_table).

@param[in] application_id_descriptor - supplies information regarding the application who initiated this function.
@param[in] x_connection - Uses to identify the hardware pipe associated with a VOD session.
@param[in] session_context_handle - Handle to a specific VOD context.
@param[in] session_id_descriptor - supplies a unique session ID to define a unique configuration for this session.
@param[in] session_specific_descriptors - supplies the information for the configuration.
@param[in] session_specific_descriptors_length - length of session_specific_descriptors
@param[in] client_info_handle - information supplied by the client to be returned by the NDS_IPTV_SessionStatusNotify function.

@retval #IBIP_STATUS_OK if the operation completed successfully, or
@retval #IBIP_STATUS_FAIL if the operation failed.
******************************************************************************/
int NDS_IPTV_StartSession(NDS_UBYTE *application_id_descriptor,
                          NDS_ULONG x_connection,
                          NDS_ULONG session_context_handle,
                          NDS_UBYTE *session_id_descriptor,
                          NDS_UBYTE *session_specific_descriptors,
                          NDS_ULONG session_specific_descriptors_length,
                          void*     client_info_handle);

/**************************************************************************//**
@brief NDS_IPTV_SetPositionPlay function of the IBIP_API component.
This function will be called by the native component to set the position and speed
in the VOD movie. 

The Verifier will start to process the relevant control words and when the process finishes the Verifier
will call the function NDS_IPTV_SessionStatus that is registered in the session context
(defined in the notify_functions_table).

@param[in] application_id_descriptor - supplies information regarding the application who initiated this function.
@param[in] x_connection - Uses to identify the hardware pipe associated with a VOD session.
@param[in] session_context_handle - Handle to a specific VOD context.
@param[in] session_id_descriptor - supplies a unique session ID to define a unique configuration for this session.
@param[in] position - position in the VOD movie.
@param[in] speed - direction and speed of playback.
@param[in] client_info_handle - information supplied by the client to be returned by the NDS_IPTV_SessionStatusNotify function.

@retval #IBIP_STATUS_OK if the operation completed successfully, or
@retval #IBIP_STATUS_FAIL if the operation failed.
******************************************************************************/
int NDS_IPTV_SetPositionPlay(NDS_UBYTE *application_id_descriptor,
                             NDS_ULONG x_connection,
                             NDS_ULONG session_context_handle,
                             NDS_UBYTE *session_id_descriptor,
                             NDS_ULONG position,
                             int       speed,
                             void*     client_info_handle);

/**************************************************************************//**
@brief NDS_IPTV_StatusNotify function of the IBIP_API component.
Notification of the Verifier for the NDS_IPTV_StartSession.

More detailed description.

@param[in] session_context_handle - Unique handle of metadata context.
@param[in] status - The status of the session.
@param[in] client_info_handle - the pointer that was given in NDS_IPTV_StartSession.
******************************************************************************/
void NDS_IPTV_StatusNotify(NDS_ULONG session_context_handle,
                           NDS_ULONG status,
                           void*     client_info_handle);

/**************************************************************************//**
@brief NDS_IPTV_StartCaPacketRecord function of the IBIP_API component.
A native component calls this function to start ECM caching.

More detailed description.

@param[in] session_context_handle - Handle to a specific VOD context. 
******************************************************************************/
int NDS_IPTV_StartCaPacketRecord(NDS_UBYTE *application_id_descriptor,
                                 NDS_ULONG x_connection,
                                 NDS_ULONG session_context_handle,
                                 NDS_UBYTE *session_id_descriptor,
                                 NDS_UBYTE *session_specific_descriptors,
                                 NDS_ULONG  session_specific_descriptors_length);

/**************************************************************************//**
@brief NDS_IPTV_StopCaPacketRecord function of the IBIP_API component.
A native component calls this function to stop ECN caching.

More detailed description.

@param[in] session_context_handle - Handle to a specific VOD context. 
******************************************************************************/
int NDS_IPTV_StopCaPacketRecord(NDS_UBYTE *application_id_descriptor,
                                NDS_ULONG x_connection,
                                NDS_ULONG session_context_handle,
                                NDS_UBYTE *session_id_descriptor,
                                NDS_UBYTE *session_specific_descriptors,
                                NDS_ULONG session_specific_descriptors_length);

/**************************************************************************//**
@brief NDS_IPTV_StopSession function of the IBIP_API component.
A native component calls this function to stop the session.

More detailed description.

@param[in] session_context_handle - Handle to a specific VOD context. 
******************************************************************************/
int NDS_IPTV_StopSession(NDS_ULONG session_context_handle);


/**************************************************************************//**
@brief NDS_IPTV_CloseSessionContext function of the IBIP_API component.
A native component calls this function to release the context for the progressive download session.

All resources associated with this context will be freed.

@param[in] session_context_handle - Handle to a specific VOD context. 
******************************************************************************/
int NDS_IPTV_CloseSessionContext(NDS_ULONG session_context_handle);


/** @}
*/
/* End of IBIP_API_FUNCTIONS group belonging */

/** @}
*/ 
/* End of IBIP_API_COMPONENT group belonging */
#endif
