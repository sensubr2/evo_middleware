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

#ifdef __cplusplus
extern "C"{
#endif /* __cplusplus */
#define MODULE_VER  "2.0.6.1"
#ifdef DSS_PLATFORM
#define MODULE_NAME "DSS Xtvlite"
#else
#define MODULE_NAME "DVB Xtvlite"
#endif

/*****************************************************************************\
  \Definitions
\*****************************************************************************/
///////////////////////////////////////////////////////////

//DTT

typedef enum x_boolean_
{
    X_FALSE = 0,
    X_TRUE  = 1
} X_BOOLEAN;

typedef unsigned long  int  X_ULONG;      // Unsigned 32 bit quantity  
typedef void* X_TAG;

typedef enum dttv_carrier_mode
{
    TWO_K_OFDM      = 0,
    EIGHT_K_OFDM    = 1,
    AUTO_OFDM       = 2,
    FOUR_K_OFDM     = 3,
    ONE_K_OFDM      = 4,
    SIXTEEN_K_OFDM  = 5,
    THIRTY_TWO_K_OFDM = 6
} DTTV_CARRIER_MODE;

typedef enum dttv_bandwidth
{
    BANDWIDTH_8MHZ      = 0,
    BANDWIDTH_7MHZ      = 1,
    BANDWIDTH_6MHZ      = 2,
    BANDWIDTH_5MHZ      = 3,
    BANDWIDTH_10MHZ     = 4,
    BANDWIDTH_1_712MHZ  = 5,
    BANDWIDTH_AUTO      = 255
} DTTV_BANDWIDTH;

typedef enum dttv_guard_interval
{
    PACKET_1_32     = 0,
    PACKET_1_16     = 1,
    PACKET_1_8      = 2,
    PACKET_1_4      = 3,
    PACKET_AUTO     = 4,
    PACKET_1_128    = 5,
    PACKET_19_128   = 6,
    PACKET_19_256   = 7 
} DTTV_GUARD_INTERVAL;

typedef enum dttv_spectrum_mode
{
    DTTV_SPECTRUM_NORMAL    = 0,
    DTTV_SPECTRUM_INVERT    = 1,
    DTTV_SPECTRUM_AUTO      = 2
} DTTV_SPECTRUM_MODE;

typedef enum dttv_qam_mode
{
    MOD_4QAM        = 0,
    MOD_16QAM       = 1,
    MOD_64QAM       = 2,
    MOD_AUTO_QAM    = 3
} DTTV_QAM_MODE;

typedef enum dttv_code_rate
{
    CODE_RATE_1_2   = 0,
    CODE_RATE_2_3   = 1,
    CODE_RATE_3_4   = 2,
    CODE_RATE_5_6   = 3,
    CODE_RATE_7_8   = 4,
    CODE_RATE_AUTO  = 5
} DTTV_CODE_RATE;

typedef enum dttv_hierarchy
{
    NON_HIERARCHICAL        = 0,
    HIERARCHY_ALPHA_ONE     = 1,
    HIERARCHY_ALPHA_TWO     = 2,
    HIERARCHY_ALPHA_FOUR    = 3,
    HIERARCHY_AUTO          = 4
} DTTV_HIERARCHY;

typedef enum dttv_hierarchy_stream
{
    LOW_PRIORITY_STREAM     = 1,
    HIGH_PRIORITY_STREAM    = 2
} DTTV_HIERARCHY_STREAM;

typedef enum {
    SISO             = 0,
    MISO             = 1,
    IN_OUT_MODE_AUTO = 2
} DTTV_IN_OUT_MODE;

typedef struct {
    X_ULONG   front_end_supported;
    X_ULONG   reserved[8];
} DIGITAL_FRONTEND_CAPS;

typedef struct dttv_modulation_params
{
    X_ULONG frequency;
    DTTV_CARRIER_MODE carrier_mode;
    DTTV_BANDWIDTH bandwidth;
    DTTV_GUARD_INTERVAL guard;
    DTTV_SPECTRUM_MODE spectrum_mode;
    DTTV_QAM_MODE qam_mode;
    DTTV_CODE_RATE code_rate;
    DTTV_HIERARCHY hierarchy;
    DTTV_HIERARCHY_STREAM stream_hierarchy;
    X_TAG tune_request;
} DTTV_MODULATION_PARAMS;

typedef struct dttv_lock_status
{
    X_BOOLEAN timing_recovery;
    X_BOOLEAN afc_lock_state;
    X_BOOLEAN tps_lock_state;
    X_BOOLEAN output_error_state;
    X_BOOLEAN power_up_state;
} DTTV_LOCK_STATUS;


//////////////////////////////////////////////////////////



#ifdef XTVSER_FEATURE_XADS
#define PLAYBACK_XCON_OFFSET 1024
#define RB_REC_XCON 100
#define TARGET_MAX_FILE_NAME 32
#endif
#define HARM_TEST_CHAIN_PMT_STRING "harm test_chain pmt: "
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
#ifdef INCLUDE_GET_POSITION_API
XL_STATUS XL_PlayGetPosition(	XCONNECTION    xCon,
                                XULONG         *position
);
#endif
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
XL_STATUS XL_LiveDTTOpen(	XCONNECTION 			xCon,
				 		XULONG					tuner,
				 		XULONG					decoder,
			 	   		XULONG					demux,
						XUSHORT			numPids,
                       	XL_PID			*xlPidList,
						DTTV_MODULATION_PARAMS *DTT_streamConfig);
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
XL_STATUS XL_LiveStop_DTT(XCONNECTION xCon);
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
XL_STATUS XL_NON_TS_Get_Duration(XCONNECTION xCon);	
XL_STATUS XL_LiveStart_DTT(XCONNECTION xCon);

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
XL_STATUS XL_RecordStart_DTT(XCONNECTION xCon);
XL_STATUS XL_RecordStop_DTT(XCONNECTION xCon);
XL_STATUS XL_RecordClose_DTT(XCONNECTION xCon);		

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
						
#ifdef XTVSER_FEATURE_XADS
#ifdef SOCKET_GLUE_SERVER
XL_STATUS XL_PlaylistLoad(XUCHAR *filename);
#endif
#endif
#ifdef __cplusplus
}
#endif /* __cplusplus */

#endif  /* _XTVLITE_H_ */
