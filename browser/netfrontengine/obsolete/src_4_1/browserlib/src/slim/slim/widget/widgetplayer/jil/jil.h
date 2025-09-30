/*
	jil.h
	Copyright(c) 2010 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

/**
 * @file   jil.h
 * @brief  Public APIs for jil
 */
#ifndef SLIM_JIL_H
#define SLIM_JIL_H

SLIM_BEGIN_C_LINKAGE

#ifdef SLIM_CONFIG_USE_JIL_SILVER

#ifdef SLIM_CONFIG_USE_JIL_DEVICE

/**
 * Get Available Applications information
 *
 * @param[in] in_user_data				User data
 * @param[in] in_instance_id			Widget instance ID
 * @param[out] out_num					The number of applications
 * @param[out] out_app_name				An array of String of the application names
 *
 * @retval  SLIM_E_OK					Succeeded
 * @retval  SLIM_E_GENERIC				Failed
 * @retval..SLIM_E_NOMEM				Insufficient memory (only when TJSCustomString_SetString() failed)
 *
 * in_user_data is equal to the user data which is passed to
 * Widget_RegisterBuiltinJSCustomProperties().
 */
SLIM_API slim_int slimJilDeviceObjectGetAvailableApplicationsPeer(slim_opaque in_user_data, slim_opaque in_instance_id, slim_int *out_num, TJSCustomString *out_app_name);

/**
 * Launch Application
 *
 * @param[in] in_user_data				User data
 * @param[in] in_instance_id			Widget instance ID
 * @param[in] in_application			The application to be launched
 * @param[in] in_startparameter			The startup parameter passed to application
 *
 * in_user_data is equal to the user data which is passed to
 * Widget_RegisterBuiltinJSCustomProperties().
 */
SLIM_API void slimJilDeviceObjectLaunchApplicationPeer(slim_opaque in_user_data, slim_opaque in_instance_id, slim_char *in_application, slim_char *in_startparameter);

#ifdef SLIM_CONFIG_USE_JIL_FILE
/**
 * Prepares to get file name
 *
 * @param[in] in_user_data				User data
 * @param[in] in_instance_id			Widget instance ID
 * @param[in] in_path					The directory's full name to get files. e.g. /home/usr/
 * @param[out] out_iter					Iterator for getting file names
 *
 * @retval  SLIM_E_OK					Succeeded
 * @retval  SLIM_E_GENERIC				Failed
 * @retval  SLIM_E_INVAL				Specified path not valid (when in_path is not a valid path)
 *
 * in_user_data is equal to the user data which is passed to
 * Widget_RegisterBuiltinJSCustomProperties().
 */
SLIM_API slim_int 
slimJilDeviceObjectStartEnumerateFilenamePeer(slim_opaque in_user_data, slim_opaque in_instance_id,
	slim_char *in_path, slim_opaque *out_iter);

/**
 * Gets next file name
 *
 * @param[in] in_user_data				User data
 * @param[in] in_instance_id			Widget instance ID
 * @param[inout] inout_iter				Iterator got from slimJilDeviceObjectStartEnumerateFilenamePeer()
 * @param[out] out_file_name			An unvisited file name found in the specified path
 *
 * @retval  SLIM_E_OK					Succeeded
 * @retval  SLIM_E_WOULDBLOCK			Not ready to get file name
 * @retval  SLIM_E_NOTFOUND				No unvisited file found
 * @retval  SLIM_E_NOMEM				Insufficient memory (only when TJSCustomString_SetString() failed)
 * @retval  SLIM_E_GENERIC				Failed
 *
 * in_user_data is equal to the user data which is passed to
 * Widget_RegisterBuiltinJSCustomProperties().
 */
SLIM_API slim_int 
slimJilDeviceObjectNextFilenamePeer(slim_opaque in_user_data, slim_opaque in_instance_id, 
	slim_opaque *inout_iter, TJSCustomString *out_file_name);

/**
 * Terminates enumerating file name
 *
 * @param[in] in_user_data				User data
 * @param[in] in_instance_id			Widget instance ID
 * @param[in] in_iter					Iterator got from slimJilDeviceObjectStartEnumerateFilenamePeer()
 *
 * in_user_data is equal to the user data which is passed to
 * Widget_RegisterBuiltinJSCustomProperties().
 */
SLIM_API void 
slimJilDeviceObjectEndEnumerateFilenamePeer(slim_opaque in_user_data, slim_opaque in_instance_id,
	slim_opaque in_iter);


#define SLIM_JIL_FILEINFO_FLAG_FILESIZE			0x00000001
#define SLIM_JIL_FILEINFO_FLAG_ISDIRECTORY		0x00000002
#define SLIM_JIL_FILEINFO_FLAG_CREATEDATE		0x00000004
#define SLIM_JIL_FILEINFO_FLAG_LASTMODIFYDATE	0x00000008
#define SLIM_JIL_FILEINFO_FLAG_FILENAME			0x00000010
#define SLIM_JIL_FILEINFO_FLAG_FILEPATH			0x00000020
#define SLIM_JIL_FILEINFO_FLAG_ALL (SLIM_JIL_FILEINFO_FLAG_FILESIZE|SLIM_JIL_FILEINFO_FLAG_ISDIRECTORY|SLIM_JIL_FILEINFO_FLAG_CREATEDATE|SLIM_JIL_FILEINFO_FLAG_LASTMODIFYDATE|SLIM_JIL_FILEINFO_FLAG_FILENAME|SLIM_JIL_FILEINFO_FLAG_FILEPATH)
/**
 * Structure of file information
 *
 * fFileSize							The size of the file in bytes
 * fIsDirectory							This is a boolean indicating whether the file is a directory
 * fCreateDate							The date on which the file was first created
 * fLastModifyDate						The date at which the file was last modified
 * fFileName							Property indicating the name of the file
 * fFilePath							This is the full path to the file on the file system
 */
