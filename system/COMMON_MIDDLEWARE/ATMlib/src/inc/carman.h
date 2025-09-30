/*****************************************************************************\
Copyright (c) NDS Limited 2005

P R O P R I E T A R Y & C O N F I D E N T I A L

The copyright of this code and related documentation together with
any other associated intellectual property rights are vested in
NDS Limited and may not be used except in accordance with the terms
of the licence that you have entered into with NDS Limited.
Use of this material without an express licence from NDS Limited
shall be an infringement of copyright and any other intellectual
property rights that may be incorporated with this material.
*/
/*****************************************************************************\
 \Purpose: 
\*****************************************************************************/

#ifndef _CARMAN_H_
#define _CARMAN_H_

/*****************************************************************************\
  Include files
\*****************************************************************************/

#include "stdint.h"
#include "system_common.h"
#include "systemtime.h"
#include "atm_common.h"
#include "atmlib_common.h"

/*****************************************************************************\
  Definitions
\*****************************************************************************/

/*****************************************************************************/
/** @brief The descriptor handle. */
typedef uint32_t CARMAN_DESCRIPTOR_HANDLE;

/** @brief The client handle */
typedef uint32_t CARMAN_CLIENT_HANDLE; 

/** @brief The resource handle. */
typedef uint32_t CARMAN_RESOURCE_HANDLE;

typedef int32_t CARMAN_MODULE_TYPE;

/** @brief Invalid value for collection manager handles */
#define CARMAN_HANDLE_INVALID		((uint32_t)0xFFFFFFFF)

/** @brief Component ID */
enum CARMAN_IF_INT_ID{
	E_CARMAN_IF_INT_ID_MAIN  = E_ATMLIB_IF_INT_ID_LAST + 1,
	E_CARMAN_IF_INT_ID_LAST

};

#define CARMAN_STATUS_OK				SYSTEM_MAKE_COMPONENT_STATUS(ATM_COMP_ID, E_CARMAN_IF_INT_ID_MAIN, SEVERITY_NONE, 0) 
										/*!< @brief Success status for CARMAN_API */
#define CARMAN_STATUS_ASYNC				SYSTEM_MAKE_COMPONENT_STATUS(ATM_COMP_ID, E_CARMAN_IF_INT_ID_MAIN, SEVERITY_NONE, 1)
#define CARMAN_STATUS_ERROR				SYSTEM_MAKE_COMPONENT_STATUS(ATM_COMP_ID, E_CARMAN_IF_INT_ID_MAIN, SEVERITY_SEVERE, 2)
										/*!< @brief General error status for CARMAN_API */
#define CARMAN_STATUS_INVALID_PARAMS	SYSTEM_MAKE_COMPONENT_STATUS(ATM_COMP_ID, E_CARMAN_IF_INT_ID_MAIN, SEVERITY_SEVERE, 3)
										/*!< @brief Invalid parameters are supplied to the CARMAN_API */
#define CARMAN_STATUS_END_OF_LIST		SYSTEM_MAKE_COMPONENT_STATUS(ATM_COMP_ID, E_CARMAN_IF_INT_ID_MAIN, SEVERITY_SEVERE, 4)
										/*!< @brief End of list reached - no more entries */
#define CARMAN_STATUS_OUT_OF_RESOURCES	    SYSTEM_MAKE_COMPONENT_STATUS(ATM_COMP_ID, E_CARMAN_IF_INT_ID_MAIN, SEVERITY_SEVERE, 5)
										    /*!< @brief Carman module is out of resources */
#define CARMAN_STATUS_VERSION_NOT_SUPPORTED SYSTEM_MAKE_COMPONENT_STATUS(ATM_COMP_ID, E_CARMAN_IF_INT_ID_MAIN, SEVERITY_SEVERE, 6)
										    /*!< @brief Carman module does not support this version */
#define CARMAN_STATUS_FEATURE_NOT_SUPPORTED SYSTEM_MAKE_COMPONENT_STATUS(ATM_COMP_ID, E_CARMAN_IF_INT_ID_MAIN, SEVERITY_SEVERE, 7)
										    /*!< @brief Carman module does not support this feature */
#define CARMAN_STATUS_WRONG_CALLING_ORDER	SYSTEM_MAKE_COMPONENT_STATUS(ATM_COMP_ID, E_CARMAN_IF_INT_ID_MAIN, SEVERITY_SEVERE, 8)
										    /*!< @brief Wrong order of function calling (parse before move) */

#define CARMAN_STATUS_NOT_FOUND         	SYSTEM_MAKE_COMPONENT_STATUS(ATM_COMP_ID, E_CARMAN_IF_INT_ID_MAIN, SEVERITY_SEVERE, 9)
										    /*!< @brief value not found in the list */

