/******************************************************************************
*			Copyright (c) 2006		 : NDS - News Digital Systems			  *
*																			  *
*			 P R O P R I E T A R Y		 C O N F I D E N T I A L			  *
*******************************************************************************
* The copyright of this document is vested in News Digital Systems Ltd. 	  *
* without whose prior written permission its contents must not be published,  *
* adapted or reproduced in any form or disclosed or issued to any third party.*
*******************************************************************************
*																			  *
*  Project Name 	   :  AppEngine 										  *
*  Task/Module Name    :  System Diagnostics								  *
*  File Name		   :  Diagnostics.h 									  *
*  Author			   :  Ramaraj Bijur 									  *
*  Originated		   :													  *
*																			  *
*  Description		   :  Interface to deal with System Diagnostics 		  *
*					   :													  *
*																			  *
*******************************************************************************
*																			  *
*  Last Modification  (Ref. PVCS for Modification History)					  *
*  -------------------------------------------------------					  *
*  $Revision:   1.3  $$Author:   surendras  $$Date:   Nov 08 2006 16:21:30  $ *
*																			  *
******************************************************************************/

#ifndef _DIAGNOSTICS_H_
#define _DIAGNOSTICS_H_

#ifndef _in_
#define _in_
#endif

#ifndef _out_
#define _out_
#endif

#ifndef _in_out_
#define _in_out_
#endif

#if defined(ENABLE_FP_MONITORING) || defined(FEATURE_FP_MONITORING)
#include "fpmonitor.h"
#endif


#define MAX_CA_DIAG_CHARACTERS		(25)
#define MAX_CA_DIAG_STRING_LENGTH	(512)
#define VERSION_ID_STRING_LENGTH	(32)
#define VERSION_ID_COMPONENT_COUNT	(6)
#define VERSION_STRING_SIZE 		(128) /* The string returned by rcsID */
#define MAX_STB_PROP_DATA_LENGTH        (255)
#define VGC_DRM_VERSION_STRING_SIZE     (256U)
#define VGC_DRM_TIMESTAMP_STRING_SIZE   (32U)
#define MAX_CURL_VERSION_STRING_LEN     (128)
#define MAX_SSL_VERSION_STRING_LEN      (128)

#define VALUE_TWO                   (2)

#define VALUE_ONE                   (1)

#define DECIMAL_BASE_VALUE          (10)

#define HEX_BASE_VALUE              (16)


#ifdef FEATURE_DEBUG_DIAGNOSTICS
/* Feature Id to get the diagnostic info from components,
 * these constant values are directly referring to DiagnosticsManager.java
 * constants related to debug diagnostcis feature id */
typedef enum _feature_id
{
    DIAG_FEATURE_ID_THUMBNAIL = 1,
    DIAG_FEATURE_ID_DISK,
    DIAG_FEATURE_ID_CAL,
    DIAG_FEATURE_ID_HTTP,
    DIAG_FEATURE_ID_AMS,
    DIAG_FEATURE_ID_CATALOG,
    DIAG_FEATURE_ID_SERVICE_TUNE_INFO,
    DIAG_FEATURE_ID_SIGNUP_INFO,
    DIAG_FEATURE_ID_SUPPRESSION_DB,
    DIAG_FEATURE_ID_MEDIA_CONN_INFO,
    DIAG_FEATURE_ID_HYBRID_INFO,
    DIAG_FEATURE_ID_EIT_INFO,
    DIAG_FEATURE_ID_DSMCC,
    DIAG_FEATURE_ID_IFACE_STATISTICS,
    DIAG_FEATURE_ID_AV_OUTPUT,
    DIAG_FEATURE_ID_APPSTORE_INFO = 16,
    DIAG_FEATURE_ID_MHSI_INFO = 18,    /* Value 17 is allocated by EPG for MoCA so allocating MHSI as 18 */
    DIAG_FEATURE_ID_CHANNEL_SUBSCRIPTION = 20,
    DIAG_FEATURE_ID_FALLBACK_TS_SCAN = 21,
    DIAG_FEATURE_ID_MAX_VALUE = 22
} DIAG_FEATURE_ID;
#endif /* FEATURE_DEBUG_DIAGNOSTICS */

#define MAX_USB_MODEM_CONFIG_PARAMS (4)
#define MODEM_CONFIG_STRING_MAXSIZE (25)

#ifdef FEATURE_NETFLIX_APP
#define ENG_MAX_NETFLIX_ESN_LENGTH                      (128)
#define ENG_MAX_NETFLIX_NRDP_SDK_VERSION_LENGTH         (VERSION_STRING_SIZE)
#endif /* FEATURE_NETFLIX_APP */

#ifdef FEATURE_PRE_INTEGRATED_OTT_APPS
#define ENG_MAX_PREINTOTTAPP_NAME_LENGTH                (64)
#define ENG_MAX_PREINTOTTAPP_VERSION_LENGTH             (64)
#define ENG_MAX_PREINTOTTAPP_METADATA_LENGTH            (128)
/* Need to be defined/exported from CORE provision module, keeping it here temporarily */
#define ENG_MAX_SIZE_PROV_STATUS_INFO                    (64)
#endif /* FEATURE_PRE_INTEGRATED_OTT_APPS */


/* Component IDs used in DIAGNOSTICS_GetSoftwareDiagnostics */

typedef enum
{
    IENGINE = 1,        /* Component ID of iEngine Software Component */
    VMENGINE,           /* Component ID of VM Software Component */
    HTMLENGINE,         /* Component ID of HTML Engine Software Component */
    APPMGR,             /* Component ID of AppManager Software Component */
    APPLICATION,        /* Component ID of Application Software Component */
    CASM,               /* Component ID of CASM Software Component */
    APPENGINE,          /* Component ID of AppEngine Software Component */
    MIDDLEWARE,         /* Component ID of Core Software Component */
    RECVSOFTWARE,       /* Component ID of Reciever Software Component */
    HDI2CDISHIM,        /* Component ID of HDI2CDI SHIM Software Component */
    GRAPHICS,           /* Component ID of Graphics Software Component*/
    VERIFIER_GLUE,      /* Component ID of Verifier Glue Software Component*/
    XTV,                /* Component ID of XTV Software Component*/
    EPGENGINE,          /* Component ID of EPGEngine Software Component*/
    NETFRONT_BROWSER,    /* Component ID of NetFront Browser Software Component*/
    ACM                 /* Component ID of ACM Software Component*/

} DIAGNOSTICS_COMPONENT_TYPE;


