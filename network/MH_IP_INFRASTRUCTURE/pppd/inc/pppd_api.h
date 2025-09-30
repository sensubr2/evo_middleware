/*
    Copyright (c) NDS Limited 2006

    P R O P R I E T A R Y  & C O N F I D E N T I A L

    The copyright of this code and related documentation together with
    any other associated intellectual property rights are vested in
    NDS Limited and may not be used except in accordance with the terms
    of the licence that you have entered into with NDS Limited.
    Use of this material without an express licence from NDS Limited
    shall be an infringement of copyright and any other intellectual
    property rights that may be incorporated with this material.
*/

#ifndef PPPD_API_H_
#define PPPD_API_H_

#include <netinet/in.h>
#include <net/if.h>
/* ICD Rule - pppd_api.h file always includes pppd_common.h */
#include "pppd_common.h"


/**
	@defgroup PPPD_API PPPD_API : PPPD Client Library. 
*/

/** @addtogroup PPPD_API
  *	@par Overview
	PPPD Client Library.
	@{
  */


/* Flags which indicate the compression we want to active. */
#define     PPPD_COMPRESSION_BSD      (0x01U) /*!< @brief Indicate whether we want to activate the BSD-Compress compression. */
#define     PPPD_COMPRESSION_DEFLATE  (0x02U) /*!< @brief Indicate whether we want to activate the Deflate compression. */
#define     PPPD_COMPRESSION_AC       (0x04U) /*!< @brief Indicate whether we want to activate the Address/Control compression in both directions (send and receive). */
#define     PPPD_COMPRESSION_CP       (0x08U) /*!< @brief Indicate whether we want to activate the Compression Control Protocol negotiation. */
#define     PPPD_COMPRESSION_PF       (0x10U) /*!< @brief Indicate whether we want to activate the Protocol Field Compression negotiation in both receive and transmit direction. */
#define     PPPD_COMPRESSION_VJ       (0x20U) /*!< @brief Indicate whether we want to activate the Van Jacobson style TCP/IP header compression in both receive and transmit direction. */

/*Flags which indicate the option we want to negotiate. */
#define     PPPD_IPCP_DEFAULT_ROUTE   (0x01U) /*!< @brief Indicate whether we want a default route to be created when the ppp connection is established. */
#define     PPPD_IPCP_DNS_SERVERS     (0x02U) /*!< @brief Indicate whether we want the DNS server addresses to set when the ppp connection is established. */

/*Default values for InstanceId and TerminalId members in  PPPD_AppConfiguration */
#define 	APPLICATION_ID_UNKNOWN	  (0xFFFFFFFFU) /*!< @brief Default value for ApplicationId*/
#define 	PROVIDER_ID_UNKNOWN		  (0xFFFFFFFFU) /*!< @brief Default value for ProviderId*/
#define 	INSTANCE_ID_UNKNOWN 	  (0xFFFFFFFFU) /*!< @brief Default value for InstanceId*/
#define 	TERMINAL_ID_UNKNOWN		  (0xFFFFFFFFU) /*!< @brief Default value for TeminalId*/


/** @brief Number of stop bits */
typedef enum
{
    PPPD_STOP_BITS_UNDEF = 0,   
    PPPD_STOP_BITS_DON_T_CARE,  /*!< @brief In case of a soft modem, stop bits do not matter */
    PPPD_STOP_BITS_0_5,         /*!< @brief Number of stop bits = 0.5 */
    PPPD_STOP_BITS_1,           /*!< @brief Number of stop bits = 1   */
    PPPD_STOP_BITS_1_5,         /*!< @brief Number of stop bits = 1.5 */
    PPPD_STOP_BITS_2,           /*!< @brief Number of stop bits = 2   */
    PPPD_STOP_BITS_LASTVALUE    
} PPPD_StopBits;


/** @brief Type of parity */
typedef enum
{
    PPPD_PARITY_UNDEF = 0,    
    PPPD_PARITY_DON_T_CARE,   /*!< @brief In case of a soft modem, parity does not matter */
    PPPD_PARITY_NONE,         /*!< @brief No parity  */
    PPPD_PARITY_ODD,          /*!< @brief Odd        */
    PPPD_PARITY_EVEN,         /*!< @brief Even       */
    PPPD_PARITY_LASTVALUE     
} PPPD_Parity;