#define CARMAN_MODULE_TYPE_CAMPAIGN         0U /*Module type CMP Index*/
#define CARMAN_MODULE_TYPE_ADT              1U /*Module type ADT Index*/
#define CARMAN_MODULE_TYPE_PROMO            2U /*Module type PROMO Index*/
#define CARMAN_MODULE_TYPE_CAMPAIGN_EXT_N   3U /*N CMP module type Index*/
/*In case of SCD, will get TPT as a separate module. Then merge with ADT 
* and process the ADT & TPT module together.So introduce below TPT module type
* for internal purpose to handle the version and request the TPT module info*/
#define CARMAN_MODULE_TYPE_TPT              4U /*Module type TPT Index*/
#define DEFAULT_MAX_CMP_MODULES_SUPPORTED   8U /*Default total number of CMP modules supported*/
#define DEFAULT_NUMBER_OF_MODULES           2U /*Default total number of other modules supported*/
#define CARMAN_MODULE_TYPE_INVALID         (-1) /*Module type Invalid*/
#define CARMAN_MODULE_TYPE_LAST             25U

/*****************************************************************************/
/** @brief Collection Manager structure
    (see document:DYN-DSN-043 Ad Campaign Management and Delivery.doc)
*/
typedef struct 
{
	uint8_t m_nVersion;                             /*!< @brief Collection version */
	uint8_t m_nApplicationId;                       /*!< @brief Application identifier */
	uint32_t m_nCollectionID;                       /*!< @brief Collection identifier */
	uint8_t m_nExtensionClassId;                    /*!< @brief Extension identifier, equal to zero if there is not extension */
	SYSTEMTIME_TIMEDATE m_nStartDate;               /*!< @brief Start date/time for the collection validity */
	SYSTEMTIME_TIMEDATE m_nEndDate;                 /*!< @brief End date/time for the collection validity */
    uint8_t* m_pExtensionClass;                     /*!< @brief Pointer to Extension Class (if(extensionClassId == 0) -> m_pExtensionClass = NULL */
}CARMAN_COLLECTION;

/** @brief Content Instance structure
    (see document:DYN-DSN-043 Ad Campaign Management and Delivery)
*/
typedef struct
{
	uint32_t m_nUPID;                       /*!< @brief Unique program identifier*/
	uint16_t m_nContentDescriptorLength;    /*!< @brief Length of the following descriptors list*/
	uint8_t* m_pContentDescriptors;         /*!< @brief Pointer to the list of content descriptors**/
}CARMAN_INSTANCE;


/*number of resources is equivalent to number of collection types 
  because carman can process only one type at a time*/
#define CARMAN_MAX_NUM_RESOURCES            25U /*Maximum modules supported, if we increase modules greater than 25 then this value needs to be increased*/
#define DEFAULT_MAX_NUM_CLIENTS             10U