typedef enum {
   VGV_CB_STATUS_OK = 0,
   VGV_CB_STATUS_FAIL,
   VGV_CB_CARRIER_DROPED_WITHOUT_DATA,
   VGV_CB_CARRIER_DROPED,
   VGV_CB_TIMEOUT_EXCEEDED,
   VGV_CB_FRAIMING_ERROR,
   VGV_CB_INVALID_PACKET,
   VGV_CB_INVALID_LRC,
   VGV_CB_INSUFFICIENT_PACKETS,
   VGV_CB_ACC_BUFFER_OVERFLOW,

   VGV_CB_MODEM_ACCESS_ERROR,
   VGV_CB_MODEM_RESET_ERROR,
   VGV_CB_MODEM_NO_CARRIER,
   VGV_CB_MODEM_NO_DIALTONE,
   VGV_CB_MODEM_BUSY,
   VGV_CB_MODEM_NO_ANSWER,
   VGV_CB_MODEM_DIAL_ERROR,
   VGV_CB_LOGIN_FAIL,
   VGV_CB_SEND_DATA_FAILURE,
   VGV_CB_GENERAL_ERROR,

   /* extended callback errors */
   VGV_CB_INVALID_HANDLE,
   VGV_CB_INVALID_PROTOCOL,
   VGV_CB_LINK_INVALID,
   VGV_CB_LINK_IN_USE,
   VGV_CB_LINK_UNREGISTERED,
   VGV_CB_LINK_DOWN,
   VGV_CB_SECURITY,
   VGV_CB_PROTOCOL_ERROR,
   VGV_CB_HW_FAILURE,
   VGV_CB_SOCKET_INVALID,

   VGV_CB_SOCKET_IN_USE,
   VGV_CB_SOCKET_CONNECT_FAIL,
   VGV_CB_WRONG_STATE,
   VGV_CB_RECEIVE_DATA_FAILURE,
   VGV_CB_PHONE_LINE_NOT_CONNECTED,
   VGV_CB_MAX_CONNECT_STATUS_INVALID
}DIAGNOSTICS_VGV_CALLBACK_CONNECT_STATUS;



/*
 * Structure denoting the version to be used for diagnostics data. e.g.
 * The middleware version, the application version and others.
 */
typedef struct
	_DIAGNOSTICS_VERSION
	{
		ULONG  date;							/* Release Date of the component	*/
		UBYTE  id[VERSION_ID_STRING_LENGTH];	/* Version of the component 		*/
	} DIAGNOSTICS_VERSION;

/* DRMA Data Structure */
typedef struct
    _DIAGNOSTICS_DRMA
    {
        UBYTE    DRMAVersionString[VGC_DRM_VERSION_STRING_SIZE];
    } DIAGNOSTICS_DRMA;

/* CURL diagnostics data structure */
typedef struct
    _DIAGNOSTICS_CURL_DATA
    {
        UBYTE  curl_version_string[MAX_CURL_VERSION_STRING_LEN];	/* Version of CURL  */
        UBYTE  ssl_version_string[MAX_CURL_VERSION_STRING_LEN];	/* Version of SSL  */
    } DIAGNOSTICS_CURL_DATA;

/* CA diagnostics data structure */
typedef struct
    _DIAGNOSTICS_CA
    {
        ULONG               cardID;                                         /* Smart card ID                            */
        ULONG               masterCardID;                                   /* Master Smart card ID                     */
        UBYTE               cardIDCheckdigit;                               /*Smart Card check digit                    */
        UBYTE               masterCardIDCheckdigit;                         /*Master Card check digit                   */
        USHORT              bouquetID;                                      /* bouquet ID                               */
        DIAGNOSTICS_VERSION cardVersion;                                    /* Smart card version                       */
        UBYTE               cardVersionString[VERSION_STRING_SIZE];         /* Smart card version in string format      */
        DIAGNOSTICS_VERSION CAVersion;                                      /* Version of VideoGuard                    */
        UBYTE               CAVersionString[VERSION_STRING_SIZE];           /* Unparsed Version String of VideoGuard    */
        UBYTE               CADiagnosticsData[MAX_CA_DIAG_STRING_LENGTH];   /* Diagnostics data related to VideoGuard   */
        UBYTE               cardAuthorised;                                 /* Card Authorisation Status                */
        UBYTE               vgvVersion[VERSION_STRING_SIZE];
    } DIAGNOSTICS_CA;

/*
	Driver diagnostics data structure
*/
typedef struct
	_DIAGNOSTICS_DRIVER
	{
		UBYTE				driverVersionString[VERSION_STRING_SIZE];		/* Version of Driver					*/
		DIAGNOSTICS_VERSION driverVersion;									/* Unparsed version string of driver	*/
	} DIAGNOSTICS_DRIVER;


/*
	Hardware diagnostics data structure
*/
typedef struct
	_DIAGNOSTICS_HARDWARE
	{
#if defined(SERIAL_NUMBER_FROM_SERIAL_PARTITION)
             UBYTE serialnumberarray[SERIAL_NUMBER_STRING_SIZE];  /* Serial number of the STB    */
#endif
             UBYTE manufacturerID;		/* Manufacturer ID of the STB	*/
             UBYTE STBModel; 			/* Model of the STB 			*/
             UBYTE hardwareID;			/* Hardware ID of the STB		*/
             UBYTE model_id_bl2;         /* model identification for second loader */
             USHORT software_version_id_bl2; /* second loader software version */
             UBYTE is_valid_bl2;          /* validity of second bootloader */
             UBYTE reserved;              /* reserved for future use */
             ULONG serialNumber; 		 /* Serial number of the STB 	*/
	} DIAGNOSTICS_HARDWARE;


/*
	Software diagnostics data structure
*/
typedef struct
	_DIAGNOSTICS_SOFTWARE
	{
		UBYTE				componentName[VERSION_STRING_SIZE]; 			/* Name of the Software Component.e.g iEngine, VM Engine, etc.		   */
		UBYTE				componentVersionByteArray[VERSION_STRING_SIZE]; /* Unparsed version string (rcsID) of the software component		   */
		UBYTE				componentVersionID[VERSION_STRING_SIZE];		/* Version of the software component								   */
		UBYTE				componentProcType[VERSION_STRING_SIZE]; 		/* Processor type for which the software component was built. e.g,etc  */
		UBYTE				componentBuildType[VERSION_STRING_SIZE];		/* Build Type of the software component , may be PRODUCT or DEBUG	   */
		ULONG				componentVersionDate;							/* Release Date of the software component							   */
	} DIAGNOSTICS_SOFTWARE;

/*
	Download error diagnostics data structure reprenting any error encountered during download.
	It is part of Download Diagnostics data structure.
*/
typedef struct
	_DOWNLOAD_ERROR
	{
		USHORT errorLevel;							/* Level of software download Error 			 */
		USHORT errorNumber; 						/* Number of software download Error			 */
		USHORT errorType;							/* Type of software download Error				 */
		USHORT errorCount;							/* Count of number of software download Errors	 */
		UBYTE  errorText[DLD_MAX_ERR_COMMENT+1];
	} DOWNLOAD_ERROR;


/*
	Software download diagnostics data structure.
*/
typedef struct
	_DIAGNOSTICS_SOFTWARE_DOWNLOAD
	{
		USHORT			downloadStatus; 		/* current download status			  */
		USHORT			percentageCompleted;	/* percentage of download completed   */
		USHORT			newVersion;	            /* New Software Version               */
		ULONG			startTime;				/* start time of download			  */
		ULONG			endTime;				/* end time of download 			  */
		DOWNLOAD_ERROR	error;					/* Error encountered during download  */
	} DIAGNOSTICS_SOFTWARE_DOWNLOAD;

typedef struct
	_DIAGNOSTICS_MGR
	{
		ULONG	original_release_no;			/* Original release number for the STB	*/
	} DIAGNOSTICS_MGR;

typedef enum
    _CALLBACK_INFO
    {
        CB_INFO_TYPE_TIME,
        CB_INFO_TYPE_STATUS
    } CALLBACK_INFO;

typedef enum
    _SUB_TABLE_TYPE
    {
        SUB_TABLE_TYPE_NIT,
        SUB_TABLE_TYPE_BAT
    } SUB_TABLE_TYPE;