struct TJilFileInfo_ {
	slim_int fFlag; /* must be the first field */
	slim_int fFileSize;
	slim_bool fIsDirectory;
	slim_time fCreateDate;
	slim_time fLastModifyDate;
	TJSCustomString fFileName;
	TJSCustomString fFilePath;
};
typedef struct TJilFileInfo_ TJilFileInfo;

/**
 * Get File
 *
 * @param[in] in_user_data				User data
 * @param[in] in_instance_id			Widget instance ID
 * @param[in] in_fullname				The full file name. e.g. /home/usr/mydata (Do not add '/' at the end)
 * @param[out] out_fileinfo				File infomation
 *
 * @retval  SLIM_E_OK					Succeeded
 * @retval  SLIM_E_GENERIC				Failed
 * @retval..SLIM_E_INVAL				Specified path not valid (when in_fullname is not a valid path)
 * @retval..SLIM_E_NOMEM				Insufficient memory (only when TJSCustomString_SetString() failed)
 *
 * in_user_data is equal to the user data which is passed to
 * Widget_RegisterBuiltinJSCustomProperties().
 */
SLIM_API slim_int slimJilDeviceObjectGetFilePeer(slim_opaque in_user_data, slim_opaque in_instance_id, slim_char *in_fullname, TJilFileInfo *out_fileinfo);

#endif /* SLIM_CONFIG_USE_JIL_FILE */

#define SLIM_JIL_APPLICATION_TYPE_ALARM				SLIM_T("Alarm")
#define SLIM_JIL_APPLICATION_TYPE_BROWSER			SLIM_T("Browser")
#define SLIM_JIL_APPLICATION_TYPE_CALCULATOR		SLIM_T("Calculator")
#define SLIM_JIL_APPLICATION_TYPE_CALENDAR			SLIM_T("Calendar")
#define SLIM_JIL_APPLICATION_TYPE_CAMERA			SLIM_T("Camera")
#define SLIM_JIL_APPLICATION_TYPE_CONTACTS			SLIM_T("Contacts")
#define SLIM_JIL_APPLICATION_TYPE_FILES				SLIM_T("Files")
#define SLIM_JIL_APPLICATION_TYPE_GAMES				SLIM_T("Games")
#define SLIM_JIL_APPLICATION_TYPE_MAIL				SLIM_T("Mail")
#define SLIM_JIL_APPLICATION_TYPE_MEDIAPLAYER		SLIM_T("Media Player")
#define SLIM_JIL_APPLICATION_TYPE_MESSAGING			SLIM_T("Messaging")
#define SLIM_JIL_APPLICATION_TYPE_PHONECALL			SLIM_T("Dialer")
#define SLIM_JIL_APPLICATION_TYPE_PICTURES			SLIM_T("Pictures")
#define SLIM_JIL_APPLICATION_TYPE_PROG_MANAGER		SLIM_T("ProgMng")
#define SLIM_JIL_APPLICATION_TYPE_SETTINGS			SLIM_T("Settings")
#define SLIM_JIL_APPLICATION_TYPE_TASKS				SLIM_T("To Do List")
#define SLIM_JIL_APPLICATION_TYPE_WIDGET_MANAGER	SLIM_T("WidgetMngr")

#endif /* SLIM_CONFIG_USE_JIL_DEVICE */

#ifdef SLIM_CONFIG_USE_JIL_DEVICEINFO

#define SLIM_JIL_DEVICEINFO_FLAG_MANUFACTURER			0x00000001
#define SLIM_JIL_DEVICEINFO_FLAG_MODEL					0x00000002
#define SLIM_JIL_DEVICEINFO_FLAG_OS						0x00000004
#define SLIM_JIL_DEVICEINFO_FLAG_SOFTWARE				0x00000008
#define SLIM_JIL_DEVICEINFO_FLAG_ALL (SLIM_JIL_DEVICEINFO_FLAG_MANUFACTURER|SLIM_JIL_DEVICEINFO_FLAG_MODEL|SLIM_JIL_DEVICEINFO_FLAG_OS|SLIM_JIL_DEVICEINFO_FLAG_SOFTWARE)

struct TJilDeviceInfo_ {
	slim_int fFlag; /* must be the first field */
	TJSCustomString fPhoneManufacturer;
	TJSCustomString fPhoneModel;
	TJSCustomString fPhoneOS;
	TJSCustomString fPhoneSoftware;
};
typedef struct TJilDeviceInfo_ TJilDeviceInfo;

/**
 * Get Device information
 *
 * @param[in] in_user_data		User data
 * @param[in] in_instance_id	Widget instance ID
 * @param[out] out_deviceinfo	Device infomation
 *
 * @retval  SLIM_E_OK			Succeeded
 * @retval  SLIM_E_GENERIC		Failed
 * @retval  SLIM_E_NOMEM		Insufficient memory (only when TJSCustomString_SetString() failed)
 *
 * in_user_data is equal to the user data which is passed to
 * Widget_RegisterBuiltinJSCustomProperties().
 */
SLIM_API slim_int slimJilDeviceInfoObjectGetDeviceInfoPeer(slim_opaque in_user_data, slim_opaque in_instance_id, TJilDeviceInfo *out_deviceinfo);

#endif /* SLIM_CONFIG_USE_JIL_DEVICEINFO */

#ifdef SLIM_CONFIG_USE_JIL_ACCOUNTINFO

