/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  XtvLite Driver Interface should be implemented by STB manufacturer
  to provide possibility to check STB compatibility with XTV system of NDS.
  It is simple, but provides basic XTV functionality as follows:

    XL_STATUS XL_Init();

	Record Control
	---------------------------
	XL_STATUS XL_RecordOpen();
	XL_STATUS XL_RecordClose();
	XL_STATUS XL_RecordStart();
	XL_STATUS XL_RecordStop();

	Playback Control
	--------------------------- 
	XL_STATUS XL_PlayOpen();
	XL_STATUS XL_PlayClose();
	XL_STATUS XL_PlayStart();
	XL_STATUS XL_PlayStop();
	XL_STATUS XL_PlaySetPosition();
	XL_STATUS XL_PlayGetPosition();
	XL_STATUS XL_PlaySetSpeed();

	Live Control
	---------------------------
	XL_STATUS XL_LiveOpen();
	XL_STATUS XL_LiveClose();
	XL_STATUS XL_LiveStart();
	XL_STATUS XL_LiveStop();

   Harmonier Utility Functions
   ----------------------------
   XL_STATUS HARMONIZER_ GetXConStreamConfig();
   XL_STATUS HARMONIZER_GetXConConfig();

  Created by Shlomi Rosenberg Jul 2003
  ===========================================================================
  VSS file:    $Workfile: xtvlite.h $    $Revision: 2 $
  VSS last change:    $Author: Obental $    $Date: 7/21/05 12:42p $    $Modtime: 7/21/05 12:42p $

