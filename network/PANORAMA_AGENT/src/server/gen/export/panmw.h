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

/*
	Panorama MW abstraction API
	This API defines two way functionality used for the PANORAMA <--> MW interaction.

	The MW should implement the PANMW_P2M_XXX functions
	The PANORAMA should implement the PANMW_M2P_XXX functions

	PANMW_P2M_GetParam implementation example:
		(MW_XXX funcs are the specific MW calls)

			void PANMW_P2M_GetParam(PANMW_REQ_H reqH, PAN_PARAM param, PAN_PARAM_IVECTOR_t iVec){

				PAN_PARAM_VAL paramVal;
				uint32_t instanceId;

				switch (param){
					case PAN_PARAM_U_STB_TEMP:
						//get the param synchronously from the MW
						err_stat = MW_GetStbTemp(&(paramVal.uint32));
						if (err_stat == NO_ERR)
							//report the param value to panorama
							PANMW_M2P_GetParam_Response(reqH, &paramVal);
						else
							//report error to panorama
							PANMW_M2P_Failure_Response(reqH, PANMW_STAT_FAILED_TO_RETRIVE_DATA);
						break;

					case PAN_PARAM_U_TUNER_id_SIGNAL_STRENGTH:
						//get the tuner instance id from panorama
						instanceId = iVec[0];

						//get the param synchronously from the MW
						err_stat = MW_GetTunerSignalStrength(instanceId, &(paramVal.uint32));
						if (err_stat == NO_ERR)
							//report the param value to panorama
							PANMW_M2P_GetParam_Response(reqH, &paramVal);
						else
							//report error to panorama
							PANMW_M2P_Failure_Response(reqH, PANMW_STAT_FAILED_TO_RETRIVE_DATA);
						break;

					case PAN_PARAM_U_NUM_OF_USB_DEVICES:
						//get the param asynchronicly from the MW
						MW_GetNumOfUsbDevicesAsync(numUsbDevicesCallbackFunc, reqH); //see callback body defined below
						break;
					...
					...
					...
				}
			}

			numUsbDevicesCallbackFunc(uint32_t numOfDevices, MW_TAG reqH){
				PAN_PARAM_VAL paramVal;

				paramVal.uint32 = numOfDevices;
				PANMW_M2P_GetParam_Response(reqH, &paramVal);
			}

	
	Instance Indexes Vector [ref_iiv]
	-----------------------
	Throughout this API an Instance Indexes Vectors are used in order to identify multi-instance
	objects. Such an object is modeled as PAN_PARAM identifier attached to array of ints. The 
	array length is undefined and it is derived from the properties of the parameter itself. The
	values for the indexes are 1-based.
	
	Consider the following example:
	Suppose there is a parameter PAN_PARAM_U_USB_BUS_i_DEV_i_CLASS. In this data model the USB 
	devices are arranged in two-dimensional table of bus/device. In the scope of this API all 
	interactions involving the parameter PAN_PARAM_U_USB_BUS_i_DEV_i_CLASS will be accompanied 
	with a two-int array (at least) that will identify the device exactly. E.g. {1,4} would 
	match to the USB device #4 on bus #1 remember the values are 1-based.
	
	The array length is undefined but the MW shall assume that it holds enough values as 
	required. In other words the array shall be of length which is at least the number of 'i's
	in the parameter ID.

	In case of non-indexed parameters the index vector may be either NULL or some non-relevant
	data that may not be used by MW.

*/

#ifndef _PANMW_H_
#define _PANMW_H_

/*****************************************************************************\
  Include files
\*****************************************************************************/
#include "panmw_common.h"

/*****************************************************************************\
  Definitions
\*****************************************************************************/
/* request handle datatype */
typedef	uint32_t PANMW_REQ_H;
#define PANMW_REQ_H_ILLEGAL (0xFFFFFFFFu)