/** @brief Number of data bits */
typedef enum
{
    PPPD_DATA_BITS_UNDEF = 0,   
    PPPD_DATA_BITS_DON_T_CARE,  /*!< @brief In case of a soft modem, data bits do not matter */
    PPPD_DATA_BITS_7,           /*!< @brief Number of data bits = 7 */
    PPPD_DATA_BITS_8,           /*!< @brief Number of data bits = 8 */
    PPPD_DATA_BITS_LASTVALUE    
} PPPD_DataBits;


/** @brief Type of flow control */
typedef enum
{
    PPPD_FLOW_CONTROL_UNDEF = 0,   
    PPPD_FLOW_CONTROL_NONE,       /*!< @brief No Flow control */
    PPPD_FLOW_CONTROL_XON_XOFF,    /*!< @brief Flow control with Xon/Xoff */
    PPPD_FLOW_CONTROL_RTS_CTS,     /*!< @brief Flow control with RTS/CTS  */
    PPPD_FLOW_CONTROL_DSR_DTR,     /*!< @brief Flow control with DSR/DTR  */
    PPPD_FLOW_CONTROL_LASTVALUE   
} PPPD_FlowControl;


/** @brief Define baudrates (in bauds) */
typedef enum
{
    PPPD_BAUDRATE_UNDEF = 0,   
    PPPD_BAUDRATE_DON_T_CARE,  /*!< @brief In case of a soft modem, baud rate does not matter */
    PPPD_BAUDRATE_100,         /*!< @brief    100 bauds */
    PPPD_BAUDRATE_300,         /*!< @brief    300 bauds */
    PPPD_BAUDRATE_600,         /*!< @brief    600 bauds */
    PPPD_BAUDRATE_1200,        /*!< @brief   1200 bauds */
    PPPD_BAUDRATE_2400,        /*!< @brief   2400 bauds */
    PPPD_BAUDRATE_4800,        /*!< @brief   4800 bauds */
    PPPD_BAUDRATE_9600,        /*!< @brief   9600 bauds */
    PPPD_BAUDRATE_19200,       /*!< @brief  19200 bauds */
    PPPD_BAUDRATE_38400,       /*!< @brief  38400 bauds */
    PPPD_BAUDRATE_57600,       /*!< @brief  57600 bauds */
    PPPD_BAUDRATE_115200,      /*!< @brief 115200 bauds */
    PPPD_BAUDRATE_230400,      /*!< @brief 230400 bauds */
    PPPD_BAUDRATE_460800,      /*!< @brief 460800 bauds */
    PPPD_BAUDRATE_LASTVALUE   
} PPPD_Baudrate;


/** @brief Types of TTY peripheral */
typedef enum
{
    PPPD_TTY_PERIPHERAL_UNDEF = 0U,   
    PPPD_TTY_PERIPHERAL_DON_T_CARE,    /*!< @brief We do not matter which peripheral we are talking to */
    PPPD_TTY_PERIPHERAL_SERIAL_LINE,  /*!< @brief We are connected to the remote via a straight serial line */
    PPPD_TTY_PERIPHERAL_MODEM,       /*!< @brief We are connected to a modem */
    PPPD_TTY_PERIPHERAL_LASTVALUE    
} PPPD_TTYPeriph;

/** @brief Some states during the establishement of a PPP connection */
typedef enum
{
    PPPD_STATE_UNDEF = 0,       
    PPPD_STATE_DIADLING,        /*!< @brief The chat function is in its first dialing phase. */
    PPPD_STATE_REDIADLING,      /*!< @brief The chat function is attempting to redial
                                               (because it received a BUSY indication for example). */
    PPPD_STATE_LCP_STARTING,    /*!< @brief The ppp daemon is starting LCP negociation. */
    PPPD_STATE_AUTHENTICATING,  /*!< @brief The ppp daemon is authenticating, once the physical connection has been established with the server. */
    PPPD_STATE_IPCP_STARTING,   /*!< @brief The ppp daemon is starting IPCP negociation. */
    PPPD_STATE_LASTVALUE        
} PPPD_State;

