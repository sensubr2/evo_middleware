/*
	Copyright (c) NDS Limited 2009

	P R O P R I E T A R Y & C O N F I D E N T I A L

	The copyright of this code and related documentation together with
	any other associated intellectual property rights are vested in
	NDS Limited and may not be used except in accordance with the terms
	of the licence that you have entered into with NDS Limited.
	Use of this material without an express licence from NDS Limited
	shall be an infringement of copyright and any other intellectual
	property rights that may be incorporated with this material.
*/

#ifndef _PAN_H_
#define _PAN_H_

#include <stdint.h>
#include <stdbool.h>
#include <time.h>

#include "libpan_opts.h"

/*****************************************************************************\
  Definitions
\*****************************************************************************/
/* error status datatype */
typedef uint32_t PAN_STAT;

/* shifting of 0 doesn't really have any meaning, added for consistency with the next line*/
#define PAN_MAKE_OK_STATUS(code)  (PAN_STAT)(((uint32_t)((uint32_t)0x0U << (uint32_t)16)) | (((uint32_t)(code)) & 0xffffU))  
#define PAN_MAKE_ERR_STATUS(code) (PAN_STAT)(((uint32_t)((uint32_t)0x2U << (uint32_t)16)) | (((uint32_t)(code)) & 0xffffU))
#define PAN_STAT_OK							PAN_MAKE_OK_STATUS(0U)
#define PAN_STAT_ERR							PAN_MAKE_ERR_STATUS(1U)
#define PAN_STAT_NOT_SUPPORTED				PAN_MAKE_ERR_STATUS(2U)
#define PAN_STAT_INVALID_ARGUMENTS			PAN_MAKE_ERR_STATUS(3U)
#define PAN_STAT_INVALID_INSTANCE_NUMBER		PAN_MAKE_ERR_STATUS(4U)
#define PAN_STAT_FAILED_TO_RETRIVE_DATA		PAN_MAKE_ERR_STATUS(5U)
#define PAN_STAT_READ_ONLY_ATTR   			PAN_MAKE_ERR_STATUS(6U)
#define PAN_STAT_BUFFER_OVERFLOW   			PAN_MAKE_ERR_STATUS(7U)

#define PAN_PARAM_MAX_STRLEN (256U)

typedef uint32_t PAN_ENUM;
#define PAN_ENUM_NULL ((PAN_ENUM)0U)

/* PAN_PARAM_VAL definition */
typedef union PAN_PARAM_VAL_TAG {
	/*primitive datatypes*/
	int32_t int32;
	uint32_t uint32;
	bool boolean;
	struct {
		char* buf; 
		uint32_t len; /* string length excluding null terminator */
	} string;
	time_t dateTime;
	PAN_ENUM panEnum;
} PAN_PARAM_VAL;

typedef uint8_t PAN_DATATYPE_t;
#define PAN_DATATYPE_null ((PAN_DATATYPE_t)0U)
#define PAN_DATATYPE_int32 ((PAN_DATATYPE_t)1U)
#define PAN_DATATYPE_uint32 ((PAN_DATATYPE_t)2U)
#define PAN_DATATYPE_boolean ((PAN_DATATYPE_t)3U)
#define PAN_DATATYPE_string ((PAN_DATATYPE_t)4U)
#define PAN_DATATYPE_dateTime ((PAN_DATATYPE_t)5U)
#define PAN_DATATYPE_hexbinary ((PAN_DATATYPE_t)6U)
#define PAN_DATATYPE_panEnum ((PAN_DATATYPE_t)7U)
#define PAN_DATATYPE_last ((PAN_DATATYPE_t)8U)


typedef struct PAN_ABSTRACT_DATA_Tag{
    PAN_DATATYPE_t dt; /* data type, one of PAN_DATATYPE_* */
    PAN_PARAM_VAL ds; /* data storage */
} PAN_ABSTRACT_DATA;