/* error status datatype */
typedef uint32_t PANMW_STAT;
/* mimic SYSTEM_COMMON status in order to be able to evaluate these values in standard way */
#define PANMW_MAKE_OK_STATUS(code)  (PANMW_STAT)(((uint32_t)((uint32_t)0x0U << (uint32_t)16)) | (((uint32_t)(code)) & 0xffffU))  /*shifting of 0 doesn't really have any meaning, added for consistency with the next line*/
#define PANMW_MAKE_ERR_STATUS(code) (PANMW_STAT)(((uint32_t)((uint32_t)0x2U << (uint32_t)16)) | (((uint32_t)(code)) & 0xffffU))
#define PANMW_STAT_OK				PANMW_MAKE_OK_STATUS(0U)
#define PANMW_STAT_ERR				PANMW_MAKE_ERR_STATUS(1U)
#define PANMW_STAT_NOT_SUPPORTED		PANMW_MAKE_ERR_STATUS(2U)
#define PANMW_STAT_INVALID_ARGUMENTS		PANMW_MAKE_ERR_STATUS(3U)
#define PANMW_STAT_INVALID_INSTANCE_NUMBER	PANMW_MAKE_ERR_STATUS(4U)
#define PANMW_STAT_FAILED_TO_RETRIVE_DATA	PANMW_MAKE_ERR_STATUS(5U)
#define PANMW_STAT_READ_ONLY_ATTR   			PANMW_MAKE_ERR_STATUS(6U)