/** @brief Dial Type */
typedef enum
{
    PPPD_DIAL_TYPE_UNDEF = 0,       
    PPPD_DIAL_TYPE_PULSE,        /*!< @brief Pulse mode dialing. */
    PPPD_DIAL_TYPE_TONE,         /*!< @brief Tone mode dialing. */
    PPPD_DIAL_TYPE_LASTVALUE        
} PPPD_DialType;


/**************/
/* Structures */
/**************/

/*!
 * @brief Interface Name (like 'ppp0'). Its maximum size @e IF_NAMESIZE is defined in the file @e net/if.h as described in the Posix Subset.
 */
typedef char PPPD_IfName[IF_NAMESIZE];

/*!
 * @brief  String which contain a IPv4 address (like '192.168.1.1').
 *          Its maximum size @e INET_ADDRSTRLEN is defined in the file @e netinet/in.h as described in the Posix Subset.
 *
 * @note The string shall be in the standard IPv4 dotted-decimal form (ddd.ddd.ddd.ddd).
 */
typedef char PPPD_AddressString[INET_ADDRSTRLEN];

/*!
 * @brief Flags to list the supported PPP Compressions.
 *
 * @par Description:
 *  Zero or more flags @ref PPPD_COMPRESSION_BSD "PPPD_COMPRESSION_*". This is used in the structure PPPD_PPPConfiguration.
 *
 * @sa
 *  PPPD_Open(), PPPD_PPPConfiguration
 *
 */
typedef uint8_t PPPD_Compressions;

/*!
 * @brief Flags to list the Wanted IPCP Options.
 *
 * @par Description:
 *  Zero or more flags @ref PPPD_IPCP_DEFAULT_ROUTE "PPPD_IPCP_*". This is used in the structure PPPD_IPConfiguration.
 *
 * @sa
 *  PPPD_Open(), PPPD_IPConfiguration
 *
 */
typedef uint8_t PPPD_IPCPOptions;

/** @brief The PPPD_TTYConfiguration structure is used to specify serial line configuration (either soft or hard). */
typedef struct
{
    char             *Name;        /*!< @brief Specify the name of the device we want to communicate with (for example "/dev/nds/serial0"). */
    PPPD_StopBits    StopBits;     /*!< @brief Specify how many stop bits we need to talk on the serial line. */
    PPPD_Parity      Parity;       /*!< @brief Specify the parity used to configure the line. */
    PPPD_DataBits    DataBits;     /*!< @brief Specify the size of characters on this serial line. */
    PPPD_FlowControl FlowControl;  /*!< @brief Select the flow control. */
    char             XOn;          /*!< @brief Valid when the Software Flow Control is enabled.
                                                   Represent the byte used to activate the flow control. */
    char             XOff;         /*!< @brief Valid when the Software Flow Control is enabled.
                                                   Represent the byte used to deactivate the flow control. */
    PPPD_TTYPeriph   ModemLine;    /*!< @brief To handle DCD : local mode versus modem mode.
                                                   Specify whether we want to handle modem specific signals. */
} PPPD_TTYConfiguration;


/** @brief The PPPD_ChatConfiguration structure is used to specify the chat sequence (either in a file or in a buffer). */
typedef struct
{
    char     *ChatSequence;   /*!< @brief Define the Chat Sequence or the file path of the file where the Chat sequence can be found. */
    bool     IsFilePath;      /*!< @brief Indicate if the ChatSequence field points to a file path or point to a buffer. */
} PPPD_ChatConfiguration;


/** @brief The PPPD_UserConfiguration structure is used to set user parameters like the user name and the password for the authentication. */
typedef struct
{
    char     *UserName;     /*!< @brief The user name used for the authentication. */
    char 	 *AusDomain;	/*!< @brief PPPD appends AusDomain to user name. */
    char     *ChapSecrets;  /*!< @brief This field is used if the server requires CHAP authentication. */
    char     *PapSecrets;   /*!< @brief This field is used if the server requires PAP authentication. */
    bool     IsFilePath;    /*!< @brief Indicate if the ChapSecrets and PapSecrets fields point to a file path or point to a buffer in which the password is. */
} PPPD_UserConfiguration;


