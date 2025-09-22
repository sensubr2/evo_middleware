/*  ================================================================================================
    Copyright (c) 1995 - 2011 : NDS Limited

    P R O P R I E T A R Y & C O N F I D E N T I A L

    The copyright of this code and related documentation is vested in NDS Limited and may not be 
    used except in accordance with the terms of the license that you have entered into with NDS 
    Limited. Use of this material without an express license from NDS Limited shall be an 
    infringement of copyright and any other intellectual property rights that may be incorporated 
    with this material. This software is intended for internal use only and is supplied "AS-IS" with 
    no other warranty expressed or implied.
    ================================================================================================

    Product Name:       Videoguard DRM
    Component Name:     DRM Agent

    @brief              ??????????? 
                        <After completion, delete the following notes>
                        The description should explain the purpose of the module, for example, what 
                        services are provided. In addition, if appropriate, it may describe how to 
                        use the module.

    ============================================================================================= */

#ifndef H_DRMAGENT
#define H_DRMAGENT

#ifdef __cplusplus
extern "C"
{
#endif

/*
#define ASCII_STRING_MAX_LENGTH	100
#define DRM_MAX_DEVICE_ID_LEN    (ID_LEN*2+1)
*/
#define ID_LEN                   	8
#define DRM_APPLICATION_ID_LENGTH	16  // identifier for NDS_SetApplicationData
#define USERNAME_MAX_LENGTH     	50
#define PASSWORD_MAX_LENGTH     	50
#define FS_PATH_MAX_LENGTH      	256
#define URL_MAX_LENGTH          	256

/* ***  License operation values  *** */
#define NDS_DRM_OPERATION_DOWNLOAD		    1 /* Non real-time file download */
#define NDS_DRM_OPERATION_STREAMING		    2 /* Real-time streaming (with immediate viewing) */
#define NDS_DRM_OPERATION_PLAYBACK		    3 /* Playback of locally stored content */
#define NDS_DRM_OPERATION_RECORDING		    4 /* streaming with simultaneous recording or progressive download */
#define NDS_DRM_MCAST_LOCALIZATION		    5 /* use to support multicast localization */
#define NDS_DRM_MCAST_PLAY_LIVE			    6 /* use to support multicast play (play live) */
#define NDS_DRM_OPERATION_LINEAR		    7 /* use to support linear localization */
#define NDS_DRM_OPERATION_NET_PLAYBACK      8 /* Playback of locally stored content to network device */
#define NDS_DRM_OPERATION_CHECK_PLAYBACK    9 /* Check whether playback of locally stored content to network device is allowed*/
#define NDS_DRM_OPERATION_NET_LIVE          10 /* streaming of live content to network device */
#define NDS_DRM_OPERATION_CHECK_LIVE        11 /* Check whether streaming of live content to network device is allowed*/
#define NDS_DRM_OPERATION_CHECK_RECORD      12 /* Check whether recording of live content is allowed*/
#define NDS_DRM_OPERATION_DOMAIN_EXPORT     13 /* exporting of content to a domain member*/
#define NDS_DRM_OPERATION_RESUME_RECORDING  14 /* append*/
#define NDS_DRM_OPERATION_DOMAIN_IMPORT     15 /* importing of content from a domain member*/
#define NDS_DRM_OPERATION_RB_PLAYBACK       16 /* playback of review buffer*/


/* ***  Function return values  *** */
#define NDS_DRM_OK				0
#define NDS_DRM_FAIL			1
#define NDS_DRM_NOT_SUPPORTED	2	/* requested functionality is not supported */
#define NDS_DRM_NOT_AVAILABLE 	3 	/* license or other object is not available */
#define NDS_DRM_NOT_RUNNING		4	/* This is returned when VGC calls VGV but VGV has is not yet up and running */

#define INVALID_OBJECT_HANDLE 0

/* *** DRM Verifier Initialization functions ***
 *
 * NDS_DrmVerInit - synchronous initialization function.
 * During this stage the Verifier will only use Kernel porting interface.
 * No other functions will be called.
 *
 * NDS_DrmVerRun - Allow Verifier to call any other player function.
 * This function will return immediately. The Verifier will continue in
 * its own context.
 *
 */
int NDS_DrmVerInit ( int reserved );
void NDS_DrmVerRun ( void );
void NDS_DrmVerTerminate ( void );
void NDS_GetVersion (char *version); /*Deprecated*/

/* ***  Content Encoding Type Values  *** */
#define ENC_RIFF_T320		1
#define ENC_AUDIO_FRAMES	2
#define ENC_MP3_AUDIO		3
#define ENC_MPEG_SPTS		4
#define ENC_AES_BULK_WITH_HEADER_INSIDE    	5//AES2CLEAR - for dnx
#define ENC_AES_BULK    	6 //AES2NSA
#define ENC_AES_BULK_WITH_HEADER_INSIDE_TO_NSA	7 //for dnx 

#define STRUCT_VERSION  0
#define STRUCT_LENGTH   25

typedef struct
{
	unsigned char struct_version;					/* 0 for this struct */
	unsigned char length;							/* length of the data after this field */
	unsigned char polarity;							/* 0 for even, 1 for odd*/
	unsigned char iv[16];				            /* IV of the AES CBC */
	unsigned char flags[8];	                        /* misc flags */
} AES_BULK_PARAMS_ST;

//AES_BULK_PARAMS_ST.flags values
#define CUT_TAIL_VAL 0x1

/* *** DRM Verifier - generic prototype for Client Notification Callback ***
 * This callback is called by the DRM Verifier in order to notify its
 * client about any object status change. Client receiving this callback
 * must switch the context and call corresponding status/data retrieval
 * methods of the specified object.
 * The client is not allowed to the context of this callback for calling
 * any DRM Verifier functions or its own functions that may take significant
 * time to process or block. The callback must return immediately.
 */
typedef int NDS_DRM_ClientNotify ( unsigned long obj_handle );

/* *** DRM Verifier - generic Client Notification Callback setting ***
 * NDS_SetObjectClientNotify - Sets callback function that notifies the
 * object owner about any object status change. This function will
 * return NDS_DRM_NOT_SUPPORTED if requested object type does not
 * support client notifications. Otherwise it returns NDS_DRM_OK
 */
int NDS_SetObjectClientNotify (unsigned long obj_handle, NDS_DRM_ClientNotify *pNotify );

/* *** DRM Verifier - generic Client Data setting ***
 * NDS_SetObjectClientData - Associates client specific data
 * with requested object instance.
 */
int NDS_SetObjectClientData ( unsigned long obj_handle, unsigned long value );

/* *** DRM Verifier - generic Client Data retrieval ***
 * NDS_GetObjectClientData - Retrieve client specific data from
 * requested object instance.
 */
int NDS_GetObjectClientData ( unsigned long obj_handle, unsigned long *value );

/* *** DRM Verifier - Associate object instance with a license object ***
 * NDS_AssignLicenseObject - Assigns license object to a content processing
 * object. This could be any type of content processing object requiring
 * the license.
 */
int NDS_AssignLicenseObject ( unsigned long obj_handle, unsigned long license_obj_handle );
int NDS_AssignLicenseIdentifier ( unsigned long obj_handle, unsigned char *lic_identifier, int length);


enum TOKEN_TYPES
{
    DRM_CREDENTIAL_3PARTY_TOKEN = 100,
    DRM_CREDENTIAL_NDS_TOKEN,
    DRM_LICENSE_TOKEN
};

/*
General api to set token for various functionalities.
please note that type DRM_CREDENTIAL_TOKEN replacing the api NDS_SetUserToken
*/
int NDS_SetToken (unsigned long obj_handle, enum TOKEN_TYPES token_type, unsigned char *token, int length);

/* *** DRM Verifier Playback Object Definition ***
 *
 * One Playback Object instance must be created for each playback operation.
 *
 * NDS_CreatePlaybackObject - creates an instance of the playback object.
 *
 * NDS_DestroyPlaybackObject - destroys the instance of the playback object.
 *
 * NDS_GetDisplayProtectionInfo - Retrieves required display protection parameters such as HDCP, CGMS-A ets.
 * Both the protection_flags and the cgmsa_value are defined in the License Definition spec. Here is the snapshot:
 * protection_flags:
 * Bit 0 - =1 Macrovision required (if the drivers or h/w don't support it playback should be terminated)
 *         =0 no Macrovision required.
 * Bit 1 - =1 HDCP required (terminate playback if not established)
 *         =0 no HDCP required
 * Bit 2 - =1 CGMS-A is required (if the drivers or h/w don't support it playback should be terminated)
 *         =0 No CGMS-A activation is required, but if the CGMS-A value is valid, try to turn it on anyway. If failed, keep playing.
 * Bit 3 - =1 ICT - HD output to component output is forbidden
 *         =0 No limitation on HD content
 * Bit 4 - =1 AST - analog output is forbidden
 *         =0 No limitation on analog output.
 * Bits 5-7 reserved and must be 0
 *
 * cgmsa_value:
 * Bit 0-1 contain two bits of CGMS-A value
 * Bit 2 - =1 indicates that the value in bits 0-1 is valid.
 * Bit 3-4 indicate Macrovision value
 * Bit 5 =1 indicates that the Macrovision value in the bits 3-4 is valid.
 *
 * Note: this function must be called only after playback status is indicated that the playback is alled!
 *
 * NDS_GetPlaybackStatus - After Client Notification callback is called, client is expected
 * to call this function (only from its own context) in order to retrieve the latest Playback
 * object status. This function returns status bit flags indicating whether or not
 * the playback operation is allowed as well as some additional error conditions as follows:
 *
 * Bit 0 - =1 indicates that playback is allowed and can be started immediately.
 *         =0 indicates that playback is not allowed. In this case the other bits
 *            or status of the corresponding license object will specify the exact reason for this.
 * Bit 1 - =1 indicates that playback operation was terminated due to security reasons.
 *         =0 indicates that there was no security problems.
 * Bit 2 - =1 indicates that playback operation was terminated by the VG DRM server.
 *         =0 indicates that there was no VG DRM server problems.
 *
 * Bit 30 - =1 indicates that the playback allowed on the small screen only. If the signal
 *             goes to external TV out, the playback shall be terminated or switched to the
 *             back to the small screen.
 *          =0 playback allowed on any screen.
 *
 */
int NDS_CreatePlaybackObject ( unsigned long *obj_handle );
int NDS_DestroyPlaybackObject ( unsigned long obj_handle );
int NDS_GetDisplayProtectionInfo ( unsigned long obj_handle, unsigned char *protection_flags, unsigned char *cgmsa_value );
int NDS_GetPlaybackStatus ( unsigned long obj_handle, unsigned long *status_flags, unsigned long *reserved );

/* *** Content Decryption Function ***
 *
 * NDS_DecryptContentBlock - synchronously decrypts a block of content using security context identified
 * by the playback object handle. The player must notify the verifier about the content encoding type. This operation
 * is performed in the context of the caller. Several "parallel" decryption operations are allowed.
 *
 */
int NDS_DecryptContentBlock   ( unsigned long playback_obj_handle, unsigned long encoding_type, unsigned char *content_block, int content_block_length );
//temporary name till SDK will be ready to change original name 
int NDS_DecryptContentBlockEx ( unsigned long playback_obj_handle, unsigned long encoding_type, unsigned char *content_block, int content_block_length, void *params );


/* *** DRM Verifier Localization Object Definition ***
 *
 * One Localization object must be created for any content download process.
 *
 * NDS_CreateLocalizationObject - creates an instance of the localization object.
 *
 * NDS_DestroyLocalizationObject - destroys the instance of the localization object.
 *
 * NDS_GetLocalizationStatus - After Client Notification callback is called, client is expected
 * to call this function (only from its own context) in order to retrieve the latest localization
 * object status. This function returns status bit flags indicating whether or not
 * the localization operation is allowed as well as some additional error conditions as follows:
 *
 * Bit 0 - =1 indicates that localization is allowed and can be started immediately.
 *         =0 indicates that localization is not allowed. In this case the other bits
 *            or status of the corresponding license object will specify the exact reason for this.
 * Bit 1 - =1 indicates that localization operation was terminated due to security reasons.
 *         =0 indicates that there was no security problems.
 * Bit 2 - =1 indicates that localization operation was terminated by the VG DRM server.
 *         =0 indicates that there was no VG DRM server problems.
 * Bit 3 - =1 indicates that localization object awaits input data (may appear if input is protected by CA system)
 *         =0 this bit is not relevant in the status.
 * Bit 4 - =1 indicates that there is no need to re-encrypt the content.
 *			0 indicates that the content should be sent to re-encryption.
 * Bit 5 - =1 indicates that there is missing key for current chunks
 *			0 indicates that there is a key for curreny chunks
 *
 * NDS_SetLocalizationCompleteClient - sets additional callback for notification about
 * the completion of re-encryption of the block. The callback type is NDS_DRM_LocalizationComplete.
 *
 */
typedef int NDS_DRM_LocalizationComplete ( unsigned long obj_handle, unsigned char *content_block, int content_block_length );

int NDS_CreateLocalizationObject ( unsigned long *obj_handle );
int NDS_DestroyLocalizationObject ( unsigned long obj_handle );
int NDS_SetLocalizationCompleteClient ( unsigned long obj_handle, NDS_DRM_LocalizationComplete *pComplete );
int NDS_GetLocalizationStatus ( unsigned long obj_handle, unsigned long *status_flags, unsigned long *reserved );

/* *** Content Re-encryption Function ***
 *
 * NDS_LocalizeContentBlock - re-encrypts a block of content using security context identified
 * by the localization object handle. The download manager must notify the verifier about the content encoding type.
 * This operation is performed asynchronously (in verifier's own context). The download manager is notified when
 * the processing of each chunk/request is finished. Several "parallel" re-encryption operations are allowed.
 *
 */
/*
get the header size of localization content block
*/
unsigned long NDS_GetLocalizationCBHeaderSize (void);
int NDS_LocalizeContentBlock ( unsigned long localization_obj_handle, unsigned long encoding_type, unsigned char *content_block, int content_block_length, void *params );


/* *** DRM Verifier License Object Definition ***
 *
 * One License Object instance must be created for each content processing object.
 *
 * NDS_CreateLicenseObject - creates an instance of the license object.
 *
 * NDS_DestroyLicenseObject - destroys the instance of the license object.
 *
 * NDS_SetAssetId - supplies the asset ID for which this license operation will be performed.
 * Client must always set the asset ID. It is not allowed to call NDS_PrepareLicense before
 * the asset ID is set. The format of the asset ID is ASCIIZ string. Maximum size of this
 * string is TBD.
 *
 * NDS_SetOperation - defines operation for which the license will be prepared/obtained. This
 * call is mandatory similarly to NDS_SetAssetId.
 *
 * NDS_AssignSessionObject - assigns session object to this license object for the cases
 * where the license object requires communication with the VG DRM Server.
 *
 * NDS_SetOfferInfo - supplies offer specific information for required asset. The order of
 * setting of asset ID and offer info is not important. The offer info is not always required,
 * but if offer info is required it must be set before NDS_PrepareLicense call. The offer info is
 * usually required during first server interaction which is the download. The offer info
 * is binary field and therefore this function contains the length parameter. (In our case this field
 * contains FECM of HFECM).
 *
 * NDS_SetLocalLicense - supplies content license that was locally stored after last
 * VG DRM server communication. Usually this function is used when creating license for playback.
 *
 * NDS_PrepareLicense - causes DRM verifier to process or to obtain the license. If local license
 * (described above) was previously set, the DRM verifier will process the local license. Otherwise
 * DRM Verifier will attempt to obtain the license from the VG DRM Server. Obviously client must assign
 * the session object before it happens, otherwise an error will be returned (by client notification callback).
 * If processing of the local license
 *
 * NDS_GetLicenseStatus - After Client Notification callback is called, client is expected
 * to call this function (only from its own context) in order to retrieve the latest license
 * object status. This function returns status bit flags indicating whether or not
 * the license is ready as well as some additional error conditions as follows:
 *
 * Bit 0 - =1 indicates that license is ready for requested operation. This means that
 *            this license object can be associated with content processing object.
 *         =0 indicates that license is not ready. In this case the other bits
 *            specify the exact reason for this.
 * Bit 1 - =1 indicates that the localization is not allowed because security device
 *            is not present.
 *         =0 shows that no error case is caused by the security device. This does not
 *            mean that the device is present, but may also mean that the device was
 *            not needed for this playback request.
 * Bit 2 - =1 indicates that the security device (or subscriber) is not entitled for this specific
 *            content.
 *         =0 shows that no error case is caused by the security device entitlement.
 * Bit 3 - =1 indicates that the content entitlement has expired.
 *         =0 shows that there was no expiration date problem.
 * Bit 4 - =1 indicates that the security device is not suitable (paired) for this
 *            player/PC device.
 *            8/8/10 Tomer A. : securiy device can be the sdlls - so major version change in drm should raise such error
 *         =0 shows that there was no pairing problem.
 * Bit 5 - =1 indicates that secure VG DRM server communication is required in order to perform
 *            this operation. But the session object either not set or not properly setup for
 *            this. Client must consult the status of the session object for more details.
 *         =0 shows that no error case is caused by the session object.
 * Bit 6 - =1 indicates that server communication can't be performed due to connection problem.
 *         =0 shows that no error case is caused by the communication.
 * Bit 7 - =1 indicates that server can't response to request due to internal error.
 *         =0 shows that no error case is caused by the server.
 * Bit 8 - =1 License object is exhausted. Used on M-CAST (CA protected) systems. Indicates that
 *            application must create a new one before the next event starts. No license updates
 *            will be provided via this object.
 *         =0 No specific action should be taken by the application.
 * Bit 9 - =1 Indicates that the CA system used for protection of the input content does not allow
 *            content descrambling (apparently due to luck of the entitlement. Consult with the CA
 *            system for more information. (Deatils later, but the license object handle can be passed
 *            to the VGC as the CP handle in order to retrieve the CA properties).
 *         =0 No problem was arisen by the CA system. However, if the contect is protected by CA,
 *            the application may still consult with VGC about the CA properties.
 * Bit 10- =1 DRM Verifier was unable to launch an SDLL.
 *         =0 No problem caused by SDLL launch was found.
 * Bit 11- =1 DRM Server refused to generate Sdll
 *         =0 No problem caused by sdll creation.
 * Bit 12- =1 Sdll session expired.
 *         =0 No problem of sdll session raised .
 * Bit 13- =1 Indicate that a message fail while send to VgKey, or internal error in VgKey
		   =0 No problem of messaging to/from VgKey.
 * Bit 24- =1 Indicate that domain restrictions prevent exporting the content to the required device
 *            (I.e. this device is not in the domain)
 * Bit 25- =1 Indicate that CCI bit definition prevent exporting this contnet.

 * NDS_GetLocalLicenseLength - returns the length of local license that has to be stored by the
 * application alongside with the content itself.
 *
 * NDS_GetLocalLicense - returns the local license (in binary buffer form).
 *
 * NDS_GetContentRequestTicketLength - returns the length of content request ticket (see below).
 *
 * NDS_GetContentRequestTicket - returns content request ticket needed by the client in order to request
 * the content (or content access info such as URL) from content delivery system.
 *
 */

#define DRM_TEMPLATE_ID_TYPE_INVALID      (-1)
#define DRM_TEMPLATE_ID_TYPE_TEMPLATE     0
#define DRM_TEMPLATE_ID_TYPE_CHANNEL      1
#define DRM_TEMPLATE_ID_TYPE_DVB_TRIPLET  2
#define DRM_TEMPLATE_ID_TYPE_CA_SERVICE	  3

#define DRM_LICENSE_EVEN_POLARITY 0x01
#define DRM_LICENSE_ODD_POLARITY  0x02

enum
{
    DRM_PACKAGE_TYPE_NSA = 0x01,
    DRM_PACKAGE_TYPE_DES_ECB,
    DRM_PACKAGE_TYPE_AES_ECB,
    DRM_PACKAGE_TYPE_AES_CBC,
    DRM_PACKAGE_TYPE_AES_CBC_BULK,
    DRM_PACKAGE_TYPE_AES_ECB_BULK
};

#define DRM_LOCAL_KEY_TYPE_PLAIN      1
#define DRM_LOCAL_KEY_TYPE_3RD_PARTY  2
#define DRM_LOCAL_KEY_TYPE_VGS        3

int NDS_CreateLicenseObject ( unsigned long *obj_handle );
int NDS_DestroyLicenseObject ( unsigned long obj_handle );
int NDS_GetLicenseStatus ( unsigned long obj_handle, unsigned long *status_flags, unsigned long *reserved );
int NDS_AssignSessionObject ( unsigned long obj_handle, unsigned long session_obj_handle );
int NDS_AssignDeviceObject ( unsigned long obj_handle, unsigned long device_obj_handle );
int NDS_SetAssetId ( unsigned long obj_handle, unsigned char *asset_id );
int NDS_SetOperation ( unsigned long obj_handle, int operation );
int NDS_SetTemplateId 				( unsigned long obj_handle, unsigned long id_type, unsigned long template_id );  //TemplateId used to decide which license template to use
int NDS_SetExpirationDate 			( unsigned long obj_handle, unsigned long exp_date );
int NDS_SetPackageType 				( unsigned long obj_handle, unsigned char pack_type );  //is the encryption type , currently use 5
int NDS_SetLocalKey 				( unsigned long obj_handle, unsigned char polarity_flags, unsigned char type, unsigned char *key, int length );
int NDS_SetDisplayProtectionInfo 	( unsigned long obj_handle, unsigned char protection_flags, unsigned char cgmsa_value );
int NDS_SetBusinessRules 			( unsigned long obj_handle, unsigned char *buf, int length );

/*
Description: set the digital protection info (i.e. DTCP) into the license.
Parameters:
In:		obj_handle - handle of a license object
		cci_value -	 Bits 0-1 indicate CCI value.
				     Bit 7 – if set, the CCI value in the first two bits is valid.
					 Other bits are reserved and must be zero.
	    dtcp_desc -  raw DTCP descriptor. If not NULL, length is 2 bytes (as DTCP spec). If this descriptor exist, cci_value is ignored.
		dtcp_cmi_desc - raw DTCP+ descriptor.
		dtcp_cmi_desc_len - length of DTCP+ descriptor
Out:	None.
*/
int NDS_SetDigitalProtectionInfo (unsigned long  obj_handle, 
								  unsigned char  cci_value,
								  unsigned char* dtcp_desc,
								  unsigned char* dtcp_cmi_desc,
								  int            dtcp_cmi_desc_len );
/*
Description: set the parental rating into the license. This value is not forced by DRM. It is exposed in the XML which can be retrieved by calling NDS_GetBusinessRules.
Parameters:
In:		obj_handle - handle of a license object
parental_rating - Integer values of the parental rating. can vary from one project to another.
Out:	None.
*/
int NDS_SetParentalRating(unsigned long obj_handle, unsigned long parental_rating);
/*
Description: Add a 3rd party tag in the business rules XML. This XML can be retrieved by calling NDS_GetBusinessRules
Parameters:
In:		obj_handle - handle of a license object
data - null-terminated ASCII or ASCIIZ string.
application_identifier - null-terminated ASCII or ASCIIZ string identifying the blob owner. 
This can be used to retrieve the exact blob from the business rules XML.
Out:	None.
*/
int NDS_SetApplicationData(unsigned long obj_handle, const char* data, char application_identifier[DRM_APPLICATION_ID_LENGTH]);

int NDS_SetOfferInfo ( unsigned long obj_handle, unsigned char *offer_packet, int pack_length );
int NDS_PrepareLicense ( unsigned long obj_handle );
int NDS_SetLocalLicense ( unsigned long obj_handle, unsigned char *local_license, int length );
int NDS_GetLocalLicenseLength ( unsigned long obj_handle, int *length );
int NDS_GetLocalLicense ( unsigned long obj_handle, unsigned char *buf, int length );
int NDS_GetContentRequestTicketLength ( unsigned long obj_handle, int *length );
int NDS_GetContentRequestTicket ( unsigned long obj_handle, unsigned char *buf, int length );
int NDS_GetBusinessRulesLength ( unsigned long obj_handle, int *length );
int NDS_GetBusinessRules ( unsigned long obj_handle, unsigned char *buf, int length );
int NDS_GetExpirationDate ( unsigned long obj_handle, unsigned long* exp_date );
int NDS_GetPackageType ( unsigned long obj_handle, unsigned char *pack_type );
int NDS_GetLocalKeyProperties ( unsigned long obj_handle, int* count, unsigned char* type, int* length);
int NDS_GetLocalKey ( unsigned long obj_handle, int index, unsigned char *polarity_flags, unsigned char *key, int length );
int NDS_GetDisplayProtectionInfo ( unsigned long obj_handle, unsigned char *protection_flags, unsigned char *cgmsa_value );
/*
Description: get the digital protection info (i.e. DTCP) into the license.
Parameters:
In:		obj_handle - handle of a license object
Out:	cci_value -  same as  NDS_SetDigitalProtectionInfo
		dtcp_desc -  raw DTCP descriptor. If this descriptor exist, cci_value should not be valid.
		dtcp_desc_len - Can be 0 or 2, nothing else.
		dtcp_cmi_desc - raw DTCP+ descriptor.
		dtcp_cmi_desc_len - length of DTCP+ descriptor
*/
int NDS_GetDigitalProtectionInfo (unsigned long  obj_handle, 
								  unsigned char* cci_value,
								  unsigned char* dtcp_desc,
								  int*           dtcp_desc_len,
								  unsigned char* dtcp_cmi_desc,
								  int*           dtcp_cmi_desc_len );

int NDS_GetBaseUrlLength ( unsigned long obj_handle, int *length );
int NDS_GetBaseUrl ( unsigned long obj_handle, unsigned char *buf, int length );
int NDS_GetMaterialIdLength ( unsigned long obj_handle, int *length );
int NDS_GetMaterialId ( unsigned long obj_handle, unsigned char *buf, int length );
//the base url use as input of cdn url string to concurrency server
int NDS_SetBaseUrl ( unsigned long lic_handle, unsigned char *buf, int length );
//cdn token is output from concurrency server
int NDS_GetCDNTokenLength ( unsigned long lic_handle, int *length );
int NDS_GetCDNToken ( unsigned long lic_handle, unsigned char *buf, int length );

#define NDS_DRM_LICENSE_IDENTIFIER_LEN	32
#define NDS_DRM_SUBLICENSE_INDEX_LEN	32

int NDS_GetLicenseIdentifier ( unsigned long obj_handle, unsigned char *Identifier, int* length);

#define DRM_CONTENT_HEADER_MAX_LEN  64
#define DRM_ENCRYPT_REQUEST         1
#define DRM_DECRYPT_REQUEST         2
int NDS_GetSessionContentKey(unsigned long obj_handle, unsigned char request_type,
                             unsigned char* header, unsigned int* header_len, unsigned char content_key[16]);


/* *** DRM Verifier User Credentials Object Definition ***
 *
 * This object is for secure storage of User Name and Password information.
 * This object does not provide any client notifications and therefore
 * the client notification callback shall not be set. This object also allows client
 * to get the unique user ID string. Note, in the systems where the user name and
 * password are required, they must be set before reading the ID, otherwise this
 * function will fail.
 *
 * NDS_CreateUserCredentialsObject - creates an instance of the user credentials object.
 *
 * NDS_DestroyUserCredentialsObject - destroys the instance of the user credentials object.
 *
 * NDS_SetUserName - supplies user name parameter in ASCIIZ form.
 *
 * NDS_SetUserPassword - supplies user name parameter in ASCIIZ form.
 *
 * NDS_GetUserUniqueIdLength - return the length of the unique user ID property.
 *
 * NDS_GetUserUniqueId - returns the unique user ID in ASCIIZ form.
 *
 */

//AUTH_TYPE for NDS_SetAuthenticationType

#define AUTH_TYPE_USERNAME 0x01
#define AUTH_TYPE_PASSWORD 0x02
#define AUTH_TYPE_TOKEN    0x04
#define AUTH_TYPE_CHIP_ID  0x08

int NDS_CreateUserCredentialsObject ( unsigned long *obj_handle );
int NDS_DestroyUserCredentialsObject ( unsigned long obj_handle );
int NDS_SetAuthenticationType ( unsigned long obj_handle, unsigned long auth_type, unsigned long *reserved );
int NDS_SetUserName ( unsigned long obj_handle, unsigned char *user_name );
int NDS_SetUserPassword ( unsigned long obj_handle, unsigned char *user_pwd );
//int NDS_SetUserToken(unsigned long obj_handle, unsigned char *token, int length);  -- deprecated - used NDS_SetTokn instead


/* *** DRM Verifier Server Session Object Definition ***
 *
 * This object maintains secure session with VG DRM Server.
 *
 * NDS_CreateSessionObject - creates an instance of the session object.
 *
 * NDS_DestroySessionObject - destroys the instance of the session object.
 *
 * NDS_JoinRunningSession - causes DRM verifier to find and "join" previously opened
 * secure session with the VG DRM server. Client notification callback will be called
 * when it is done.
 *
 * NDS_SetOperation - defines operation for which the license will be prepared/obtained. This
 * call is mandatory similarly to NDS_SetAssetId.
 *
 * NDS_AssignCredentialsObject - assigns the credentials object for this session establishment.
 *
 * NDS_ConnectToServer - causes DRM verifier to connect to VG DRM server using user credentials
 * from the corresponding object. This call is mutual exclusive with NDS_JoinRunningSession on
 * the same object instance.
 *
 * NDS_GetSessionId - returns unique session ID to the client.
 *
 * NDS_GetSignatureLength - return the length of the signature field for the case where client may
 * need to sign proprietary message.
 *
 * NDS_SignServerRequest - appends a signature to the end of required data buffer. The buffer must
 * be big enough for this. The length of the signature is returned by the previous function
 *
 * NDS_GetSessionStatus - After Client Notification callback is called, client is expected
 * to call this function (only from its own context) in order to retrieve the latest session
 * object status. This function returns status bit flags indicating whether or not
 * the session is ready as well as some additional error conditions as follows:
 *
 * Bit 0 - =1 indicates that the session is successfully established. This means that
 *            this session object can be associated with a license object.
 *         =0 indicates that session establishment or joining has failed. In this case the other bits
 *            specify the exact reason for this.
 * Bit 1 - =1 indicates that the user credentials object is not assigned or not setup properly.
 *         =0 shows that no error case is caused by the credentials object.
 * Bit 2 - =1 indicates that server communication can't be performed due to connection problem.
 *         =0 shows that no error case is caused by the communication.
 * Bit 3 - =1 indicates that session establishment has failed due to invalid user credentials.
 *         =0 shows that no error case is caused by the credentials.credentials
 * Bit 4 - =1 indicates that session can't be established without the security device, which is not
 *            found or malfunctioning.
 *         =0 shows that no error case is caused by the security device.
 * Bit 5 - =1 indicate that DRMS found problem with current device ( like device not found )
 * Bit 6 - =1 indicate that DRMS found that number of devices exceed
 */
int NDS_CreateSessionObject ( unsigned long *obj_handle );
int NDS_DestroySessionObject ( unsigned long obj_handle );
int NDS_JoinRunningSession ( unsigned long obj_handle, unsigned char connection_type );
int NDS_AssignCredentialsObject ( unsigned long obj_handle, unsigned long credentials_obj_handle );
int NDS_ConnectToServer ( unsigned long obj_handle );
int NDS_ReconnectToServer ( unsigned long obj_handle );
int NDS_GetSessionStatus ( unsigned long obj_handle, unsigned long *status_flags, unsigned long *reserved );
int NDS_GetSessionId ( unsigned long obj_handle, unsigned long *session_id );
int NDS_GetUserUniqueIdLength ( unsigned long obj_handle, int *length );
int NDS_GetUserUniqueId ( unsigned long obj_handle, unsigned char *buf, int length );

/*
Description: Get the length of the additional T051 headers that will be generated on message protection. client should call this before calling NDS_ProtectHttpForwardRequest in order to know how mach to allocate for the header parameter.
Parameters:
In: obj_handle - handle of the session object
    body_len - length of the request body
    url_len - length of the target (I.e. application server) URL
Out: headers_len
*/
int NDS_GetHttpForwardRequestHeaderLen(unsigned long obj_handle, unsigned long body_len, unsigned long url_len, unsigned long* headers_len);
/*
Description: Protect (Encrypt or sign) message using DRM SAC keys. Message will be encrypted unless there is no body. in such case the target_url will be signed along with other headers.
Current assumption: After each call to NDS_ProtectHttpForwardRequest there should be the corresponding call to NDS_RecoverHttpForwardRequest,
					without another call to NDS_ProtectHttpForwardRequest in between!!
Parameters:
In: obj_handle - handle of the session object
    body - request body. If no body exist (I.e. GET methode) body_len must be zero.
    body_len - length of the request body
    target_url - NULL terminated string containing the application server URL
Out: headers - NULL terminated string in the HTTP headers structure (I.e. \r\n between headers) including T051 additional headers. Clinet should add those headers tothe request on send.
*/
int NDS_ProtectHttpForwardRequest(unsigned long obj_handle, unsigned char* body, unsigned long body_len, char* target_url, char* headers);
/*
Description: recover (decrypt or check signature) message using DRM SAC keys.
Current assumption: After each call to NDS_ProtectHttpForwardRequest there should be the corresponding call to NDS_RecoverHttpForwardRequest,
					without another call to NDS_ProtectHttpForwardRequest in between!!
Parameters:
In: obj_handle - handle of the session object
    body - response body.
    headers - NULL terminated string in the HTTP headers structure (I.e. \r\n between headers) it should include all received headers, including status and other standard headers.
In, out:
    body_len - length of the request body. body length may be shorten by DRMA.

Note:
    NDS_RecoverHttpForwardRequest should be called even if response status is other then HTTP 200.
    If status is HTTP 401, DRMA will try to renew the SAC.
*/
int NDS_RecoverHttpForwardRequest(unsigned long obj_handle, unsigned char* body, unsigned long* body_len, char* headers,int http_status);

//can't set type to 0 not allowed
#define INVALID_CONNECTION_TYPE		   0U
#define DEFAULT_CONNECTION_TYPE		   1U//main connection for sac1 & all sdlls request
#define LINEAR_CONNECTION_TYPE		   2U//use for linear license
#define HOME_NETWORK_CONNECTION_TYPE   3U
#define PRIVATE_CONNECTION_TYPE        4U
#define CONCURRENCY_CONNECTION_TYPE    5U
#define DTCPIP_CONNECTION_TYPE         6U
#define PERIODICALLY_REQ_CONNECTION_TYPE 7U //use for drm periodically requests tiers,loc session ( sac2? )
#define VOD_CONNECTION_TYPE		        8U //use for vod license
#define MAX_RESERVED_CONNECTION_TYPE   0x2F

/*
Note:
    NDS_SetConnectionProperties can be called for different types, even if the types are not relevant to the
	project.  Override will happen only if the function is called twice with same connection_type.
*/
int NDS_SetConnectionProperties ( unsigned long obj_handle, unsigned char connection_type, char *host, unsigned short port, char *target_server );
int NDS_GetConnectionProperties ( unsigned long obj_handle, char host[URL_MAX_LENGTH], unsigned short *port, char target_server[URL_MAX_LENGTH] );


int NDS_GetSignatureLength ( unsigned long obj_handle, int *sig_length );
int NDS_SignServerRequest ( unsigned long obj_handle, unsigned char *data, int data_length );


/* *** DRM Verifier domain device Object Definition ***
*
* This object maintains information about network device.
*
* NDS_CreateDeviceObject - creates an instance of the device object.
*
* NDS_DestroyDeviceObject - destroys the instance of the device object.
*
* NDS_SetDeviceId - supplies device id parameter in ASCIIZ form. After setting the device ID,
*                   the DRMM check if this device is a member of the domain. once the check finish,
*                   it call the callback routine.
*
* NDS_AssignDevice - assign one of the domain devices to this device object by supplies IP address in ASCIIZ form.
*                    DRMM try to associate this IP with MAC address. If IP is not found in the NAT OR device is not
*                    in domain list OR MAC address was not assigned yet, error is returned.
*
* NDS_GetDeviceStatus - After Client Notification callback is called, client is expected
* to call this function (only from its own context) in order to retrieve the latest device
* object status. This function returns status bit flags indicating whether or not
* the device is part of the domain as well as some additional error conditions as follows:
*
* Bit 0 - =1 indicates that the device is part of the domain.
*         =0 indicates that error occurred. In this case the other bits
*            specify the exact reason for this.
* Bit 1 - =1 indicates that the device is not part of the domain.
*/

enum
{
    DRM_DEVICE_LINK_TYPE_UNKNOWN = -1,
    DRM_DEVICE_LINK_TYPE_CLEAR,
    DRM_DEVICE_LINK_TYPE_DRM,
    DRM_DEVICE_LINK_TYPE_DTCP,
};

int NDS_CreateDeviceObject ( unsigned long *obj_handle );
int NDS_DestroyDeviceObject ( unsigned long obj_handle );
int NDS_SetDeviceId ( unsigned long obj_handle, unsigned char device_id[ID_LEN] );
int NDS_GetDeviceStatus ( unsigned long obj_handle, unsigned long *status_flags, unsigned long *reserved );
int NDS_GetDeviceLinkType( unsigned long obj_handle, unsigned long *link_type);

/*
	SetStreamInfo - set all relevant information to relevant license object .
	the info will get in descriptor structure:(Per pid)

	tag    (1)		0x31
	length (2)
	stream type (1)
	stream pid	(2)
	ecm pid		(2)
	ecm_private_data_len (1)
	ecm_private_data (var)

*/
int NDS_SetStreamInfo ( unsigned long obj_handle, unsigned char *info, int length );


int NDS_SetCaInfo ( unsigned long obj_handle,  unsigned char *info, int length );


/* *** DRM Maintenance Object Definition ***
 *
 * This object provides various information to the applications.
 * Every time when "significant" information changes DRM agent calls the notification function (if set).
 * It this case application may query all necessary information as at the object creation time.
 */
int NDS_CreateMaintenanceObject ( unsigned long *obj_handle );
int NDS_DestroyMaintenanceObject ( unsigned long obj_handle );
/*
 * NDS_GetMaintenanceStatus :
 * Bit 0 - TBD
 * Bit 1 - indicate Sdll folder is ready to use ( found minimum required Sdlls to run )
 * Bit 2 - indicate registration tsp to found key fail
 * Bit 3 - indicate that on-line connection required (create and connect session ) to complete any process.
 * Bit 4 - indicate that there is a hardware or software changes.
 * Bit 5 - indicate that DRMS return any error that can be found in the "reserved" parameter
 */
int NDS_GetMaintenanceStatus ( unsigned long obj_handle, unsigned long *status_flags, unsigned long *reserved );
//send in one string all components and versions (e.g "DRMAgent/1.0;OtherComponent/2.0")
int NDS_GetAllVersions ( unsigned long obj_handle, char *all_versions, int *length );
/*
all Getter/Setter functions below - can set to INVALID_OBJECT_HANDLE in the handle parameter ( 0 - INVALID_OBJECT_HANDLE )
*/
int NDS_SetConfigurationPath( unsigned long obj_handle, char *path, unsigned long *reserved );
int NDS_SetSecurityHandle(unsigned long obj_handle, void* sec_handle);
int NDS_GetDrmAgentVersion ( unsigned long obj_handle, unsigned long *major_version, unsigned long *minor_version );
int NDS_GetDrmAgentVersionString ( unsigned long obj_handle, char version_string[256] );
int NDS_GetSecureTime(unsigned long obj_handle, unsigned long* sec_time);

int NDS_SetCaCasId ( unsigned long obj_handle, unsigned short casid );// for BPC
int NDS_GetCaCasId ( unsigned long obj_handle, unsigned short *casid );//for CPC
/* Directory for the SDLLs (localization and viewing) without the"\" at the end. */
int NDS_SetWorkingPath ( unsigned long obj_handle, char *sdll_dir_name );
/* Signature file full name */
int NDS_SetSignatureFileName ( unsigned long obj_handle, char *tsp_signature_file_name );
int NDS_GetVgsPubId ( unsigned long obj_handle, unsigned char pub_id[8], unsigned long *chip_model_id );
int NDS_SetVirtualEnvPointers ( unsigned long obj_handle, void* jvmPointer , void* javaObject );
/*obsolete: do not use!*/
int NDS_SetTcpPort ( unsigned long obj_handle, unsigned short port);
int NDS_SetListenerProperties(unsigned long obj_handle, unsigned char connection_type, char* ip_address, unsigned short port);


// Maintenance Operations
#define MANUAL_REFRESH_TIERS	1
#define MANUAL_DEACTIVATION     2
#define MANUAL_FULL_DEACTIVATION 3
int NDS_RequestMaintenanceOperation ( unsigned long obj_handle, unsigned long operation, unsigned long *reserved );

#define DLL_TSP_TYPE			0x01
#define DLL_LOCALIZER_TYPE		0x02

int NDS_SetDllFullPath ( unsigned long obj_handle, int dll_type, char *dll_full_path );

/* *** DRM Key Object Definition ***
 *
 * NDS_GetVgKeyStatus :
 * 0 - indicates no key is in
 * 1 - card inserted
 * 2 - card removed
 * 3 - card initializing
 * 4 - card failure ( i.e. card recognized but not communicate )
 * 5 - card invalid ( i.e. wrong card )
 * 6 - card ready
 */
int NDS_CreateVgKeyObject ( unsigned long *obj_handle );
int NDS_DestroyVgKeyObject ( unsigned long obj_handle );
int NDS_GetVgKeyStatus ( unsigned long obj_handle, unsigned long *status, unsigned long *reserved );
int NDS_GetVgKeyId ( unsigned long obj_handle, unsigned long *key_id );

/* Security and Robustness rules related functions: */

/* Stack depth variation function. See robustness rules document for more info. */
typedef int DISPATCH_MSG ( void *msg );
int NDS_DrmDispatchMessage ( void *msg, DISPATCH_MSG *func );

/* Random Generation Functions */
unsigned long NDS_DrmGetRandomNumber ( void );
void NDS_DrmGetRandomBuffer ( unsigned char buf[16] );
void NDS_DrmCorruptBuffer ( unsigned char *buf, int buf_length );

int NDS_SetDeviceName ( unsigned long obj_handle, char *device_name );// device name should be ascii no longer then 255!
int NDS_GetDeviceId ( unsigned long obj_handle, unsigned char device_id[ID_LEN] );
int NDS_GetDomainId ( unsigned long obj_handle, unsigned char domain_id[ID_LEN] );
int NDS_GetDeviceType ( unsigned long obj_handle, unsigned long *device_type );
int NDS_SetDomainId ( unsigned long obj_handle, unsigned char domain_id[ID_LEN] );

/*Player*/
int NDS_SetLicenseIdentifierRef(unsigned long ref_handle, unsigned char* token, unsigned long token_len);
int NDS_RemoveLicenseIdentifierRef(unsigned long ref_handle);
/*application*/
int NDS_CreateLicenseObjectByRef(unsigned long ref_handle, unsigned long* obj_handle);
/*bridge*/
int NDS_CreateLicenseObjectByIdentifier(unsigned char* identifier, unsigned long identifier_len, unsigned long* obj_handle);

/* *** Proximity Check Function ***
*
* Perform proximity check. 
* The function should be called after server IP was configured (via NDS_SetConnectionProperties) and physical connection 
* is available. This call is non-blocking and the check is made asynchronously. When processing is finished, 
* DRMA will call the object notification routine set via NDS_SetObjectClientNotify.
*
* Warning: Calling this function before notification has been received will result in unspecified behavior.
*/
int NDS_PerformProximityCheck ( unsigned long obj_handle );

#define DEVCIE_PROPERTIES_STR_MAX_LEN    128
/*
Description: use to read the properties string of the device.
Parameters:
In:		obj_handle - handle of a maintenance object. can be INVALID_OBJECT_HANDLE
Out:	properties_str - null-terminated ASCII or ASCIIZ containing the device properties string.
*/
int NDS_GetDevicePropertiesStr(unsigned long obj_handle, char* properties_str);
/*
Description: use to validate the properties string of an other device.
Parameters:
In:		obj_handle - handle of a maintenance object. can be INVALID_HANDLE
		properties_str - null-terminated ASCII or ASCIIZ containing the other device properties string.
Out:	status_flags is a bit map as follows:
		Bit 0 - =1 indicates that the device that this string belongs to and this device can create secure channel between them.
				=0 indicates that error occurred. In this case the other bits
					specify the exact reason for this.
		Bit 1 - =1 indicates that the device is not part of the same domain as the other device.
		Bit 2 - =1 indicates that the other device is not yet activated. */
int NDS_CheckDevicePropertiesStr(unsigned long obj_handle, char* properties_str, unsigned long* status_flags);
/*
Description: use to read the properties string of the device at the other side of the session. used with HN sessions only.
Parameters:
In:		obj_handle - handle of the HN session object
Out:	properties_str - null-terminated ASCII or ASCIIZ containing the device properties string of the peer on the other side of the session.
*/
int NDS_GetPeerPropertiesStr(unsigned long obj_handle, char* properties_str);
/*
Description: used to join a session with specific ID. mainly used with HN session that was created by other side.
Parameters:
In:		obj_handle - handle of the session object
		connection_type - type of the connection this session should use.
		session_id - ID of existing session this object should join.
Out:	None.
*/
int NDS_JoinRunningSessionById(unsigned long obj_handle, unsigned char connection_type, unsigned long session_id);

enum STATUS_INFO_FORMATS
{
	DRM_STATUS_INFO_BINARY = 200,
	DRM_STATUS_INFO_XML
};
/*
Description: used to get additional status information length.
Parameters:
In: obj_handle - handle of the object. this can be every object
	format - format of the required additional. can be of type STATUS_INFO_FORMATS.
Out: info_len - Length of the additional information 
*/
int NDS_GetAdditionalStatusInfoLength(unsigned long obj_handle, unsigned char format, int* info_len);

/*
Description: used to get additional status information.
Parameters:
In: obj_handle - handle of the object. this can be every object
	info_len - length of the allocated buffer.
	format - format of the required additional. can be of type STATUS_INFO_FORMATS.
Out: info - buffer allocated by caller to contain the additional information. it's length should be retrieved by calling NDS_GetAdditionalStatusInfoLength.
*/
int NDS_GetAdditionalStatusInfo(unsigned long obj_handle, unsigned char format, unsigned char* info, int info_len);

/*
Description: used to get current sub-license index. Used on license creation process. should be called if notification for new license arrived.  

Parameters:
In: obj_handle - handle of the license object
Out: index - index of current sub-license. Max length is NDS_DRM_SUBLICENSE_INDEX_LEN.
	 length - actual length of the index blob
*/
int NDS_GetSublicenseIndex(unsigned long obj_handle, unsigned char* index, unsigned long* length);

/*
Description: used to set current sub-license index. Used on license processing (for playback). 
Parameters:
In: obj_handle - handle of the license object
	index - index of current sub-license.
	length -  length of the index blob
Out: None
*/
int NDS_SetSublicenseIndex(unsigned long obj_handle, unsigned char* index, unsigned long length);

/* 
Description: Assigns license object to a content processing object using the license identifier (retrieved by calling NDS_GetLicenseIdentifier). 
This could be any type of content processing object requiring the license.
Parameters:
In: obj_handle - handle of the content processing object
lic_identifier - license identifier.
length - length of license identifier
Out: None
*/

int NDS_AssignLicenseByIdentifier ( unsigned long obj_handle, unsigned char *lic_identifier, int length);

 
#ifdef __cplusplus
}
#endif

#endif