#define SLIM_JIL_ACCOUNTINFO_FLAG_PHONEOPERATORNAME		0x00000001
#define SLIM_JIL_ACCOUNTINFO_FLAG_PHONEUSERUNIQUEID		0x00000002
#define SLIM_JIL_ACCOUNTINFO_FLAG_ALL (SLIM_JIL_ACCOUNTINFO_FLAG_PHONEOPERATORNAME|SLIM_JIL_ACCOUNTINFO_FLAG_PHONEUSERUNIQUEID)

/**
 * a sub-object of Widget.AccountInfo
 */
struct TJilAccountInfo_ {
	slim_int fFlag;	/* must be the first field */
	TJSCustomString fPhoneOperatorName;
	TJSCustomString fPhoneUserUniqueId;
};
typedef struct TJilAccountInfo_ TJilAccountInfo;

SLIM_API void TJilAccountInfo_Initialize(TJilAccountInfo *self);
SLIM_API void TJilAccountInfo_Finalize(TJilAccountInfo *self);

/**
 * The name of the operator hosting the user account.
 * A value guaranteed to be unique to the user account.
 * 
 * @param[in]  in_user_data			User data
 * @param[in]  in_instance_id		Widget instance ID
 * @param[out]  out_accountinfo		Account Infomation
 *
 * @retval  SLIM_E_OK			Succeeded
 * @retval  SLIM_E_GENERIC		Failed
 * @retval	SLIM_E_NOMEM		Insufficient memory (only when TJSCustomString_SetString() failed)
 *
 * in_user_data is equal to the user data which is passed to
 * Widget_RegisterBuiltinJSCustomProperties().
 */

SLIM_API slim_int slimJilAccountInfoObjectGetAccountInfoPeer(slim_opaque in_user_data, slim_opaque in_instance_id, TJilAccountInfo *out_accountinfo);
#endif /* SLIM_CONFIG_USE_JIL_ACCOUNTINFO */

#ifdef SLIM_CONFIG_USE_JIL_DATANETWORKINFO

#define SLIM_JIL_CONNECTION_TYPE_FLAG_BLUETOOTH			0x00000001
#define SLIM_JIL_CONNECTION_TYPE_FLAG_EDGE				0x00000002
#define SLIM_JIL_CONNECTION_TYPE_FLAG_EVDO				0x00000004
#define SLIM_JIL_CONNECTION_TYPE_FLAG_GPRS				0x00000008
#define SLIM_JIL_CONNECTION_TYPE_FLAG_IRDA				0x00000010
#define SLIM_JIL_CONNECTION_TYPE_FLAG_LTE				0x00000020
#define SLIM_JIL_CONNECTION_TYPE_FLAG_ONEXRTT			0x00000040
#define SLIM_JIL_CONNECTION_TYPE_FLAG_WIFI				0x00000080
#define SLIM_JIL_CONNECTION_FLAG_ALL (SLIM_JIL_CONNECTION_TYPE_FLAG_BLUETOOTH|SLIM_JIL_CONNECTION_TYPE_FLAG_EDGE|SLIM_JIL_CONNECTION_TYPE_FLAG_GPRS|SLIM_JIL_CONNECTION_TYPE_FLAG_IRDA|SLIM_JIL_CONNECTION_TYPE_FLAG_LTE|SLIM_JIL_CONNECTION_TYPE_FLAG_ONEXRTT|SLIM_JIL_CONNECTION_TYPE_FLAG_WIFI)

/**
 * Indicates whether the phone is connected to data network.
 *
 * @param[in]	in_user_data		User data
 * @param[in]	in_instance_id		Widget instance ID
 * @param[out]  out_isconnected		DataNetworkConnected Infomation
 *
 * @retval  SLIM_E_OK		Succeeded
 * @retval  SLIM_E_GENERIC	Failed
 *
 * in_user_data is equal to the user data which is passed to
 * Widget_RegisterBuiltinJSCustomProperties().
 */

SLIM_API slim_int slimJilDataNetworkInfoObjectIsNetworkConnectedPeer(slim_opaque in_user_data, slim_opaque in_instance_id, slim_bool *out_isconnected);

/**
 * The array propery contains the types of the network connections to which the handset is currently connecting.
 *
 * @param[in]	in_user_data		User data
 * @param[in]	in_instance_id		Widget instance ID
 * @param[out]  out_types_flag		The flag of DataNetwork Connection Types
 *
 * @retval  SLIM_E_OK				Succeeded
 * @retval  SLIM_E_GENERIC			Failed
 *
 * in_user_data is equal to the user data which is passed to
 * Widget_RegisterBuiltinJSCustomProperties().
 */

SLIM_API slim_int slimJilDataNetworkInfoObjectGetConnectionTypesPeer(slim_opaque in_user_data, slim_opaque in_instance_id, slim_int *out_types_flag);

#endif /* SLIM_CONFIG_USE_JIL_DATANETWORKINFO */

#ifdef SLIM_CONFIG_USE_JIL_RADIOINFO

/**
 * Indicates whether the phone is allowed to connect to radio network.
 *
 * @param[in]	in_user_data			User data
 * @param[in]	in_instance_id			Widget instance ID
 * @param[out]  out_isradioenabled		RadioEnabled Infomation
 *
 * @retval  SLIM_E_OK		Succeeded
 * @retval  SLIM_E_GENERIC	Failed
 *
 * in_user_data is equal to the user data which is passed to
 * Widget_RegisterBuiltinJSCustomProperties().
 */

SLIM_API slim_int slimJilRadioInfoObjectIsRadioEnabledPeer(slim_opaque in_user_data, slim_opaque in_instance_id, slim_bool *out_isradioenabled);

/**
 * Indicates whether the phone is in international roaming state.
 *
 * @param[in]	in_user_data		User data
 * @param[in]	in_instance_id		Widget instance ID
 * @param[out]	out_isroaming		Roaming Infomation
 *
 * @retval  SLIM_E_OK		Succeeded
 * @retval  SLIM_E_GENERIC  Failed
 *
 * in_user_data is equal to the user data which is passed to
 * Widget_RegisterBuiltinJSCustomProperties().
 */