\*****************************************************************************/
#ifndef _XTVLITE_H_
#define _XTVLITE_H_
#include "shim_ip.h"
#include "ms.h"
#ifdef __cplusplus
extern "C"{
#endif /* __cplusplus */
#define MODULE_VER  "2.0.6.4"
#ifdef DSS_PLATFORM
#define MODULE_NAME "DSS Xtvlite"
#else
#define MODULE_NAME "DVB Xtvlite"
#endif

/*****************************************************************************\
  \Definitions
\*****************************************************************************/
#ifdef XTVSER_FEATURE_XADS
#define PLAYBACK_XCON_OFFSET 1024
#define RB_REC_XCON 100
#define TARGET_MAX_FILE_NAME 32
#endif
#define HARM_TEST_CHAIN_PMT_STRING "harm test_chain pmt: "
// Multicast definitions ///////////////////
typedef enum
		{
			ADD,
			REMOVE,
			REMOVE_ALL
		} ACTION_TYPE;
		
		typedef enum
		{
			IP_VERSION_4 = 0x0,
			IP_VERSION_6 = 0x1
		}IP_VERSION;
		
		typedef enum
		{
			IP_FILTER_MASK_SRC      = 0x0,
			IP_FILTER_MASK_DST      = 0x1,
			IP_FILTER_MASK_SRC_DST  = 0x2
		}IP_FILTER_MASK;

		typedef struct
		{
			IP_FILTER_MASK mask;
			UBYTE src_ip_addr [4];    /* array of list elements */
			UBYTE dst_ip_addr [4];    /* array of list elements */
			USHORT src_port_num;    
			USHORT dst_port_num;
		}IPV4_ADDRESS_FILTER;

		#define MAX_IP_ADDRESSES_NUM    16
		
		typedef struct
		{
			IP_VERSION version;
			ULONG list_num;     // number of list element 
			union
			{
				IPV4_ADDRESS_FILTER ipv4_list[MAX_IP_ADDRESSES_NUM];
			}ip_address;
		}IP_ADDRESS_FILTER_LIST;

/* return statuses */
typedef enum xl_status
{
	XL_OK = 0,
	XL_ERROR
} XL_STATUS;

/* Number of ES */
#define XL_MAX_PIDS		32

/* pid type definitions */
typedef enum xl_pid_type
{
	XL_PID_TYPE_VIDEO,
	XL_PID_TYPE_AUDIO,
	XL_PID_TYPE_PCR,
	XL_PID_TYPE_DATA
} XL_PID_TYPE;

/* pid definitions */
typedef struct xl_pid
{
	XUSHORT		pidType;
	XUSHORT		pid;
	XUSHORT		ecmPid;
} XL_PID;

/* Seek modes */
#ifdef OLD_XTVLITE
typedef enum _xl_seek_mode
{
	XL_SEEK_ABSOLUTE,
	XL_SEEK_FORWARD,
	XL_SEEK_BACKWARD
} XL_SEEK_MODE;
#else
typedef enum _xl_seek_mode
{
	XL_SEEK_START,
	XL_SEEK_CURRENT,
	XL_SEEK_END
} XL_SEEK_MODE;
#endif
/* speed definitions */
#define	XL_SPEED_PAUSE	0
#define	XL_SPEED_NORMAL 1000

/*-----------------12/26/2004 12:50PM---------------
 * New types for the G4 XTV Harmonizer compatibility
 * --------------------------------------------------*/
/*-----------------12/26/2004 12:50PM---------------
 * Transport information
 * --------------------------------------------------*/
typedef enum _xl_transport_type{
    XL_TRANSPORT_DSS,
    XL_TRANSPORT_ATSC,                  /* Subtype of DVB for terrestrial */
    XL_TRANSPORT_MPEG2,                 /* Subtype of DVB for satellite */
    XL_TRANSPORT_LAST
} XL_TRANSPORT_TYPE;

/*
 * Encoding information
 */
typedef enum _xl_encoding_type{
    XL_ENCODING_MPEG2_SD,               /* Standard definition under MPEG2 */
    XL_ENCODING_MPEG2_HD,               /* High definition under MPEG2 */
    XL_ENCODING_AVC_SD,                 /* Standard definition under AVC */
    XL_ENCODING_AVC_HD,                 /* High definition under AVC */
    XL_ENCODING_LAST
} XL_ENCODING_TYPE;

/*
 * Polarity
 */
typedef enum _xl_polarity{
    XL_POLARITY_VERTICAL,
    XL_POLARITY_HORIZONTAL,
    XL_POLARITY_LHCP,                            /* Left hand circular polarization */
    XL_POLARITY_RHCP,                             /* Right hand circular polarization */
    XL_POLARITY_NONE
} XL_POLARITY;

/*
 * FEC rates
 */
typedef enum _xl_fec{
    XL_FEC_1_2,
    XL_FEC_2_3,
    XL_FEC_3_4,
    XL_FEC_5_6,
    XL_FEC_7_8,
    XL_FEC_6_7,
    XL_FEC_NONE = 256
} XL_FEC_RATES;

/* audio pid type definitions */
typedef enum xl_audio_type
{
	XL_AUDIO_MPEG1_2,
	XL_AUDIO_MPEG2,
	XL_AUDIO_MPEG4_AAC,
	XL_AUDIO_AC3_DD,
	XL_AUDIO_AC3_DD_PLUS,
	XL_AUDIO_LAST
} XL_AUDIO_TYPE;
/*
 * Tuning configurations
 */

typedef struct _xl_tuning_config{
    XULONG frequency;                   /* Frequency to tune to */
    XL_POLARITY polarity;               /* Polarity to use */
    XL_FEC_RATES FEC;                   /* FEC rate */
	XULONG symbol_rate;                 /* Symbol Rate */
} XL_TUNING_CONFIG;

/*
 * Stream configuration
 */

typedef struct _xl_stream_config{
    XL_ENCODING_TYPE coding;            /* Stream coding */
    XL_TRANSPORT_TYPE transport;        /* Stream transport */
    XL_TUNING_CONFIG tuningConfig;      /* Tuning settings' data */
    XL_AUDIO_TYPE audioType;              /* audio type data */
} XL_STREAM_CONFIG;

/*
 * Device number
 */

typedef XULONG XL_DEVICE_NO;

/*
 * Device types
 */

typedef enum _xl_dev_type{
    XL_DEVICE_UNSPECIFIED,
    XL_DEVICE_DEMUX,
    XL_DEVICE_TUNER,
    XL_DEVICE_FILE,
    XL_DEVICE_PDT_FILE,
    XL_DEVICE_DECODER,
    XL_DEVICE_MEMORYFRONTEND,
	XL_DEVICE_DTT_TUNER
} XL_DEV_TYPE;


/*
 * XConnection device configuration
 */

typedef struct _xl_xcon_device_config{
    XL_DEVICE_NO demux;           /* demux number */
    XL_DEV_TYPE prodType;              /* producer device type */
    XL_DEVICE_NO prodDevice;            /* producer device number */
    XL_DEV_TYPE consType;               /* consumer device type */
    XL_DEVICE_NO consDevice;            /* consumer device number */
} XL_XCON_DEVICE_CONFIG;

/////////////////////////////////
//DTT Definitions:
////////////////////////////////////////////////////////////

/*  This is newly added in the osw_pnp.h file 
	to identify the type of the USB device notified 
	via CORENotifyPnPDeviceInfo in OSW_USB_DEV_INFO 
	when plugged/unplugged
*/


typedef enum
{
  OSW_USB_DEV_TYPE_MSD = 0x1,
  OSW_USB_DEV_TYPE_NW = 0x2,	
  OSW_USB_DEV_TYPE_TUNER = 0x4	
}OSW_USB_DEV_TYPE;

/*  This is newly added in the osw_pnp.h file 
	to identify the type of the USB front end device. 
	This is also notified via CORENotifyPnPDeviceInfo in OSW_USB_DEV_INFO 
	when plugged/unplugged
*/

typedef enum
{
    OSW_USB_INVALID_FE=0x00, // this invalid frontend  
    OSW_USB_SATELLITE_FE =0x01, // Satellite Frontend 
    OSW_USB_CABLE_FE=0x02, // Cable Frontend 
    OSW_USB_TERRESTRIAL_FE=0x04 // Terrestrial Frontend 
}OSW_USB_FRONTEND_TYPE;

typedef struct tagUSBTunerDevInfo
{
     OSW_USB_FRONTEND_TYPE usb_fe_type;
    UBYTE  usb_fe_dev_no; 
    ULONG min_freq;
    ULONG max_freq;
}OSW_TUNER_DEV_INFO;

typedef enum
{
  OSW_USB_BUS_SPEED_LOW=0,
  OSW_USB_BUS_SPEED_FULL,
  OSW_USB_BUS_SPEED_HIGH
} OSW_USB_BUS_SPEED;

typedef struct // copy from MHC_BUILD\MHC_BuildTree\components\HDI_CDI_SHIM_2_0\code\common\inc\osw_pnp.h
{
  ULONG    sectorCount_high;
  ULONG    sectorCount_low;
  ULONG    sectorSize;
  ULONG    powerState;
} OSW_STORAGE_DEV_INFO;

typedef struct 
{
  ULONG vendor_id;
  ULONG product_id;
  ULONG device_class;
  ULONG sub_class;
  ULONG protocol;
  UBYTE *vendor_name;
  ULONG vendor_name_length;
  UBYTE *serial_number;
  ULONG serial_number_length;
  UBYTE *device_name;
  ULONG device_name_length;
  OSW_USB_DEV_TYPE  usb_devtype;  //For vendor specific devices device class will  be invalid so new param is introduced
  BOOLEAN bIsSupported;
  OSW_USB_BUS_SPEED	busSpeed;
  union
  {
    OSW_STORAGE_DEV_INFO storage;
   // OSW_NETWORK_DEV_INFO network_info; 
    OSW_TUNER_DEV_INFO   tuner_info;
  }dev;   // Type of the device can be identified using device_class and sub_class 
} OSW_USB_DEV_INFO;

typedef enum
{
  OSW_OK=0,
  OSW_NOT_OK
} OSW_STATUS;

typedef enum
{
  OSW_PNP_DEV_PLUGGED,
  OSW_PNP_DEV_UNPLUGGED
} OSW_PNP_DEV_EVENT;

#define MODEL_NUMBER_LENGTH 41				/* Length of the model number of esata device */
#define SERIAL_NUMBER_LENGTH 21				/* Length of the serial number of esata device */
#define FIRMWARE_REVISION_NUMBER_LENGTH 9	/* Length of the firmware revision number of esata device */

 typedef struct 
{
  UBYTE model_number[MODEL_NUMBER_LENGTH];   /*	will be null terminated string  */
  UBYTE firmware_revision_number[FIRMWARE_REVISION_NUMBER_LENGTH]; /*will be null terminated string.*/
  UBYTE serial_number[SERIAL_NUMBER_LENGTH]; /*	will be null terminated string */
  UBYTE *device_name; /* run time device name */
  ULONG device_name_length;	/* length of the device name */
  ULONG features; 	/*	If removable device like eSATA, then DEVICE_IS_REMOVABLE would be set */
  union
  {
    OSW_STORAGE_DEV_INFO storage;	/* Structure to store the storage information of esata device */
  }dev;   
} OSW_SATA_DEV_INFO;

typedef enum 
{
  OSW_BUS_TYPE_USB=0,
  OSW_BUS_TYPE_SATA
} OSW_BUS_TYPE;

typedef struct 
{
  OSW_BUS_TYPE bus_type;
  union
  {
    OSW_USB_DEV_INFO usb;
    OSW_SATA_DEV_INFO sata_info; /*structure to store esata device info*/
  }bus;
} OSW_PNP_DEV_INFO;
////////////////////////////////////////////////////////////







/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

/*===========================================================================*/
XL_STATUS XL_Init( void );
/*!<
	\Description:
        Initialize the Xtvlite layer.

  	\Parameters:
        None.

	\Returns:
 		XL_OK if ok, other if error
\*===========================================================================*/

/***************************************************\
 *    R E C O R D    C O N T R O L
\***************************************************/
/*===========================================================================*/
XL_STATUS XL_RecordOpen(	XCONNECTION 	xCon,
							XULONG			tuner,
							XUCHAR			*fileName,
							XULONG			*fileTag,
			 		   		XULONG			demux,
							XUSHORT			numPids,
                        	XL_PID			*xlPidList,
							XBOOL			isAppend
); /*!<
	\Description:
  		Open and configure a recording.

  	\Parameters:
		xCon	 	: xConnection to configure the PIDs on.
		tuner		: Tuner device to use.
		fileName	: File to record.
		fileTag 	: Identifier of file opened.
		demux		: demux device to configure the PIDs on.
		numPids		: number of PIDs in the xlPidList.
		*xlPidList	: list of basic es PIDs to configure.
		isAppend	: open the record for append or not.

	\Returns:
 		XL_OK if ok, other if error
\*===========================================================================*/

/*===========================================================================*/
XL_STATUS XL_RecordClose(XCONNECTION xCon);
/*!<
	\Description:
  		Close a recording session on the specified xConnection.
		Called after recording was stopped to free all recording resources.

  	\Parameters:
		xCon : xConnection associated with the recording session to close.

	\Returns:
 		XL_OK if ok, other if error
\*===========================================================================*/

/*===========================================================================*/
XL_STATUS XL_RecordStart(XCONNECTION xCon);
/*!<
	\Description:
  		Starts a recording on the specified xConnection.
		It assumes this recording was already configured.

  	\Parameters:
		xCon : xConnection to start the record on.

	\Returns:
 		XL_OK if ok, other if error
\*===========================================================================*/

/*===========================================================================*/
XL_STATUS XL_RecordStop(XCONNECTION xCon);
/*!<
	\Description:
  		Stops a recording on the specified xConnection.

  	\Parameters:
		xCon : xConnection to start the record on.

	\Returns:
 		XL_OK if ok, other if error
\*===========================================================================*/


/***************************************************\
 *    P L A Y B A C K    C O N T R O L
\***************************************************/
/*===========================================================================*/
XL_STATUS XL_PlayOpen(	XCONNECTION		xCon,
				 		XUCHAR			*fileName,
				 		XULONG			*fileTag,
				 		XULONG			decoder,
			 	   		XULONG			demux,
						XUSHORT			numPids,
                       	XL_PID			*xlPidList
); /*!<
	\Description:
  		Open and configure a playback.

  	\Parameters:
		xCon		: xConnection to configure the PIDs on.
		fileName	: File to record.
		fileTag 	: Identifier of file opened.
		decoder		: decoder device to use.
		demux		: demux device to configure the PIDs on.
		numPids		: number of PIDs in the xlPidList.
		*xlPidList	: list of basic es PIDs to configure.

	\Returns:
 		XL_OK if ok, other if error
\*===========================================================================*/

/*===========================================================================*/
XL_STATUS XL_PlayClose(XCONNECTION xCon);
/*!<
	\Description:
  		Close a playback session on the specified xConnection.
		Called after playback was stopped to free all recording resources.

  	\Parameters:
		xCon : xConnection associated with the playback session to close.

	\Returns:
 		XL_OK if ok, other if error
\*===========================================================================*/

/*===========================================================================*/
XL_STATUS XL_PlayStart(XCONNECTION xCon);
/*!<
	\Description:
  		Starts a playback on the specified xConnection.
		It assumes this playback was already configured.

  	\Parameters:
		xCon : xConnection to start the playback on.

	\Returns:
 		XL_OK if ok, other if error
\*===========================================================================*/

/*===========================================================================*/
XL_STATUS XL_PlayStop(XCONNECTION xCon);
/*!<
	\Description:
  		Stops a playback on the specified xConnection.

  	\Parameters:
		xCon : xConnection to start the playback on.

	\Returns:
 		XL_OK if ok, other if error
\*===========================================================================*/
/*===========================================================================*/
//XL_STATUS     XL_SetPosition_OTT(XCONNECTION    xCon, XLONG position, XBOOL bstartDecoders);
XL_STATUS     XL_SetPosition_OTT(XCONNECTION    xCon, OFFSET_TYPE offset_type, XLONG          position);
/*===========================================================================*/
/*===========================================================================*/

XL_STATUS XL_PlayGetPosition(	XCONNECTION    xCon,
                                XULONG         *position
);

 /*!<
	\Description:
  		Get the current position in the active playback associated with an xConnection.

  	\Parameters:
		xCon 	 (in)	: xConnection associated with a playback.
		position (out)	: position in miliseconds to set position to.
		
	\Returns:
 		XL_OK if ok, other if error
\*===========================================================================*/

/*===========================================================================*/
XL_STATUS XL_PlaySetPosition(	XCONNECTION 	xCon,
#ifdef OLD_XTVLITE
                  				XULONG 			position,
#else
                                XLONG          position,
#endif
                  				XL_SEEK_MODE 	seekMode
); /*!<
	\Description:
  		Set position in the active playback associated with an xConnection.

  	\Parameters:
		xCon 		: xConnection associated with a playback.
		position	: position in miliseconds to set position to.
		seekMode	: see XL_SEEK_MODE.

	\Returns:
 		XL_OK if ok, other if error
\*===========================================================================*/

/*===========================================================================*/
XL_STATUS XL_PlaySetSpeed(	XCONNECTION 	xCon,
#ifdef OLD_XTVLITE
                 		    XULONG	 		speed,
                      		XL_SEEK_MODE 	direction
#else
                            XLONG           speed
#endif
); /*!<
	\Description:
  		Set speed of an active playback associated with an xConnection.

  	\Parameters:
		xCon		: xConnection associated with a playback.
		speed		: speed to set to (Normal == 1000).
		seekMode	: see XL_SEEK_MODE.

	\Returns:
 		XL_OK if ok, other if error
\*===========================================================================*/

/***************************************************\
 *    L I V E    C O N T R O L
\***************************************************/
/*===========================================================================*/
XL_STATUS XL_LiveOpen(	XCONNECTION 			xCon,
				 		XULONG					tuner,
				 		XULONG					decoder,
			 	   		XULONG					demux,
						XUSHORT			numPids,
                       	XL_PID			*xlPidList
); /*!<
	\Description:
  		Open and configure a live viewing.

  	\Parameters:
		xCon		: xConnection to configure the PIDs on.
		tuner		: tuner device to use.
		decoder		: decoder device to use.
		demux		: demux device to configure the PIDs on.
		numPids		: number of PIDs in the xlPidList.
		*xlPidList	: list of basic es PIDs to configure.

	\Returns:
 		XL_OK if ok, other if error
\*===========================================================================*/

/*===========================================================================*/
XL_STATUS XL_LiveClose(XCONNECTION xCon);
/*!<
	\Description:
  		Close a live viewing session on the specified xConnection.
		Called after live viewing was stopped to free all live viewing resources.

  	\Parameters:
		xCon : xConnection associated with the live viewing session to close.

	\Returns:
 		XL_OK if ok, other if error
\*===========================================================================*/
XL_STATUS XL_LiveClose_DTT(XCONNECTION xCon);

/*===========================================================================*/
XL_STATUS XL_LiveStart(XCONNECTION xCon);
/*!<
	\Description:
  		Starts a live viewing on the specified xConnection.
		It assumes this live viewing was already configured.

  	\Parameters:
		xCon : xConnection to start the live viewing on.

	\Returns:
 		XL_OK if ok, other if error
\*===========================================================================*/

/*===========================================================================*/
XL_STATUS XL_LiveStop(XCONNECTION xCon);
/*!<
	\Description:
  		Stops a live viewing on the specified xConnection.

  	\Parameters:
		xCon : The xconnection on which the live viewing session will be stopped..

	\Returns:
 		XL_OK if ok, other if error
\*===========================================================================*/


XL_STATUS XL_LiveDTTOpen(	XCONNECTION 			xCon,
				 		XULONG					tuner,
				 		XULONG					decoder,
			 	   		XULONG					demux,
						XUSHORT			numPids,
                       	XL_PID			*xlPidList,
						DTTV_MODULATION_PARAMS *DTT_streamConfig
); /*!<
	\Description:
  		Open and configure a live viewing.

  	\Parameters:
		xCon		: xConnection to configure the PIDs on.
		tuner		: tuner device to use.
		decoder		: decoder device to use.
		demux		: demux device to configure the PIDs on.
		numPids		: number of PIDs in the xlPidList.
		*xlPidList	: list of basic es PIDs to configure.

	\Returns:
 		XL_OK if ok, other if error
\*===========================================================================*/

XL_STATUS XL_LiveStart_DTT(XCONNECTION xCon);

XL_STATUS XL_LiveStop_DTT(XCONNECTION xCon);

XL_STATUS XL_RecordOpen_DTT(    XCONNECTION         xCon,
								XULONG              tuner,
								XUCHAR              *fileName,
								XULONG              *fileTag,
								XULONG              demux,
								XUSHORT		numPids,
								XL_PID		*xlPidList,
								XBOOL		isAppend,
								DTTV_MODULATION_PARAMS *DTT_streamConfig				
							);
XL_STATUS XL_RecordClose_DTT(XCONNECTION xCon);
XL_STATUS XL_RecordStop_DTT(XCONNECTION xCon);	
XL_STATUS XL_RecordStart_DTT(XCONNECTION xCon);						
/***************************************************\
 *    S T R E A M    C O N T R O L
\***************************************************/


XL_STATUS XL_StreamStop_OTT(XCONNECTION xCon);
XL_STATUS XL_StreamClose_OTT(XCONNECTION xCon);
XL_STATUS XL_StreamStart_OTT(XCONNECTION xCon);
XL_STATUS XL_StreamOpen_OTT(  XCONNECTION       xCon,
                        XUCHAR                  *url,
                        XULONG                  *fileTag,
                        XULONG                  decoder,
                        XULONG                  demux,
						XUSHORT			numPids,
                       	XL_PID			*xlPidList );

XL_STATUS XL_Play_NETStop(XCONNECTION xCon);
XL_STATUS XL_Play_NETClose(XCONNECTION xCon);
XL_STATUS XL_Play_NETStart(XCONNECTION xCon);
XL_STATUS XL_Play_NETOpen(XCONNECTION   xCon,
                        XUCHAR          *url,
                        XULONG          *fileTag,
                        XULONG          decoder,
                        XULONG          demux,
						XUSHORT			numPids,
                       	XL_PID			*xlPidList,
						XLONG    		position);

XL_STATUS XL_NON_TS_Stop(XCONNECTION xCon);
XL_STATUS XL_NON_TS_Close(XCONNECTION xCon);
XL_STATUS XL_NON_TS_Start(XCONNECTION xCon);
XL_STATUS XL_NON_TS_Open(XCONNECTION   xCon,
                        XUCHAR          *url,
                        XULONG          *fileTag,
                        XULONG          decoder,
                        XULONG          demux,
						XUSHORT			numPids,
                       	XL_PID			*xlPidList,
						XLONG    		position);
XL_STATUS XL_NON_TS_Get_Duration(XCONNECTION xCon);						

XL_STATUS XL_Play_UDPOpen(  XCONNECTION             xCon,
                        XUCHAR                  *url,
                        XULONG                  *fileTag,
                        XULONG                  decoder,
                        XULONG                  demux,
			XUSHORT			numPids,
                       	XL_PID			*xlPidList );
XL_STATUS XL_Play_UDPStart(XCONNECTION xCon);					
XL_STATUS XL_Play_UDPClose(XCONNECTION xCon);
XL_STATUS XL_Play_UDPStop(XCONNECTION xCon);	

XL_STATUS XL_StreamOpen_LIVE_OTT_DRM(XCONNECTION             xCon,
                        XUCHAR                  *url,
			char                    *asset_id,
                        XULONG                  *fileTag,
                        XULONG                  decoder,
                        XULONG                  demux,
			XUSHORT			numPids,
                       	XL_PID			*xlPidList
                        );
XL_STATUS XL_StreamStart_LIVE_OTT_DRM(XCONNECTION xCon);
XL_STATUS XL_StreamStop_LIVE_OTT_DRM(XCONNECTION xCon);
XL_STATUS XL_StreamClose_LIVE_OTT_DRM(XCONNECTION xCon);

XL_STATUS XL_LiveOpen_Using_VG_SESSION(  XCONNECTION     xCon,
                        XULONG          tuner,
                        XULONG          decoder,
                        XULONG          demux,
			XUSHORT			numPids,
                        XL_PID			*xlPidList,
			unsigned short network_id,
			unsigned short service_id,
			unsigned short CAS_ID );
XL_STATUS XL_LiveStart_Using_VG_SESSION(XCONNECTION xCon);
XL_STATUS XL_LiveStop_Using_VG_SESSION(XCONNECTION xCon);						
XL_STATUS XL_LiveClose_Using_VG_SESSION(XCONNECTION xCon);

   /*-----------------12/26/2004 1:42PM----------------
    * Harmonizer Utility Functions - to be used by the vendor
    * --------------------------------------------------*/

/*===========================================================================*/
XL_STATUS HARMONIZER_GetXConStreamConfig(XCONNECTION xconnection, XL_STREAM_CONFIG *xstreamConfig);
/*!<
   \Description:
        This function returns all the transport settings associated with a single XConnection.
        It returns the transport, stream and tuner settings associated with the XConnection.
   \Parameters
        In Parameters
        *   xconnection
                The XConnection for which the data is needed.
        Out Parameters
        *   xstreamConfig
                Structure containing all the transport and stream settings set for the XConnection.
    \Returns
        XL_OK       This request was successfully processed.
        XL_ERROR    This request failed.
        Other       This request cannot be carried out.
\*===========================================================================*/

/*===========================================================================*/
XL_STATUS HARMONIZER_GetXConConfig(XCONNECTION xconnection, XL_XCON_DEVICE_CONFIG *xconDeviceConfig);
/*!<
   \Description:
        It returns the values COREResolveXconnectionXt function returned in the previous versions of the XTV Harmonizer,
        in a single struct. The COREResolveXconnectionXt function will no longer be implemented as part of the XTV Harmonizer,
        however it will still be supported in the G4 XTV Harmonizer for the backward compatibility with older versions of the
        XTVLite API.
   \Parameters
        In Parameters
        *   xconnection
            The XConnection which should be resolved.
        Out Parameters
        *   xstreamConfig
            Structure containing all the settings set for the XConnection, including demux, source device and target device.
    \Returns
        XL_OK       This request was successfully processed.
        XL_ERROR    This request failed.
        Other       This request cannot be carried out.
\*===========================================================================*/
#ifdef XTVSER_FEATURE_XADS
#ifdef SOCKET_GLUE_SERVER
XL_STATUS XL_PlaylistLoad(XUCHAR *filename);
#endif
#endif
#ifdef __cplusplus
}
#endif /* __cplusplus */

