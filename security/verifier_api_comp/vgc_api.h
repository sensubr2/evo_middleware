/*  
Copyright (c) NDS Limited 2006

P R O P R I E T A R Y  & C O N F I D E N T I A L

 The copyright of this code and related documentation together with
 any other associated intellectual property rights are vested in
 NDS Limited and may not be used except in accordance with the terms
 of the license that you have entered into with NDS Limited.
 Use of this material without an express license from NDS Limited
 shall be an infringement of copyright and any other intellectual
 property rights that may be incorporated with this material.
*/

#ifndef VGC_API_H_
#define VGC_API_H_

/**
* @mainpage VGC CA API - VideoGuard Conditional Access Client API
*
* @author Julia Rabinovich
* @date 29/10/2010
* @version 10.0.0
*
* @file vgc_api.h
* @brief VideoGuard Conditional Access API
  * This file contains the definitions and functions of the VideoGuard Conditional Access Client
* The detailed CA scenarios may be found in  VERN3-API-072
*/

/*****************************************************************************\
Include files
\*****************************************************************************/

#include "vgc_platform.h"
#include "vgc_common.h"
#include "vgc_in.h"

#ifdef __cplusplus
extern "C" {
#endif
/*****************************************************************************\
Definitions
\*****************************************************************************/

/**
* @addtogroup VGC_API_DECLARATION VGC API Declarations
* @{
**/

/**
* @addtogroup VGC_API_DEFS  VGC API Typedefs
* @{
*/

typedef uint32_t VGC_API_STATUS;   /*!<  @brief VGC API interface return status */
typedef uint32_t VGC_API_Handle;    /*!<  @brief VGC API interface handle type */
typedef VGC_API_STATUS VGC_API_ClientNotify ( VGC_API_Handle obj_handle ); /*!< @brief VGC API common object status notification callback prototype*/

/** @}
* End of VGC_API_DEFS group belonging
*/


/**
* @addtogroup VGC_API_STATUS  VGC API Function Return Values
* @{

*/

#define VGC_API_STATUS_OK						   (SYSTEM_MAKE_COMPONENT_STATUS(VGC_COMP_ID,VGC_IF_API,SEVERITY_NONE,0))       /*!< @brief  Success status*/
#define VGC_API_STATUS_NOT_READY				   (SYSTEM_MAKE_COMPONENT_STATUS(VGC_COMP_ID,VGC_IF_API,SEVERITY_SEVERE,1))     /*!< @brief Object not ready*/
#define VGC_API_STATUS_INSUFFICIENT_BUFFER_SIZE	   (SYSTEM_MAKE_COMPONENT_STATUS(VGC_COMP_ID,VGC_IF_API,SEVERITY_SEVERE,2))     /*!< @brief Provided buffer is too small */
#define VGC_API_STATUS_PROPERTY_NOT_AVAILABLE	   (SYSTEM_MAKE_COMPONENT_STATUS(VGC_COMP_ID,VGC_IF_API,SEVERITY_SEVERE,3))     /*!< @brief Object Property is not available on this platform*/
#define VGC_API_STATUS_FEATURE_NOT_SUPPORTED	   (SYSTEM_MAKE_COMPONENT_STATUS(VGC_COMP_ID,VGC_IF_API,SEVERITY_SEVERE, 10))   /*!< @brief Function not yet implemented */
#define VGC_API_STATUS_OBJECT_NOT_FOUND			   (SYSTEM_MAKE_COMPONENT_STATUS(VGC_COMP_ID,VGC_IF_API,SEVERITY_SEVERE, 20))   /*!< @brief Object was not found */
#define VGC_API_STATUS_OUT_OF_RESOURCES			   (SYSTEM_MAKE_COMPONENT_STATUS(VGC_COMP_ID,VGC_IF_API,SEVERITY_SEVERE, 30))   /*!< @brief No more resources are available */
#define VGC_API_STATUS_INVALID_REQUEST             (SYSTEM_MAKE_COMPONENT_STATUS(VGC_COMP_ID,VGC_IF_API,SEVERITY_SEVERE, 40))   /*!< @brief One or more request parameters is invalid */
#define VGC_API_STATUS_CARD_ERROR                  (SYSTEM_MAKE_COMPONENT_STATUS(VGC_COMP_ID,VGC_IF_API,SEVERITY_SEVERE, 50))   /*!< @brief The request failed due to card problem */
#define VGC_API_STATUS_HN_SERVER_CONNECTION_ERROR  (SYSTEM_MAKE_COMPONENT_STATUS(VGC_COMP_ID,VGC_IF_API,SEVERITY_SEVERE, 60))   /*!< @brief The request failed due to disconnect in home network */
#define VGC_API_STATUS_FAIL						   (SYSTEM_MAKE_COMPONENT_STATUS(VGC_COMP_ID,VGC_IF_API,SEVERITY_SEVERE,100))   /*!< @brief Failure status */
/** @}
* End of VGC_API_STATUS group belonging
*/



/** @addtogroup VGC_API_CARD_TYPES  Card Types
*  @{
*/
#define VGC_API_UNKNOWN_CARD		0	  /*!< @brief Inserted card is not recognized */
#define VGC_API_VIEWING_CARD		1     /*!< @brief Inserted card is recognized as the valid viewing card */
#define VGC_API_OLD_VIEWING_CARD	2     /*!< @brief Inserted card is recognized as the old viewing card. Only relevant during chaining. */
/** @}
* End of  VGC_API_CARD_TYPES group belonging
*/

/** @addtogroup VGC_API_CARD_STATUS  Viewing Card Statuses
*  @{
*/
#define VGC_API_CARD_STATUS_UNDEFINED       1u /*!< @brief Unknown card status. Can appear if #VGC_API_UNKNOWN_CARD card type is returned. */
#define VGC_API_CARD_STATUS_REMOVED         2u /*!< @brief Smart card is removed. In this case card type must be ignored. */
#define VGC_API_CARD_STATUS_INITIALIZING    3u /*!< @brief Smart card is being initialized. Recommended to display "Please wait..." message. */
#define VGC_API_CARD_STATUS_READY           4u /*!< @brief Smart card is ready. Can appear with #VGC_API_VIEWING_CARD and #VGC_API_OLD_VIEWING_CARD types. */
#define VGC_API_CARD_STATUS_FAILURE         5u /*!< @brief Smart card communication failure.  Can appear with #VGC_API_VIEWING_CARD and #VGC_API_OLD_VIEWING_CARD types. */
#define VGC_API_CARD_STATUS_CLOSED          6u /*!< @brief Smart card closed due to security problem. Can appear with #VGC_API_VIEWING_CARD and #VGC_API_OLD_VIEWING_CARD types. */
#define VGC_API_CARD_STATUS_TRANSITION      7u /*!< @brief Smart card chaining is active.  Can appear with #VGC_API_VIEWING_CARD type. */
/** @addtogroup VGC_API_CARD_STATUS_VGS  VGS Specific Errors
*  @{
*/
#define VGC_API_CARD_STATUS_VGS_DNS_ERROR                   8u  /*!< @brief DNS cannot provide a relevant address. */
#define VGC_API_CARD_STATUS_VGS_DHCP_ERROR                  9u  /*!< @brief STB did not get an address from the DHCP server.  */
#define VGC_API_CARD_STATUS_VGS_HW_ERROR                    10u /*!< @brief Chip ID can not be retrieved correctly.  */
#define VGC_API_CARD_STATUS_VGS_FIRST_REG_ERROR             11u /*!< @brief No response from the VGS server while executing initial registration. */
#define VGC_API_CARD_STATUS_VGS_SECOND_REG_ERROR            12u /*!< @brief No response from the VGS server while executing subsequent registration.  */
#define VGC_API_CARD_STATUS_VGS_SENDING_DATA_ERROR          13u /*!< @brief STB could not send datagram through socket layer.  */
#define VGC_API_CARD_STATUS_VGS_UNKNOWN_STB_ERROR           14u /*!< @brief STB is not recognized by VGS server.  */
#define VGC_API_CARD_STATUS_VGS_PUBID_NOT_EXIST_IN_EMMG     15u /*!< @brief Public ID does not recognized by the EMMG.  */
#define VGC_API_CARD_STATUS_VGS_PUBID_NOT_ACTIVE_IN_EMMG	16u /*!< @brief Public ID inactive in the EMMG.	  */
#define VGC_API_CARD_STATUS_VGS_INVALID_DNONCE              17u /*!< @brief Decryption nonce is invalid.  */
#define VGC_API_CARD_STATUS_VGS_EMMG_COMM_ERROR             18u /*!< @brief EMMG communication error.  */
#define VGC_API_CARD_STATUS_VGS_NO_VGS_SERVER               19u /*!< @brief VGS server is not available.  */
#define VGC_API_CARD_STATUS_VGS_ERROR_IN_VGS_SERVER         20u /*!< @brief Error in the VGS server.  */
#define VGC_API_CARD_STATUS_VGS_INVALID_REQUEST_FORMAT      21u /*!< @brief Request format is invalid.  */
#define VGC_API_CARD_STATUS_VGS_BAD_SIGNATURE				22u /*!< @brief Signature on packet is incorrect.  */
#define VGC_API_CARD_STATUS_VGS_PUBID_NOT_EXIST_IN_VGS		23u /*!< @brief Public ID is not recognized by VGS.  */
#define VGC_API_CARD_STATUS_VGS_SERVER_BUSY                 24u /*!< @brief VGS server busy. */
#define VGC_API_CARD_STATUS_VGS_PUBID_DELETED               25u /*!< @brief Public ID was deleted in VGS. In this case no retries will take place until the STB is reactivated by EMM.*/

/** @}
* End of  VGC_API_CARD_STATUS_VGS group belonging
*/
/** @}
* End of  VGC_API_CARD_STATUS group belonging
*/

/** @addtogroup VGC_API_EXCEPTION_CODE  Exception Codes
*  @{
*/
#define VGC_API_EXCEPTION_IDLE              0    /*!< @brief Exception code requiring no action or  removing previous OSD */
#define VGC_API_EXCEPTION_SHOW_INFO_OSD     1    /*!< @brief Exception code requiring displaying of the relevant OSD till user input or timeout */
#define VGC_API_EXCEPTION_GENERAL_OSD       2    /*!< @brief Exception code requiring displaying of the relevant OSD until it is requested to be removed */
/** @}
* End of  VGC_API_EXCEPTION_CODE group belonging
*/

/** @addtogroup VGC_API_EXCEPTION_MESSAGE_NUMBER  Exception Message Numbers
*  @{
*/
#define VGC_API_EXCEPTION_CLEAR_OSD_MESSAGE                 0x00U      /*!< @brief Clear OSD field on the screen */
#define VGC_API_EXCEPTION_FIRST_PRESTORED_OSD_MESSAGE       0x01U      /*!< @brief First pre-stored OSD message*/
#define VGC_API_EXCEPTION_LAST_PRESTORED_OSD_MESSAGE        0xFEU      /*!< @brief Last  pre-stored OSD message*/
#define VGC_API_EXCEPTION_MESSAGE_PRESENT                   0xFDU      /*!< @brief Message text present */
/** @}
* End of  VGC_API_EXCEPTION_MESSAGE_NUMBER group belonging
*/

/** @addtogroup VGC_API_ENTITELEMENT_TYPES  Entitlement Types
*  @{
*/
#define VGC_API_ENTITLEMENT_TYPE_UNKNOWN                0U  /*!< @brief Invalid/Unknown content Entitlement type. */
#define VGC_API_ENTITLEMENT_TYPE_SUBSCRIPTION           1U  /*!< @brief Content Entitlement type - Subscription. */
#define VGC_API_ENTITLEMENT_TYPE_PPV                    2U  /*!< @brief Content Entitlement type - Pay Per View. */
#define VGC_API_ENTITLEMENT_TYPE_PPE                    3U  /*!< @brief Content Entitlement type - Pay Per Episode (not used in some projects). */
#define VGC_API_ENTITLEMENT_TYPE_PPT                    4U  /*!< @brief Content Entitlement type - Pay Per Time (not used in some projects). */
#define VGC_API_ENTITLEMENT_TYPE_PPCW                   5U  /*!< @brief Content Entitlement type - Pay Per Control Word (not used in some projects). */
#define VGC_API_ENTITLEMENT_TYPE_XTV_RENT               6U  /*!< @brief Content Entitlement type - XTV Rental. */
#define VGC_API_ENTITLEMENT_TYPE_FREE_PREVIEW           7U  /*!< @brief Content Entitlement type - Free Preview. */
#define VGC_API_ENTITLEMENT_TYPE_IND_FREE_PREVIEW       8U  /*!< @brief Content Entitlement type - Individual Free Preview. */
#define VGC_API_ENTITLEMENT_TYPE_OPPV                   9U  /*!< @brief Content Entitlement type - Order Ahead Pay Per View. */
#define VGC_API_ENTITLEMENT_TYPE_IMPULSE_SUBSCRIPTION   10U  /*!< @brief Content Entitlement type - Impulse Subscription Purchase (not used in some projects). */
/** @}
* End of  VGC_API_ENTITELEMENT_TYPES group belonging
*/


/** @addtogroup VGC_API_SLOT_TYPES  Slot Types
*  @{
*/
#define VGC_API_SLOT_TYPE_UNKNOWN                       0U  /*!< @brief Invalid/Unknown slot type. */
#define VGC_API_SLOT_TYPE_SUBSCRIPTION                  1U  /*!< @brief Subscription slot. */
#define VGC_API_SLOT_TYPE_IPPV                          2U  /*!< @brief Impulse PPV slot. */
#define VGC_API_SLOT_TYPE_IFP                           3U  /*!< @brief Individual Free Preview Slot. */
#define VGC_API_SLOT_TYPE_ACCOUNT                       4U  /*!< @brief Account Slot. */
#define VGC_API_SLOT_TYPE_OPPV                          9U  /*!< @brief Order ahead PPV slot. */
/** @}
* End of  VGC_API_SLOT_TYPES group belonging
*/


/** @addtogroup VGC_API_CONTENT_PROBLEM  Content Viewing Problems
*  @{
*/
#define	VGC_API_CONTENT_PROBLEM_UNKNOWN							    	0U      /*!< @brief Content problem - Invalid/Unknown problem */
#define	VGC_API_CONTENT_PROBLEM_CARD_PROBLEM							1U	/*!< @brief Content problem - Card problem (application should read ViewingCard object) */
#define	VGC_API_CONTENT_PROBLEM_CARD_NOT_AUTHORIZED						2U	/*!< @brief Content problem - Card not authorized*/
#define	VGC_API_CONTENT_PROBLEM_CARD_NOT_PAIRED							3U	/*!< @brief Content problem - Card not paired*/
#define	VGC_API_CONTENT_PROBLEM_CARD_ALREADY_CHAINED				    4U	/*!< @brief Content problem - The card is already chained*/
#define	VGC_API_CONTENT_PROBLEM_INVALID_CA_PACKET						5U	/*!< @brief Content problem - Invalid CA packet */
#define	VGC_API_CONTENT_PROBLEM_BLACKOUT						    	6U	/*!< @brief Content problem - There is a blackout on this program. */
#define	VGC_API_CONTENT_PROBLEM_TIME_BLACKOUT							7U	/*!< @brief Content problem - There is a time blackout on this program. */
#define	VGC_API_CONTENT_PROBLEM_CONTENT_EXPIRED							8U	/*!< @brief Content problem - The content has expired */
#define	VGC_API_CONTENT_PROBLEM_LIMIT_EXCEEDED							9U	/*!< @brief Content problem - There is an exceeded limit. Call the function VGC_API_ContentCaInfo_GetExceededLimits() to find out which limit is exceeded.*/
#define	VGC_API_CONTENT_PROBLEM_PURCHASE_WINDOW_CLOSED				    20U	/*!< @brief Content problem - Purchase window for this program is already closed */
#define	VGC_API_CONTENT_PROBLEM_PPV_BLOCKED						    	22U     /*!< @brief Content problem - PPV is blocked (application should read additional error code) */
#define	VGC_API_CONTENT_PROBLEM_CONSUMMATION_WARNING				    23U	/*!< @brief Content problem - Consummation warning */
#define	VGC_API_CONTENT_PROBLEM_PENDING_REPORTBACK						24U	/*!< @brief Content problem - Pending reportback */
#define	VGC_API_CONTENT_PROBLEM_SERVICE_NOT_AUTHORIZED				    25U	/*!< @brief Content problem - Service is not authorized*/
#define	VGC_API_CONTENT_PROBLEM_XTV_PAUSE_AND_RECORDING_NOT_ALLOWED     50U	/*!< @brief Content problem - Pause and recording are not allowed. The user is not PVR subscriber*/
#define VGC_API_CONTENT_PROBLEM_PPV_EXPIRED							    62U     /*!< @brief Content problem - PPV expired */
#define VGC_API_CONTENT_PROBLEM_PPV_BAD_PRICING_TABLE_INDEX			    65U	/*!< @brief Content problem - Bad pricing table index */
#define VGC_API_CONTENT_PROBLEM_SPECIAL_REASON							70U	/*!< @brief Content problem - Special reason or Minimum price */
#define VGC_API_CONTENT_PROBLEM_PPV_IFP_SLOTS_FULL				        71U	/*!< @brief Content problem - Individual Free Preview slots full */
#define VGC_API_CONTENT_PROBLEM_ACCESS_CRITERIA_VALIDATION_FAILURE      72U/*!< @brief Content problem - viewing blocked due to access criteria */

/** @addtogroup VGC_API_CONTENT_PROBLEM_VGS  VGS Specific Content Viewing Problems
*  @{
*/
#define VGC_API_CONTENT_PROBLEM_NO_MATCHING_VECM_FOUND					26U	/*!< @brief Content problem - no matching VECM found.*/
#define VGC_API_CONTENT_PROBLEM_NO_MATCHING_VEMM_FOUND					27U	/*!< @brief Content problem  - no matching VEMM found.*/
#define VGC_API_CONTENT_PROBLEM_NO_HEARTBEAT_RECEIVED					28U	/*!< @brief Content problem - No heartbeat received.*/
#define VGC_API_CONTENT_PROBLEM_SERVICE_PROVIDER_BLACKOUT				29U	/*!< @brief Content problem - The service is blacked out by the provider.*/

/** @}
* End of  VGC_API_CONTENT_PROBLEM_VGS group belonging
*/

/** @}
* End of  VGC_API_CONTENT_PROBLEM group belonging
*/

/** @addtogroup VGC_API_TAPING_PERMISSIONS  Taping Permissions
*  @{
*/
#define VGC_API_ANALOG_TAPING_ALLOWED			0x01     /*!< @brief Taping permission - Analog taping is allowed*/
#define VGC_API_DIGITAL_TAPING_ALLOWED			0x02     /*!< @brief Taping permission - Digital taping is allowed*/
/** @}
* End of  VGC_API_TAPING_PERMISSIONS group belonging
*/

/** @addtogroup VGC_API_USER_ID  User IDs
*  @{
*/
#define	VGC_API_MASTER_USER_ID					0x00U     /*!< @brief User ID - Master user*/
#define	VGC_API_DEFAULT_USER_ID					0xFFU     /*!< @brief User ID - Default user*/
/** @}
* End of  VGC_API_USER_ID group belonging
*/

/** @addtogroup VGC_API_SPECIAL_PARAMETER_VALUES  Special Parameter Values *
* @{
*/
#define VGC_API_INVALID_PIN_CODE                         0xFFFFFFFFU     /*!< @brief Invalid value for PIN code. */
#define VGC_API_INVALID_PURCHASE_OPTION_ID               0xFFFFFFFFU     /*!< @brief Invalid value for Option ID */
#define VGC_API_INVALID_PROMO_ID                         0xFFFFFFFFU     /*!< @brief Invalid value for Promo ID. */
#define VGC_API_INVALID_SYNC_TOKEN                       0xFFFFFFFFU     /*!< @brief Invalid value for Sync Token ID. This means that no SI synchronization information is available.*/
#define VGC_API_NUMBER_OF_PIN_ENTRIES_UNLIMITED          0xFFFFFFFFU     /*!< @brief Unlimited number of PIN attempts */
#define VGC_API_INVALID_STREAM_PID		                  0xFFFFU	       /*!< @brief Invalid stream PID value. This means "any" stream PID*/
#define VGC_API_PPV_PURCHASE_RECEIPT_MAX_SIZE	         16U            /*!< @brief Maximum size of the purchase receipt used for the PPV related queries. */
/** @}
* End of  VGC_API_SPECIAL_PARAMETER_VALUES group belonging
*/

/** @addtogroup VGC_API_PAYMENT_METHOD  Payment Methods
*  @{
*/
#define VGC_API_PAYMENT_METHOD_SMS				0x01U      /*!< @brief Payment method - SMS*/
#define VGC_API_PAYMENT_METHOD_CREDIT_CARD		0x02U      /*!< @brief Payment method - Credit Card*/
#define VGC_API_PAYMENT_METHOD_BONUS_POINTS		0x04U      /*!< @brief Payment method - Bonus Points*/
/** @}
* End of  VGC_API_PAYMENT_METHOD group belonging
*/
/** @}
* End of  VGC_API_DECLARATION group belonging
*/

/*****************************************************************************\
Functions prototypes
The following functions divided into logical groups represented by classes.
\*****************************************************************************/


/** @addtogroup VGC_API_InterfaceControl INTERFACE CONTROL CLASS
This class provides methods for initialization and termination of the 
VGC_API interface
*@{
*/



/*===========================================================================*/
/**  @brief Init method of the VGC_API Interface_Control class.
This method initializes the VGC_API interface of the VGC.
@retval #VGC_API_STATUS_OK if the initialization was done successfully, or
@retval #VGC_API_STATUS_FAIL if the initialization failed.
*/
VGC_API_STATUS VGC_API_Init(void);


/*===========================================================================*/
/**  @brief Term method of the VGC_API Interface_Control class.
This method terminates the VGC_API interface of the VGC.
@retval #VGC_API_STATUS_OK
*/
VGC_API_STATUS VGC_API_Term(void);

/** @}
* End of VGC_API_InterfaceControl group belonging
*/




/** @addtogroup CA_SYSTEM_CONFIGURATION_CLASSES CA SYSTEM CONFIGURATION CLASSES
*  @{
*/


/** @addtogroup VGC_API_SysCaConfig SysCaConfig Class
Object of this class provides methods that  are used to set and retrieve global CA system settings. Only privileged applications are allowed
to instantiate and use this object. Applications must not make contradicting requests through different instances of VGC.
*@{
*/



/*===========================================================================*/
/**  @brief Creates an instance of the SysCaConfig object and returns its handle to the client.
VGC_API allocates and owns the memory for this object. The client must destroy the object
when it is no longer needed.

@param[out] obj_handle - pointer to the object handle to be returned to a client.

@retval #VGC_API_STATUS_OK if the object is created successfully, or
@retval #VGC_API_STATUS_OUT_OF_RESOURCES if there were not enough resources to create the requested object.
*/
VGC_API_STATUS VGC_API_SysCaConfig_CreateObject (VGC_API_Handle *obj_handle);


/*===========================================================================*/
/**  @brief Destroys the specified instance of the SysCaConfig object.
VGC_API releases all the resources used by this object.

@param[in] obj_handle - handle of the object to be destroyed.

@retval #VGC_API_STATUS_OK if the object was destroyed or
@retval #VGC_API_STATUS_OBJECT_NOT_FOUND if an invalid object handle was passed.
*/
VGC_API_STATUS VGC_API_SysCaConfig_DestroyObject (VGC_API_Handle obj_handle);


/*===========================================================================*/
/**  @brief This method retrieves the Version property of the SysCaConfig object.

@param[in] obj_handle - handle of the object on which this operation has to be performed.
@param[out] major_version - pointer to the variable receiving the major_version value.
@param[out] minor_version - pointer to the variable receiving the minor_version value.
@param[out] build_number - pointer to the variable receiving the build_number value.

@retval #VGC_API_STATUS_OK if the operation completed successfully, or
@retval #VGC_API_STATUS_OBJECT_NOT_FOUND if an invalid object handle was passed, or
@retval #VGC_API_STATUS_FAIL if the operation failed.
*/
VGC_API_STATUS VGC_API_SysCaConfig_GetVersion (VGC_API_Handle obj_handle, uint8_t *major_version, uint8_t *minor_version, uint16_t *build_number);


/*===========================================================================*/
/**  @brief For systems that support more than one language, this function sets the current system language for language related operations, such as displaying CA-related OSD.
The default language will usually be English.

@param[in] obj_handle - handle of the object on which this operation has to be performed.
@param[in] language - pointer to the variable that contains the language value.

@retval #VGC_API_STATUS_OK if the operation completed successfully, or
@retval #VGC_API_STATUS_OBJECT_NOT_FOUND if an invalid object handle was passed, or
@retval #VGC_API_STATUS_INVALID_REQUEST if one or more parameters are invalid or
@retval #VGC_API_STATUS_FAIL if the operation failed.
*/
VGC_API_STATUS VGC_API_SysCaConfig_SetCurrentLanguage (VGC_API_Handle obj_handle, IN SYSTEMLANG_ISO639 *language);


/*===========================================================================*/
/**  @brief This method retrieves the CurrentLanguage property of the SysCaConfig object.

@param[in] obj_handle - handle of the object on which this operation has to be performed.
@param[out] language - pointer to the variable receiving the language value.

@retval #VGC_API_STATUS_OK if the operation completed successfully, or
@retval #VGC_API_STATUS_OBJECT_NOT_FOUND if an invalid object handle was passed, or
@retval #VGC_API_STATUS_FAIL if the operation failed.
*/
VGC_API_STATUS VGC_API_SysCaConfig_GetCurrentLanguage (VGC_API_Handle obj_handle, OUT SYSTEMLANG_ISO639 *language);


/*===========================================================================*/
/**  @brief The Customer ID property is not always applicable. Application developers must consult with NDS regarding the
applicability and the specific values.

@param[in] obj_handle - handle of the object on which this operation has to be performed.
@param[in] customer_id - contains the customer_id value for this request.

@retval #VGC_API_STATUS_OK if the operation completed successfully, or
@retval #VGC_API_STATUS_OBJECT_NOT_FOUND if an invalid object handle was passed, or
@retval #VGC_API_STATUS_INVALID_REQUEST if one or more parameters are invalid or
@retval #VGC_API_STATUS_FAIL if the operation failed.
*/
VGC_API_STATUS VGC_API_SysCaConfig_SetCustomerId (VGC_API_Handle obj_handle, uint32_t customer_id);


/*===========================================================================*/
/**  @brief This method retrieves the unique STB identifier.

@param[in] obj_handle - handle of the object on which this operation has to be performed.
@param[out] stb_id - pointer to the variable receiving the unique STB identifier.

@retval #VGC_API_STATUS_OK if the operation completed successfully, or
@retval #VGC_API_STATUS_OBJECT_NOT_FOUND if an invalid object handle was passed, or
@retval #VGC_API_STATUS_FAIL if the operation failed.
*/
VGC_API_STATUS VGC_API_SysCaConfig_GetStbId (VGC_API_Handle obj_handle,  uint32_t *stb_id);


/*===========================================================================*/
/**  @brief This method retrieves the status of the EMM acquisition.

@param[in] obj_handle - handle of the object on which this operation has to be performed.
@param[out] acqusition_active - pointer to the variable receiving EMM acquisition status. Possible values for this variable are either #VGC_YES or #VGC_NO.

@retval #VGC_API_STATUS_OK if the operation completed successfully, or
@retval #VGC_API_STATUS_OBJECT_NOT_FOUND if an invalid object handle was passed, or
@retval #VGC_API_STATUS_FAIL if the operation failed.
*/
VGC_API_STATUS VGC_API_SysCaConfig_IsEmmAcquisitionActive (VGC_API_Handle obj_handle, uint8_t *acqusition_active);

/** @}
* End of VGC_API_SysCaConfig group belonging
*/


/** @addtogroup VGC_API_SubscriberInfo SubscriberInfo Class

Object of this class provides methods that  are used to retrieve subscriber related information and to notify the application when there are changes to this information.
Some methods may require the viewing card to be inserted in order to successfully perform 
*@{
*/



/*===========================================================================*/
/**  @brief Creates an instance of the SubscriberInfo object and returns its handle to the client.
VGC_API allocates and owns the memory for this object. The client must destroy the object
when it is no longer needed.

@param[out] obj_handle - pointer to the object handle to be returned to a client.

@retval #VGC_API_STATUS_OK if the object is created successfully, or
@retval #VGC_API_STATUS_OUT_OF_RESOURCES if there were not enough resources to create the requested object.
*/
VGC_API_STATUS VGC_API_SubscriberInfo_CreateObject (VGC_API_Handle *obj_handle);


/*===========================================================================*/
/**  @brief Destroys the specified instance of the SubscriberInfo object.
VGC_API releases all the resources used by this object.

@param[in] obj_handle - handle of the object to be destroyed.

@retval #VGC_API_STATUS_OK if the object was destroyed or
@retval #VGC_API_STATUS_OBJECT_NOT_FOUND if an invalid object handle was passed.
*/
VGC_API_STATUS VGC_API_SubscriberInfo_DestroyObject (VGC_API_Handle obj_handle);


/*===========================================================================*/
/**  @brief Sets client specific data for this instance of the SubscriberInfo object.
This data can be retrieved at any time by calling VGC_API_SubscriberInfo_GetCookie function.

@param[in] obj_handle - handle of the object to which the cookie has to be set.
@param[in] cookie - the value that has to be set as the cookie.

@retval #VGC_API_STATUS_OK if the data was successfully set, or
@retval #VGC_API_STATUS_OBJECT_NOT_FOUND if an invalid object handle was passed.
*/
VGC_API_STATUS VGC_API_SubscriberInfo_SetCookie(VGC_API_Handle obj_handle, IN void *cookie);


/*===========================================================================*/
/**  @brief Retrieves client specific data from this instance of the SubscriberInfo object.
Returns client specific data that was previously set by the function VGC_API_SubscriberInfo_SetCookie function.

@param[in] obj_handle - handle of the object to which the cookie has to be set.
@param[out] cookie - pointer to the placeholder for the client data.

@retval #VGC_API_STATUS_OK if the data was successfully received, or
@retval #VGC_API_STATUS_OBJECT_NOT_FOUND if an invalid object handle was passed.
*/
VGC_API_STATUS VGC_API_SubscriberInfo_GetCookie(VGC_API_Handle obj_handle, OUT void **cookie);


/*===========================================================================*/
/**  @brief Sets the client notification function for this instance of the SubscriberInfo object.
Sets the notification function that is called by the VGC API every time the
information in the object is updated.
Application is not obliged to set the notification callback. It will still be able to read the most
up-to-date information at any time, but won't be notified about the changes.


@param[in] obj_handle - handle of the object to which the notification function has to be set.
@param[in] pNotify - pointer to the VGC_API_ClientNotify function; a NULL pointer removes the notification function.

@retval #VGC_API_STATUS_OK if the notification function was successfully set, or
@retval #VGC_API_STATUS_OBJECT_NOT_FOUND if an invalid object handle was passed.
*/
VGC_API_STATUS VGC_API_SubscriberInfo_SetClientNotify (VGC_API_Handle obj_handle, VGC_API_ClientNotify *pNotify);


/*===========================================================================*/
/**  @brief This method retrieves the CAS Id property of the SubscriberInfo object.

@param[in] obj_handle - handle of the object on which this operation has to be performed.
@param[out] cas_id - pointer to the variable receiving the CAS ID value.

@retval #VGC_API_STATUS_OK if the operation completed successfully, or
@retval #VGC_API_STATUS_OBJECT_NOT_FOUND if an invalid object handle was passed, or
@retval #VGC_API_STATUS_NOT_READY if the object is not yet ready to return this property.
*/
VGC_API_STATUS VGC_API_SubscriberInfo_GetCasId (VGC_API_Handle obj_handle, uint16_t *cas_id);


/*===========================================================================*/
/**  @brief This method retrieves the Ca Provider ID property of the SubscriberInfo object.

@param[in] obj_handle - handle of the object on which this operation has to be performed.
@param[out] ca_provider_id - pointer to the variable receiving the Ca Provider ID value.

@retval #VGC_API_STATUS_OK if the operation completed successfully, or
@retval #VGC_API_STATUS_OBJECT_NOT_FOUND if an invalid object handle was passed, or
@retval #VGC_API_STATUS_NOT_READY if the object is not yet ready to return this property.
*/
VGC_API_STATUS VGC_API_SubscriberInfo_GetCaProviderId (VGC_API_Handle obj_handle, uint8_t *ca_provider_id);

/*===========================================================================*/
/**  @brief This method retrieves the Subscriber ID property of the SubscriberInfo object.

@param[in] obj_handle - handle of the object on which this operation has to be performed.
@param[out] subscriber_id - pointer to the variable receiving the Subscriber ID value.

@retval #VGC_API_STATUS_OK if the operation completed successfully, or
@retval #VGC_API_STATUS_OBJECT_NOT_FOUND if an invalid object handle was passed, or
@retval #VGC_API_STATUS_NOT_READY if the object is not yet ready to return this property.
*/
VGC_API_STATUS VGC_API_SubscriberInfo_GetSubscriberId (VGC_API_Handle obj_handle, uint32_t *subscriber_id);


/*===========================================================================*/
/**  @brief The list of supported country codes is project-specific.

@param[in] obj_handle - handle of the object on which this operation has to be performed.
@param[out] country - pointer to the variable receiving the country code.

@retval #VGC_API_STATUS_OK if the operation completed successfully, or
@retval #VGC_API_STATUS_OBJECT_NOT_FOUND if an invalid object handle was passed, or
@retval #VGC_API_STATUS_NOT_READY if the object is not yet ready to return this property.
*/
VGC_API_STATUS VGC_API_SubscriberInfo_GetCountryCode (VGC_API_Handle obj_handle, uint32_t *country);


/*===========================================================================*/
/**  @brief Returns the region code used for retrieval of the local time offset from the time offset table (TOT).

@param[in] obj_handle - handle of the object on which this operation has to be performed.
@param[out] region - pointer to the variable receiving the region value.

@retval #VGC_API_STATUS_OK if the operation completed successfully, or
@retval #VGC_API_STATUS_OBJECT_NOT_FOUND if an invalid object handle was passed, or
@retval #VGC_API_STATUS_NOT_READY if the object is not yet ready to return this property.
*/
VGC_API_STATUS VGC_API_SubscriberInfo_GetRegion (VGC_API_Handle obj_handle, uint8_t *region);


/*===========================================================================*/
/**  @brief Retrieves subscriber's ZIP code. The application must allocate 8 bytes array for this property.

@param[in] obj_handle - handle of the object on which this operation has to be performed.
@param[out] zip_code - pointer to the variable receiving the zip_code value.
@param[in,out] zip_code_size - specifies the allocated size for the zip_code array on entrance and the actual returned data size upon return.

@retval #VGC_API_STATUS_OK if the operation completed successfully, or
@retval #VGC_API_STATUS_OBJECT_NOT_FOUND if an invalid object handle was passed, or
@retval #VGC_API_STATUS_INVALID_REQUEST if one or more parameters are invalid or
@retval #VGC_API_STATUS_INSUFFICIENT_BUFFER_SIZE if the provided buffer is too small, or
@retval #VGC_API_STATUS_NOT_READY if the object is not yet ready to return this property.
*/
VGC_API_STATUS VGC_API_SubscriberInfo_GetZipCode (VGC_API_Handle obj_handle, OUT_ARRAY uint8_t *zip_code, IN_OUT uint32_t *zip_code_size);


/*===========================================================================*/
/**  @brief Retrieves the currency ID that this subscriber is configured to pay with. Refer to NDS manual for the list of possible values.

@param[in] obj_handle - handle of the object on which this operation has to be performed.
@param[out] currency - pointer to the variable receiving the currency value.

@retval #VGC_API_STATUS_OK if the operation completed successfully, or
@retval #VGC_API_STATUS_OBJECT_NOT_FOUND if an invalid object handle was passed, or
@retval #VGC_API_STATUS_NOT_READY if the object is not yet ready to return this property.
*/
VGC_API_STATUS VGC_API_SubscriberInfo_GetCurrencyId (VGC_API_Handle obj_handle, uint16_t *currency);


/*===========================================================================*/
/**  @brief Retrieves the SI association info. It is most frequently used for Bouquet filtering.
The format of this field is project-specific.

@param[in] obj_handle - handle of the object on which this operation has to be performed.
@param[out] si_info - pointer to the variable receiving the si_info value.

@retval #VGC_API_STATUS_OK if the operation completed successfully, or
@retval #VGC_API_STATUS_OBJECT_NOT_FOUND if an invalid object handle was passed, or
@retval #VGC_API_STATUS_NOT_READY if the object is not yet ready to return this property.
*/
VGC_API_STATUS VGC_API_SubscriberInfo_GetSiInfo (VGC_API_Handle obj_handle, uint32_t *si_info);


/*===========================================================================*/
/**  @brief Checks if the viewing card is authorized by the operator.

@param[in] obj_handle - handle of the object on which this operation has to be performed.
@param[out] authorized - pointer to the variable receiving the authorized status. Possible values for this variable are either #VGC_YES or #VGC_NO.

@retval #VGC_API_STATUS_OK if the operation completed successfully, or
@retval #VGC_API_STATUS_OBJECT_NOT_FOUND if an invalid object handle was passed, or
@retval #VGC_API_STATUS_NOT_READY if the object is not yet ready to return this property.
*/
VGC_API_STATUS VGC_API_SubscriberInfo_IsCardAuthorized (VGC_API_Handle obj_handle, uint8_t *authorized);


/*===========================================================================*/
/**  @brief Checks if the viewing card is paired to this STB.

@param[in] obj_handle - handle of the object on which this operation has to be performed.
@param[out] paired - pointer to the variable receiving the paired status. Possible values for this variable are either #VGC_YES or #VGC_NO.

@retval #VGC_API_STATUS_OK if the operation completed successfully, or
@retval #VGC_API_STATUS_OBJECT_NOT_FOUND if an invalid object handle was passed, or
@retval #VGC_API_STATUS_NOT_READY if the object is not yet ready to return this property.
*/
VGC_API_STATUS VGC_API_SubscriberInfo_IsCardPaired (VGC_API_Handle obj_handle, uint8_t *paired);


/*===========================================================================*/
/**  @brief Checks if content recording is allowed to this subscriber.

@param[in] obj_handle - handle of the object on which this operation has to be performed.
@param[out] recording_allowed - pointer to the variable receiving the recording_allowed status. Possible values for this variable are either #VGC_YES or #VGC_NO.

@retval #VGC_API_STATUS_OK if the operation completed successfully, or
@retval #VGC_API_STATUS_OBJECT_NOT_FOUND if an invalid object handle was passed, or
@retval #VGC_API_STATUS_PROPERTY_NOT_AVAILABLE if this property is not available in the current system
@retval #VGC_API_STATUS_NOT_READY if the object is not yet ready to return this property.
*/
VGC_API_STATUS VGC_API_SubscriberInfo_IsRecordingAllowed (VGC_API_Handle obj_handle, uint8_t *recording_allowed);


/*===========================================================================*/
/**  @brief Checks if this subscriber is allowed to use the review buffer feature of the PVR STB.

@param[in] obj_handle - handle of the object on which this operation has to be performed.
@param[out] review_allowed - pointer to the variable receiving the review_allowed status. Possible values for this variable are either #VGC_YES or #VGC_NO.

@retval #VGC_API_STATUS_OK if the operation completed successfully, or
@retval #VGC_API_STATUS_OBJECT_NOT_FOUND if an invalid object handle was passed, or
@retval #VGC_API_STATUS_PROPERTY_NOT_AVAILABLE if this property is not available in the current system
@retval #VGC_API_STATUS_NOT_READY if the object is not yet ready to return this property.
*/
VGC_API_STATUS VGC_API_SubscriberInfo_IsReviewAllowed (VGC_API_Handle obj_handle, uint8_t *review_allowed);


/*===========================================================================*/
/**  @brief Checks if this subscriber is defined as PVR subscriber.

@param[in] obj_handle - handle of the object on which this operation has to be performed.
@param[out] pvr_subscriber - pointer to the variable receiving the pvr_subscriber status. Possible values for this variable are either #VGC_YES or #VGC_NO.

@retval #VGC_API_STATUS_OK if the operation completed successfully, or
@retval #VGC_API_STATUS_OBJECT_NOT_FOUND if an invalid object handle was passed, or
@retval #VGC_API_STATUS_NOT_READY if the object is not yet ready to return this property.
*/
VGC_API_STATUS VGC_API_SubscriberInfo_IsPvrSubscriber (VGC_API_Handle obj_handle, uint8_t *pvr_subscriber);


/*===========================================================================*/
/**  @brief Checks if this subscriber is allowed to purchase IPPVs.

@param[in] obj_handle - handle of the object on which this operation has to be performed.
@param[out] ippv_subscriber - pointer to the variable receiving the ippv_subscriber status. Possible values for this variable are either #VGC_YES or #VGC_NO.

@retval #VGC_API_STATUS_OK if the operation completed successfully, or
@retval #VGC_API_STATUS_OBJECT_NOT_FOUND if an invalid object handle was passed, or
@retval #VGC_API_STATUS_PROPERTY_NOT_AVAILABLE if this property is not available in the current system
@retval #VGC_API_STATUS_NOT_READY if the object is not yet ready to return this property.
*/
VGC_API_STATUS VGC_API_SubscriberInfo_IsIppvSubscriber (VGC_API_Handle obj_handle, uint8_t *ippv_subscriber);

/** @}
* End of VGC_API_SubscriberInfo group belonging
*/


/** @}
* End of CA_SYSTEM_CONFIGURATION_CLASSES group belonging
*/

/** @addtogroup CA_CLIENT_CONFIGURATION_CLASSES CA CLIENT CONFIGURATION INFORMATION CLASSES
*  @{
*/


/** @addtogroup VGC_API_EntitlementInfo EntitlementInfo Class

Object of this class provides methods that  are used to retrieve the information about supported CA system features.
They also provide the amounts of security slots available in the viewing card to support those features.
*@{
*/



/*===========================================================================*/
/**  @brief Creates an instance of the EntitlementInfo object and returns its handle to the client.
VGC_API allocates and owns the memory for this object. The client must destroy the object
when it is no longer needed.

@param[out] obj_handle - pointer to the object handle to be returned to a client.

@retval #VGC_API_STATUS_OK if the object is created successfully, or
@retval #VGC_API_STATUS_OUT_OF_RESOURCES if there were not enough resources to create the requested object.
*/
VGC_API_STATUS VGC_API_EntitlementInfo_CreateObject (VGC_API_Handle *obj_handle);


/*===========================================================================*/
/**  @brief Destroys the specified instance of the EntitlementInfo object.
VGC_API releases all the resources used by this object.

@param[in] obj_handle - handle of the object to be destroyed.

@retval #VGC_API_STATUS_OK if the object was destroyed or
@retval #VGC_API_STATUS_OBJECT_NOT_FOUND if an invalid object handle was passed.
*/
VGC_API_STATUS VGC_API_EntitlementInfo_DestroyObject (VGC_API_Handle obj_handle);


/*===========================================================================*/
/**  @brief Sets client specific data for this instance of the EntitlementInfo object.
This data can be retrieved at any time by calling VGC_API_EntitlementInfo_GetCookie function.

@param[in] obj_handle - handle of the object to which the cookie has to be set.
@param[in] cookie - the value that has to be set as the cookie.

@retval #VGC_API_STATUS_OK if the data was successfully set, or
@retval #VGC_API_STATUS_OBJECT_NOT_FOUND if an invalid object handle was passed.
*/
VGC_API_STATUS VGC_API_EntitlementInfo_SetCookie(VGC_API_Handle obj_handle, IN void *cookie);


/*===========================================================================*/
/**  @brief Retrieves client specific data from this instance of the EntitlementInfo object.
Returns client specific data that was previously set by the function VGC_API_EntitlementInfo_SetCookie function.

@param[in] obj_handle - handle of the object to which the cookie has to be set.
@param[out] cookie - pointer to the placeholder for the client data.

@retval #VGC_API_STATUS_OK if the data was successfully received, or
@retval #VGC_API_STATUS_OBJECT_NOT_FOUND if an invalid object handle was passed.
*/
VGC_API_STATUS VGC_API_EntitlementInfo_GetCookie(VGC_API_Handle obj_handle, OUT void **cookie);


/*===========================================================================*/
/**  @brief Sets the client notification function for this instance of the EntitlementInfo object.
Sets the notification function that is called by the VGC API every time the
information in the object is updated.
Application is not obliged to set the notification callback. It will still be able to read the most
up-to-date information at any time, but won't be notified about the changes.


@param[in] obj_handle - handle of the object to which the notification function has to be set.
@param[in] pNotify - pointer to the VGC_API_ClientNotify function; a NULL pointer removes the notification function.

@retval  #VGC_API_STATUS_OK if the notification function was successfully set, or
@retval #VGC_API_STATUS_OBJECT_NOT_FOUND if an invalid object handle was passed.
*/
VGC_API_STATUS VGC_API_EntitlementInfo_SetClientNotify (VGC_API_Handle obj_handle, IN VGC_API_ClientNotify *pNotify);


/*===========================================================================*/
/**  @brief Checks if CA system supports IPPV functionality.
If it is supported, then the number of IPPV slots tells application how many events can be purchased simultaneously.

@param[in] obj_handle - handle of the object on which this operation has to be performed.
@param[out] ippv_support - pointer to the variable receiving the ippv_support status. Possible values for this variable are either #VGC_YES or #VGC_NO.

@retval #VGC_API_STATUS_OK if the operation completed successfully, or
@retval #VGC_API_STATUS_OBJECT_NOT_FOUND if an invalid object handle was passed, or
@retval #VGC_API_STATUS_FAIL if the operation failed, or
@retval #VGC_API_STATUS_CARD_ERROR if there is a card problem.
@retval #VGC_API_STATUS_PROPERTY_NOT_AVAILABLE if this property is not available in the current system
*/
VGC_API_STATUS VGC_API_EntitlementInfo_IsIppvSupported (VGC_API_Handle obj_handle, uint8_t *ippv_support);


/*===========================================================================*/
/**  @brief Checks if CA system supports OPPV functionality.
If it is supported, then the number of OPPV slots tells application how many events can be authorized simultaneously.

@param[in] obj_handle - handle of the object on which this operation has to be performed.
@param[out] oppv_support - pointer to the variable receiving the oppv_support status. Possible values for this variable are either #VGC_YES or #VGC_NO.

@retval #VGC_API_STATUS_OK if the operation completed successfully, or
@retval #VGC_API_STATUS_OBJECT_NOT_FOUND if an invalid object handle was passed, or
@retval #VGC_API_STATUS_FAIL if the operation failed, or
@retval #VGC_API_STATUS_CARD_ERROR if there is a card problem.
@retval #VGC_API_STATUS_PROPERTY_NOT_AVAILABLE if this property is not available in the current system
*/
VGC_API_STATUS VGC_API_EntitlementInfo_IsOppvSupported (VGC_API_Handle obj_handle, uint8_t *oppv_support);


/*===========================================================================*/
/**  @brief Checks if CA system supports IPPV rental functionality.

@param[in] obj_handle - handle of the object on which this operation has to be performed.
@param[out] rental_support - pointer to the variable receiving the rental_support status. Possible values for this variable are either #VGC_YES or #VGC_NO.

@retval #VGC_API_STATUS_OK if the operation completed successfully, or
@retval #VGC_API_STATUS_OBJECT_NOT_FOUND if an invalid object handle was passed, or
@retval #VGC_API_STATUS_FAIL if the operation failed, or
@retval #VGC_API_STATUS_CARD_ERROR if there is a card problem.
@retval #VGC_API_STATUS_PROPERTY_NOT_AVAILABLE if this property is not available in the current system
*/
VGC_API_STATUS VGC_API_EntitlementInfo_IsRentalSupported (VGC_API_Handle obj_handle, uint8_t *rental_support);


/*===========================================================================*/
/**  @brief Checks if CA system supports IPPV live rental functionality.

@param[in] obj_handle - handle of the object on which this operation has to be performed.
@param[out] live_rental_support - pointer to the variable receiving the live_rental_support status. Possible values for this variable are either #VGC_YES or #VGC_NO.

@retval #VGC_API_STATUS_OK if the operation completed successfully, or
@retval #VGC_API_STATUS_OBJECT_NOT_FOUND if an invalid object handle was passed, or
@retval #VGC_API_STATUS_FAIL if the operation failed, or
@retval #VGC_API_STATUS_CARD_ERROR if there is a card problem.
@retval #VGC_API_STATUS_PROPERTY_NOT_AVAILABLE if this property is not available in the current system
*/
VGC_API_STATUS VGC_API_EntitlementInfo_IsLiveRentalSupported (VGC_API_Handle obj_handle, uint8_t *live_rental_support);


/*===========================================================================*/
/**  @brief Checks if CA system supports consummation warning functionality.

@param[in] obj_handle - handle of the object on which this operation has to be performed.
@param[out] consummation_warning_support - pointer to the variable receiving the consummation_warning_support status. Possible values for this variable are either #VGC_YES or #VGC_NO.

@retval #VGC_API_STATUS_OK if the operation completed successfully, or
@retval #VGC_API_STATUS_OBJECT_NOT_FOUND if an invalid object handle was passed, or
@retval #VGC_API_STATUS_FAIL if the operation failed, or
@retval #VGC_API_STATUS_CARD_ERROR if there is a card problem.
*/
VGC_API_STATUS VGC_API_EntitlementInfo_IsConsummationWarningSupported (VGC_API_Handle obj_handle, uint8_t *consummation_warning_support);


/*===========================================================================*/
/**  @brief Checks if CA system supports Individual Free Preview functionality.

@param[in] obj_handle - handle of the object on which this operation has to be performed.
@param[out] ifp_support - pointer to the variable receiving the ifp_support status. Possible values for this variable are either #VGC_YES or #VGC_NO.

@retval #VGC_API_STATUS_OK if the operation completed successfully, or
@retval #VGC_API_STATUS_OBJECT_NOT_FOUND if an invalid object handle was passed, or
@retval #VGC_API_STATUS_FAIL if the operation failed, or
@retval #VGC_API_STATUS_CARD_ERROR if there is a card problem.
@retval #VGC_API_STATUS_PROPERTY_NOT_AVAILABLE if this property is not available in the current system
*/
VGC_API_STATUS VGC_API_EntitlementInfo_IsIfpSupported (VGC_API_Handle obj_handle, uint8_t *ifp_support);


/*===========================================================================*/
/**  @brief Retrieves the number of the subscription slots in the viewing card.

@param[in] obj_handle - handle of the object on which this operation has to be performed.
@param[out] num_slots - pointer to the variable receiving the number of subscription slots in the viewing card.

@retval #VGC_API_STATUS_OK if the operation completed successfully, or
@retval #VGC_API_STATUS_OBJECT_NOT_FOUND if an invalid object handle was passed, or
@retval #VGC_API_STATUS_FAIL if the operation failed, or
@retval #VGC_API_STATUS_CARD_ERROR if there is a card problem.
*/
VGC_API_STATUS VGC_API_EntitlementInfo_GetNumberOfSubscriptionSlots (VGC_API_Handle obj_handle, uint32_t *num_slots);

/*===========================================================================*/
/**  @brief Retrieves the number of the subscription slots in the viewing card.

@param[in] obj_handle - handle of the object on which this operation has to be performed.
@param[out] num_bitmap_slots - pointer to the variable receiving the number of subscription bitmap slots in the viewing card.

@retval #VGC_API_STATUS_OK if the operation completed successfully, or
@retval #VGC_API_STATUS_OBJECT_NOT_FOUND if an invalid object handle was passed, or
@retval #VGC_API_STATUS_INVALID_REQUEST if one or more parameters are invalid or
@retval #VGC_API_STATUS_FAIL if the operation failed.
*/
VGC_API_STATUS VGC_API_EntitlementInfo_GetNumberOfSubscriptionBitmapSlots(VGC_API_Handle obj_handle, uint32_t *num_bitmap_slots);

/*===========================================================================*/
/**  @brief Retrieves the number of the OPPV slots in the viewing card.

@param[in] obj_handle - handle of the object on which this operation has to be performed.
@param[out] num_slots - pointer to the variable receiving the number of OPPV slots in the viewing card.

@retval #VGC_API_STATUS_OK if the operation completed successfully, or
@retval #VGC_API_STATUS_OBJECT_NOT_FOUND if an invalid object handle was passed, or
@retval #VGC_API_STATUS_FAIL if the operation failed, or
@retval #VGC_API_STATUS_CARD_ERROR if there is a card problem.
*/
VGC_API_STATUS VGC_API_EntitlementInfo_GetNumberOfOppvSlots (VGC_API_Handle obj_handle, uint32_t *num_slots);


/*===========================================================================*/
/**  @brief Retrieves the number of the account slots in the viewing card.

@param[in] obj_handle - handle of the object on which this operation has to be performed.
@param[out] num_slots - pointer to the variable receiving the number of account slots in the viewing card.

@retval #VGC_API_STATUS_OK if the operation completed successfully, or
@retval #VGC_API_STATUS_OBJECT_NOT_FOUND if an invalid object handle was passed, or
@retval #VGC_API_STATUS_FAIL if the operation failed, or
@retval #VGC_API_STATUS_CARD_ERROR if there is a card problem.
*/
VGC_API_STATUS VGC_API_EntitlementInfo_GetNumberOfAccountSlots (VGC_API_Handle obj_handle, uint32_t *num_slots);


/*===========================================================================*/
/**  @brief Retrieves the number of the IPPV slots in the viewing card.

@param[in] obj_handle - handle of the object on which this operation has to be performed.
@param[out] num_slots - pointer to the variable receiving the number of IPPV slots in the viewing card.

@retval #VGC_API_STATUS_OK if the operation completed successfully, or
@retval #VGC_API_STATUS_OBJECT_NOT_FOUND if an invalid object handle was passed, or
@retval #VGC_API_STATUS_FAIL if the operation failed, or
@retval #VGC_API_STATUS_CARD_ERROR if there is a card problem.
*/
VGC_API_STATUS VGC_API_EntitlementInfo_GetNumberOfIppvSlots (VGC_API_Handle obj_handle, uint32_t *num_slots);


/*===========================================================================*/
/**  @brief Retrieves the number of the IFP slots in the viewing card.

@param[in] obj_handle - handle of the object on which this operation has to be performed.
@param[out] num_slots - pointer to the variable receiving the number of IFP slots in the viewing card.

@retval #VGC_API_STATUS_OK if the operation completed successfully, or
@retval #VGC_API_STATUS_OBJECT_NOT_FOUND if an invalid object handle was passed, or
@retval #VGC_API_STATUS_FAIL if the operation failed, or
@retval #VGC_API_STATUS_CARD_ERROR if there is a card problem.
*/
VGC_API_STATUS VGC_API_EntitlementInfo_GetNumberOfIfpSlots (VGC_API_Handle obj_handle, uint32_t *num_slots);

/** @}
* End of VGC_API_EntitlementInfo group belonging
*/


/** @addtogroup VGC_API_SubscriptionSlot SubscriptionSlot Class
Object of this class provides methods that  are intended to retrieve the subscriber entitlement information stored in subscription slots.
The overall amount of the available subscription slots can be obtained via EntitlementInfo object
*@{
*/



/*===========================================================================*/
/**  @brief Creates an instance of the SubscriptionSlot object and returns its handle to the client.
VGC_API allocates and owns the memory for this object. The client must destroy the object
when it is no longer needed.

@param[out] obj_handle - pointer to the object handle to be returned to a client.

@retval #VGC_API_STATUS_OK if the object is created successfully, or
@retval #VGC_API_STATUS_OUT_OF_RESOURCES if there were not enough resources to create the requested object.
*/
VGC_API_STATUS VGC_API_SubscriptionSlot_CreateObject (VGC_API_Handle *obj_handle);


/*===========================================================================*/
/**  @brief Destroys the specified instance of the SubscriptionSlot object.
VGC_API releases all the resources used by this object.

@param[in] obj_handle - handle of the object to be destroyed.

@retval #VGC_API_STATUS_OK if the object was destroyed or
@retval #VGC_API_STATUS_OBJECT_NOT_FOUND if an invalid object handle was passed.
*/
VGC_API_STATUS VGC_API_SubscriptionSlot_DestroyObject (VGC_API_Handle obj_handle);

/*===========================================================================*/
/**  @brief Sets the client notification function for this instance of the SubscriptionSlot object.
Sets the notification function that is called by the VGC API every time the
information in the object is updated.
Application is notified every time any property of the requested slot is changed.


@param[in] obj_handle - handle of the object to which the notification function has to be set.
@param[in] pNotify - pointer to the VGC_API_ClientNotify function; a NULL pointer removes the notification function.

  @retval  #VGC_API_STATUS_OK if the notification function was successfully set, or
  @retval #VGC_API_STATUS_OBJECT_NOT_FOUND if an invalid object handle was passed.
*/
VGC_API_STATUS VGC_API_SubscriptionSlot_SetClientNotify (VGC_API_Handle obj_handle, VGC_API_ClientNotify *pNotify);


/*===========================================================================*/
/**  @brief Associates this object instance with specific subscription slot number.

@param[in] obj_handle - handle of the object on which this operation has to be performed.
@param[in] slot_num - contains the slot_num value for this request.

@retval #VGC_API_STATUS_OK if the operation completed successfully, or
@retval #VGC_API_STATUS_OBJECT_NOT_FOUND if an invalid object handle was passed, or
@retval #VGC_API_STATUS_INVALID_REQUEST if one or more parameters are invalid or
@retval #VGC_API_STATUS_FAIL if the operation failed, or
@retval #VGC_API_STATUS_CARD_ERROR if there is a card problem.
*/
VGC_API_STATUS VGC_API_SubscriptionSlot_SetSlotNumber (VGC_API_Handle obj_handle, uint32_t slot_num);


/*===========================================================================*/
/**  @brief Retrieves CA Service ID value from the requested slot.

@param[in] obj_handle - handle of the object on which this operation has to be performed.
@param[out] ca_service_id - pointer to the variable receiving the ca_service_id value.

@retval #VGC_API_STATUS_OK if the operation completed successfully, or
@retval #VGC_API_STATUS_OBJECT_NOT_FOUND if an invalid object handle was passed, or
@retval #VGC_API_STATUS_INVALID_REQUEST if one or more parameters are invalid or
@retval #VGC_API_STATUS_FAIL if the operation failed, or
@retval #VGC_API_STATUS_CARD_ERROR if there is a card problem.
*/
VGC_API_STATUS VGC_API_SubscriptionSlot_GetCaServiceId (VGC_API_Handle obj_handle, uint32_t *ca_service_id);


/*===========================================================================*/
/**  @brief Retrieves the expiration date of the requested slot.
If the retrieved value is equal to #VGC_SYSTEMTIME_TIMEDATE_UNAVAILABLE this means that the expiration date information is not available

@param[in] obj_handle - handle of the object on which this operation has to be performed.
@param[out] exp_date - pointer to the variable receiving the slot expiration date value.

@retval #VGC_API_STATUS_OK if the operation completed successfully, or
@retval #VGC_API_STATUS_OBJECT_NOT_FOUND if an invalid object handle was passed, or
@retval #VGC_API_STATUS_INVALID_REQUEST if one or more parameters are invalid or
@retval #VGC_API_STATUS_FAIL if the operation failed, or
@retval #VGC_API_STATUS_CARD_ERROR if there is a card problem.
*/
VGC_API_STATUS VGC_API_SubscriptionSlot_GetExpirationDate (VGC_API_Handle obj_handle, SYSTEMTIME_TIMEDATE *exp_date);


/** @}
* End of VGC_API_SubscriptionSlot group belonging
*/

/** @addtogroup VGC_API_SubscriptionBitmapSlot SubscriptionBitmapSlot Class
Object of this class provides methods that  are intended to retrieve the subscriber entitlement information stored in subscription bitmap slots.
The overall amount of the available subscription slots can be obtained via EntitlementInfo object
*@{
*/
/** @addtogroup VGC_API_SUBSCRIPTION_BITMAP_SLOT_DEFS Definitions for SubscriptionBitmap Slot
*  @{
*/
#define VGC_API_SUBSCRIPTION_BITMAP_SLOT_MAX_BITMAP_SIZE   32U  /*!< @brief The maximum size of the service bitmap used by  SubscriptionBitmap Slot. */
/** @}
* End of  VGC_API_SUBSCRIPTION_BITMAP_SLOT_DEFS group belonging
*/


/*===========================================================================*/
/**  @brief Creates an instance of the SubscriptionBitmapSlot object and returns its handle to the client.
VGC_API allocates and owns the memory for this object. The client must destroy the object
when it is no longer needed.

@param[out] obj_handle - pointer to the object handle to be returned to a client.

@retval #VGC_API_STATUS_OK if the object is created successfully, or
@retval #VGC_API_STATUS_OUT_OF_RESOURCES if there were not enough resources to create the requested object.
*/
VGC_API_STATUS VGC_API_SubscriptionBitmapSlot_CreateObject (VGC_API_Handle *obj_handle);


/*===========================================================================*/
/**  @brief Destroys the specified instance of the SubscriptionBitmapSlot object.
VGC_API releases all the resources used by this object.

@param[in] obj_handle - handle of the object to be destroyed.

@retval #VGC_API_STATUS_OK if the object was destroyed or
@retval #VGC_API_STATUS_OBJECT_NOT_FOUND if an invalid object handle was passed.
*/
VGC_API_STATUS VGC_API_SubscriptionBitmapSlot_DestroyObject (VGC_API_Handle obj_handle);

/*===========================================================================*/
/**  @brief Sets the client notification function for this instance of the BitmapSlot object.
Sets the notification function that is called by the VGC API every time the
information in the object is updated.
Application is notified every time any property of the requested slot is changed.


@param[in] obj_handle - handle of the object to which the notification function has to be set.
@param[in] pNotify - pointer to the VGC_API_ClientNotify function; a NULL pointer removes the notification function.

  @retval  #VGC_API_STATUS_OK if the notification function was successfully set, or
  @retval #VGC_API_STATUS_OBJECT_NOT_FOUND if an invalid object handle was passed.
*/
VGC_API_STATUS VGC_API_SubscriptionBitmapSlot_SetClientNotify (VGC_API_Handle obj_handle, VGC_API_ClientNotify *pNotify);

/*===========================================================================*/
/**  @brief Associates this object instance with specific subscription bitmap slot number.

@param[in] obj_handle - handle of the object on which this operation has to be performed.
@param[in] slot_num - contains the slot_num value for this request.

@retval #VGC_API_STATUS_OK if the operation completed successfully, or
@retval #VGC_API_STATUS_OBJECT_NOT_FOUND if an invalid object handle was passed, or
@retval #VGC_API_STATUS_INVALID_REQUEST if one or more parameters are invalid or
@retval #VGC_API_STATUS_FAIL if the operation failed, or
@retval #VGC_API_STATUS_CARD_ERROR if there is a card problem.
*/
VGC_API_STATUS VGC_API_SubscriptionBitmapSlot_SetSlotNumber (VGC_API_Handle obj_handle, uint32_t slot_num);
/*===========================================================================*/
/**  @brief Retrieves the expiration date of the requested slot.
If the retrieved value is equal to #VGC_SYSTEMTIME_TIMEDATE_UNAVAILABLE this means that the expiration date information is not available

@param[in] obj_handle - handle of the object on which this operation has to be performed.
@param[out] exp_date - pointer to the variable receiving the expiration date value.

@retval #VGC_API_STATUS_OK if the operation completed successfully, or
@retval #VGC_API_STATUS_OBJECT_NOT_FOUND if an invalid object handle was passed, or
@retval #VGC_API_STATUS_INVALID_REQUEST if one or more parameters are invalid or
@retval #VGC_API_STATUS_FAIL if the operation failed, or
@retval #VGC_API_STATUS_CARD_ERROR if there is a card problem.
*/
VGC_API_STATUS VGC_API_SubscriptionBitmapSlot_GetExpirationDate (VGC_API_Handle obj_handle, SYSTEMTIME_TIMEDATE *exp_date);
/*===========================================================================*/
/**  @brief Retrieves service bitmap array from the requested slot. Each bit in the bitmap represents a service. 
Service with ID equal to base_service_id is represented by the first bit in the bitmap.

@param[in] obj_handle - handle of the object on which this operation has to be performed.
@param[out] bitmap - pointer to the array of "uint8_t" type that receives the service bitmap value. The size of bitmap is defined by #VGC_API_SUBSCRIPTION_BITMAP_SLOT_MAX_BITMAP_SIZE
@param[in,out] bitmap_size - specifies the allocated size for the bitmap array on entrance and the actual returned data size upon return.

@retval #VGC_API_STATUS_OK if the operation completed successfully, or
@retval #VGC_API_STATUS_OBJECT_NOT_FOUND if an invalid object handle was passed, or
@retval #VGC_API_STATUS_INVALID_REQUEST if one or more parameters are invalid or
@retval #VGC_API_STATUS_FAIL if the operation failed, or
@retval #VGC_API_STATUS_CARD_ERROR if there is a card problem.
*/
VGC_API_STATUS VGC_API_SubscriptionBitmapSlot_GetCaServiceIdBitmap (VGC_API_Handle obj_handle, OUT_ARRAY uint8_t *bitmap, IN_OUT uint32_t *bitmap_size);
/*===========================================================================*/
/**  @brief Retrieves service ID base (offset) value. 
Service with ID equal to base_service_id is represented by the first bit in the bitmap.

@param[in] obj_handle - handle of the object on which this operation has to be performed.
@param[out] base_service_id - pointer to the variable receiving the base_service_id value.

@retval #VGC_API_STATUS_OK if the operation completed successfully, or
@retval #VGC_API_STATUS_OBJECT_NOT_FOUND if an invalid object handle was passed, or
@retval #VGC_API_STATUS_INVALID_REQUEST if one or more parameters are invalid or
@retval #VGC_API_STATUS_FAIL if the operation failed, or
@retval #VGC_API_STATUS_CARD_ERROR if there is a card problem.
*/
VGC_API_STATUS VGC_API_SubscriptionBitmapSlot_GetBaseCaServiceId(VGC_API_Handle obj_handle, uint32_t *base_service_id);

/** @}
* End of VGC_API_SubscriptionBitmapSlot group belonging
*/


/** @addtogroup VGC_API_OppvSlot OppvSlot Class
Object of this class provides methods that  are intended to retrieve the subscriber entitlement information stored in OPPV slots.
The overall amount of the available subscription slots can be obtained via EntitlementInfo object

*@{
*/



/*===========================================================================*/
/**  @brief Creates an instance of the OppvSlot object and returns its handle to the client.
VGC_API allocates and owns the memory for this object. The client must destroy the object
when it is no longer needed.

@param[out] obj_handle - pointer to the object handle to be returned to a client.

@retval #VGC_API_STATUS_OK if the object is created successfully, or
@retval #VGC_API_STATUS_OUT_OF_RESOURCES if there were not enough resources to create the requested object.
*/
VGC_API_STATUS VGC_API_OppvSlot_CreateObject (VGC_API_Handle *obj_handle);


/*===========================================================================*/
/**  @brief Destroys the specified instance of the OppvSlot object.
VGC_API releases all the resources used by this object.

@param[in] obj_handle - handle of the object to be destroyed.

@retval #VGC_API_STATUS_OK if the object was destroyed or
@retval #VGC_API_STATUS_OBJECT_NOT_FOUND if an invalid object handle was passed.
*/
VGC_API_STATUS VGC_API_OppvSlot_DestroyObject (VGC_API_Handle obj_handle);

/*===========================================================================*/
/**  @brief Sets the client notification function for this instance of the OppvSlot object.
Sets the notification function that is called by the VGC API every time the
information in the object is updated.
Application is notified every time any property of the requested slot is changed.


@param[in] obj_handle - handle of the object to which the notification function has to be set.
@param[in] pNotify - pointer to the VGC_API_ClientNotify function; a NULL pointer removes the notification function.

  @retval  #VGC_API_STATUS_OK if the notification function was successfully set, or
  @retval #VGC_API_STATUS_OBJECT_NOT_FOUND if an invalid object handle was passed.
*/
VGC_API_STATUS VGC_API_OppvSlot_SetClientNotify (VGC_API_Handle obj_handle, VGC_API_ClientNotify *pNotify);

/*===========================================================================*/
/**  @brief Associates this object instance with specific OPPV slot number.

@param[in] obj_handle - handle of the object on which this operation has to be performed.
@param[in] slot_num - contains the slot_num value for this request.

@retval #VGC_API_STATUS_OK if the operation completed successfully, or
@retval #VGC_API_STATUS_OBJECT_NOT_FOUND if an invalid object handle was passed, or
@retval #VGC_API_STATUS_INVALID_REQUEST if one or more parameters are invalid or
@retval #VGC_API_STATUS_FAIL if the operation failed, or
@retval #VGC_API_STATUS_CARD_ERROR if there is a card problem.
*/
VGC_API_STATUS VGC_API_OppvSlot_SetSlotNumber (VGC_API_Handle obj_handle, uint32_t slot_num);


/*===========================================================================*/
/**  @brief Retrieves CA Service ID value from the requested slot.

@param[in] obj_handle - handle of the object on which this operation has to be performed.
@param[out] ca_service_id - pointer to the variable receiving the ca_service_id value.

@retval #VGC_API_STATUS_OK if the operation completed successfully, or
@retval #VGC_API_STATUS_OBJECT_NOT_FOUND if an invalid object handle was passed, or
@retval #VGC_API_STATUS_INVALID_REQUEST if one or more parameters are invalid or
@retval #VGC_API_STATUS_FAIL if the operation failed, or
@retval #VGC_API_STATUS_CARD_ERROR if there is a card problem.
*/
VGC_API_STATUS VGC_API_OppvSlot_GetCaServiceId (VGC_API_Handle obj_handle, uint32_t *ca_service_id);


/*===========================================================================*/
/**  @brief Retrieves the expiration date of the requested slot.
If the retrieved value is equal to #VGC_SYSTEMTIME_TIMEDATE_UNAVAILABLE this means that the expiration date information is not available

@param[in] obj_handle - handle of the object on which this operation has to be performed.
@param[out] exp_date - pointer to the variable receiving the expiration date value.

@retval #VGC_API_STATUS_OK if the operation completed successfully, or
@retval #VGC_API_STATUS_OBJECT_NOT_FOUND if an invalid object handle was passed, or
@retval #VGC_API_STATUS_INVALID_REQUEST if one or more parameters are invalid or
@retval #VGC_API_STATUS_FAIL if the operation failed, or
@retval #VGC_API_STATUS_CARD_ERROR if there is a card problem.
*/
VGC_API_STATUS VGC_API_OppvSlot_GetExpirationDate (VGC_API_Handle obj_handle, SYSTEMTIME_TIMEDATE *exp_date);


/*===========================================================================*/
/**  @brief Checks if this specific OPPV authorization is extensible.

@param[in] obj_handle - handle of the object on which this operation has to be performed.
@param[out] extensible - pointer to the variable receiving the extensible status. Possible values for this variable are either #VGC_YES or #VGC_NO.

@retval #VGC_API_STATUS_OK if the operation completed successfully, or
@retval #VGC_API_STATUS_OBJECT_NOT_FOUND if an invalid object handle was passed, or
@retval #VGC_API_STATUS_INVALID_REQUEST if one or more parameters are invalid or
@retval #VGC_API_STATUS_FAIL if the operation failed, or
@retval #VGC_API_STATUS_CARD_ERROR if there is a card problem.
@retval #VGC_API_STATUS_PROPERTY_NOT_AVAILABLE if this property is not available in the current system
*/
VGC_API_STATUS VGC_API_OppvSlot_IsRentalExtensible (VGC_API_Handle obj_handle, uint8_t *extensible);

/** @}
* End of VGC_API_OppvSlot group belonging
*/





/** @addtogroup VGC_API_AccountSlot AccountSlot Class
Object of this class provides methods that  are intended to retrieve the subscriber account information stored in account slots.
The overall amount of the available subscription slots can be obtained via EntitlementInfo object
*@{
*/



/*===========================================================================*/
/**  @brief Creates an instance of the AccountSlot object and returns its handle to the client.
VGC_API allocates and owns the memory for this object. The client must destroy the object
when it is no longer needed.

@param[out] obj_handle - pointer to the object handle to be returned to a client.

@retval #VGC_API_STATUS_OK if the object is created successfully, or
@retval #VGC_API_STATUS_OUT_OF_RESOURCES if there were not enough resources to create the requested object.
*/
VGC_API_STATUS VGC_API_AccountSlot_CreateObject (VGC_API_Handle *obj_handle);


/*===========================================================================*/
/**  @brief Destroys the specified instance of the AccountSlot object.
VGC_API releases all the resources used by this object.

@param[in] obj_handle - handle of the object to be destroyed.

@retval #VGC_API_STATUS_OK if the object was destroyed or
@retval #VGC_API_STATUS_OBJECT_NOT_FOUND if an invalid object handle was passed.
*/
VGC_API_STATUS VGC_API_AccountSlot_DestroyObject (VGC_API_Handle obj_handle);

/*===========================================================================*/
/**  @brief Sets the client notification function for this instance of the AccountSlot object.
Sets the notification function that is called by the VGC API every time the
information in the object is updated.
Application is notified every time any property of the requested slot is changed.


@param[in] obj_handle - handle of the object to which the notification function has to be set.
@param[in] pNotify - pointer to the VGC_API_ClientNotify function; a NULL pointer removes the notification function.

  @retval  #VGC_API_STATUS_OK if the notification function was successfully set, or
  @retval #VGC_API_STATUS_OBJECT_NOT_FOUND if an invalid object handle was passed.
*/
VGC_API_STATUS VGC_API_AccountSlot_SetClientNotify (VGC_API_Handle obj_handle, IN VGC_API_ClientNotify *pNotify);


/*===========================================================================*/
/**  @brief Associates this object instance with specific account slot number.

@param[in] obj_handle - handle of the object on which this operation has to be performed.
@param[in] slot_num - contains the slot_num value for this request.

@retval #VGC_API_STATUS_OK if the operation completed successfully, or
@retval #VGC_API_STATUS_OBJECT_NOT_FOUND if an invalid object handle was passed, or
@retval #VGC_API_STATUS_INVALID_REQUEST if one or more parameters are invalid or
@retval #VGC_API_STATUS_FAIL if the operation failed, or
@retval #VGC_API_STATUS_CARD_ERROR if there is a card problem.
*/
VGC_API_STATUS VGC_API_AccountSlot_SetSlotNumber (VGC_API_Handle obj_handle, uint32_t slot_num);


/*===========================================================================*/
/**  @brief Retrieves the account slot ID (which is different from the slot number).
This ID is used to associate the account slot with the IPPV action. See \ref VGC_API_PpvAction_GetAccountSlot function for more info.

@param[in] obj_handle - handle of the object on which this operation has to be performed.
@param[out] slot_id - pointer to the variable receiving the slot_id value.

@retval #VGC_API_STATUS_OK if the operation completed successfully, or
@retval #VGC_API_STATUS_OBJECT_NOT_FOUND if an invalid object handle was passed, or
@retval #VGC_API_STATUS_INVALID_REQUEST if one or more parameters are invalid or
@retval #VGC_API_STATUS_FAIL if the operation failed, or
@retval #VGC_API_STATUS_CARD_ERROR if there is a card problem.
*/
VGC_API_STATUS VGC_API_AccountSlot_GetSlotId (VGC_API_Handle obj_handle, uint16_t *slot_id);


/*===========================================================================*/
/**  @brief Retrieves Currency ID associated with this specific slot.

@param[in] obj_handle - handle of the object on which this operation has to be performed.
@param[out] currency_id - pointer to the variable receiving the currency_id value.

@retval #VGC_API_STATUS_OK if the operation completed successfully, or
@retval #VGC_API_STATUS_OBJECT_NOT_FOUND if an invalid object handle was passed, or
@retval #VGC_API_STATUS_INVALID_REQUEST if one or more parameters are invalid or
@retval #VGC_API_STATUS_FAIL if the operation failed, or
@retval #VGC_API_STATUS_CARD_ERROR if there is a card problem.
*/
VGC_API_STATUS VGC_API_AccountSlot_GetCurrencyId (VGC_API_Handle obj_handle, uint16_t *currency_id);


/*===========================================================================*/
/**  @brief Retrieves the credit limit set in this account slot.

@param[in] obj_handle - handle of the object on which this operation has to be performed.
@param[out] limit - pointer to the variable receiving the credit limit for this slot. This limit is in units that are defined on per-project basis.

@retval #VGC_API_STATUS_OK if the operation completed successfully, or
@retval #VGC_API_STATUS_OBJECT_NOT_FOUND if an invalid object handle was passed, or
@retval #VGC_API_STATUS_INVALID_REQUEST if one or more parameters are invalid or
@retval #VGC_API_STATUS_FAIL if the operation failed, or
@retval #VGC_API_STATUS_CARD_ERROR if there is a card problem.
*/
VGC_API_STATUS VGC_API_AccountSlot_GetCurrentLimit (VGC_API_Handle obj_handle, uint32_t *limit);


/*===========================================================================*/
/**  @brief Retrieves the current balance from this account slot. The balance is the amount of money that is left in the slot.

@param[in] obj_handle - handle of the object on which this operation has to be performed.
@param[out] balance - pointer to the variable receiving the balance value.

@retval #VGC_API_STATUS_OK if the operation completed successfully, or
@retval #VGC_API_STATUS_OBJECT_NOT_FOUND if an invalid object handle was passed, or
@retval #VGC_API_STATUS_INVALID_REQUEST if one or more parameters are invalid or
@retval #VGC_API_STATUS_FAIL if the operation failed, or
@retval #VGC_API_STATUS_CARD_ERROR if there is a card problem.
*/
VGC_API_STATUS VGC_API_AccountSlot_GetCurrentBalance (VGC_API_Handle obj_handle, uint32_t *balance);


/*===========================================================================*/
/**  @brief Retrieves the current bonus points balance from this account slot. See bonus points purchasing in the IPPV section.

@param[in] obj_handle - handle of the object on which this operation has to be performed.
@param[out] bp_balance - pointer to the variable receiving the bp_balance value.

@retval #VGC_API_STATUS_OK if the operation completed successfully, or
@retval #VGC_API_STATUS_OBJECT_NOT_FOUND if an invalid object handle was passed, or
@retval #VGC_API_STATUS_INVALID_REQUEST if one or more parameters are invalid or
@retval #VGC_API_STATUS_FAIL if the operation failed, or
@retval #VGC_API_STATUS_CARD_ERROR if there is a card problem.
*/
VGC_API_STATUS VGC_API_AccountSlot_GetBonusPointsBalance (VGC_API_Handle obj_handle, uint32_t *bp_balance);

/** @}
* End of VGC_API_AccountSlot group belonging
*/


/** @addtogroup VGC_API_IppvSlot IppvSlot Class
Object of this class provides methods that  are intended to retrieve the subscriber entitlement information stored in IPPV slots.
The overall amount of the available subscription slots can be obtained via EntitlementInfo object
*@{
*/
/*===========================================================================*/
/**  @brief Creates an instance of the IppvSlot object and returns its handle to the client.
VGC_API allocates and owns the memory for this object. The client must destroy the object
when it is no longer needed.

@param[out] obj_handle - pointer to the object handle to be returned to a client.

@retval #VGC_API_STATUS_OK if the object is created successfully, or
@retval #VGC_API_STATUS_OUT_OF_RESOURCES if there were not enough resources to create the requested object.
*/
VGC_API_STATUS VGC_API_IppvSlot_CreateObject (VGC_API_Handle *obj_handle);


/*===========================================================================*/
/**  @brief Destroys the specified instance of the IppvSlot object.
VGC_API releases all the resources used by this object.

@param[in] obj_handle - handle of the object to be destroyed.

@retval #VGC_API_STATUS_OK if the object was destroyed or
@retval #VGC_API_STATUS_OBJECT_NOT_FOUND if an invalid object handle was passed.
*/
VGC_API_STATUS VGC_API_IppvSlot_DestroyObject (VGC_API_Handle obj_handle);


/*===========================================================================*/
/**  @brief Sets client specific data for this instance of the IppvSlot object.
This data can be retrieved at any time by calling VGC_API_IppvSlot_GetCookie function.

@param[in] obj_handle - handle of the object to which the cookie has to be set.
@param[in] cookie - the value that has to be set as the cookie.

@retval #VGC_API_STATUS_OK if the data was successfully set, or
@retval #VGC_API_STATUS_OBJECT_NOT_FOUND if an invalid object handle was passed.
*/
VGC_API_STATUS VGC_API_IppvSlot_SetCookie(VGC_API_Handle obj_handle, IN void *cookie);


/*===========================================================================*/
/**  @brief Retrieves client specific data from this instance of the IppvSlot object.
Returns client specific data that was previously set by the function VGC_API_IppvSlot_SetCookie function.

@param[in] obj_handle - handle of the object to which the cookie has to be set.
@param[out] cookie - pointer to the placeholder for the client data.

@retval #VGC_API_STATUS_OK if the data was successfully received, or
@retval #VGC_API_STATUS_OBJECT_NOT_FOUND if an invalid object handle was passed.
*/
VGC_API_STATUS VGC_API_IppvSlot_GetCookie(VGC_API_Handle obj_handle, OUT void **cookie);


/*===========================================================================*/
/**  @brief Sets the client notification function for this instance of the IppvSlot object.
Sets the notification function that is called by the VGC API every time the
information in the object is updated.
Application is notified every time any property of the requested slot is changed.


@param[in] obj_handle - handle of the object to which the notification function has to be set.
@param[in] pNotify - pointer to the VGC_API_ClientNotify function; a NULL pointer removes the notification function.

  @retval  #VGC_API_STATUS_OK if the notification function was successfully set, or
  @retval #VGC_API_STATUS_OBJECT_NOT_FOUND if an invalid object handle was passed.
*/
VGC_API_STATUS VGC_API_IppvSlot_SetClientNotify (VGC_API_Handle obj_handle, IN VGC_API_ClientNotify *pNotify);


/*===========================================================================*/
/**  @brief Associates this object instance with specific IPPV slot number.

@param[in] obj_handle - handle of the object on which this operation has to be performed.
@param[in] slot_num - contains the slot_num value for this request.

@retval #VGC_API_STATUS_OK if the operation completed successfully, or
@retval #VGC_API_STATUS_OBJECT_NOT_FOUND if an invalid object handle was passed, or
@retval #VGC_API_STATUS_INVALID_REQUEST if one or more parameters are invalid or
@retval #VGC_API_STATUS_FAIL if the operation failed, or
@retval #VGC_API_STATUS_CARD_ERROR if there is a card problem.
*/
VGC_API_STATUS VGC_API_IppvSlot_SetSlotNumber (VGC_API_Handle obj_handle, uint32_t slot_num);


/*===========================================================================*/
/**  @brief Retrieves the CA Service ID value from the requested slot.

@param[in] obj_handle - handle of the object on which this operation has to be performed.
@param[out] ca_service_id - pointer to the variable receiving the ca_service_id value.

@retval #VGC_API_STATUS_OK if the operation completed successfully, or
@retval #VGC_API_STATUS_OBJECT_NOT_FOUND if an invalid object handle was passed, or
@retval #VGC_API_STATUS_INVALID_REQUEST if one or more parameters are invalid or
@retval #VGC_API_STATUS_FAIL if the operation failed, or
@retval #VGC_API_STATUS_CARD_ERROR if there is a card problem.
*/
VGC_API_STATUS VGC_API_IppvSlot_GetCaServiceId (VGC_API_Handle obj_handle, uint32_t *ca_service_id);


/*===========================================================================*/
/**  @brief Retrieves specific entitlement type from this IPPV slot.

@param[in] obj_handle - handle of the object on which this operation has to be performed.
@param[out] entitlement_type - pointer to the variable receiving entitlement type of IPPV slot. See possible values in \ref VGC_API_ENTITELEMENT_TYPES.

@retval #VGC_API_STATUS_OK if the operation completed successfully, or
@retval #VGC_API_STATUS_OBJECT_NOT_FOUND if an invalid object handle was passed, or
@retval #VGC_API_STATUS_INVALID_REQUEST if one or more parameters are invalid or
@retval #VGC_API_STATUS_FAIL if the operation failed, or
@retval #VGC_API_STATUS_CARD_ERROR if there is a card problem.
*/
VGC_API_STATUS VGC_API_IppvSlot_GetEntitlementType (VGC_API_Handle obj_handle, uint8_t *entitlement_type);


/*===========================================================================*/
/**  @brief Retrieves the expiration date of the requested slot.
If the retrieved value is equal to #VGC_SYSTEMTIME_TIMEDATE_UNAVAILABLE this means that the expiration date information is not available

@param[in] obj_handle - handle of the object on which this operation has to be performed.
@param[out] exp_date - pointer to the variable receiving the expiration date value.

@retval #VGC_API_STATUS_OK if the operation completed successfully, or
@retval #VGC_API_STATUS_OBJECT_NOT_FOUND if an invalid object handle was passed, or
@retval #VGC_API_STATUS_INVALID_REQUEST if one or more parameters are invalid or
@retval #VGC_API_STATUS_FAIL if the operation failed, or
@retval #VGC_API_STATUS_CARD_ERROR if there is a card problem.
*/
VGC_API_STATUS VGC_API_IppvSlot_GetExpirationDate (VGC_API_Handle obj_handle, SYSTEMTIME_TIMEDATE *exp_date);


/*===========================================================================*/
/**  @brief Retrieves the purchase date value from the requested slot.
If the retrieved value is equal to #VGC_SYSTEMTIME_TIMEDATE_UNAVAILABLE this means that the purchase date information is not available

@param[in] obj_handle - handle of the object on which this operation has to be performed.
@param[out] purchase_date - pointer to the variable receiving the purchase date value.

@retval #VGC_API_STATUS_OK if the operation completed successfully, or
@retval #VGC_API_STATUS_OBJECT_NOT_FOUND if an invalid object handle was passed, or
@retval #VGC_API_STATUS_INVALID_REQUEST if one or more parameters are invalid or
@retval #VGC_API_STATUS_FAIL if the operation failed, or
@retval #VGC_API_STATUS_CARD_ERROR if there is a card problem.
*/
VGC_API_STATUS VGC_API_IppvSlot_GetPurchaseDate (VGC_API_Handle obj_handle, SYSTEMTIME_TIMEDATE *purchase_date);


/*===========================================================================*/
/**  @brief Retrieves the cancellation date value from the requested slot.
If the retrieved value is equal to #VGC_SYSTEMTIME_TIMEDATE_UNAVAILABLE this means that the cancellation date information is not available

@param[in] obj_handle - handle of the object on which this operation has to be performed.
@param[out] cancel_date - pointer to the variable receiving the cancellation date value.

@retval #VGC_API_STATUS_OK if the operation completed successfully, or
@retval #VGC_API_STATUS_OBJECT_NOT_FOUND if an invalid object handle was passed, or
@retval #VGC_API_STATUS_INVALID_REQUEST if one or more parameters are invalid or
@retval #VGC_API_STATUS_FAIL if the operation failed, or
@retval #VGC_API_STATUS_CARD_ERROR if there is a card problem.
*/
VGC_API_STATUS VGC_API_IppvSlot_GetCancellationDate (VGC_API_Handle obj_handle, SYSTEMTIME_TIMEDATE *cancel_date);


/*===========================================================================*/
/**  @brief Retrieves the specific payment method that was used to purchase this IPPV event.

@param[in] obj_handle - handle of the object on which this operation has to be performed.
@param[out] pay_method - pointer to the variable receiving the payment method of IPPV slot. See possible values in \ref VGC_API_PAYMENT_METHOD.

@retval #VGC_API_STATUS_OK if the operation completed successfully, or
@retval #VGC_API_STATUS_OBJECT_NOT_FOUND if an invalid object handle was passed, or
@retval #VGC_API_STATUS_INVALID_REQUEST if one or more parameters are invalid or
@retval #VGC_API_STATUS_FAIL if the operation failed, or
@retval #VGC_API_STATUS_CARD_ERROR if there is a card problem.
*/
VGC_API_STATUS VGC_API_IppvSlot_GetPaymentMethod (VGC_API_Handle obj_handle, uint8_t *pay_method);


/*===========================================================================*/
/**  @brief Depending on the payment method this field may contain the cost in money or the bonus points.

@param[in] obj_handle - handle of the object on which this operation has to be performed.
@param[out] cost - pointer to the variable receiving the IPPV cost from this slot. This cost is in units that are defined on per-project basis.

@retval #VGC_API_STATUS_OK if the operation completed successfully, or
@retval #VGC_API_STATUS_OBJECT_NOT_FOUND if an invalid object handle was passed, or
@retval #VGC_API_STATUS_INVALID_REQUEST if one or more parameters are invalid or
@retval #VGC_API_STATUS_FAIL if the operation failed, or
@retval #VGC_API_STATUS_CARD_ERROR if there is a card problem.
*/
VGC_API_STATUS VGC_API_IppvSlot_GetCost (VGC_API_Handle obj_handle, uint32_t *cost);


/*===========================================================================*/
/**  @brief Retrieves the ID of the account slot used to purchase this IPPV event.

@param[in] obj_handle - handle of the object on which this operation has to be performed.
@param[out] slot_id - pointer to the variable receiving the slot_id value.

@retval #VGC_API_STATUS_OK if the operation completed successfully, or
@retval #VGC_API_STATUS_OBJECT_NOT_FOUND if an invalid object handle was passed, or
@retval #VGC_API_STATUS_INVALID_REQUEST if one or more parameters are invalid or
@retval #VGC_API_STATUS_FAIL if the operation failed, or
@retval #VGC_API_STATUS_CARD_ERROR if there is a card problem.
*/
VGC_API_STATUS VGC_API_IppvSlot_GetAccountSlotId (VGC_API_Handle obj_handle, uint16_t *slot_id);


/*===========================================================================*/
/**  @brief Checks if the PPV event in this slot has been already viewed.
If the event was viewed, it can't be cancelled.

@param[in] obj_handle - handle of the object on which this operation has to be performed.
@param[out] viewed - pointer to the variable receiving the viewed status. Possible values for this variable are either #VGC_YES or #VGC_NO.

@retval #VGC_API_STATUS_OK if the operation completed successfully, or
@retval #VGC_API_STATUS_OBJECT_NOT_FOUND if an invalid object handle was passed, or
@retval #VGC_API_STATUS_INVALID_REQUEST if one or more parameters are invalid or
@retval #VGC_API_STATUS_FAIL if the operation failed, or
@retval #VGC_API_STATUS_CARD_ERROR if there is a card problem.
*/
VGC_API_STATUS VGC_API_IppvSlot_IsViewed (VGC_API_Handle obj_handle, uint8_t *viewed);


/*===========================================================================*/
/**  @brief Checks if the PPV event in this slot has been already reported back to the server.

@param[in] obj_handle - handle of the object on which this operation has to be performed.
@param[out] reported - pointer to the variable receiving the reported status. Possible values for this variable are either #VGC_YES or #VGC_NO.

@retval #VGC_API_STATUS_OK if the operation completed successfully, or
@retval #VGC_API_STATUS_OBJECT_NOT_FOUND if an invalid object handle was passed, or
@retval #VGC_API_STATUS_INVALID_REQUEST if one or more parameters are invalid or
@retval #VGC_API_STATUS_FAIL if the operation failed, or
@retval #VGC_API_STATUS_CARD_ERROR if there is a card problem.
*/
VGC_API_STATUS VGC_API_IppvSlot_IsReported (VGC_API_Handle obj_handle, uint8_t *reported);


/*===========================================================================*/
/**  @brief Checks if the PPV event in this slot has been cancelled.
If the event was cancelled, it can't be viewed.

@param[in] obj_handle - handle of the object on which this operation has to be performed.
@param[out] cancelled - pointer to the variable receiving the cancelled status. Possible values for this variable are either #VGC_YES or #VGC_NO.

@retval #VGC_API_STATUS_OK if the operation completed successfully, or
@retval #VGC_API_STATUS_OBJECT_NOT_FOUND if an invalid object handle was passed, or
@retval #VGC_API_STATUS_INVALID_REQUEST if one or more parameters are invalid or
@retval #VGC_API_STATUS_FAIL if the operation failed, or
@retval #VGC_API_STATUS_CARD_ERROR if there is a card problem.
*/
VGC_API_STATUS VGC_API_IppvSlot_IsCancelled (VGC_API_Handle obj_handle, uint8_t *cancelled);


/*===========================================================================*/
/**  @brief Checks if this specific rental authorization is extensible.

@param[in] obj_handle - handle of the object on which this operation has to be performed.
@param[out] extensible - pointer to the variable receiving the extensible status. Possible values for this variable are either #VGC_YES or #VGC_NO.

@retval #VGC_API_STATUS_OK if the operation completed successfully, or
@retval #VGC_API_STATUS_OBJECT_NOT_FOUND if an invalid object handle was passed, or
@retval #VGC_API_STATUS_INVALID_REQUEST if one or more parameters are invalid or
@retval #VGC_API_STATUS_FAIL if the operation failed, or
@retval #VGC_API_STATUS_CARD_ERROR if there is a card problem.
@retval #VGC_API_STATUS_PROPERTY_NOT_AVAILABLE if this property is not available in the current system
*/
VGC_API_STATUS VGC_API_IppvSlot_IsRentalExtensible (VGC_API_Handle obj_handle, uint8_t *extensible);


/*===========================================================================*/
/**  @brief Retrieves allowed taping modes for the PPV event

@param[in] obj_handle - handle of the object on which this operation has to be performed.
@param[out] taping_modes - pointer to the variable receiving the taping modes bitmap. See possible values in \ref VGC_API_TAPING_PERMISSIONS.

@retval #VGC_API_STATUS_OK if the operation completed successfully, or
@retval #VGC_API_STATUS_OBJECT_NOT_FOUND if an invalid object handle was passed, or
@retval #VGC_API_STATUS_INVALID_REQUEST if one or more parameters are invalid or
@retval #VGC_API_STATUS_FAIL if the operation failed.
*/
VGC_API_STATUS VGC_API_IppvSlot_GetAllowedTapingModes (uint32_t obj_handle, uint8_t *taping_modes);

/** @}
* End of VGC_API_IppvSlot group belonging
*/

/** @addtogroup VGC_API_SubscriberConfig SubscriberConfig Class
Object of this class provides methods that  are intended to provide subscriber configuration information also known as region bits.
*@{
*/


/*===========================================================================*/
/**  @brief Creates an instance of the SubscriberConfig object and returns its handle to the client.
VGC_API allocates and owns the memory for this object. The client must destroy the object
when it is no longer needed.

@param[out] obj_handle - pointer to the object handle to be returned to a client.

@retval #VGC_API_STATUS_OK if the object is created successfully, or
@retval #VGC_API_STATUS_OUT_OF_RESOURCES if there were not enough resources to create the requested object.
*/
VGC_API_STATUS VGC_API_SubscriberConfig_CreateObject (VGC_API_Handle *obj_handle);


/*===========================================================================*/
/**  @brief Destroys the specified instance of the SubscriberConfig object.
VGC_API releases all the resources used by this object.

@param[in] obj_handle - handle of the object to be destroyed.

@retval #VGC_API_STATUS_OK if the object was destroyed or
@retval #VGC_API_STATUS_OBJECT_NOT_FOUND if an invalid object handle was passed.
*/
VGC_API_STATUS VGC_API_SubscriberConfig_DestroyObject (VGC_API_Handle obj_handle);


/*===========================================================================*/
/**  @brief Sets client specific data for this instance of the SubscriberConfig object.
This data can be retrieved at any time by calling VGC_API_SubscriberConfig_GetCookie function.

@param[in] obj_handle - handle of the object to which the cookie has to be set.
@param[in] cookie - the value that has to be set as the cookie.

@retval #VGC_API_STATUS_OK if the data was successfully set, or
@retval #VGC_API_STATUS_OBJECT_NOT_FOUND if an invalid object handle was passed.
*/
VGC_API_STATUS VGC_API_SubscriberConfig_SetCookie(VGC_API_Handle obj_handle, IN void *cookie);


/*===========================================================================*/
/**  @brief Retrieves client specific data from this instance of the SubscriberConfig object.
Returns client specific data that was previously set by the function VGC_API_SubscriberConfig_SetCookie function.

@param[in] obj_handle - handle of the object to which the cookie has to be set.
@param[out] cookie - pointer to the placeholder for the client data.

@retval #VGC_API_STATUS_OK if the data was successfully received, or
@retval #VGC_API_STATUS_OBJECT_NOT_FOUND if an invalid object handle was passed.
*/
VGC_API_STATUS VGC_API_SubscriberConfig_GetCookie(VGC_API_Handle obj_handle, OUT void **cookie);


/*===========================================================================*/
/**  @brief Sets the client notification function for this instance of the SubscriberConfig object.
Sets the notification function that is called by the VGC API every time the
information in the object is updated.
The application may set the notification callback if it needs to monitor the changes in the region bits.


@param[in] obj_handle - handle of the object to which the notification function has to be set.
@param[in] pNotify - pointer to the VGC_API_ClientNotify function; a NULL pointer removes the notification function.

  @retval  #VGC_API_STATUS_OK if the notification function was successfully set, or
  @retval #VGC_API_STATUS_OBJECT_NOT_FOUND if an invalid object handle was passed.
*/
VGC_API_STATUS VGC_API_SubscriberConfig_SetClientNotify (VGC_API_Handle obj_handle, IN VGC_API_ClientNotify *pNotify);


/*===========================================================================*/
/**  @brief Returns the number of region blocks maintained by the viewing card. Default block size is 32 byte.
If the actual size is different, it can be obtained from VGC_API_SubscriberConfig_GetRegionBlock method.

@param[in] obj_handle - handle of the object on which this operation has to be performed.
@param[out] num_blocks - pointer to the variable receiving the num_blocks value.

@retval #VGC_API_STATUS_OK if the operation completed successfully, or
@retval #VGC_API_STATUS_OBJECT_NOT_FOUND if an invalid object handle was passed, or
@retval #VGC_API_STATUS_FAIL if the operation failed, or
@retval #VGC_API_STATUS_CARD_ERROR if there is a card problem.
*/
VGC_API_STATUS VGC_API_SubscriberConfig_GetNumberOfRegionBlocks (VGC_API_Handle obj_handle, uint32_t *num_blocks);


/*===========================================================================*/
/**  @brief Retrieves the entire region block into the memory provided by the application.

@param[in] obj_handle - handle of the object on which this operation has to be performed.
@param[in] block_num - region block number (index starting zero).
@param[out] block - pointer to the array of "uint8_t" type that receives the block value.
@param[in,out] block_size - specifies the allocated size for the block array on entrance and the actual returned data size upon return.

@retval #VGC_API_STATUS_OK if the operation completed successfully, or
@retval #VGC_API_STATUS_OBJECT_NOT_FOUND if an invalid object handle was passed, or
@retval #VGC_API_STATUS_INVALID_REQUEST if one or more parameters are invalid or
@retval #VGC_API_STATUS_INSUFFICIENT_BUFFER_SIZE if the provided buffer is too small, or
@retval #VGC_API_STATUS_FAIL if the operation failed, or
@retval #VGC_API_STATUS_CARD_ERROR if there is a card problem.
*/
VGC_API_STATUS VGC_API_SubscriberConfig_GetRegionBlock (VGC_API_Handle obj_handle, uint32_t block_num, OUT_ARRAY uint8_t *block, IN_OUT uint32_t *block_size);


/*===========================================================================*/
/**  @brief Returns individual region bit from the specified block.

@param[in] obj_handle - handle of the object on which this operation has to be performed.
@param[in] block_num - region block number (index starting zero).
@param[in] bit_num - region bit number inside the block (index starting zero).
@param[out] bit - pointer to the variable receiving the requested region bit in bit 0 of this parameter.

@retval #VGC_API_STATUS_OK if the operation completed successfully, or
@retval #VGC_API_STATUS_OBJECT_NOT_FOUND if an invalid object handle was passed, or
@retval #VGC_API_STATUS_INVALID_REQUEST if one or more parameters are invalid or
@retval #VGC_API_STATUS_FAIL if the operation failed, or
@retval #VGC_API_STATUS_CARD_ERROR if there is a card problem.
*/
VGC_API_STATUS VGC_API_SubscriberConfig_GetRegionBit (VGC_API_Handle obj_handle, uint32_t block_num, uint32_t bit_num, uint8_t *bit);

/** @}
* End of VGC_API_SubscriberConfig group belonging
*/

/** @addtogroup VGC_API_Cache  Cache Class
Object of this class provides methods for monitoring and retrieval of the cached CA system attributes .
*@{
*/

/**************************************************************************************/
/**************************************************************************************/
/**************************************************************************************/
/*******************  C A    C A C H E    D E F I N I T I O N S  **********************/
/**************************************************************************************/
/**************************************************************************************/
/**************************************************************************************/

/** @addtogroup VGC_API_CACHE_SUBCFG_IDS Cache Subscriber Config Item IDs
*  @{
*/
#define VGC_API_CACHE_SUBCFG_ZIPCODE                  0x00U   /*!< @brief Subscriber configuration - zipcode item. */
#define VGC_API_CACHE_SUBCFG_PAIRING_STATUS           0x01U   /*!< @brief Subscriber configuration - Card pairing status item.*/
/** @}
* End of VGC_API_CACHE_SUBCFG_IDS group belonging
*/

/** @addtogroup VGC_API_CACHE_ITEM_TYPE Cache Item Types
@{
*/
/**@brief These cache items do not require any filter specification when set via /ref VGC_API_Cache_SetItem*/

#define VGC_API_CACHE_SUBSCRIPTION_BMP_GROUP        1U  /*!< @brief All viewing card subscription bitmap slots items*/
#define VGC_API_CACHE_OPPV_GROUP                    2U  /*!< @brief All viewing card OPPV slots items*/
#define VGC_API_CACHE_IPPV_GROUP                    3U  /*!< @brief All viewing card IPPV slots items*/
#define VGC_API_CACHE_REGION_BLOCK_GROUP            4U  /*!< @brief All viewing card region blocks items*/
#define VGC_API_CACHE_SUBCFG_GROUP                  5U  /*!< @brief All subscriber configuration properties. No filter required */

/**@brief These cache items require additional filter specification when set via /ref VGC_API_Cache_SetItem*/
#define VGC_API_CACHE_SUBSCRIPTION_BMP_SLOT         6U  /*!< @brief Specific viewing card subscription bitmap slot. Required filter: ID & service ID value, or INDEX & slot index value*/
#define VGC_API_CACHE_OPPV_SLOT                     7U  /*!< @brief Specific viewing card OPPV slot. Required filter: ID & service ID value, or INDEX & slot index value */
#define VGC_API_CACHE_IPPV_SLOT                     8U  /*!< @brief Specific viewing card IPPV slot. Required filter: ID & service ID value, or INDEX & slot index value */
#define VGC_API_CACHE_REGION_BLOCK                  9U  /*!< @brief Specific viewing card region block. Required filter: INDEX & slot index value  */
#define VGC_API_CACHE_SUBCFG                       10U /*!< @brief Specific configuration property. Required filter: ID and item ID as defined in VGC_API_CACHE_SUBCFG_IDS */
/** @}
* End of VGC_API_CACHE_ITEM_TYPE group belonging
*/
/** @addtogroup VGC_API_CACHE_DEFS Cache Common definitions
*  @{
*/
#define VGC_API_CACHE_MAX_ACTIVITY_BITMAP_SIZE              32U  /*!< @brief The maximum size of the activity bitmap property. */
#define VGC_API_CACHE_MAX_FILTER_SIZE                       2U   /*!< @brief The maximum size of the filter used for item binding. */
/** @}
* End of VGC_API_CACHE_DEFS group belonging
*/

/** @addtogroup VGC_API_CACHE_ITEM_FILTER_TYPE Cache Item Filter Types
*  @{
*/
#define VGC_API_CACHE_AUTHORIZED_CA_SERVICE_ID_FILTER       0U /*!< @brief Filter slot with authorized CA service by ID. Cannot be used with #VGC_API_Cache_SetItem*/
#define VGC_API_CACHE_ID_FILTER                             1U /*!< @brief Filter items by ID */
#define VGC_API_CACHE_INDEX_FILTER                          2U /*!< @brief Filter items by index */
/** @}
* End of VGC_API_CACHE_ITEM_FILTER_TYPE group belonging
*/

/** @addtogroup VGC_API_CACHE_ITEM_PROPERTY Cache Item Properties
*  @{
*/
#define VGC_API_CACHE_ITEM_FIRST_ITEM_SPECIFIC_PROPERTY     0x0000U /*!< @brief First item specific property placeholder*/
#define VGC_API_CACHE_ITEM_LAST_ITEM_SPECIFIC_PROPERTY      0x00FFU /*!< @brief Last item specific property placeholder */
#define VGC_API_CACHE_ITEM_EXPIRATION_DATE                  0x0100U /*!< @brief Expiration date item property */
#define VGC_API_CACHE_ITEM_BLOB_DATA                        0x0101U /*!< @brief Item blob property */
#define VGC_API_CACHE_ITEM_ACTIVITY_BITMAP_DATA             0x0102U /*!< @brief Activity bitmap property. Can be retrieved for the monitored item only.*/
#define VGC_API_CACHE_ITEM_COUNT_VALUE                      0x0103U /*!< @brief Group item count property. Can be retrieved for the group of items only*/
#define VGC_API_CACHE_ITEM_SERVICE_ID_VALUE                 0x0104U /*!< @brief CA service ID property*/
/** @}
* End of  VGC_API_CACHE_ITEM_PROPERTY group belonging
*/

/** @addtogroup VGC_API_CACHE_SUBCFG_ZIPCODE_PROPERTY Cache Subscriber Config Zipcode Item Properties
*  @{
*/
#define VGC_API_CACHE_SUBCFG_ZIPCODE_DATA                   (VGC_API_CACHE_ITEM_FIRST_ITEM_SPECIFIC_PROPERTY + 1U)   /*!< @brief Subscriber configuration - zipcode property. */
/** @}
* End of VGC_API_CACHE_SUBCFG_ZIPCODE_PROPERTY group belonging
*/
/** @addtogroup VGC_API_CACHE_SUBCFG_PAIRING_STATUS_PROPERTY Cache Subscriber Config Zipcode Item Properties
*  @{
*/
#define VGC_API_CACHE_SUBCFG_PAIRING_STATUS_VALUE                   (VGC_API_CACHE_ITEM_FIRST_ITEM_SPECIFIC_PROPERTY + 2U)   /*!< @brief Subscriber configuration - zipcode property. */
/** @}
* End of VGC_API_CACHE_SUBCFG_PAIRING_STATUS_PROPERTY group belonging
*/
/** @addtogroup VGC_API_CACHE_SUBSCRIPTION_BMP_SLOT_PROPERTY Cache Subscription Bitmap Slot Properties
*  @{
*/
#define VGC_API_CACHE_SUBSCRIPTION_BMP_SLOT_BASE_SERVICE_ID_VALUE    (VGC_API_CACHE_ITEM_FIRST_ITEM_SPECIFIC_PROPERTY + 3U)   /*!< @brief Subscription bitmap slot - Base CA Service Id value.*/
/** @}
* End of VGC_API_CACHE_SUBSCRIPTION_BMP_SLOT_PROPERTY group belonging
*/

/*===========================================================================*/
/**  @brief Checks whether the specific item is present in the cache.

@param[in] item_type - type of the queried item. See possible values in \ref VGC_API_CACHE_ITEM_TYPE.
@param[in] item_filter - additional filter provided for binding to the specific object. 
                     Has the following format: [filter_type][filter_value]. 
                     Filter type field possible values defined in \ref VGC_API_CACHE_ITEM_FILTER_TYPE.
@param[in] item_filter_size - number of the elements in the filter.
@param[out] presence - pointer to the variable receiving the presence status. Possible values for this variable are either #VGC_YES or #VGC_NO.

@retval #VGC_API_STATUS_OK if the object is created successfully, or
@retval #VGC_API_STATUS_OUT_OF_RESOURCES if there were not enough resources to create the requested object.
*/
VGC_API_STATUS VGC_API_Cache_IsItemPresent (uint32_t item_type, IN_ARRAY uint32_t *item_filter, uint32_t item_filter_size, uint8_t *presence);

/*===========================================================================*/
/**  @brief Creates an instance of the Cache object and returns its handle to the client.
VGC_API allocates and owns the memory for this object. The client must destroy the object
when it is no longer needed.

@param[out] obj_handle - pointer to the object handle to be returned to a client.

@retval #VGC_API_STATUS_OK if the object is created successfully, or
@retval #VGC_API_STATUS_OUT_OF_RESOURCES if there were not enough resources to create the requested object.
*/
VGC_API_STATUS VGC_API_Cache_CreateObject (VGC_API_Handle *obj_handle);


/*===========================================================================*/
/**  @brief Destroys the specified instance of the Cache object.
VGC_API releases all the resources used by this object.

@param[in] obj_handle - handle of the object to be destroyed.

@retval #VGC_API_STATUS_OK if the object was destroyed or
@retval #VGC_API_STATUS_OBJECT_NOT_FOUND if an invalid object handle was passed.
*/
VGC_API_STATUS VGC_API_Cache_DestroyObject (VGC_API_Handle obj_handle);


/*===========================================================================*/
/**  @brief Sets client specific data for this instance of the Cache object.
This data can be retrieved at any time by calling #VGC_API_Cache_GetCookie function.

@param[in] obj_handle - handle of the object to which the cookie has to be set.
@param[in] cookie - the value that has to be set as the cookie.

@retval #VGC_API_STATUS_OK if the data was successfully set, or
@retval #VGC_API_STATUS_OBJECT_NOT_FOUND if an invalid object handle was passed.
*/
VGC_API_STATUS VGC_API_Cache_SetCookie(VGC_API_Handle obj_handle, IN void *cookie);


/*===========================================================================*/
/**  @brief Retrieves client specific data from this instance of the Cache object.
Returns client specific data that was previously set by the function #VGC_API_Cache_SetCookie function.

@param[in] obj_handle - handle of the object to which the cookie has to be set.
@param[out] cookie - pointer to the placeholder for the client data.

@retval #VGC_API_STATUS_OK if the data was successfully received, or
@retval #VGC_API_STATUS_OBJECT_NOT_FOUND if an invalid object handle was passed.
*/
VGC_API_STATUS VGC_API_Cache_GetCookie(VGC_API_Handle obj_handle, OUT void **cookie);


/*===========================================================================*/
/**  @brief Sets the client notification function for this instance of the Cache object.
Sets the notification function that is called by the VGC API every time the
information in the object is updated.

@param[in] obj_handle - handle of the object to which the notification function has to be set.
@param[in] pNotify - pointer to the VGC_API_ClientNotify function; a NULL pointer removes the notification function.

@retval #VGC_API_STATUS_OK if the notification function was successfully set, or
@retval #VGC_API_STATUS_OBJECT_NOT_FOUND if an invalid object handle was passed.
*/
VGC_API_STATUS VGC_API_Cache_SetClientNotify (VGC_API_Handle obj_handle, IN VGC_API_ClientNotify *pNotify);


/*===========================================================================*/
/**  @brief Adds a new item or group of items to the monitored objects list. 
When the specified item or one item within the specified group of items has been updated, 
a notification will be raised.

@param[in] obj_handle - handle of the object on which this operation has to be performed.
@param[in] item_type - type of the cache item for object binding. See possible values in \ref VGC_API_CACHE_ITEM_TYPE.
@param[in] item_filter - additional filter provided for binding to the specific object. 
	Has the following format: [filter_type][filter_value]. 
     Filter type field possible values defined in \ref VGC_API_CACHE_ITEM_FILTER_TYPE.
@param[in] item_filter_size - number of the elements in the filter.

@retval #VGC_API_STATUS_OK if the operation completed successfully, or
@retval #VGC_API_STATUS_OBJECT_NOT_FOUND if an invalid object handle was passed, or
@retval #VGC_API_STATUS_INVALID_REQUEST if one or more parameters are invalid or
@retval #VGC_API_STATUS_FAIL if the operation failed.
*/
VGC_API_STATUS VGC_API_Cache_SetItem (VGC_API_Handle obj_handle, uint32_t item_type, IN_ARRAY uint32_t *item_filter, uint32_t item_filter_size);

/*===========================================================================*/
/**  @brief Retrieves the numeric property of the cached item. 

@param[in] obj_handle - handle of the object on which this operation has to be performed.
@param[in] property_id - contains the ID of the requested property value for this request. See possible values in \ref VGC_API_CACHE_ITEM_PROPERTY.
@param[in] property_value - pointer to the variable that receives the selected property value. The list of possible values depends on the property

@retval #VGC_API_STATUS_OK if the operation completed successfully, or
@retval #VGC_API_STATUS_OBJECT_NOT_FOUND if an invalid object handle was passed, or
@retval #VGC_API_STATUS_INVALID_REQUEST if one or more parameters are invalid or
@retval #VGC_API_STATUS_FAIL if the operation failed.
*/
VGC_API_STATUS VGC_API_Cache_GetValueProperty (VGC_API_Handle obj_handle, uint32_t property_id, uint32_t *property_value);

/*===========================================================================*/
/**  @brief Retrieves the date/time property of the cached item

@param[in] obj_handle - handle of the object on which this operation has to be performed.
@param[in] property_id - contains the ID of the requested property value for this request. See possible values in \ref VGC_API_CACHE_ITEM_PROPERTY.
@param[in] property_datetime_value - pointer to the variable that receives the selected date/time property value.

@retval #VGC_API_STATUS_OK if the operation completed successfully, or
@retval #VGC_API_STATUS_OBJECT_NOT_FOUND if an invalid object handle was passed, or
@retval #VGC_API_STATUS_INVALID_REQUEST if one or more parameters are invalid or
@retval #VGC_API_STATUS_FAIL if the operation failed.
*/
VGC_API_STATUS VGC_API_Cache_GetDateProperty (VGC_API_Handle obj_handle, uint32_t property_id, SYSTEMTIME_TIMEDATE *property_datetime_value);

/*===========================================================================*/
/**  @brief Retrieves the data property of the cached item

@param[in] obj_handle - handle of the object on which this operation has to be performed.
@param[in] property_id - contains the ID of the requested property value for this request. See possible values in \ref VGC_API_CACHE_ITEM_PROPERTY.
@param[out] data - pointer to the array of "uint8_t" type that receives the data value.
@param[in,out] data_size - specifies the allocated size for the data array on entrance and the actual returned data size upon return.

@retval #VGC_API_STATUS_OK if the operation completed successfully, or
@retval #VGC_API_STATUS_OBJECT_NOT_FOUND if an invalid object handle was passed, or
@retval #VGC_API_STATUS_INVALID_REQUEST if one or more parameters are invalid or
@retval #VGC_API_STATUS_FAIL if the operation failed.
*/
VGC_API_STATUS VGC_API_Cache_GetDataProperty (VGC_API_Handle obj_handle, uint32_t property_id, OUT_ARRAY uint8_t *data, IN_OUT uint32_t *data_size);


/** @}
* End of  VGC_API_Cache group belonging
*/


/** @}
* End of CA_CLIENT_CONFIGURATION_CLASSES group belonging
*/

/** @addtogroup CA_MODULE_INFORMATION_CLASSES CA MODULE INFORMATION CLASSES
*  @{
*/


/** @addtogroup VGC_API_ViewingCard ViewingCard Class
Object of this class provides methods that  are used to retrieve the information about the viewing card.
*@{
*/

/*===========================================================================*/
/**  @brief Creates an instance of the ViewingCard object and returns its handle to the client.
VGC_API allocates and owns the memory for this object. The client must destroy the object
when it is no longer needed.

@param[out] obj_handle - pointer to the object handle to be returned to a client.

@retval #VGC_API_STATUS_OK if the object is created successfully, or
@retval #VGC_API_STATUS_OUT_OF_RESOURCES if there were not enough resources to create the requested object.
*/
VGC_API_STATUS VGC_API_ViewingCard_CreateObject (VGC_API_Handle *obj_handle);


/*===========================================================================*/
/**  @brief Destroys the specified instance of the ViewingCard object.
VGC_API releases all the resources used by this object.

@param[in] obj_handle - handle of the object to be destroyed.

@retval #VGC_API_STATUS_OK if the object was destroyed or
@retval #VGC_API_STATUS_OBJECT_NOT_FOUND if an invalid object handle was passed.
*/
VGC_API_STATUS VGC_API_ViewingCard_DestroyObject (VGC_API_Handle obj_handle);


/*===========================================================================*/
/**  @brief Sets client specific data for this instance of the ViewingCard object.
This data can be retrieved at any time by calling VGC_API_ViewingCard_GetCookie function.

@param[in] obj_handle - handle of the object to which the cookie has to be set.
@param[in] cookie - the value that has to be set as the cookie.

@retval #VGC_API_STATUS_OK if the data was successfully set, or
@retval #VGC_API_STATUS_OBJECT_NOT_FOUND if an invalid object handle was passed.
*/
VGC_API_STATUS VGC_API_ViewingCard_SetCookie(VGC_API_Handle obj_handle, void *cookie);


/*===========================================================================*/
/**  @brief Retrieves client specific data from this instance of the ViewingCard object.
Returns client specific data that was previously set by the function VGC_API_ViewingCard_SetCookie function.

@param[in] obj_handle - handle of the object to which the cookie has to be set.
@param[out] cookie - pointer to the placeholder for the client data.

@retval #VGC_API_STATUS_OK if the data was successfully received, or
@retval #VGC_API_STATUS_OBJECT_NOT_FOUND if an invalid object handle was passed.
*/
VGC_API_STATUS VGC_API_ViewingCard_GetCookie(VGC_API_Handle obj_handle, void **cookie);


/*===========================================================================*/
/**  @brief Sets the client notification function for this instance of the ViewingCard object.
Sets the notification function that is called by the VGC API every time the
information in the object is updated.
It is recommended that at least one allocation will set the notification callback and monitor the card status.


@param[in] obj_handle - handle of the object to which the notification function has to be set.
@param[in] pNotify - pointer to the VGC_API_ClientNotify function; a NULL pointer removes the notification function.

  @retval  #VGC_API_STATUS_OK if the notification function was successfully set, or
  @retval #VGC_API_STATUS_OBJECT_NOT_FOUND if an invalid object handle was passed.
*/
VGC_API_STATUS VGC_API_ViewingCard_SetClientNotify (VGC_API_Handle obj_handle, VGC_API_ClientNotify *pNotify);


/*===========================================================================*/
/**  @brief Retrieves the viewing card status information.

@param[in] obj_handle - handle of the object on which this operation has to be performed.
@param[out] card_status - pointer to the variable receiving the current viewing card status. See possible values in \ref VGC_API_CARD_STATUS.
@param[out] card_type - pointer to the variable receiving the iewing card type. See possible values in \ref VGC_API_CARD_TYPES.

@retval #VGC_API_STATUS_OK if the operation completed successfully, or
@retval #VGC_API_STATUS_OBJECT_NOT_FOUND if an invalid object handle was passed, or
@retval #VGC_API_STATUS_NOT_READY if the object is not yet ready to return this property.
*/
VGC_API_STATUS VGC_API_ViewingCard_GetStatus (VGC_API_Handle obj_handle, uint32_t *card_status, uint32_t *card_type);


/*===========================================================================*/
/**  @brief Retrieves the viewing card ID and the check digit values.

@param[in] obj_handle - handle of the object on which this operation has to be performed.
@param[out] card_id - pointer to the variable receiving the viewing card ID.
@param[out] id_check_digit - pointer to the variable receiving the card ID check digit.

@retval #VGC_API_STATUS_OK if the operation completed successfully, or
@retval #VGC_API_STATUS_OBJECT_NOT_FOUND if an invalid object handle was passed, or
@retval #VGC_API_STATUS_NOT_READY if the object is not yet ready to return this property.
*/
VGC_API_STATUS VGC_API_ViewingCard_GetId (VGC_API_Handle obj_handle, uint32_t *card_id, uint8_t *id_check_digit);


/*===========================================================================*/
/**  @brief Retrieves the exception_code and exception_msg_number.

@param[in] obj_handle - handle of the object on which this operation has to be performed.
@param[out] exception_code - pointer to the variable receiving the exception code. See possible values in \ref VGC_API_EXCEPTION_CODE
@param[out] exception_msg_number - pointer to the variable receiving the exception message number. See possible values in \ref VGC_API_EXCEPTION_MESSAGE_NUMBER

@retval #VGC_API_STATUS_OK if the operation completed successfully, or
@retval #VGC_API_STATUS_OBJECT_NOT_FOUND if an invalid object handle was passed, or
@retval #VGC_API_STATUS_NOT_READY if the object is not yet ready to return this property.
*/
VGC_API_STATUS VGC_API_ViewingCard_GetExceptionInfo (VGC_API_Handle obj_handle, uint32_t *exception_code, uint32_t *exception_msg_number);


/*===========================================================================*/
/**  @brief Retrieves the text of the exception message

@param[in] obj_handle - handle of the object on which this operation has to be performed.
@param[out] msg_handle - pointer to the variable receiving that receives the handle of the object with the message text.

@retval #VGC_API_STATUS_OK if the operation completed successfully, or
@retval #VGC_API_STATUS_OBJECT_NOT_FOUND if an invalid object handle was passed, or
@retval #VGC_API_STATUS_NOT_READY if the object is not yet ready to return this property.
*/
VGC_API_STATUS VGC_API_ViewingCard_GetExceptionMessage (VGC_API_Handle obj_handle, SYSTEMSTRING_Handle *msg_handle);

/** @}
* End of VGC_API_ViewingCard group belonging
*/


/** @}
* End of CA_MODULE_INFORMATION_CLASSES group belonging
*/


/** @addtogroup PARENTAL_SETTINGS_MANAGEMENT_CLASSES PARENTAL SETTINGS MANAGEMENT CLASSES
*  @{
*/

/** @addtogroup VGC_API_SysParentalConfig SysParentalConfig Class

This object controls the global parental restriction sub-system.
Only privileged applications are allowed to instantiate and use this object.
Applications must not make contradicting requests through different instances of VGC.
*@{
*/



/** @addtogroup VGC_API_PARENTAL_POLICY_FLAGS  System Parental Policy flags
*  @{
*/
#define VGC_API_POLICY_SYSTEM_LOCK_MODE_PERMISSION_FLAG			0x01U  /*!< @brief Parental Policy - system lock/unlock allowed flag */
#define VGC_API_POLICY_TEMPORARY_UNLOCK_PERMISSION_FLAG			0x02U  /*!< @brief Parental Policy - temporary unlock on/off allowed flag */
#define VGC_API_POLICY_PIN_REQURED_FOR_PARAMETER_CHANGING_FLAG  0x04U  /*!< @brief Parental Policy - PIN required for user parameter changing flag */
#define VGC_API_POLICY_LOCAL_RESTRICTIONS_PERMISSION_FLAG		0x08U  /*!< @brief Parental Policy - local restrictions on/off allowed flag */
/** @}
* End of  VGC_API_PARENTAL_POLICY_FLAGS group belonging
*/

/** @addtogroup VGC_API_LOCAL_RESTRICTIONS  Local Restrictions values
*  @{
*/
#define VGC_API_LOCAL_RESTRICTIONS_OFF					0U	/*!< @brief Local restrictions are OFF */
#define VGC_API_LOCAL_RESTRICTIONS_ON					1U   /*!< @brief Local restrictions are ON */
/** @}
* End of  VGC_API_LOCAL_RESTRICTIONS group belonging
*/
/** @addtogroup VGC_API_SYSTEM_LOCK_MODE  System Lock mode values
*  @{
*/
#define VGC_API_SYSTEM_LOCK_MODE_LOCK_OFF				0U	/*!< @brief System mode is Unlocked */
#define VGC_API_SYSTEM_LOCK_MODE_LOCK_ON				1U   /*!< @brief System mode is Locked */
/** @}
* End of  VGC_API_SYSTEM_LOCK_MODE group belonging
*/
/** @addtogroup VGC_API_PIN_CERTIFICATE_FLAGS  PIN Certificate Parameters
*  @{
*/
#define VGC_API_PIN_CERTIFICATE_TEMPORARY_UNLOCK_ALLOWED_FLAG           0x01U   /*!< @brief PIN Certificate Flags - temporary unlock is allowed */
#define VGC_API_PIN_CERTIFICATE_MAX_SIZE				                35U     /*!< @brief maximum length of the PIN certificate */
/** @}
* End of  VGC_API_PIN_CERTIFICATE_FLAGS group belonging
*/


/*===========================================================================*/
/**  @brief Creates an instance of the SysParentalConfig object and returns its handle to the client.
VGC_API allocates and owns the memory for this object. The client must destroy the object
when it is no longer needed.

@param[out] obj_handle - pointer to the object handle to be returned to a client.

@retval #VGC_API_STATUS_OK if the object is created successfully, or
@retval #VGC_API_STATUS_OUT_OF_RESOURCES if there were not enough resources to create the requested object.
*/
VGC_API_STATUS VGC_API_SysParentalConfig_CreateObject (VGC_API_Handle *obj_handle);


/*===========================================================================*/
/**  @brief Destroys the specified instance of the SysParentalConfig object.
VGC_API releases all the resources used by this object.

@param[in] obj_handle - handle of the object to be destroyed.

@retval #VGC_API_STATUS_OK if the object was destroyed or
@retval #VGC_API_STATUS_OBJECT_NOT_FOUND if an invalid object handle was passed.
*/
VGC_API_STATUS VGC_API_SysParentalConfig_DestroyObject (VGC_API_Handle obj_handle);


/*===========================================================================*/
/**  @brief Sets client specific data for this instance of the SysParentalConfig object.
This data can be retrieved at any time by calling VGC_API_SysParentalConfig_GetCookie function.

@param[in] obj_handle - handle of the object to which the cookie has to be set.
@param[in] cookie - the value that has to be set as the cookie.

@retval #VGC_API_STATUS_OK if the data was successfully set, or
@retval #VGC_API_STATUS_OBJECT_NOT_FOUND if an invalid object handle was passed.
*/
VGC_API_STATUS VGC_API_SysParentalConfig_SetCookie(VGC_API_Handle obj_handle, IN void *cookie);


/*===========================================================================*/
/**  @brief Retrieves client specific data from this instance of the SysParentalConfig object.
Returns client specific data that was previously set by the function VGC_API_SysParentalConfig_SetCookie function.

@param[in] obj_handle - handle of the object to which the cookie has to be set.
@param[out] cookie - pointer to the placeholder for the client data.

@retval #VGC_API_STATUS_OK if the data was successfully received, or
@retval #VGC_API_STATUS_OBJECT_NOT_FOUND if an invalid object handle was passed.
*/
VGC_API_STATUS VGC_API_SysParentalConfig_GetCookie(VGC_API_Handle obj_handle, OUT void **cookie);


/*===========================================================================*/
/**  @brief Sets the client notification function for this instance of the SysParentalConfig object.
Sets the notification function that is called by the VGC API every time the
information in the object is updated.

@param[in] obj_handle - handle of the object to which the notification function has to be set.
@param[in] pNotify - pointer to the VGC_API_ClientNotify function; a NULL pointer removes the notification function.

@retval  #VGC_API_STATUS_OK if the notification function was successfully set, or
@retval #VGC_API_STATUS_OBJECT_NOT_FOUND if an invalid object handle was passed.
*/
VGC_API_STATUS VGC_API_SysParentalConfig_SetClientNotify (VGC_API_Handle obj_handle, IN VGC_API_ClientNotify *pNotify);


/*===========================================================================*/
/**  @brief Sets policies and preferences of the parental restrictions sub-system.

@param[in] obj_handle - handle of the object on which this operation has to be performed.
@param[in] policy_flags - policy flags defined in \ref VGC_API_PARENTAL_POLICY_FLAGS.
@param[in] max_pin_attempts - maximum number of PIN entering attempts before the sub-system enters the freeze state.
@param[in] pin_freeze_time - freeze time duration in seconds after maximum number of PIN entering attempts has been tried.

@retval #VGC_API_STATUS_OK if the operation completed successfully, or
@retval #VGC_API_STATUS_OBJECT_NOT_FOUND if an invalid object handle was passed, or
@retval #VGC_API_STATUS_INVALID_REQUEST if one or more parameters are invalid or
@retval #VGC_API_STATUS_FAIL if the operation failed.
*/
VGC_API_STATUS VGC_API_SysParentalConfig_SetPolicy (VGC_API_Handle obj_handle, uint32_t policy_flags, uint32_t max_pin_attempts, uint32_t pin_freeze_time);


/*===========================================================================*/
/**  @brief This method retrieves the PinRetryCount property of the SysParentalConfig object.

@param[in] obj_handle - handle of the object on which this operation has to be performed.
@param[out] pin_retries_left - pointer to the variable receiving the number of PIN entering retries left before the freeze.

@retval #VGC_API_STATUS_OK if the operation completed successfully, or
@retval #VGC_API_STATUS_OBJECT_NOT_FOUND if an invalid object handle was passed, or
@retval #VGC_API_STATUS_INVALID_REQUEST if one or more parameters are invalid or
@retval #VGC_API_STATUS_FAIL if the operation failed.
*/
VGC_API_STATUS VGC_API_SysParentalConfig_GetPinRetryCount (VGC_API_Handle obj_handle, uint32_t *pin_retries_left);


/*===========================================================================*/
/**  @brief Checks if the master PIN was already defined in this viewing card.
If not, it is recommended that application will ask the user to define it ASAP.

@param[in] obj_handle - handle of the object on which this operation has to be performed.
@param[out] pin_set - pointer to the variable receiving the master PIN status. Possible values for this variable are either #VGC_YES or #VGC_NO.

@retval #VGC_API_STATUS_OK if the operation completed successfully, or
@retval #VGC_API_STATUS_OBJECT_NOT_FOUND if an invalid object handle was passed, or
@retval #VGC_API_STATUS_INVALID_REQUEST if one or more parameters are invalid or
@retval #VGC_API_STATUS_FAIL if the operation failed.
*/
VGC_API_STATUS VGC_API_SysParentalConfig_IsMasterPinSet (VGC_API_Handle obj_handle, uint8_t *pin_set);


/*===========================================================================*/
/**  @brief Retrieves the maximum number of users supported by the viewing card and the CA Kernel.

@param[in] obj_handle - handle of the object on which this operation has to be performed.
@param[out] num_users - pointer to the variable receiving the num_users value.

@retval #VGC_API_STATUS_OK if the operation completed successfully, or
@retval #VGC_API_STATUS_OBJECT_NOT_FOUND if an invalid object handle was passed, or
@retval #VGC_API_STATUS_INVALID_REQUEST if one or more parameters are invalid or
@retval #VGC_API_STATUS_FAIL if the operation failed.
*/
VGC_API_STATUS VGC_API_SysParentalConfig_GetNumberOfUsers (VGC_API_Handle obj_handle, uint32_t *num_users);


/*===========================================================================*/
/**  @brief Defines or changes the master PIN value.

@param[in] obj_handle - handle of the object on which this operation has to be performed.
@param[in] old_master_pin - current master PIN value. This parameter is ignored if master PIN was never set.
@param[in] new_master_pin - new master PIN value.

@retval #VGC_API_STATUS_OK if the operation completed successfully, or
@retval #VGC_API_STATUS_OBJECT_NOT_FOUND if an invalid object handle was passed, or
@retval #VGC_API_STATUS_INVALID_REQUEST if one or more parameters are invalid or
@retval #VGC_API_STATUS_FAIL if the operation failed.
*/
VGC_API_STATUS VGC_API_SysParentalConfig_SetMasterPin (VGC_API_Handle obj_handle, uint32_t old_master_pin, uint32_t new_master_pin);


/*===========================================================================*/
/**  @brief Defines or changes the user PIN value (only in multi-user systems).

@param[in] obj_handle - handle of the object on which this operation has to be performed.
@param[in] user_id - contains the user_id value for this request.
@param[in] master_pin - current master PIN value.
@param[in] user_pin - new user PIN value.

@retval #VGC_API_STATUS_OK if the operation completed successfully, or
@retval #VGC_API_STATUS_OBJECT_NOT_FOUND if an invalid object handle was passed, or
@retval #VGC_API_STATUS_INVALID_REQUEST if one or more parameters are invalid or
@retval #VGC_API_STATUS_FAIL if the operation failed.
*/
VGC_API_STATUS VGC_API_SysParentalConfig_SetUserPin (VGC_API_Handle obj_handle, uint32_t user_id, uint32_t master_pin, uint32_t user_pin);


/*===========================================================================*/
/**  @brief Retrieves the system lock mode.

@param[in] obj_handle - handle of the object on which this operation has to be performed.
@param[out] sys_lock - pointer to the variable receiving the system lock mode. See possible values in \ref VGC_API_SYSTEM_LOCK_MODE.

@retval #VGC_API_STATUS_OK if the operation completed successfully, or
@retval #VGC_API_STATUS_OBJECT_NOT_FOUND if an invalid object handle was passed, or
@retval #VGC_API_STATUS_INVALID_REQUEST if one or more parameters are invalid or
@retval #VGC_API_STATUS_FAIL if the operation failed, or
@retval #VGC_API_STATUS_CARD_ERROR if there is a card problem.
*/
VGC_API_STATUS VGC_API_SysParentalConfig_GetSystemLockMode (VGC_API_Handle obj_handle, uint32_t *sys_lock);


/*===========================================================================*/
/**  @brief Sets system lock mode.

@param[in] obj_handle - handle of the object on which this operation has to be performed.
@param[in] sys_lock - system lock mode. See possible values in \ref VGC_API_SYSTEM_LOCK_MODE
@param[in] master_pin - current master PIN value.

@retval #VGC_API_STATUS_OK if the operation completed successfully, or
@retval #VGC_API_STATUS_OBJECT_NOT_FOUND if an invalid object handle was passed, or
@retval #VGC_API_STATUS_INVALID_REQUEST if one or more parameters are invalid or
@retval #VGC_API_STATUS_FAIL if the operation failed, or
@retval #VGC_API_STATUS_CARD_ERROR if there is a card problem.
*/
VGC_API_STATUS VGC_API_SysParentalConfig_SetSystemLockMode (VGC_API_Handle obj_handle, uint32_t sys_lock, uint32_t master_pin);


/*===========================================================================*/
/**  @brief Retrieves the local parental restrictions control mode.

@param[in] obj_handle - handle of the object on which this operation has to be performed.
@param[in] user_id - contains the user_id value for this request.
@param[out] local_rest - pointer to the variable receiving the local restriction mode. See possible values in \ref VGC_API_LOCAL_RESTRICTIONS.

@retval #VGC_API_STATUS_OK if the operation completed successfully, or
@retval #VGC_API_STATUS_OBJECT_NOT_FOUND if an invalid object handle was passed, or
@retval #VGC_API_STATUS_INVALID_REQUEST if one or more parameters are invalid or
@retval #VGC_API_STATUS_FAIL if the operation failed, or
@retval #VGC_API_STATUS_CARD_ERROR if there is a card problem.
*/
VGC_API_STATUS VGC_API_SysParentalConfig_GetLocalRestrictionsMode (VGC_API_Handle obj_handle, uint32_t user_id, uint32_t *local_rest);


/*===========================================================================*/
/**  @brief Sets the local parental restrictions control mode.
This method allows application to disable all the local parental restriction control except the watershed limit.

@param[in] obj_handle - handle of the object on which this operation has to be performed.
@param[in] user_id - contains the user_id value for this request.
@param[in] master_pin - current master PIN value.
@param[in] local_rest - local restriction mode. See possible values in \ref VGC_API_LOCAL_RESTRICTIONS.

@retval #VGC_API_STATUS_OK if the operation completed successfully, or
@retval #VGC_API_STATUS_OBJECT_NOT_FOUND if an invalid object handle was passed, or
@retval #VGC_API_STATUS_INVALID_REQUEST if one or more parameters are invalid or
@retval #VGC_API_STATUS_FAIL if the operation failed, or
@retval #VGC_API_STATUS_CARD_ERROR if there is a card problem.
*/
VGC_API_STATUS VGC_API_SysParentalConfig_SetLocalRestrictionsMode (VGC_API_Handle obj_handle, uint32_t user_id, uint32_t master_pin, uint32_t local_rest);


/*===========================================================================*/
/**  @brief Check if passed PIN value is correct. 
Note that this function also influences on the max number of PIN enters.

@param[in] obj_handle - handle of the object on which this operation has to be performed.
@param[in] master_pin - contains the master_pin value for this request.
@param[out] pin_valid - pointer to the variable receiving the Master PIN validity status. Possible values for this variable are either #VGC_YES or #VGC_NO.

@retval #VGC_API_STATUS_OK if the operation completed successfully, or
@retval #VGC_API_STATUS_OBJECT_NOT_FOUND if an invalid object handle was passed, or
@retval #VGC_API_STATUS_INVALID_REQUEST if one or more parameters are invalid or
@retval #VGC_API_STATUS_FAIL if the operation failed, or
@retval #VGC_API_STATUS_CARD_ERROR if there is a card problem.
*/
VGC_API_STATUS VGC_API_SysParentalConfig_CheckMasterPin (VGC_API_Handle obj_handle, uint32_t master_pin, uint8_t *pin_valid);

/** @}
* End of VGC_API_SysParentalConfig group belonging
*/





/** @addtogroup VGC_API_ParentalSettings ParentalSettings Class
Object of this class provides methods that  are intended to control Parental Settings
*@{
*/

/**
* @addtogroup VGC_API_PIN_TYPES  PIN types
* @{
*/
#define VGC_API_PRIMARY_PIN_TYPE             0U		/*!< @brief Primary user PIN. */
#define VGC_API_AUXILIARY_PIN_TYPE           1U		/*!< @brief Auxiliary user PIN */
/** @}
* End of  VGC_API_PIN_TYPES group belonging
*/
/**
* @addtogroup VGC_API_TEMPORARY_UNLOCK  Temporary Unlock Values
* @{
*/
#define VGC_API_TEMPORARY_UNLOCK_OFF          0U		/*!< @brief Temporary unlock is OFF. */
#define VGC_API_TEMPORARY_UNLOCK_ON           1U		/*!< @brief Temporary unlock is ON */
/** @}
* End of  VGC_API_TEMPORARY_UNLOCK group belonging
*/

/*===========================================================================*/
/**  @brief Creates an instance of the ParentalSettings object and returns its handle to the client.
VGC_API allocates and owns the memory for this object. The client must destroy the object
when it is no longer needed.

@param[out] obj_handle - pointer to the object handle to be returned to a client.

@retval #VGC_API_STATUS_OK if the object is created successfully, or
@retval #VGC_API_STATUS_OUT_OF_RESOURCES if there were not enough resources to create the requested object.
*/
VGC_API_STATUS VGC_API_ParentalSettings_CreateObject (VGC_API_Handle *obj_handle);


/*===========================================================================*/
/**  @brief Destroys the specified instance of the ParentalSettings object.
VGC_API releases all the resources used by this object.

@param[in] obj_handle - handle of the object to be destroyed.

@retval #VGC_API_STATUS_OK if the object was destroyed or
@retval #VGC_API_STATUS_OBJECT_NOT_FOUND if an invalid object handle was passed.
*/
VGC_API_STATUS VGC_API_ParentalSettings_DestroyObject (VGC_API_Handle obj_handle);

/*===========================================================================*/
/**  @brief Sets the client notification function for this instance of the ParentalSettings object.
Sets the notification function that is called by the VGC API every time the
information in the object is updated.
Application is notified every time any property of the requested slot is changed.


@param[in] obj_handle - handle of the object to which the notification function has to be set.
@param[in] pNotify - pointer to the VGC_API_ClientNotify function; a NULL pointer removes the notification function.

  @retval  #VGC_API_STATUS_OK if the notification function was successfully set, or
  @retval #VGC_API_STATUS_OBJECT_NOT_FOUND if an invalid object handle was passed.
*/
VGC_API_STATUS VGC_API_ParentalSettings_SetClientNotify (VGC_API_Handle obj_handle, IN VGC_API_ClientNotify *pNotify);

/*===========================================================================*/
/**  @brief Check if passed PIN value is correct. 
Note that this function also influences on the max number of PIN enters.

@param[in] obj_handle - handle of the object on which this operation has to be performed.
@param[in] master_pin - contains the master_pin value for this request.
@param[out] pin_valid - pointer to the variable receiving the Master PIN validity status. Possible values for this variable are either #VGC_YES or #VGC_NO.

@retval #VGC_API_STATUS_OK if the operation completed successfully, or
@retval #VGC_API_STATUS_OBJECT_NOT_FOUND if an invalid object handle was passed, or
@retval #VGC_API_STATUS_INVALID_REQUEST if one or more parameters are invalid or
@retval #VGC_API_STATUS_FAIL if the operation failed, or
@retval #VGC_API_STATUS_CARD_ERROR if there is a card problem.
*/
VGC_API_STATUS VGC_API_ParentalSettings_CheckMasterPin (VGC_API_Handle obj_handle, uint32_t master_pin, uint8_t *pin_valid);



/*===========================================================================*/
/**  @brief Sets current user ID (only in multi-user systems).
Note that this function also influences on the max number of PIN entries.

@param[in] obj_handle - handle of the object on which this operation has to be performed.
@param[in] user_id - contains the user_id value for this request.
@param[in] user_pin - contains the user_pin value for this request.

@retval #VGC_API_STATUS_OK if the operation completed successfully, or
@retval #VGC_API_STATUS_OBJECT_NOT_FOUND if an invalid object handle was passed, or
@retval #VGC_API_STATUS_INVALID_REQUEST if one or more parameters are invalid or
@retval #VGC_API_STATUS_FAIL if the operation failed, or
@retval #VGC_API_STATUS_CARD_ERROR if there is a card problem.
*/
VGC_API_STATUS VGC_API_ParentalSettings_SetCurrentUser (VGC_API_Handle obj_handle, uint32_t user_id, uint32_t user_pin);

/*===========================================================================*/
/**  @brief Checks is user PIN value is set.

@param[in] obj_handle - handle of the object on which this operation has to be performed.
@param[in] pin_type - contains the PIN type for this request.See possible values in \ref VGC_API_PIN_TYPES 
@param[out] pin_set - pointer to the variable receiving the PIN status. Possible values for this variable are either #VGC_YES or #VGC_NO.

@retval #VGC_API_STATUS_OK if the operation completed successfully, or
@retval #VGC_API_STATUS_OBJECT_NOT_FOUND if an invalid object handle was passed, or
@retval #VGC_API_STATUS_INVALID_REQUEST if one or more parameters are invalid or
@retval #VGC_API_STATUS_FAIL if the operation failed.
*/
VGC_API_STATUS VGC_API_ParentalSettings_IsUserPinSet (VGC_API_Handle obj_handle, uint32_t pin_type, uint8_t *pin_set);

/*===========================================================================*/
/**  @brief Check if passed PIN value is correct for the current user. 
Note that this function also influences on the max number of PIN entries.

@param[in] obj_handle - handle of the object on which this operation has to be performed.
@param[in] pin_type - contains the PIN type for this request.See possible values in \ref VGC_API_PIN_TYPES 
@param[in] user_pin - contains the user PIN value for this request.
@param[out] pin_valid - pointer to the variable receiving the PIN validity status. Possible values for this variable are either #VGC_YES or #VGC_NO.

@retval #VGC_API_STATUS_OK if the operation completed successfully, or
@retval #VGC_API_STATUS_OBJECT_NOT_FOUND if an invalid object handle was passed, or
@retval #VGC_API_STATUS_INVALID_REQUEST if one or more parameters are invalid or
@retval #VGC_API_STATUS_FAIL if the operation failed, or
@retval #VGC_API_STATUS_CARD_ERROR if there is a card problem.
*/
VGC_API_STATUS VGC_API_ParentalSettings_CheckUserPin (VGC_API_Handle obj_handle, uint32_t pin_type, uint32_t user_pin,  uint8_t *pin_valid);

/*===========================================================================*/
/**  @brief Defines or changes the user PIN value (only in multi-user systems).
Note that this function also influences on the max number of PIN entries.

@param[in] obj_handle - handle of the object on which this operation has to be performed.
@param[in] pin_type - contains the PIN type for this request.See possible values in \ref VGC_API_PIN_TYPES 
@param[in] old_pin - current PIN value.
@param[in] new_pin - new PIN value.

@retval #VGC_API_STATUS_OK if the operation completed successfully, or
@retval #VGC_API_STATUS_OBJECT_NOT_FOUND if an invalid object handle was passed, or
@retval #VGC_API_STATUS_INVALID_REQUEST if one or more parameters are invalid or
@retval #VGC_API_STATUS_FAIL if the operation failed.
*/
VGC_API_STATUS VGC_API_ParentalSettings_SetUserPin (VGC_API_Handle obj_handle, uint32_t pin_type, uint32_t old_pin,  uint32_t new_pin);

/*===========================================================================*/
/**  @brief Retrieves current the parental settings enforcement.

@param[in] obj_handle - handle of the object on which this operation has to be performed.
@param[out] temp_unlock - pointer to the variable receiving the temporary unlock mode value. See possible values in \ref VGC_API_TEMPORARY_UNLOCK

@retval #VGC_API_STATUS_OK if the operation completed successfully, or
@retval #VGC_API_STATUS_OBJECT_NOT_FOUND if an invalid object handle was passed, or
@retval #VGC_API_STATUS_INVALID_REQUEST if one or more parameters are invalid or
@retval #VGC_API_STATUS_FAIL if the operation failed, or
@retval #VGC_API_STATUS_CARD_ERROR if there is a card problem.
*/
VGC_API_STATUS VGC_API_ParentalSettings_GetTempUnlockMode (VGC_API_Handle obj_handle, uint32_t *temp_unlock);


/*===========================================================================*/
/**  @brief Sets the current state of the parental settings enforcement.

@param[in] obj_handle - handle of the object on which this operation has to be performed.
@param[in] temp_unlock - current temporary unlock mode value. See possible values in \ref VGC_API_TEMPORARY_UNLOCK
@param[in] master_pin - current master PIN value. It is mutually exclusive with the PIN certificate parameter.
@param[in] pin_certificate - PIN certificate object (created earlier via PinCertificate object).
@param[in] pin_certificate_size - contains the size of the pin_certificate array.

@retval #VGC_API_STATUS_OK if the operation completed successfully, or
@retval #VGC_API_STATUS_OBJECT_NOT_FOUND if an invalid object handle was passed, or
@retval #VGC_API_STATUS_INVALID_REQUEST if one or more parameters are invalid or
@retval #VGC_API_STATUS_FAIL if the operation failed, or
@retval #VGC_API_STATUS_CARD_ERROR if there is a card problem.
*/
VGC_API_STATUS VGC_API_ParentalSettings_SetTempUnlockMode (VGC_API_Handle obj_handle, uint32_t temp_unlock, uint32_t master_pin, IN_ARRAY  uint8_t *pin_certificate,  uint32_t pin_certificate_size);

/** @}
* End of VGC_API_ParentalSettings group belonging
*/





/** @addtogroup VGC_API_UserLimit UserLimit Class

Object of this class provides methods that  are intended to define the parental control sub-system parameters and the limit values.
*@{
*/


/** @addtogroup VGC_API_LIMIT_ID  Limit IDs
*  @{
*/
#define VGC_API_RATING_LIMIT_ID						1  /*!< @brief Limit ID for the Parental Rating Limit. */
#define VGC_API_SPENDING_LIMIT_ID					2  /*!< @brief Limit ID for the Per-Event Spending Limit. */
#define VGC_API_CUMULATIVE_SPENDING_LIMIT_ID		3  /*!< @brief Limit ID for the Cumulative Spending Limit per user. */
#define VGC_API_CUMULATIVE_BALANCE_LIMIT_ID			4  /*!< @brief Limit ID for the Cumulative Balance Retrieval for all users. */
#define VGC_API_WATERSHED_LIVE_LIMIT_ID				5  /*!< @brief Limit ID for the Watershed Rating Limit on Live Viewing. */
#define VGC_API_WATERSHED_AUTO_PLAYBACK_LIMIT_ID    6  /*!< @brief Limit ID for the Watershed Rating Limit on Auto Playback. */
#define VGC_API_WATERSHED_MANUAL_PLAYBACK_LIMIT_ID  7  /*!< @brief Limit ID for the Watershed Rating Limit on Manual Playback. */
/** @}
* End of  VGC_API_LIMIT_ID group belonging
*/

/** @addtogroup VGC_API_LIMIT_TYPE  Limits Value Types
*  @{
*/
#define VGC_API_LIMIT_TYPE_RANGE      1U  /*!< @brief Limit value contains actual, minimum, and maximum numeric fields. */
#define VGC_API_LIMIT_TYPE_BITMAP     2U  /*!< @brief Limit value contains a bitmap field. A bit 0 of the byte 0 is considered as the first bit. */
#define VGC_API_LIMIT_TYPE_VALUE      3U  /*!< @brief Limit value contains a single numeric field. */
/** @}
* End of  VGC_API_LIMIT_TYPE group belonging
*/


/*===========================================================================*/
/**  @brief Creates an instance of the UserLimit object and returns its handle to the client.
VGC_API allocates and owns the memory for this object. The client must destroy the object
when it is no longer needed.

@param[out] obj_handle - pointer to the object handle to be returned to a client.

@retval #VGC_API_STATUS_OK if the object is created successfully, or
@retval #VGC_API_STATUS_OUT_OF_RESOURCES if there were not enough resources to create the requested object.
*/
VGC_API_STATUS VGC_API_UserLimit_CreateObject (VGC_API_Handle *obj_handle);


/*===========================================================================*/
/**  @brief Destroys the specified instance of the UserLimit object.
VGC_API releases all the resources used by this object.

@param[in] obj_handle - handle of the object to be destroyed.

@retval #VGC_API_STATUS_OK if the object was destroyed or
@retval #VGC_API_STATUS_OBJECT_NOT_FOUND if an invalid object handle was passed.
*/
VGC_API_STATUS VGC_API_UserLimit_DestroyObject (VGC_API_Handle obj_handle);


/*===========================================================================*/
/**  @brief Sets client specific data for this instance of the UserLimit object.
This data can be retrieved at any time by calling VGC_API_UserLimit_GetCookie function.

@param[in] obj_handle - handle of the object to which the cookie has to be set.
@param[in] cookie - the value that has to be set as the cookie.

@retval #VGC_API_STATUS_OK if the data was successfully set, or
@retval #VGC_API_STATUS_OBJECT_NOT_FOUND if an invalid object handle was passed.
*/
VGC_API_STATUS VGC_API_UserLimit_SetCookie(VGC_API_Handle obj_handle, IN void *cookie);


/*===========================================================================*/
/**  @brief Retrieves client specific data from this instance of the UserLimit object.
Returns client specific data that was previously set by the function VGC_API_UserLimit_SetCookie function.

@param[in] obj_handle - handle of the object to which the cookie has to be set.
@param[out] cookie - pointer to the placeholder for the client data.

@retval #VGC_API_STATUS_OK if the data was successfully received, or
@retval #VGC_API_STATUS_OBJECT_NOT_FOUND if an invalid object handle was passed.
*/
VGC_API_STATUS VGC_API_UserLimit_GetCookie(VGC_API_Handle obj_handle, OUT void **cookie);


/*===========================================================================*/
/**  @brief Sets the client notification function for this instance of the UserLimit object.
Sets the notification function that is called by the VGC API every time the
information in the object is updated.
The notification callback will be called if parental limits were changed over the air.


@param[in] obj_handle - handle of the object to which the notification function has to be set.
@param[in] pNotify - pointer to the VGC_API_ClientNotify function; a NULL pointer removes the notification function.

  @retval  #VGC_API_STATUS_OK if the notification function was successfully set, or
  @retval #VGC_API_STATUS_OBJECT_NOT_FOUND if an invalid object handle was passed.
*/
VGC_API_STATUS VGC_API_UserLimit_SetClientNotify (VGC_API_Handle obj_handle, IN VGC_API_ClientNotify *pNotify);


/*===========================================================================*/
/**  @brief Sets current user ID (in multi-user system only).
Note that each new instance of this object is created with the default user ID value.

@param[in] obj_handle - handle of the object on which this operation has to be performed.
@param[in] user_id - contains the user_id value for this request.

@retval #VGC_API_STATUS_OK if the operation completed successfully, or
@retval #VGC_API_STATUS_OBJECT_NOT_FOUND if an invalid object handle was passed, or
@retval #VGC_API_STATUS_INVALID_REQUEST if one or more parameters are invalid or
@retval #VGC_API_STATUS_FAIL if the operation failed, or
@retval #VGC_API_STATUS_CARD_ERROR if there is a card problem.
*/
VGC_API_STATUS VGC_API_UserLimit_SetUserId (VGC_API_Handle obj_handle, uint32_t user_id);


/*===========================================================================*/
/**  @brief Sets limit ID (defined in \ref VGC_API_LIMIT_ID) for which the parameters will be retrieved or set.
Note that, for example, spending limit values must be in sync with the units in which the price is provided.

@param[in] obj_handle - handle of the object on which this operation has to be performed.
@param[in] limit_id - contains the limit_id value for this request.

@retval #VGC_API_STATUS_OK if the operation completed successfully, or
@retval #VGC_API_STATUS_OBJECT_NOT_FOUND if an invalid object handle was passed, or
@retval #VGC_API_STATUS_INVALID_REQUEST if one or more parameters are invalid or
@retval #VGC_API_STATUS_FAIL if the operation failed, or
@retval #VGC_API_STATUS_CARD_ERROR if there is a card problem.
*/
VGC_API_STATUS VGC_API_UserLimit_SetLimitId (VGC_API_Handle obj_handle, uint32_t limit_id);


/*===========================================================================*/
/**  @brief This method retrieves the LimitDescription property of the UserLimit object.

@param[in] obj_handle - handle of the object on which this operation has to be performed.
@param[out] limit_desc_handle - pointer to the variable receiving the handle of the object with the limit description text.

@retval #VGC_API_STATUS_OK if the operation completed successfully, or
@retval #VGC_API_STATUS_OBJECT_NOT_FOUND if an invalid object handle was passed, or
@retval #VGC_API_STATUS_INVALID_REQUEST if one or more parameters are invalid or
@retval #VGC_API_STATUS_FAIL if the operation failed, or
@retval #VGC_API_STATUS_CARD_ERROR if there is a card problem.
*/
VGC_API_STATUS VGC_API_UserLimit_GetLimitDescription (VGC_API_Handle obj_handle, SYSTEMSTRING_Handle *limit_desc_handle);


/*===========================================================================*/
/**  @brief Retrieves the limit value type (i.e. value, range or type).

@param[in] obj_handle - handle of the object on which this operation has to be performed.
@param[out] value_type - pointer to the variable receiving the type of the limit value. See possible values in \ref VGC_API_LIMIT_TYPE

@retval #VGC_API_STATUS_OK if the operation completed successfully, or
@retval #VGC_API_STATUS_OBJECT_NOT_FOUND if an invalid object handle was passed, or
@retval #VGC_API_STATUS_INVALID_REQUEST if one or more parameters are invalid or
@retval #VGC_API_STATUS_FAIL if the operation failed, or
@retval #VGC_API_STATUS_CARD_ERROR if there is a card problem.
*/
VGC_API_STATUS VGC_API_UserLimit_GetLimitValueType (VGC_API_Handle obj_handle, uint32_t *value_type);


/*===========================================================================*/
/**  @brief Retrieves the numeric type (#VGC_API_LIMIT_TYPE_VALUE) limit value.

@param[in] obj_handle - handle of the object on which this operation has to be performed.
@param[in] user_pin - contains the user_pin value for this request.
@param[out] num_value_limit - pointer to the variable receiving the num_value_limit value.

@retval #VGC_API_STATUS_OK if the operation completed successfully, or
@retval #VGC_API_STATUS_OBJECT_NOT_FOUND if an invalid object handle was passed, or
@retval #VGC_API_STATUS_INVALID_REQUEST if one or more parameters are invalid or
@retval #VGC_API_STATUS_FAIL if the operation failed, or
@retval #VGC_API_STATUS_CARD_ERROR if there is a card problem.
*/
VGC_API_STATUS VGC_API_UserLimit_GetNumValueLimit (VGC_API_Handle obj_handle, uint32_t user_pin, uint32_t *num_value_limit);


/*===========================================================================*/
/**  @brief Sets the numeric type (#VGC_API_LIMIT_TYPE_VALUE) limit value.

@param[in] obj_handle - handle of the object on which this operation has to be performed.
@param[in] master_pin - contains the master_pin value for this request.
@param[in] num_value_limit - contains the num_value_limit value for this request.

@retval #VGC_API_STATUS_OK if the operation completed successfully, or
@retval #VGC_API_STATUS_OBJECT_NOT_FOUND if an invalid object handle was passed, or
@retval #VGC_API_STATUS_INVALID_REQUEST if one or more parameters are invalid or
@retval #VGC_API_STATUS_FAIL if the operation failed, or
@retval #VGC_API_STATUS_CARD_ERROR if there is a card problem.
*/
VGC_API_STATUS VGC_API_UserLimit_SetNumValueLimit (VGC_API_Handle obj_handle, uint32_t master_pin, uint32_t num_value_limit);


/*===========================================================================*/
/**  @brief Retrieves the range type (#VGC_API_LIMIT_TYPE_RANGE) limit value.

@param[in] obj_handle - handle of the object on which this operation has to be performed.
@param[in] user_pin - contains the user_pin value for this request.
@param[out] min_value - pointer to the variable receiving the min_value value.
@param[out] max_value - pointer to the variable receiving the max_value value.
@param[out] cur_value - pointer to the variable receiving the cur_value value.

@retval #VGC_API_STATUS_OK if the operation completed successfully, or
@retval #VGC_API_STATUS_OBJECT_NOT_FOUND if an invalid object handle was passed, or
@retval #VGC_API_STATUS_INVALID_REQUEST if one or more parameters are invalid or
@retval #VGC_API_STATUS_FAIL if the operation failed, or
@retval #VGC_API_STATUS_CARD_ERROR if there is a card problem.
*/
VGC_API_STATUS VGC_API_UserLimit_GetRangeLimit (VGC_API_Handle obj_handle, uint32_t user_pin, uint32_t *min_value, uint32_t *max_value, uint32_t *cur_value);


/*===========================================================================*/
/**  @brief Sets the range type (#VGC_API_LIMIT_TYPE_RANGE) limit value.

@param[in] obj_handle - handle of the object on which this operation has to be performed.
@param[in] master_pin - contains the master_pin value for this request.
@param[in] cur_value - contains the cur_value value for this request.

@retval #VGC_API_STATUS_OK if the operation completed successfully, or
@retval #VGC_API_STATUS_OBJECT_NOT_FOUND if an invalid object handle was passed, or
@retval #VGC_API_STATUS_INVALID_REQUEST if one or more parameters are invalid or
@retval #VGC_API_STATUS_FAIL if the operation failed, or
@retval #VGC_API_STATUS_CARD_ERROR if there is a card problem.
*/
VGC_API_STATUS VGC_API_UserLimit_SetRangeLimit (VGC_API_Handle obj_handle, uint32_t master_pin, uint32_t cur_value);


/*===========================================================================*/
/**  @brief Retrieves the bitmap type (#VGC_API_LIMIT_TYPE_BITMAP) limit value.
Note that, for example, rating limit value is defined by the system and treated by the CA Kernel as GIGO.

@param[in] obj_handle - handle of the object on which this operation has to be performed.
@param[in] user_pin - contains the user_pin value for this request.
@param[out] bitmap_limit - pointer to the array of "uint8_t" type that receives the bitmap_limit value.
@param[in,out] bitmap_limit_size - specifies the allocated size for the bitmap_limit array on entrance and the actual returned data size upon return.

@retval #VGC_API_STATUS_OK if the operation completed successfully, or
@retval #VGC_API_STATUS_OBJECT_NOT_FOUND if an invalid object handle was passed, or
@retval #VGC_API_STATUS_INVALID_REQUEST if one or more parameters are invalid or
@retval #VGC_API_STATUS_INSUFFICIENT_BUFFER_SIZE if the provided buffer is too small, or
@retval #VGC_API_STATUS_FAIL if the operation failed, or
@retval #VGC_API_STATUS_CARD_ERROR if there is a card problem.
*/
VGC_API_STATUS VGC_API_UserLimit_GetBitmapLimit(VGC_API_Handle obj_handle, uint32_t user_pin, OUT_ARRAY uint8_t *bitmap_limit, IN_OUT uint32_t *bitmap_limit_size);


/*===========================================================================*/
/**  @brief Sets the bitmap type (#VGC_API_LIMIT_TYPE_BITMAP) limit value.

@param[in] obj_handle - handle of the object on which this operation has to be performed.
@param[in] master_pin - contains the master_pin value for this request.
@param[in] bitmap_limit - pointer to the array of "uint8_t" type with bitmap_limit value.
@param[in] bitmap_limit_size - contains the size of the bitmap_limit array.

@retval #VGC_API_STATUS_OK if the operation completed successfully, or
@retval #VGC_API_STATUS_OBJECT_NOT_FOUND if an invalid object handle was passed, or
@retval #VGC_API_STATUS_INVALID_REQUEST if one or more parameters are invalid or
@retval #VGC_API_STATUS_FAIL if the operation failed, or
@retval #VGC_API_STATUS_CARD_ERROR if there is a card problem.
*/
VGC_API_STATUS VGC_API_UserLimit_SetBitmapLimit(VGC_API_Handle obj_handle, uint32_t master_pin, IN_ARRAY uint8_t *bitmap_limit, uint32_t bitmap_limit_size);

/** @}
* End of VGC_API_UserLimit group belonging
*/





/** @addtogroup VGC_API_PinCertificate PinCertificate Class
Object of this class provides methods that  are intended to control System Parental Settings
*@{
*/



/*===========================================================================*/
/**  @brief Creates an instance of the PinCertificate object and returns its handle to the client.
VGC_API allocates and owns the memory for this object. The client must destroy the object
when it is no longer needed.

@param[out] obj_handle - pointer to the object handle to be returned to a client.

@retval #VGC_API_STATUS_OK if the object is created successfully, or
@retval #VGC_API_STATUS_OUT_OF_RESOURCES if there were not enough resources to create the requested object.
*/
VGC_API_STATUS VGC_API_PinCertificate_CreateObject (VGC_API_Handle *obj_handle);


/*===========================================================================*/
/**  @brief Destroys the specified instance of the PinCertificate object.
VGC_API releases all the resources used by this object.

@param[in] obj_handle - handle of the object to be destroyed.

@retval #VGC_API_STATUS_OK if the object was destroyed or
@retval #VGC_API_STATUS_OBJECT_NOT_FOUND if an invalid object handle was passed.
*/
VGC_API_STATUS VGC_API_PinCertificate_DestroyObject (VGC_API_Handle obj_handle);


/*===========================================================================*/
/**  @brief Sets client specific data for this instance of the PinCertificate object.
This data can be retrieved at any time by calling VGC_API_PinCertificate_GetCookie function.

@param[in] obj_handle - handle of the object to which the cookie has to be set.
@param[in] cookie - the value that has to be set as the cookie.

@retval #VGC_API_STATUS_OK if the data was successfully set, or
@retval #VGC_API_STATUS_OBJECT_NOT_FOUND if an invalid object handle was passed.
*/
VGC_API_STATUS VGC_API_PinCertificate_SetCookie(VGC_API_Handle obj_handle, IN void *cookie);


/*===========================================================================*/
/**  @brief Retrieves client specific data from this instance of the PinCertificate object.
Returns client specific data that was previously set by the function VGC_API_PinCertificate_SetCookie function.

@param[in] obj_handle - handle of the object to which the cookie has to be set.
@param[out] cookie - pointer to the placeholder for the client data.

@retval #VGC_API_STATUS_OK if the data was successfully received, or
@retval #VGC_API_STATUS_OBJECT_NOT_FOUND if an invalid object handle was passed.
*/
VGC_API_STATUS VGC_API_PinCertificate_GetCookie(VGC_API_Handle obj_handle, OUT void **cookie);


/*===========================================================================*/
/**  @brief Sets the client notification function for this instance of the PinCertificate object.
Sets the notification function that is called by the VGC API every time the
information in the object is updated.
If this callback is set, the application expects to receive the over the air certificate. In this case the application should not set any other parameters.


@param[in] obj_handle - handle of the object to which the notification function has to be set.
@param[in] pNotify - pointer to the VGC_API_ClientNotify function; a NULL pointer removes the notification function.

  @retval  #VGC_API_STATUS_OK if the notification function was successfully set, or
  @retval #VGC_API_STATUS_OBJECT_NOT_FOUND if an invalid object handle was passed.
*/
VGC_API_STATUS VGC_API_PinCertificate_SetClientNotify (VGC_API_Handle obj_handle, IN VGC_API_ClientNotify *pNotify);


/*===========================================================================*/
/**  @brief Obtains the certificate either arrived from the head end or created locally (by setting all the parameters below).

@param[in] obj_handle - handle of the object on which this operation has to be performed.
@param[out] certificate - pointer to the array of "uint8_t" type that receives the certificate value.
@param[in,out] certificate_size - specifies the allocated size for the certificate array on entrance and the actual returned data size upon return.

@retval #VGC_API_STATUS_OK if the operation completed successfully, or
@retval #VGC_API_STATUS_OBJECT_NOT_FOUND if an invalid object handle was passed, or
@retval #VGC_API_STATUS_INSUFFICIENT_BUFFER_SIZE if the provided buffer is too small, or
@retval #VGC_API_STATUS_INVALID_REQUEST if one or more parameters are invalid or
@retval #VGC_API_STATUS_FAIL if the operation failed.
*/
VGC_API_STATUS VGC_API_PinCertificate_GetCertificate (VGC_API_Handle obj_handle, OUT_ARRAY uint8_t *certificate, IN_OUT uint32_t *certificate_size);


/*===========================================================================*/
/**  @brief Sets current user ID (in multi-user system only).
Note that each new instance of this object is created with the default user ID value.

@param[in] obj_handle - handle of the object on which this operation has to be performed.
@param[in] user_id - contains the user_id value for this request.

@retval #VGC_API_STATUS_OK if the operation completed successfully, or
@retval #VGC_API_STATUS_OBJECT_NOT_FOUND if an invalid object handle was passed, or
@retval #VGC_API_STATUS_INVALID_REQUEST if one or more parameters are invalid or
@retval #VGC_API_STATUS_FAIL if the operation failed.
*/
VGC_API_STATUS VGC_API_PinCertificate_SetUserId (VGC_API_Handle obj_handle, uint32_t user_id);


/*===========================================================================*/
/**  @brief Note that once a certificate is created this PIN value is destroyed and application must enter it again if it needs another certificate.

@param[in] obj_handle - handle of the object on which this operation has to be performed.
@param[in] user_pin - contains the user_pin value for this request.

@retval #VGC_API_STATUS_OK if the operation completed successfully, or
@retval #VGC_API_STATUS_OBJECT_NOT_FOUND if an invalid object handle was passed, or
@retval #VGC_API_STATUS_INVALID_REQUEST if one or more parameters are invalid or
@retval #VGC_API_STATUS_FAIL if the operation failed.
*/
VGC_API_STATUS VGC_API_PinCertificate_SetUserPin (VGC_API_Handle obj_handle, uint32_t user_pin);


/*===========================================================================*/
/**  @brief Sets the certificate applicability flags.

@param[in] obj_handle - handle of the object on which this operation has to be performed.
@param[in] flags - requested flags. See possible values in \ref VGC_API_PIN_CERTIFICATE_FLAGS

@retval #VGC_API_STATUS_OK if the operation completed successfully, or
@retval #VGC_API_STATUS_OBJECT_NOT_FOUND if an invalid object handle was passed, or
@retval #VGC_API_STATUS_INVALID_REQUEST if one or more parameters are invalid or
@retval #VGC_API_STATUS_FAIL if the operation failed.
*/
VGC_API_STATUS VGC_API_PinCertificate_SetCertificateFlags (VGC_API_Handle obj_handle, uint32_t flags);


/*===========================================================================*/
/**  @brief Sets the certificate validity dates.

@param[in] obj_handle - handle of the object on which this operation has to be performed.
@param[in] start_date - contains the start_date value for this request.
@param[in] end_date - contains the end_date value for this request.

@retval #VGC_API_STATUS_OK if the operation completed successfully, or
@retval #VGC_API_STATUS_OBJECT_NOT_FOUND if an invalid object handle was passed, or
@retval #VGC_API_STATUS_INVALID_REQUEST if one or more parameters are invalid or
@retval #VGC_API_STATUS_FAIL if the operation failed.
*/
VGC_API_STATUS VGC_API_PinCertificate_SetCertificateDates (VGC_API_Handle obj_handle, IN SYSTEMTIME_TIMEDATE start_date, IN SYSTEMTIME_TIMEDATE end_date);

/** @}
* End of VGC_API_PinCertificate group belonging
*/


/** @}
* End of PARENTAL_SETTINGS_MANAGEMENT_CLASSES group belonging
*/

/** @addtogroup SUBSCRIBER_NOTIFICATION_MANAGEMENT_CLASSES SUBSCRIBER NOTIFICATION CLASSES
*  @{
*/

/** @addtogroup VGC_API_Bmail Bmail Class
This class provides methods for monitoring the broadcast email messages.
*@{
*/
/**************************************************************************************/
/**************************************************************************************/
/**************************************************************************************/
/*******************  B M A I L    D E F I N I T I O N S  **********************/
/**************************************************************************************/
/**************************************************************************************/
/**************************************************************************************/
/** @addtogroup VGC_API_BMAIL_PROPERTY_ID  Bmail Message Properties
*  @{
*/
#define VGC_API_BMAIL_IS_READ_PROPERTY_VALUE                    1U /*!< @brief Read-write numeric property. If set to #VGC_YES, the subscriber has read the message. */
#define VGC_API_BMAIL_IS_DELETABLE_PROPERTY_VALUE               2U /*!< @brief Read-only numeric property.If set to #VGC_YES, the message can be deleted by subscriber. */
#define VGC_API_BMAIL_MAILBOX_PROPERTY_VALUE                    3U /*!< @brief Read-only numeric property.Signals the mailbox the message belongs to. */
/** @}
* End of  VGC_API_BMAIL_PROPERTY_ID group belonging
*/

/** @addtogroup VGC_API_BMAIL_SPECIAL_VALUES  Bmail Special Values
*  @{
*/
#define VGC_API_BMAIL_INVALID_MESSAGE_ID		                0x00U /*!< @brief Invalid Bmail message ID. */
/** @}
* End of  VGC_API_BMAIL_SPECIAL_VALUES group belonging
*/
/** @addtogroup VGC_API_BMAIL_MESSAGE_FLAG  Bmail Message Query Flags
*  @{
*/
#define VGC_API_BMAIL_ALL_MESSAGES_FLAG                        0U   /*!< @brief Used for retrieval of all message IDs. */
#define VGC_API_BMAIL_UNREAD_MESSAGES_FLAG                     1U   /*!< @brief Used for retrieval of unread message IDs. */
/** @}
* End of  VGC_API_BMAIL_MESSAGE_FLAG group belonging
*/

/*===========================================================================*/
/**  @brief Creates an instance of the Bmail object and returns its handle to the client.
VGC_API allocates and owns the memory for this object. The client must destroy the object
when it is no longer needed.

@param[out] obj_handle - pointer to the object handle to be returned to a client.

@retval #VGC_API_STATUS_OK if the object is created successfully, or
@retval #VGC_API_STATUS_OUT_OF_RESOURCES if there were not enough resources to create the requested object.
*/
VGC_API_STATUS VGC_API_Bmail_CreateObject (VGC_API_Handle *obj_handle);


/*===========================================================================*/
/**  @brief Destroys the specified instance of the Bmail object.
VGC_API releases all the resources used by this object.

@param[in] obj_handle - handle of the object to be destroyed.

@retval #VGC_API_STATUS_OK if the object was destroyed or
@retval #VGC_API_STATUS_OBJECT_NOT_FOUND if an invalid object handle was passed.
*/
VGC_API_STATUS VGC_API_Bmail_DestroyObject (VGC_API_Handle obj_handle);


/*===========================================================================*/
/**  @brief Sets client specific data for this instance of the Bmail object.
This data can be retrieved at any time by calling VGC_API_Bmail_GetCookie function.

@param[in] obj_handle - handle of the object to which the cookie has to be set.
@param[in] cookie - the value that has to be set as the cookie.

@retval #VGC_API_STATUS_OK if the data was successfully set, or
@retval #VGC_API_STATUS_OBJECT_NOT_FOUND if an invalid object handle was passed.
*/
VGC_API_STATUS VGC_API_Bmail_SetCookie(VGC_API_Handle obj_handle, IN void *cookie);


/*===========================================================================*/
/**  @brief Retrieves client specific data from this instance of the Bmail object.
Returns client specific data that was previously set by the function #VGC_API_Bmail_SetCookie function.

@param[in] obj_handle - handle of the object to which the cookie has to be set.
@param[out] cookie - pointer to the placeholder for the client data.

@retval #VGC_API_STATUS_OK if the data was successfully received, or
@retval #VGC_API_STATUS_OBJECT_NOT_FOUND if an invalid object handle was passed.
*/
VGC_API_STATUS VGC_API_Bmail_GetCookie(VGC_API_Handle obj_handle, OUT void **cookie);


/*===========================================================================*/
/**  @brief Sets the client notification function for this instance of the Bmail object.
Sets the notification function that is called by the VGC API every time the
information in the object is updated.

@param[in] obj_handle - handle of the object to which the notification function has to be set.
@param[in] pNotify - pointer to the VGC_API_ClientNotify function; a NULL pointer removes the notification function.

@retval #VGC_API_STATUS_OK if the notification function was successfully set, or
@retval #VGC_API_STATUS_OBJECT_NOT_FOUND if an invalid object handle was passed.
*/
VGC_API_STATUS VGC_API_Bmail_SetClientNotify (VGC_API_Handle obj_handle, IN VGC_API_ClientNotify *pNotify);


/*===========================================================================*/
/**  @brief Retrieves the available Bmail message identifiers.

@param[in] obj_handle - handle of the object on which this operation has to be performed.
@param[in] flag - filter defining the type of messages which IDs should be retrieved. See \ref VGC_API_BMAIL_MESSAGE_FLAG for possible values.
@param[out] message_ids - pointer to the array of "uint32_t" type that receives the message_ids 
@param[in,out] num_message_ids - specifies the allocated size for the message_ids array on entrance and the actual returned data size upon return.

@retval #VGC_API_STATUS_OK if the operation completed successfully, or
@retval #VGC_API_STATUS_OBJECT_NOT_FOUND if an invalid object handle was passed, or
@retval #VGC_API_STATUS_INSUFFICIENT_BUFFER_SIZE if the provided array is too small, or
@retval #VGC_API_STATUS_NOT_READY if the object is not yet ready.
*/
VGC_API_STATUS VGC_API_Bmail_GetMessageIds (VGC_API_Handle obj_handle, uint32_t flag, uint32_t *message_ids, uint32_t *num_message_ids);

/*===========================================================================*/
/**  @brief This method retrieves the expiration date of the Bmail message.
If the retrieved value is equal to #VGC_SYSTEMTIME_TIMEDATE_UNAVAILABLE this means that the expiration date information is not available

@param[in] obj_handle - handle of the object on which this operation has to be performed.
@param[in] message_id - ID of the message for this action.
@param[out] deletion_date - pointer to the variable receiving the message deletion date.

@retval #VGC_API_STATUS_OK if the operation completed successfully, or 
@retval #VGC_API_STATUS_OBJECT_NOT_FOUND if an invalid object handle was passed, or
@retval #VGC_API_STATUS_INVALID_REQUEST if one or more parameters are invalid, or
@retval #VGC_API_STATUS_NOT_READY if the object is not yet ready.
*/
VGC_API_STATUS VGC_API_Bmail_GetMessageExpirationDate (VGC_API_Handle obj_handle,uint32_t message_id, SYSTEMTIME_TIMEDATE *deletion_date);

/*===========================================================================*/
/**  @brief This method retrieves the transmission date of the Bmail message.
If the retrieved value is equal to #VGC_SYSTEMTIME_TIMEDATE_UNAVAILABLE this means that the deletion date information is not available

@param[in] obj_handle - handle of the object on which this operation has to be performed.
@param[in] message_id - ID of the message for this action.
@param[out] transmission_date - pointer to the variable receiving the message transmission date.

@retval #VGC_API_STATUS_OK if the operation completed successfully, or 
@retval #VGC_API_STATUS_OBJECT_NOT_FOUND if an invalid object handle was passed, or
@retval #VGC_API_STATUS_INVALID_REQUEST if one or more parameters are invalid, or
@retval #VGC_API_STATUS_NOT_READY if the object is not yet ready.
*/
VGC_API_STATUS VGC_API_Bmail_GetMessageTransmissionDate (VGC_API_Handle obj_handle,uint32_t message_id, SYSTEMTIME_TIMEDATE *transmission_date);

/*===========================================================================*/
/**  @brief This method retrieves the Bmail message text.

@param[in] obj_handle - handle of the object on which this operation has to be performed.
@param[in] message_id - ID of the message for this action.
@param[out] message_text - array receiving the message text.
@param[in,out] message_text_size - specifies the allocated size for the message text array on entrance and the actual returned data size upon return.

@retval #VGC_API_STATUS_OK if the operation completed successfully, or 
@retval #VGC_API_STATUS_OBJECT_NOT_FOUND if an invalid object handle was passed, or
@retval #VGC_API_STATUS_INVALID_REQUEST if one or more parameters are invalid, or
@retval #VGC_API_STATUS_INSUFFICIENT_BUFFER_SIZE if the provided buffer is too small, or
@retval #VGC_API_STATUS_NOT_READY if the object is not yet ready, or
@retval #VGC_API_STATUS_FAIL if the operation failed.
*/
VGC_API_STATUS VGC_API_Bmail_GetMessageText (VGC_API_Handle obj_handle, uint32_t message_id, uint8_t *message_text, uint32_t *message_text_size);

/*===========================================================================*/
/**  @brief This method retrieves the Bmail message numeric property.

@param[in] obj_handle - handle of the object on which this operation has to be performed.
@param[in] message_id - ID of the message for this action.
@param[in] property_id - ID of the message for this action. See \ref VGC_API_BMAIL_PROPERTY_ID for list of available properties
@param[out] property_value - pointer to the variable that receives the message property value.

@retval #VGC_API_STATUS_OK if the operation completed successfully, or 
@retval #VGC_API_STATUS_OBJECT_NOT_FOUND if an invalid object handle was passed, or
@retval #VGC_API_STATUS_INVALID_REQUEST if one or more parameters are invalid, or
@retval #VGC_API_STATUS_NOT_READY if the object is not yet ready.
*/
VGC_API_STATUS VGC_API_Bmail_GetMessagePropertyValue (VGC_API_Handle obj_handle,uint32_t message_id, uint32_t property_id, uint32_t *property_value);

/*===========================================================================*/
/**  @brief This method sets the Bmail message numeric property.

@param[in] obj_handle - handle of the object on which this operation has to be performed.
@param[in] message_id - ID of the message for this action.
@param[in] property_id - ID of the message for this action.
@param[in] property_value -  property value to be set.

@retval #VGC_API_STATUS_OK if the operation completed successfully, or 
@retval #VGC_API_STATUS_OBJECT_NOT_FOUND if an invalid object handle was passed, or
@retval #VGC_API_STATUS_INVALID_REQUEST if one or more parameters are invalid, or
@retval #VGC_API_STATUS_NOT_READY if the object is not yet ready, or
@retval #VGC_API_STATUS_FAIL if the operation failed.
*/
VGC_API_STATUS VGC_API_Bmail_SetMessagePropertyValue (VGC_API_Handle obj_handle, uint32_t message_id, uint32_t property_id, uint32_t property_value);

/*===========================================================================*/
/**  @brief This method deletes the Bmail message.

@param[in] obj_handle - handle of the object on which this operation has to be performed.
@param[in] message_id - ID of the message for this action.

@retval #VGC_API_STATUS_OK if the operation completed successfully, or 
@retval #VGC_API_STATUS_OBJECT_NOT_FOUND if an invalid object handle was passed, or
@retval #VGC_API_STATUS_INVALID_REQUEST if one or more parameters are invalid, or
@retval #VGC_API_STATUS_NOT_READY if the object is not yet ready, or
@retval #VGC_API_STATUS_FAIL if the operation failed.
*/
VGC_API_STATUS VGC_API_Bmail_DeleteMessage (VGC_API_Handle obj_handle, uint32_t message_id);
/** @}
* End of VGC_API_Bmail group belonging
*/

/** @addtogroup VGC_API_OsdInfo OsdInfo Class
*@{
*/


/*===========================================================================*/
/**  @brief Creates an instance of the OsdInfo object and returns its handle to the client.
VGC_API allocates and owns the memory for this object. The client must destroy the object
when it is no longer needed.

@param[out] obj_handle - pointer to the object handle to be returned to a client.

@retval #VGC_API_STATUS_OK if the object is created successfully, or
@retval #VGC_API_STATUS_OUT_OF_RESOURCES if there were not enough resources to create the requested object.
*/
VGC_API_STATUS VGC_API_OsdInfo_CreateObject (VGC_API_Handle *obj_handle);


/*===========================================================================*/
/**  @brief Destroys the specified instance of the OsdInfo object.
VGC_API releases all the resources used by this object.

@param[in] obj_handle - handle of the object to be destroyed.

@retval #VGC_API_STATUS_OK if the object was destroyed or
@retval #VGC_API_STATUS_OBJECT_NOT_FOUND if an invalid object handle was passed.
*/
VGC_API_STATUS VGC_API_OsdInfo_DestroyObject (VGC_API_Handle obj_handle);


/*===========================================================================*/
/**  @brief Sets client specific data for this instance of the OsdInfo object.
This data can be retrieved at any time by calling VGC_API_OsdInfo_GetCookie function.

@param[in] obj_handle - handle of the object to which the cookie has to be set.
@param[in] cookie - the value that has to be set as the cookie.

@retval #VGC_API_STATUS_OK if the data was successfully set, or
@retval #VGC_API_STATUS_OBJECT_NOT_FOUND if an invalid object handle was passed.
*/
VGC_API_STATUS VGC_API_OsdInfo_SetCookie(VGC_API_Handle obj_handle, IN void *cookie);


/*===========================================================================*/
/**  @brief Retrieves client specific data from this instance of the OsdInfo object.
Returns client specific data that was previously set by the function VGC_API_OsdInfo_SetCookie function.

@param[in] obj_handle - handle of the object to which the cookie has to be set.
@param[out] cookie - pointer to the placeholder for the client data.

@retval #VGC_API_STATUS_OK if the data was successfully received, or
@retval #VGC_API_STATUS_OBJECT_NOT_FOUND if an invalid object handle was passed.
*/
VGC_API_STATUS VGC_API_OsdInfo_GetCookie(VGC_API_Handle obj_handle, OUT void **cookie);


/*===========================================================================*/
/**  @brief Sets the client notification function for this instance of the OsdInfo object.
Sets the notification function that is called by the VGC API every time the
information in the object is updated.
It is recommended that at least one application will set the notification callback and monitor the OSD requests.


@param[in] obj_handle - handle of the object to which the notification function has to be set.
@param[in] pNotify - pointer to the VGC_API_ClientNotify function; a NULL pointer removes the notification function.

  @retval  #VGC_API_STATUS_OK if the notification function was successfully set, or
  @retval #VGC_API_STATUS_OBJECT_NOT_FOUND if an invalid object handle was passed.
*/
VGC_API_STATUS VGC_API_OsdInfo_SetClientNotify (VGC_API_Handle obj_handle, IN VGC_API_ClientNotify *pNotify);


/*===========================================================================*/
/**  @brief Returns the OSD message number. See possible values in \ref VGC_API_EXCEPTION_MESSAGE_NUMBER

@param[in] obj_handle - handle of the object on which this operation has to be performed.
@param[out] msg_number - pointer to the variable receiving the msg_number value.

@retval #VGC_API_STATUS_OK if the operation completed successfully, or
@retval #VGC_API_STATUS_OBJECT_NOT_FOUND if an invalid object handle was passed, or
@retval #VGC_API_STATUS_INVALID_REQUEST if one or more parameters are invalid or
@retval #VGC_API_STATUS_FAIL if the operation failed.
*/
VGC_API_STATUS VGC_API_OsdInfo_GetMessageNumber (VGC_API_Handle obj_handle, uint32_t *msg_number);


/*===========================================================================*/
/**  @brief Returns the text of the OSD message in the current language (if possible).
An empty string means that the OSD has to be removed.

@param[in] obj_handle - handle of the object on which this operation has to be performed.
@param[out] msg_handle - pointer to the variable receiving the handle of the object with the message text.

@retval #VGC_API_STATUS_OK if the operation completed successfully, or
@retval #VGC_API_STATUS_OBJECT_NOT_FOUND if an invalid object handle was passed, or
@retval #VGC_API_STATUS_INVALID_REQUEST if one or more parameters are invalid or
@retval #VGC_API_STATUS_FAIL if the operation failed.
*/
VGC_API_STATUS VGC_API_OsdInfo_GetMessage (VGC_API_Handle obj_handle, SYSTEMSTRING_Handle *msg_handle);


/*===========================================================================*/
/**  @brief Application inform VGC that the OSD was removed from the screen and that the repetitive requests for this OSD should not be sent.

@param[in] obj_handle - handle of the object on which this operation has to be performed.

@retval #VGC_API_STATUS_OK if the operation completed successfully, or
@retval #VGC_API_STATUS_OBJECT_NOT_FOUND if an invalid object handle was passed, or
@retval #VGC_API_STATUS_INVALID_REQUEST if one or more parameters are invalid or
@retval #VGC_API_STATUS_FAIL if the operation failed.
*/
VGC_API_STATUS VGC_API_OsdInfo_CancelMessage (VGC_API_Handle obj_handle);

/** @}
* End of VGC_API_OsdInfo group belonging
*/


/** @}
* End of SUBSCRIBER_NOTIFICATION_MANAGEMENT_CLASSES group belonging
*/


/** @addtogroup VIEWING_AND_RECORDING_MONITORING_CLASSES VIEWING AND RECORDING MONITORING CLASSES
*  @{
*/


/** @addtogroup VGC_API_ContentCaInfo ContentCaInfo Class
*  @{
Methods of this class are used to monitor CA information associated with currently descrambled content
*/

/** @addtogroup VGC_API_OPERATION_STATUS  Operation Status
*  @{
*/
#define VGC_API_OPERATION_SUCCESS      1U   /*!< @brief Operation is sucesssfull */
#define VGC_API_OPERATION_FAILURE      0U   /*!< @brief Operation failed. */
/** @}
* End of  VGC_API_OPERATION_STATUS group belonging
*/


/*===========================================================================*/
/**  @brief Creates an instance of the ContentCaInfo object and returns its handle to the client.
VGC_API allocates and owns the memory for this object. The client must destroy the object
when it is no longer needed.

@param[out] obj_handle - pointer to the object handle to be returned to a client.

@retval #VGC_API_STATUS_OK if the object is created successfully, or
@retval #VGC_API_STATUS_OUT_OF_RESOURCES if there were not enough resources to create the requested object.
*/
VGC_API_STATUS VGC_API_ContentCaInfo_CreateObject (VGC_API_Handle *obj_handle);


/*===========================================================================*/
/**  @brief Destroys the specified instance of the ContentCaInfo object.
VGC_API releases all the resources used by this object.

@param[in] obj_handle - handle of the object to be destroyed.

@retval #VGC_API_STATUS_OK if the object was destroyed or
@retval #VGC_API_STATUS_OBJECT_NOT_FOUND if an invalid object handle was passed.
*/
VGC_API_STATUS VGC_API_ContentCaInfo_DestroyObject (VGC_API_Handle obj_handle);


/*===========================================================================*/
/**  @brief Sets client specific data for this instance of the ContentCaInfo object.
This data can be retrieved at any time by calling VGC_API_ContentCaInfo_GetCookie function.

@param[in] obj_handle - handle of the object to which the cookie has to be set.
@param[in] cookie - the value that has to be set as the cookie.

@retval #VGC_API_STATUS_OK if the data was successfully set, or
@retval #VGC_API_STATUS_OBJECT_NOT_FOUND if an invalid object handle was passed.
*/
VGC_API_STATUS VGC_API_ContentCaInfo_SetCookie(VGC_API_Handle obj_handle, IN void *cookie);


/*===========================================================================*/
/**  @brief Retrieves client specific data from this instance of the ContentCaInfo object.
Returns client specific data that was previously set by the function VGC_API_ContentCaInfo_SetCookie function.

@param[in] obj_handle - handle of the object to which the cookie has to be set.
@param[out] cookie - pointer to the placeholder for the client data.

@retval #VGC_API_STATUS_OK if the data was successfully received, or
@retval #VGC_API_STATUS_OBJECT_NOT_FOUND if an invalid object handle was passed.
*/
VGC_API_STATUS VGC_API_ContentCaInfo_GetCookie(VGC_API_Handle obj_handle, OUT void **cookie);


/*===========================================================================*/
/**  @brief Sets the client notification function for this instance of the ContentCaInfo object.
Sets the notification function that is called by the VGC API every time the
information in the object is updated.

@param[in] obj_handle - handle of the object to which the notification function has to be set.
@param[in] pNotify - pointer to the VGC_API_ClientNotify function; a NULL pointer removes the notification function.

@retval #VGC_API_STATUS_OK if the notification function was successfully set, or
@retval #VGC_API_STATUS_OBJECT_NOT_FOUND if an invalid object handle was passed.
*/
VGC_API_STATUS VGC_API_ContentCaInfo_SetClientNotify (VGC_API_Handle obj_handle, IN VGC_API_ClientNotify *pNotify);

/*===========================================================================*/
/**  @brief This method sets the Blob and binds the ContentCaInfo object.

@param[in] obj_handle - handle of the object on which this operation has to be performed.
@param[in] blob - contains the stored  recording data blob for this request.
@param[in] blob_size - contains the recording data blob size for this request.

@retval #VGC_API_STATUS_OK if the operation completed successfully, or
@retval #VGC_API_STATUS_OBJECT_NOT_FOUND if an invalid object handle was passed, or
@retval #VGC_API_STATUS_INVALID_REQUEST if one or more parameters are invalid, or
@retval #VGC_API_STATUS_FAIL if the operation failed.
*/
VGC_API_STATUS VGC_API_ContentCaInfo_SetBlob (VGC_API_Handle obj_handle, IN_ARRAY uint8_t *blob, uint32_t blob_size);

/*==================================================================*/
/**  @brief Retrieves the parental rating associated with the content.

@param[in] obj_handle - handle of the object on which this operation has to be performed.
@param[in] ca_condition_id - ca condition id associated with the content.
@param[out] rating - pointer to the variable receiving the content parental rating for selected ca_condition_id.

@retval #VGC_API_STATUS_OK if the operation completed successfully, or
@retval #VGC_API_STATUS_OBJECT_NOT_FOUND if an invalid object handle was passed, or
@retval #VGC_API_STATUS_INVALID_REQUEST if one or more parameters are invalid or
@retval #VGC_API_STATUS_FAIL if the parental rating retrieval failed.
*/
VGC_API_STATUS VGC_API_ContentCaInfo_GetParentalRating (uint32_t obj_handle, uint32_t ca_condition_id, uint8_t *rating);

/*===========================================================================*/
/**  @brief Retrieves overall operation (live, playback or recording) status.

@param[in] obj_handle - handle of the object on which this operation has to be performed.
@param[in] ca_condition_id - ca condition id retrieved from the player as well as the obj_handle.
@param[out] op_status - pointer to the variable receiving the operation status flags. See possible values in \ref VGC_API_OPERATION_STATUS.

@retval #VGC_API_STATUS_OK if the operation completed successfully, or
@retval #VGC_API_STATUS_OBJECT_NOT_FOUND if an invalid object handle was passed, or
@retval #VGC_API_STATUS_INVALID_REQUEST if one or more parameters are invalid or
@retval #VGC_API_STATUS_FAIL if the operation failed.
*/
VGC_API_STATUS VGC_API_ContentCaInfo_GetOperationStatus (uint32_t obj_handle, uint32_t ca_condition_id, uint8_t *op_status);


/*===========================================================================*/
/**  @brief Retrieves the entitlement type on which this event is authorized.

@param[in] obj_handle - handle of the object on which this operation has to be performed.
@param[in] ca_condition_id - ca condition id retrieved from the player as well as the obj_handle.
@param[out] entitlement_type - pointer to the variable receiving the entitlement type. See possible values in \ref VGC_API_ENTITELEMENT_TYPES.

@retval #VGC_API_STATUS_OK if the operation completed successfully, or
@retval #VGC_API_STATUS_OBJECT_NOT_FOUND if an invalid object handle was passed, or
@retval #VGC_API_STATUS_INVALID_REQUEST if one or more parameters are invalid or
@retval #VGC_API_STATUS_FAIL if the operation failed.
*/
VGC_API_STATUS VGC_API_ContentCaInfo_GetEntitlementType (uint32_t obj_handle, uint32_t ca_condition_id, uint8_t *entitlement_type);


/*===========================================================================*/
/**  @brief Retrieves the entitlement slot type and the number based on which this event is authorized.

@param[in] obj_handle - handle of the object on which this operation has to be performed.
@param[in] ca_condition_id - ca condition id retrieved from the player as well as the obj_handle.
@param[out] slot_type - pointer to the variable receiving the slot type. See possible values in \ref VGC_API_SLOT_TYPES.
@param[out] slot_num - pointer to the variable receiving the slot number (index) in this particular type .

@retval #VGC_API_STATUS_OK if the operation completed successfully, or
@retval #VGC_API_STATUS_OBJECT_NOT_FOUND if an invalid object handle was passed, or
@retval #VGC_API_STATUS_INVALID_REQUEST if one or more parameters are invalid or
@retval #VGC_API_STATUS_FAIL if the operation failed.
*/
VGC_API_STATUS VGC_API_ContentCaInfo_GetEntitlementSlotInfo (uint32_t obj_handle, uint32_t ca_condition_id, uint8_t *slot_type, uint32_t *slot_num);


/*===========================================================================*/
/**  @brief Retrieves the ca_service ID based on which this event is authorized.

@param[in] obj_handle - handle of the object on which this operation has to be performed.
@param[in] ca_condition_id - ca condition id retrieved from the player as well as the obj_handle.
@param[out] ca_service_id - pointer to the variable receiving the ca service ID.

@retval #VGC_API_STATUS_OK if the operation completed successfully, or
@retval #VGC_API_STATUS_OBJECT_NOT_FOUND if an invalid object handle was passed, or
@retval #VGC_API_STATUS_INVALID_REQUEST if one or more parameters are invalid or
@retval #VGC_API_STATUS_FAIL if the operation failed.
*/
VGC_API_STATUS VGC_API_ContentCaInfo_GetCaServiceId (uint32_t obj_handle, uint32_t ca_condition_id, uint32_t *ca_service_id);


/*===========================================================================*/
/**  @brief Retrieves the SI synchronization token used to verify the SI event name for this event.

@param[in] obj_handle - handle of the object on which this operation has to be performed.
@param[in] ca_condition_id - ca condition id retrieved from the player as well as the obj_handle.
@param[out] token - pointer to the variable receiving the SI sync token. Consult with NDS project team for the details on encoding of this field.

@retval #VGC_API_STATUS_OK if the operation completed successfully, or
@retval #VGC_API_STATUS_OBJECT_NOT_FOUND if an invalid object handle was passed, or
@retval #VGC_API_STATUS_INVALID_REQUEST if one or more parameters are invalid or
@retval #VGC_API_STATUS_FAIL if the operation failed.
*/
VGC_API_STATUS VGC_API_ContentCaInfo_GetSiSyncToken (uint32_t obj_handle, uint32_t ca_condition_id, uint32_t *token);


/*===========================================================================*/
/**  @brief Retrieves the PROMO ID value in order to link to the promo table in SI.

@param[in] obj_handle - handle of the object on which this operation has to be performed.
@param[in] ca_condition_id - ca condition id retrieved from the player as well as the obj_handle.
@param[out] promo_id - pointer to the variable receiving the PROMO ID value. Consult with NDS project team for the details on the promo table availability and format.

@retval #VGC_API_STATUS_OK if the operation completed successfully, or
@retval #VGC_API_STATUS_OBJECT_NOT_FOUND if an invalid object handle was passed, or
@retval #VGC_API_STATUS_INVALID_REQUEST if one or more parameters are invalid or
@retval #VGC_API_STATUS_FAIL if the operation failed.
*/
VGC_API_STATUS VGC_API_ContentCaInfo_GetPromoId (uint32_t obj_handle, uint32_t ca_condition_id, uint32_t *promo_id);


/*===========================================================================*/
/**  @brief Retrieves the array of the viewing problems for this event.

@param[in] obj_handle - handle of the object on which this operation has to be performed.
@param[in] ca_condition_id - contains the ca_condition_id value for this request.
@param[out] problem_ids - pointer to the array of "uint8_t" type that receives the problem_ids value. See possible values in \ref VGC_API_CONTENT_PROBLEM.
@param[in,out] num_problem_ids - specifies the allocated size for the problem_ids array on entrance and the actual returned data size upon return.

@retval #VGC_API_STATUS_OK if the operation completed successfully, or
@retval #VGC_API_STATUS_OBJECT_NOT_FOUND if an invalid object handle was passed, or
@retval #VGC_API_STATUS_INVALID_REQUEST if one or more parameters are invalid or
@retval #VGC_API_STATUS_INSUFFICIENT_BUFFER_SIZE if the provided buffer is too small, or
@retval #VGC_API_STATUS_FAIL if the operation failed.
*/
VGC_API_STATUS VGC_API_ContentCaInfo_GetViewingProblems (uint32_t obj_handle, uint32_t ca_condition_id, OUT_ARRAY uint8_t *problem_ids, IN_OUT uint32_t *num_problem_ids);


/*===========================================================================*/
/**  @brief Retrieves specific viewing problem auxiliary error code that should be presented on UI.

@param[in] obj_handle - handle of the object on which this operation has to be performed.
@param[in] ca_condition_id - contains the ca_condition_id value for this request.
@param[in] problem_id - contains the problem_id value for this request. See possible values in \ref VGC_API_CONTENT_PROBLEM.
@param[out] problem_code - pointer to the variable receiving the problem_code value.

@retval #VGC_API_STATUS_OK if the operation completed successfully, or
@retval #VGC_API_STATUS_OBJECT_NOT_FOUND if an invalid object handle was passed, or
@retval #VGC_API_STATUS_INVALID_REQUEST if one or more parameters are invalid or
@retval #VGC_API_STATUS_FAIL if the operation failed.
*/
VGC_API_STATUS VGC_API_ContentCaInfo_GetViewingProblemCode (uint32_t obj_handle, uint32_t ca_condition_id, uint8_t problem_id, uint32_t *problem_code);


/*===========================================================================*/
/**  @brief Checks if specific viewing problem is present in the status of the running event.

@param[in] obj_handle - handle of the object on which this operation has to be performed.
@param[in] ca_condition_id - contains the ca_condition_id value for this request.
@param[in] problem_id - contains the problem_id value for this request.See possible values in \ref VGC_API_CONTENT_PROBLEM.
@param[out] problem_present - pointer to the variable receiving the problem_present status. Possible values for this variable are either #VGC_YES or #VGC_NO.

@retval #VGC_API_STATUS_OK if the operation completed successfully, or
@retval #VGC_API_STATUS_OBJECT_NOT_FOUND if an invalid object handle was passed, or
@retval #VGC_API_STATUS_INVALID_REQUEST if one or more parameters are invalid or
@retval #VGC_API_STATUS_FAIL if the operation failed.
*/
VGC_API_STATUS VGC_API_ContentCaInfo_IsViewingProblem (uint32_t obj_handle, uint32_t ca_condition_id, uint8_t problem_id,  uint8_t *problem_present);


/*===========================================================================*/
/**  @brief Retrieves the time blackout end time if #VGC_API_CONTENT_PROBLEM_TIME_BLACKOUT problem was present.
If the retrieved value is equal to #VGC_SYSTEMTIME_TIMEDATE_UNAVAILABLE this means that the blackout end time information is not available

@param[in] obj_handle - handle of the object on which this operation has to be performed.
@param[in] ca_condition_id - contains the ca_condition_id value for this request.
@param[out] end_time - pointer to the variable receiving the blackout end time value.

@retval #VGC_API_STATUS_OK if the operation completed successfully, or
@retval #VGC_API_STATUS_OBJECT_NOT_FOUND if an invalid object handle was passed, or
@retval #VGC_API_STATUS_INVALID_REQUEST if one or more parameters are invalid or
@retval #VGC_API_STATUS_FAIL if the operation failed.
*/
VGC_API_STATUS VGC_API_ContentCaInfo_GetBlackoutEndTime (uint32_t obj_handle, uint32_t ca_condition_id, SYSTEMTIME_TIMEDATE *end_time);


/*===========================================================================*/
/**  @brief Retrieves the permitted taping modes.

@param[in] obj_handle - handle of the object on which this operation has to be performed.
@param[in] ca_condition_id - contains the ca_condition_id value for this request.
@param[out] taping_modes - pointer to the variable receiving the taping modes bitmap. See possible values in \ref VGC_API_TAPING_PERMISSIONS.

@retval #VGC_API_STATUS_OK if the operation completed successfully, or
@retval #VGC_API_STATUS_OBJECT_NOT_FOUND if an invalid object handle was passed, or
@retval #VGC_API_STATUS_INVALID_REQUEST if one or more parameters are invalid or
@retval #VGC_API_STATUS_FAIL if the operation failed.
*/
VGC_API_STATUS VGC_API_ContentCaInfo_GetAllowedTapingModes (uint32_t obj_handle, uint32_t ca_condition_id, uint8_t *taping_modes);


/*===========================================================================*/
/**  @brief Checks if the current event is purchasable.

@param[in] obj_handle - handle of the object on which this operation has to be performed.
@param[in] ca_condition_id - contains the ca_condition_id value for this request.
@param[out] purchase_info - pointer to the variable receiving the purchase_info status. Possible values for this variable are either #VGC_YES or #VGC_NO.

@retval #VGC_API_STATUS_OK if the operation completed successfully, or
@retval #VGC_API_STATUS_OBJECT_NOT_FOUND if an invalid object handle was passed, or
@retval #VGC_API_STATUS_INVALID_REQUEST if one or more parameters are invalid or
@retval #VGC_API_STATUS_FAIL if the operation failed.
*/
VGC_API_STATUS VGC_API_ContentCaInfo_IsPurchaseInfoAvailable (uint32_t obj_handle, uint32_t ca_condition_id, uint8_t *purchase_info);


/*===========================================================================*/
/**  @brief Retrieves the array of the exceeded limit ID if #VGC_API_CONTENT_PROBLEM_LIMIT_EXCEEDED problem was present among viewing problems for this event.

@param[in] obj_handle - handle of the object on which this operation has to be performed.
@param[in] ca_condition_id - contains the ca_condition_id value for this request.
@param[out] limit_ids - pointer to the array of "uint8_t" type that receives the limit_ids value.
@param[in,out] num_limit_ids - specifies the allocated size for the limit_ids array on entrance and the actual returned data size upon return.

@retval #VGC_API_STATUS_OK if the operation completed successfully, or
@retval #VGC_API_STATUS_OBJECT_NOT_FOUND if an invalid object handle was passed, or
@retval #VGC_API_STATUS_INVALID_REQUEST if one or more parameters are invalid or
@retval #VGC_API_STATUS_INSUFFICIENT_BUFFER_SIZE if the provided buffer is too small, or
@retval #VGC_API_STATUS_FAIL if the operation failed.
*/
VGC_API_STATUS VGC_API_ContentCaInfo_GetExceededLimits (uint32_t obj_handle, uint32_t ca_condition_id, OUT_ARRAY uint8_t *limit_ids, IN_OUT uint32_t *num_limit_ids);


/*===========================================================================*/
/**  @brief Enables viewing of the event if the #VGC_API_CONTENT_PROBLEM_CONSUMMATION_WARNING ID was present among the viewing problems.

@param[in] obj_handle - handle of the object on which this operation has to be performed.

@retval #VGC_API_STATUS_OK if the operation completed successfully, or
@retval #VGC_API_STATUS_OBJECT_NOT_FOUND if an invalid object handle was passed, or
@retval #VGC_API_STATUS_INVALID_REQUEST if one or more parameters are invalid or
@retval #VGC_API_STATUS_FAIL if the operation failed.
*/
VGC_API_STATUS VGC_API_ContentCaInfo_AllowPpvConsummation (uint32_t obj_handle);


/*===========================================================================*/
/**  @brief Retrieves the exception_code and exception_msg_number

@param[in] obj_handle - handle of the object on which this operation has to be performed.
@param[in] ca_condition_id - contains the ca_condition_id value for this request.
@param[out] exception_code - pointer to the variable receiving the exception code. See possible values in \ref VGC_API_EXCEPTION_CODE
@param[out] exception_msg_number - pointer to the variable receiving the exception message number. See possible values in \ref VGC_API_EXCEPTION_MESSAGE_NUMBER

@retval #VGC_API_STATUS_OK if the operation completed successfully, or
@retval #VGC_API_STATUS_OBJECT_NOT_FOUND if an invalid object handle was passed, or
@retval #VGC_API_STATUS_INVALID_REQUEST if one or more parameters are invalid or
@retval #VGC_API_STATUS_FAIL if the operation failed.
*/
VGC_API_STATUS VGC_API_ContentCaInfo_GetExceptionInfo (uint32_t obj_handle, uint32_t ca_condition_id, uint32_t *exception_code, uint32_t *exception_msg_number);


/*===========================================================================*/
/**  @brief Retrieves the text of the exception message

@param[in] obj_handle - handle of the object on which this operation has to be performed.
@param[in] ca_condition_id - contains the ca_condition_id value for this request.
@param[out] msg_handle - pointer to the variable receiving the handle of the object with the message text.

@retval #VGC_API_STATUS_OK if the operation completed successfully, or
@retval #VGC_API_STATUS_OBJECT_NOT_FOUND if an invalid object handle was passed, or
@retval #VGC_API_STATUS_INVALID_REQUEST if one or more parameters are invalid or
@retval #VGC_API_STATUS_FAIL if the operation failed.
*/
VGC_API_STATUS VGC_API_ContentCaInfo_GetExceptionMessage (uint32_t obj_handle, uint32_t ca_condition_id, SYSTEMSTRING_Handle *msg_handle);

/** @}
* End of VGC_API_ContentCaInfo group belonging
*/


/** @addtogroup VGC_API_RecordingCaInfo RecordingCaInfo Class
Object of this class provides methods that are used to retrieve recording problems. The object must be bound to stored recording info
via setting the stored CA blob prior to perform the queries.
*@{
*/


/** @addtogroup VGC_API_RECORDING_PROBLEM  Recording Recording Problems
*  @{
*/
#define	VGC_API_RECORDING_PROBLEM_UNKNOWN                               0U	/*!< @brief Recording problem - Unknown. */
#define	VGC_API_RECORDING_PROBLEM_CARD_PROBLEM  			            1U	/*!< @brief Recording problem - Smart card problem */
#define	VGC_API_RECORDING_PROBLEM_CARD_NOT_AUTHORIZED		        	2U  /*!< @brief Recording problem - Smart card is  not authorized*/
#define	VGC_API_RECORDING_PROBLEM_CARD_NOT_PAIRED		            	3U	/*!< @brief Recording problem - Smart card is not paired*/
#define	VGC_API_RECORDING_PROBLEM_CARD_ALREADY_CHAINED	        		4U	/*!< @brief Recording problem - Smart card is already chained*/
#define	VGC_API_RECORDING_PROBLEM_INVALID_CA_PACKET		            	5U	/*!< @brief Recording problem - CA packet cannot be processed */
#define	VGC_API_RECORDING_PROBLEM_BLACKOUT			                    6U	/*!< @brief Recording problem - There is a blackout on this program. */
#define	VGC_API_RECORDING_PROBLEM_SERVICE_NOT_AUTHORIZED	            25U	/*!< @brief Recording problem - Service authorization is required*/

#define	VGC_API_RECORDING_PROBLEM_PAUSE_AND_RECORDING_NOT_ALLOWED     	50U	/*!< @brief Recording problem - Pause and/or recording are not allowed. */
#define	VGC_API_RECORDING_PROBLEM_XTV_CONFIGURATION_IS_INCOMPLETE       51U	/*!< @brief Recording problem - Subscriber XTV configuration is incomplete */
#define VGC_API_RECORDING_PROBLEM_ACCESS_CRITERIA_VALIDATION_FAILURE     72U /*!< @brief Recording problem - Recording is not allowed due to access criteria */

/** @}
* End of VGC_API_RECORDING_PROBLEM group belonging
*/


/*===========================================================================*/
/**  @brief Creates an instance of the RecordingCaInfo object and returns its handle to the client.
VGC_API allocates and owns the memory for this object. The client must destroy the object
when it is no longer needed.

@param[out] obj_handle - pointer to the object handle to be returned to a client.

@retval #VGC_API_STATUS_OK if the object is created successfully, or
@retval #VGC_API_STATUS_OUT_OF_RESOURCES if there were not enough resources to create the requested object.
*/
VGC_API_STATUS VGC_API_RecordingCaInfo_CreateObject (VGC_API_Handle *obj_handle);


/*===========================================================================*/
/**  @brief This method sets the Blob and binds the RecordingCaInfo object.

@param[in] obj_handle - handle of the object on which this operation has to be performed.
@param[in] blob - contains the stored  recording data blob for this request.
@param[in] blob_size - contains the recording data blob size for this request.

@retval #VGC_API_STATUS_OK if the operation completed successfully, or
@retval #VGC_API_STATUS_OBJECT_NOT_FOUND if an invalid object handle was passed, or
@retval #VGC_API_STATUS_INVALID_REQUEST if one or more parameters are invalid, or
@retval #VGC_API_STATUS_FAIL if the operation failed.
*/
VGC_API_STATUS VGC_API_RecordingCaInfo_SetBlob (VGC_API_Handle obj_handle, IN_ARRAY uint8_t *blob, uint32_t blob_size);


/*===========================================================================*/
/**  @brief This method retrieves the RecordingProblems property of the RecordingCaInfo object.

@param[in] obj_handle - handle of the object on which this operation has to be performed.
@param[in] stream_pid - contains the stream_pid value for this request.
@param[out] problem_ids - pointer to the array of "uint8_t" type that receives the problem_ids value. See possible values in \ref VGC_API_RECORDING_PROBLEM.
@param[in,out] num_problem_ids - specifies the allocated size for the problem_ids array on entrance and the actual returned data size upon return.

@retval #VGC_API_STATUS_OK if the operation completed successfully, or
@retval #VGC_API_STATUS_OBJECT_NOT_FOUND if an invalid object handle was passed, or
@retval #VGC_API_STATUS_INVALID_REQUEST if one or more parameters are invalid, or
@retval #VGC_API_STATUS_FAIL if the operation failed.
*/
VGC_API_STATUS VGC_API_RecordingCaInfo_GetRecordingProblems(VGC_API_Handle obj_handle, uint32_t stream_pid, OUT_ARRAY uint8_t *problem_ids, IN_OUT uint32_t *num_problem_ids);



/*===========================================================================*/
/**  @brief This method retrieves the CardStatus property of the RecordingCaInfo object.

@param[in] obj_handle - handle of the object on which this operation has to be performed.
@param[out] card_status - pointer to the variable receiving the card_status value.  See possible values in \ref VGC_API_CARD_STATUS.
@param[out] card_type - pointer to the variable receiving the card_type value. See possible values in \ref VGC_API_CARD_TYPES.

@retval #VGC_API_STATUS_OK if the operation completed successfully, or
@retval #VGC_API_STATUS_OBJECT_NOT_FOUND if an invalid object handle was passed, or
@retval #VGC_API_STATUS_INVALID_REQUEST if one or more parameters are invalid, or
@retval #VGC_API_STATUS_FAIL if the operation failed.
*/
VGC_API_STATUS VGC_API_RecordingCaInfo_GetCardStatus (VGC_API_Handle obj_handle, uint32_t *card_status, uint32_t *card_type);


/*===========================================================================*/
/**  @brief This method retrieves the RecordingProblem status from the RecordingCaInfo object.

@param[in] obj_handle - handle of the object on which this operation has to be performed.
@param[in] stream_pid - contains the stream_pid value for this request.
@param[in] problem_id - contains the problem_id value for this request.
@param[out] problem - pointer to the variable receiving the problem status. Possible values for this variable are either #VGC_YES or #VGC_NO.

@retval #VGC_API_STATUS_OK if the operation completed successfully, or
@retval #VGC_API_STATUS_OBJECT_NOT_FOUND if an invalid object handle was passed, or
@retval #VGC_API_STATUS_INVALID_REQUEST if one or more parameters are invalid, or
@retval #VGC_API_STATUS_FAIL if the operation failed.
*/
VGC_API_STATUS VGC_API_RecordingCaInfo_IsRecordingProblem(VGC_API_Handle obj_handle, uint32_t stream_pid, uint32_t problem_id, uint8_t *problem);

/*===========================================================================*/
/**  @brief This method retrieves the RecordingProblemCode property of the RecordingCaInfo object.

@param[in] obj_handle - handle of the object on which this operation has to be performed.
@param[in] stream_pid - contains the stream_pid value for this request.
@param[in] problem_id - contains the problem_id value for this request.
@param[out] problem_code - pointer to the variable receiving the problem_code value.

@retval #VGC_API_STATUS_OK if the operation completed successfully, or 
@retval #VGC_API_STATUS_OBJECT_NOT_FOUND if an invalid object handle was passed, or
@retval #VGC_API_STATUS_INVALID_REQUEST if one or more parameters are invalid, or
@retval #VGC_API_STATUS_FAIL if the operation failed.
*/
VGC_API_STATUS VGC_API_RecordingCaInfo_GetRecordingProblemCode (VGC_API_Handle obj_handle, uint32_t stream_pid, uint8_t problem_id, uint32_t *problem_code);


/*===========================================================================*/
/**  @brief Destroys the specified instance of the RecordingCaInfo object.
VGC_API releases all the resources used by this object.

@param[in] obj_handle - handle of the object to be destroyed.

@retval #VGC_API_STATUS_OK if the object was destroyed or
@retval #VGC_API_STATUS_OBJECT_NOT_FOUND if an invalid object handle was passed.
*/
VGC_API_STATUS VGC_API_RecordingCaInfo_DestroyObject  (VGC_API_Handle obj_handle);

/** @}
* End of VGC_API_RecordingCaInfo group belonging
*/



/** @addtogroup VGC_API_OvertFingerPrint OvertFingerPrint Class
This class provides methods for monitoring the overt fingerprinting requests
and retrieving the information required for displaying the fingerprint.
*@{
*/

/** @addtogroup VGC_API_OVERFINGERPRINT_BINDING_BY  Binding by
*  @{
*/
#define	VGC_API_OVERFINGERPRINT_BY_SESSION_HANDLE               1U	/*!< @brief Binding by session handle. */
#define VGC_API_OVERFINGERPRINT_BY_TYPE                         2U	/*!< @brief Binding by type. */

/** @}
* End of VGC_API_OVERFINGERPRINT_BINDING_BY group belonging
*/

/** @addtogroup VGC_API_OVERFINGERPRINT_TYPE  Overt fingerprinting types
*  @{
*/
#define VGC_API_OVERFINGERPRINT_COMMON_TYPE                     1U	/*!< @brief Common type. */

/** @}
* End of VGC_API_OVERFINGERPRINT_TYPE group belonging
*/

/*===========================================================================*/
/**  @brief Creates an instance of the OvertFingerPrint object and returns its handle to the client.
VGC_API allocates and owns the memory for this object. The client must destroy the object
when it is no longer needed.

@param[out] obj_handle - pointer to the object handle to be returned to a client.

@retval #VGC_API_STATUS_OK if the object is created successfully, or
@retval #VGC_API_STATUS_OUT_OF_RESOURCES if there were not enough resources to create the requested object.
*/
VGC_API_STATUS VGC_API_OvertFingerPrint_CreateObject (VGC_API_Handle *obj_handle);


/*===========================================================================*/
/**  @brief Destroys the specified instance of the OvertFingerPrint object.
VGC_API releases all the resources used by this object.

@param[in] obj_handle - handle of the object to be destroyed.

@retval #VGC_API_STATUS_OK if the object was destroyed or
@retval #VGC_API_STATUS_OBJECT_NOT_FOUND if an invalid object handle was passed.
*/
VGC_API_STATUS VGC_API_OvertFingerPrint_DestroyObject (VGC_API_Handle obj_handle);


/*===========================================================================*/
/**  @brief Sets client specific data for this instance of the OvertFingerPrint object.
This data can be retrieved at any time by calling VGC_API_OvertFingerPrint_GetCookie function.

@param[in] obj_handle - handle of the object to which the cookie has to be set.
@param[in] cookie - the value that has to be set as the cookie.

@retval #VGC_API_STATUS_OK if the data was successfully set, or
@retval #VGC_API_STATUS_OBJECT_NOT_FOUND if an invalid object handle was passed.
*/
VGC_API_STATUS VGC_API_OvertFingerPrint_SetCookie(VGC_API_Handle obj_handle, IN void *cookie);


/*===========================================================================*/
/**  @brief Retrieves client specific data from this instance of the OvertFingerPrint object.
Returns client specific data that was previously set by the function VGC_API_OvertFingerPrint_SetCookie function.

@param[in] obj_handle - handle of the object to which the cookie has to be set.
@param[out] cookie - pointer to the placeholder for the client data.

@retval #VGC_API_STATUS_OK if the data was successfully received, or
@retval #VGC_API_STATUS_OBJECT_NOT_FOUND if an invalid object handle was passed.
*/
VGC_API_STATUS VGC_API_OvertFingerPrint_GetCookie(VGC_API_Handle obj_handle, OUT void **cookie);


/*===========================================================================*/
/**  @brief Sets the client notification function for this instance of the OvertFingerPrint object.
Sets the notification function that is called by the VGC API every time the
information in the object is updated.

@param[in] obj_handle - handle of the object to which the notification function has to be set.
@param[in] pNotify - pointer to the VGC_API_ClientNotify function; a NULL pointer removes the notification function.

@retval #VGC_API_STATUS_OK if the notification function was successfully set, or
@retval #VGC_API_STATUS_OBJECT_NOT_FOUND if an invalid object handle was passed.
*/
VGC_API_STATUS VGC_API_OvertFingerPrint_SetClientNotify (VGC_API_Handle obj_handle, IN VGC_API_ClientNotify *pNotify);


/*===========================================================================*/
/**  @brief Retrieves the current status of the overt fingerprinting request.

@param[in] obj_handle - handle of the object on which this operation has to be performed.
@param[out] is_active - pointer to the variable receiving the request status. Possible values for this variable are either #VGC_YES or #VGC_NO.

@retval #VGC_API_STATUS_OK if the operation completed successfully, or
@retval #VGC_API_STATUS_OBJECT_NOT_FOUND if an invalid object handle was passed, or
@retval #VGC_API_STATUS_INVALID_REQUEST if one or more parameters are invalid or
@retval #VGC_API_STATUS_FAIL if the operation failed.
*/
VGC_API_STATUS VGC_API_OvertFingerPrint_IsActive (VGC_API_Handle obj_handle, uint8_t *is_active);


/*===========================================================================*/
/**  @brief This method retrieves the text colour property of the OvertFingerPrint object.

@param[in] obj_handle - handle of the object on which this operation has to be performed.
@param[out] colour - pointer to the variable receiving the colour value.

@retval #VGC_API_STATUS_OK if the operation completed successfully, or 
@retval #VGC_API_STATUS_OBJECT_NOT_FOUND if an invalid object handle was passed, or
@retval #VGC_API_STATUS_INVALID_REQUEST if one or more parameters are invalid, or
@retval #VGC_API_STATUS_FAIL if the operation failed.
*/
VGC_API_STATUS VGC_API_OvertFingerPrint_GetTextColour (VGC_API_Handle obj_handle, uint32_t *colour);


/*===========================================================================*/
/**  @brief This method retrieves the text size property of the OvertFingerPrint object.

@param[in] obj_handle - handle of the object on which this operation has to be performed.
@param[out] size - pointer to the variable receiving the size value.

@retval #VGC_API_STATUS_OK if the operation completed successfully, or 
@retval #VGC_API_STATUS_OBJECT_NOT_FOUND if an invalid object handle was passed, or
@retval #VGC_API_STATUS_INVALID_REQUEST if one or more parameters are invalid, or
@retval #VGC_API_STATUS_FAIL if the operation failed.
*/
VGC_API_STATUS VGC_API_OvertFingerPrint_GetTextSize (VGC_API_Handle obj_handle, uint32_t *size);


/*===========================================================================*/
/**  @brief This method retrieves the text position property of the OvertFingerPrint object.

@param[in] obj_handle - handle of the object on which this operation has to be performed.
@param[out] x_offset - pointer to the variable receiving the x_offset value.
@param[out] y_offset - pointer to the variable receiving the y_offset value.

@retval #VGC_API_STATUS_OK if the operation completed successfully, or 
@retval #VGC_API_STATUS_OBJECT_NOT_FOUND if an invalid object handle was passed, or
@retval #VGC_API_STATUS_INVALID_REQUEST if one or more parameters are invalid, or
@retval #VGC_API_STATUS_FAIL if the operation failed.
*/
VGC_API_STATUS VGC_API_OvertFingerPrint_GetTextPosition (VGC_API_Handle obj_handle, uint32_t *x_offset, uint32_t *y_offset);


/*===========================================================================*/
/**  @brief This method retrieves the text message property of the OvertFingerPrint object.

@param[in] obj_handle - handle of the object on which this operation has to be performed.
@param[out] message_handle - pointer to the variable receiving the handle of the object with the message text.

@retval #VGC_API_STATUS_OK if the operation completed successfully, or 
@retval #VGC_API_STATUS_OBJECT_NOT_FOUND if an invalid object handle was passed, or
@retval #VGC_API_STATUS_INVALID_REQUEST if one or more parameters are invalid, or
@retval #VGC_API_STATUS_FAIL if the operation failed.
*/
VGC_API_STATUS VGC_API_OvertFingerPrint_GetTextMessage (VGC_API_Handle obj_handle, SYSTEMSTRING_Handle *message_handle);


/*===========================================================================*/
/**  @brief This method retrieves the rectangle colour property of the OvertFingerPrint object.

@param[in] obj_handle - handle of the object on which this operation has to be performed.
@param[out] colour - pointer to the variable receiving the colour value.

@retval #VGC_API_STATUS_OK if the operation completed successfully, or 
@retval #VGC_API_STATUS_OBJECT_NOT_FOUND if an invalid object handle was passed, or
@retval #VGC_API_STATUS_INVALID_REQUEST if one or more parameters are invalid, or
@retval #VGC_API_STATUS_FAIL if the operation failed.
*/
VGC_API_STATUS VGC_API_OvertFingerPrint_GetRectangleColour (VGC_API_Handle obj_handle, uint32_t *colour);


/*===========================================================================*/
/**  @brief This method retrieves the rectangle size property of the OvertFingerPrint object.

@param[in] obj_handle - handle of the object on which this operation has to be performed.
@param[out] height - pointer to the variable receiving the height value.
@param[out] width - pointer to the variable receiving the width value.

@retval #VGC_API_STATUS_OK if the operation completed successfully, or 
@retval #VGC_API_STATUS_OBJECT_NOT_FOUND if an invalid object handle was passed, or
@retval #VGC_API_STATUS_INVALID_REQUEST if one or more parameters are invalid, or
@retval #VGC_API_STATUS_FAIL if the operation failed.
*/
VGC_API_STATUS VGC_API_OvertFingerPrint_GetRectangleSize (VGC_API_Handle obj_handle, uint32_t *height, uint32_t *width);


/*===========================================================================*/
/**  @brief This method retrieves the rectangle position property of the OvertFingerPrint object.

@param[in] obj_handle - handle of the object on which this operation has to be performed.
@param[out] x_offset - pointer to the variable receiving the x_offset value.
@param[out] y_offset - pointer to the variable receiving the y_offset value.

@retval #VGC_API_STATUS_OK if the operation completed successfully, or 
@retval #VGC_API_STATUS_OBJECT_NOT_FOUND if an invalid object handle was passed, or
@retval #VGC_API_STATUS_INVALID_REQUEST if one or more parameters are invalid, or
@retval #VGC_API_STATUS_FAIL if the operation failed.
*/
VGC_API_STATUS VGC_API_OvertFingerPrint_GetRectanglePosition (VGC_API_Handle obj_handle, uint32_t *x_offset, uint32_t *y_offset);


/*===========================================================================*/
/**  @brief This method retrieves the expiration time property of the OvertFingerPrint object.

@param[in] obj_handle - handle of the object on which this operation has to be performed.
@param[out] expiration_time - pointer to the variable receiving the expiration time value.

@retval #VGC_API_STATUS_OK if the operation completed successfully, or 
@retval #VGC_API_STATUS_OBJECT_NOT_FOUND if an invalid object handle was passed, or
@retval #VGC_API_STATUS_INVALID_REQUEST if one or more parameters are invalid, or
@retval #VGC_API_STATUS_FAIL if the operation failed.
*/
VGC_API_STATUS VGC_API_OvertFingerPrint_GetExpirationTime (VGC_API_Handle obj_handle,  SYSTEMTIME_TIMEDATE *expiration_time);

/*===========================================================================*/
/**  @brief This method sets binding type of the OvertFingerPrint object.

@param[in] obj_handle - handle of the object on which this operation has to be performed.
@param[in] binding_type - \ref VGC_API_OVERFINGERPRINT_BINDING_BY
@param[in] binding_value - \ref VGC_API_OVERFINGERPRINT_TYPE or session_handle

@retval #VGC_API_STATUS_OK if the operation completed successfully, or 
@retval #VGC_API_STATUS_OBJECT_NOT_FOUND if an invalid object handle was passed, or
@retval #VGC_API_STATUS_INVALID_REQUEST if one or more parameters are invalid, or
@retval #VGC_API_STATUS_FAIL if the operation failed.
*/

VGC_API_STATUS VGC_API_OvertFingerPrint_SetItem (VGC_API_Handle obj_handle, uint8_t binding_type, uint32_t binding_value);

/** @}
* End of VGC_API_OvertFingerPrint group belonging
*/

/** @}
* End of VIEWING_AND_RECORDING_MONITORING_CLASSES group belonging
*/

/** @addtogroup PPV_MGMNT PPV PAY PER VIEW MANAGEMENT CLASSES
*  @{
*/

/** @addtogroup VGC_API_PpvAction PpvAction Class
*@{
*/

/** @addtogroup VGC_API_PPV_QUERY  PPV Query Types and Flags
*  @{
*/
#define VGC_API_QUERY_ALL_ENTITLEMENT_OPTIONS               0x00FFFFFFU  /*!< @brief PPV object query type. Retrieves all available entitlement options. */
#define VGC_API_QUERY_SUBSCRIPTION_OPTIONS                  0x00000001U  /*!< @brief PPV object query type. Retrieves all Subscription options. */
#define VGC_API_QUERY_PPV_OPTIONS                           0x00000002U  /*!< @brief PPV object query type. Retrieves all Pay Per View options. */
#define VGC_API_QUERY_PPE_OPTIONS                           0x00000004U  /*!< @brief PPV object query type. Retrieves all Pay Per Episode  options(not used in some projects). */
#define VGC_API_QUERY_PPT_OPTIONS                           0x00000008U  /*!< @brief PPV object query type. Retrieves all Pay Per Time options (not used in some projects). */
#define VGC_API_QUERY_PPCW_OPTIONS                          0x00000010U  /*!< @brief PPV object query type. Retrieves all Pay Per Control Word options (not used in some projects). */
#define VGC_API_QUERY_XTV_RENT_OPTIONS                      0x00000020U  /*!< @brief PPV object query type. Retrieves all XTV Rental options. */
#define VGC_API_QUERY_FREE_PREVIEW_OPTIONS                  0x00000040U  /*!< @brief PPV object query type. Retrieves all Free Preview options. */
#define VGC_API_QUERY_IND_FREE_PREVIEW_OPTIONS              0x00000080U  /*!< @brief PPV object query type. Retrieves all Individual Free Preview options (not used in some projects). */
#define VGC_API_QUERY_OPPV_OPTIONS                          0x00000100U  /*!< @brief PPV object query type. Retrieves all Order Ahead Pay Per View options. */
#define VGC_API_QUERY_IMPULSE_SUBSCRIPTION_OPTIONS          0x00000200U  /*!< @brief PPV object query type. Retrieves all Impulse Subscription Purchase options (not used in some projects) . */

#define VGC_API_QUERY_EXCLUDE_NON_PURCHASABLE_OPTIONS_FLAG  0x40000000U  /*!< @brief Query type modifier. Instructs the VGC API to skip the purchase options that are not purchasable */
#define VGC_API_QUERY_IGNORE_IF_EVENT_IS_AUTHORIZED_FLAG    0x80000000U  /*!< @brief Query type modifier. Instructs the VGC API to skip the information retrieval if the event is already authorized. */
/** @}
* End of  VGC_API_PPV_QUERY group belonging
*/

/** @addtogroup VGC_API_COST_TYPES  Cost Types
*  @{
*/
#define VGC_API_VIEWING_COST                            1  /*!< @brief Cost of content viewing only. */
#define VGC_API_VIEWING_TAPING_COST                     2  /*!< @brief Cost of viewing and analog taping. */
/** @}
* End of  VGC_API_COST_TYPES group belonging
*/

/** @addtogroup VGC_API_PURCHASE_PROBLEM  Purchase Problems
*  @{
*/
#define VGC_API_PURCHASE_PROBLEM_UNKNOWN								      0U  /*!< @brief Purchase problem - Invalid/Unknown problem*/
#define VGC_API_PURCHASE_PROBLEM_CARD_PROBLEM							      1U  /*!< @brief Purchase problem - Card problem*/
#define VGC_API_PURCHASE_PROBLEM_CARD_NOT_AUTHORIZED					      2U  /*!< @brief Purchase problem - Card not authorized*/
#define VGC_API_PURCHASE_PROBLEM_CARD_NOT_PAIRED						      3U  /*!< @brief Purchase problem - Card not paired*/
#define VGC_API_PURCHASE_PROBLEM_CARD_ALREADY_CHAINED				          4U  /*!< @brief Purchase problem - The card is already chained*/
#define VGC_API_PURCHASE_PROBLEM_INVALID_CA_PACKET					          5U  /*!< @brief Purchase problem - Invalid CA packet*/
#define VGC_API_PURCHASE_PROBLEM_BLACKOUT								      6U  /*!< @brief Purchase problem - The program is blacked out. */
#define VGC_API_PURCHASE_PROBLEM_TIME_BLACKOUT							      7U  /*!< @brief Purchase problem - There is a time blackout on the program. */
#define VGC_API_PURCHASE_PROBLEM_LIMIT_EXCEEDED						          9U  /*!< @brief Purchase problem - There is an exceeded limit. Call the function VGC_API_PpvAction_GetExceededLimits() to find out which limit is exceeded.*/
#define VGC_API_PURCHASE_PROBLEM_PPV_BLOCKED							     22U  /*!< @brief Purchase problem - PPV is blocked (read additional error code) */
#define VGC_API_PURCHASE_PROBLEM_NO_CONNECTIVITY						     31U  /*!< @brief Purchase problem - No connectivity (STB not connected to phone line or Internet).*/
#define VGC_API_PURCHASE_PROBLEM_ALL_SLOTS_FULL							     32U  /*!< @brief Purchase problem - All slots are full*/
#define VGC_API_PURCHASE_PROBLEM_NON_PPV_SUBSCRIBER						     33U  /*!< @brief Purchase problem - Subscriber is not allowed to purchase PPVs*/
#define VGC_API_PURCHASE_PROBLEM_PAUSE_INTERVAL_EXCEEDED				     34U  /*!< @brief Purchase problem - Live Pause interval exceeded*/
#define VGC_API_PURCHASE_PROBLEM_XTV_PAUSE_AND_RECORDING_NOT_ALLOWED         50U  /*!< @brief Purchase problem - Pause and recording are not allowed*/
#define VGC_API_PURCHASE_PROBLEM_FED_PASSED								     51U  /*!< @brief Purchase problem - Final Expiration Date has passed.*/
#define VGC_API_PURCHASE_PROBLEM_PPV_TOKEN_ERROR						     52U  /*!< @brief Purchase problem - PPV token error*/
#define VGC_API_PURCHASE_PROBLEM_NOT_ENOUGH_BONUS_POINTS			         61U  /*!< @brief Purchase problem - Not enough bonus points*/
#define VGC_API_PURCHASE_PROBLEM_PPV_EXPIRED							     62U  /*!< @brief Purchase problem - PPV expired */
#define VGC_API_PURCHASE_PROBLEM_NO_CONNECTION_WITH_CSS					     63U  /*!< @brief Purchase problem - No connection with CSS. The subscriber is defined in the SMS, but is not connected to this CSS */
#define VGC_API_PURCHASE_PROBLEM_NOT_RELEVANT_PURCHASE_OPTION			     64U  /*!< @brief Purchase problem - Not relevant purchase option */
#define VGC_API_PURCHASE_PROBLEM_BAD_PRICING_TABLE_INDEX				     65U  /*!< @brief Purchase problem - Bad pricing table index */
#define VGC_API_PURCHASE_PROBLEM_CREDIT_EXCEEDED						     66U  /*!< @brief Purchase problem - Credit exceeded (not enough funds) */
/** @}
* End of  VGC_API_PURCHASE_PROBLEM group belonging
*/
/** @addtogroup VGC_API_PURCHASE_STATUS  Purchase Status
*  @{
*/
#define VGC_API_PURCHASE_SUCCESSFUL						1U      /*!< @brief Purchase Status - purchase succeded*/
#define VGC_API_PURCHASE_FAILED_INVALID_PARAMETER	    2U      /*!< @brief Purchase Status - purchase failure due to an invalid parameter.*/
#define VGC_API_PURCHASE_FAILED_CARD_PROBLEM			3U      /*!< @brief Purchase Status - purchase failure due to card problem. */
#define VGC_API_PURCHASE_FAILED							4U      /*!< @brief Purchase Status - general purchase failure*/
/** @}
* End of  VGC_API_PURCHASE_STATUS group belonging
*/


/*===========================================================================*/
/**  @brief Creates an instance of the PpvAction object and returns its handle to the client.
VGC_API allocates and owns the memory for this object. The client must destroy the object
when it is no longer needed.

@param[out] obj_handle - pointer to the object handle to be returned to a client.

@retval #VGC_API_STATUS_OK if the object is created successfully, or
@retval #VGC_API_STATUS_OUT_OF_RESOURCES if there were not enough resources to create the requested object.
*/
VGC_API_STATUS VGC_API_PpvAction_CreateObject (VGC_API_Handle *obj_handle);


/*===========================================================================*/
/**  @brief Destroys the specified instance of the PpvAction object.
VGC_API releases all the resources used by this object.

@param[in] obj_handle - handle of the object to be destroyed.

@retval #VGC_API_STATUS_OK if the object was destroyed or
@retval #VGC_API_STATUS_OBJECT_NOT_FOUND if an invalid object handle was passed.
*/
VGC_API_STATUS VGC_API_PpvAction_DestroyObject (VGC_API_Handle obj_handle);


/*===========================================================================*/
/**  @brief Sets client specific data for this instance of the PpvAction object.
This data can be retrieved at any time by calling VGC_API_PpvAction_GetCookie function.

@param[in] obj_handle - handle of the object to which the cookie has to be set.
@param[in] cookie - the value that has to be set as the cookie.

@retval #VGC_API_STATUS_OK if the data was successfully set, or
@retval #VGC_API_STATUS_OBJECT_NOT_FOUND if an invalid object handle was passed.
*/
VGC_API_STATUS VGC_API_PpvAction_SetCookie(VGC_API_Handle obj_handle, IN void *cookie);


/*===========================================================================*/
/**  @brief Retrieves client specific data from this instance of the PpvAction object.
Returns client specific data that was previously set by the function VGC_API_PpvAction_SetCookie function.

@param[in] obj_handle - handle of the object to which the cookie has to be set.
@param[out] cookie - pointer to the placeholder for the client data.

@retval #VGC_API_STATUS_OK if the data was successfully received, or
@retval #VGC_API_STATUS_OBJECT_NOT_FOUND if an invalid object handle was passed.
*/
VGC_API_STATUS VGC_API_PpvAction_GetCookie(VGC_API_Handle obj_handle, OUT void **cookie);


/*===========================================================================*/
/**  @brief Sets the client notification function for this instance of the PpvAction object.
Sets the notification function that is called by the VGC API every time the
information in the object is updated.
The callback is called only in response to asynchronous action when they have been complete.
Then the application may proceed to query the statuses of the requested operation.


@param[in] obj_handle - handle of the object to which the notification function has to be set.
@param[in] pNotify - pointer to the VGC_API_ClientNotify function; a NULL pointer removes the notification function.

  @retval  #VGC_API_STATUS_OK if the notification function was successfully set, or
  @retval #VGC_API_STATUS_OBJECT_NOT_FOUND if an invalid object handle was passed.
*/
VGC_API_STATUS VGC_API_PpvAction_SetClientNotify (VGC_API_Handle obj_handle, IN VGC_API_ClientNotify *pNotify);


/*===========================================================================*/
/**  @brief This method sets the EventLocator property of the PpvAction object.

@param[in] obj_handle - handle of the object on which this operation has to be performed.
@param[in] locator - contains the locator value for this request.

@retval #VGC_API_STATUS_OK if the operation completed successfully, or
@retval #VGC_API_STATUS_OBJECT_NOT_FOUND if an invalid object handle was passed, or
@retval #VGC_API_STATUS_INVALID_REQUEST if one or more parameters are invalid or
@retval #VGC_API_STATUS_FAIL if the operation failed.
*/
VGC_API_STATUS VGC_API_PpvAction_SetEventLocator (VGC_API_Handle obj_handle,  SYSTEMLOCATOR_Handle locator);


/*===========================================================================*/
/**  @brief Sets watershed limit value for this purchase (value that corresponds to the viewing time). This watershed limit will override default watershed limit set by previously called #VGC_API_PpvAction_SetEventBroadcastTime

@param[in] obj_handle - handle of the object on which this operation has to be performed.
@param[in] watershed_limit - pointer to the array of "uint8_t" type with watershed_limit value.
@param[in] watershed_limit_size - contains the size of the watershed_limit array.

@retval #VGC_API_STATUS_OK if the operation completed successfully, or
@retval #VGC_API_STATUS_OBJECT_NOT_FOUND if an invalid object handle was passed, or
@retval #VGC_API_STATUS_INVALID_REQUEST if one or more parameters are invalid or
@retval #VGC_API_STATUS_FAIL if the operation failed.
*/
VGC_API_STATUS VGC_API_PpvAction_SetWatershedLimit (VGC_API_Handle obj_handle, IN_ARRAY uint8_t *watershed_limit, uint32_t watershed_limit_size);


/*===========================================================================*/
/**  @brief Sets event local broadcast time in order to allow VGC using of default watershed limit value for this purchase. Default watershed will override explicit watershed value set by previously called #VGC_API_PpvAction_SetWatershedLimit

@param[in] obj_handle - handle of the object on which this operation has to be performed.
@param[in] start_time - contains the start_time value for this request.

@retval #VGC_API_STATUS_OK if the operation completed successfully, or
@retval #VGC_API_STATUS_OBJECT_NOT_FOUND if an invalid object handle was passed, or
@retval #VGC_API_STATUS_INVALID_REQUEST if one or more parameters are invalid or
@retval #VGC_API_STATUS_FAIL if the operation failed.
*/
VGC_API_STATUS VGC_API_PpvAction_SetEventBroadcastTime(VGC_API_Handle obj_handle, IN SYSTEMTIME_TIMEDATE start_time);


/*===========================================================================*/
/**  @brief Requests VGC to initiate the purchase packet preparation for the local storage.
This is asynchronous function that will cause the client notification callback when it is done.

@param[in] obj_handle - handle of the object on which this operation has to be performed.

@retval #VGC_API_STATUS_OK if the operation completed successfully, or
@retval #VGC_API_STATUS_OBJECT_NOT_FOUND if an invalid object handle was passed, or
@retval #VGC_API_STATUS_INVALID_REQUEST if one or more parameters are invalid or
@retval #VGC_API_STATUS_FAIL if the operation failed.
*/
VGC_API_STATUS VGC_API_PpvAction_PreparePurchasePacket (VGC_API_Handle obj_handle);


/*===========================================================================*/
/**  @brief Retrieves the purchase packet itself when it is ready.

@param[in] obj_handle - handle of the object on which this operation has to be performed.
@param[out] packet - pointer to the array of "uint8_t" type that receives the packet value.
@param[in,out] packet_size - specifies the allocated size for the packet array on entrance and the actual returned data size upon return.

@retval #VGC_API_STATUS_OK if the operation completed successfully, or
@retval #VGC_API_STATUS_OBJECT_NOT_FOUND if an invalid object handle was passed, or
@retval #VGC_API_STATUS_INVALID_REQUEST if one or more parameters are invalid or
@retval #VGC_API_STATUS_INSUFFICIENT_BUFFER_SIZE if the provided buffer is too small, or
@retval #VGC_API_STATUS_FAIL if the operation failed, or
@retval #VGC_API_STATUS_CARD_ERROR if there is a card problem, or
@retval #VGC_API_STATUS_NOT_READY if the object is not yet ready to return this property.
*/
VGC_API_STATUS VGC_API_PpvAction_GetPurchasePacket (VGC_API_Handle obj_handle, OUT_ARRAY uint8_t *packet, IN_OUT uint32_t *packet_size);


/*===========================================================================*/
/**  @brief Sets purchase packet for the explicit packet purchase.

@param[in] obj_handle - handle of the object on which this operation has to be performed.
@param[in] packet - pointer to the array of "uint8_t" type with packet value.
@param[in] packet_size - contains the size of the packet array.

@retval #VGC_API_STATUS_OK if the operation completed successfully, or
@retval #VGC_API_STATUS_OBJECT_NOT_FOUND if an invalid object handle was passed, or
@retval #VGC_API_STATUS_INVALID_REQUEST if one or more parameters are invalid or
@retval #VGC_API_STATUS_FAIL if the operation failed.
*/
VGC_API_STATUS VGC_API_PpvAction_SetPurchasePacket (VGC_API_Handle obj_handle, IN_ARRAY uint8_t *packet,  uint32_t packet_size);


/*===========================================================================*/
/**  @brief Sets appropriate query type.

@param[in] obj_handle - handle of the object on which this operation has to be performed.
@param[in] query_type - bitmap specifying type of the query. See possible bit values in \ref VGC_API_PPV_QUERY.
@param[in] query_param1 - contains the query_param1 value for this request. For future extensions. Must be set to zero.
@param[in] query_param2 - contains the query_param2 value for this request. For future extensions. Must be set to zero.

@retval #VGC_API_STATUS_OK if the operation completed successfully, or
@retval #VGC_API_STATUS_OBJECT_NOT_FOUND if an invalid object handle was passed, or
@retval #VGC_API_STATUS_INVALID_REQUEST if one or more parameters are invalid or
@retval #VGC_API_STATUS_FAIL if the operation failed.
*/
VGC_API_STATUS VGC_API_PpvAction_SetQueryType (VGC_API_Handle obj_handle, uint32_t query_type, uint32_t query_param1, uint32_t query_param2);


/*===========================================================================*/
/**  @brief Requests VGC to prepare available entitlement options for the corresponding query type.
This is asynchronous function that will cause the client notification callback when it is done.

@param[in] obj_handle - handle of the object on which this operation has to be performed.

@retval #VGC_API_STATUS_OK if the operation completed successfully, or
@retval #VGC_API_STATUS_OBJECT_NOT_FOUND if an invalid object handle was passed, or
@retval #VGC_API_STATUS_INVALID_REQUEST if one or more parameters are invalid or
@retval #VGC_API_STATUS_FAIL if the operation failed.
*/
VGC_API_STATUS VGC_API_PpvAction_PrepareAvailableOptions (VGC_API_Handle obj_handle);


/*===========================================================================*/
/**  @brief Requests an array of option ID corresponding to the query type.

@param[in] obj_handle - handle of the object on which this operation has to be performed.
@param[out] option_ids - pointer to the array of "uint32_t" type that receives the option_ids value.
@param[in,out] num_option_ids - specifies the allocated size for the option_ids array on entrance and the actual returned data size upon return.

@retval #VGC_API_STATUS_OK if the operation completed successfully, or
@retval #VGC_API_STATUS_OBJECT_NOT_FOUND if an invalid object handle was passed, or
@retval #VGC_API_STATUS_INVALID_REQUEST if one or more parameters are invalid or
@retval #VGC_API_STATUS_INSUFFICIENT_BUFFER_SIZE if the provided buffer is too small, or
@retval #VGC_API_STATUS_NOT_READY if the object is not yet ready to return this property, or
@retval #VGC_API_STATUS_FAIL if the operation failed.
*/
VGC_API_STATUS VGC_API_PpvAction_GetAvailableOptions (VGC_API_Handle obj_handle, OUT_ARRAY uint32_t *option_ids, IN_OUT uint32_t *num_option_ids);


/*===========================================================================*/
/**  @brief Check if this event is already authorized.

@param[in] obj_handle - handle of the object on which this operation has to be performed.
@param[out] authorized - pointer to the variable receiving the authorized status. Possible values for this variable are either #VGC_YES or #VGC_NO.

@retval #VGC_API_STATUS_OK if the operation completed successfully, or
@retval #VGC_API_STATUS_OBJECT_NOT_FOUND if an invalid object handle was passed, or
@retval #VGC_API_STATUS_INVALID_REQUEST if one or more parameters are invalid or
@retval #VGC_API_STATUS_FAIL if the operation failed.
*/
VGC_API_STATUS VGC_API_PpvAction_IsEventAuthorized          (VGC_API_Handle obj_handle, uint8_t *authorized);


/*===========================================================================*/
/**  @brief Retrieves final content expiration date.
If the retrieved value is equal to #VGC_SYSTEMTIME_TIMEDATE_UNAVAILABLE this means that the content expiration date is not available

@param[in] obj_handle - handle of the object on which this operation has to be performed.
@param[out] exp_date - pointer to the variable receiving the content expiration date value.

@retval #VGC_API_STATUS_OK if the operation completed successfully, or
@retval #VGC_API_STATUS_OBJECT_NOT_FOUND if an invalid object handle was passed, or
@retval #VGC_API_STATUS_INVALID_REQUEST if one or more parameters are invalid or
@retval #VGC_API_STATUS_FAIL if the operation failed.
*/
VGC_API_STATUS VGC_API_PpvAction_GetContentExpirationDate   (VGC_API_Handle obj_handle, SYSTEMTIME_TIMEDATE *exp_date);


/*===========================================================================*/
/**  @brief Retrieves an array of purchase problem IDs (if any).

@param[in] obj_handle - handle of the object on which this operation has to be performed.
@param[in] option_id - contains the option_id value for this request. If no purchase options is available, should be set to #VGC_API_INVALID_PURCHASE_OPTION_ID
@param[out] problem_ids - pointer to the array of "uint8_t" type that receives the problem_ids. See possible values in \ref VGC_API_PURCHASE_PROBLEM
@param[in,out] num_problem_ids - specifies the allocated size for the problem_ids array on entrance and the actual returned data size upon return.

@retval #VGC_API_STATUS_OK if the operation completed successfully, or
@retval #VGC_API_STATUS_OBJECT_NOT_FOUND if an invalid object handle was passed, or
@retval #VGC_API_STATUS_INVALID_REQUEST if one or more parameters are invalid or
@retval #VGC_API_STATUS_INSUFFICIENT_BUFFER_SIZE if the provided buffer is too small, or
@retval #VGC_API_STATUS_NOT_READY if the object is not yet ready to return this property, or
@retval #VGC_API_STATUS_FAIL if the operation failed.
*/
VGC_API_STATUS VGC_API_PpvAction_GetPurchaseProblems        (VGC_API_Handle obj_handle, uint32_t option_id, OUT_ARRAY uint8_t *problem_ids, IN_OUT uint32_t *num_problem_ids);


/*===========================================================================*/
/**  @brief Retrieves specific purchase problem auxiliary error code that should be presented on UI.

@param[in] obj_handle - handle of the object on which this operation has to be performed.
@param[in] option_id - contains the option_id value for this request. If no purchase options is available, should be set to #VGC_API_INVALID_PURCHASE_OPTION_ID
@param[in] problem_id - contains the problem_id value for this request.
@param[out] problem_code - pointer to the variable receiving the problem_code value.

@retval #VGC_API_STATUS_OK if the operation completed successfully, or
@retval #VGC_API_STATUS_OBJECT_NOT_FOUND if an invalid object handle was passed, or
@retval #VGC_API_STATUS_INVALID_REQUEST if one or more parameters are invalid or
@retval #VGC_API_STATUS_NOT_READY if the object is not yet ready to return this property, or
@retval #VGC_API_STATUS_FAIL if the operation failed.
*/
VGC_API_STATUS VGC_API_PpvAction_GetPurchaseProblemCode     (VGC_API_Handle obj_handle, uint32_t option_id, uint8_t problem_id, uint32_t *problem_code);


/*===========================================================================*/
/**  @brief Checks if specific purchase problem is present in the array for the specific option.

@param[in] obj_handle - handle of the object on which this operation has to be performed.
@param[in] option_id - contains the option_id value for this request. If no purchase options is available, should be set to #VGC_API_INVALID_PURCHASE_OPTION_ID
@param[in] problem_id - contains the problem_id value for this request.
@param[out] problem - pointer to the variable receiving the problem status. Possible values for this variable are either #VGC_YES or #VGC_NO.

@retval #VGC_API_STATUS_OK if the operation completed successfully, or
@retval #VGC_API_STATUS_OBJECT_NOT_FOUND if an invalid object handle was passed, or
@retval #VGC_API_STATUS_INVALID_REQUEST if one or more parameters are invalid or
@retval #VGC_API_STATUS_NOT_READY if the object is not yet ready to return this property, or
@retval #VGC_API_STATUS_FAIL if the operation failed.
*/
VGC_API_STATUS VGC_API_PpvAction_IsPurchaseProblem          (VGC_API_Handle obj_handle, uint32_t option_id, uint8_t problem_id, uint8_t *problem);


/*===========================================================================*/
/**  @brief Retrieves the array of the exceeded limit ID if #VGC_API_PURCHASE_PROBLEM_LIMIT_EXCEEDED problem was present among purchase problems.

@param[in] obj_handle - handle of the object on which this operation has to be performed.
@param[in] option_id - contains the option_id value for this request.
@param[out] limit_ids - pointer to the array of "uint8_t" type that receives the limit_ids value.
@param[in,out] num_limit_ids - specifies the allocated size for the limit_ids array on entrance and the actual returned data size upon return.

@retval #VGC_API_STATUS_OK if the operation completed successfully, or
@retval #VGC_API_STATUS_OBJECT_NOT_FOUND if an invalid object handle was passed, or
@retval #VGC_API_STATUS_INVALID_REQUEST if one or more parameters are invalid or
@retval #VGC_API_STATUS_INSUFFICIENT_BUFFER_SIZE if the provided buffer is too small, or
@retval #VGC_API_STATUS_FAIL if the operation failed.
*/
VGC_API_STATUS VGC_API_PpvAction_GetExceededLimits          (VGC_API_Handle obj_handle, uint32_t option_id, OUT_ARRAY uint8_t *limit_ids, IN_OUT uint32_t *num_limit_ids);


/*===========================================================================*/
/**  @brief Overrides purchase limits if #VGC_API_PURCHASE_PROBLEM_LIMIT_EXCEEDED problem was present among purchase problems.
This method is synchronous and won't cause the notification callback.

@param[in] obj_handle - handle of the object on which this operation has to be performed.
@param[in] option_id - contains the option_id value for this request.
@param[in] master_pin - contains the master_pin value for this request.

@retval #VGC_API_STATUS_OK if the operation completed successfully, or
@retval #VGC_API_STATUS_OBJECT_NOT_FOUND if an invalid object handle was passed, or
@retval #VGC_API_STATUS_INVALID_REQUEST if one or more parameters are invalid or
@retval #VGC_API_STATUS_FAIL if the operation failed.
*/
VGC_API_STATUS VGC_API_PpvAction_OverridePurchaseLimits     (VGC_API_Handle obj_handle, uint32_t option_id, uint32_t master_pin);


/*===========================================================================*/
/**  @brief Purchases requested option ID. Note that all purchase problems must be resolved before calling this method.
This is asynchronous function that will cause the client notification callback when it is done.

@param[in] obj_handle - handle of the object on which this operation has to be performed.
@param[in] option_id - contains the option_id value for this request.

@retval #VGC_API_STATUS_OK if the operation completed successfully, or
@retval #VGC_API_STATUS_OBJECT_NOT_FOUND if an invalid object handle was passed, or
@retval #VGC_API_STATUS_INVALID_REQUEST if one or more parameters are invalid or
@retval #VGC_API_STATUS_FAIL if the operation failed.
*/
VGC_API_STATUS VGC_API_PpvAction_Purchase                   (VGC_API_Handle obj_handle, uint32_t option_id);


/*===========================================================================*/
/**  @brief Retrieves purchase status after notification callback has been called upon the VGC_API_PpvAction_Purchase.

@param[in] obj_handle - handle of the object on which this operation has to be performed.
@param[out] status - pointer to the variable receiving the status value.  See possible values in \ref VGC_API_PURCHASE_STATUS

@retval #VGC_API_STATUS_OK if the operation completed successfully, or
@retval #VGC_API_STATUS_OBJECT_NOT_FOUND if an invalid object handle was passed, or
@retval #VGC_API_STATUS_INVALID_REQUEST if one or more parameters are invalid or
@retval #VGC_API_STATUS_NOT_READY if the object is not yet ready to return this property, or
@retval #VGC_API_STATUS_FAIL if the operation failed.
*/
VGC_API_STATUS VGC_API_PpvAction_GetPurchaseStatus          (VGC_API_Handle obj_handle, uint32_t *status);


/*===========================================================================*/
/**  @brief Retrieves purchase receipt that can be used later for tracking and cancellation. Receipt max size is specified by #VGC_API_PPV_PURCHASE_RECEIPT_MAX_SIZE

@param[in] obj_handle - handle of the object on which this operation has to be performed.
@param[out] receipt - pointer to the array of "uint8_t" type that receives the receipt value.
@param[in,out] receipt_size - specifies the allocated size for the receipt array on entrance and the actual returned data size upon return.

@retval #VGC_API_STATUS_OK if the operation completed successfully, or
@retval #VGC_API_STATUS_OBJECT_NOT_FOUND if an invalid object handle was passed, or
@retval #VGC_API_STATUS_INVALID_REQUEST if one or more parameters are invalid or
@retval #VGC_API_STATUS_INSUFFICIENT_BUFFER_SIZE if the provided buffer is too small, or
@retval #VGC_API_STATUS_FAIL if the operation failed.
*/
VGC_API_STATUS VGC_API_PpvAction_GetPurchaseReceipt         (VGC_API_Handle obj_handle, OUT_ARRAY uint8_t *receipt, IN_OUT uint32_t *receipt_size);


/*===========================================================================*/
/**  @brief Cancels PPV event purchasing. Note that this is synchronous call.

@param[in] obj_handle - handle of the object on which this operation has to be performed.
@param[in] receipt - pointer to the array of "uint8_t" type with receipt value.
@param[in] receipt_size - contains the size of the receipt array.

@retval #VGC_API_STATUS_OK if the operation completed successfully, or
@retval #VGC_API_STATUS_OBJECT_NOT_FOUND if an invalid object handle was passed, or
@retval #VGC_API_STATUS_INVALID_REQUEST if one or more parameters are invalid or
@retval #VGC_API_STATUS_FAIL if the operation failed.
*/
VGC_API_STATUS VGC_API_PpvAction_CancelPurchase             (VGC_API_Handle obj_handle, IN_ARRAY uint8_t *receipt, uint32_t receipt_size);


/*===========================================================================*/
/**  @brief Checks if specific entitlement option is authorized.

@param[in] obj_handle - handle of the object on which this operation has to be performed.
@param[in] option_id - contains the option_id value for this request.
@param[out] authorized - pointer to the variable receiving the authorized status. Possible values for this variable are either #VGC_YES or #VGC_NO.

@retval #VGC_API_STATUS_OK if the operation completed successfully, or
@retval #VGC_API_STATUS_OBJECT_NOT_FOUND if an invalid object handle was passed, or
@retval #VGC_API_STATUS_INVALID_REQUEST if one or more parameters are invalid or
@retval #VGC_API_STATUS_FAIL if the operation failed.
*/
VGC_API_STATUS VGC_API_PpvAction_IsOptionAuthorized         (VGC_API_Handle obj_handle, uint32_t option_id, uint8_t *authorized);

/*===========================================================================*/
/**  @brief Checks if specific entitlement option is viewed.

@param[in] obj_handle - handle of the object on which this operation has to be performed.
@param[in] option_id - contains the option_id value for this request.
@param[out] is_viewed - pointer to the variable receiving the viewed status. Possible values for this variable are either #VGC_YES or #VGC_NO.

@retval #VGC_API_STATUS_OK if the operation completed successfully, or
@retval #VGC_API_STATUS_OBJECT_NOT_FOUND if an invalid object handle was passed, or
@retval #VGC_API_STATUS_INVALID_REQUEST if one or more parameters are invalid or
@retval #VGC_API_STATUS_FAIL if the operation failed.
*/
VGC_API_STATUS VGC_API_PpvAction_IsOptionViewed         (VGC_API_Handle obj_handle, uint32_t option_id, uint8_t *is_viewed);

/*===========================================================================*/
/**  @brief Checks if PVR recording is allowed for this specific entitlement option.

@param[in] obj_handle - handle of the object on which this operation has to be performed.
@param[in] option_id - contains the option_id value for this request.
@param[out] recording - pointer to the variable receiving the recording status. Possible values for this variable are either #VGC_YES or #VGC_NO.

@retval #VGC_API_STATUS_OK if the operation completed successfully, or
@retval #VGC_API_STATUS_OBJECT_NOT_FOUND if an invalid object handle was passed, or
@retval #VGC_API_STATUS_INVALID_REQUEST if one or more parameters are invalid or
@retval #VGC_API_STATUS_FAIL if the operation failed.
*/
VGC_API_STATUS VGC_API_PpvAction_IsRecordingAllowed         (VGC_API_Handle obj_handle, uint32_t option_id, uint8_t *recording);


/*===========================================================================*/
/**  @brief Checks if analog taping is allowed for this specific entitlement option.

@param[in] obj_handle - handle of the object on which this operation has to be performed.
@param[in] option_id - contains the option_id value for this request.
@param[out] analog_taping - pointer to the variable receiving the analog_taping status. Possible values for this variable are either #VGC_YES or #VGC_NO.

@retval #VGC_API_STATUS_OK if the operation completed successfully, or
@retval #VGC_API_STATUS_OBJECT_NOT_FOUND if an invalid object handle was passed, or
@retval #VGC_API_STATUS_INVALID_REQUEST if one or more parameters are invalid or
@retval #VGC_API_STATUS_FAIL if the operation failed.
*/
VGC_API_STATUS VGC_API_PpvAction_IsAnalogTapingAllowed      (VGC_API_Handle obj_handle, uint32_t option_id, uint8_t *analog_taping);


/*===========================================================================*/
/**  @brief Checks if this specific IPPV entitlement option is purchasable.

@param[in] obj_handle - handle of the object on which this operation has to be performed.
@param[in] option_id - contains the option_id value for this request.
@param[out] purchasable - pointer to the variable receiving the purchasable status. Possible values for this variable are either #VGC_YES or #VGC_NO.

@retval #VGC_API_STATUS_OK if the operation completed successfully, or
@retval #VGC_API_STATUS_OBJECT_NOT_FOUND if an invalid object handle was passed, or
@retval #VGC_API_STATUS_INVALID_REQUEST if one or more parameters are invalid or
@retval #VGC_API_STATUS_FAIL if the operation failed.
*/
VGC_API_STATUS VGC_API_PpvAction_IsPurchasable (VGC_API_Handle obj_handle, uint32_t option_id, uint8_t *purchasable);


/*===========================================================================*/
/**  @brief Retrieves the entitlement type for this specific option.

@param[in] obj_handle - handle of the object on which this operation has to be performed.
@param[in] option_id - contains the option_id value for this request.
@param[out] entitlement_type - pointer to the variable that receives the entitlement type of the option. See possible values in \ref VGC_API_ENTITELEMENT_TYPES.

@retval #VGC_API_STATUS_OK if the operation completed successfully, or
@retval #VGC_API_STATUS_OBJECT_NOT_FOUND if an invalid object handle was passed, or
@retval #VGC_API_STATUS_INVALID_REQUEST if one or more parameters are invalid or
@retval #VGC_API_STATUS_FAIL if the operation failed.
*/
VGC_API_STATUS VGC_API_PpvAction_GetEntitlementType (VGC_API_Handle obj_handle, uint32_t option_id, uint8_t *entitlement_type);


/*===========================================================================*/
/**  @brief Retrieves the rental duration in seconds for the rental entitlement type options only.

@param[in] obj_handle - handle of the object on which this operation has to be performed.
@param[in] option_id - contains the option_id value for this request.
@param[out] duration - pointer to the variable receiving the value of rental duration in seconds.

@retval #VGC_API_STATUS_OK if the operation completed successfully, or
@retval #VGC_API_STATUS_OBJECT_NOT_FOUND if an invalid object handle was passed, or
@retval #VGC_API_STATUS_INVALID_REQUEST if one or more parameters are invalid or
@retval #VGC_API_STATUS_FAIL if the operation failed.
*/
VGC_API_STATUS VGC_API_PpvAction_GetRentDuration (VGC_API_Handle obj_handle, uint32_t option_id, uint32_t *duration);


/*===========================================================================*/
/**  @brief Retrieves the expiration date for this specific option.
If the retrieved value is equal to #VGC_SYSTEMTIME_TIMEDATE_UNAVAILABLE this means that the content expiration date is not available

@param[in] obj_handle - handle of the object on which this operation has to be performed.
@param[in] option_id - contains the option_id value for this request.
@param[out] exp_date - pointer to the variable receiving the option expiration date value.

@retval #VGC_API_STATUS_OK if the operation completed successfully, or
@retval #VGC_API_STATUS_OBJECT_NOT_FOUND if an invalid object handle was passed, or
@retval #VGC_API_STATUS_INVALID_REQUEST if one or more parameters are invalid or
@retval #VGC_API_STATUS_FAIL if the operation failed.
*/
VGC_API_STATUS VGC_API_PpvAction_GetExpirationDate (VGC_API_Handle obj_handle, uint32_t option_id, SYSTEMTIME_TIMEDATE *exp_date);


/*===========================================================================*/
/**  @brief Retrieves the final expiry date for this specific option.
If the retrieved value is equal to #VGC_SYSTEMTIME_TIMEDATE_UNAVAILABLE this means that final expiry date is not available

@param[in] obj_handle - handle of the object on which this operation has to be performed.
@param[in] option_id - contains the option_id value for this request.
@param[out] exp_date - pointer to the variable receiving the option final expiry fate value.

@retval #VGC_API_STATUS_OK if the operation completed successfully, or
@retval #VGC_API_STATUS_OBJECT_NOT_FOUND if an invalid object handle was passed, or
@retval #VGC_API_STATUS_INVALID_REQUEST if one or more parameters are invalid or
@retval #VGC_API_STATUS_FAIL if the operation failed.
*/
VGC_API_STATUS VGC_API_PpvAction_GetFinalExpiryDate (VGC_API_Handle obj_handle, uint32_t option_id, SYSTEMTIME_TIMEDATE *exp_date);


/*===========================================================================*/
/**  @brief Retrieves the maximum extension date for this specific option. This method is used in sophisticated PVR scenarios.
If the retrieved value is equal to #VGC_SYSTEMTIME_TIMEDATE_UNAVAILABLE this means that maximum extension date is not available

@param[in] obj_handle - handle of the object on which this operation has to be performed.
@param[in] option_id - contains the option_id value for this request.
@param[out] exp_date - pointer to the variable receiving the option maximum exptension date value.

@retval #VGC_API_STATUS_OK if the operation completed successfully, or
@retval #VGC_API_STATUS_OBJECT_NOT_FOUND if an invalid object handle was passed, or
@retval #VGC_API_STATUS_INVALID_REQUEST if one or more parameters are invalid or
@retval #VGC_API_STATUS_FAIL if the operation failed.
*/
VGC_API_STATUS VGC_API_PpvAction_GetMaximumExtensionDate (VGC_API_Handle obj_handle, uint32_t option_id, SYSTEMTIME_TIMEDATE *exp_date);


/*===========================================================================*/
/**  @brief Retrieves the CA service ID for this specific option.

@param[in] obj_handle - handle of the object on which this operation has to be performed.
@param[in] option_id - contains the option_id value for this request.
@param[out] ca_service_id - pointer to the variable receiving the ca_service_id value.

@retval #VGC_API_STATUS_OK if the operation completed successfully, or
@retval #VGC_API_STATUS_OBJECT_NOT_FOUND if an invalid object handle was passed, or
@retval #VGC_API_STATUS_INVALID_REQUEST if one or more parameters are invalid or
@retval #VGC_API_STATUS_FAIL if the operation failed.
*/
VGC_API_STATUS VGC_API_PpvAction_GetCaServiceId (VGC_API_Handle obj_handle, uint32_t option_id, uint32_t *ca_service_id);


/*===========================================================================*/
/**  @brief Retrieves the account slot associated with this specific IPPV option.

@param[in] obj_handle - handle of the object on which this operation has to be performed.
@param[in] option_id - contains the option_id value for this request.
@param[out] slot_id - pointer to the variable receiving the slot_id value.

@retval #VGC_API_STATUS_OK if the operation completed successfully, or
@retval #VGC_API_STATUS_OBJECT_NOT_FOUND if an invalid object handle was passed, or
@retval #VGC_API_STATUS_INVALID_REQUEST if one or more parameters are invalid or
@retval #VGC_API_STATUS_FAIL if the operation failed.
*/
VGC_API_STATUS VGC_API_PpvAction_GetAccountSlot (VGC_API_Handle obj_handle, uint32_t option_id, uint16_t *slot_id);


/*===========================================================================*/
/**  @brief Retrieves blackout end type if the option is "time blacked out".
If the retrieved value is equal to #VGC_SYSTEMTIME_TIMEDATE_UNAVAILABLE this means that blackout end time is not available

@param[in] obj_handle - handle of the object on which this operation has to be performed.
@param[in] option_id - contains the option_id value for this request.
@param[out] exp_time - pointer to the variable receiving the option blackout end time value.

@retval #VGC_API_STATUS_OK if the operation completed successfully, or
@retval #VGC_API_STATUS_OBJECT_NOT_FOUND if an invalid object handle was passed, or
@retval #VGC_API_STATUS_INVALID_REQUEST if one or more parameters are invalid or
@retval #VGC_API_STATUS_FAIL if the operation failed.
*/
VGC_API_STATUS VGC_API_PpvAction_GetBlackoutEndTime (VGC_API_Handle obj_handle, uint32_t option_id, SYSTEMTIME_TIMEDATE *exp_time);


/*===========================================================================*/
/**  @brief Retrieves the cost type (viewing or viewing_taping) for this specific IPPV option.

@param[in] obj_handle - handle of the object on which this operation has to be performed.
@param[in] option_id - contains the option_id value for this request.
@param[out] cost_type - pointer to the variable receiving the cost_type value. See possible values in \ref VGC_API_COST_TYPES.

@retval #VGC_API_STATUS_OK if the operation completed successfully, or
@retval #VGC_API_STATUS_OBJECT_NOT_FOUND if an invalid object handle was passed, or
@retval #VGC_API_STATUS_INVALID_REQUEST if one or more parameters are invalid or
@retval #VGC_API_STATUS_FAIL if the operation failed.
*/
VGC_API_STATUS VGC_API_PpvAction_GetCostType (VGC_API_Handle obj_handle, uint32_t option_id, uint8_t *cost_type);


/*===========================================================================*/
/**  @brief Retrieves the currency id for this specific IPPV option.

@param[in] obj_handle - handle of the object on which this operation has to be performed.
@param[in] option_id - contains the option_id value for this request.
@param[out] currency - pointer to the variable receiving the currency value.

@retval #VGC_API_STATUS_OK if the operation completed successfully, or
@retval #VGC_API_STATUS_OBJECT_NOT_FOUND if an invalid object handle was passed, or
@retval #VGC_API_STATUS_INVALID_REQUEST if one or more parameters are invalid or
@retval #VGC_API_STATUS_FAIL if the operation failed.
*/
VGC_API_STATUS VGC_API_PpvAction_GetCurrency (VGC_API_Handle obj_handle, uint32_t option_id, uint16_t *currency);


/*===========================================================================*/
/**  @brief Retrieves the price for this specific option. This cost is in units that are defined on per-project basis.

@param[in] obj_handle - handle of the object on which this operation has to be performed.
@param[in] option_id - contains the option_id value for this request.
@param[out] cost - pointer to the variable receiving the cost value.

@retval #VGC_API_STATUS_OK if the operation completed successfully, or
@retval #VGC_API_STATUS_OBJECT_NOT_FOUND if an invalid object handle was passed, or
@retval #VGC_API_STATUS_INVALID_REQUEST if one or more parameters are invalid or
@retval #VGC_API_STATUS_FAIL if the operation failed.
*/
VGC_API_STATUS VGC_API_PpvAction_GetCost (VGC_API_Handle obj_handle, uint32_t option_id, uint32_t *cost);


/*===========================================================================*/
/**  @brief Retrieves the price in bonus points if available (see available payment methods).

@param[in] obj_handle - handle of the object on which this operation has to be performed.
@param[in] option_id - contains the option_id value for this request.
@param[out] cost - pointer to the variable receiving the cost value.

@retval #VGC_API_STATUS_OK if the operation completed successfully, or
@retval #VGC_API_STATUS_OBJECT_NOT_FOUND if an invalid object handle was passed, or
@retval #VGC_API_STATUS_INVALID_REQUEST if one or more parameters are invalid or
@retval #VGC_API_STATUS_FAIL if the operation failed.
*/
VGC_API_STATUS VGC_API_PpvAction_GetBonusPointsCost (VGC_API_Handle obj_handle, uint32_t option_id, uint32_t *cost);


/*===========================================================================*/
/**  @brief Retrieves the amount of bonus points rewarded to the subscriber 
if the event is purchased using non-bonus points payment type.

@param[in] obj_handle - handle of the object on which this operation has to be performed.
@param[in] option_id - contains the option_id value for this request.
@param[out] reward - pointer to the variable receiving the reward value.

@retval #VGC_API_STATUS_OK if the operation completed successfully, or
@retval #VGC_API_STATUS_OBJECT_NOT_FOUND if an invalid object handle was passed, or
@retval #VGC_API_STATUS_INVALID_REQUEST if one or more parameters are invalid or
@retval #VGC_API_STATUS_FAIL if the operation failed.
*/
VGC_API_STATUS VGC_API_PpvAction_GetBonusPointsReward (VGC_API_Handle obj_handle, uint32_t option_id, uint32_t *reward);


/*===========================================================================*/
/**  @brief Retrieves the available payment methods.

@param[in] obj_handle - handle of the object on which this operation has to be performed.
@param[in] option_id - contains the option_id value for this request.
@param[out] pay_methods - pointer to the array of "uint8_t" type that receives the available payment methods.See possible values in \ref VGC_API_PAYMENT_METHOD.

@retval #VGC_API_STATUS_OK if the operation completed successfully, or
@retval #VGC_API_STATUS_OBJECT_NOT_FOUND if an invalid object handle was passed, or
@retval #VGC_API_STATUS_INVALID_REQUEST if one or more parameters are invalid or
@retval #VGC_API_STATUS_FAIL if the operation failed.
*/
VGC_API_STATUS VGC_API_PpvAction_GetAvailablePaymentMethods (VGC_API_Handle obj_handle, uint32_t option_id, uint8_t *pay_methods);


/*===========================================================================*/
/**  @brief Sets requested payment method for this purchase.

@param[in] obj_handle - handle of the object on which this operation has to be performed.
@param[in] option_id - contains the option_id value for this request.
@param[in] pay_method - pointer to the variable receiving the payment method. Must be one of available payment methods. See possible values in \ref VGC_API_PAYMENT_METHOD.

@retval #VGC_API_STATUS_OK if the operation completed successfully, or
@retval #VGC_API_STATUS_OBJECT_NOT_FOUND if an invalid object handle was passed, or
@retval #VGC_API_STATUS_INVALID_REQUEST if one or more parameters are invalid or
@retval #VGC_API_STATUS_FAIL if the operation failed.
*/
VGC_API_STATUS VGC_API_PpvAction_SetPaymentMethod (VGC_API_Handle obj_handle, uint32_t option_id, uint8_t pay_method);

/**  @brief Retrieves content parental rating.
If the retrieved value is equal to #VGC_API_PARENTAL_RATING_UNAVAILABLE this means that the content parental rating is not signaled within the purchase packet

@param[in] obj_handle - handle of the object on which this operation has to be performed.
@param[out] rating - pointer to the variable receiving the content parental rating value.

@retval #VGC_API_STATUS_OK if the operation completed successfully, or
@retval #VGC_API_STATUS_OBJECT_NOT_FOUND if an invalid object handle was passed, or
@retval #VGC_API_STATUS_FAIL if the operation failed.
*/
VGC_API_STATUS VGC_API_PpvAction_GetContentParentalRating (VGC_API_Handle obj_handle, uint8_t *rating);

/** @}
* End of VGC_API_PpvAction group belonging
*/


/** @}
* End of PPV_MGMNT group belonging
*/


/** @addtogroup CA_SYSTEM_MAINTAINANCE_CLASSES CA SYSTEM MAINTAINANCE CLASSES
*  @{
*/


/** @addtogroup VGC_API_CaDiagnosticInfo CaDiagnosticInfo Class
*@{
*/

/** @addtogroup VGC_API_DIAG_INFO_PROPERTY_ID  Diagnostic Info Properties
*  @{
*/
#define VGC_API_DIAG_INFO_VERSION_PROPERTY_DATA                         1U /*!< @brief VGV version string. */
#define VGC_API_DIAG_INFO_CARD_VERSION_PROPERTY_VALUE                   2U /*!< @brief Viewing card version number. */
#define VGC_API_DIAG_INFO_EXTENDED_VERSION_PROPERTY_DATA                3U /*!< @brief Extended VGV version string. */
#define VGC_API_DIAG_INFO_CA_STB_ID_VALUE                               4U /*!< @brief CA/DRM STB ID value */
#define VGC_API_DIAG_INFO_CA_CHIP_ID_DATA                               5U /*!< @brief Chip ID string. */
#define VGC_API_DIAG_INFO_CWE_ACTIVATION_STATUS_VALUE                   6U /*!< @brief activation status counter. */
#define VGC_API_DIAG_INFO_CWE_EKP_SCHEME_PROPERTY_VALUE                 7U /*!< @brief EKP scheme value. */
#define VGC_API_DIAG_INFO_CWE_EKNP_CARD_VERSION_VALUE                   8U /*!< @brief EKNP version value */
#define VGC_API_DIAG_INFO_CWE_EKNP1_STB_VERSION_VALUE                   9U /*!< @brief EKNP1 version value. */
#define VGC_API_DIAG_INFO_CWE_EKNP2_STB_VERSION_VALUE                   10U/*!< @brief EKNP2 version value. */
#define VGC_API_DIAG_INFO_CWE_STB_MODE_VALUE                            11U/*!< @brief CWE mode value. */
#define VGC_API_DIAG_INFO_CARD_STB_ID_VALUE                             12U/*!< @brief STB ID sent to viewing card. */
#define VGC_API_DIAG_INFO_CWE_DATA                                      13U/*!< @brief CWE diagnostic string. */
#define VGC_API_DIAG_INFO_CC_DATA                                       14U/*!< @brief CC diagnostic string. */
#define VGC_API_DIAG_INFO_CHIP_ID_VALUE                                 15U/*!< @brief CA/DRM Chip ID value */
#define VGC_API_DIAG_INFO_CA_STB_LABEL_DATA                             16U/*!< @brief for retrieving ca stb label */

/** @}
* End of  VGC_API_DIAG_INFO_PROPERTY_ID group belonging
*/
/*===========================================================================*/
/**  @brief Creates an instance of the CaDiagnosticInfo object and returns its handle to the client.
VGC_API allocates and owns the memory for this object. The client must destroy the object
when it is no longer needed.

@param[out] obj_handle - pointer to the object handle to be returned to a client.

@retval #VGC_API_STATUS_OK if the object is created successfully, or
@retval #VGC_API_STATUS_OUT_OF_RESOURCES if there were not enough resources to create the requested object.
*/
VGC_API_STATUS VGC_API_CaDiagnosticInfo_CreateObject (VGC_API_Handle *obj_handle);


/*===========================================================================*/
/**  @brief Destroys the specified instance of the CaDiagnosticInfo object.
VGC_API releases all the resources used by this object.

@param[in] obj_handle - handle of the object to be destroyed.

@retval #VGC_API_STATUS_OK if the object was destroyed or
@retval #VGC_API_STATUS_OBJECT_NOT_FOUND if an invalid object handle was passed.
*/
VGC_API_STATUS VGC_API_CaDiagnosticInfo_DestroyObject (VGC_API_Handle obj_handle);


/*===========================================================================*/
/**  @brief This method retrieves the specific property Data of the CaDiagnosticInfo object.

@param[in] obj_handle - handle of the object on which this operation has to be performed.
@param[in] property_id - contains the ID of the requested property value for this request. See possible values in \ref VGC_API_DIAG_INFO_PROPERTY_ID.
@param[out] data - pointer to the array of "uint8_t" type that receives the data value.
@param[in,out] data_size - specifies the allocated size for the data array on entrance and the actual returned data size upon return.

@retval #VGC_API_STATUS_OK if the operation completed successfully, or 
@retval #VGC_API_STATUS_OBJECT_NOT_FOUND if an invalid object handle was passed, or
@retval #VGC_API_STATUS_INSUFFICIENT_BUFFER_SIZE if the provided buffer is too small, or
@retval #VGC_API_STATUS_INVALID_REQUEST if one or more parameters are invalid or
@retval #VGC_API_STATUS_FAIL if the operation failed.
*/
VGC_API_STATUS VGC_API_CaDiagnosticInfo_GetPropertyData (VGC_API_Handle obj_handle, uint32_t property_id, OUT_ARRAY uint8_t *data, IN_OUT uint32_t *data_size);


/*===========================================================================*/
/**  @brief This method retrieves the specific property Value of the CaDiagnosticInfo object.

@param[in] obj_handle - handle of the object on which this operation has to be performed.
@param[in] property_id - contains the ID of the specific property for this request.See possible values in \ref VGC_API_DIAG_INFO_PROPERTY_ID.
@param[out] property_value - pointer to the variable receiving the property value.

@retval #VGC_API_STATUS_OK if the operation completed successfully, or 
@retval #VGC_API_STATUS_OBJECT_NOT_FOUND if an invalid object handle was passed, or
@retval #VGC_API_STATUS_INVALID_REQUEST if one or more parameters are invalid or
@retval #VGC_API_STATUS_FAIL if the operation failed.
*/
VGC_API_STATUS VGC_API_CaDiagnosticInfo_GetPropertyValue (VGC_API_Handle obj_handle, uint32_t property_id, uint32_t *property_value);

/** @}
* End of VGC_API_CaDiagnosticInfo group belonging
*/






/** @addtogroup VGC_API_ReportBack ReportBack Class
*@{
*/
/** @addtogroup VGC_API_REPORTBACK_FILTER_TYPE  ReportBack Filter Types
*  @{
*/
#define VGC_API_REPORTBACK_SLOT_TYPE     1U       /*!< @brief Monthly card reportback*/
/** @}
* End of  VGC_API_REPORTBACK_FILTER_TYPE group belonging
*/

/** @addtogroup VGC_API_REPORTBACK_SLOT_TYPES  ReportBack Slot Types
These values may be used with \ref VGC_API_REPORTBACK_FILTER_TYPE.
*  @{
*/
#define VGC_API_REPORTBACK_MONTHLY_SLOT     1U       /*!< @brief Monthly card reportback*/
/** @}
* End of  VGC_API_REPORTBACK_SLOT_TYPES group belonging
*/
/** @addtogroup VGC_API_REPORTBACK_CONNECTION_TYPES  ReportBack Connection Types
*  @{
*/
#define VGC_API_REPORTBACK_PSTN         1U /*!< @brief ReportBack over PSTN */
#define VGC_API_REPORTBACK_BROADBAND    2U /*!< @brief ReportBack over BroadBand */
/** @}
* End of  VGC_API_REPORTBACK_CONNECTION_TYPES group belonging
*/
/** @addtogroup VGC_API_REPORTBACK_STATUS  ReportBack Status
*  @{
*/
#define VGC_API_REPORTBACK_SUCCEEDED        1U       /*!< @brief Report back succeeded */
#define VGC_API_REPORTBACK_FAILED           2U       /*!< @brief Report back failed */
#define VGC_API_REPORTBACK_IN_PROGRESS      3U       /*!< @brief Report back in progress */
#define VGC_API_REPORTBACK_UNKNOWN_STATUS   4U       /*!< @brief Report back status is unknown */
#define VGC_API_REPORTBACK_CANCELLED        5U       /*!< @brief Report back cancelled */
/** @}
* End of  VGC_API_REPORTBACK_STATUS group belonging
*/



/*===========================================================================*/
/**  @brief Creates an instance of the ReportBack object and returns its handle to the client.
VGC_API allocates and owns the memory for this object. The client must destroy the object
when it is no longer needed.

@param[out] obj_handle - pointer to the object handle to be returned to a client.

@retval #VGC_API_STATUS_OK if the object is created successfully, or
@retval #VGC_API_STATUS_OUT_OF_RESOURCES if there were not enough resources to create the requested object.
*/
VGC_API_STATUS VGC_API_ReportBack_CreateObject (VGC_API_Handle *obj_handle);


/*===========================================================================*/
/**  @brief Destroys the specified instance of the ReportBack object.
VGC_API releases all the resources used by this object.

@param[in] obj_handle - handle of the object to be destroyed.

@retval #VGC_API_STATUS_OK if the object was destroyed or
@retval #VGC_API_STATUS_OBJECT_NOT_FOUND if an invalid object handle was passed.
*/
VGC_API_STATUS VGC_API_ReportBack_DestroyObject (VGC_API_Handle obj_handle);


/*===========================================================================*/
/**  @brief Sets client specific data for this instance of the ReportBack object.
This data can be retrieved at any time by calling VGC_API_ReportBack_GetCookie function.

@param[in] obj_handle - handle of the object to which the cookie has to be set.
@param[in] cookie - the value that has to be set as the cookie.

@retval #VGC_API_STATUS_OK if the data was successfully set, or
@retval #VGC_API_STATUS_OBJECT_NOT_FOUND if an invalid object handle was passed.
*/
VGC_API_STATUS VGC_API_ReportBack_SetCookie(VGC_API_Handle obj_handle, IN void *cookie);


/*===========================================================================*/
/**  @brief Retrieves client specific data from this instance of the ReportBack object.
Returns client specific data that was previously set by the function VGC_API_ReportBack_SetCookie function.

@param[in] obj_handle - handle of the object to which the cookie has to be set.
@param[out] cookie - pointer to the placeholder for the client data.

@retval #VGC_API_STATUS_OK if the data was successfully received, or
@retval #VGC_API_STATUS_OBJECT_NOT_FOUND if an invalid object handle was passed.
*/
VGC_API_STATUS VGC_API_ReportBack_GetCookie(VGC_API_Handle obj_handle, OUT void **cookie);


/*===========================================================================*/
/**  @brief Sets the client notification function for this instance of the ReportBack object.
Sets the notification function that is called by the VGC API every time the
information in the object is updated.

@param[in] obj_handle - handle of the object to which the notification function has to be set.
@param[in] pNotify - pointer to the VGC_API_ClientNotify function; a NULL pointer removes the notification function.

@retval  #VGC_API_STATUS_OK if the notification function was successfully set, or
@retval #VGC_API_STATUS_OBJECT_NOT_FOUND if an invalid object handle was passed.
*/
VGC_API_STATUS VGC_API_ReportBack_SetClientNotify (VGC_API_Handle obj_handle, IN VGC_API_ClientNotify *pNotify);

/*===========================================================================*/
/**  @brief Configures the filter to be used for ReportBack execution notifications.
This method cannot be used on same object instance as #VGC_API_ReportBack_SetTag and #VGC_API_ReportBack_SetXferData

@param[in] obj_handle - handle of the object to which the notification function has to be set.
@param[in] filter - pointer to the array containing the notifications filter definition.
		Has the following format: [filter_type][filter_value]. 
		Filter type field possible values defined in \ref VGC_API_REPORTBACK_FILTER_TYPE.
		Filter value field possible values are depending on filter type.
@param[in] filter_size - size of the notifications filter.

@retval #VGC_API_STATUS_OK if the notification function was successfully set, or
@retval #VGC_API_STATUS_INVALID_REQUEST if one or more parameters are invalid or
@retval #VGC_API_STATUS_OBJECT_NOT_FOUND if an invalid object handle was passed.
*/
VGC_API_STATUS VGC_API_ReportBack_ConfigureNotifications (VGC_API_Handle obj_handle, IN_ARRAY uint32_t *filter, uint32_t filter_size);

/*===========================================================================*/
/**  @brief Retrieves the expected  the notification filter on the ReportBack execution.

@param[in] obj_handle - handle of the object to which the notification function has to be set.
@param[in] filter - pointer to the array containing the notifications filter definition.
		Has the following format: [filter_type][filter_value]. 
		Filter type field possible values defined in \ref VGC_API_REPORTBACK_FILTER_TYPE.
		Filter value field possible values are depending on filter type.
@param[in] filter_size - size of the notifications filter.
@param[out] attempt_datetime - pointer to the variable receiving the timestamp of the next attempt. If the retrieved value is equal to #VGC_SYSTEMTIME_TIMEDATE_UNAVAILABLE this means that the timestamp information is not available for the selected filter

@retval #VGC_API_STATUS_OK if the notification function was successfully set, or
@retval #VGC_API_STATUS_INVALID_REQUEST if one or more parameters are invalid or
@retval #VGC_API_STATUS_CARD_ERROR if there is a card problem or
@retval #VGC_API_STATUS_OBJECT_NOT_FOUND if an invalid object handle was passed.
*/
VGC_API_STATUS VGC_API_ReportBack_GetNextAttempt (VGC_API_Handle obj_handle, IN_ARRAY uint32_t *filter, uint32_t filter_size, SYSTEMTIME_TIMEDATE *attempt_datetime);


/*===========================================================================*/
/**  @brief This method sets the Tag property of the ReportBack object.
This method cannot be used on same object instance as #VGC_API_ReportBack_ConfigureNotifications

@param[in] obj_handle - handle of the object on which this operation has to be performed.
@param[in] tag - contains the tag value for this request.

@retval #VGC_API_STATUS_OK if the operation completed successfully, or
@retval #VGC_API_STATUS_OBJECT_NOT_FOUND if an invalid object handle was passed, or
@retval #VGC_API_STATUS_INVALID_REQUEST if one or more parameters are invalid or
@retval #VGC_API_STATUS_FAIL if the operation failed.
*/
VGC_API_STATUS VGC_API_ReportBack_SetTag(VGC_API_Handle obj_handle, uint32_t tag);


/*===========================================================================*/
/**  @brief This method sets the preferred connection type for following ReportBack execution/ability validation. This method has no effect if used in conjunction with  #VGC_API_ReportBack_ConfigureNotifications method

@param[in] obj_handle - handle of the object on which this operation has to be performed.
@param[in] connection_type - preferred connection type. See possible values in \ref VGC_API_REPORTBACK_CONNECTION_TYPES 

@retval #VGC_API_STATUS_OK if the operation completed successfully, or
@retval #VGC_API_STATUS_OBJECT_NOT_FOUND if an invalid object handle was passed, or
@retval #VGC_API_STATUS_INVALID_REQUEST if one or more parameters are invalid or
@retval #VGC_API_STATUS_FAIL if the operation failed.
*/
VGC_API_STATUS VGC_API_ReportBack_SetConnectionType (VGC_API_Handle obj_handle, uint32_t connection_type);


/*===========================================================================*/
/**  @brief This method retrieves the ReportbackAllowed status from the ReportBack object.

@param[in] obj_handle - handle of the object on which this operation has to be performed.
@param[out] reportback_allowed - pointer to the variable receiving the reportback_allowed status. Possible values for this variable are either #VGC_YES or #VGC_NO.

@retval #VGC_API_STATUS_OK if the operation completed successfully, or
@retval #VGC_API_STATUS_OBJECT_NOT_FOUND if an invalid object handle was passed, or
@retval #VGC_API_STATUS_INVALID_REQUEST if one or more parameters are invalid or
@retval #VGC_API_STATUS_FAIL if the operation failed.
*/
VGC_API_STATUS VGC_API_ReportBack_IsReportbackAllowed (VGC_API_Handle obj_handle, uint8_t *reportback_allowed);


/*===========================================================================*/
/**  @brief This method retrieves the ConnectionAvailable status from the ReportBack object.

@param[in] obj_handle - handle of the object on which this operation has to be performed.
@param[out] connection_available - pointer to the variable receiving the connection_available status. Possible values for this variable are either #VGC_YES or #VGC_NO.

@retval #VGC_API_STATUS_OK if the operation completed successfully, or
@retval #VGC_API_STATUS_OBJECT_NOT_FOUND if an invalid object handle was passed, or
@retval #VGC_API_STATUS_INVALID_REQUEST if one or more parameters are invalid or
@retval #VGC_API_STATUS_FAIL if the operation failed.
*/
VGC_API_STATUS VGC_API_ReportBack_IsConnectionAvailable (VGC_API_Handle obj_handle, uint8_t *connection_available);


/*===========================================================================*/
/**  @brief This method retrieves the maximum size of data that can be transfered via the ReportBack object.

@param[in] obj_handle - handle of the object on which this operation has to be performed.
@param[out] max_data_size - pointer to the variable receiving the maximum value of transfered data size.

@retval #VGC_API_STATUS_OK if the operation completed successfully, or
@retval #VGC_API_STATUS_OBJECT_NOT_FOUND if an invalid object handle was passed, or
@retval #VGC_API_STATUS_INVALID_REQUEST if one or more parameters are invalid or
@retval #VGC_API_STATUS_FAIL if the operation failed.
*/
VGC_API_STATUS VGC_API_ReportBack_GetMaxXferDataSize (VGC_API_Handle obj_handle, uint32_t *max_data_size);


/*===========================================================================*/
/**  @brief This method sets the XferData property of the ReportBack object.
This method cannot be used on same object instance as #VGC_API_ReportBack_ConfigureNotifications

@param[in] obj_handle - handle of the object on which this operation has to be performed.
@param[in] xfer_data - pointer to the array of "uint8_t" type with xfer_data value.
@param[in] xfer_data_size - contains the size of the xfer_data array.

@retval #VGC_API_STATUS_OK if the operation completed successfully, or
@retval #VGC_API_STATUS_OBJECT_NOT_FOUND if an invalid object handle was passed, or
@retval #VGC_API_STATUS_INVALID_REQUEST if one or more parameters are invalid or
@retval #VGC_API_STATUS_FAIL if the operation failed.
*/
VGC_API_STATUS VGC_API_ReportBack_SetXferData (VGC_API_Handle obj_handle, IN_ARRAY uint8_t *xfer_data, uint32_t xfer_data_size);


/*===========================================================================*/
/**  @brief This method retrieves the ReportbackStatus property of the ReportBack object.

@param[in] obj_handle - handle of the object on which this operation has to be performed.
@param[out] status - pointer to the variable that receives the ReportBack status value. See possible values in \ref VGC_API_REPORTBACK_STATUS for possible values

@retval #VGC_API_STATUS_OK if the operation completed successfully, or
@retval #VGC_API_STATUS_OBJECT_NOT_FOUND if an invalid object handle was passed, or
@retval #VGC_API_STATUS_INVALID_REQUEST if one or more parameters are invalid or
@retval #VGC_API_STATUS_FAIL if the operation failed.
*/
VGC_API_STATUS VGC_API_ReportBack_GetReportbackStatus (VGC_API_Handle obj_handle, uint32_t *status);


/*===========================================================================*/
/**  @brief This method performs the StartReportback action provided by the ReportBack object.

@param[in] obj_handle - handle of the object on which this operation has to be performed.

@retval #VGC_API_STATUS_OK if the operation completed successfully, or
@retval #VGC_API_STATUS_OBJECT_NOT_FOUND if an invalid object handle was passed, or
@retval #VGC_API_STATUS_INVALID_REQUEST if one or more parameters are invalid or
@retval #VGC_API_STATUS_FAIL if the operation failed.
*/
VGC_API_STATUS VGC_API_ReportBack_StartReportback (VGC_API_Handle obj_handle);


/*===========================================================================*/
/**  @brief This method performs the TerminateReportback action provided by the ReportBack object.

@param[in] obj_handle - handle of the object on which this operation has to be performed.

@retval #VGC_API_STATUS_OK if the operation completed successfully, or
@retval #VGC_API_STATUS_OBJECT_NOT_FOUND if an invalid object handle was passed, or
@retval #VGC_API_STATUS_INVALID_REQUEST if one or more parameters are invalid or
@retval #VGC_API_STATUS_FAIL if the operation failed.
*/
VGC_API_STATUS VGC_API_ReportBack_TerminateReportback (VGC_API_Handle obj_handle);

/** @}
* End of VGC_API_ReportBack group belonging
*/





/** @addtogroup VGC_API_BackgroundChaining BackgroundChaining Class
*@{
*/

/** @addtogroup VGC_API_CHAINING_STATUS  Chaining Status
*  @{
*/
#define VGC_API_CHAINING_STATUS_DOWNLOAD                            0U         /*!< @brief Chaining data download is active. */
#define VGC_API_CHAINING_STATUS_DOWNLOAD_COMPLETED                  1U         /*!< @brief Chaining data download is completed. */
#define VGC_API_CHAINING_STATUS_DOWNLOAD_FAILED_CARD_PROBLEM        4U         /*!< @brief Chaining data download failed due to card problem. */
#define VGC_API_CHAINING_STATUS_DOWNLOAD_FAILED_MEMORY_PROBLEM      5U         /*!< @brief Chaining data download failed due to memory problem. */
#define VGC_API_CHAINING_STATUS_DOWNLOAD_FAILED_ABORTED             6U         /*!< @brief Chaining data download aborted */
#define VGC_API_CHAINING_STATUS_IN_PROGRESS                         7U         /*!< @brief Chaining is in progress. */
#define VGC_API_CHAINING_STATUS_INACTIVE                           0xFFU       /*!< @brief Chaining is not active. */
/** @}
* End of  VGC_API_CHAINING_STATUS group belonging
*/

/** @addtogroup VGC_API_CHAINING_EXT_STATUS  Chaining Extended Status
*  @{
*/
#define VGC_API_CHAINING_EXT_STATUS_MEMORY_ALLOCATED				  0x00000001	/*!< @brief Chaining memory allocated. */
#define VGC_API_CHAINING_EXT_STATUS_OLD_CARD_DATA_ACQUIRED			  0x00000002	/*!< @brief Old card data acquired. */
#define VGC_API_CHAINING_EXT_STATUS_DATA_ACQUISITION_FAILURE		  0x00000004	/*!< @brief Data acquisition failure. */
#define VGC_API_CHAINING_EXT_STATUS_DESTINATION_CARD_RECOGNIZED	      0x00000008	/*!< @brief Destination card recognized. */
#define VGC_API_CHAINING_EXT_STATUS_WRONG_DESTINATION_CARD			  0x00000010	/*!< @brief Wrong destination card. */
#define VGC_API_CHAINING_EXT_STATUS_NOT_A_NEW_CARD					  0x00000020	/*!< @brief Not a new card - card cannot receive chaining data. */
/** @}
* End of  VGC_API_CHAINING_EXT_STATUS group belonging
*/




/*===========================================================================*/
/**  @brief Creates an instance of the BackgroundChaining object and returns its handle to the client.
VGC_API allocates and owns the memory for this object. The client must destroy the object
when it is no longer needed.

@param[out] obj_handle - pointer to the object handle to be returned to a client.

@retval #VGC_API_STATUS_OK if the object is created successfully, or
@retval #VGC_API_STATUS_OUT_OF_RESOURCES if there were not enough resources to create the requested object.
*/
VGC_API_STATUS VGC_API_BackgroundChaining_CreateObject (VGC_API_Handle *obj_handle);


/*===========================================================================*/
/**  @brief Destroys the specified instance of the BackgroundChaining object.
VGC_API releases all the resources used by this object.

@param[in] obj_handle - handle of the object to be destroyed.

@retval #VGC_API_STATUS_OK if the object was destroyed or
@retval #VGC_API_STATUS_OBJECT_NOT_FOUND if an invalid object handle was passed.
*/
VGC_API_STATUS VGC_API_BackgroundChaining_DestroyObject (VGC_API_Handle obj_handle);


/*===========================================================================*/
/**  @brief Sets client specific data for this instance of the BackgroundChaining object.
This data can be retrieved at any time by calling VGC_API_BackgroundChaining_GetCookie function.

@param[in] obj_handle - handle of the object to which the cookie has to be set.
@param[in] cookie - the value that has to be set as the cookie.

@retval #VGC_API_STATUS_OK if the data was successfully set, or
@retval #VGC_API_STATUS_OBJECT_NOT_FOUND if an invalid object handle was passed.
*/
VGC_API_STATUS VGC_API_BackgroundChaining_SetCookie(VGC_API_Handle obj_handle, IN void *cookie);


/*===========================================================================*/
/**  @brief Retrieves client specific data from this instance of the BackgroundChaining object.
Returns client specific data that was previously set by the function VGC_API_BackgroundChaining_SetCookie function.

@param[in] obj_handle - handle of the object to which the cookie has to be set.
@param[out] cookie - pointer to the placeholder for the client data.

@retval #VGC_API_STATUS_OK if the data was successfully received, or
@retval #VGC_API_STATUS_OBJECT_NOT_FOUND if an invalid object handle was passed.
*/
VGC_API_STATUS VGC_API_BackgroundChaining_GetCookie(VGC_API_Handle obj_handle, OUT void **cookie);


/*===========================================================================*/
/**  @brief Sets the client notification function for this instance of the BackgroundChaining object.
Sets the notification function that is called by the VGC API every time the
information in the object is updated.

@param[in] obj_handle - handle of the object to which the notification function has to be set.
@param[in] pNotify - pointer to the VGC_API_ClientNotify function; a NULL pointer removes the notification function.

@retval  #VGC_API_STATUS_OK if the notification function was successfully set, or
@retval #VGC_API_STATUS_OBJECT_NOT_FOUND if an invalid object handle was passed.
*/
VGC_API_STATUS VGC_API_BackgroundChaining_SetClientNotify (VGC_API_Handle obj_handle, IN VGC_API_ClientNotify *pNotify);


/*===========================================================================*/
/**  @brief Retrieves the chaining status

@param[in] obj_handle - handle of the object on which this operation has to be performed.
@param[out] status - pointer to the variable receiving the chaining status value. See possible values in \ref VGC_API_CHAINING_STATUS.
@param[out] ext_status - pointer to the variable receiving the extended chaining status value. See possible values in \ref VGC_API_CHAINING_EXT_STATUS

@retval #VGC_API_STATUS_OK if the operation completed successfully, or
@retval #VGC_API_STATUS_OBJECT_NOT_FOUND if an invalid object handle was passed, or
@retval #VGC_API_STATUS_INVALID_REQUEST if one or more parameters are invalid or
@retval #VGC_API_STATUS_FAIL if the operation failed.
*/
VGC_API_STATUS VGC_API_BackgroundChaining_GetChainingState (VGC_API_Handle obj_handle, uint32_t *status, uint32_t *ext_status);


/*===========================================================================*/
/**  @brief This method retrieves the DestinationCardId property of the BackgroundChaining object.

@param[in] obj_handle - handle of the object on which this operation has to be performed.
@param[out] card_id - pointer to the variable receiving the card_id value.
@param[out] check_digit - pointer to the variable receiving the destination card check digit value.

@retval #VGC_API_STATUS_OK if the operation completed successfully, or
@retval #VGC_API_STATUS_OBJECT_NOT_FOUND if an invalid object handle was passed, or
@retval #VGC_API_STATUS_INVALID_REQUEST if one or more parameters are invalid or
@retval #VGC_API_STATUS_FAIL if the operation failed.
*/
VGC_API_STATUS VGC_API_BackgroundChaining_GetDestinationCardId (VGC_API_Handle obj_handle, uint32_t *card_id, uint8_t *check_digit);

/** @}
* End of VGC_API_BackgroundChaining group belonging
*/
/** @}
* End of CA_SYSTEM_MAINTAINANCE_CLASSES group belonging
*/

#include "vgc_out.h"
#ifdef __cplusplus
}
#endif
#endif /* VGC_API_H_ */