/** @brief The PPPD_PPPConfiguration structure is used to set PPP parameters like asyncmap bitmask, several compressions... */
typedef struct
{
    uint32_t          Asyncmap;     /*!< @brief Describe which control characters cannot be successfully received over the serial line. */
    PPPD_Compressions Compressions; /*!< @brief Flags to indicate which compression we want to activate. 0 or more @ref PPPD_COMPRESSION_BSD "PPPD_COMPRESSION_*" flags */
    uint8_t           Debug;        /*!< @brief Indicate which debug level we want. Traces are generated on the STB debug port. 0 or negative means no debug information.
                                           The greater the value, the more traces are generated. Their meaning is stack-dependant. */
    uint8_t           Bytes_nr;     /*!< @brief Byte value used for BSD or Deflate Compression. If this field is to set to (0xFF), the default value is used */
    uint8_t           Bytes_nt;     /*!< @brief Byte value used for BSD or Deflate Compression. If this field is to set to (0xFF), the default value is used */
} PPPD_PPPConfiguration;

/** @brief The PPPD_PhoneNumbers structure is used to set the phone numbers to dial for connecting to the server */
typedef struct
{
    uint32_t        NbPhoneNumbers;      /*!< @brief Number of Phone Numbers in the list (All phone numbers are null terminated strings). */
    char            **PhoneNumber;       /*!< @brief The list of phone numbers that PPP shall try to dial */
	PPPD_DialType   DialType;			 /*!< @brief Pulse or tone mode dialing. */    
} PPPD_PhoneNumbers;

/** @brief Define the IP configuration. */
typedef struct
{
    uint32_t MRU;                       /*!< @brief Set the MRU [Maximum Receive Unit] value. */
    uint32_t MTU;                       /*!< @brief Set the MTU [Maximum Transmit Unit] value. */
    PPPD_IPCPOptions    IPCPOptions;    /*!< @brief IPCP Options which we want to negotiate. 0 or more @ref PPPD_IPCP_DEFAULT_ROUTE "PPPD_IPCP_*" flags. */
} PPPD_IPConfiguration;

/*!
 * @brief Define a type of callback called by the implementation to report errors.
 *        The interfaceName parameter is the name of the PPP interface concerned by the error code.
 *        Mention will be done when it is relevant.
 *        The userdata parameter is the ReportUserData field passed in the PPPD_ProgressCB structure.
 *
 *  @param[in] interfaceName A PPP interface name provided by PPPD_Open() (for example "ppp0").
 *  @param[in] report Give a report about the PPP connection (success or failure). one of the following SYSTEM_STATUS:
 *                      @li @ref #PPPD_STATUS_OK
 *                      @li @ref #PPPD_STATUS_NO_MEMORY
 *                      @li @ref #PPPD_STATUS_BUSY_TONE
 *                      @li @ref #PPPD_STATUS_LINE_ERROR
 *                      @li @ref #PPPD_STATUS_NO_DIAL_TONE
 *                      @li @ref #PPPD_STATUS_NO_ANSWER
 *                      @li @ref #PPPD_STATUS_PHONE_HUNG_UP
 *                      @li @ref #PPPD_STATUS_NO_CART_INSERTED
 *                      @li @ref #PPPD_STATUS_AUTHENTICATION_ERROR
 *                      @li @ref #PPPD_STATUS_NCP_ERROR
 *                      @li @ref #PPPD_STATUS_MODEM_UNINITIALIZED
 *                      @li @ref #PPPD_STATUS_INVALID_OPTIONS
 *                      @li @ref #PPPD_STATUS_INVALID_INTERFACE_NAME
 *                      @li @ref #PPPD_STATUS_TTY_LOCKED
 *						@li @ref #PPPD_STATUS_TIMEOUT
 *  @param[in] userdata It is the ReportUserData field passed in the PPPD_ProgressCB structure.
 *
 *  @retval #PPPD_STATUS_OK if success.
	@retval #PPPD_STATUS_NO_MEMORY if memory allocation fails.
	@retval	#PPPD_STATUS_INVALID_INTERFACE_NAME if interface is invalid.
 *
 *  Define a type of callback called by the implementation to report errors.
 */
typedef SYSTEM_STATUS (*PPPD_ReportCB) (PPPD_IfName interfaceName, SYSTEM_STATUS report, const void *userdata);