/* attribute codes */
typedef uint32_t PANMW_ATTR_CODE_t;
#define PANMW_ATTR_CODE_NULL							((PANMW_ATTR_CODE_t)0U)
/* specify Panorama config file. Either a simple filename to be found at /NDS/config or 
absolute path starting with '/' */
#define PANMW_ATTR_CODE_S_CFG_FILE					  ((PANMW_ATTR_CODE_t)1U)
#define PANMW_ATTR_CODE_S_GENERIC__CPE_PROFILE		  ((PANMW_ATTR_CODE_t)2U)
#define PANMW_ATTR_CODE_S_GENERIC__CPE_DESCRIPTION	  ((PANMW_ATTR_CODE_t)3U)
#define PANMW_ATTR_CODE_S_GENERIC__PRODUCT_CLASS		((PANMW_ATTR_CODE_t)4U)
#define PANMW_ATTR_CODE_U_GENERIC__HARD_DISK_CONNECTED		((PANMW_ATTR_CODE_t)5U)
#define PANMW_ATTR_CODE_U_MAIN_THREAD__PRIORITY		 ((PANMW_ATTR_CODE_t)6U)
#define PANMW_ATTR_CODE_U_MAIN_THREAD__STACKSIZE	((PANMW_ATTR_CODE_t)7U)
#define PANMW_ATTR_CODE_S_CWMP_ACS__DEFAULT_URL		 ((PANMW_ATTR_CODE_t)8U)
#define PANMW_ATTR_CODE_S_CWMP_ACS__USERNAME			((PANMW_ATTR_CODE_t)9U)
#define PANMW_ATTR_CODE_S_CWMP_ACS__PASSWORD			((PANMW_ATTR_CODE_t)10U)
#define PANMW_ATTR_CODE_S_CWMP_ACS__CA_CERT_FILE		((PANMW_ATTR_CODE_t)11U)
#define PANMW_ATTR_CODE_U_CWMP__PERIODIC_INFORM_ENABLED ((PANMW_ATTR_CODE_t)12U)
#define PANMW_ATTR_CODE_U_CWMP__PERIODIC_INFORM_INTERVAL ((PANMW_ATTR_CODE_t)13U)
#define PANMW_ATTR_CODE_S_CWMP__CONN_REQ_USERNAME	   ((PANMW_ATTR_CODE_t)14U)
#define PANMW_ATTR_CODE_S_CWMP__CONN_REQ_PASSWORD	   ((PANMW_ATTR_CODE_t)15U)
#define PANMW_ATTR_CODE_S_CWMP__CONN_REQ_REALM		  ((PANMW_ATTR_CODE_t)16U)
#define PANMW_ATTR_CODE_U_CWMP__CONN_REQ_PORT		   ((PANMW_ATTR_CODE_t)17U)
#define PANMW_ATTR_CODE_B_CWMP__DISABLED		   ((PANMW_ATTR_CODE_t)18U)
#define PANMW_ATTR_CODE_U_SAMPLER__INTERVAL			 ((PANMW_ATTR_CODE_t)19U)
#define PANMW_ATTR_CODE_U_SAMPLER__CAPACITY			 ((PANMW_ATTR_CODE_t)20U)
#define PANMW_ATTR_CODE_S_FILES__DEFAULT_STORAGE_DIR	((PANMW_ATTR_CODE_t)21U)
#define PANMW_ATTR_CODE_S_FILES__SAMPLER_STORAGE_DIR	((PANMW_ATTR_CODE_t)22U)
/* allows to receive notification about provisioning code set by ACS */
#define PANMW_ATTR_CODE_S_PROV_CODE					 ((PANMW_ATTR_CODE_t)23U)
/* allows to receive notification about the URL Panorama is currently using */
#define PANMW_ATTR_CODE_S_CWMP_ACS__ACTIVE_URL		  ((PANMW_ATTR_CODE_t)24U)
/* attrib may be used by MW to provide the ACS URL captured from broadcast */
#define PANMW_ATTR_CODE_S_CWMP_ACS__BROADCAST_DEFAULT_URL ((PANMW_ATTR_CODE_t)25U)
#define PANMW_ATTR_CODE_U_CWMP_ACS__DISCOVERY_RETRIES   ((PANMW_ATTR_CODE_t)26U)
#define PANMW_ATTR_CODE_U_CWMP_ACS__DISCOVERY_INTERVAL  ((PANMW_ATTR_CODE_t)27U)
#define PANMW_ATTR_CODE_S_FILES__SNMP_CFG_FILE		  ((PANMW_ATTR_CODE_t)28U)
#define PANMW_ATTR_CODE_B_STARTUP__UNEXPECTED_SHUTDOWN  ((PANMW_ATTR_CODE_t)29U)
#define PANMW_ATTR_CODE_U_HD_SAMPLER__MAXITEMS		  ((PANMW_ATTR_CODE_t)30U)
#define PANMW_ATTR_CODE_U_TUNER_SAMPLER__MAXITEMS	   ((PANMW_ATTR_CODE_t)31U)
#define PANMW_ATTR_CODE_U_OSD_SAMPLER__MAXITEMS		 ((PANMW_ATTR_CODE_t)32U)
#define PANMW_ATTR_CODE_U_VOD_FAILURES_SAMPLER__MAXITEMS ((PANMW_ATTR_CODE_t)33U)
#define PANMW_ATTR_CODE_U_VOD_SUCCESSES_SAMPLER__MAXITEMS ((PANMW_ATTR_CODE_t)34U)
#define PANMW_ATTR_CODE_U_FAILED_RECORDINGS_SAMPLER__MAXITEMS ((PANMW_ATTR_CODE_t)35U)
#define PANMW_ATTR_CODE_U_PARTIAL_RECORDINGS_SAMPLER__MAXITEMS ((PANMW_ATTR_CODE_t)36U)
#define PANMW_ATTR_CODE_U_RECORDED_EVENTS_SAMPLER__MAXITEMS ((PANMW_ATTR_CODE_t)37U)
#define PANMW_ATTR_CODE_U_COUNTERS__MAXITEMS                 ((PANMW_ATTR_CODE_t)38U)
#define PANMW_ATTR_CODE_S_GENERIC__DM_FILE_NAME             ((PANMW_ATTR_CODE_t)40U)
#define PANMW_ATTR_CODE_B_CWMP__SUPPRESS_9002            ((PANMW_ATTR_CODE_t)41U)
#define PANMW_ATTR_CODE_S_GENERIC__MANUFACTURER_OUI      ((PANMW_ATTR_CODE_t)42U)
/* Portable platforms: some platforms have specific ways to acess the file system, especially some of them
 * do not allow fs access at will. In this case, let the user provide where to write.
 */