typedef union
	_MODEM_DIAGNOSTICS_INFO
	{
		ULONG	diag_info_long;		/* Modem Diagnostics information as Long value*/
		USHORT	diag_info_int; 		/* Modem Diagnostics information as integer value*/
	} MODEM_DIAGNOSTICS_INFO;

#ifdef FEATURE_AMS
typedef struct
    _AMS_DIAGNOSTICS_INFO
    {
        ULONG last_forwarded_time; /* time of last AMS callback */
        BOOLEAN enable_status; /* status which tells whether AMS is enabled or not */
        BOOLEAN last_forwarded_status; /* status of last AMS callback */
    } AMS_DIAGNOSTICS_INFO;
#endif /* FEATURE_AMS */

typedef enum _NETWORK_DEVICE_TYPE
{
    NETWORK_DEVICE_TYPE_NONE,       /* Network device type None */
    NETWORK_DEVICE_TYPE_ETHERNET,   /* Network device type Onboard Ethernet */
    NETWORK_DEVICE_TYPE_WIFI,       /* Network device type onboard Wifi */
    NETWORK_DEVICE_TYPE_DONGLE      /* Network device type USB Dongle */
} NETWORK_DEVICE_TYPE;

typedef enum _NETWORK_DEVICE_DONGLE_SUB_TYPE
{
    NETWORK_DEVICE_DONGLE_SUB_TYPE_NONE,      /* Network device dongle sub type None */
    NETWORK_DEVICE_DONGLE_SUB_TYPE_ETHERNET,  /* Network device dongle sub type Ethernet */
    NETWORK_DEVICE_DONGLE_SUB_TYPE_WIFI,      /* Network device dongle sub type Wifi */
    NETWORK_DEVICE_DONGLE_SUB_TYPE_MODEM      /* Network device dongle sub type MODEM */
} NETWORK_DEVICE_DONGLE_SUB_TYPE;

#ifdef FEATURE_SWM_SUPPORT
typedef enum _SWM_TUNER_REG_STATE
{
    REGISTRATION_IN_PROGRESS,
    TUNER_REGISTERED,
    FAILED,
    NO_MORE_ADDRESS
}SWM_TUNER_REG_STATE;
#endif /* FEATURE_SWM_SUPPORT */

typedef struct _USB_CONFIG_PARAMS
{
    USB_GSM_CONFIG_TYPE config_type;
    UBYTE config_length;
    UBYTE config_string[MODEM_CONFIG_STRING_MAXSIZE];
} USB_CONFIG_PARAMS;

typedef struct _USB_MODEM_CFG
{
    USB_CONFIG_PARAMS config_array[MAX_USB_MODEM_CONFIG_PARAMS];
} USB_MODEM_CFG;

typedef struct _USB_DONGLE_MODEM_INFO
{
    ULONG vendor_id;              /* Vendor Id for dongle sub type modem */
    ULONG product_id;             /* Product Id for dongle sub type modem */
    USB_MODEM_CFG config;         /* modem Configuration parameters */
} USB_DONGLE_MODEM_INFO;

typedef struct _NETWORK_DEVICE_INFO
{
    NETWORK_DEVICE_TYPE device_type;                /* network device type */
    NETWORK_DEVICE_DONGLE_SUB_TYPE dongle_sub_type; /* sub device type for network device */
    BOOLEAN is_active;                              /* flag which tells whether network device is active or not */

    union
    {
        USB_DONGLE_MODEM_INFO usb_modem_info;       /* usb dongle modem information */
    }device_info;
} NETWORK_DEVICE_INFO;

typedef struct _MEDIAGATEWAY_DIAG_INFO
{
    ULONG hosting_status;
}MEDIAGATEWAY_DIAG_INFO;

#ifdef FEATURE_SWM_SUPPORT
typedef struct _DIAGNOSTICS_SWM
{
    USHORT detected;
    ULONG firmware_version;
}DIAGNOSTICS_SWM;

typedef struct _SWM_TUNER_STATE_INFO
{
    ULONG tuner_state;
    ULONG channel_frequency;
}SWM_TUNER_STATE_INFO;
#endif /* FEATURE_SWM_SUPPORT */


#ifdef FEATURE_NETFLIX_APP
typedef struct _DIAGNOSTICS_NETFLIX
{
    UBYTE esn_number[ENG_MAX_NETFLIX_ESN_LENGTH];                   /* ESN Number for specific STB */
    UBYTE netflix_version[ENG_MAX_NETFLIX_NRDP_SDK_VERSION_LENGTH]; /* NETFLIX NRDP Software Version */
} DIAGNOSTICS_NETFLIX;
#endif /* FEATURE_NETFLIX_APP */

#ifdef FEATURE_PRE_INTEGRATED_OTT_APPS
/*
 * Structure denoting the Pre-Integrated OTT Apps info to be used for diagnostics data. e.g.
 * The application name, the application version and application metadata.
 */
typedef struct _PREINTOTTAPPS_DIAG_INFO
{
    UBYTE app_name[ENG_MAX_PREINTOTTAPP_NAME_LENGTH];           /* Pre-Integrated OTT App Name */
    UBYTE app_version[ENG_MAX_PREINTOTTAPP_VERSION_LENGTH];     /* Pre-Integrated OTT App Version */
    UBYTE app_metadata[ENG_MAX_PREINTOTTAPP_METADATA_LENGTH];   /* Pre-Integrated OTT App Metadata */
} PREINTOTTAPPS_DIAG_INFO;
#endif /* FEATURE_PRE_INTEGRATED_OTT_APPS */

typedef void (*CMDCServerStatusCallback) (_in_ UBYTE server_status);

/*********************External Functions exposed*****************************/
/******************************************************************************
 *  Function    : ENGAPIDiagnosticsGetFrontEndSourceType
 *
 *  Description : Get the fron tEnd Source based on the Source Connection Type
 *
 *  Parameters  :[IN] SourceConnectionType (like SI, HybridService)
 *               [OUT] frontEndSource (like IP,Satellite etc)
 *
 *  Returns     : STATUS- OK if successful, ERROR otherwise
 ****************************************************************************/
STATUS ENGAPIDiagnosticsGetFrontEndSourceType(_in_ SOURCE_CONNECTION_TYPE source_connection_type ,_out_ ULONG *front_end_source);

/******************************************************************************
 *  Function    : ENGAPIDiagnosticsGetProximityData
 *
 *  Description : Get the Proximity diagnostic data for the proximity check.
 *
 *  Parameters  : proximity_data [OUT]:  A pointer for fetching the
 *                                              diagnostic string
 *
 *  Returns     : STATUS- OK if successful, ERROR otherwise
 ****************************************************************************/
STATUS ENGAPIDiagnosticsGetProximityData(_out_ void* proximity_data);

/******************************************************************************
 *  Function    : ENGAPIDiagnosticsGetDRMDeviceID
 *
 *  Description : Get the DRM Device Id of this Box.
 *
 *  Parameters  : device_id [OUT]:  DRM device ID of this box
 *
 *  Returns     : STATUS- OK if successful, ERROR otherwise
 ****************************************************************************/
STATUS ENGAPIDiagnosticsGetDRMDeviceID(_out_ UBYTE* device_id);