SLIM_API slim_int slimJilRadioInfoObjectIsRoamingPeer(slim_opaque in_user_data, slim_opaque in_instance_id, slim_bool *out_isroaming);
#endif /* SLIM_CONFIG_USE_JIL_RADIOINFO */

#ifdef SLIM_CONFIG_USE_JIL_DEVICESTATEINFO

#define SLIM_JIL_POSITIONINFO_FLAG_CELLID				0x00000001
#define SLIM_JIL_POSITIONINFO_FLAG_ACCURACY				0x00000002
#define SLIM_JIL_POSITIONINFO_FLAG_ALTITUDE				0x00000004
#define SLIM_JIL_POSITIONINFO_FLAG_ALTITUDEACCURACY		0x00000008
#define SLIM_JIL_POSITIONINFO_FLAG_LATITUDE				0x00000010
#define SLIM_JIL_POSITIONINFO_FLAG_LONGITUDE			0x00000020
#define SLIM_JIL_POSITIONINFO_FLAG_TIMESTAMP			0x00000040
#define SLIM_JIL_POSITIONINFO_FLAG_ALL (SLIM_JIL_POSITIONINFO_FLAG_CELLID|SLIM_JIL_POSITIONINFO_FLAG_ACCURACY|SLIM_JIL_POSITIONINFO_FLAG_ALTITUDE|SLIM_JIL_POSITIONINFO_FLAG_ALTITUDEACCURACY|SLIM_JIL_POSITIONINFO_FLAG_LATITUDE|SLIM_JIL_POSITIONINFO_FLAG_LONGITUDE|SLIM_JIL_POSITIONINFO_FLAG_TIMESTAMP)

struct TJilPositionInfo_ {
	slim_int fFlag;
	slim_int fCellID;
	slim_double fAccuracy;
	slim_double fAltitude;
	slim_double fAltitudeAccuracy;
	slim_double fLatitude;
	slim_double fLongitude;
	slim_time fTimeStamp;
};
typedef struct TJilPositionInfo_ TJilPositionInfo;

enum {
	SLIM_JIL_POSITIONINFO_METHOD_CELLID = 0,
	SLIM_JIL_POSITIONINFO_METHOD_GPS,
	SLIM_JIL_POSITIONINFO_METHOD_AGPS,
	SLIM_JIL_POSITIONINFO_METHODS
};

/**
 * Get Device available memory
 *
 * @param[in] in_user_data		User data
 * @param[in] in_instance_id	Widget instance ID
 * @param[out] out_mem_size		Device available memory size
 *
 * @retval  SLIM_E_OK			Succeeded
 * @retval  SLIM_E_GENERIC		Failed
 *
 */
SLIM_API slim_int slimJilDeviceStateInfoObjectGetAvailableMemoryPeer(slim_opaque in_user_data, slim_opaque in_instance_id, slim_double *out_mem_size);

/**
 * Get Device language setting
 *
 * @param[in] in_user_data		User data
 * @param[in] in_instance_id	Widget instance ID
 * @param[out] out_language 	Device language
 *
 * @retval  SLIM_E_OK			Succeeded
 * @retval  SLIM_E_GENERIC		Failed
 * @retval  SLIM_E_NOMEM		Insufficient memory (only when TJSCustomString_SetString() failed)
 *
 */
SLIM_API slim_int slimJilDeviceStateInfoObjectGetLanguagePeer(slim_opaque in_user_data, slim_opaque in_instance_id, TJSCustomString *out_language);

/**
 * Request Device position information
 *
 * @param[in] in_user_data		User data
 * @param[in] in_instance_id	Widget instance ID
 * @param[in] in_method			Pinpointing device ID
 * @param[in] in_async_info 	Async information
 *
 * @retval  SLIM_E_OK			Succeeded
 * @retval  SLIM_E_GENERIC		Failed
 *
 */
SLIM_API slim_int slimJilDeviceStateInfoObjectRequestPositionInfoPeer(slim_opaque in_user_data, slim_opaque in_instance_id, slim_int in_method, slim_opaque in_async_info);

#endif /* SLIM_CONFIG_USE_JIL_DEVICESTATEINFO */

#ifdef SLIM_CONFIG_USE_JIL_ACCELEROMETERINFO

/**
 * Get accelerometer information
 *
 * @param[in] in_user_data		User data
 * @param[in] in_instance_id	Widget instance ID
 * @param[out] out_axis			Axis infomation
 *
 * @retval  SLIM_E_OK		Succeeded
 * @retval  SLIM_E_GENERIC  Failed
 *
 * in_user_data is equal to the user data which is passed to
 * Widget_RegisterBuiltinJSCustomProperties().
 *
 */
SLIM_API slim_int slimJilAccelerometerInfoObjectxAxisPeer(slim_opaque in_user_data, slim_opaque in_instance_id, slim_double *out_x_axis);

SLIM_API slim_int slimJilAccelerometerInfoObjectyAxisPeer(slim_opaque in_user_data, slim_opaque in_instance_id, slim_double *out_y_axis);

SLIM_API slim_int slimJilAccelerometerInfoObjectzAxisPeer(slim_opaque in_user_data, slim_opaque in_instance_id, slim_double *out_z_axis);

#endif /* SLIM_CONFIG_USE_JIL_ACCELEROMETERINFO */

#ifdef SLIM_CONFIG_USE_JIL_MULTIMEDIA

/**
 * Get a audio player state.
 *
 * @param[in] in_user_data         User data
 * @param[in] in_instance_id       Widget instance id
 * @param[out] out_isplaying       Play state
 *
 * @retval  SLIM_E_OK        Succeeded
 * @retval  SLIM_PEER_E_DENY Prohibition
 * @retval  SLIM_E_GENERIC   Other error
 *
 */