#define PANMW_ATTR_CODE_S_ROOTFS			 ((PANMW_ATTR_CODE_t)43U)
#define PANMW_ATTR_CODE_B_GENERIC__USE_TMS	 ((PANMW_ATTR_CODE_t)44U)
#define PANMW_ATTR_CODE_S_PAN_SERVER_MEM_POOL__NAME	((PANMW_ATTR_CODE_t)45U)
#define PANMW_ATTR_CODE_U_PAN_SERVER_MEM_POOL__SIZE	((PANMW_ATTR_CODE_t)46U)
#define PANMW_ATTR_CODE_U_PAN_SERVER_MEM_POOL__FLAG	((PANMW_ATTR_CODE_t)47U)

#define PANMW_ATTR_CODE_U_QOE_SAMPLER__LOGGING_INTERVAL                 ((PANMW_ATTR_CODE_t)48U)
#define PANMW_ATTR_CODE_U_QOE_SAMPLER__LOGGING_INTERVAL_MIN_VAL         ((PANMW_ATTR_CODE_t)49U)
#define PANMW_ATTR_CODE_U_QOE_SAMPLER__LOGGING_INTERVAL_MAX_VAL         ((PANMW_ATTR_CODE_t)50U)
#define PANMW_ATTR_CODE_U_QOE_SAMPLER__FALLBACK_DURATION_MIN_VAL        ((PANMW_ATTR_CODE_t)51U)
#define PANMW_ATTR_CODE_U_QOE_SAMPLER__FALLBACK_DURATION_MAX_VAL        ((PANMW_ATTR_CODE_t)52U)
#define PANMW_ATTR_CODE_B_GENERIC__SPECIFY_HTTP_PRIORITY                ((PANMW_ATTR_CODE_t)53U)
#define PANMW_ATTR_CODE_S_GENERIC__DEVICE_SUMMARY                       ((PANMW_ATTR_CODE_t)54U)
#define PANMW_ATTR_CODE_U_SAMPLER__FLUSH_INTERVAL			 ((PANMW_ATTR_CODE_t)55U)
#define PANMW_ATTR_CODE_U_GENERIC__MAX_ENVELOPE_SIZE                    ((PANMW_ATTR_CODE_t)56U)
#define PANMW_ATTR_CODE_U_PDL_SAMPLER__MAXITEMS              ((PANMW_ATTR_CODE_t)57U)
#define PANMW_ATTR_CODE_S_BOOTLOG_MOUNT_FILE			 ((PANMW_ATTR_CODE_t)58U)
#define PANMW_ATTR_CODE_S_BOOTLOG_FILE_NAME			 ((PANMW_ATTR_CODE_t)59U)
#define PANMW_ATTR_CODE_S_BOOTLOG_FULL_FILE_NAME     ((PANMW_ATTR_CODE_t)60U)
#define PANMW_ATTR_CODE_LAST				                ((PANMW_ATTR_CODE_t)61U)

/* attribute object - a pair of name/value */
typedef PAN_ATTRIB_T PANMW_ATTRIB_T;

typedef struct PANMW_CMD_ARG_Tag{
	char* name; /* null terminated */
	char* value; /* null terminated */
} PANMW_CMD_ARG;

/*===========================================================================*/

/*===========================================================================*\
	Panorama to MW functions (PANMW_P2M_)
	THOSE FUNCTIONS SHOULD BE IMPLEMENTED BY THE MW 
\*===========================================================================*/

/*===========================================================================*/
/**  @brief Get param value request function
  *   In response to this call the CML should call PANMW_M2P_GetParam_Response for reporting the param value or PANMW_M2P_Failure_Response in case of a failure
  *   After one of those two functions is called the request is closed and the the reqH is no longer valid.
  *
  *  @param[in] reqH: the request handle
  *  @param[in] param: the param requested
  *  @param[in] iVec: the instance indexes. see [ref_iiv]
  *  @retval PANMW_STAT_OK on success
  *  @retval other on failure
  */
PANMW_STAT PANMW_P2M_GetParam(PANMW_REQ_H reqH, PAN_PARAM param, const PAN_PARAM_IVECTOR_t iVec);