typedef uint32_t PAN_GROUP_t;
#define PAN_GROUP_NULL ((PAN_GROUP_t)0U)

typedef uint32_t PAN_PARAM;
#define PAN_PARAM_NULL ((PAN_PARAM)0U)

typedef uint8_t PAN_PARAM_GROUP;
#define PAN_PARAM_GROUP_NULL ((PAN_PARAM_GROUP)0U)

#define PAN_PARAM_GROUP_ID_OFFSET (24U)
#define PAN_PARAM_GROUP_ID_TO_MASK(x) (((PAN_PARAM) (x) )<<PAN_PARAM_GROUP_ID_OFFSET)

#define PAN_PARAM_IVECTOR_LEN 4
typedef int32_t PAN_PARAM_IVECTOR_t[PAN_PARAM_IVECTOR_LEN];
#define PAN_PARAM_IVECTOR_INITIALIZER {0,0,0,0}

/* attribute codes */
typedef uint32_t PAN_ATTR_CODE_t;
#define PAN_ATTR_CODE_NULL							((PAN_ATTR_CODE_t)0U)

/* attribute object - a pair of name/value */
typedef struct PAN_ATTRIB_T_Tag {
	PAN_ATTR_CODE_t attrCode;
	PAN_ABSTRACT_DATA value;	
} PAN_ATTRIB_T;

typedef const struct PAN_DataSource_Tag* PAN_DataSource;
struct PAN_DataSource_Tag{
	/* virtual methods */
	
	/**  @brief Get param value request function
	  *
	  *  @param[in] self DS reference
	  *  @param[in] param the param requested
	  *  @param[in] iVec the instance indexes.
	  *  @param[in,out] val returned value
	  *  @retval PAN_STAT_OK on success
	  *  @retval other on failure
	  *  @retval PAN_STAT_BUFFER_OVERFLOW if provided string buffer is too small, in this
	  *		case the callee needs to set val->string.len into the required length.
	  */
	PAN_STAT (*getParamVal)(PAN_DataSource self, PAN_PARAM param, 
		const PAN_PARAM_IVECTOR_t iVec, PAN_PARAM_VAL *val);

	/** @brief Start Set param value requests transaction. If NULL function given, DCF will manage transaction.
	 * if not NULL, will be called after
	 *  @param[in] self DS reference
	 *  @retval PAN_STAT_OK on success
	 *  @retval other on failure
	 */
	PAN_STAT (*beginSetSession)(PAN_DataSource self);
							  

	/**  @brief Set param value request function.
	  *  if beginSetSession/Rollback/Commit are all not null, this function will be called only between calling
	  *  beginSetSession and rollbackSetSession/Commit.
	  *  @param[in] self DS reference
	  *  @param[in] param the param requested
	  *  @param[in] iVec the instance indexes.
	  *  @param[in] val the value to set the param to, NOTE when this function returns this pointer is no longer valid
	  *  @retval PAN_STAT_OK on success
	  *  @retval other on failure
	  */
	PAN_STAT (*setParamVal)(PAN_DataSource self, PAN_PARAM param, 
							  const PAN_PARAM_IVECTOR_t iVec, const PAN_PARAM_VAL* val);

	/** @brief End Set param value requests transaction with a rollback. If NULL function given, DCF will manage transaction.
	 *  @param[in] self DS reference
     */
	void (*rollbackSetSession)(PAN_DataSource self);

	/** @brief End Set param value requests transaction with a commit. If NULL function given, DCF will manage transaction.
	 *  @param[in] self DS reference
	 *  @param[in] complete if true, the commit is final. if false, the commit is temporary.
	 *   please refer to 2-phace commit @see http://en.wikipedia.org/wiki/2-phase_commit for explanation.
	 *  @param[out] errorMessage - informative error message in case of failure (up to PAN_PARAM_MAX_STRLEN chars, including teminitaing '\0'),
	 *   or, in case of success keep it ""
	 *  @retval PAN_STAT_OK on success
	 *  @retval other on failure
     */
	PAN_STAT (*commitSetSession)(PAN_DataSource self, bool complete, char* errorMessage);
	