SLIM_API slim_int slimJilMultimediaObjectIsAudioPlayingPeer(slim_opaque in_user_data, slim_opaque in_instance_id, slim_bool *out_isplaying);

/**
 * Get a play volume.
 *
 * @param[in] in_user_data         User data
 * @param[in] in_instance_id       Widget instance id
 * @param[out] out_volume          Play volume
 *
 * @retval  SLIM_E_OK        Succeeded
 * @retval  SLIM_PEER_E_DENY Prohibition
 * @retval  SLIM_E_GENERIC   Other error
 *
 */
SLIM_API slim_int slimJilMultimediaObjectGetVolumePeer(slim_opaque in_user_data, slim_opaque in_instance_id, slim_int *out_volume);

/**
 * Stop of the Audio player.
 *
 * @param[in] in_user_data         User data
 * @param[in] in_instance_id       Widget instance id
 *
 */
SLIM_API void slimJilMultimediaObjectStopAllPeer(slim_opaque in_user_data, slim_opaque in_instance_id);

#endif /* SLIM_CONFIG_USE_JIL_MULTIMEDIA */
#ifdef SLIM_CONFIG_USE_JIL_AUDIOPLAYER
enum {
	SLIM_JIL_AUDIOPLAYER_REQUEST_OPEN = 0,
	SLIM_JIL_AUDIOPLAYER_REQUEST_PLAY,
	SLIM_JIL_AUDIOPLAYER_REQUEST_STOP,
	SLIM_JIL_AUDIOPLAYER_REQUEST_PAUSE,
	SLIM_JIL_AUDIOPLAYER_REQUEST_RESUME
};

enum {
	SLIM_JIL_AUDIOPLAYER_STATUS_OPENED = 0,
	SLIM_JIL_AUDIOPLAYER_STATUS_PLAYING,
	SLIM_JIL_AUDIOPLAYER_STATUS_STOPPED,
	SLIM_JIL_AUDIOPLAYER_STATUS_PAUSED,
	SLIM_JIL_AUDIOPLAYER_STATUS_COMPLETED
};


/**
 * Request Audio player practice.
 *
 * @param[in] in_user_data         User data
 * @param[in] in_instance_id       Widget instance id
 * @param[in] in_request           Audio Player request
 * @param[in] in_url               Audio File URL
 * @param[in] in_repeattimes       Repeat Times
 *
 * @retval  SLIM_E_OK        Succeeded
 * @retval  SLIM_E_GENERIC   Other error
 *
 */
SLIM_API slim_int slimJilAudioPlayerObjectRequestPeer(slim_opaque in_user_data, slim_opaque in_instance_id, slim_int in_request, slim_char *in_url, slim_int repeattimes);
/**
 * Notify audio player state. 
 *
 * @param[in] self                 Browser library instance
 * @param[in] in_window            Browser Window instance
 * @param[in] in_status            Audio Player state
 *
 * @retval  SLIM_E_OK        Succeeded
 * @retval  SLIM_E_INVAL     Invalid arguments
 * @retval  SLIM_E_NOMEM     Insufficient memory
 * @retval  SLIM_E_GENERIC   Other error
 *
 */
SLIM_API slim_int TBrowser_JIL_AudioPlayerObjectNotifyStatusChange(TBrowser *self, TBrowserWindow *in_window, slim_int in_status);
#endif /* SLIM_CONFIG_USE_JIL_AUDIOPLAYER */

#ifdef SLIM_CONFIG_USE_JIL_MESSAGING
#define SLIM_JIL_ATTACHMENTINFO_FLAG_FILENAME            0x00000001
#define SLIM_JIL_ATTACHMENTINFO_FLAG_MIMETYPE            0x00000002
#define SLIM_JIL_ATTACHMENTINFO_FLAG_SIZE                0x00000004

#define SLIM_JIL_ATTACHMENTINFO_FLAG_ALL (SLIM_JIL_ATTACHMENTINFO_FLAG_FILENAME | SLIM_JIL_ATTACHMENTINFO_FLAG_MIMETYPE | SLIM_JIL_ATTACHMENTINFO_FLAG_SIZE)

struct TJilAttachmentInfo_ {
	slim_int fFlag;              /* SLIM_JIL_ATTACHMENT_FLAG_INFO */
	TJSCustomString fFileName;   /* If not attached, set slim_nil */
	TJSCustomString fMIMEType;   /* If not attached, set slim_nil */
	slim_int fSize;              /* If not attached, set slim_nil */
};
typedef struct TJilAttachmentInfo_ TJilAttachmentInfo;

#define SLIM_JIL_MESSAGEINFO_FLAG_MESSAGEID             0x00000001
#define SLIM_JIL_MESSAGEINFO_FLAG_SOURCEADDRESS         0x00000002
#define SLIM_JIL_MESSAGEINFO_FLAG_TIME                  0x00000004
#define SLIM_JIL_MESSAGEINFO_FLAG_MESSAGETYPE           0x00000008
#define SLIM_JIL_MESSAGEINFO_FLAG_ATTACHMENTS           0x00000010
#define SLIM_JIL_MESSAGEINFO_FLAG_BCCADDERESS           0x00000020
#define SLIM_JIL_MESSAGEINFO_FLAG_CCADDRESS             0x00000040
#define SLIM_JIL_MESSAGEINFO_FLAG_DESTINATIONADDRESS    0x00000080
#define SLIM_JIL_MESSAGEINFO_FLAG_BODY                  0x00000100
#define SLIM_JIL_MESSAGEINFO_FLAG_CALLBACKNUMBER        0x00000200
#define SLIM_JIL_MESSAGEINFO_FLAG_SUBJECT               0x00000400
#define SLIM_JIL_MESSAGEINFO_FLAG_ISREAD                0x00000800
#define SLIM_JIL_MESSAGEINFO_FLAG_MESSAGEPRIORITY       0x00001000
#define SLIM_JIL_MESSAGEINFO_FLAG_VALIDITYPERIODHOURS   0x00002000