/******************************************************************************
 *  Function    : ENGAPIDiagnosticsGetDRMDomainId
 *
 *  Description : Get the DRM Domain Id of this Box.
 *
 *  Parameters  : device_id [OUT]:  DRM device ID of this box
 *
 *  Returns     : STATUS- OK if successful, ERROR otherwise
 ****************************************************************************/
    STATUS ENGAPIDiagnosticsGetDRMDomainId(_out_ UBYTE *domain_id, _in_out_ USHORT *domain_id_len);

/******************************************************************************
 *  Function    : ENGAPIDiagnosticsGetDRMActivationStatus
 *
 *  Description : Called by the Application to get the CASM DRMA Status
 *
 *  Parameters  : activation_status [OUT]:
 *
 *  Returns     : STATUS- OK if successful, ERROR otherwise
 ****************************************************************************/
STATUS ENGAPIDiagnosticsGetDRMActivationStatus(_out_ int* activation_status);

/******************************************************************************
 *  Function    : ENGAPIDiagnosticsGetDRMReceptionData
 *
 *  Description : Called by the Application to get the activation time and activation type info from DSAM
 *
 *  Parameters  : reception_type [OUT]:
 *                     reception_timedate [OUT]:
 *
 *  Returns     : STATUS- OK if successful, ERROR otherwise
 ****************************************************************************/
STATUS ENGAPIDiagnosticsGetDRMReceptionData(_out_ unsigned int* reception_type, _out_ unsigned int* reception_timedate);

/*************************************************************************/
/* Function:    ENGAPIDiagnosticsGetDRMADiagnostics                      */
/*                                                                       */
/* Description:  Get the DRMA Diagnostics Data                           */
/*                                                                       */
/* Returns:                                                              */
/*   OK        If successful                                             */
/*   ERROR     otherwise.                                                */
/*                                                                       */
/* Parameters:                                                           */
/* DIAGNOSTICS_DRMA* OUT DRMA Diagnostics data structure                 */
/*************************************************************************/
STATUS ENGAPIDiagnosticsGetDRMADiagnostics(_out_ DIAGNOSTICS_DRMA *drma_data);

/******************************************************************************
 *  Function    : ENGAPIDiagnosticsGetCURLData
 *
 *  Description : Get the CURL Data
 *
 *  Parameters  : curl_data [OUT]:  curl Data
 *
 *  Returns     : STATUS- OK if successful, ERROR otherwise
 ****************************************************************************/
STATUS ENGAPIDiagnosticsGetCURLData(_out_ DIAGNOSTICS_CURL_DATA* curl_data);

/*************************************************************************/
/* Function:	 ENGAPIDiagnosticsGetCADiagnostics						 */
/*																		 */
/* Description:  Get the CA Diagnostics Data							 */
/*																		 */
/* Returns: 															 */
/*	 OK 		 If successful											 */
/*	 ERROR		 otherwise. 											 */
/*																		 */
/* Parameters:															 */
/*	DIAGNOSTICS_CA*  OUT   CA Diagnostics data structure				 */
/*************************************************************************/
STATUS
	ENGAPIDiagnosticsGetCADiagnostics (_out_ DIAGNOSTICS_CA* ca_diagnostics);

/*************************************************************************/
/* Function:	 ENGAPIDiagnosticsGetDriverDiagnostics					 */
/*																		 */
/* Description:  Get the Driver Diagnostics Data						 */
/*																		 */
/* Returns: 															 */
/*	 OK 		 If successful											 */
/*	 ERROR		 otherwise. 											 */
/*																		 */
/* Parameters:															 */
/*	DIAGNOSTICS_DRIVER*  OUT   Driver Diagnostics data structure		 */
/*************************************************************************/
STATUS
	ENGAPIDiagnosticsGetDriverDiagnostics (_out_ DIAGNOSTICS_DRIVER* driver_diagnostics);

/*************************************************************************/
/* Function:	 ENGAPIDiagnosticsGetHardwareDiagnostics				 */
/*																		 */
/* Description:  Get the Hardware Diagnostics Data						 */
/*																		 */
/* Returns: 															 */
/*	 OK 		 If successful											 */
/*	 ERROR		 otherwise. 											 */
/*																		 */
/* Parameters:															 */
/*	DIAGNOSTICS_HARDWARE*  OUT	 Hardware Diagnostics data structure	 */
/*************************************************************************/
STATUS
	ENGAPIDiagnosticsGetHardwareDiagnostics (
		_out_ DIAGNOSTICS_HARDWARE* hardware_diagnostics);

/*************************************************************************/
/* Function:	 ENGAPIDiagnosticsGetLoaderDeliveryDescriptor		     */
/*																		 */
/* Description:  Get the FDCA Info                                       */
/*																		 */
/* Returns: 															 */
/*	 OK 		 If successful											 */
/*	 ERROR		 otherwise. 											 */
/*																		 */
/* Parameters:															 */
/*  SRC_TYPE_FOR_FDCA_INFO  IN  Indentifier for the type of data         */
/*	DLD_FDCA_INFO*  OUT   FDCA Data                                      */
/*************************************************************************/
STATUS
    ENGAPIDiagnosticsGetLoaderDeliveryDescriptor(
        _in_ SRC_TYPE_FOR_FDCA_INFO src_type,
        _out_ DLD_FDCA_INFO *fdca_info);

/*************************************************************************/
/* Function:	 ENGAPIDiagnosticsGetSoftwareDiagnostics				 */
/*																		 */
/* Description:  Get the Software Diagnostics Data						 */
/*																		 */
/* Returns: 															 */
/*	 OK 		 If successful											 */
/*	 ERROR		 otherwise. 											 */
/*																		 */
/* Parameters:															 */
/*	DIAGNOSTICS_SOFTWARE*  OUT	 Software Diagnostics data structure	 */
/*************************************************************************/
STATUS
	ENGAPIDiagnosticsGetSoftwareDiagnostics (
		_out_ DIAGNOSTICS_SOFTWARE* software_diagnostics,
		_in_  DIAGNOSTICS_COMPONENT_TYPE component_id);

/*************************************************************************/
/* Function:	 ENGAPIDiagnosticsGetSoftwareDownloadDiagnostics		 */
/*																		 */
/* Description:  Get the Software Download Diagnostics Data 			 */
/*																		 */
/* Returns: 															 */
/*	 OK 		 If successful											 */
/*	 ERROR		 otherwise. 											 */
/*																		 */
/* Parameters:															 */
/*	DIAGNOSTICS_SOFTWARE_DOWNLOAD*	OUT 								 */
/*						Software Download Diagnostics data structure	 */
/* downloadSoftwareID IN - Type of software for which download info will */
/*                         be fetched                                    */
/*************************************************************************/
STATUS
	ENGAPIDiagnosticsGetSoftwareDownloadDiagnostics (
		_out_ DIAGNOSTICS_SOFTWARE_DOWNLOAD* download_diagnostics,
		_in_ UBYTE downloadSoftwareID);

/*************************************************************************/
/* Function:     ENGAPIDiagnosticsGetTuningStatus                        */
/*                                                                       */
/* Description:  Get the Tuning Status of given tuner ID                 */
/*                                                                       */
/* Returns:  STATUS                                                      */
/*      OK     - If successful                                           */
/*      ERROR  - otherwise.                                              */
/*                                                                       */
/* Parameters:                                                           */
/*  TUNING_STATUS* - OUT   Tuning Status of the given tuner               */
/*************************************************************************/
STATUS
ENGAPIDiagnosticsGetTuningStatus (_in_ FRONTEND_TYPE front_end_type,_in_ DEVICE_NO tuner_id,
        _out_ TUNING_STATUS* tuning_status);

