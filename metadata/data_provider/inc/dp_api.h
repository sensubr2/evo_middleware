/*****************************************************************************
*  Copyright (c) 2013       : NDS
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : Data Provider
*  Task/Module Name    : DP
*  File Name           : dp_api.h
*  Author              : Raghu Gundurao Khatokar
*  Originated          : 13-Aug-2013
*
*  Description         : This file provides the public interfaces & enums
*                           required by the internal & external clients
*                           of data provider.
*
******************************************************************************/
#ifndef _DP_API_H_
#define _DP_API_H_

/*! \file dp_api.h
 *  \brief  API header file for Data provider component. It provides data
 *              releted to service, events, PVR and networked device data.
 */

/* ANSI includes */
#include <stdint.h>
#include <stdbool.h>

/******************************************************************************
###############################################################################
#                             Defines Section                                 #
###############################################################################
******************************************************************************/
/*! \ingroup dp_api_defines
 * @{
 */

#if !defined (DP_COMP_ID)
/*! \brief Data Provider Compare Component ID. */
#define DP_COMP_ID  ((uint32_t)6000) /*!< Data Provider Compare Component ID. */
#endif

/*! \brief Data Provider Compare Interface ID. */
#define DP_IF_ID (0U)

/*!
 *  \brief  Requested operations was successful.
 *          Except this value, all the other return values are warning
 *          or error.
 */
#define DP_API_STATUS_OK \
            (SYSTEM_MAKE_COMPONENT_STATUS(DP_COMP_ID, DP_IF_ID, \
                    SEVERITY_NONE, 0x00000000U))

/*!
 *  \brief  There was an unknown error occurred while executing the request.
 */
#define DP_API_STATUS_NOT_OK \
    (SYSTEM_MAKE_COMPONENT_STATUS(DP_COMP_ID, DP_IF_ID, \
            SEVERITY_SEVERE, 0x00000001U))

/*!
 *  \brief  DP component is not initialised.
 */
#define DP_API_STATUS_NOT_INITIALIZED \
    (SYSTEM_MAKE_COMPONENT_STATUS(DP_COMP_ID, DP_IF_ID, \
            SEVERITY_SEVERE, 0x00000002U))

/*!
 *  \brief  One or more parameter is not valid.
 */
#define DP_API_STATUS_INVALID_PARAMETER \
    (SYSTEM_MAKE_COMPONENT_STATUS(DP_COMP_ID, DP_IF_ID, \
            SEVERITY_SEVERE, 0x00000003U))

/*!
 *  \brief  Max limit set for the requested resource is reached.
 */
#define DP_API_STATUS_MAX_LIMIT_REACHED \
    (SYSTEM_MAKE_COMPONENT_STATUS(DP_COMP_ID, DP_IF_ID, \
            SEVERITY_SEVERE, 0x00000004U))

/*!
 *  \brief  A new database handle is created.
 */
#define DP_API_STATUS_NEW_DB_HANDLE \
    (SYSTEM_MAKE_COMPONENT_STATUS(DP_COMP_ID, DP_IF_ID, \
            SEVERITY_SEVERE, 0x00000005U))

/*!
 *  \brief  Request performed successfully, but no data is
 *              available as return.
 */
#define DP_API_STATUS_NO_DATA \
    (SYSTEM_MAKE_COMPONENT_STATUS(DP_COMP_ID, DP_IF_ID, \
            SEVERITY_SEVERE, 0x00000006U))

/*!
 *  \brief  Internal Server Error
 */
#define DP_API_STATUS_INTERNAL_SERVER_ERROR \
    (SYSTEM_MAKE_COMPONENT_STATUS(DP_COMP_ID, DP_IF_ID, \
            SEVERITY_SEVERE, 0x00000007U))

/*!
 *  \brief  Mandatory Parameter missing or not valid
 */
#define DP_API_STATUS_INVALID_MANDATORY_PARAMETER \
    (SYSTEM_MAKE_COMPONENT_STATUS(DP_COMP_ID, DP_IF_ID, \
            SEVERITY_SEVERE, 0x00000008U))

/*!
 *  \brief  No dynamic memory available
 */