//void IP_CALL_BACK(XCONNECTION xconnection, SHIM_IP_EVENT_TYPE event, void *payload, UBYTE payload_size);
#ifdef  INDEPENDENT_FLM
typedef USHORT STATUS;

 typedef void (*OFSFNCLBK)(ULONG event,
                        void *payload,
                           UBYTE payload_size);
typedef enum nw_dev_type
{
    ETHERNET_DEV = 0,
    WIFI_DEV,
    USB_DEV
}NW_DEV_TYPE;

/* Max string size in EXT_PSTN_IF_CFG structure */
#define PSTN_MODEM_DIAL_STRING_MAXSIZE              (32)    /*!< including null-termination */


/* Max string sizes in RS232_IF_CFG structure */
#define PAP_USER_NAME_MAXSIZE                       (30)    /*!< including null-termination */
#define PAP_USER_PASSWORD_MAXSIZE                   (20)    /*!< including null-termination */

/* Max string size in USB_CONFIG structure */
#define GSM_CONFIG_STRING_MAXSIZE                   (25)    /*!< including null-termination */

/*! \brief  Cable access mode */
typedef enum cableaccessmodes
{
  CAM_FIXED_ACCESS       = 1,  /* NB. These may be handled as bitmaps */
  CAM_VARIABLE_ACCESS    = 2,
  CAM_CONTENTION_ACCESS  = 4
}CABLE_ACCESS_MODE;