/*************************************************************************/
/* Function:     ENGAPIDiagnosticsGetTunerMaxMinSignalStrengthCapability */
/*                                                                       */
/* Description:  Get the max and min signal strength capabalities of the */
/*               tunner.                                                 */
/* Returns:  STATUS                                                      */
/*      OK     - If successful                                           */
/*      ERROR  - otherwise.                                              */
/*                                                                       */
/* Parameters:                                                           */
/*  _out_ RF_STRENGTH_CAPABILITY ref_strength_capability     */
/*************************************************************************/
STATUS
    ENGAPIDiagnosticsGetTunerSignalStrengthCapability(_in_ FRONTEND_TYPE front_end_type,
        _in_ DEVICE_NO tuner_id, _out_ RF_STRENGTH_CAPABILITY *rf_strength_capability);

/*************************************************************************/
/* Function:     ENGAPIDiagnosticsGetTunerSignalQuality */
/*                                                                       */
/* Description:  Get the signal strength, signal quality and             */
/*               bit error rate of the tunner.                           */
/* Returns:  STATUS                                                      */
/*      OK     - If successful                                           */
/*      ERROR  - otherwise.                                              */
/*                                                                       */
/* Parameters:                                                           */
/*  _out_ signal_strength, signal_margin and bit_error_rate     */
/*************************************************************************/
STATUS
    ENGAPIDiagnosticsGetTunerSignalQuality(_in_ FRONTEND_TYPE front_end_type,
                        _in_ DEVICE_NO tuner_id, _out_ UBYTE *signal_strength,
                       _out_ UBYTE *signal_margin, _out_ uint32_t *bit_error_rate);

/*************************************************************************/
/* Function:     ENGAPIDiagnosticsGetFrontEndSignalInfo */
/*                                                                       */
/* Description:  Get frontend signal info tuner status, signal strength, */
/*               signal margin and cnr                                   */
/* Returns:  STATUS                                                      */
/*      OK     - If successful                                           */
/*      ERROR  - otherwise.                                              */
/*                                                                       */
/* Parameters:                                                           */
/*  _out_ tuner status, signal_strength, signal_margin and cnr          */
/*************************************************************************/
STATUS ENGAPIDiagnosticsGetFrontEndSignalInfo (_out_ TUNER_STATUS *tuner_stat,
                                               _out_ UBYTE *signal_strength,
                                               _out_ UBYTE *signal_margin,
                                               _out_ USHORT *cnr);

/*************************************************************************/
/* Function:	 ENGAPIDiagnosticsGetOriginalReleaseNumber				 */
/*																		 */
/* Description:  Get the orig rel num									 */
/*																		 */
/* Returns: 															 */
/*	 OK 		 If successful											 */
/*	 ERROR		 otherwise. 											 */
/*																		 */
/* Parameters:															 */
/*	DIAGNOSTICS_MGR*  OUT	Diagnostics Manager structure				 */
/*************************************************************************/
STATUS
	ENGAPIDiagnosticsGetOriginalReleaseNumber (_out_ ULONG* releaseNum);

/*************************************************************************/
/* Function:	 ENGAPIDiagnosticsGetAMSVersion				             */
/*																		 */
/* Description:  Get the AMS Version Number								 */
/*																		 */
/* Returns: 															 */
/*	 OK 		 If successful											 */
/*	 ERROR		 otherwise. 											 */
/*																		 */
/* Parameters:															 */
/*	 UBYTE*  OUT	AMS version				                             */
/*************************************************************************/
#ifdef FEATURE_AMS
STATUS
    ENGAPIDiagnosticsGetAMSVersion (_out_ UBYTE* amsVersion);

/*************************************************************************/
/* Function:	 ENGAPIDiagnosticsGetAMSInfo				             */
/*																		 */
/* Description:  Get the AMS information such as enabled status,         */
/*               last forwarded time and last forwarded status.          */
/*																		 */
/* Returns: 															 */
/*	 OK 		 If successful											 */
/*	 ERROR		 otherwise. 											 */
/*																		 */
/* Parameters:															 */
/*	 AMS_DIAGNOSTICS_INFO*  OUT	AMS information                          */
/*************************************************************************/
STATUS
    ENGAPIDiagnosticsGetAMSInfo (_out_ AMS_DIAGNOSTICS_INFO *ams_info);
#endif /* FEATURE_AMS */

/*************************************************************************/
/* Function:	 ENGAPIDiagnosticsGetNwDevInfo				             */
/*																		 */
/* Description:  Get the network device information                      */
/*																		 */
/* Returns: 															 */
/*	 OK 		 If successful											 */
/*	 ERROR		 otherwise. 											 */
/*																		 */
/* Parameters:															 */
/*	 NETWORK_DEVICE_INFO*  OUT	network device information               */
/*************************************************************************/
STATUS
    ENGAPIDiagnosticsGetNwDevInfo(_out_ NETWORK_DEVICE_INFO *nw_dev_info);

/*************************************************************************/
/* Function:	 ENGAPIDiagnosticsGetBouquetName						 */
/*																		 */
/* Description:  Get Bouquet Name										 */
/*																		 */
/* Returns: 															 */
/*	 OK 		 If successful											 */
/*	 ERROR		 otherwise. 											 */
/*																		 */
/* Parameters:															 */
/*	UBYTE*	OUT   Bouquet_Name											 */
/*************************************************************************/
STATUS
	ENGAPIDiagnosticsGetBouquetName(_in_ USHORT bouquet_id,
		_out_ UBYTE* Bouquet_Name,_in_ UBYTE max_size);

/*************************************************************************/
/* Function:	 ENGAPIDiagnosticsGetCaStbId							 */
/*																		 */
/* Description:  Gets the CA_STB_ID (Descriptor 0x53) from CASM.		 */
/*																		 */
/* Returns: 															 */
/*	OK 		 If successful												 */
/*	ERROR	 otherwise. 												 */
/*																		 */
/* Parameters:															 */
/*	UBYTE*	OUT   caStbId												 */
/*  ULONG*	OUT   num_valid_bytes										 */
/*************************************************************************/
STATUS
	ENGAPIDiagnosticsGetCaStbId(_out_ UBYTE* caStbId,  _out_ ULONG* num_valid_bytes);

/*************************************************************************/
/* Function:     ENGAPIDiagnosticsGetCaChipId                            */
/*                                                                       */
/* Description:  Gets the CA_CHIP_ID from CASM.                          */
/*                                                                       */
/* Returns:                                                              */
/*  OK       If successful                                               */
/*  ERROR    otherwise.                                                  */
/*                                                                       */
/* Parameters:                                                           */
/*  UBYTE*  OUT   caChipId                                               */
/*  ULONG*  OUT   number_of_valid_bytes                                  */
/*************************************************************************/

STATUS
    ENGAPIDiagnosticsGetCaChipId(_out_ UBYTE* caChipID,_out_ ULONG* number_of_valid_bytes);

