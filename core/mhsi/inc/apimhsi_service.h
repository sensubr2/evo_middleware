/*******************************************************************************
*  Copyright (c) NDS Limited 2009-2011
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this code and related documentation together with
*  any other associated intellectual property rights are vested in
*  NDS Limited and may not be used except in accordance with the terms
*  of the license that you have entered into with NDS Limited.
*  Use of this material without an express license from NDS Limited
*  shall be an infringement of copyright and any other intellectual
*  property rights that may be incorporated with this material.
********************************************************************************
*
*  Project Name         : MHSI
*  Task/Module Name     : Application Programming Interface (API)
*  File Name            : apimhsi_service.h
*  Author               : Pooja S
*  Originated           : 19/04/10
*
*  Description          : API header file for MHSI component. It exposes
*                         all the data structures and API functions related to
*                         service information of MHSI
*
*******************************************************************************/
#ifndef __INC_API_MHSI_SERVICE__
#define __INC_API_MHSI_SERVICE__

#include "apimhsi.h"

/*! @file apimhsi_service.h
 *  @brief  API header file for MHSI component.
 *
 *  It exposes all the data structures and API functions related to
 *  service information of MHSI.
 */

#ifdef __cplusplus
extern "C" {
#endif

/*============================================================================*/
/*  General Typedefs and Enums                                                */
/*============================================================================*/

/*!
 *  @brief  Service Property Definition
 *
 *  @ingroup mhsi_api_service_flags
 *  @{
 */
typedef uint32_t MHSI_API_SERVICE_FLAGS;

/*! @brief  Service property value saying that the service is a hidden service */
#define MHSI_API_SERVICE_FLAGS_HIDDEN_SERVICE           (0x00000001U)

/*! @brief  Service property value saying that service is HD service
     This flag has been deprecated */
#define MHSI_API_SERVICE_FLAGS_HD_SERVICE               (0x00000002U)

/*! @brief  Service property value saying that service is 3D service
     This flag has been deprecated */
#define MHSI_API_SERVICE_FLAGS_3D_SERVICE               (0x00000004U)

/*! @brief  Service property value saying that service is Adult service */
#define MHSI_API_SERVICE_FLAGS_ADULT_SERVICE            (0x00000008U)

/*! @brief  Service property value saying that the service has store */
#define MHSI_API_SERVICE_FLAGS_HAS_STORE                (0x00000010U)

/*! @brief  Service property value saying that the service has related */
#define MHSI_API_SERVICE_FLAGS_HAS_RELATED              (0x00000020U)

/*! @brief  Service property value saying that the service has Catch-Up */
#define MHSI_API_SERVICE_FLAGS_HAS_CATCHUP              (0x00000040U)

/*! @brief  Service property value saying that the service has Click-through Available flag */
#define MHSI_API_SERVICE_FLAGS_CLICK_THROUGH_AVAILABLE  (0x00000080U)

/*! @brief  Service property value saying that the service has Restart Available flag */
#define MHSI_API_SERVICE_FLAGS_RESTART_AVAILABLE        (0x00000100U)

/*! @brief  Service property value saying that the service has cDVR Recordable Flag*/
#define MHSI_API_SERVICE_FLAGS_CDVR_RECORDABLE          (0x00000200U)

/*! @brief  Service property value saying that the service has OPPV Flag*/
#define MHSI_API_SERVICE_FLAGS_OPPV                     (0x00000400U)

/*!
 *  @} @skip mhsi_api_service_flags
 */



/*============================================================================*/
/*  General Structures                                                        */
/*============================================================================*/

/*!
 *  @brief  Service Reference structure.
 */
typedef struct ATTR_ALIGN MHSI_API_SERVICE_REF_TAG
{
    uint16_t service_id;    /*!< Unique identification for a service */
    uint16_t ts_id;         /*!< Transport Stream ID */
    uint16_t network_id;    /*!< Original Network ID */
} MHSI_API_SERVICE_REF;

/*!
 *  @brief  Service Reference type.
 */
typedef enum MHSI_API_SERVICE_REF_TYPE_TAG
{
    MHSI_API_SERVICE_REF_TRIPLET, /*!< Service reference is a triplet of integer keys */
    MHSI_API_SERVICE_REF_KEY      /*!< Service reference is a single integer key */
} MHSI_API_SERVICE_REF_TYPE;

/*!
 *  @brief  Extended Service Reference structure.
 */
typedef struct MHSI_API_SERVICE_REF_EX_TAG
{
    MHSI_API_SERVICE_REF_TYPE type;       /*!< Indicator of what reference type we are using */
    union
    {
        MHSI_API_SERVICE_REF triplet; /*!< #MHSI_API_SERVICE_REF_TRIPLET service reference */
        uint32_t             key;     /*!< #MHSI_API_SERVICE_REF_KEY service reference */
    } ref;
} MHSI_API_SERVICE_REF_EX;

/*!
 *  @brief Service flags filter.
 */
typedef struct MHSI_API_IN_PARAM_SERVICE_FLAGS_TAG
{
    MHSI_API_SERVICE_FLAGS mask;
        /*!< Filter mask */
    MHSI_API_SERVICE_FLAGS value;
        /*!< Filter value */
}MHSI_API_IN_PARAM_SERVICE_FLAGS;

/*============================================================================*/
/*  Service Lineup Definitions and Types                                      */
/*============================================================================*/

/*!
 *  @addtogroup mhsi_service_lineup_functionality
 *
 *  @{
 */

/*!
 *  @brief  Action for a particular transaction.
 */
typedef enum MHSI_API_SERVICE_LINE_UP_ACTION_TAG
{
    MHSI_API_SERVICE_LINE_UP_ACTION_UNDEF,
        /*!< Enumeration Start Field to validate input */
    MHSI_API_SERVICE_LINE_UP_ACTION_BEGIN,
        /*!< Action specifying Begin adding Services into Service List  */
    MHSI_API_SERVICE_LINE_UP_ACTION_END,
        /*!< Action specifying End adding Services into Service List  */
    MHSI_API_SERVICE_LINE_UP_ACTION_LASTVALUE
        /*!< Enumeration End Field to validate input */
}MHSI_API_SERVICE_LINE_UP_ACTION;


/*!
 *  @brief  Enum to specify type of param in param bag.
 */
typedef enum MHSI_API_SERVICE_PARAM_TYPE_TAG
{
    MHSI_API_SERVICE_PARAM_TYPE_UNDEF,
    /*!< Enumeration Start Field to validate input */
    MHSI_API_SERVICE_PARAM_TYPE_FLAGS,
    /*!< Enumeration Service Flags */
    MHSI_API_SERVICE_PARAM_TYPE_LASTVALUE
    /*!< Enumeration End Field to validate input */
}MHSI_API_SERVICE_PARAM_TYPE;

/*!
 *  @brief  Additional Service Properties param bag structure.
 */
typedef struct MHSI_API_SERVICE_PROPERTIES_PARAM_BAG_TAG
{
    MHSI_API_SERVICE_PARAM_TYPE type;
                    /*!< Type of service property*/
    union
    {
        MHSI_API_IN_PARAM_SERVICE_FLAGS service_flags;
                    /*!< Flags mask to mask bits in service flags*/
    }service_param; /*!< Service properties */

}MHSI_API_SERVICE_PROPERTIES_PARAM_BAG;

/*!
 *  @brief  Additional Service Properties structure.
 */
typedef struct MHSI_API_SERVICE_PROPERTIES_ADDITIONAL_PROPS_TAG
{
    uint32_t num_params;
            /*!< Number of parameters in property param bag */
    MHSI_API_SERVICE_PROPERTIES_PARAM_BAG *params;
            /*!< list of properties in property param bag */
}MHSI_API_SERVICE_PROPERTIES_ADDITIONAL_PROPS;


/*!
 *  @brief  Service Properties structure.
 */
typedef struct MHSI_API_SERVICE_PROPERTIES_TAG
{
    MHSI_API_SERVICE_REF         service_reference;
                        /*!< Service Triplets uniquely identifying a service */

    MHSI_API_SERVICE_FLAGS       service_flag;
                        /*!< service property specifying bitmask to set service
                         *   specific properties like Hidden, has_store, etc.
                         *   Please refer Search API's on how to filter on
                         *   specific service properties.This member is now depricated.
                         */

    uint16_t    lcn;    /*!< Logical Channel Number */

    uint8_t     service_genre;
                        /*!< Genre of the particular service, refer the search
                         *   mechanism API to filter specific service genre.
                         */

    MHSI_API_SERVICE_PROPERTIES_ADDITIONAL_PROPS props;
                        /*!< Additional service properties */

}MHSI_API_SERVICE_PROPERTIES;

/*!
 *  @brief  Extended Service Properties structure.
 */
typedef struct MHSI_API_SERVICE_PROPERTIES_EX_TAG
{
    MHSI_API_SERVICE_REF_EX      service_reference;
                        /*!< Service Triplets uniquely identifying a service */

    MHSI_API_SERVICE_FLAGS       service_flag;
                        /*!< service property specifying bitmask to set service
                         *   specific properties like Hidden, has_store, etc.
                         *   Please refer Search API's on how to filter on
                         *   specific service properties.This member is now depricated.
                         */

    uint16_t    lcn;    /*!< Logical Channel Number */

    uint8_t     service_genre;
                        /*!< Genre of the particular service, refer the search
                         *   mechanism API to filter specific service genre.
                         */

    MHSI_API_SERVICE_PROPERTIES_ADDITIONAL_PROPS props;
                        /*!< Additional service properties */

}MHSI_API_SERVICE_PROPERTIES_EX;

/*!
 *  @brief  Service line up change types using in MHSI_API_ServiceLineUpChange().
 */
typedef enum MHSI_API_SERVICE_LINE_UP_CHANGE_TYPE_TAG
{
    MHSI_API_SERVICE_LINE_UP_CHANGE_ADD_SERVICES,
                        /*!< Add to service line up.
                             Extended version of MHSI_API_AddToServiceLineUp() */
    MHSI_API_SERVICE_LINE_UP_CHANGE_UPDATE_SERVICES,
                        /*!< Update service line up.
                             Extended version of MHSI_API_UpdateServiceLineUp() */
    MHSI_API_SERVICE_LINE_UP_CHANGE_DELETE_SERVICES
                        /*!< Delete from service line up.
                             Extended version of MHSI_API_DeleteFromServiceLineUp() */
} MHSI_API_SERVICE_LINE_UP_CHANGE_TYPE;

/*!
 *  @}  @skip mhsi_service_lineup_functionality
 */


/*!
 *  @addtogroup mhsi_service_lineup_functionality
 *
 *  @{
 */

/******************************************************************************
 *  Function Name : MHSI_API_ServiceLineUpTransaction
 *****************************************************************************/
 /*!
 *  @brief              This interface will be used to perform begin & end
 *                      transaction before adding services into service
 *                      list.
 *
 *  @param[in]          action - specifies a particular action like BEGIN, END.
 *
 *  @return             Returns the status of the request as MHSI_API_STATUS.
 *                          possible values are
 *                          MHSI_API_STATUS_OK - Request executed successfully.
 *                          MHSI_API_STATUS_NOT_OK - Unknown error occurred.
 *
 *  @pre                MHSI was initialized and ready.
 *
 *  @post               MHSI interface start the MHSI activity.
 *
 *****************************************************************************/
MHSI_API_STATUS MHSI_API_ServiceLineUpTransaction(
                            MHSI_API_SERVICE_LINE_UP_ACTION action);

/******************************************************************************
 *  Function Name : MHSI_API_ServiceLineUpChange
 *****************************************************************************/

/*!
 *  @brief              This interface is an extended version of the combined
 *                       - MHSI_API_AddToServiceLineUp
 *                       - MHSI_API_UpdateServiceLineUp
 *                       - MHSI_API_DeleteFromServiceLineUp
 *                      However it allows the use of the extended reference
 *                      type #MHSI_API_SERVICE_REF_EX.
 *
 *  @param[in]          change_type - The type of service line up change.
 *
 *  @param[in]          p_service_properties - various properties of services.
 *
 *  @param[in]          num_of_services - 'n' number of services that will
 *                      be added. The API can be called in a loop with fixed
 *                      'n' services and finalize with END transaction to notify
 *                      that addition is complete.
 *
 *  @retval             #MHSI_API_STATUS_OK       Request executed successfully.
 *  @retval             #MHSI_API_STATUS_NOT_OK   Unknown error occurred.
 *
 *  @pre                MHSI was initialized and ready.
 *                      MHSI_API_ServiceLineUpTransaction BEGIN shall be called
 *                      before performing ADD operation.
 *
 *  @post               MHSI interface start the MHSI activity.
 *                      MHSI_API_ServiceLineUpTransaction END shall be called
 *                      once all/group of services has been added to list.
 *
 *****************************************************************************/
MHSI_API_STATUS MHSI_API_ServiceLineUpChange(
                         MHSI_API_SERVICE_LINE_UP_CHANGE_TYPE  change_type,
                         uint16_t                              num_of_services,
                         const MHSI_API_SERVICE_PROPERTIES_EX *p_service_properties);

 /*!
 *  @brief              This interface will be used to set the list of
 *                      services and each service includes a number of service-
 *                      related properties that are used for filtering/sorting
 *                      of search results.
 *                      The API has the ability to intake one or more service/s,
 *                      Transaction is not necessary here if all the services
 *                      are given at one shot, if services are given in group-
 *                      wise (one at a time or 'n' at a time, then it has to be
 *                      surrounded by BEGIN & END).
 *                      If search/group operation is performed before doing
 *                      addition to service lineup, search/group operation shall
 *                      return with a status of #MHSI_API_STATUS_UNINTIALIZED.
 *                      If search/group operation is performed when partial
 *                      addition is made, i.e., without using BEGIN & END, the
 *                      results will be composed from partial service list.
 *
 *  @note               This service filter shall not be applied on query API's
 *                      where ServiceReference is directly used as parameter.
 *
 *  @param[in]          service_properties - various properties of a service.
 *
 *  @param[in]          num_of_services - 'n' number of services that will
 *                      be added. The API can be called in a loop with fixed
 *                      'n' services and finalize with END transaction to notify
 *                      that addition is complete.
 *
 *  @return             Returns the status of the request as MHSI_API_STATUS.
 *                          possible values are
 *                          MHSI_API_STATUS_OK - Request executed successfully.
 *                          MHSI_API_STATUS_NOT_OK - Unknown error occurred.
 *
 *  @pre                MHSI was initialized and ready.
 *                      MHSI_API_ServiceLineUpTransaction BEGIN shall be called
 *                      before performing ADD operation.
 *
 *  @post               MHSI interface start the MHSI activity.
 *                      MHSI_API_ServiceLineUpTransaction END shall be called
 *                      once all/group of services has been added to list.
 *
 *****************************************************************************/
MHSI_API_STATUS MHSI_API_AddToServiceLineUp(
                        uint16_t                            num_of_services,
                        const MHSI_API_SERVICE_PROPERTIES  *service_properties);

/******************************************************************************
 *  Function Name : MHSI_API_DeleteFromServiceLineUp
 *****************************************************************************/
 /*!
 *  @brief              This interface will be used to delete 'n' services
 *                      that are in the service list.
 *                      MHSI_API_ServiceLineUpTransaction is not mandatory for
 *                      performing deletion of service/s.
 *
 *  @param[in]          service_references - list of service references.
 *
 *  @param[in]          num_of_services - 'n' number of services in the list.
 *
 *  @return             Returns the status of the request as MHSI_API_STATUS.
 *                      possible values are
 *                        MHSI_API_STATUS_OK - Request executed successfully.
 *                        MHSI_API_STATUS_NOT_OK - Unknown error occurred.
 *                        MHSI_API_STATUS_INFO_NOT_FOUND - given service info
 *                          not found in the service list.
 *
 *  @pre                MHSI was initialized and ready.
 *
 *  @post               MHSI interface start the MHSI activity.
 *
 *****************************************************************************/
MHSI_API_STATUS MHSI_API_DeleteFromServiceLineUp(
                        uint16_t                         num_of_services,
                        const MHSI_API_SERVICE_REF      *service_references);

/******************************************************************************
 *  Function Name : MHSI_API_UpdateServiceLineUp
 *****************************************************************************/
 /*!
 *  @brief              This interface will be used to update the property
 *                      of already added service/s.
 *                      MHSI_API_ServiceLineUpTransaction is not mandatory for
 *                      performing updation of service/s.
 *                      if only one service needs updation it really doesn't
 *                      make sense to have transaction, and this action will be
 *                      instant. If group of services needs updation, MHSI will
 *                      wait until END transaction is made to apply changes,
 *                      until this time if any query is performed the results
 *                      shall be given from the previous service list. Ideally
 *                      from the design perspective MHSI shall have two
 *                      service_list_cache to act upon.
 *
 *  @param[in]          service_properties - various properties of a service.
 *
 *  @param[in]          num_of_services - 'n' number of services in the list.
 *
 *  @return             Returns the status of the request as MHSI_API_STATUS.
 *                      possible values are
 *                        MHSI_API_STATUS_OK - Request executed successfully.
 *                        MHSI_API_STATUS_NOT_OK - Unknown error occurred.
 *                        MHSI_API_STATUS_INFO_NOT_FOUND - given service info
 *                          not found in the service list.
 *
 *  @pre                MHSI was initialized and ready.
 *
 *  @post               MHSI interface start the MHSI activity.
 *
 *****************************************************************************/
MHSI_API_STATUS MHSI_API_UpdateServiceLineUp(
                        uint16_t                            num_of_services,
                        const MHSI_API_SERVICE_PROPERTIES  *service_properties);

/******************************************************************************
 *  Function Name : MHSI_API_ClearServiceLineUp
 *****************************************************************************/
 /*!
 *  @brief              This interface will be used to clear 'all' services
 *                      that are added in the service list.
 *                      The API is to indicate that cleanup the entire
 *                      service_list_cache. So MHSI_API_ServiceLineUpTransaction
 *                      not required
 *
 *  @return             Returns the status of the request as MHSI_API_STATUS.
 *                          possible values are
 *                          MHSI_API_STATUS_OK - Request executed successfully.
 *                          MHSI_API_STATUS_NOT_OK - Unknown error occurred.
 *
 *  @pre                MHSI was initialized and ready.
 *
 *  @post               MHSI interface start the MHSI activity.
 *
 *****************************************************************************/
MHSI_API_STATUS MHSI_API_ClearServiceLineUp(void);

/*!
 *  @} @skip mhsi_service_lineup_functionality
 */




#ifdef __cplusplus
}
#endif

#endif /* __INC_API_MHSI_SERVICE__ */