struct TJilMessageInfo_ {
	slim_int fFlag;		/* SLIM_JIL_MESSAGE_FLAG_INFO */

	TJSCustomString fMessageId;
	TJSCustomString fSourceAddress; 
	slim_time fTime; 		

	slim_int fMessageType;		/* SLIM_JIL_MESSAGE_MESSAGETYPES */

	slim_int fAttachmentNum;
	TJilAttachmentInfo *fAttachments; 
	slim_int fBccAddressNum; 
	TJSCustomString *fBccAddress;
	slim_int fCcAddressNum; 
	TJSCustomString *fCcAddress; 
	slim_int fDestinationAddressNum;
	TJSCustomString *fDestinationAddress; 

	TJSCustomString fBody; 
	TJSCustomString fCallbackNumber;	/* No USE */
	TJSCustomString fSubject; 

	slim_bool fIsRead;					/* No USE */
	slim_bool fMessagePriority; 		 
	slim_int fValidityPeriodHours;		/* No USE */
};
typedef struct TJilMessageInfo_ TJilMessageInfo;

/**
 * Get Attachment information
 *
 * @param[in] in_user_data			User data
 * @param[in] in_instance_id		Widget instance ID
 * @param[in] in_filefullname		file name
 * @param[out] out_attachmentinfo	Attachment infomation
 *
 * @retval  SLIM_E_OK			Succeeded
 * @retval  SLIM_E_GENERIC		Failed
 * @retval  SLIM_E_INVAL		Invalid file name(in_filefullname)
 * @retval  SLIM_E_NOMEM		Insufficient memory (only when TJSCustomString_SetString() failed)
 * @retval  SLIM_PEER_E_DENY	Deny
 *
 * in_user_data is equal to the user data which is passed to
 * Widget_RegisterBuiltinJSCustomProperties().
 */
SLIM_API slim_int slimJilMessageObjectGetAttachmentInfoPeer(slim_opaque in_user_data, slim_opaque in_instance_id, slim_char *in_filefullname, TJilAttachmentInfo *out_attachmentinfo);

enum {
	SLIM_JIL_MESSAGE_MESSAGETYPE_SMS = 0,
	SLIM_JIL_MESSAGE_MESSAGETYPE_MMS,
	SLIM_JIL_MESSAGE_MESSAGETYPE_EMAIL
};

enum {
	SLIM_JIL_MESSAGE_ERROR_NONETWORKING = 0,
	SLIM_JIL_MESSAGE_ERROR_DISCONNECTION,
	SLIM_JIL_MESSAGE_ERROR_INCOMPATIBLE,
	SLIM_JIL_MESSAGE_ERROR_UNKOWN
};

/**
 * Send Message
 *
 * @param[in] in_user_data			User data
 * @param[in] in_instance_id		Widget instance ID
 * @param[inout] inout_messageinfo	Message infomation
 * @param[in] in_async_info			Async infomation
 *
 * @retval  SLIM_E_OK			Succeeded
 * @retval  SLIM_E_GENERIC		Failed
 * @retval  SLIM_E_NOMEM		Insufficient memory (only when TJSCustomString_SetString() failed)
 * @retval  SLIM_PEER_E_DENY	Deny
 *
 * in_user_data is equal to the user data which is passed to
 * Widget_RegisterBuiltinJSCustomProperties().
 */
SLIM_API slim_int slimJilMessagingObjectSendMessagePeer(slim_opaque in_user_data, slim_opaque in_instance_id, TJilMessageInfo *inout_messageinfo, slim_opaque in_async_info);

#endif /* SLIM_CONFIG_USE_JIL_MESSAGING */

#ifdef SLIM_CONFIG_USE_JIL_PIM
#ifdef SLIM_CONFIG_USE_JIL_ADDRESSBOOKITEM

#define SLIM_JIL_ADDRESSBOOKITEM_MEMBER_FLAG_ADDRESS 0x00000001
#define SLIM_JIL_ADDRESSBOOKITEM_MEMBER_FLAG_ID 0x00000002
#define SLIM_JIL_ADDRESSBOOKITEM_MEMBER_FLAG_COMPANY 0x00000004
#define SLIM_JIL_ADDRESSBOOKITEM_MEMBER_FLAG_EMAIL 0x00000008
#define SLIM_JIL_ADDRESSBOOKITEM_MEMBER_FLAG_FULLNAME 0x00000010
#define SLIM_JIL_ADDRESSBOOKITEM_MEMBER_FLAG_HOMEPHONE 0x00000020
#define SLIM_JIL_ADDRESSBOOKITEM_MEMBER_FLAG_MOBILEPHONE 0x00000040
#define SLIM_JIL_ADDRESSBOOKITEM_MEMBER_FLAG_TITLE 0x00000080
#define SLIM_JIL_ADDRESSBOOKITEM_MEMBER_FLAG_WORKPHONE 0x00000100

struct TJilAddressBookItemInfo_ {
	slim_int fFlag;				/* first field */
	TJSCustomString fId;
	TJSCustomString fAddress;
	TJSCustomString fCompany;
	TJSCustomString fEmail;
	TJSCustomString fFullName;
	TJSCustomString fHomePhone;
	TJSCustomString fMobilePhone;
	TJSCustomString fTitle;
	TJSCustomString fWorkPhone;
	slim_int fAttributes;
	TJSCustomMapItemInfo *fAttributeList;
};
typedef struct TJilAddressBookItemInfo_ TJilAddressBookItemInfo;