#define DP_API_STATUS_NO_MEMORY \
    (SYSTEM_MAKE_COMPONENT_STATUS(DP_COMP_ID, DP_IF_ID, \
            SEVERITY_SEVERE, 0x00000009U))

/*!
 *  \brief  Feature Not supported
 */
#define DP_API_STATUS_NOT_SUPPORTED \
    (SYSTEM_MAKE_COMPONENT_STATUS(DP_COMP_ID, DP_IF_ID, \
            SEVERITY_SEVERE, 0x0000000AU))

/*!
 *  \brief  Program Already exist
 */
#define DP_API_STATUS_ALREADY_EXIST \
    (SYSTEM_MAKE_COMPONENT_STATUS(DP_COMP_ID, DP_IF_ID, \
            SEVERITY_WARNING, 0x0000000BU))

/*!
*  \brief  Requested operation was successful.
*          Further operaions can be continued to complete a task.
*/
#define DP_API_STATUS_CONTINUE \
    (SYSTEM_MAKE_COMPONENT_STATUS(DP_COMP_ID, DP_IF_ID, \
            SEVERITY_SEVERE, 0x0000000CU))

/*!
 *  \brief  Request performed successfully, but empty data
 *              to be returned.
 */
#define DP_API_STATUS_SUCCESS_NO_DATA \
    (SYSTEM_MAKE_COMPONENT_STATUS(DP_COMP_ID, DP_IF_ID, \
            SEVERITY_SEVERE, 0x0000000DU))

/*!
 *  \brief  Unsupported Request
 */
#define DP_API_STATUS_UNSUPPORTED_METHOD \
    (SYSTEM_MAKE_COMPONENT_STATUS(DP_COMP_ID, DP_IF_ID, \
            SEVERITY_SEVERE, 0x0000000EU))

/*!
 *  \brief  Program resource does not exist
 */
#define DP_API_STATUS_RESOURCE_DOES_NOT_EXIST \
    (SYSTEM_MAKE_COMPONENT_STATUS(DP_COMP_ID, DP_IF_ID, \
            SEVERITY_WARNING, 0x0000000FU))

/*!
 *  \brief  Invalid handle.
 */
#define DP_API_INVALID_HANDLE (0xFFFFFFFFU)

/******************************************************************************
###############################################################################
#                               Enumerations Section.                         #
###############################################################################
******************************************************************************/

/* Enum for setting particular DB configuration parameters */
typedef enum _DP_API_CONFIG_PARAMS_
{
    DP_API_CONFIG_PARAMS_UNDEF              = 0,

    DP_API_CONFIG_PARAMS_BOUQUET_ID         = 1,
    DP_API_CONFIG_PARAMS_PROCESS_NEW_TABLE  = 2,
    DP_API_CONFIG_PARAMS_NW_SCAN            = 3,
    DP_API_CONFIG_PARAMS_STRING_FORMAT      = 4,
    DP_API_CONFIG_PARAMS_SI_LANGUAGE        = 5,
    DP_API_CONFIG_PARAMS_LAST               = 6
} DP_API_CONFIG_PARAMS;

typedef enum _DP_STRING_FORMAT_
{
    DP_API_STRING_FORMAT_INVALID = 0,
    DP_API_STRING_FORMAT_DEFAULT = 1,
    DP_API_STRING_FORMAT_UTF8    = 2,
    DP_API_STRING_FORMAT_ASCII   = 3
} DP_API_STRING_FORMAT;

/* Types of DB data */
typedef enum _DP_API_DATA_TYPE_
{
    DP_API_DATA_TYPE_UNDEF      = 0,
    DP_API_DATA_TYPE_SERVICE    = 1,
    DP_API_DATA_TYPE_EVENT      = 2,
    DP_API_DATA_TYPE_OD         = 3,
    DP_API_DATA_TYPE_PPVR       = 4,
    DP_API_DATA_TYPE_LAST       = 5
} DP_API_DATA_TYPE;

/*! @} */

/******************************************************************************
###############################################################################
#                               Structure Section.                            #
###############################################################################
******************************************************************************/
typedef struct _DP_API_NETWORK_CONFIG_
{
    bool nw_scan_started;
    uint8_t scan_type;
    uint8_t search_type;
    uint8_t network_info_type;
    uint8_t search_source;
    uint8_t scan_mode;
} DP_API_NETWORK_CONFIG;