	/**  @brief Enables notifications on changes of the value of given param. Value change notifications should be reported 
	  * using PAN_NotifyValChanged()
	  *
	  *  @param[in] self DS reference
	  *  @param[in] param parameter
	  *  @param[in] iVec relevant indexes.
	  *  @retval PAN_STAT_OK on success
	  *  @retval PAN_STAT_NOT_SUPPORTED if MW does not support such notifications on given param
	  *  @retval other if other error
	  */
	PAN_STAT (*enableValChangeNotification)(PAN_DataSource self, PAN_PARAM param, const PAN_PARAM_IVECTOR_t iVec);
	
	/**  @brief Disables notifications on changes of the value of given param
	  *
	  *  @param[in] self DS reference
	  *  @param[in] param parameter
	  *  @param[in] iVec relevant indexes.
	  */
	void (*disableValChangeNotification)(PAN_DataSource self, PAN_PARAM param, const PAN_PARAM_IVECTOR_t iVec);
	
	/**  @brief Enumerates the possible indexes of a multi instance object
	  *
	  *  @param[in] self DS reference
	  *  @param[in] param A parameter belonging to the requested object
	  *  @param[in] iVec The instance indexes. For instance "Device.Row.7.Col." will be represented by param=ROW_COL_VALUE, iVec=[7,0], dimension=1.
	  *  @param[in] dimension the required index this could also considered as iVec length. 
	  *  @param[in,out] pIndex return the next valid index after the current (passed) one. 0 for both edges.
	  *  @retval PAN_STAT_OK on success
	  *  @retval other on failure
	  */
	PAN_STAT (*getNextIndex)(PAN_DataSource self, PAN_PARAM param, const PAN_PARAM_IVECTOR_t iVec, 
								uint32_t dimension, uint32_t *pIndex);

	/**  @brief Crate a new multi-instance object
	  *
	  *  @param[in] self DS reference
	  *  @param[in] param a parameter belonging to the requested object
	  *  @param[in] iVec Prefix of iVec, the return value should refer to . 
	  *  @param[in] dimension the required index this could also considered as iVec length. 
	  *  @param[out] pIndex return the index of the newly created object.
	  *  @retval PAN_STAT_OK on success
	  *  @retval other on failure
	  */
	PAN_STAT (*addObject)(PAN_DataSource self, PAN_PARAM param, const PAN_PARAM_IVECTOR_t iVec, 
								uint32_t dimension, uint32_t *pIndex);

	/**  @brief Delete a multi-instance object
	  *
	  *  @param[in] self DS reference
	  *  @param[in] param a parameter belonging to the requested object
	  *  @param[in] iVec Prefix of iVec, the return value should refer to . 
	  *  @param[in] dimension the required index this could also considered as iVec length. 
	  *  @param[in] index the index to delete.
	  *  @retval PAN_STAT_OK on success
	  *  @retval other on failure
	  */
	PAN_STAT (*deleteObject)(PAN_DataSource self, PAN_PARAM param, const PAN_PARAM_IVECTOR_t iVec, 
								uint32_t dimension, uint32_t index);

};


/* int/term/standby functions */

/*===========================================================================*/
/**  @brief Initializes Panorama Library
  *
  * @param attrib - list of attributes used for setting.
  * @param numAttrib - number of attributes in list
  * @return PAN_STAT_OK if the PanLib has been successfully initialized, other PAN_STAT_XXX value otherwise
  *
  */
PAN_STAT PAN_Init(const PAN_ATTRIB_T *attrib, uint32_t numAttrib);

/*===========================================================================*/
/**  @brief Terminates Panorama Library
  *
  * @return PAN_STAT_OK if the PanLib has been successfully terminated, other PAN_STAT_XXX value otherwise
  *
  */
PAN_STAT PAN_Term(void);

/* request response functions */