void TJilAddressBookItemInfo_Initialize(TJilAddressBookItemInfo *self);
void TJilAddressBookItemInfo_Finalize(TJilAddressBookItemInfo *self);

/**
 * Find all contacts matching the supplied comparison contact.
 *
 * @param[in] in_user_data         User data
 * @param[in] in_instance_id       Widget instance id
 * @param[in] in_iteminfo          Instance of TJilAddressBookItemInfo
 * @param[in] in_start_inx         An integer value to specify the index the returning search results starts from 
 * @param[in] in_end_inx           An integer value to specify the index to which the returning search results ends at
 * @param[in] in_async_info        ASYNC information
 *
 * @retval  SLIM_E_OK        Succeeded
 * @retval  SLIM_E_GENERIC   Other error
 * @retval  SLIM_PEER_E_DENY Prohibition
 *
 */
SLIM_API slim_int slimJilPimObjectFindAddressBookItemsPeer(slim_opaque in_user_data, slim_opaque in_instance_id,
	TJilAddressBookItemInfo *in_iteminfo, slim_int in_start_inx, slim_int in_end_inx, slim_opaque in_async_info);

/**
 * Get a contact from the specified index 
 *
 * @param[in] in_user_data         User data
 * @param[in] in_instance_id       Widget instance id
 * @param[in] in_id                The unique identifier of the address book item to be retrieved 
 *
 * @retval  SLIM_E_OK        Succeeded
 * @retval  SLIM_E_NOTFOUND  Not found
 * @retval  SLIM_E_NOMEM     Insufficient memory (only when TJSCustomString_SetString() failed)
 * @retval  SLIM_E_GENERIC   Other error
 * @retval  SLIM_PEER_E_DENY Prohibition
 *
 */
SLIM_API slim_int slimJilPimObjectGetAddressBookItemPeer(slim_opaque in_user_data, slim_opaque in_instance_id,
	slim_char *in_id, TJilAddressBookItemInfo *out_iteminfo);

/**
 * Gets iterator for listing addressbookitem in application data.
 *
 * @param[in] in_user_data         User data
 * @param[in] in_instance_id       Widget instance id
 * @param[in] in_result_data       Application data. It is the fourth argument of TBrowserLib_JSCustomNotifyAsync().
 * @param[out] out_iter            Iterator information.
 *
 * @retval  SLIM_E_OK        Succeeded
 * @retval  SLIM_E_GENERIC   Other error
 *
 */
SLIM_API slim_int slimJilPimObjectStartEnumerateAddressBookItemPeer(slim_opaque in_user_data,
	slim_opaque in_instance_id, slim_opaque in_result_data, slim_opaque *out_iter);

/**
 * Get next addressbookitem from the iterator
 *
 * @param[in] in_user_data         User data
 * @param[in] in_instance_id       Widget instance id
 * @param[in] in_result_data       Application data. It is the fourth argument of TBrowserLib_JSCustomNotifyAsync().
 * @param[inout] inout_iter        Iterator information.
 * @param[out] out_info            Native contact information
 *
 * @retval  SLIM_E_OK             Succeeded
 * @retval  SLIM_E_NOTFOUND       Get last contact
 * @retval  SLIM_E_NOMEM          Insufficient memory (only when TJSCustomString_SetString() failed)
 * @retval  SLIM_E_GENERIC        Other error
 * @retval  SLIM_PEER_E_DENY      Prohibition
 *
 */
SLIM_API slim_int slimJilPimObjectNextAddressBookItemPeer(slim_opaque in_user_data, slim_opaque in_instance_id,
	slim_opaque in_result_data, slim_opaque *inout_iter, TJilAddressBookItemInfo *out_iteminfo);

/**
 * Finalize the iterator
 *
 * @param[in] in_user_data         User data
 * @param[in] in_instance_id       Widget instance id
 * @param[in] in_result_data       Application data. It is the fourth argument of TBrowserLib_JSCustomNotifyAsync().
 * @param[in] in_iter              Iterator information
 *
 */
SLIM_API void slimJilPimObjectEndEnumerateAddressBookItemPeer(slim_opaque in_user_data,
	slim_opaque in_instance_id, slim_opaque in_result_data, slim_opaque in_iter);

/**
 * Get the number of contacts available on the phone  
 *
 * @param[in] in_user_data         User data
 * @param[in] in_instance_id       Widget instance id
 * @param[out] out_numbers         Number of contacts
 *
 * @retval  SLIM_E_OK         Succeeded
 * @retval  SLIM_E_GENERIC    Other error
 * @retval  SLIM_PEER_E_DENY  Prohibition
 *
 */
SLIM_API slim_int slimJilPimObjectGetAddressBookItemsCountPeer(slim_opaque in_user_data,
	slim_opaque in_instance_id, slim_int *out_numbers);

/**
 * Field changes to the addressbookItem will be applied after this method is invoked
 *
 * @param[in] in_user_data         User data
 * @param[in] in_instance_id       Widget instance id
 * @param[out] in_iteminfo         Native contact information
 *
 * @retval  SLIM_E_OK         Succeeded
 * @retval  SLIM_E_NOMEM      Insufficient memory (only when TJSCustomString_SetString() failed)
 * @retval  SLIM_E_GENERIC    Other error
 * @retval  SLIM_PEER_E_DENY  Prohibition
 *
 */
SLIM_API slim_int slimJilAddressBookItemObjectUpdatePeer(slim_opaque in_user_data,
	slim_opaque in_instance_id, TJilAddressBookItemInfo *in_iteminfo);