/*!
 * @brief Define a type of callback called by the implementation to report the progress step.
 *        The userdata parameter is the StateUserData field passed in the PPPD_ProgressCB structure.
 *
 *  @param[in] state Give information about the PPP connection establishment.
 *  @param[in] userdata It is the StateUserData field passed in the PPPD_ProgressCB structure.
 *
 *  @retval #PPPD_STATUS_OK if success.
	@retval #PPPD_STATUS_NO_MEMORY if no memory available.
 *
 *  Define a type of callback called by the implementation to report the progress step.
 */
typedef SYSTEM_STATUS (*PPPD_StateCB)  (PPPD_State state, const void *userdata);


/** @brief The PPPD_ProgressCB structure is used to define two callbacks.
           The ReportCB callback returns a report about the PPP connection (success or failure).
           The StateCB callback gives information about the PPP connection establishment. */
typedef struct
{
    PPPD_ReportCB ReportCB;         /*!< @brief When non null, is a callback called by the implementation to report errors. */
    PPPD_StateCB  StateCB;          /*!< @brief When non null, is a callback called by the implementation to report the progress step. */
    void          *ReportUserData;  /*!< @brief User data pointer passed back to the report callback. */
    void          *StateUserData;   /*!< @brief User data pointer passed back to the state callback. */
} PPPD_ProgressCB;


/** @brief The PPPD_AppConfiguration structure is used to provide the application id, provider id,
 *         InstanceId and the Terminal Id. 
 */
typedef struct
{
    uint32_t ApplicationId;		/*!< @brief Provides the application id to be passed to CA */
    uint32_t ProviderId;        /*!< @brief Provides the provider id to be passed to CA */
	uint32_t InstanceId;		/*!< @brief Instance ID (when same application runs more than once at a time on the same terminal). 
								            If not applicable, this parameter may be set to INSTANCE_ID_UNKNOWN */
	uint32_t TerminalId;		/*!< @brief Terminal ID. If unknown, this parameter may be set to TERMINAL_ID_UNKNOWN */	
} PPPD_AppConfiguration;


/*!
 * @brief PPPD Client Handle used to identify client context
 */
typedef uint32_t PPPD_ClientHandle;

/*!
 * @brief XNET Options provided by PPPD to the client
 */

typedef enum
{
    PPPD_XNET_OPTION_UNDEF,             /*!< @brief PPPD option UNDEF */
    PPPD_XNET_OPTION_SET_MTU,           /*!< @brief PPPD option to set MTU */
    PPPD_XNET_OPTION_ADD_ADDRESS,       /*!< @brief PPPD option to add address */
    PPPD_XNET_OPTION_SET_DNS_SERVER,    /*!< @brief PPPD option to set DNS server */
    PPPD_XNET_OPTION_SET_FLAGS,         /*!< @brief PPPD option to set flags */
    PPPD_XNET_OPTION_DELETE_ADDRESS,    /*!< @brief PPPD option to delete address */
    PPPD_XNET_OPTION_LAST_VALUE         /*!< @brief PPPD option LAST_VALUE */
}PPPD_XNET_Options;

/*!
 * @brief SET_MTU data from PPPD
 */

typedef struct
{
    PPPD_IfName  ifName;        /*!< @brief Interface name */
    int ifMTU;                  /*!< @brief MTU value to set */
}PPPD_SET_MTU_PAYLOAD;

/*!
 * @brief ADD_ADDRESS or DEL_ADDRESS data from PPPD
 */
typedef struct
{
    PPPD_IfName  ifName;                /*!< @brief Interface name */
    uint32_t    prefixLen;              /*!< @brief Prefix length */
    struct sockaddr_storage address;    /*!< @brief systems IP address */
    struct sockaddr_storage destination; /*!< @brief remote system IP address */
}PPPD_SET_ADDRESS_PAYLOAD;

/*!
 * @brief SET_DNS_SERVER data from PPPD
 */
typedef struct
{    
    uint32_t    num_dns_address; /* Size of the array */   
    struct sockaddr_storage *dns_address;      /* Array of buffer containing Domain name information */
}PPPD_SET_DNS_SERVER_PAYLOAD;

/*!
 * @brief SET_FLAGS data from PPPD
 */