#ifdef __cplusplus
extern          "C" {
#endif

/*===========================================================================*/
/**  @brief Listener callback. Called when the new data module is 
  *			completely received
  *
  *  @param[in] cs_handle		The handle to the Collection Set. 
  *  @note It is client's responsibility to free the handle, when is not 
  *			required more by CARMAN_FreeCollectionsSet API call.
  *
  *  @return void 
  *  
  *  @see CARMAN_Register
*/
typedef void (*CARMAN_LISTENER_CALLBACK)(CARMAN_DESCRIPTOR_HANDLE cs_handle);
/*===========================================================================*/

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/
/**  @brief Run level request for carman 
  *
  *  @param[in] run_level_request 		run level request
  *  @param[in] AtmCompletionCallback	 Callback function to be called when run level completed
  *  @param[in] comp_handle			Handle of this component
  *  
  *  @return #STATUS_OK if completed successfully, 
  *  @see	CARMAN_Unregister
*/
SYSTEM_STATUS CARMAN_RunLevelRequest(ATM_RUN_LEVEL_REQUEST_STATE run_level_request, 
									 uint8_t comp_handle);
/*===========================================================================*/

/*===========================================================================*/
/**  @brief End of termination - release resources
  *
  *  @return #STATUS_OK if completed successfully, 
  *  @see
*/
SYSTEM_STATUS CARMAN_CompleteTermination(void);
/*===========================================================================*/

/*===========================================================================*/
/**  @brief Registers a client to acquire a collection of specified type
  *
  *  @param[in] module_type 		Type of the collection to acquire
  *  @param[in] listener_cb			Callback function is called, when the 
									new collections set is acquired
  *  @param[out] client_handle			Handle of the client
  *  
  *  @return #STATUS_OK if completed successfully, 
  *  @see	CARMAN_Unregister
*/
SYSTEM_STATUS CARMAN_Register(CARMAN_MODULE_TYPE module_type , 
							  CARMAN_LISTENER_CALLBACK listener_cb,
							  CARMAN_CLIENT_HANDLE* client_handle);

/*===========================================================================*/

/*===========================================================================*/
/**  @brief Unregisters the specified client. 
  *
  *  @param[in] client_handle		Client's handle
  *  
  *  @return #STATUS_OK if completed successfully, 
  *  @see	CARMAN_Register
*/
SYSTEM_STATUS CARMAN_Unregister(CARMAN_CLIENT_HANDLE client_handle);
/*===========================================================================*/

/*===========================================================================*/
/**  @brief 
  *
  *  @param[out] client_handle			Handle of the client
  *  
  *  @return #STATUS_OK if completed successfully, 
*/
SYSTEM_STATUS CARMAN_RequestCurrentModule(CARMAN_CLIENT_HANDLE client_handle);
/*===========================================================================*/

/*===========================================================================*/
/**  @brief Clones the current Collections set.
  *  @note Use this function if you want to save an Instance and parse it 
  *		(by calling CARMAN_ParseInstanceDescriptor()) out of the Collection-Set loop 
  *
  *  @param[in] cs_handle		     The handle to the Collection
  *  @param[out] cs_handle_cloned    The handle to the cloned Collection
  *                                 
  *  @retval #STATUS_OK if completed successfully, or another status value if an error occurred.
  *         
*/
SYSTEM_STATUS CARMAN_CloneCollectionSet(CARMAN_DESCRIPTOR_HANDLE cs_handle,
										CARMAN_DESCRIPTOR_HANDLE* cs_handle_cloned);
/*===========================================================================*/

/*===========================================================================*/
/**  @brief Restart the current Collections set.
  *  @note Use this function if you want to start over the Collection-Set loop 
  *
  *  @param[in] cs_handle		     The handle to the Collection
  *                                 
  *  @retval #STATUS_OK if completed successfully, or another status value if an error occurred.
  *         
*/
SYSTEM_STATUS CARMAN_RestartCollectionSet(CARMAN_DESCRIPTOR_HANDLE cs_handle);
/*===========================================================================*/

/*===========================================================================*/
/**  @brief Frees the specifed collections set handle 
  *  @note Frees the collections set handle received from Callback or from 
  *        CARMAN_CloneCollectionSet functions. The further use of the handle 
  *        is forbidden from this point.
  *
  *  @param[in] collset_handle		Collections set handle to free.
  *
  *  @return #STATUS_OK if completed successfully, 
  *  @see	CARMAN_LISTENER_CALLBACK, CARMAN_CloneCollectionSet
*/
SYSTEM_STATUS CARMAN_FreeCollectionsSet(CARMAN_DESCRIPTOR_HANDLE collset_handle);
/*===========================================================================*/

/*===========================================================================*/
/**  @brief Moves to the next Collection within the Collection Set
  *
  *  @param[in] collset_handle		The handle to the Collection Set
  *
  *  @retval #STATUS_OK if completed successfully,
  *          #CARMAN_STATUS_END_OF_LIST if reached last Collection in Collection Set
*/
SYSTEM_STATUS CARMAN_MoveToNextCollectionDescriptor(CARMAN_DESCRIPTOR_HANDLE collset_handle);
/*===========================================================================*/

/*===========================================================================*/
/**  @brief Parses the current Collection, and populates the Collection structure
  *
  *  @param[in] collset_handle		The handle to the Collection Set
  *  @param[out] pCollection    	The Collection structure
  *
  *  @retval #STATUS_OK if completed successfully, or another status value if an error occurred.
  *
*/
SYSTEM_STATUS CARMAN_ParseCollectionDescriptor(CARMAN_DESCRIPTOR_HANDLE collset_handle,
                                                CARMAN_COLLECTION* pCollection);
/*===========================================================================*/

/*===========================================================================*/
/**  @brief Moves to the next Instance within the Collection Set (Collection & Instance-Set)
  *  @note Call this function only after calling CARMAN_ParseCollectionDescriptor(), otherwise an error will return
  *
  *  @param[in] collset_handle		The handle to the Collection Set
  *
  *  @retval #STATUS_OK if completed successfully, or another status value if an error occurred.
  *          #CARMAN_STATUS_END_OF_LIST if reached last Collection in Collection Set
*/
SYSTEM_STATUS CARMAN_MoveToNextInstanceDescriptor(CARMAN_DESCRIPTOR_HANDLE collset_handle);
/*===========================================================================*/

/*===========================================================================*/
/**  @brief Parses the current Instance, and populates the Instance structure

  *  @param[in] collset_handle		The handle to the Collection
  *  @param[out] pInstance    	The Collection structure
  *
  *  @retval #STATUS_OK if completed successfully, or another status value if an error occurred.
  *
*/
SYSTEM_STATUS CARMAN_ParseInstanceDescriptor(CARMAN_DESCRIPTOR_HANDLE collset_handle,
											 CARMAN_INSTANCE* pInstance);
/*===========================================================================*/

#ifdef __cplusplus
}
#endif

#endif /*_CARMAN_H_*/