/**
 * Get the names of available attributes in AddressBookItem Object
 *
 * @param[in] in_user_data         User data
 * @param[in] in_instance_id       Widget instance id
 * @param[out] out_attr_num        the number of names of properties
 * @param[out] out_attr_list       the names of properties
 *
 * @retval  SLIM_E_OK        Succeeded
 * @retval  SLIM_E_GENERIC   Other error
 *
 */
SLIM_API slim_int slimJilAddressBookItemObjectGetAvailableAttributesPeer(slim_opaque in_user_data,
	slim_opaque in_instance_id, slim_int *out_attr_num, TJSCustomString *out_attr_list);

#endif /* SLIM_CONFIG_USE_JIL_ADDRESSBOOKITEM */
#endif /* SLIM_CONFIG_USE_JIL_PIM */

#ifdef SLIM_CONFIG_USE_JIL_CAMERA

#include <slim/widget/widgetplayer/jil/camera/jil_camera_core.h>
/**
 * Lunch Camera
 *
 * @param[in] in_user_data          User data
 * @param[in] in_instance_id        Widget instance ID
 *
 * @retval  SLIM_E_OK                   Succeeded
 * @retval  SLIM_E_GENERIC              Other error
 * @retval  SLIM_E_NOMEM                Insufficient memory
 * @retval  SLIM_PEER_E_DENY            Prohibition
 * @retval  SLIM_PEER_E_BUSY            Illegal state
 *
 * in_user_data is equal to the user data which is passed to
 * Widget_RegisterBuiltinJSCustomProperties().
 */
SLIM_API slim_int slimJilCameraObjectStartPeer(slim_opaque in_user_data, slim_opaque in_instance_id);

/**
 * Terminate Camera
 *
 * @param[in] in_user_data          User data
 * @param[in] in_instance_id        Widget instance ID
 *
 * @retval  SLIM_E_OK                   Succeeded
 * @retval  SLIM_E_GENERIC              Failed
 * @retval  SLIM_E_NOMEM                Insufficient memory
 * @retval  SLIM_PEER_E_DENY            Prohibition
 *
 * in_user_data is equal to the user data which is passed to
 * Widget_RegisterBuiltinJSCustomProperties().
 */
SLIM_API slim_int slimJilCameraObjectStopPeer(slim_opaque in_user_data, slim_opaque in_instance_id);

/**
 * Take a photo
 *
 * @param[in]  in_user_data             User data
 * @param[in]  in_instance_id           Widget instance ID
 * @param[in]  in_low_res	            Degree of resolution
 * @param[out] out_file_name            Name of photo file(full path)
 *
 * @retval  SLIM_E_OK                   Succeeded
 * @retval  SLIM_E_NOMEM                Insufficient memory (only when TJSCustomString_SetString() failed)
 * @retval  SLIM_E_GENERIC              Other error
 * @retval  SLIM_PEER_E_DENY            Prohibition
 * @retval  SLIM_PEER_E_BUSY            Illegal state
 *
 * in_user_data is equal to the user data which is passed to
 * Widget_RegisterBuiltinJSCustomProperties().
 */
SLIM_API slim_int slimJilCameraObjectCaptureImagePeer(slim_opaque in_user_data,
	slim_opaque in_instance_id, slim_bool in_low_res, TJSCustomString *out_file_name);

/**
 * Record a video
 *
 * @param[in]  in_user_data             User data
 * @param[in]  in_instance_id           Widget instance ID
 * @param[in]  in_low_res	            Degree of resolution
 * @param[in]  in_max_duration	        Max time of recording
 * @param[out] out_file_name            Name of video file(full path)
 *
 * @retval  SLIM_E_OK                   Succeeded
 * @retval  SLIM_E_NOMEM                Insufficient memory (only when TJSCustomString_SetString() failed)
 * @retval  SLIM_E_GENERIC              Other error
 * @retval  SLIM_PEER_E_DENY            Prohibition
 * @retval  SLIM_PEER_E_BUSY            Illegal state
 *
 * in_user_data is equal to the user data which is passed to
 * Widget_RegisterBuiltinJSCustomProperties().
 */
SLIM_API slim_int slimJilCameraObjectVideoStartPeer(slim_opaque in_user_data, slim_opaque in_instance_id,
	slim_bool in_low_res, slim_int in_max_duration, TJSCustomString *out_file_name);

/**
 * Stop video recording
 *
 * @param[in]  in_user_data             User data
 * @param[in]  in_instance_id           Widget instance ID
 *
 * in_user_data is equal to the user data which is passed to
 * Widget_RegisterBuiltinJSCustomProperties().
 */
SLIM_API void slimJilCameraObjectVideoStopPeer(slim_opaque in_user_data, slim_opaque in_instance_id);

/**
 * Get Transmission Color
 *
 * @param[in]  in_user_data             User data
 * @param[in]  in_instance_id           Widget instance ID
 * @param[out] out_color                Transmission Color of Camera View
 *
 * in_user_data is equal to the user data which is passed to
 * Widget_RegisterBuiltinJSCustomProperties().
 */
SLIM_API void slimJilCameraObjectGetTransmissionColorPeer(slim_opaque in_user_data, slim_opaque in_instance_id, TColor *out_color);

SLIM_API slim_int TBrowser_JILCameraObjectGetViewPosition(TBrowser *self, TBrowserWindow *in_window, TRect *out_view_rect);

SLIM_API slim_int TBrowser_JILCameraObjectNotifyCaptureResult(TBrowser *self, TBrowserWindow *in_window, slim_char *in_file_name);

SLIM_API void TBrowser_JILCameraObjectNotifyStop(TBrowser *self, TBrowserWindow *in_window);

#endif /* SLIM_CONFIG_USE_JIL_CAMERA */

#endif /* SLIM_CONFIG_USE_JIL_SILVER */

SLIM_END_C_LINKAGE

#endif /* SLIM_JIL_H */