typedef struct
{
    PPPD_IfName  ifName;        /*!< @brief Interface name */
    uint32_t flags;             /*!< @brief set flags */
}PPPD_SET_FLAGS_PAYLOAD;



/*!
 * @brief PPPD network configuration 
 */

typedef struct
{
    PPPD_XNET_Options option;
    union
    {
        PPPD_SET_MTU_PAYLOAD        *mtu_payload;
        PPPD_SET_ADDRESS_PAYLOAD    *set_address_payload;    
        PPPD_SET_DNS_SERVER_PAYLOAD *dns_server_payload; 
        PPPD_SET_FLAGS_PAYLOAD      *set_flags_payload;
    }payload;    
}PPPD_NetworkConfiguration;


/*************/
/* Functions */
/*************/

/**  @brief Initiate a PPP connection. This is function provides more control over the PPP configuration.
            The function is asynchronous. In case of success:
             \li A new network interface is automatically brought up and configured with the proper IP address.
             \li If the defaultroute flag has been passed, a default route is also set up to route via the PPP interface.
             \li The name of the interface is returned.

             

  *  @Par 
	 A typical call sequence to establish a PPP connection would be.
  *  @code

+--------------+       +--------------+         +--------------+
|              |       |              |         |              |
| Application  |       |     N C M    |         |     PPPD     |
+--------------+       +--------------+         +--------------+
        |                      |                      |
        | 1. NCM_PPP_Open()    |                      |
        |--------------------->|                      |
        |                      |                      |
        |                      |  2. PPPD_Open()      |
        |                      |--------------------->|
        |                      |                      |
        |                      3. PPP connection Opened
        |                      |<---------------------|
        |                      |                      |
   4. NCM_SESSION_Listener_t(NCM_SESSION_EVENT_FLAG_NCM_CONFIG_APPLIED) 
        |<---------------------|                      |
        |                      |                      |



    SYSTEM_STATUS PPPD_ReportCallback (PPPD_IfName interfaceName, PPPD_Report report, void *userdata);
    SYSTEM_STATUS PPPD_StateCallBack (PPPD_State state, void *userdata);

    int my_open_session()
    {
        SYSTEM_STATUS pppd_retval;

        PPPD_TTYConfiguration tTTYConf =
        {
            "/dev/nds/serial0",        //name of the interface
            PPPD_STOP_BITS_1,          //stop bits
            PPPD_PARITY_NONE,          //parity
            PPPD_DATA_BITS_8,          //size of characters
            PPPD_FLOW_CONTROL_NONE,    //flow control.
            '5',                       //Represent byte to activate the flow control.
            '0',                       //Represent byte to deactivate the flow control.
            PPPD_TTY_PERIPHERAL_MODEM, //modem mode.
        };

        PPPD_ChatConfiguration tChatConf =
        {
            "/NDS/config/chap_chat.conf", //file where the Chat sequence can be found.
            TRUE,                         //Indicate ChatSequence field points to file path
        };

        char ChapSecrets[20] = "ChapSecrets";
        char UserName[20] = "pppuser";

        PPPD_UserConfiguration tUserConf =
        {
              UserName,     //user name
              ChapSecrets,  //server requires CHAP authentication
              NULL,         //server does not require PAP authentication.
              FALSE,        //ChapSecrets point to a buffer.
        };

        PPPD_PPPConfiguration tPPPConf =
        {
              0,        //Asyncmap
              0,        //No compression.
              0,        //No Debug Info
              0,        //Byte value for BSD or Deflate Compression.
              0,        //Byte value for BSD or Deflate Compression.
        };

        char PhoneNums[1][11] = {"1234567890"};

        PPPD_PhoneNumbers tPhoneNums =
        {
            1,                      // Number Of Phone Numbers
            PhoneNums,              // List of Phone Numbers
        };

        PPPD_ProgressCB tProgressCB =
        {
            PPPD_ReportCallback,    // to report errors
            PPPD_StateCallBack,     // to report the progress
            NULL,                   // UserData
            NULL,                   // UserData
        };

        PPPD_IPConfiguration tIPConf =
        {
            1500,                   // MRU
            1500,                   // MTU
            TRUE,                   // DefaultRoute
            FALSE,                  // Primary DNS
            FALSE                   // Secondary DNS
        };

        PPPD_AppConfiguration tAppConf =
        {
        	0x12345,				// Application Id
        	0x67890,				// Provider Id
        	INSTANCE_UNKNOWN,		// Instance Id
        	TERMINAL_UNKNOWN		// Terminal Id
        };

        PPPD_IfName interfaceName;

        memset(interfaceName, 0, sizeof(interfaceName));

        pppd_retval = PPPD_Open(&tTTYConf,
                                &tChatConf,
                                &tUserConf,
                                &tPPPConf,
                                &tIPConf,
                                &tAppConf,  
                                &tProgressCB,                                
                                &tPhoneNums,
                                PPPD_BAUDRATE_9600,
                                PPPD_BAUDRATE_115200,
                                300,
                                interfaceName);

        if (pppd_retval  != PPPD_STATUS_OK)
        {
            printf ("PPP connection failure\n");
            return -1;
        }

        // Perform any client specific action


        PPPD_Close(interfaceName);

        return 0;
    }

  *  @endcode
  *
  *  @param[in]  ptTTYConf     Pointer to a specify serial line configuration (either soft or hard). \n
  *                             NULL means that the PPP shall read its configuration files to get the required information.
  *  @param[in]  ptChatConf    Pointer to the Chat sequence. Use to establish the physical connection by dialing into the server \n.
  *                             It is a string with an EXPECT-SEND syntax. \n
  *                             NULL means that the PPP shall read its configuration files to get the required information.
  *  @param[in]  ptUserConf    Pointer to the information about the login user and password as well as the configuration for CHAP and PAP. \n
  *                             NULL means that the PPP shall read its configuration files to get the required information.
  *  @param[in]  ptPPPConf     Allow extra configuration parameters to be passed to the PPP daemon (debug, async map, etc.). \n
  *                             NULL means that the PPP shall read its configuration files to get the required information.
  *  @param[in]  ptIPConf      Pointer to the IP configuration. Allow the Default Route and/or the Primary and/or secondary DNS negotiation. \n
  *                             The MTU and the MRU value can be proposed too. \n
  *                             NULL means that the PPP shall read its configuration files to get the required information.
  *  @param[in]  ptAppConf	   Pointer to the App Configuration. This parameter provides the application id, provider id, instance Id and the terminal id.
  *								NULL means that the PPP shall use the repective UNKNOWN values for application id, provider id, Instance Id and terminal Id.
  *  @param[in]  ptProgressCB  Allow the caller to attach callbacks to follow the connection establishment and to trap errors.
  *  @param[in]  ptPhoneNums   The sorted list of the phone numbers to try.
  *  @param[in]  minBaudRate   The minimum baud rate to be used. (Specify PPPD_BAUDRATE_DON_T_CARE to use any rate)
  *  @param[in]  maxBaudRate   The maximum baud rate to be used. (Specify PPPD_BAUDRATE_DON_T_CARE to use any rate)
  *  @param[in]  timeout       Timeout in secs before idle connection is dropped. Set this value to zero to never timeout.
  *  @param[out] interfaceName The function will copy back in this area the name of the newly created PPP interface \n
  *                             (something like "ppp0" for the first one, "ppp1" for the second one, etc.).
  *  @retval #PPPD_STATUS_OK if success.
  *	 @retval #PPPD_STATUS_FAILURE in case of failure.
  *	 @retval #PPPD_STATUS_NO_MEMORY if memory allocation fails.
  *	 @retval #PPPD_STATUS_INVALID_OPTIONS for invalid options.
  *
  *  Initiate a PPP connection.
  */