/*************************************************************************/
/* Function:     ENGAPIDiagnosticsVGVGetCallbackInfo                     */
/*                                                                       */
/* Description:  Get VGV Callback Diagnostics                            */
/*                                                                       */
/* Returns:                                                              */
/*   OK          If successful                                           */
/*   ERROR       otherwise.                                              */
/*                                                                       */
/* Parameters:                                                           */
/*  BYTE   _in_out_  vgv_info_str_len                                    */
/*  ULONG  _out_     vgv_callback_info                                   */
/*************************************************************************/
STATUS
    ENGAPIDiagnosticsVGVGetCallbackInfo(_in_out_ ULONG *vgv_info_str_len,_out_ UBYTE* vgv_callback_info);


/*************************************************************************/
/* Function:     ENGAPIDiagnosticsGetCallbackInfo                        */
/*                                                                       */
/* Description:  Get Callback Diagnostics                                */
/*                                                                       */
/* Returns:                                                              */
/*   OK          If successful                                           */
/*   ERROR       otherwise.                                              */
/*                                                                       */
/* Parameters:                                                           */
/*  BYTE IN    callback_info_type                                        */
/*************************************************************************/
STATUS
    ENGAPIDiagnosticsGetCallbackInfo(
        _in_ CALLBACK_INFO callback_info_type, _out_ ULONG* callback_info);


/*************************************************************************/
/* Function:     ENGAPIDiagnosticsGetNumberOfTSinTable                   */
/*                                                                       */
/* Description:  Get SI Diagnostics                                      */
/*                                                                       */
/* Returns:                                                              */
/*   OK          If successful                                           */
/*   ERROR       otherwise.                                              */
/*                                                                       */
/* Parameters:                                                           */
/*  BYTE IN   Number of TS												 */
/*************************************************************************/
STATUS
    ENGAPIDiagnosticsGetNumberOfTSinTable(
        _in_ SUB_TABLE_TYPE table_type, _out_ USHORT* number_of_ts);

/*************************************************************************/
/* Function:     ENGAPIDiagnosticsGetTableVersion                        */
/*                                                                       */
/* Description:  Get sub table version 	                                 */
/*                                                                       */
/* Returns:                                                              */
/*   OK          If successful                                           */
/*   ERROR       otherwise.                                              */
/*                                                                       */
/* Parameters:                                                 			 */
/*  BYTE 	IN	tabletype                                  				 */
/*	LOCATOR IN	evt_loc													 */
/*	UBYTE*	OUT version_number											 */
/*************************************************************************/
STATUS
	ENGAPIDiagnosticsGetTableVersion(
		_in_ SUB_TABLE_TYPE  table_type, _in_ LOCATOR *evt_loc, _out_ UBYTE* version_number);

/*************************************************************************/
/* Function:     ENGAPIDiagnosticsGetModemDiagnosticsInfo            	 */
/*                                                                       */
/* Description:  Get Modem Diagnostics 	                                 */
/*                                                                       */
/* Returns:                                                              */
/*   OK          If successful                                           */
/*   ERROR       otherwise.                                              */
/*                                                                       */
/* Parameters:                                                 			 */
/*  USHORT 	IN	diagnostics info type                                  	 */
/*	MODEM_DIAGNOSTICS_INFO* OUT diag_info								 */
/*************************************************************************/
STATUS
    ENGAPIDiagnosticsGetModemDiagnosticsInfo(_in_ USHORT diag_info_type, _out_ MODEM_DIAGNOSTICS_INFO* diag_info);

/****************************************************************************/
/* Function:     ENGAPIDiagnosticsGetSTBProperty						            	 	*/
/*                                                                       									*/
/* Description:  Get STB Property data according to the property   						*/
/*                                                                       									*/
/* Returns:                                                              								*/
/*   OK          If successful                                           								*/
/*   ERROR       otherwise.                                              							*/
/*                                                                       									*/
/* Parameters:                                                 			 						*/
/*  _in_ UBYTE stb_property - property for which we need data                     	 		*/
/*  _out_ UBYTE *data - buffer to store data								 		*/
/*  _out_ ULONG *length -length of data copied										*/
/*************************************************************************/
STATUS
	ENGAPIDiagnosticsGetSTBProperty(_in_ int stb_property,_out_ UBYTE *data,_out_ ULONG *length);

#if ((defined FEATURE_GIRGIT_1_0) && (defined FEATURE_DU_TARGETING))
/*************************************************************************/
/* Function:     ENGAPIDiagnosticsGetDUDiagnostics                  	 */
/*                                                                       */
/* Description:  Get DU Diagnostics 	                                 */
/*                                                                       */
/* Returns:                                                              */
/*   OK          If successful                                           */
/*   ERROR       otherwise.                                              */
/*                                                                       */
/* Parameters:                                                 			 */
/*	NVRAM_DU_DIAGNOSTICS* OUT nvram_du_diag								 */
/*************************************************************************/
STATUS
    ENGAPIDiagnosticsGetDUDiagnostics(_out_ NVRAM_DU_DIAGNOSTICS *nvram_du_diag);
#endif

#ifdef FEATURE_HDSUPPORT
/*************************************************************************/
/* Function:     ENGAPIDiagnosticsGetEDIDDiagnostics                  	 */
/*                                                                       */
/* Description:  Get EDID Diagnostics 	                                 */
/*                                                                       */
/* Returns:                                                              */
/*   OK          If successful                                           */
/*   ERROR       otherwise.                                              */
/*                                                                       */
/* Parameters:                                                 			 */
/*	DIAGNOSTIC_PARAMETER* OUT diagnostic_parameter								 */
/*************************************************************************/
STATUS
    ENGAPIDiagnosticsGetEDIDDiagnostics(_out_ DIAGNOSTIC_PARAMETER* diagnostic_parameter);
#endif

#if defined(ENABLE_FP_MONITORING) || defined(FEATURE_FP_MONITORING)

/*************************************************************************/
/* Function:     ENGAPIDiagnosticsGetFPMonitorDiagInfo                   */
/*                                                                       */
/* Description:  Get FP monitoring diagnostics information               */
/*                                                                       */
/* Returns:                                                              */
/*   OK          If successful                                           */
/*   ERROR       otherwise.                                              */
/*                                                                       */
/* Parameters:                                                           */
/*   FP_MONITOR_DIAGNOSTICS_INFO* OUT p_diag_info                        */
/*************************************************************************/
STATUS
    ENGAPIDiagnosticsGetFPMonitorDiagInfo(_out_ FP_MONITOR_DIAGNOSTICS_INFO *p_diag_info);
#endif

#ifdef FEATURE_HDMI_CEC_SUPPORT
/*************************************************************************/
/* Function:     ENGAPIGetHDMICECDiagInfo                                */
/*                                                                       */
/* Description:  Get HDMI CEC diagnostics                                */
/*                                                                       */
/* Returns:                                                              */
/*   OK          If successful                                           */
/*   ERROR       otherwise.                                              */
/*                                                                       */
/* Parameters:                                                           */
/*   HDMI_CEC_DIAGS* OUT p_diag_info                                     */
/*************************************************************************/
STATUS
    ENGAPIGetHDMICECDiagInfo(_out_ HDMI_CEC_DIAGS *p_diag_info);
#endif /* FEATURE_HDMI_CEC_SUPPORT */

/*************************************************************************/
/* Function:     ENGAPIDiagnosticsGetABRStreamingDiagnostics             */
/*                                                                       */
/* Description:  Get ABR Streaming Diagnostics                           */
/*                                                                       */
/* Returns:                                                              */
/*   OK          If successful                                           */
/*   ERROR       otherwise.                                              */
/*                                                                       */
/* Parameters:                                                           */
/*  CORE_ABR_DIAGNOSTIC_INFO* OUT abr_diagnostics                                          */
/*************************************************************************/
STATUS ENGAPIDiagnosticsGetABRStreamingDiagnostics(_out_ CORE_ABR_DIAGNOSTIC_INFO *abr_diagnostics);