/** @brief Registers a given DataSource with given parameter group
  *  @param[in] paramGroup
  *  @param[in] ds - data source object
  *  @retval PAN_STAT_OK on success
  *  @retval other on failure
  */
PAN_STAT PAN_RegisterDataSource(PAN_PARAM_GROUP paramGroup, PAN_DataSource ds);

/** @brief Unregisters the DataSource attached to given parameter group
  *  @param[in] paramGroup
  */
void PAN_UnregisterDataSource(PAN_PARAM_GROUP paramGroup);

/** @brief Reboot the CPE
  *
  *	Reboot the CPE. Will be called after a transaction session in which the Reboot RPC is called.
  *  @retval PAN_STAT_OK on success
  *  @retval other on failure
  */
typedef PAN_STAT (*panRebootHandler)(void);

/** @brief Registers the handler for the reboot RPC
  *  @param[in] handler the handler
  *  @retval PAN_STAT_OK on success
  *  @retval other on failure
  */
PAN_STAT PAN_RegisterRebootFunc(panRebootHandler handler);

/**  @brief Notify PanLib that a value of parameter has been changed.
  *
  *  @param[in] param parameter
  *  @param[in] iVec relevant indexes.
  *  @param[in] pNewVal new value of the parameter, NOTE when this function returns this pointer is no longer valid
  */
void PAN_NotifyValChanged(PAN_PARAM param, const PAN_PARAM_IVECTOR_t iVec, const PAN_ABSTRACT_DATA* pVal);

/** @brief Protoype for attribute value listener
 *
 *  @param[in] attrCode attribute code
 *  @param[in] pValue reference to the new value
 */
typedef void (*PAN_AttrValueListener)(PAN_ATTR_CODE_t attrCode, const PAN_ABSTRACT_DATA *pValue);

/**  @brief Register/unregister attribute value listener
 *
 *  @param[in] attrCode attribute code
 *  @param[in] listener listener callback. NULL implies notification disabled for given attribute
 *  @retval PAN_STAT_OK on success
 *  @retval other if other error
 */
PAN_STAT PAN_SetAttrNotification(PAN_ATTR_CODE_t attrCode, PAN_AttrValueListener listener);

/** @brief Set attribute value
 *
 *  @param[in] attrCode attribute code
 *  @param[in] pValue reference to the value to set
 *  @retval PAN_STAT_OK on success
 *  @retval other if other error
 */
PAN_STAT PAN_SetAttrValue(PAN_ATTR_CODE_t attrCode, const PAN_ABSTRACT_DATA *pValue);

extern const struct PAN_DataSource_Tag panDs;

/*#################*/
/*# File Transfer #*/
/*#################*/

/* Type for Download/Upload RPC handler */
typedef uint32_t PAN_FT_FILETYPE_t;
#define PAN_FT_FILETYPE_UNKNOWN ((PAN_FT_FILETYPE_t)0U)
#define PAN_FT_FILETYPE_DOWN_1_FIRMWARE_UPGRADE_IMAGE	((PAN_FT_FILETYPE_t)1U)
#define PAN_FT_FILETYPE_DOWN_2_WEB_CONTENT				((PAN_FT_FILETYPE_t)2U)
#define PAN_FT_FILETYPE_DOWN_3_FIRMWARE_UPGRADE_IMAGE	((PAN_FT_FILETYPE_t)3U)
#define PAN_FT_FILETYPE_UP_1_VENDOR_CONFIGURATION_FILE	((PAN_FT_FILETYPE_t)4U)
#define PAN_FT_FILETYPE_UP_2_VENDOR_LOG_FILE			((PAN_FT_FILETYPE_t)5U)
#define PAN_FT_FILETYPE_LAST							((PAN_FT_FILETYPE_t)6U)