/*! \brief  Cable standard */
typedef enum cable_standard_enum
{
  CS_NONE     = 0,  /* NB. These may be handled as bitmaps */
  CS_DVBRC    = 1,
  CS_DOCSIS   = 2,
  CS_EITHER   = 3
}CABLE_STANDARD;

/*! \brief  Cable fdc rate */
typedef enum cable_fdc_rate
{
  CFR_UNKNOWN = 0,
  CFR_1500    = 1,
  CFR_3000    = 2,
  CFR_6000    = 3
}CABLE_FDC_RATE;


/*! \brief  Cable interface config */
typedef struct cable_if_cfg_struct
{
  CABLE_ACCESS_MODE access_mode;
  ULONG             ip_bandwidth;
  CABLE_STANDARD    cable_standard;
  ULONG             fdc_frequency; /* if non-zero */
  CABLE_FDC_RATE    symbol_rate;
}CABLE_IF_CFG;

/*! \brief  Point-to-point Protocol interface config */
typedef struct ppp_if_cfg
{
  UBYTE user_name[PAP_USER_NAME_MAXSIZE];         /* logon user name */
  UBYTE user_password[PAP_USER_PASSWORD_MAXSIZE]; /* logon password */
}PPP_IF_CFG;

/*! \brief  External PSTN(Public Switched Telephone Network) interface config */
typedef struct ext_pstn_if_cfg
{
  UBYTE remote_dial_num[PSTN_MODEM_DIAL_STRING_MAXSIZE];/* dialing number for the remote modem */
  UBYTE retries;                /* number of retries when modem fails to connect */
  UBYTE retry_delay;            /* delay between redial attempts (secs) */
  UBYTE inactivity_timeout;     /* modem link inactivity timeout (secs) */
  USHORT     baudrate;          /* baud rate used on the serial link */
  PPP_IF_CFG ppp;
}EXT_PSTN_IF_CFG;