/*===========================================================================*/
/**  @brief Set param value request function
  *   In response to this call the CML should call PANMW_M2P_SetParam_Response for reporting set finished successfully or PANMW_M2P_Failure_Response in case of a failure
  *   After one of those two functions is called the request is closed and the the reqH is no longer valid.
  *
  *  @param[in] reqH: the request handle
  *  @param[in] param: the param requested
  *  @param[in] iVec: the instance indexes. see [ref_iiv]
  *  @param[in] pVal: the value to set the param to, NOTE: when this function returns this pointer is no longer valid
  *  @retval PANMW_STAT_OK on success
  *  @retval other on failure
  */
PANMW_STAT PANMW_P2M_SetParam(PANMW_REQ_H reqH, PAN_PARAM param, const PAN_PARAM_IVECTOR_t iVec, const PAN_PARAM_VAL* pVal);

/*===========================================================================*/
/*
	Notifications on Value Change. The protocol looks like this:
	+-----+										+-------+
	| PAN |										|  MW   |
	+-----+										+-------+
	   |											   |
	   |  PANMW_P2M_EnableValChangeNotification		|
	   |---------------------------------------------->|
				[... when value changes]
	   |		PANMW_M2P_NotifyValChanged			 |
	   |<----------------------------------------------|
			  [... when value changes, again]
	   |		PANMW_M2P_NotifyValChanged			 |
	   |<----------------------------------------------|
		  [... when value change not required anymore]
	   |  PANMW_P2M_DisableValChangeNotification	   |
	   |---------------------------------------------->|
*/

/*===========================================================================*/
/**  @brief Enables notifications on changes of the value of given param
  *
  *  @param[in] param: parameter
  *  @param[in] iVec: relevant indexes. see [ref_iiv]
  *  @retval PANMW_STAT_OK on success
  *  @retval PANMW_STAT_NOT_SUPPORTED if MW does not support such notifications on given param
  *  @retval other if other error
  */
PANMW_STAT PANMW_P2M_EnableValChangeNotification(PAN_PARAM param, const PAN_PARAM_IVECTOR_t iVec);

/*===========================================================================*/
/**  @brief Disables notifications on changes of the value of given param
  *
  *  @param[in] param: parameter
  *  @param[in] iVec: relevant indexes. see [ref_iiv]
  */
void PANMW_P2M_DisableValChangeNotification(PAN_PARAM param, const PAN_PARAM_IVECTOR_t iVec);

/*===========================================================================*/
/*
	Driver Level Threshold. The protocol looks like this:
	+-----+									 +-------+
	| PAN |									 |  MW   |
	+-----+									 +-------+
	   |											|
	   | PANMW_P2M_EnableDriverThreshold(param, v1) |
	   |------------------------------------------->|
			[... when threshold crossed]
	   |  PANMW_M2P_NotifyDriverThresholdCrossed	|
	   |<-------------------------------------------|
			[... reconfiguring the threshold value]
	   | PANMW_P2M_DisableDriverThreshold		   |
	   |------------------------------------------->|
	   | PANMW_P2M_EnableDriverThreshold(param, v2) |
	   |------------------------------------------->|
			[... when threshold crossed]
	   |	 PANMW_M2P_NotifyDriverThresholdCrossed |
	   |<-------------------------------------------|
*/

/** Relation constants used for the definition of threshold constraints */
typedef enum PANMW_RELATION_Tag{
	PANMW_RELATION_UNDEF = 0, /**< undefined value */
	PANMW_RELATION_EQ, /**< equal */
	PANMW_RELATION_NE, /**< not equal */
	PANMW_RELATION_GT, /**< greater then */
	PANMW_RELATION_LT, /**< less then */
	PANMW_RELATION_GE, /**< greater equal */
	PANMW_RELATION_LE, /**< less equal */
	PANMW_RELATION_LAST
}PANMW_RELATION;