#ifdef FEATURE_DRM_SUPPORT
/******************************************************************************
 *  Function    :   ENGAPIDiagnosticsGetDRMDiagnostics
 *
 *  Description : Get DRM ( Digital Rights Management ) Diagnostics.
 *
 *  Parameters  : _out_ DRM_DIAGNOSTIC_INFO *diagnostics
 *
 *  Returns     : STATUS- OK if successful, ERROR otherwise
 ****************************************************************************/
STATUS ENGAPIDiagnosticsGetDRMDiagnostics( _out_ CADRM_DIAGNOSTIC_PARAMETER* diagnostic) ;
#endif

#ifdef FEATURE_DEBUG_DIAGNOSTICS
/******************************************************************************
 *  Function    :   ENGAPIDiagnosticsGetFeatureDiagnosticInfo
 *
 *  Description : Get Diagnostics info based on feature Id.
 *
 *  Parameters  : _in_out_ UBYTE  *diaginfo_buffer
 *                _in_ ULONG feature_id
 *                _in_ USHORT buffer_size
 *
 *  Returns     : STATUS- OK if successful, ERROR otherwise
 ****************************************************************************/
STATUS ENGAPIDiagnosticsGetFeatureDiagnosticInfo(_in_ ULONG feature_id, _in_out_ UBYTE * diaginfo_buffer, _in_ USHORT buffer_size);
#endif


#ifdef FEATURE_PERSIST_CRITICAL_ERROR

/******************************************************************************
 *  Function    :   ENGAPIDiagnosticsGetCriticalError
 *
 *  Description : Get the list of critical errors persisted.
 *
 *  Parameters  : _out_ critical_error - pointer to array of strings. Memory too be allocated by caller
 *                _out_ USHORT* count - number of critical errors messages.
 *
 *  Returns     : STATUS- OK if successful, ERROR otherwise
 ****************************************************************************/
STATUS ENGAPIDiagnosticsGetCriticalError (_out_ UBYTE*** critical_error, USHORT* count);

/******************************************************************************
 *  Function    :   ENGAPIDiagnosticsGetNumCriticalErrors
 *
 *  Description : Get the number of critical errors stored.
 *
 *  Parameters  : _out_ num - Number of errors.
 *
 *  Returns     : STATUS- OK if successful, ERROR otherwise
 ****************************************************************************/
STATUS ENGAPIDiagnosticsGetNumCriticalErrors(_out_ USHORT* num);

#endif /*FEATURE_PERSIST_CRITICAL_ERROR */

#ifdef FEATURE_MEDIA_GATEWAY

/******************************************************************************
 *  Function    :   ENGAPIDiagnosticsGetMediaGatewayDiagnostics
 *
 *  Description : Get the the mediagateway diagonstics .
 *
 *  Parameters  : _out_ MEDIAGATEWAY_DIAG_INFO *mw_diag_info
 *
 *  Returns     : STATUS- OK if successful, ERROR otherwise
 ****************************************************************************/
STATUS ENGAPIDiagnosticsGetMediaGatewayDiagnostics(_out_ MEDIAGATEWAY_DIAG_INFO *mgw_diag_info);
/******************************************************************************
 *  Function    :   ENGAPIDiagnosticsGetNumConnectedClient
 *
 *  Description : Get the number of client connected.
 *
 *  Parameters  : _out_ MEDIAGATEWAY_DIAG_INFO *mw_diag_info
 *
 *  Returns     : STATUS- OK if successful, ERROR otherwise
 ****************************************************************************/
STATUS ENGAPIDiagnosticsGetNumConnectedClient(_in_ USHORT type,_out_ USHORT *number_connected_client);
/******************************************************************************
 *  Function    :   ENGAPIDiagnosticsGetConnectedClientList
 *
 *  Description : Get the information about connected client and currently connected clients
 *
 *  Parameters  : _out_ MEDIAGATEWAY_DIAG_INFO *mw_diag_info
 *
 *  Returns     : STATUS- OK if successful, ERROR otherwise
 ****************************************************************************/
STATUS ENGAPIDiagnosticsGetConnectedClientList(_in_ USHORT type,_in_out_  USHORT *number_connected_client,_out_ REMOTE_CLIENT_INFO *gw_remote_client_info);

/******************************************************************************
 *  Function    :   ENGAPIDiagnosticsGetMGWClientLocator
 *
 *  Description : Get the Locator information about connected client
 *
 *  Parameters  : _out_ LOCATOR *locat
 *
 *  Returns     : STATUS- OK if successful, ERROR otherwise
 ****************************************************************************/
STATUS ENGAPIDiagnosticsGetMGWClientLocator(_in_ UBYTE *dev_name,_out_ LOCATOR *locat);
#endif /*FEATURE_MEDIA_GATEWAY*/

#ifdef FEATURE_SWM_SUPPORT
/******************************************************************************
 *  Function    :   ENGAPIDiagnosticsGetSwmDiagnostics
 *
 *  Description : Get the SWM diag info
 *
 *  Parameters  : _out_ swm_info
 *
 *  Returns     : STATUS- OK if successful, ERROR otherwise
 ****************************************************************************/
STATUS ENGAPIDiagnosticsGetSwmDiagnostics(_out_ DIAGNOSTICS_SWM *swm_info);

/******************************************************************************
 *  Function    :   ENGAPIDiagnosticsGetTunerStateInfo
 *
 *  Description :   Get the tuner state info
 *
 *  Parameters  : _out_ tuner_state_info
 *                _in_ tuner_id
 *
 *  Returns     : STATUS - OK if successful, ERROR otherwise
 ****************************************************************************/
STATUS ENGAPIDiagnosticsGetSWMTunerInfo(_in_ DEVICE_NO tuner_id,
    _out_ SWM_TUNER_STATE_INFO *tuner_state_info);
#endif /* FEATURE_SWM_SUPPORT */

#ifdef FEATURE_NETFLIX_APP
/******************************************************************************
 *  Function    : ENGAPIDiagnosticsGetNetflixDiagnostics
 *
 *  Description : Get the Netflix App Diagnostics info
 *
 *  Parameters  : _out_ netflix_info
 *
 *  Returns     : STATUS - OK if successful, ERROR otherwise
 ****************************************************************************/
STATUS ENGAPIDiagnosticsGetNetflixDiagnostics(_out_ DIAGNOSTICS_NETFLIX *netflix_info);
#endif /* FEATURE_NETFLIX_APP */

/******************************************************************************
 *  Function    :   ENGAPIDiagnosticsRequestCMDCServerStatus
 *
 *  Description :   Requests CMDC server for health status.
 *
 *  Parameters  : _in_ handler : CMDC Server Status Callback handler
 *                      _out_ req_handle: Request handle
 *
 *  Returns     : STATUS - OK if successful, ERROR otherwise
 ****************************************************************************/
STATUS ENGAPIDiagnosticsRequestCMDCServerStatus(_in_ CMDCServerStatusCallback handler, _out_ ULONG *req_handle);