SYSTEM_STATUS PPPD_Open(const PPPD_TTYConfiguration  *ptTTYConf,
                        const PPPD_ChatConfiguration *ptChatConf,
                        const PPPD_UserConfiguration *ptUserConf,
                        const PPPD_PPPConfiguration  *ptPPPConf,
                        const PPPD_IPConfiguration   *ptIPConf,
                        const PPPD_AppConfiguration  *ptAppConf,
                        const PPPD_ProgressCB        *ptProgressCB,
                        const PPPD_PhoneNumbers      *ptPhoneNums,
                        PPPD_Baudrate                 minBaudRate,
                        PPPD_Baudrate                 maxBaudRate,
                        uint32_t                      timeout,
                        PPPD_IfName                   interfaceName);

/**  @brief Get negotiated options of a PPP connection.
            The function is a synchronous one: it blocks the caller as long as all in parameters are not filled or an error has occurred.
  *  @param[in]  interfaceName      The PPP interface name provided by PPPD_Open() (for example "ppp0").
  *  @param[out] MTU                The negotiated value in bytes of the PPP interface MTU.
  *  @param[out] MRU                The negotiated value in bytes of the PPP interface MRU.
  *  @param[out] localAddress       The string in which the negotiated local address of the PPP interface is. \n
  *                                  It's the address set on the PPP interface. \n
  *  @param[out] peerAddress        The string in which the negotiated peer address of the PPP interface is. \n
  *                                  It's the address of the peer through the PPP interface. \n
  *  @param[out] defaultGateway     The string in which the negotiated address of the default gateway is. \n
  *                                  The string can be empty if no default gateway has been negotiated.
  *  @param[out] primaryDNS         The string in which the negotiated address of the primary DNS server is. \n
  *                                  The string can be empty if no primary DNS address has been negotiated.
  *  @param[out] secondaryDNS       The string in which the negotiated address of the secondary DNS server is. \n
  *                                  The string can be empty if no secondary DNS address has been negotiated.
  *
  *  @retval #PPPD_STATUS_OK in success.
  *  @retval #PPPD_STATUS_NO_MEMORY if memory allocation fails.
  *  @retval #PPPD_STATUS_INVALID_INTERFACE_NAME in case of invalid name.
  *
  *  Get the negotiated options during the PPP connection.
  */