/******************************************************************************
###############################################################################
#                               Defines Section.                              #
###############################################################################
******************************************************************************/

/******************************************************************************
###############################################################################
#                                  MHC Typedefs.                              #
###############################################################################
******************************************************************************/

/******************************************************************************
###############################################################################
#                               Function prototypes.                          #
###############################################################################
******************************************************************************/
/*! \ingroup dp_api_functions
 * @{
 */

/******************************************************************************
 *  Function Name : DP_API_Init
 *****************************************************************************/
 /*!
 *  \brief          This function provides an interface to the client to
 *                  start the initialization of the Data Provider Agent.
 *
 *  \param[IN]      None
 *
 *  \param[OUT]     None
 *
 *  \return         DP_API_STATUS_OK - Upon success.
 *                  DP_API_STATUS_NOT_OK - Otherwise.
 *
 *  \pre            None.
 *
 *  \post           Data Provider is initialized.
 *
 *****************************************************************************/
SYSTEM_STATUS DP_API_Init(void);

/******************************************************************************
 *  Function Name : DP_API_Term
 *****************************************************************************/
 /*!
 *  \brief          An interface to terminate DP interface. Once all the
 *                  interface are terminated, DP shall destroy all the
 *                  system resources.
 *
 *  \param[IN]      None
 *
 *  \param[OUT]     None
 *
 *  \return         DP_API_STATUS_OK - Upon success.
 *                  DP_API_STATUS_NOT_INITIALIZED - Is DP was not initialized.
 *                  DP_API_STATUS_NOT_OK - Otherwise.
 *
 *  \pre            Data Provider is initialized.
 *
 *  \post           Data Provider is uninitialized.
 *
 *****************************************************************************/
SYSTEM_STATUS DP_API_Term(void);

/******************************************************************************
 *  Function Name : DP_API_SetConfigParams
 *****************************************************************************/
 /*!
 *  \brief            Sets the config params
 *
 *  \param[in]        DP_CONFIG_PARAMS - enum value
 *  \param[out]        value - config param value
 *
 *  \return           Returns the status of the request as STATUS.
 *                    Possible values are
 *                    STATUS_OK - Request executed successfully.
 *                    STATUS_NOT_OK - Unknown error occurred.
 *
 *  \pre              value of config param is not updated
 *
 *  \post             value of config param is updated
 *
 *****************************************************************************/
SYSTEM_STATUS DP_API_SetConfigParams(
                    DP_API_CONFIG_PARAMS    config_params,
                    void *                  value);

/******************************************************************************
 *  Function Name : DP_API_GetConfigParams
 *****************************************************************************/
 /*!
 *  \brief            Gets the config params
 *
 *  \param[in]        DP_API_CONFIG_PARAMS - enum value
 *  \param[out]        value - config param value
 *
 *  \return           Returns the status of the request as STATUS.
 *                    Possible values are
 *                    STATUS_OK - Request executed successfully.
 *                    STATUS_NOT_OK - Unknown error occurred.
 *
 *  \pre              value of config param is not updated
 *
 *  \post             value of config param is updated
 *
 *****************************************************************************/
SYSTEM_STATUS DP_API_GetConfigParams(
                    DP_API_CONFIG_PARAMS    config_params,
                    void *                  value);

/******************************************************************************
*  Function Name : DP_API_GetDatabaseName
*****************************************************************************/
/*!
*  \brief          An interface to return the database name for the specified database type
*
*  \param[IN]           database_type ==> service/event
*
*  \param[OUT]         database_name           ==> database name
* \param[IN_OUT]     database_name_length ==> database name length
*
*  \return      DP_API_STATUS_OK - Upon success.
*                  DP_API_STATUS_NOT_OK - Otherwise.
*
*****************************************************************************/
SYSTEM_STATUS DP_API_GetDatabaseName(DP_API_DATA_TYPE database_type,
                                             uint8_t  *database_name,
                                             uint32_t *database_name_length);

/*! @} */

#endif /* _DP_API_H_ */