/******************************************************************************
 *  Function    :   ENGAPIDiagnosticsCancelCMDCServerStatusRequest
 *
 *  Description :  Function to cancel the CMDC Server Status Request
 *
 *  Parameters  : _in_ req_handle: Request handle
 *
 *  Returns     : STATUS - OK if successful, ERROR otherwise
 ****************************************************************************/
STATUS ENGAPIDiagnosticsCancelCMDCServerStatusRequest(_in_ ULONG req_handle);

#ifdef FEATURE_PRE_INTEGRATED_OTT_APPS
/******************************************************************************
 *  Function    : ENGAPIDiagnosticsGetPreIntOTTAppCount
 *
 *  Description : Get the Pre-Integrated OTT Application Count
 *
 *  Parameters  : [OUT] p_ottapps_count: Indicates Pre-Integrated OTT App Count
 *
 *  Returns     : STATUS - OK if successful, ERROR otherwise
 *****************************************************************************/
STATUS ENGAPIDiagnosticsGetPreIntOTTAppCount(_out_ UBYTE* p_ottapps_count);

/******************************************************************************
 *  Function    : ENGAPIDiagnosticsGetPreIntOTTAppInfo
 *
 *  Description : Get the Pre-Integrated OTT Application Diagnostics info
 *
 *  Parameters  : [IN]  ottapp_index: Indicates Index of Pre-Integrated OTT App
 *              : [OUT] p_ottapp_diag_info: Indicates Pre-Integrated OTT App Diagnostics Info
 *
 *  Returns     : STATUS - OK if successful, ERROR otherwise
 *****************************************************************************/
STATUS ENGAPIDiagnosticsGetPreIntOTTAppInfo(_in_ UBYTE ottapp_index,
                                            _out_ PREINTOTTAPPS_DIAG_INFO* p_ottapp_diag_info);

/******************************************************************************
 *  Function    : ENGAPIDiagnosticsSetPreIntOTTAppCount
 *
 *  Description : Set the Pre-Integrated OTT Application Count
 *
 *  Parameters  : [IN] ottapps_count: Indicates Pre-Integrated OTT App Count
 *
 *  Returns     : STATUS - OK if successful, ERROR otherwise
 *****************************************************************************/
STATUS ENGAPIDiagnosticsSetPreIntOTTAppCount(_in_ UBYTE ottapps_count);

/******************************************************************************
 *  Function    : ENGAPIDiagnosticsSetPreIntOTTAppInfo
 *
 *  Description : Set Pre-Integrated OTT Application Diagnostics info
 *
 *  Parameters  : [IN] ottapp_index: Indicates Index of Pre-Integrated OTT App
 *              : [IN] p_ottapp_diag_info: Indicates Pointer to Pre-Integrated OTT App Diagnostics Info
 *
 *  Returns     : STATUS - OK if successful, ERROR otherwise
 *****************************************************************************/
STATUS ENGAPIDiagnosticsSetPreIntOTTAppInfo(_in_ UBYTE ottapp_index,
                                            _in_ const PREINTOTTAPPS_DIAG_INFO *const p_ottapp_diag_info);

/*************************************************************************/
/* Function:	 ENGAPIDiagnosticsCheckOTTBundleCompatibility       */
/*                                                                   */
/* Description:  Check the OTT Bundled App is allowed to lauch      */
/* */
/* Returns:                                     */
/*	 OK 		 If successful          */
/*	 ERROR		 otherwise.             */
/* */
/*************************************************************************/
STATUS ENGAPIDiagnosticsCheckOTTBundleCompatibility(_out_ BOOLEAN *ottapplaunch_status);

/******************************************************************************
 *  Function    : ENGAPIDiagnosticsGetPreIntOTTAppProvStatus
 *
 *  Description : Provides provision status for given OTT App.
 *
 *  Parameters  : ottapp_index, ottapp_prov_info.
 *
 *  Returns     : STATUS - OK if successful, ERROR otherwise
  *****************************************************************************/
STATUS ENGAPIDiagnosticsGetPreIntOTTAppProvStatus(_in_ UBYTE* ottapp_name,
                                            _out_ UBYTE* ottapp_provision_info);
#endif /* FEATURE_PRE_INTEGRATED_OTT_APPS */

/*****************************************************************************
*
* Function Name :   DIAGNOSTICS_Handler
* Description   :   Handles EPGE Self-posted notifications in Diagnostics module.
*
* Parameters    :   ULONG event - Notification event to be handled
*                          void *payload - pointer for selfposted event payload structure
*
* Returns       :   void
*
*****************************************************************************/
void DIAGNOSTICS_Handler(_in_ ULONG event, _in_ void *payload);

/*****************************************************************************
*
* Function Name :   ENGAPICreateAutoHwTestFileAndReboot
* Description   :   This API creates a file, writes a string into it and reboots the box.
*                   The file path, string to be written in the file, mode in which file has to be opened
*                   and delay before rebooting the box, will be picked up from client.h for the project.
*                   (For SkyMexico, when this API is called by UI, a file by name AUTO_HW_TEST.bin
*                   is created/opened in write mode and "01" is written to the file and box is rebooted.
*                   On bootup AUTO_HW_TEST driver application launches by reading the file AUTO_HW_TEST.bin)
*
* Parameters    :   None
*
*
* Returns       :   void
*
*****************************************************************************/
void ENGAPICreateAutoHwTestFileAndReboot(void);

/******************************************************************************
**
* Function    :   ENGAPISystemGetConnectivityState
*
* Description :   Get connectivity state from NWM
*
* Parameters  :   _out_ int * connectivity_state
*
* Returns     :   OK on success, Other STATUS value if an error occurred
*******************************************************************************
*/
/* Note         :   This function you should use only initial bootup to get connectivity state.*/
STATUS ENGAPISystemGetConnectivityState(_out_ int *connectivity_state);

/*****************************************************************************
*
* Function Name :   DIAGNOSTICS_GetVersionFromString
* Description   :   Extracts Version from the given string
*
* Parameters    :   _in_ UBYTE version_string - Full Version String of a particular Diagnostics
                    _out_ Version Data
*
* Returns       :   STATUS - OK if successful, ERROR otherwise
*
*****************************************************************************/
STATUS DIAGNOSTICS_GetVersionFromString(_in_ const UBYTE * version_string,_out_ DIAGNOSTICS_VERSION * version);

/*****************************************************************************
*
* Function Name :   DIAGNOSTICS_GetSprintReleaseFromString
* Description   :   Extracts sprint release version from the given string
*
* Parameters    :   _in_ UBYTE version_string - Full Version String of a particular Diagnostics
                    _out_ Version Data
*
* Returns       :   STATUS - OK if successful, ERROR otherwise
*
*****************************************************************************/
STATUS DIAGNOSTICS_GetSprintReleaseFromString(_in_ const UBYTE* version_string, _out_ UBYTE* version);

/******************************************************************************
 *  Function    :   ENGAPIDiagnosticsGetMhsiDiagnosticInfo
 *
 *  Description : Get MHSI Diagnostics info.
 *
 *  Parameters  : _out_ UBYTE *diaginfo_buffer
 *                _in_ USHORT buffer_size
 *
 *  Returns     : STATUS- OK if successful, ERROR otherwise
 ****************************************************************************/
STATUS ENGAPIDiagnosticsGetMhsiDiagnosticInfo(_out_ UBYTE   *diaginfo_buffer,
                                              _in_ USHORT   buffer_size);

#endif /* _DIAGNOSTICS_H_ */