/*! \brief  Internal PSTN(Public Switched Telephone Network) interface config */
typedef struct int_pstn_if_cfg_struct
{
  UBYTE remote_dial_num[PSTN_MODEM_DIAL_STRING_MAXSIZE];/* dialing number for the remote modem */
  UBYTE retries;                /* number of retries when modem fails to connect */
  UBYTE retry_delay;            /* delay between redial attempts (secs) */
  PPP_IF_CFG ppp;
}INT_PSTN_IF_CFG;


/*! \brief  RS232 interface config */
typedef struct rs232_if_cfg
{
  USHORT     baudrate;          /* baud rate used on the serial link */
  PPP_IF_CFG ppp;
}RS232_IF_CFG;

typedef enum usb_gsm_config_type_enum
{
    USB_GSM_APN = 0,
    USB_GSM_USERNAME = 1,
    USB_GSM_PASSWORD = 2
}USB_GSM_CONFIG_TYPE;

/***********
Config array would be a array of structure with members type, length,  value pair as follows -
USB_GSM_APN, Length of APN, apn[],                                   Type = APN followed by Null terminated APN String e.g., dth.airtel.in
USB_GSM_USERNAME, Length of UserName, user_name[],         Type = USERNAME, followed by Null terminated  logon user name
USB_GSM_PASSWORD, Length of Password, user_password[];  logon password

E.g Config Setting -
    0,13,dth.airtel.in
    1,5,Nitin
    2,8,Password
***********/
typedef struct usb_config
{
    USB_GSM_CONFIG_TYPE config_type;
    UBYTE config_length;
    UBYTE config_string[GSM_CONFIG_STRING_MAXSIZE];
}USB_CONFIG;