/*===========================================================================*/
/**  @brief Enables driver level threshold providing a value that should be the threshold
  *		when applicable
  *
  *  @param[in] param: parameter
  *  @param[in] iVec: relevant indexes. see [ref_iiv]
  *  @param[in] relation: threshold relation
  *  @param[in] pThresholdVal: value for the threshold, NOTE: when this function returns this pointer is no longer valid
  *
  *  @retval PANMW_STAT_OK on success
  *  @retval PANMW_STAT_NOT_SUPPORTED if MW does not support such threshold
  *  @retval other if other error
  */
PANMW_STAT PANMW_P2M_EnableDriverThreshold(PAN_PARAM param, const PAN_PARAM_IVECTOR_t iVec, PANMW_RELATION relation, const PAN_PARAM_VAL* pThresholdVal);

/*===========================================================================*/
/**  @brief Disables driver level threshold
  *
  *  @param[in] param: parameter
  *  @param[in] iVec: relevant indexes. see [ref_iiv]
  */
void PANMW_P2M_DisableDriverThreshold(PAN_PARAM param, const PAN_PARAM_IVECTOR_t iVec);

/*===========================================================================*/
/**  @Returns number of instances of given parameter
  *
  *  @param[in] param: the param requested
  *  @param[in] dimension: specify the dimension on which to report the number of instances. For instance
  *		   assume a parameter: PAN_PARAM_I_ROW_i_COL_i_VAL, dimension '0' refers to the left most index -
  *		   the number of rows - and dimension '1' refers to the number of columns - the next index
  *		   in the parameter's name.
  *  @param[out] pNumInstances: number of instances, if the returned value is N then it is assumed that
  *		   for any call throughout this file, any index in the range [1,N] is valid
  *  @retval PANMW_STAT_OK on success
  *  @retval other on failure
  */
PANMW_STAT PANMW_P2M_GetNumInstances(PAN_PARAM param, int32_t dimension, int32_t *pNumInstances);

/*===========================================================================*/
/**  @Returns number of instances of given parameter
  *
  *  @param[in] param: the param requested
  *  @param[in] dimension: specify the dimension on which to report the number of instances. For instance
  *		   assume a parameter: PAN_PARAM_I_ROW_i_COL_i_VAL, dimension '0' refers to the left most index -
  *		   the number of rows - and dimension '1' refers to the number of columns - the next index
  *		   in the parameter's name.
  *  @param[out] pNumInstances: number of instances, if the returned value is N then it is assumed that
  *		   for any call throughout this file, any index in the range [1,N] is valid
  *  @retval PANMW_STAT_OK on success
  *  @retval other on failure
  */
PANMW_STAT PANMW_P2M_GetIndexRange(PAN_PARAM param, int32_t dimension, uint32_t *pFirstIndex, uint32_t *pNumInstances);

/*===========================================================================*\
	MW to Panorama functions (PANMW_M2P_)
	THOSE FUNCTIONS SHOULD BE IMPLEMENTED BY THE PANORAMA
\*===========================================================================*/


/* request response functions */

/*===========================================================================*/
/**  @brief get param response function
  *   This func can be called from within the context that called PANMW_P2M_GetParam or asynchronously from other context
  *
  *  @param[in] reqH: the request handle
  *  @param[in] pVal: the value of the parameter, NOTE: when this function returns this pointer is no longer valid
  */
void PANMW_M2P_GetParam_Response(PANMW_REQ_H reqH, const PAN_PARAM_VAL* pVal);

/*===========================================================================*/
/**  @brief set param response function
  *   This func can be called from within the context that called PANMW_P2M_SetParam or asynchronously from other context
  *
  *  @param[in] reqH: the request handle
  */
void PANMW_M2P_SetParam_Response(PANMW_REQ_H reqH);

/*===========================================================================*/
/**  @brief function for reporting request has failed
  *   This func can be called from within the context that called PANMW_P2M_GetParam/PANMW_P2M_SetParam or asynchronously from other context
  *
  *  @param[in] reqH: the request handle
  *  @param[in] status: the failure code
  */
void PANMW_M2P_Failure_Response(PANMW_REQ_H reqH, PANMW_STAT status);

/* int/term/standby functions */