typedef uint32_t PAN_FT_STATUS_t;
#define PAN_FT_STATUS_UNKNOWN ((PAN_FT_FILETYPE_t)0U)
#define PAN_FT_STATUS_NEW ((PAN_FT_FILETYPE_t)1U) /* Download/Upload is new */
#define PAN_FT_STATUS_REQUESTED ((PAN_FT_FILETYPE_t)2U) /* Download/Upload was requested before */
#define PAN_FT_STATUS_STARTED ((PAN_FT_FILETYPE_t)3U) /* Download/Upload was requested & started, but haven't finished yet */
#define PAN_FT_STATUS_COMPLETED ((PAN_FT_FILETYPE_t)4U) /* Download/Upload done */
#define PAN_FT_STATUS_APPLIED ((PAN_FT_FILETYPE_t)5U) /* Download Applied */
#define PAN_FT_STATUS_FAILED ((PAN_FT_FILETYPE_t)6U) /* Download/Upload failed */

typedef enum PAN_FT_DIRECTION_tag{
	PAN_FT_DOWNLOAD = 0U,
	PAN_FT_UPLOAD = 1U,
} PAN_FT_DIRECTION_t;
typedef uint32_t PAN_FT_TRANSFER_HANDLE;

typedef struct PAN_FT_DATA_Tag {
	PAN_FT_TRANSFER_HANDLE ftHandle;
	PAN_FT_FILETYPE_t fileType;
	PAN_FT_DIRECTION_t direction;
	char* uri;
	char* username; /* for accessing the download/upload server if needed */
	char* password; /* for accessing the download/upload server if needed */
	uint32_t fileSizeHint; /* download only, file size hint, 0 if unknown */
	char* fileNameHint;
} PAN_FT_DATA_t;

typedef PAN_STAT (*PAN_DownloadHandler)(PAN_FT_DATA_t *downloadData, uint32_t user_tag);
typedef PAN_STAT (*PAN_UploadHandler)(PAN_FT_DATA_t *uploadData, uint32_t user_tag);

/** @brief Download file to the CPE
  *
  * @param[in] downloadHandler - will be called to notify a download.
  * note: the handler might be called more than once for a download (e.g. once on new download, second on reboot),
  * the handler must know to deal with it (@see PAN_DownloadHandler)
  * @param[in] user_tag - will be passed to the handler.
  * @retval PAN_STAT_OK on success
  * @retval other if other error
  */
PAN_STAT PAN_RegisterDownloadHandler(PAN_DownloadHandler downloadHandler, PAN_FT_FILETYPE_t type, uint32_t user_tag);

/** @brief Upload file from the CPE
  *
  * @param[in] downloadHandler - will be called to notify an upload download.
  * note: the handler might be called more than once for an upload (e.g. once on new upload, second on reboot),
  * the handler must know to deal with it (@see PAN_DownloadHandler)
  * @param[in] user_tag - will be passed to the handler.
  * @retval PAN_STAT_OK on success
  * @retval other if other error
  */
PAN_STAT PAN_RegisterUploadHandler(PAN_UploadHandler uploadHandler, PAN_FT_FILETYPE_t type, uint32_t user_tag);

/** @brief Update panorama about file transfer status changes
  *
  * @param[in] ftHandle - the handle of the file transfer
  * @param[in] transferStatus - the new status:
  * on start - PAN_FT_STATUS_STARTED
  * on complete - PAN_FT_STATUS_COMPLETED
  * on apply (for downloads only) - PAN_FT_STATUS_APPLIED
  * on failure - PAN_FT_STATUS_FAILED (set status to the appropriate failure)
  * @param[in] status - in case of failure, the cause of the failure:
  * PAN_STAT_INVALID_ARGUMENTS - if the down/upload request's data was invalid.
  * PAN_STAT_ERR - the down/upload somehow failed (disconnection, out of space, etc)
  * @param[in] errorMessage - user readable cause of the failure.
  */
void PAN_NotifyTransferStatus(PAN_FT_TRANSFER_HANDLE ftHandle, PAN_FT_STATUS_t transferStatus, PAN_STAT status, const char* errorMessage);

#endif /* _PAN_H_ */