typedef struct usbGSMConfig
{
    USB_CONFIG config_array[3];
}USB_GSM_CFG;

/*! \brief   IP interface type */
typedef enum ip_if_type_enum
{
    IP_IF_RS232    = 0,         /* NB. Values give order of preference */
    IP_IF_CABLE    = 1,         /*     So (for example) we use CABLE   */
    IP_IF_EXT_PSTN = 2,         /*     in preference to PSTN modem     */
    IP_IF_INT_PSTN = 3,         /*     Supported range 0..31           */
    IP_IF_ETHERNET = 4,
    IP_IF_ETHERNET_OVER_USB_GSM = 5, /* CQ 862939 - Porting USBWare MNT changes to main */
    IP_IF_ETHERNET_OVER_USB_CDC = IP_IF_ETHERNET_OVER_USB_GSM  /* CQ 1115232 - Added USB ACM device support */
    /* Caution!! - When adding new types, The ip_if_priority_map_table &
    ip_priority_if_map_table in IpIfaceInit() needs to be updated accordingly. */
}IP_IF_TYPE;

/*! \brief  IP network */
typedef struct ip_netwk_iface_struct
{
  IP_IF_TYPE ifType;
  union
  {
    CABLE_IF_CFG cable;
    EXT_PSTN_IF_CFG  x_pstn;
    INT_PSTN_IF_CFG  i_pstn;
    RS232_IF_CFG rs232;
    USB_GSM_CFG usbGSM; /* CQ 862939 - Porting USBWare MNT changes to main */
  }un_cfg;
}IP_NETWK_IFACE;						   
						   

#endif
#endif  /* _XTVLITE_H_ */
