#ifndef SSF_TYPES_H
#define SSF_TYPES_H

#ifdef __cplusplus
extern "C" {
#endif

/* MEDIA TYPES */
enum {
	SSF_DEFAULT_MEDIA_TYPE,
	SSF_RAM	,
	SSF_NVRAM,
	SSF_FLASH,
	SSF_vSMART_CARD,
	SSF_iSMART_CARD,
	SSF_HDISK,
	SSF_RAW_NVRAM,
    SSF_NVFLASH,
	
	/*keep last*/
	SSF_MEDIA_TYPES_NUM
};

/* FILE OPEN MODES */
enum{
	SSF_OPEN_EXISTING,
	SSF_OPEN_ALWAYS,
	SSF_CREATE_NEW,
	SSF_CREATE_ALWAYS
};


/* FILE CLOSE MODES */
enum{
	SSF_CLOSE,
	SSF_CLOSE_AND_DELETE
};
/* FILE SEEK CONSTANTS */
enum {
	SSF_SEEK_SET,
	SSF_SEEK_CUR,
	SSF_SEEK_END
};


/* FILE FORWARD MODES */
enum{
	SSF_MODE_UNCHANGED,
	SSF_DO_FORWARD,
	SSF_DO_NOT_FORWARD,
	SSF_RESET_MODE_TO_DEFAULT
};

/* FILE FORWARD FLAGS */
enum{
	SSF_FLAGS_UNCHANGED,
	SSF_DELETE_DATA_AFTER_FORWARD,
	SSF_DELETE_FILE_AFTER_FORWARD,
	SSF_RESET_FLAGS_TO_DEFAULT
};

/* FILE FORWARD STATUS */
enum{
	SSF_FORWARD_DONE,
	SSF_FORWARD_FAILED,
	SSF_FORWARD_PENDING,
	SSF_FORWARD_NOT_REQUIRED
};

/* connection window override descriptor */
#define SSF_TIME_UNCHANGED	0xFFFFFFFF

/* FILE PROPERTIES */
#define SSF_FILE_STATUS_PROPERTY				      1
#define SSF_FILE_NEXT_FORWARD_WINDOW_PROPERTY	2
#define SSF_FILE_FORWARD_STATUS_PROPERTY	      3


/* FILE STATUS VALUES */
#define SSF_FILE_STATUS_OK						      0
#define SSF_FILE_STATUS_CHECKSUM_INVALID		   1

/*************************************************************************************/
/*						STORE AND FORWARD DESCRIPTORS								 */
/*************************************************************************************/
/* Most of these descriptors are available through API as overrides */

/* STORAGE  DESCRIPTORS */
#define SSF_EXPIRATION_DATE_DESC_TAG	0x10

/* FORWARD DESCRIPTORS */

#define SSF_PSTN_DESC_TAG				0x20	/* connection descriptor	*/
#define SSF_IP_DESC_TAG					0x21	/* session descriptor		*/
#define SSF_URL_DESC_TAG				0x22	/* connection descriptor	*/
#define SSF_CONNECTION_WINDOW_DESC_TAG	0x23	/* general descriptor		*/
#define SSF_PROXY_DESC_TAG				0x24	/* connection descriptor	*/
#define SSF_PPP_PAP_DESC_TAG			0x25	/* connection descriptor	*/
#define SSF_RAND_DEPTH_DESC_TAG			0x26	/* connection descriptor	*/
#define SSF_FORWARD_MODE_DESC_TAG		0x27	/* connection descriptor	*/
#define SSF_HTTP_RESPONSE_TIMEOUT_DESC_TAG 0x28
#define SSF_GSM_DESC_TAG			  	   0x29	/* connection descriptor	*/
#define SSF_SECURITY_TAG			  	   0x2C	/* connection descriptor	*/
#define SSF_SCHEDULE_INFO_TAG			0x2D	/* connection descriptor	*/
#define SSF_RETRY_POLICY_TAG			0x2E	/* connection descriptor	*/

#define	SSF_FIRST_VALID_FWD_DESC_TAG	0x20
#define	SSF_LAST_VALID_FWD_DESC_TAG		0x2F

#define SSF_ASCII_DESC_TAG_RANGE_START	0x30
#define SSF_ASCII_DESC_TAG_RANGE_END	0x46

/* range 0x30 - 0x46 could not be used for the descriptors available through API 
because of ASCII descriptors format */

/* name parameter descriptors */
#define SSF_NP_REFERENCE_DESC_TAG		0x50

/* PSTN_descriptor{
	char		descriptor_tag;
	char		descriptor_length;
	char		PSTN_connection_data[descriptor_length]; //ASCII [telephone_number][:login_script]
}*/
/* IP_descriptor {
	char		descriptor_tag;
	char		descriptor_length;
	int			address;
	short		port;
}*/
/* URL_descriptor{
	char		descriptor_tag;
	char		descriptor_length;
	char		URL[descriptor_length];
}*/
/* Proxy_descriptor {
	char		descriptor_tag;
	char		descriptor_length;
	char		address[descriptor_length];//Domain:port[:secure port][:security_mode[:remote domain[:remote port:[;
}*/

/* PPP_PAP_descriptor {
	char		descriptor_tag;
	char		descriptor_length;
	char		login[descriptor_length];//username [:password];
}*/
/* GSM_descriptor {
	char		descriptor_tag;
	char		descriptor_length;
	char		GSM_APN[descriptor_length];
}*/
/*------------------------------------------------*/
/* named param desc 
{
	char		descriptor_tag;
	char		descriptor_length;
	{
		char	reference_desc_tag;
		short	reference_np;
	}
}*/


#ifdef __cplusplus
}
#endif

#endif /* SSF_TYPES_H */