/*===========================================================================*/
/**  @brief Initialize the panorama component
  *
  * @param attrib - list of attributes used for setting.
  * NOTE: when this function returns this pointer is no longer valid
  * NOTE2: some attribs should be passed to PanInit, as they can't be read from pan_default.set, currently: only non_persistent/mem_pool/size
  * @param numAttrib - number of attributes in list
  * @return PANMW_STAT_OK if the Panorama has been successfully initialized, other PANMW_STAT_XXX value otherwise
  *
  * Supported attributes:
  *		pan_cfg - full path and name of Panorama config file, e.g. "/NDS/config/pan.cfg"
  */
PANMW_STAT PANMW_M2P_PanInit(const PANMW_ATTRIB_T *attrib, uint32_t numAttrib);

/*===========================================================================*/
/**  @brief Terminate the panorama component
  *
  * @return PANMW_STAT_OK if the Panorama has been successfully terminated, other PANMW_STAT_XXX value otherwise
  *
  */
PANMW_STAT PANMW_M2P_PanTerm(void);

/* Notification functions */

/*===========================================================================*/
/**  @brief Request the Panorama to initiate a connection with a remote server (ACS)
  *   This call is asynchronous, when the function returns the connection has not necessarily been established yet.
  *
  * @param reqStr in a multi servers environment this string indicates which server to connect to.
  *			   (e.g. this string might be taken from the connection request emm)
  *			   If this is null the remote server the panorama will chose to connect to is undefined (null should be used for single server environment)
  *			   NOTE: when this function returns this pointer is no longer valid
  */
void PANMW_M2P_NotifyRemoteServerConnectionRequested(const char *reqStr);

/*===========================================================================*/
/**  @brief Notify PAN that a value of parameter has been changed.
  *
  *  @param[in] param: parameter
  *  @param[in] iVec: relevant indexes. see [ref_iiv]
  *  @param[in] pNewVal: new value of the parameter, NOTE: when this function returns this pointer is no longer valid
  */
void PANMW_M2P_NotifyValChanged(PAN_PARAM param, const PAN_PARAM_IVECTOR_t iVec, const PAN_PARAM_VAL* pNewVal);


/*===========================================================================*/
/**  @brief Notify PAN that a driver-level threshold has been crossed
  *
  *  @param[in] param: parameter
  *  @param[in] iVec: relevant indexes. see [ref_iiv]
  */
void PANMW_M2P_NotifyDriverThresholdCrossed(PAN_PARAM param, const PAN_PARAM_IVECTOR_t iVec);


/*===========================================================================*/
/**  @brief Command to be executed by the MW.
  *   In case there is a problem with command parameters, the return status should be PANMW_STAT_INVALID_ARGUMENTS, and the reqH is no longer valid.
  *   Otherwise, In response to this call the CML should call PANMW_M2P_Cmd_Response for reporting the Command result or PANMW_M2P_Failure_Response in case of a failure
  *   After one of those two functions is called the request is closed and the reqH is no longer valid.
  *
  *  @param[in] reqH: The request handle
  *  @param[in] cmd: The command to execute
  *  @param[in] argv: Command arguments, pairs of name/value. This object can be accessed as long as reqH is valid.
  *  @param[in] paramsCount: Number of command parameters
  *
  *  @retval PANMW_STAT_OK on success
  *  @retval PANMW_STAT_INVALID_ARGUMENTS if there is problem with arguments ( i.e. : invalid command, missing parameters, invalid types)
  */
PANMW_STAT PANMW_P2M_Cmd(PANMW_REQ_H reqH, const char * cmd, const PANMW_CMD_ARG argv[], uint32_t argc);


/*===========================================================================*/
/**  @brief Command response function
  *   This function can be called from within the context that called PANMW_P2M_Cmd or a synchronously from other context
  *
  *  @param[in] reqH: the request handle
  *  @param[in] result: the value of the parameter, NOTE: when this function returns this pointer is no longer valid
  */
void PANMW_M2P_Cmd_Response(PANMW_REQ_H reqH, const char* result);