SYSTEM_STATUS PPPD_GetOptions(PPPD_IfName        interfaceName,
                              uint32_t           *MTU,
                              uint32_t           *MRU,
                              PPPD_AddressString localAddress,
                              PPPD_AddressString peerAddress,
                              PPPD_AddressString defaultGateway,
                              PPPD_AddressString primaryDNS,
                              PPPD_AddressString secondaryDNS);


/*!
 * @brief Terminate a PPP connection.
 *          The function is a synchronous one: it blocks the caller as long as the closure has not been completed or an error has occurred.
 *
 *  @param[in] interfaceName The PPP interface name provided by PPPD_Open() (for example "ppp0").
 *
 *  @retval #PPPD_STATUS_OK if success.
 *  @retval #PPPD_STATUS_INVALID_INTERFACE_NAME incase of invalid interface.
 *
 *  Terminate a PPP connection.
 */
SYSTEM_STATUS PPPD_Close(PPPD_IfName interfaceName);


/*!
 * @brief Client Callback
 *          This is used by PPPD client to configure the TCP/IP stack
 *  @param[in] handle handle returned by PPPD to identify the client
 *  @param[in] xnet_settings An array of configuration parameters
 *  @param[in] xnet_settings An array of configuration parameters
 *  @param[in] userContext Context of the client
 */

typedef void (*PPPD_XNET_NOTIFIER) (PPPD_ClientHandle handle,PPPD_NetworkConfiguration *xnet_configuration,uint32_t num_configuration,void *userContext);

/*!
 * @brief Register Client
 *          This is an API used by PPPD client to register its callback to configure the TCP/IP stack
 *  @param[in] callback callback registered by client to get XNET settings 
 *  @param[out] handle handle returned by PPPD to identify the client
 *  @param[in] userContext Context given as parameter to the callback function. 
 *  @retval #PPPD_STATUS_OK if success.
 *  @retval #PPPD_STATUS_FAILURE in case of failure.  
 */
SYSTEM_STATUS PPPD_RegisterClient(PPPD_XNET_NOTIFIER callback, PPPD_ClientHandle *handle,void *userContext);

/*!
 * @brief Unregister Client
 *          This is an API used by PPPD client to unregister its callback 
 *  @param[in] handle handle to identify the registered callback
 *  @retval #PPPD_STATUS_OK if success.
 *  @retval #PPPD_STATUS_FAILURE in case of failure.  
 */
SYSTEM_STATUS PPPD_UnRegisterClient(PPPD_ClientHandle handle);



/** @}
 * End of group belonging
 */

#endif /* PPPD_API_H_ */

/* ICD RULE - must have final whitespace at end of header (and source files) */