/*===========================================================================*/
/*	Parameter List
	The main purpose of this object is to allow optimized access to data that is naturally
	extracted in list e.g. list of recorded items. The concept is to wrap the basic
	PANMW_P2M_GetParam with a preliminary call to indicate a list access is expected and
	a finalizing call which signals the end of the session which allows freeing pre-allocated
	resources (e.g. memory).
	The protocol's outline:
	+-----+									 +-------+
	| PAN |									 |  MW   |
	+-----+									 +-------+
	   |											|
	   | PANMW_P2M_ParamList_Create(req,{p1,p2...}) |
	   |------------------------------------------->|
				[... when list is ready]
	   |	PANMW_M2P_ParamList_Created(req, len)   |
	   |<-------------------------------------------|
					  [ for i<len ]
	   |		PANMW_P2M_GetParam(p1, {i})		 |
	   |------------------------------------------->|
						[ ... ]
	   |	  PANMW_P2M_ParamList_Destroy(req)	  |
	   |------------------------------------------->|

	note that the request handle is the 'session tracker' which identifies the list
	from the creation through the destruction.
*/

/*===========================================================================*/
/**  @brief Creates a new parameter list
  *  @param[in] reqH: the request handle
  *  @param[in] params: list of parameters, all the parameters are indexed
  *  @param[in] numParams: number of parameters in 'params' array
  *	 @retval PANMW_STAT_OK on success
  *  @retval other on failure
  *
  *	 As response MW must report PANMW_M2P_ParamListCreate_Response() or PANMW_M2P_Failure_Response()
  *  alternatively.
  */
PANMW_STAT PANMW_P2M_ParamListCreate(PANMW_REQ_H reqH, const PAN_PARAM *params, uint32_t numParams);

/*===========================================================================*/
/**  @brief Destroys a successfully created parameter list
  *  @param[in] reqH: the request handle
  */
PANMW_STAT PANMW_P2M_ParamListDestroy(PANMW_REQ_H reqH);

/*===========================================================================*/
/**  @brief Signals that a list has been created and ready to be used
  *  @param[in] reqH: the request handle
  *  @param[in] len: list's length
  */
void PANMW_M2P_ParamListCreate_Response(PANMW_REQ_H reqH, uint32_t len);

/*===========================================================================*/
/*
	Panorama attributes
	+-----+										+-------+
	| PAN |										|  MW   |
	+-----+										+-------+
			   [ register for attr val-change ]
		|  PANMW_M2P_SetAttrNotification(attr, true)	|
		|<----------------------------------------------|
		  [ after registration and when value changes ]
		|	  PANMW_P2M_NotifyAttrVal(attr, value)	 |
		|---------------------------------------------->|
					 [ set attr value ]
		|  PANMW_M2P_SetAttrValue(attr, value)		  |
		|<----------------------------------------------|
*/

/*===========================================================================*/
/**  @brief Enable/disable notifications on the value of certain Panorama attribute
 *
 *  @param[in] attrCode: attribute code
 *  @param[in] enableFlag: true-enable, false-disable
 *  @retval PANMW_STAT_OK on success
 *  @retval other if other error
 */
PANMW_STAT PANMW_M2P_SetAttrNotification(PANMW_ATTR_CODE_t attrCode, bool enableFlag);

/*===========================================================================*/
/** @brief Report the value of an attribute 
 *
 *  @param[in] attrCode: attribute code
 *  @param[in] pValue: reference to the new value
 *  @retval PANMW_STAT_OK on success
 *  @retval other if other error
 */
PANMW_STAT PANMW_P2M_NotifyAttrValue(PANMW_ATTR_CODE_t attrCode, const PAN_ATTR_VAL *pValue);

/*===========================================================================*/
/** @brief Set attribute value
 *
 *  @param[in] attrCode: attribute code
 *  @param[in] pValue: reference to the value to set
 *  @retval PANMW_STAT_OK on success
 *  @retval other if other error
 */
PANMW_STAT PANMW_M2P_SetAttrValue(PANMW_ATTR_CODE_t attrCode, const PAN_ATTR_VAL *pValue);


#endif /* _PANMW_H_ */

