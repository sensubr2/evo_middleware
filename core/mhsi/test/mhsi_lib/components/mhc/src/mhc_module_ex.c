/*****************************************************************************
*  Copyright (c) 2001       : NDS
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : MH Core
*  Task/Module Name    : MHC Client file
*  File Name           : mhc_module_ex.c
*  Author              : D G Patel
*  Originated          : 9/4/2009
*
*  Description         : All client interfaces are defined here
*
*
******************************************************************************/

#include <string.h>
#include <stdint.h>
#include <stdbool.h>
#include "system_common.h"
#include "diag.h"
#include "diag_log.h"
#include "systemtime.h"
#include "systemalarm.h"
#include "systemconfig_common.h"
#include "systemconfig.h"
#include "systemutil_thread.h"
#include "systemitc_api.h"
#include "memman_api.h"
#include "apimhc.h"
#include "mhc_port.h"
#include "mhc_internal.h"
#include "mhc_port_internal.h"
#include "mhc_utils.h"

#if DIAG_DEBUG_LEVEL >= 10
#define DIAG_LOG_NMSC(id, message) \
           DIAG_LOG_TRACE((DIAG_TRACE_INFO_PARAMS(id), __ExpandLog message))
#else
#define DIAG_LOG_NMSC(id, message)
#endif


/* MHC_NAMED_MODULE_SC_MODULE_INFO_BITS define contains bits as specified in
 *  Named_modules_sc syntax. This 14 bytes consists of
 *  module_name_offset           16
 *  module_mime_type_offset      16
 *  module_id                    16
 *  module_version                8
 *  max_module_length            36
 *  module_compression            4
 *  module_period_mantissa        4
 *  module_period_exponent        4
 *  section_period_mantissa       4
 *  section_period_exponent       4
 *                              ----------
 *  total                       14 bytes
*/
#define MHC_NAMED_MODULE_SC_MODULE_INFO_BITS (14 * MHC_BITS_IN_BYTE )

#define MHC_MS_PER_SEC                       (1000)

static MHC_API_STATUS MHC_NMSC_GetModuleInfoByIndex (
                            uint8_t *                     container_data,
                            uint16_t                      module_start_index,
                            uint16_t                      module_count,
                            MHC_API_NM_MODULE_INFO *      module_info,
                            uint16_t *                    total_module_info);

static MHC_API_STATUS MHC_NMSC_GetModuleCount (
                            uint8_t *     container_data,
                            uint16_t *    module_count );

static MHC_API_STATUS MHC_BRSC_GetObjectData (
                            uint8_t *                 container_data,
                            uint16_t                  object_offset,
                            MHC_API_BR_OBJECT_TYPE    object_type,
                            uint16_t                  buffer_length,
                            uint8_t *                 buffer,
                            uint16_t *                actual_object_length );

static MHC_API_STATUS MHC_BRSC_GetObjectLength (
                            uint8_t *                 container_data,
                            uint16_t                  object_offset,
                            MHC_API_BR_OBJECT_TYPE    object_type,
                            uint16_t *                object_length );

static MHC_API_STATUS MHC_CONTAINER_GetSCDataById (
                            uint8_t *             container_data,
                            uint16_t              sc_id,
                            uint16_t              sc_buffer_length,
                            uint8_t *             sc_buffer,
                            uint16_t *            actual_sc_length );

static MHC_API_STATUS MHC_CONTAINER_GetSCInfo (
                        uint8_t *             container_data,
                        MHC_API_SC_TYPE       sc_type,
                        uint16_t              sc_count,
                        MHC_API_SC_INFO *     sc_info,
                        uint16_t *            total_sc_info);

static MHC_API_STATUS MHC_CONTAINER_GetSCCount (
                            uint8_t *          container_data,
                            MHC_API_SC_TYPE    sc_type,
                            uint8_t *          sc_count );

static MHC_API_STATUS MHC_NM_OpenModuleByName (
                        uint8_t *                     container_data,
                        MHC_API_HANDLE                session_handle,
                        uint8_t *                     module_name,
                        MHC_API_MODULE_STORAGE_TYPE   storage_type,
                        MHC_API_TAG                   storage_pointer,
                        MHC_API_HANDLE *              module_handle,
                        uint8_t                       ac_version);

static MHC_API_STATUS MHC_NM_OpenModuleByIndex(
                        uint8_t *                     container_data,
                        MHC_API_HANDLE                session_handle,
                        uint16_t                      module_index,
                        MHC_API_MODULE_STORAGE_TYPE   storage_type,
                        MHC_API_TAG                   storage_pointer,
                        MHC_API_HANDLE *              module_handle,
                        uint8_t                       ac_version);

static MHC_API_STATUS MHC_ACNM_GetCompressedModuleInfo(
                        uint8_t *                   compressed_sc_data,
                        uint16_t                    module_id,
                        MHC_COMPRESSED_SC_INFO *    compressed_module_info);

static MHC_API_MODULE_COMPRESSION MHC_Compression_LocalMapping(
                                            uint8_t compression_type);

/******************************************************************************
 *  Function Name : MHC_API_SC_GetCount
 *****************************************************************************/
 /*!
 *  \brief          This new interface will allow client to enquire about the
 *                  number of sub-container present in the application
 *                  container. This interface will provide the result based
 *                  on the session as each session will have it own application
 *                  container.
 *
 *                  This interface will return the number of sub-containers
 *                  present in an application container of the given session
 *                  (application container) based on the sub-container type.
 *                  This can be used by the client to allocate appropriate
 *                  memory to get sub-container details.
 *
 *                  If client needs to get all the sub-container irrespective
 *                  of sub-container type, then client can specify the sc_type
 *                  as MHC_API_SC_TYPE_INVALID (0xFF).
 *
 *                  This is synchronous call and if application container is
 *                  not found or is not acquired then MHC will return
 *                  appropriate return status.
 *
 *                  Notes:
 *                  Client shall use this interface to query application
 *                      container only after the acquired or update
 *                      notification is received from MHC for this session.
 *
 *  \param[in]      session_handle - Handle to session. This identifies the
 *                  application container to be parsed.
 *  \param[in]      sc_type - Sub-container type as defined by "MHC_API_SC_TYPE "
 *                  enumeration.
 *  \param[out]     sc_count - Number of sub-container found as per user
 *                  request.
 *
 *  \return         Returns the status of the request as MHC_API_STATUS.
 *                  Possible values are:
 *                      MHC_API_STATUS_OK - Request executed successfully.
 *                      MHC_API_STATUS_NOT_OK - Unknown error occurred.
 *                      MHC_API_STATUS_MHC_NOT_INITIALIZED - MHC is not
 *                          initialized.
 *                      MHC_API_STATUS_INVALID_HANDLE - Invalid session handle.
 *                      MHC_API_STATUS_INVALID_PARAMETER - One of the parameter
 *                          is invalid.
 *                      MHC_API_STATUS_AC_NOT_ACQUIRED - Application container
 *                          request is scheduled and not acquired yet.
 *                      MHC_API_STATUS_AC_NOT_FOUND - Application container is
 *                          not found for given session.
 *                      MHC_API_STATUS_SC_NOT_FOUND - Sub-container of given
 *                          type is not found in the application container.
 *
 *  \pre            1. MHC is initialized.
 *                  2. Application container is acquired for the given session.
 *
 *  \post           None.
 *
 *****************************************************************************/
MHC_API_STATUS MHC_API_SC_GetCount (
                    MHC_API_HANDLE    session_handle,
                    MHC_API_SC_TYPE   sc_type,
                    uint8_t *         sc_count )
{
    MHC_API_STATUS            return_status = MHC_API_STATUS_NOT_OK;
    MHC_INT_MODULE_INFO *     module_info = NULL;

    DIAG_DECLARE_FUNCTION("MHC_API_SC_GetCount");
    DIAG_LOG_FN_ENTRY(MHC_TRACE_INFO);

    DIAG_LOG_PARAMS(MHC_TRACE_INFO,("session_handle : 0x%X sc_type:%d ",
            session_handle, sc_type));

    MHC_IF_LOCK();
    /* Validate parameters */
    do
    {
        /* Check if MHC is initialized */
        if (!MHC_IS_MHC_INITIATED)
        {
            return_status = MHC_API_STATUS_MHC_NOT_INITIALIZED;
            DIAG_LOG_ERROR(MHC_TRACE_INFO,(
                "MHC IS NOT INITIALIZED"));
            break;
        }

        /* Check if parameter is null */
        if (NULL == sc_count)
        {
            return_status = MHC_API_STATUS_INVALID_PARAMETER;
            DIAG_LOG_ERROR(MHC_TRACE_INFO,(
                "sc_count is NULL"));
            break;
        }

        /* Check for sc type */
        if ( (MHC_API_SC_TYPE_START == sc_type) ||
             (MHC_API_SC_TYPE_END == sc_type) )
        {
            return_status = MHC_API_STATUS_INVALID_PARAMETER;
            DIAG_LOG_ERROR(MHC_TRACE_INFO,("Invalid sc_type: %d", sc_type));
            break;
        }

        /*
         * Get module info of AC for this session, all parameter check is
         * done under caller function
         */
        return_status = MHC_SESSION_GetAppContainerModuleInfo(
                            session_handle,
                            &module_info);
        if (MHC_API_STATUS_OK != return_status)
        {
            DIAG_LOG_ERROR(MHC_TRACE_INFO,("MHC_SESSION_GetAppContainerModuleInfo() "
                "failed with return_status: 0x%08X for session handle: 0x%08X",
                return_status, session_handle));
            break;
        }

        /* Get the sc count */
        return_status = MHC_CONTAINER_GetSCCount(
                            (uint8_t *)module_info->module_storage_ptr,
                            sc_type,
                            sc_count);
    } while (false);

    MHC_IF_UNLOCK();
    DIAG_LOG_FN_EXIT(MHC_TRACE_INFO,return_status);
    return (return_status);
}

/******************************************************************************
 *  Function Name : MHC_API_SC_GetInfo
 *****************************************************************************/
 /*!
 *  \brief          This interface will try to return the requested number of
 *                  sub-containers information to the client based on the
 *                  sub-container type. This would return details of the
 *                  sub-container like id, type, length for each sub-container.
 *
 *                  If client needs to get all the sub-container irrespective
 *                  of sub-container type, then client can specify the sc_type
 *                  as MHC_API_SC_TYPE_INVALID.
 *
 *                  This is synchronous call and if application container is
 *                  not found or is not acquired then MHC will return
 *                  appropriate return status.
 *
 *                  Notes:
 *                  Client shall use this interface to query application
 *                      container only after the acquired or update
 *                      notification is received from MHC for this session.
 *                  Memory pointed by sc_info parameter must be assigned by the
 *                      client.
 *
 *  \param[in]      session_handle - Handle to session. This identifies the
 *                  application container to be parsed.
 *  \param[in]      sc_type - Sub-container type as defined by "MHC_API_SC_TYPE"
 *                  enumeration.
 *  \param[in]      sc_info_count - This is the number of sub-containers
 *                  requested by the client. This is also tells MHC the number
 *                  of sc_info structures pointed by *sc_info parameter
 *                  (memory assigned to *sc_info).
 *  \param[out]     sc_info - This points to the memory allocated by caller
 *                  (client) to store sub-container info. It will have enough
 *                  memory to hold sc_info_count number sub-container info.
 *                  Each sub-container has details like id, type, length which
 *                  will be copied from MHC to memory pointed by this parameter.
 *                  The actual number of sc info copied onto this memory is equal
 *                  to the minimum of sc_info_count and total_sc_info.
 *  \param[out]     total_sc_info  - After parsing the application container,
 *                  MHC will update this parameter to specify the total number
 *                  of sub-containers found in the application container.
 *
 *  \return         Returns the status of the request as MHC_API_STATUS.
 *                  Possible values are:
 *                      MHC_API_STATUS_OK - Request executed successfully.
 *                      MHC_API_STATUS_NOT_OK - Unknown error occurred.
 *                      MHC_API_STATUS_MHC_NOT_INITIALIZED - MHC is not
 *                          initialized.
 *                      MHC_API_STATUS_INVALID_HANDLE - Invalid session handle.
 *                      MHC_API_STATUS_INVALID_PARAMETER - One of the parameter
 *                          is invalid.
 *                      MHC_API_STATUS_AC_NOT_ACQUIRED - Application container
 *                          request is scheduled and not acquired yet.
 *                      MHC_API_STATUS_AC_NOT_FOUND - Application container is
 *                          not found for given session.
 *                      MHC_API_STATUS_SC_NOT_FOUND - Sub-container of given
 *                          type is not found in the application container.
 *
 *  \pre            1. MHC is initialized.
 *                  2. Application container is acquired for the given session.
 *
 *  \post           None.
 *
 *****************************************************************************/
MHC_API_STATUS MHC_API_SC_GetInfo (
                    MHC_API_HANDLE        session_handle,
                    MHC_API_SC_TYPE       sc_type,
                    uint16_t              sc_info_count,
                    MHC_API_SC_INFO *     sc_info,
                    uint16_t *            total_sc_info )
{
    MHC_API_STATUS            return_status = MHC_API_STATUS_NOT_OK;
    MHC_INT_MODULE_INFO *     module_info = NULL;

    DIAG_DECLARE_FUNCTION("MHC_API_SC_GetInfo");
    DIAG_LOG_FN_ENTRY(MHC_TRACE_INFO);

    DIAG_LOG_PARAMS(MHC_TRACE_INFO,(
                "session_handle : 0x%X sc_type:%d sc_count=%d",
                session_handle, sc_type, sc_info_count));

    MHC_IF_LOCK();
    /* Validate parameters */
    do
    {
        /* Check if MHC is initialized */
        if (!MHC_IS_MHC_INITIATED)
        {
            return_status = MHC_API_STATUS_MHC_NOT_INITIALIZED;
            DIAG_LOG_ERROR(MHC_TRACE_INFO,(
                "MHC IS NOT INITIALIZED"));
            break;
        }

        /* Check if parameter is null */
        if ( (0 == sc_info_count) || (NULL == sc_info) ||(NULL == total_sc_info))
        {
            return_status = MHC_API_STATUS_INVALID_PARAMETER;
            DIAG_LOG_ERROR(MHC_TRACE_INFO,(
                "sc_count is NULL"));
            break;
        }

        /* Check for sc type */
        if ( (MHC_API_SC_TYPE_START == sc_type) ||
             (MHC_API_SC_TYPE_END == sc_type) )
        {
            return_status = MHC_API_STATUS_INVALID_PARAMETER;
            DIAG_LOG_ERROR(MHC_TRACE_INFO,("Invalid sc_type: %d", sc_type));
            break;
        }

        /*
         * Get module info of AC for this session, all parameter check is
         * done under caller function
         */
        return_status = MHC_SESSION_GetAppContainerModuleInfo(
                            session_handle,
                            &module_info);
        if (MHC_API_STATUS_OK != return_status)
        {
            DIAG_LOG_ERROR(MHC_TRACE_INFO,("MHC_SESSION_GetAppContainerModuleInfo() "
                "failed with return_status: 0x%08X for session handle: 0x%08X",
                return_status, session_handle));
            break;
        }

        /* Get the sc information */
        return_status = MHC_CONTAINER_GetSCInfo(
                            (uint8_t *)module_info->module_storage_ptr,
                            sc_type,
                            sc_info_count,
                            sc_info,
                            total_sc_info);
    } while (false);

    MHC_IF_UNLOCK();
    DIAG_LOG_FN_EXIT(MHC_TRACE_INFO,return_status);
    return (return_status);
}

/******************************************************************************
 *  Function Name : MHC_API_SC_GetDataById
 *****************************************************************************/
 /*!
 *  \brief          This interface will allow client to get the raw
 *                  sub-container data by sub-container id. This can be used
 *                  by the client to parse application specific containers.
 *                  Client can get the required sub-container data based on
 *                  sub-container id.
 *
 *                  This interface will try to return the requested
 *                  sub-container data based on the given sub-container id.
 *                  Sub-container id is unique per container.
 *
 *                  The memory allocated to sc_buffer must a sufficient to hold
 *                  the complete sub-container data.
 *
 *                  This is synchronous call and if application container is
 *                  not found or is not acquired then MHC will return
 *                  appropriate return status.
 *
 *                  Notes:
 *                  Client shall use this interface to query application
 *                      container only after the acquired or update
 *                      notification is received from MHC for this session.
 *                  Memory to sc_buffer must be allocated by the client.
 *
 *  \param[in]      session_handle - Handle to session. This identifies the
 *                  application container to be parsed.
 *  \param[in]      sc_id - Sub-container id defined in the container.
 *  \param[in]      sc_buffer_length - This is the length of the buffer pointed
 *                  by the sc_buffer parameter. This length should be
 *                  sufficient to hold the complete sub-container data;
 *                  otherwise MHC would throw error status as
 *                  "MHC_API_STATUS_BUFFER_INSUFFICIENT".  Once MHC has copied
 *                  the sub-container data, it will update this parameter to
 *                  the actual number of bytes copied (actual sub-container
 *                  length).
 *  \param[out]     sc_buffer - This is a pointer to the memory allocated by
 *                  caller (client) to store sub-container data. MHC will
 *                  search for the sub-container data and copy it to the memory
 *                  pointed by this parameter. This parameter should have
 *                  enough memory to hold the sc_buffer_length of data and this
 *                  length should be sufficient to hold the complete
 *                  sub-container data; otherwise MHC would throw error status
 *                  as "MHC_API_STATUS_BUFFER_INSUFFICIENT".
 *
 *  \param[out]     actual_sc_length - This parameter is filled by MHC to the
 *                  actual sub-container length. This parameter shall be set
 *                  even if MHC returns "MHC_API_STATUS_BUFFER_INSUFFICIENT" error.
 *
 *  \return         Returns the status of the request as MHC_API_STATUS.
 *                  Possible values are:
 *                      MHC_API_STATUS_OK - Request executed successfully.
 *                      MHC_API_STATUS_NOT_OK - Unknown error occurred.
 *                      MHC_API_STATUS_MHC_NOT_INITIALIZED - MHC is not
 *                          initialized.
 *                      MHC_API_STATUS_INVALID_HANDLE - Invalid session handle.
 *                      MHC_API_STATUS_INVALID_PARAMETER - One of the parameter
 *                          is invalid.
 *                      MHC_API_STATUS_AC_NOT_ACQUIRED - Application container
 *                          request is scheduled and not acquired yet.
 *                      MHC_API_STATUS_AC_NOT_FOUND - Application container is
 *                          not found for given session.
 *                      MHC_API_STATUS_SC_NOT_FOUND - Requested sub- container
 *                          is not found in the application container.
 *                      MHC_API_STATUS_BUFFER_INSUFFICIENT - Given buffer is
 *                          not enough to hold the complete sub-container data.
 *
 *  \pre            1. MHC is initialized.
 *                  2. Application container is acquired for the given session.
 *
 *  \post           None.
 *
 *****************************************************************************/
MHC_API_STATUS MHC_API_SC_GetDataById (
                    MHC_API_HANDLE        session_handle,
                    uint16_t              sc_id,
                    uint16_t              sc_buffer_length,
                    uint8_t *             sc_buffer,
                    uint16_t *            actual_sc_length)
{
    MHC_API_STATUS          return_status = MHC_API_STATUS_NOT_OK;
    MHC_INT_MODULE_INFO *   module_info = NULL;

    DIAG_DECLARE_FUNCTION("MHC_API_SC_GetDataById");
    DIAG_LOG_FN_ENTRY(MHC_TRACE_INFO);

    DIAG_LOG_PARAMS(MHC_TRACE_INFO,("session_handle : 0x%X sc_id:%d ",
            session_handle,
            sc_id));

    MHC_IF_LOCK();
    /* Validate parameters */
    do
    {
        /* Check if MHC is initialized */
        if (!MHC_IS_MHC_INITIATED)
        {
            return_status = MHC_API_STATUS_MHC_NOT_INITIALIZED;
            DIAG_LOG_ERROR(MHC_TRACE_INFO,(
                "MHC IS NOT INITIALIZED"));
            break;
        }

        /* Check if parameter is null */
        if ( (0 == sc_buffer_length) || (NULL == sc_buffer) )
        {
            return_status = MHC_API_STATUS_INVALID_PARAMETER;
            DIAG_LOG_ERROR(MHC_TRACE_INFO,(
                "sc_count is NULL"));
            break;
        }

        /*
         * Get module info of AC for this session, all parameter check is
         * done under caller function
         */
        return_status = MHC_SESSION_GetAppContainerModuleInfo(
                            session_handle,
                            &module_info);
        if (MHC_API_STATUS_OK != return_status)
        {
            DIAG_LOG_ERROR(MHC_TRACE_INFO,("MHC_SESSION_GetAppContainerModuleInfo() "
                "failed with return_status: 0x%08X for session handle: 0x%08X",
                return_status, session_handle));
            break;
        }

        /* Get the sc information */
        return_status = MHC_CONTAINER_GetSCDataById(
                            (uint8_t *)module_info->module_storage_ptr,
                            sc_id,
                            sc_buffer_length,
                            sc_buffer,
                            actual_sc_length);
    } while (false);

    MHC_IF_UNLOCK();
    DIAG_LOG_FN_EXIT(MHC_TRACE_INFO,return_status);
    return (return_status);
}

/******************************************************************************
 *  Function Name : MHC_API_SC_GetDataByType
 *****************************************************************************/
 /*!
 *  \brief          This interface will allow client to get the raw
 *                  sub-container data by sub-container type. This can be used
 *                  by the client to parse application specific containers.
 *                  Client can get the required sub-container data based on
 *                  sub-container type.
 *
 *                  The memory pointed by sc_buffer shall be assigned by the
 *                  client.
 *
 *                  This interface will try to return the requested
 *                  sub-container data based on the given sub-container type.
 *                  Sub-container type cannot be MHC_API_SC_TYPE_INVALID for
 *                  this request.
 *
 *                  If there are multiple instances of sub-container of same
 *                  type then this interface would return the first occurrence
 *                  of it. Client must use MHC_API_SC_GetDataByID() interface
 *                  to get the required instance.
 *
 *                  This is synchronous call and if application container is
 *                  not found or is not acquired then MHC will return
 *                  appropriate return status.
 *
 *                  Notes:
 *                  Client shall use this interface to query application
 *                      container only after the acquired or update
 *                      notification is received from MHC for this session.
 *                  If there are multiple instances of sub-container of same
 *                      type then MHC will return always first occurrence of
 *                      this instances. Client should use
 *                      MHC_API_SC_GetDataByID() interface to get the
 *                      particular instance of sub-container.
 *                  Memory pointed by sc_buffer shall be assigned by client.
 *
 *  \param[in]      session_handle - Handle to session. This identifies the
 *                  application container to be parsed.
 *  \param[in]      sc_type - Sub-container type defined by MH Carousel
 *                  specification.
 *  \param[in]      sc_buffer_length - This is the length of the buffer pointed
 *                  by the sc_buffer parameter. This length should be
 *                  sufficient to hold the complete sub-container data;
 *                  otherwise MHC would throw error status as
 *                  "MHC_API_STATUS_BUFFER_INSUFFICIENT".
 *  \param[out]     sc_buffer - This is a pointer to the memory allocated by
 *                  caller (client) to store sub-container data. MHC will
 *                  search for the sub-container data and copy it to the memory
 *                  pointed by this parameter. This parameter should have
 *                  enough memory to hold the sc_buffer_length of data and this
 *                  length should be sufficient to hold the complete
 *                  sub-container data; otherwise MHC would throw error status
 *                  as "MHC_API_STATUS_BUFFER_INSUFFICIENT".
 * \param[out]      actual_sc_length - This parameter is filled by MHC to the
 *                  actual sub-container length. This parameter shall be set
 *                  even if MHC returns "MHC_API_STATUS_BUFFER_INSUFFICIENT" error.
 *
 *  \return         Returns the status of the request as MHC_API_STATUS.
 *                  Possible values are:
 *                      MHC_API_STATUS_OK - Request executed successfully.
 *                      MHC_API_STATUS_NOT_OK - Unknown error occurred.
 *                      MHC_API_STATUS_MHC_NOT_INITIALIZED - MHC is not
 *                          initialized.
 *                      MHC_API_STATUS_INVALID_HANDLE - Invalid session handle.
 *                      MHC_API_STATUS_INVALID_PARAMETER - One of the parameter
 *                          is invalid.
 *                      MHC_API_STATUS_AC_NOT_ACQUIRED - Application container
 *                          request is scheduled and not acquired yet.
 *                      MHC_API_STATUS_AC_NOT_FOUND - Application container is
 *                          not found for given session.
 *                      MHC_API_STATUS_SC_NOT_FOUND - Requested sub- container
 *                          is not found in the application container.
 *                      MHC_API_STATUS_BUFFER_INSUFFICIENT - Given buffer is
 *                          not enough to hold the complete sub-container data.
 *
 *  \pre            1. MHC is initialized.
 *                  2. Application container is acquired for the given session.
 *
 *  \post           None.
 *
 *****************************************************************************/
 MHC_API_STATUS MHC_API_SC_GetDataByType (
                    MHC_API_HANDLE    session_handle,
                    MHC_API_SC_TYPE   sc_type,
                    uint16_t          sc_buffer_length,
                    uint8_t *         sc_buffer,
                    uint16_t *        actual_sc_length)
{
    MHC_API_STATUS          return_status = MHC_API_STATUS_NOT_OK;
    MHC_INT_MODULE_INFO *   module_info = NULL;

    DIAG_DECLARE_FUNCTION("MHC_API_SC_GetDataByType");
    DIAG_LOG_FN_ENTRY(MHC_TRACE_INFO);

    DIAG_LOG_PARAMS(MHC_TRACE_INFO,(
                  "session_handle : 0x%X sc_type:%d ",
                  session_handle, sc_type));

    MHC_IF_LOCK();
    /* Validate parameters */
    do
    {
        /* Check if MHC is initialized */
        if (!MHC_IS_MHC_INITIATED)
        {
            return_status = MHC_API_STATUS_MHC_NOT_INITIALIZED;
            DIAG_LOG_ERROR(MHC_TRACE_INFO,(
                "MHC IS NOT INITIALIZED"));
            break;
        }

        /* Check if parameter is null */
        if ( (0 == sc_buffer_length) || (NULL == sc_buffer) )
        {
            return_status = MHC_API_STATUS_INVALID_PARAMETER;
            DIAG_LOG_ERROR(MHC_TRACE_INFO,(
                "sc_count is NULL"));
            break;
        }

        /* Check if SC_type is invalid is null */
        if (MHC_API_SC_TYPE_INVALID == sc_type)
        {
            return_status = MHC_API_STATUS_INVALID_PARAMETER;
            DIAG_LOG_ERROR(MHC_TRACE_INFO,(
                "Invalid SC_type"));
            break;
        }

        /*
         * Get module info of AC for this session, all parameter check is
         * done under caller function
         */
        return_status = MHC_SESSION_GetAppContainerModuleInfo(
                            session_handle,
                            &module_info);
        if (MHC_API_STATUS_OK != return_status)
        {
            DIAG_LOG_ERROR(MHC_TRACE_INFO,("MHC_SESSION_GetAppContainerModuleInfo() "
                "failed with return_status: 0x%08X for session handle: 0x%08X",
                return_status, session_handle));
            break;
        }

        /* Get the sc information */
        return_status = MHC_CONTAINER_GetSCDataByType (
                            (uint8_t *)module_info->module_storage_ptr,
                            sc_type,
                            sc_buffer_length,
                            sc_buffer,
                            actual_sc_length);
    } while (false);

    MHC_IF_UNLOCK();
    DIAG_LOG_FN_EXIT(MHC_TRACE_INFO,return_status);
    return (return_status);
}

/******************************************************************************
 *  Function Name : MHC_API_ACBR_GetObjectLength
 *****************************************************************************/
 /*!
 *  \brief          This interface will be used by the client to get the
 *                  length of the binary object present in the binary
 *                  repository sub-container. This can be used by client to
 *                  allocate appropriate memory to store binary objects.
 *
 *                  This interface will only search for a binary object in the
 *                  binary repository sub-container present in the application
 *                  container of the given session.
 *
 *                  This interface will return the length of binary object. The
 *                  terminating condition for the object depends on the type of
 *                  the object. Currently MHC supports only null terminating
 *                  ASCII string objects.
 *
 *                  This is synchronous call and if application container is
 *                  not found or is not acquired then MHC will return
 *                  appropriate return status.
 *
 *                  Notes:
 *                  Client shall use this interface to query application
 *                  container only after the acquired or update notification is
 *                  received from MHC for this session.
 *
 *  \param[in]      session_handle - Handle to session. This identifies the
 *                  application container to be parsed.
 *  \param[in]      offset - Offset in bytes of the data from the start of the
 *                  binary repository sub-container data.
 *  \param[in]      object_type - Type of the binary object. The termination of
 *                  binary data will be depending on the object type.
 *  \param[out]     object_length - Length of the requested object type.
 *
 *  \return         Returns the status of the request as MHC_API_STATUS.
 *                  Possible values are:
 *                      MHC_API_STATUS_OK - Request executed successfully.
 *                      MHC_API_STATUS_NOT_OK - Unknown error occurred.
 *                      MHC_API_STATUS_MHC_NOT_INITIALIZED - MHC is not
 *                          initialized.
 *                      MHC_API_STATUS_INVALID_HANDLE - Invalid session handle.
 *                      MHC_API_STATUS_INVALID_PARAMETER - One of the parameter
 *                          is invalid.
 *                      MHC_API_STATUS_AC_NOT_ACQUIRED - Application container
 *                          request is scheduled and not acquired yet.
 *                      MHC_API_STATUS_AC_NOT_FOUND - Application container is
 *                          not found for given session.
 *
 *  \pre            1. MHC is initialized.
 *                  2. Application container is acquired for the given session.
 *
 *  \post           None.
 *
 *****************************************************************************/
MHC_API_STATUS MHC_API_ACBR_GetObjectLength (
                    MHC_API_HANDLE            session_handle,
                    uint16_t                  offset,
                    MHC_API_BR_OBJECT_TYPE    object_type,
                    uint16_t *                object_length )
{
    MHC_API_STATUS          return_status = MHC_API_STATUS_NOT_OK;
    MHC_INT_MODULE_INFO *   module_info = NULL;

    DIAG_DECLARE_FUNCTION("MHC_API_ACBR_GetObjectLength");
    DIAG_LOG_FN_ENTRY(MHC_TRACE_INFO);

    DIAG_LOG_PARAMS(MHC_TRACE_INFO,(
                    "session_handle : 0x%X object_offset:%d ",
                    session_handle, offset));

    MHC_IF_LOCK();
    /* Validate parameters */
    do
    {
        /* Check if MHC is initialized */
        if (!MHC_IS_MHC_INITIATED)
        {
            return_status = MHC_API_STATUS_MHC_NOT_INITIALIZED;
            DIAG_LOG_ERROR(MHC_TRACE_INFO,(
                "MHC IS NOT INITIALIZED"));
            break;
        }

        /* Check if parameter is null */
        if (NULL == object_length)
        {
            return_status = MHC_API_STATUS_INVALID_PARAMETER;
            DIAG_LOG_ERROR(MHC_TRACE_INFO,(
                "sc_count is NULL"));
            break;
        }

        /*
         * Get module info of AC for this session, all parameter check is
         * done under caller function
         */
        return_status = MHC_SESSION_GetAppContainerModuleInfo(
                            session_handle,
                            &module_info);
        if (MHC_API_STATUS_OK != return_status)
        {
            DIAG_LOG_ERROR(MHC_TRACE_INFO,("MHC_SESSION_GetAppContainerModuleInfo() "
                "failed with return_status: 0x%08X for session handle: 0x%08X",
                return_status, session_handle));
            break;
        }

        /* Get the sc information */
        return_status = MHC_BRSC_GetObjectLength (
                            (uint8_t *)module_info->module_storage_ptr,
                            offset,
                            object_type,
                            object_length );
    } while (false);

    MHC_IF_UNLOCK();
    DIAG_LOG_FN_EXIT(MHC_TRACE_INFO,return_status);
    return (return_status);
}

/******************************************************************************
 *  Function Name : MHC_API_ACBR_GetObjectData
 *****************************************************************************/
 /*!
 *  \brief          This interface will be used by the client to get the
 *                  binary object data present in the binary repository
 *                  sub-container.
 *
 *                  This interface will only search for a binary object in the
 *                  binary repository sub-container present in the application
 *                  container of the given session.
 *
 *                  This interface will return the binary data object. The
 *                  terminating condition for the object depends on the type
 *                  of the object. Currently MHC supports only null terminating
 *                  ASCII string objects.
 *
 *                  This is synchronous call and if application container is
 *                  not found or is not acquired then MHC will return
 *                  appropriate return status.
 *
 *                  Notes:
 *                  Client shall use this interface to query application
 *                      container only after the acquired or update
 *                      notification is received from MHC for this session.
 *                  If the given buffer is not sufficient to hold the complete
 *                      object then MHC will return the partial binary data
 *                      without any error status. Client must check the actual
 *                      object length parameter to check if only partial object
 *                      data was copied.
 *                  Binary repository sub-container present in application
 *                      container can only be parsed by MHC.
 *                  Memory pointed by buffer parameter shall be allocated by the
 *                      client.
 *
 *  \param[in]      session_handle - Handle to session. This identifies the
 *                  application container to be parsed.
 *  \param[in]      offset - Offset in bytes of the data from the start of the
 *                  binary repository sub-container data.
 *  \param[in]      object_type - Type of the binary object. The termination of
 *                  binary data will be depending on the object type.
 *  \param[in]      buffer_length - Length of the buffer pointed by the buffer
 *                  parameter.
 *  \param[out]     buffer - Pointer to store the binary object data. MHC will
 *                  search and copy the requested binary object on to the
 *                  memory pointed by this parameter. MHC will copy till the
 *                  end of the object or buffer_length number of bytes which
 *                  ever comes first.
 *  \param[out]     actual_object_length - MHC will update this parameter to
 *                  return the actual length of the object. This value can be
 *                  different from buffer_length.
 *
 *  \return         Returns the status of the request as MHC_API_STATUS.
 *                  Possible values are:
 *                      MHC_API_STATUS_OK - Request executed successfully.
 *                      MHC_API_STATUS_NOT_OK - Unknown error occurred.
 *                      MHC_API_STATUS_MHC_NOT_INITIALIZED - MHC is not
 *                          initialized.
 *                      MHC_API_STATUS_INVALID_HANDLE - Invalid session handle.
 *                      MHC_API_STATUS_INVALID_PARAMETER - One of the parameter
 *                          is invalid.
 *                      MHC_API_STATUS_AC_NOT_ACQUIRED - Application container
 *                          request is scheduled and not acquired yet.
 *                      MHC_API_STATUS_AC_NOT_FOUND - Application container is
 *                          not found for given session.
 *
 *  \pre            1. MHC is initialized.
 *                  2. Application container is acquired for the given session.
 *
 *  \post           None.
 *
 *****************************************************************************/
MHC_API_STATUS MHC_API_ACBR_GetObjectData (
                    MHC_API_HANDLE                session_handle,
                    uint16_t                      offset,
                    MHC_API_BR_OBJECT_TYPE        object_type,
                    uint16_t                      buffer_length,
                    uint8_t *                     buffer,
                    uint16_t *                    actual_object_length )
{
    MHC_API_STATUS          return_status = MHC_API_STATUS_NOT_OK;
    MHC_INT_MODULE_INFO *   module_info = NULL;

    DIAG_DECLARE_FUNCTION("MHC_API_ACBR_GetObjectData");
    DIAG_LOG_FN_ENTRY(MHC_TRACE_INFO);

    DIAG_LOG_PARAMS(MHC_TRACE_INFO,(
                      "session_handle : 0x%X object_offset:%d "
                      "buffer_length=%d",
                      session_handle,offset,buffer_length));

    MHC_IF_LOCK();
    /* Validate parameters */
    do
    {
        /* Check if MHC is initialized */
        if (!MHC_IS_MHC_INITIATED)
        {
            return_status = MHC_API_STATUS_MHC_NOT_INITIALIZED;
            DIAG_LOG_ERROR(MHC_TRACE_INFO,(
                "MHC IS NOT INITIALIZED"));
            break;
        }

        /* Check if parameter is null */
        if ( (NULL == actual_object_length) || (NULL == buffer) )
        {
            return_status = MHC_API_STATUS_INVALID_PARAMETER;
            DIAG_LOG_ERROR(MHC_TRACE_INFO,(
                "sc_count is NULL"));
            break;
        }

        /*
         * Get module info of AC for this session, all parameter check is
         * done under caller function
         */
        return_status = MHC_SESSION_GetAppContainerModuleInfo(
                            session_handle,
                            &module_info);
        if (MHC_API_STATUS_OK != return_status)
        {
            DIAG_LOG_ERROR(MHC_TRACE_INFO,("MHC_SESSION_GetAppContainerModuleInfo() "
                "failed with return_status: 0x%08X for session handle: 0x%08X",
                return_status, session_handle));
            break;
        }

        /* Get the sc information */
        return_status = MHC_BRSC_GetObjectData(
                            (uint8_t *)module_info->module_storage_ptr,
                            offset,
                            object_type,
                            buffer_length,
                            buffer,
                            actual_object_length );
    } while (false);

    MHC_IF_UNLOCK();
    DIAG_LOG_FN_EXIT(MHC_TRACE_INFO,return_status);
    return (return_status);
}

/******************************************************************************
 *  Function Name : MHC_API_ACNM_GetModuleCount
 *****************************************************************************/
 /*!
 *  \brief          This interface will provide the number of named modules
 *                  present in the named module list sub-container of the
 *                  application container. This shall be used by client to
 *                  allocate appropriate memory to store module information.
 *
 *                  This interface will only search for the modules in the
 *                  named module list sub-container present in the application
 *                  container of the given session.
 *
 *                  This interface will return the number of modules found in
 *                  the named module list sub-container of the application
 *                  container.
 *
 *                  This is synchronous call and if application container is
 *                  not found or is not acquired then MHC will return
 *                  appropriate return status.
 *
 *                  Notes:
 *                  Client shall use this interface to query application
 *                      container only after the acquired or update
 *                      notification is received from MHC for this session.
 *
 *  \param[in]      session_handle - Handle to session. This identifies the
 *                  application container to be parsed.
 *  \param[out]     module_count - This parameter will be filled by MHC to the
 *                  number of modules found in the named modules list
 *                  sub-container.
 *
 *  \return         Returns the status of the request as MHC_API_STATUS.
 *                  Possible values are:
 *                      MHC_API_STATUS_OK - Request executed successfully.
 *                      MHC_API_STATUS_NOT_OK - Unknown error occurred.
 *                      MHC_API_STATUS_MHC_NOT_INITIALIZED - MHC is not
 *                          initialized.
 *                      MHC_API_STATUS_INVALID_HANDLE - Invalid session handle.
 *                      MHC_API_STATUS_INVALID_PARAMETER - One of the parameter
 *                          is invalid.
 *                      MHC_API_STATUS_AC_NOT_ACQUIRED - Application container
 *                          request is scheduled and not acquired yet.
 *                      MHC_API_STATUS_AC_NOT_FOUND - Application container is
 *                          not found for given session.
 *
 *  \pre            1. MHC is initialized.
 *                  2. Application container is acquired for the given session.
 *
 *  \post           None.
 *
 *****************************************************************************/
MHC_API_STATUS MHC_API_ACNM_GetModuleCount (
                    MHC_API_HANDLE  session_handle,
                    uint16_t *      module_count )
{
    MHC_API_STATUS          return_status = MHC_API_STATUS_NOT_OK;
    MHC_INT_MODULE_INFO *   module_info = NULL;

    DIAG_DECLARE_FUNCTION("MHC_API_ACNM_GetModuleCount");
    DIAG_LOG_FN_ENTRY(MHC_TRACE_INFO);

    DIAG_LOG_PARAMS(MHC_TRACE_INFO,("session_handle : 0x%X ",session_handle));

    MHC_IF_LOCK();
    /* Validate parameters */
    do
    {
        /* Check if MHC is initialized */
        if (!MHC_IS_MHC_INITIATED)
        {
            return_status = MHC_API_STATUS_MHC_NOT_INITIALIZED;
            DIAG_LOG_ERROR(MHC_TRACE_INFO,(
                "MHC IS NOT INITIALIZED"));
            break;
        }

        /* Check if parameter is null */
        if (NULL == module_count)
        {
            return_status = MHC_API_STATUS_INVALID_PARAMETER;
            DIAG_LOG_ERROR(MHC_TRACE_INFO,(
                "sc_count is NULL"));
            break;
        }

        /*
         * Get module info of AC for this session, all parameter check is
         * done under caller function
         */
        return_status = MHC_SESSION_GetAppContainerModuleInfo(
                            session_handle,
                            &module_info);
        if (MHC_API_STATUS_OK != return_status)
        {
            DIAG_LOG_ERROR(MHC_TRACE_INFO,("MHC_SESSION_GetAppContainerModuleInfo() "
                "failed with return_status: 0x%08X for session handle: 0x%08X",
                return_status, session_handle));
            break;
        }

        /* Get the sc information */
        return_status = MHC_NMSC_GetModuleCount(
                            (uint8_t *)module_info->module_storage_ptr,
                            module_count );
    } while (false);

    MHC_IF_UNLOCK();
    DIAG_LOG_FN_EXIT(MHC_TRACE_INFO,return_status);
    return (return_status);
}

/******************************************************************************
 *  Function Name : MHC_API_ACNM_GetModuleInfoByIndex
 *****************************************************************************/
 /*!
 *  \brief          The client can get the required module information from
 *                  named module list sub-container based on the module index
 *                  and count. Module index is zero based value with in named
 *                  module list sub-container. Client shall allocate sufficient
 *                  memory to store the requested number of module information.
 *
 *                  This interface will only search for the modules in the
 *                  named module list sub-container present in the application
 *                  container of the given session.
 *
 *                  This interface will return the module information for the
 *                  given module index.  MHC will try to get module_count
 *                  number of modules starting from module_start_index. Module
 *                  index is the zero based value.
 *
 *                  This is synchronous call and if application container is
 *                  not found or is not acquired then MHC will return
 *                  appropriate return status.
 *
 *                  Notes:
 *                  Client shall use this interface to query application
 *                      container only after the acquired or update
 *                      notification is received from MHC for this session.
 *                  Client shall allocate sufficient memory to store the
 *                      requested number of module information
 *
 *
 *  \param[in]      session_handle - Handle to session. This identifies the
 *                  application container to be parsed.
 *  \param[in]      module_start_index - Start index of the module.
 *  \param[in]      module_info_count - This the maximum number of module
 *                  requested by the caller (client). Caller should make sure
 *                  that enough memory is allocated to store module_count number
 *                  of module information's.
 *  \param[out]     module_info - This should be the pointer to memory
 *                  allocated by client to store the module information. It
 *                  shall have enough memory to hold module_count number of
 *                  module information's.
 *  \param[out]     total_module_info - This will set to the total number of
 *                  module information's available in the named module
 *                  sub-container.
 *
 *  \return         Returns the status of the request as MHC_API_STATUS.
 *                  Possible values are:
 *                      MHC_API_STATUS_OK - Request executed successfully.
 *                      MHC_API_STATUS_NOT_OK - Unknown error occurred.
 *                      MHC_API_STATUS_MHC_NOT_INITIALIZED - MHC is not
 *                          initialized.
 *                      MHC_API_STATUS_INVALID_HANDLE - Invalid session handle.
 *                      MHC_API_STATUS_INVALID_PARAMETER - One of the parameter
 *                          is invalid.
 *                      MHC_API_STATUS_AC_NOT_ACQUIRED - Application container
 *                          request is scheduled and not acquired yet.
 *                      MHC_API_STATUS_AC_NOT_FOUND - Application container is
 *                          not found for given session.
 *
 *  \pre            1. MHC is initialized.
 *                  2. Application container is acquired for the given session.
 *
 *  \post           None.
 *
 *****************************************************************************/
MHC_API_STATUS MHC_API_ACNM_GetModuleInfoByIndex (
                    MHC_API_HANDLE                session_handle,
                    uint16_t                      module_start_index,
                    uint16_t                      module_info_count,
                    MHC_API_NM_MODULE_INFO *      module_info,
                    uint16_t *                    total_module_info)
{
    MHC_API_STATUS          return_status = MHC_API_STATUS_NOT_OK;
    MHC_INT_MODULE_INFO *   mod_info = NULL;

    DIAG_DECLARE_FUNCTION("MHC_API_ACNM_GetModuleInfoByIndex");
    DIAG_LOG_FN_ENTRY(MHC_TRACE_INFO);

    DIAG_LOG_PARAMS(MHC_TRACE_INFO,(
           "session_handle : 0x%X module_count:%d"
           "module_start_index:%d",
           session_handle, module_info_count, module_start_index));

    MHC_IF_LOCK();
    /* Validate parameters */
    do
    {
        /* Check if MHC is initialized */
        if (!MHC_IS_MHC_INITIATED)
        {
            return_status = MHC_API_STATUS_MHC_NOT_INITIALIZED;
            DIAG_LOG_ERROR(MHC_TRACE_INFO,("MHC IS NOT INITIALIZED"));
            break;
        }

        /* Check if parameter is null */
        if ( (0 == module_info_count) || (NULL == module_info) )
        {
            return_status = MHC_API_STATUS_INVALID_PARAMETER;
            DIAG_LOG_ERROR(MHC_TRACE_INFO,("module_count is NULL"));
            break;
        }

        /*
         * Get module info of AC for this session, all parameter check is
         * done under caller function
         */
        return_status = MHC_SESSION_GetAppContainerModuleInfo(
                            session_handle,
                            &mod_info);
        if (MHC_API_STATUS_OK != return_status)
        {
            DIAG_LOG_ERROR(MHC_TRACE_INFO,("MHC_SESSION_GetAppContainerModuleInfo() "
                "failed with return_status: 0x%08X for session handle: 0x%08X",
                return_status, session_handle));
            break;
        }

        /* Get the sc information */
        return_status = MHC_NMSC_GetModuleInfoByIndex(
                            (uint8_t *)mod_info->module_storage_ptr,
                            module_start_index,
                            module_info_count,
                            module_info,
                            total_module_info );
    } while (false);

    MHC_IF_UNLOCK();
    DIAG_LOG_FN_EXIT(MHC_TRACE_INFO,return_status);
    return (return_status);
}

/******************************************************************************
 *  Function Name : MHC_API_ACNM_OpenModuleByName
 *****************************************************************************/
 /*!
 *  \brief          This new interface will allow client to acquire/open module
 *                  based on module name. This is asynchronous call that would
 *                  inform client about module data through client registered
 *                  callback function.
 *
 *                  For acquiring a new module, client has to provide a module
 *                  handle value set to null and other relevant details like
 *                  module name, storage type and storage data. Upon success,
 *                  MHC shall set module handle to a valid value and places a
 *                  request to acquire module data from stream.
 *
 *                  For opening an acquired module using handle, client has to
 *                  provide a valid module handle and other module information
 *                  is ignored by the MHC. Upon success, MHC would post an event
 *                  with current module data.
 *
 *                  For opening an acquired module using module information,
 *                  client has to provide all the relevant details and module
 *                  handle value set to null. Upon success, MHC will set module
 *                  handle to a valid value (same as actual module handle) and
 *                  would post an event with current module data.
 *
 *                  If the requested module data is already cached client will
 *                  get notification immediately upon the request. Otherwise
 *                  MHC will place request to acquire the module data from
 *                  stream.
 *
 *                  This interface will only search for the named module in the
 *                  named module list sub-container present in the application
 *                  container of the given session.
 *
 *                  If application container is not found or is not acquired
 *                  then MHC will return appropriate return status.
 *
 *                  It shall notify client via listener once the module is
 *                  collected/timed out along with module handle and data
 *                  information for the module. The module will be in open
 *                  state once acquired.
 *
 *                  If the module is timed out, module information shall be
 *                  deleted from MHC and a notification shall be sent to client
 *                  via listener.
 *
 *                  This is asynchronous call and will post
 *                  "MHC_API_EVENT_MODULE_OPENED" or
 *                  "MHC_API_EVENT_MODULE_TIMEOUT" or
 *                  "MHC_API_EVENT_MODULE_ACQUISITION_FAILED" events to the
 *                  client via listener.
 *
 *                  Once the open module request is successfully and client
 *                  receives "MHC_API_EVENT_MODULE_OPENED" event from MHC, it
 *                  can open the module any number of time with the valid
 *                  handle. All open request should be followed by a closed
 *                  request once the data read is complete.
 *
 *                  For a module whose data is acquired by MHC, every open
 *                  request will post a "MHC_API_EVENT_MODULE_OPENED" event to
 *                  the client with valid data information.
 *
 *                  Notes:
 *                  Client shall use this interface to query application
 *                      container only after the acquired or update
 *                      notification is received from MHC for this session.
 *                  Module name should be a null terminating ASCII string.
 *                  Module name should match with module name provided in the
 *                      named module list sub-container.
 *                  If module to file was requested then client shall read the
 *                      file only after receiving "MHC_API_EVENT_MODULE_OPENED"
 *                      events.
 *                  If module to file was requested then upon
 *                      "MHC_API_EVENT_MODULE_TIMEOUT" event client shall
 *                      delete the file, if it was created. MHC may only close
 *                      the file, if it was opened.
 *                  Even on STB reset, it is the responsibility of client to
 *                      delete all the previously collected file (partially /
 *                      fully) as MHC does not have any persistence storage
 *                      about the module / file state.
 *                  It is expected that the client shall registered a valid
 *                      listener before this call. Otherwise no notification
 *                      will be sent to client.
 *                  Module handle parameter cannot be null, but the value
 *                      pointed by it can be null i.e., *module_handle can be
 *                      null.
 *
 *  \param[in]      session_handle - Handle to session. This identifies the
 *                  application container to be parsed.
 *  \param[in/out]  module_handle - This is in/out parameter. If it points to
 *                  null value (*module_handle is equal to null) then MHC will
 *                  return a valid handle completing the open request. If it is
 *                  a non-zero value then MHC will try to open the module
 *                  (again) with given handle.
 *  \param[in]      module_name - Name of the module in named module list
 *                  sub-container.
 *  \param[in]      storage_type - This enumeration defines the storage type
 *                  of the module.
 *  \param[in]      storage_data - This void * value will be used based on the
 *                  storage type. If module is stored in a file then this must
 *                  point to the file path and in case of module to memory it
 *                  must be set to null.
 *
 *                  If storage type is MHC_API_MODULE_STORAGE_TYPE_CLIENT_MEMORY
 *                  then storage_data is expected to be a pointer to
 *                  MHC_API_CLIENT_MEMORY
 *
 *  \return         Returns the status of the request as MHC_API_STATUS.
 *                  Possible values are:
 *                      MHC_API_STATUS_OK - Request executed successfully.
 *                      MHC_API_STATUS_NOT_OK - Unknown error occurred.
 *                      MHC_API_STATUS_MHC_NOT_INITIALIZED - MHC is not
 *                          initialized.
 *                      MHC_API_STATUS_INVALID_HANDLE - Invalid session handle.
 *                      MHC_API_STATUS_INVALID_PARAMETER - One of the parameter
 *                          is invalid.
 *                      MHC_API_STATUS_MODULE_MAX_MODULES_CREATED - Maximum
 *                          modules supported by the MHC are already created.
 *                      MHC_API_STATUS_AC_NOT_ACQUIRED - Application container
 *                          request is scheduled and not acquired yet.
 *                      MHC_API_STATUS_AC_NOT_FOUND - Application container is
 *                          not found for given session.
 *
 *  \pre            1. MHC is initialized.
 *                  2. Application container is acquired for the given session.
 *
 *  \post           None.
 *
 *****************************************************************************/
MHC_API_STATUS MHC_API_ACNM_OpenModuleByName(
                MHC_API_HANDLE                session_handle,
                MHC_API_HANDLE *              module_handle,
                uint8_t *                     module_name,
                MHC_API_MODULE_STORAGE_TYPE   storage_type,
                MHC_API_TAG                   storage_data)
{
    MHC_API_STATUS          return_status = MHC_API_STATUS_NOT_OK;
    MHC_INT_MODULE_INFO *   ac_module_info = NULL;
    MHC_INT_MODULE_INFO *   module_info = NULL;
    uint16_t                module_name_length;

    DIAG_DECLARE_FUNCTION("MHC_API_ACNM_OpenModuleByName");
    DIAG_LOG_FN_ENTRY(MHC_TRACE_INFO);

    DIAG_LOG_PARAMS(MHC_TRACE_INFO,
            ("session_handle: 0x%X storage_type= %d module_name= %s",
            session_handle, storage_type, module_name));

    MHC_IF_LOCK();
    /* Validate parameters */
    do
    {
        /* Check if MHC is initialized */
        if (!MHC_IS_MHC_INITIATED)
        {
            return_status = MHC_API_STATUS_MHC_NOT_INITIALIZED;
            DIAG_LOG_ERROR(MHC_TRACE_INFO,(
                "MHC IS NOT INITIALIZED"));
            break;
        }

        /* Check if parameter is null */
        if (NULL == module_name)
        {
            return_status = MHC_API_STATUS_INVALID_PARAMETER;
            DIAG_LOG_ERROR(MHC_TRACE_INFO,(
                "Invalid Parameters"));
            break;
        }

        /* Check for storage type */
        if ( (MHC_API_MODULE_STORAGE_TYPE_START == storage_type) ||
             (MHC_API_MODULE_STORAGE_TYPE_END == storage_type) )
        {
            return_status = MHC_API_STATUS_INVALID_PARAMETER;
            DIAG_LOG_ERROR(MHC_TRACE_INFO,("Invalid storage_type: %d", storage_type));
            break;
        }
        if ( ( (MHC_API_MODULE_STORAGE_TYPE_BFS == storage_type) ||
               (MHC_API_MODULE_STORAGE_TYPE_HDD == storage_type) ||
               (MHC_API_MODULE_STORAGE_TYPE_POSIX == storage_type)) &&
             (NULL == storage_data) )
        {
            return_status = MHC_API_STATUS_INVALID_PARAMETER;
            DIAG_LOG_ERROR(MHC_TRACE_INFO,("Invalid storage_data"));
            break;
        }

        /*
         * Get module info of AC for this session, all parameter check is
         * done under caller function
         */
        return_status = MHC_SESSION_GetAppContainerModuleInfo(
                            session_handle,
                            &ac_module_info);
        if (MHC_API_STATUS_OK != return_status)
        {
            DIAG_LOG_ERROR(MHC_TRACE_INFO,("MHC_SESSION_GetAppContainerModuleInfo() "
                "failed with return_status: 0x%08X for session handle: 0x%08X",
                return_status, session_handle));
            break;
        }

        return_status = MHC_NM_OpenModuleByName(
                            (uint8_t *)ac_module_info->module_storage_ptr,
                            session_handle,
                            module_name,
                            storage_type,
                            storage_data,
                            module_handle,
                            ac_module_info->version);
        if (MHC_API_STATUS_OK != return_status)
        {
            DIAG_LOG_ERROR(MHC_TRACE_INFO,("MHC_NM_OpenModuleByName() failed"));
            break;
        }

        module_info = MHC_MODULE_GetModuleInfo(*module_handle);
        if (NULL == module_info)
        {
            DIAG_LOG_ERROR(MHC_TRACE_INFO,(
                "Module_info is NULL"));
            break;
        }
        else
        {
            /* Client calls this interface for two purpose-
             1. To open fresh new module (which doesn't exist in MHC list)
             2. To get module info after acquiring the module.
             So need to Free module name memory */
            if (module_info->module_name != NULL)
            {
                MHC_MEM_POOL_FreeMemory((void *)module_info->module_name);
                module_info->module_name = NULL;
            }

            /* Store module name */
            module_name_length = (uint16_t)strlen((char *)module_name);
            if (module_name_length != 0u)
            {
                if (MHC_API_STATUS_OK == MHC_MEM_POOL_AllocateMemory((module_name_length + 1),
                                                                  (void **)&module_info->module_name))
                {
                    strcpy((char *)module_info->module_name, (char *)module_name);
                    module_info->module_name[module_name_length] = '\0';
                }
                else
                {
                    DIAG_LOG_ERROR(MHC_TRACE_INFO,
                            ("Failed to allocate memory for module name"));
                }
            }
        }

    } while (false);

    MHC_IF_UNLOCK();
    DIAG_LOG_FN_EXIT(MHC_TRACE_INFO,return_status);
    return (return_status);
}

/******************************************************************************
 *  Function Name : MHC_API_ACNM_OpenModuleByIndex
 *****************************************************************************/
 /*!
 *  \brief          This new interface will allow client to acquire/open module
 *                  based on module index. This is asynchronous call that would
 *                  inform client about module data through client registered
 *                  callback function.
 *
 *                  For acquiring a new module, client has to provide a module
 *                  handle value set to null and other relevant details like
 *                  module index, storage type and storage data. Upon success,
 *                  MHC shall set module handle to a valid value and places a
 *                  request to acquire module data from stream.
 *
 *                  For opening an acquired module using handle, client has to
 *                  provide a valid module handle and other module information
 *                  is ignored by the MHC. Upon success, MHC would post an event
 *                  with current module data.
 *
 *                  For opening an acquired module using module information,
 *                  client has to provide all the relevant details and module
 *                  handle value set to null. Upon success, MHC will set module
 *                  handle to a valid value (same as actual module handle) and
 *                  would post an event with current module data.
 *
 *                  If the requested module data is already cached client will
 *                  get notification immediately upon the request. Otherwise
 *                  MHC will place request to acquire the module data from
 *                  stream.
 *
 *                  This interface will only search for the named module in the
 *                  named module list sub-container present in the application
 *                  container of the given session.
 *
 *                  If application container is not found or is not acquired
 *                  then MHC will return appropriate return status.
 *
 *                  It shall notify client via listener once the module is
 *                  collected/timed out along with module handle and data
 *                  information for the module. The module will be in open
 *                  state once acquired.
 *
 *                  If the module is timed out, module information shall be
 *                  deleted from MHC and a notification shall be sent to client
 *                  via listener.
 *
 *                  This is asynchronous call and will post
 *                  "MHC_API_EVENT_MODULE_OPENED" or
 *                  "MHC_API_EVENT_MODULE_TIMEOUT" or
 *                  "MHC_API_EVENT_MODULE_ACQUISITION_FAILED" events to the
 *                  client via listener.
 *
 *                  Once the open module request is successfully and client
 *                  receives "MHC_API_EVENT_MODULE_OPENED" event from MHC, it
 *                  can open the module any number of time with the valid
 *                  handle. All the open request should be followed by a closed
 *                  request once the data read is complete.
 *
 *                  For a module whose data is acquired by MHC, every open
 *                  request will post a "MHC_API_EVENT_MODULE_OPENED" event to
 *                  the client with valid data information.
 *
 *                  Notes:
 *                  Client shall use this interface to query application
 *                      container only after the acquired or update
 *                      notification is received from MHC for this session.
 *                  Module index is zero based index of the module with in
 *                      named module list sub-container.
 *                  If module to file was requested then client shall read the
 *                      file only after receiving "MHC_API_EVENT_MODULE_OPENED"
 *                      events.
 *                  If module to file was requested then upon
 *                      "MHC_API_EVENT_MODULE_TIMEOUT" event client shall
 *                      delete the file, if it was created. MHC may only close
 *                      the file, if it was opened.
 *                  Even on STB reset, it is the responsibility of client to
 *                      delete all the previously collected file (partially /
 *                      fully) as MHC does not have any persistence storage
 *                      about the module / file state.
 *                  It is expected that the client shall registered a valid
 *                      listener before this call. Otherwise no notification
 *                      will be sent to client.
 *                  Module handle parameter cannot be null, but the value
 *                      pointed by it can be null i.e., *module_handle can be
 *                      null.
 *
 *  \param[in]      session_handle - Handle to session. This identifies the
 *                  application container to be parsed.
 *  \param[in/out]  module_handle - This is in/out parameter. If it points to
 *                  null value (*module_handle is equal to null) then MHC will
 *                  return a valid handle completing the open request. If it is
 *                  a non-zero value then MHC will try to open the module
 *                  (again) with given handle.
 *  \param[in]      module_index - Module index of the module in named module
 *                  list sub-container. This is a zero based value.
 *  \param[in]      storage_type - This enumeration defines the storage type
 *                  of the module.
 *  \param[in]      storage_data - This void * value will be used based on the
 *                  storage type. If module is stored in a file then this must
 *                  point to the file path and in case of module to memory it
 *                  must be set to null.
 *
 *                  If storage type is MHC_API_MODULE_STORAGE_TYPE_CLIENT_MEMORY
 *                  then storage_data is expected to be a pointer to
 *                  MHC_API_CLIENT_MEMORY
 *
 *  \return         Returns the status of the request as MHC_API_STATUS.
 *                  Possible values are:
 *                      MHC_API_STATUS_OK - Request executed successfully.
 *                      MHC_API_STATUS_NOT_OK - Unknown error occurred.
 *                      MHC_API_STATUS_MHC_NOT_INITIALIZED - MHC is not
 *                          initialized.
 *                      MHC_API_STATUS_INVALID_HANDLE - Invalid session handle.
 *                      MHC_API_STATUS_INVALID_PARAMETER - One of the parameter
 *                          is invalid.
 *                      MHC_API_STATUS_MODULE_MAX_MODULES_CREATED - Maximum
 *                          modules supported by the MHC are already created.
 *                      MHC_API_STATUS_AC_NOT_ACQUIRED - Application container
 *                          request is scheduled and not acquired yet.
 *                      MHC_API_STATUS_AC_NOT_FOUND - Application container is
 *                          not found for given session.
 *
 *  \pre            1. MHC is initialized.
 *                  2. Application container is acquired for the given session.
 *
 *  \post           None.
 *
 *****************************************************************************/
MHC_API_STATUS MHC_API_ACNM_OpenModuleByIndex(
                MHC_API_HANDLE                session_handle,
                MHC_API_HANDLE *              module_handle,
                uint16_t                      module_index,
                MHC_API_MODULE_STORAGE_TYPE   storage_type,
                MHC_API_TAG                   storage_data )
{
    MHC_API_STATUS          return_status = MHC_API_STATUS_NOT_OK;
    MHC_INT_MODULE_INFO *   module_info = NULL;

    DIAG_DECLARE_FUNCTION("MHC_API_ACNM_OpenModuleByIndex");
    DIAG_LOG_FN_ENTRY(MHC_TRACE_INFO);

    DIAG_LOG_PARAMS(MHC_TRACE_INFO,(
            "Input Params: session_hdl: 0x%X storage_type: %d module_index: %d",
                      session_handle, storage_type, module_index));

    MHC_IF_LOCK();
    /* Validate parameters */
    do
    {
        /* Check if MHC is initialized */
        if (!MHC_IS_MHC_INITIATED)
        {
            return_status = MHC_API_STATUS_MHC_NOT_INITIALIZED;
            DIAG_LOG_ERROR(MHC_TRACE_INFO,(
                "MHC IS NOT INITIALIZED"));
            break;
        }

        /*
         * Get module info of AC for this session, all parameter check is
         * done under caller function
         */
        return_status = MHC_SESSION_GetAppContainerModuleInfo(
                            session_handle,
                            &module_info);
        if (MHC_API_STATUS_OK != return_status)
        {
            DIAG_LOG_ERROR(MHC_TRACE_INFO,("MHC_SESSION_GetAppContainerModuleInfo() "
                "failed with return_status: 0x%08X for session handle: 0x%08X",
                return_status, session_handle));
            break;
        }

        return_status = MHC_NM_OpenModuleByIndex (
                            (uint8_t *)module_info->module_storage_ptr,
                            session_handle,
                            module_index,
                            storage_type,
                            storage_data,
                            module_handle,
                            module_info->ac_version);
    } while (false);

    MHC_IF_UNLOCK();
    DIAG_LOG_FN_EXIT(MHC_TRACE_INFO,return_status);
    return (return_status);
}

/******************************************************************************
 *  Function Name : MHC_API_ACNM_GetExtraModuleInfoByName
 *****************************************************************************/
 /*!
 *  \brief          This interface will allow client to enquire about the
 *                  extra module information (MHC_API_EXTRA_MODULE_INFO).
 *
 *                  Notes:
 *                  Client shall use this interface to query application
 *                      container only after the acquired or update
 *                      notification is received from MHC for this session.
 *
 *  \param[in]      session_handle - Handle to session. This identifies the
 *                  application container to be parsed.
 *  \param[in]      module_handle - This is reserved for future use. But client
 *                  should initialize this value with MHC_API_INVALID_HANDLE.
 *                  (To avoid problems happen for current clients when MHC uses this field in future)
 *  \param[in]      module_name - Pointer to the NULL terminated name of the
 *                  module in named module list sub-container.
 *  \param[in]      extra_module_info_type - Type of the extra module info which
 *                  is required.
 *  \param[out]     extra_module_info - This should be the pointer to memory
 *                  allocated by client to store the module information.
 *
 *  \return         Returns the status of the request as MHC_API_STATUS.
 *                  Possible values are:
 *                      MHC_API_STATUS_OK - Request executed successfully.
 *                      MHC_API_STATUS_NOT_OK - Unknown error occurred.
 *                      MHC_API_STATUS_MHC_NOT_INITIALIZED - MHC is not
 *                          initialized.
 *                      MHC_API_STATUS_INVALID_HANDLE - Invalid session handle.
 *                      MHC_API_STATUS_INVALID_PARAMETER - One of the parameter
 *                          is invalid.
 *                      MHC_API_STATUS_AC_NOT_ACQUIRED - Application container
 *                          request is scheduled and not acquired yet.
 *                      MHC_API_STATUS_AC_NOT_FOUND - Application container is
 *                          not found for given session.
 *                      MHC_API_STATUS_SC_NOT_FOUND - Sub-container of given
 *                          type is not found in the application container.
 *
 *  \pre            1. MHC is initialized.
 *                  2. Application container is acquired for the given session.
 *
 *  \post           None.
 *
 *****************************************************************************/
/* ULive00877273 */
MHC_API_STATUS MHC_API_ACNM_GetExtraModuleInfoByName (
                    MHC_API_HANDLE                  session_handle,
                    MHC_API_HANDLE                  module_handle,
                    uint8_t *                       module_name,
                    MHC_API_EXTRA_MODULE_INFO_TYPE  extra_module_info_type,
                    MHC_API_EXTRA_MODULE_INFO *     extra_module_info )
{
    MHC_API_STATUS          return_status = MHC_API_STATUS_NOT_OK;
    MHC_API_NM_MODULE_INFO  nm_module_info;
    MHC_COMPRESSED_SC_INFO  compressed_module_info = {0};
    MHC_INT_MODULE_INFO *   app_module_info = NULL;
    uint8_t *               compressed_sc_data = NULL;
    uint16_t                compressed_sc_length = 0;

    DIAG_DECLARE_FUNCTION("MHC_API_ACNM_GetExtraModuleInfoByName");
    DIAG_LOG_FN_ENTRY(MHC_TRACE_INFO);

    DIAG_LOG_PARAMS(MHC_TRACE_INFO,
            ("session_handle: 0x%X module_handle: 0x%X module_name: %s",
            session_handle, module_handle, module_name));

    MHC_IF_LOCK();
    /* Validate parameters */
    do
    {
        /* Check if MHC is initialized */
        if (!MHC_IS_MHC_INITIATED)
        {
            return_status = MHC_API_STATUS_MHC_NOT_INITIALIZED;
            DIAG_LOG_ERROR(MHC_TRACE_INFO,(
                "MHC IS NOT INITIALIZED"));
            break;
        }

        if (session_handle == MHC_API_INVALID_HANDLE)
        {
            return_status = MHC_API_STATUS_INVALID_HANDLE;
            DIAG_LOG_ERROR(MHC_TRACE_INFO,
                    ("Invalid parameter session_handle: 0x%x module_handle: 0x%x",
                    session_handle, module_handle));
            break;
        }

        /* Check if parameter is null */
        if ((module_handle != MHC_API_INVALID_HANDLE) ||
            (NULL == module_name) ||
            (NULL == extra_module_info) ||
            (MHC_API_EXTRA_MODULE_INFO_TYPE_START == extra_module_info_type) ||
             (MHC_API_EXTRA_MODULE_INFO_TYPE_END == extra_module_info_type))
        {
            return_status = MHC_API_STATUS_INVALID_PARAMETER;
            DIAG_LOG_ERROR(MHC_TRACE_INFO,("Invalid parameter "
                "module_name : %s extra_module_info : "
                "%p extra_module_info_type : %d",
                module_name, extra_module_info, extra_module_info_type));
            break;
        }

        /*
         * Get module info of AC for this session, all parameter check is
         * done under caller function
         */
        return_status = MHC_SESSION_GetAppContainerModuleInfo(
                            session_handle,
                            &app_module_info);
        if (MHC_API_STATUS_OK != return_status)
        {
            DIAG_LOG_ERROR(MHC_TRACE_INFO,("MHC_SESSION_GetAppContainerModuleInfo() "
                "failed with return_status: 0x%08X for session handle: 0x%08X",
                return_status, session_handle));
            break;
        }

        return_status = MHC_ACNM_GetModuleInfoByName(
                            (uint8_t *)app_module_info->module_storage_ptr,
                            module_name,
                            &nm_module_info);
        if (MHC_API_STATUS_OK != return_status)
        {
            return_status = MHC_API_STATUS_INVALID_PARAMETER;
            DIAG_LOG_ERROR(MHC_TRACE_INFO,("MHC_ACNM_GetModuleInfoByName() "
                "failed with return_status: 0x%08X for module_name: %s",
                return_status, module_name));
            break;
        }

        switch (extra_module_info_type)
        {
            case MHC_API_EXTRA_MODULE_INFO_TYPE_UNCOMPRESSED_SIZE:
            {
                return_status = MHC_CONTAINER_GetSCDataPtrByType(
                                    (uint8_t *)app_module_info->module_storage_ptr,
                                    MHC_API_SC_TYPE_COMPRESSED, /* Named_modules_sc */
                                    &compressed_sc_length,
                                    &compressed_sc_data );
                if (MHC_API_STATUS_OK != return_status)
                {
                    return_status = MHC_API_STATUS_NOT_OK;
                    DIAG_LOG_ERROR(MHC_TRACE_INFO,("MHC_CONTAINER_GetSCDataPtrByType() "
                        "failed with return_status: 0x%08X for MHC_API_SC_TYPE_COMPRESSED",
                        return_status, module_name));
                    break;
                }

                return_status = MHC_ACNM_GetCompressedModuleInfo(
                                                    compressed_sc_data,
                                                    nm_module_info.module_id,
                                                    &compressed_module_info);
                if (MHC_API_STATUS_OK != return_status)
                {
                    return_status = MHC_API_STATUS_NOT_OK;
                    extra_module_info->uncompressed_size.msb = 0;
                    extra_module_info->uncompressed_size.lsb = 0;
                    DIAG_LOG_ERROR(MHC_TRACE_INFO,("MHC_ACNM_GetCompressedModuleInfo failed "
                                    "for module name : %s module id : 0x%x",
                                    module_name, nm_module_info.module_id));
                    break;
                }
                extra_module_info->uncompressed_size.msb = compressed_module_info.uncompressed_size.msb;
                extra_module_info->uncompressed_size.lsb = compressed_module_info.uncompressed_size.lsb;
                break;
            }

            default:
            {
                return_status = MHC_API_STATUS_NOT_OK;
                break;
            }
        }
    } while (false);

    MHC_IF_UNLOCK();
    DIAG_LOG_FN_EXIT(MHC_TRACE_INFO,return_status);
    return (return_status);
}

/******************************************************************************
 *  Function Name : MHC_ACNM_GetModuleInfoByName
 *****************************************************************************/
 /*!
 *  \brief          Gets the module_info for the specified name and places
 *
 *  \param[in]      container_data - Pointer to container data.
 *  \param[in]      module_name - module name.
 *  \param[out]     module_info - named module information.
 *
 *  \return         MHC_API_STATUS
 *
 *****************************************************************************/
/* ULive00877918 */
MHC_API_STATUS MHC_ACNM_GetModuleInfoByName(
                        uint8_t *                   container_data,
                        uint8_t *                   module_name,
                        MHC_API_NM_MODULE_INFO *    module_info )
{
    MHC_API_STATUS            return_status = MHC_API_STATUS_NOT_OK;
    uint16_t                  module_count;
    uint16_t                  mod_index;
    uint16_t                  mod_required;
    uint16_t                  total_module_info;

    DIAG_DECLARE_FUNCTION("MHC_ACNM_GetModuleInfoByName");
    DIAG_LOG_FN_ENTRY(MHC_TRACE_INFO);

    DIAG_LOG_NMSC(MHC_TRACE_INFO,("module_name : %s", module_name));
    do
    {
        return_status = MHC_NMSC_GetModuleCount(container_data, &module_count);
        if(MHC_API_STATUS_OK != return_status)
        {
            break;
        }
        for (mod_index = 0; mod_index < module_count; mod_index++)
        {
            mod_required = 1;
            return_status = MHC_NMSC_GetModuleInfoByIndex(
                                    container_data,
                                    mod_index,
                                    mod_required,
                                    module_info,
                                    &total_module_info);
            if(MHC_API_STATUS_OK != return_status)
            {
                return_status = MHC_API_STATUS_NOT_OK;
                break;
            }

            if(strcmp(
                (const char*)(module_info->name),
                (const char*)module_name) == 0)
            {
                break;
            }
            else
            {
                return_status = MHC_API_STATUS_NOT_OK;
            }
        }
    } while(false);

    DIAG_LOG_FN_EXIT(MHC_TRACE_INFO,return_status);
    return(return_status);
}

/******************************************************************************
 *  Function Name : MHC_NMSC_GetModuleInfoByIndex
 *****************************************************************************/
 /*!
 *  \brief          Provides the modulesinfo from the given named module list
 *                  sub-container data.
 *
 *  \param[in]      container_data - Pointer to container data.
 *  \param[in]      module_start_index - Module start index (it is zero based
 *                  value).
 *  \param[in/out]  module_count - [in] Number of modules required, [out]
 *                  number of module info copied by MHC.
 *  \param[out]     module_info - Module info structures filled by MHC, memory
 *                  should be allocated by caller.
 *
 *  \return         MHC_API_STATUS_OK, MHC_API_STATUS_NOT_OK
 *
 *****************************************************************************/
static MHC_API_STATUS MHC_NMSC_GetModuleInfoByIndex (
                            uint8_t *                     container_data,
                            uint16_t                      module_start_index,
                            uint16_t                      module_count,
                            MHC_API_NM_MODULE_INFO *      module_info,
                            uint16_t *                    total_module_info)
{
    MHC_API_STATUS          return_status = MHC_API_STATUS_NOT_OK;
    MHC_COMPRESSED_SC_INFO  compressed_module_info;
    uint8_t *               nmsc_data = NULL;
    uint8_t *               brsc_data = NULL;
    uint8_t *               cmsc_data = NULL;
    uint32_t                mantissa = 0;
    uint32_t                exponent = 0;
    uint16_t                nmsc_length = 0;
    uint16_t                brsc_length = 0;
    uint16_t                cmsc_length = 0;
    uint16_t                total_modules = 0;
    uint16_t                module_copied = 0;
    uint16_t                bits_processed = 0;
    uint16_t                mod_index = 0;
    uint8_t                 reciever_byte_length = 0;
    uint8_t                 loop_index = 0;
    uint8_t                 is_compressed = 0;

    DIAG_DECLARE_FUNCTION("MHC_NMSC_GetModuleInfoByIndex");
    DIAG_LOG_FN_ENTRY(MHC_TRACE_INFO);

    /* Validate the parameters */
    do
    {
        /* Get named module sc */
        return_status = MHC_CONTAINER_GetSCDataPtrByType (
                            container_data,
                            MHC_API_SC_TYPE_NAMED_MODULES, /* Named_modules_sc */
                            &nmsc_length,
                            &nmsc_data );

        if (MHC_API_STATUS_OK != return_status)
        {
            break;
        }

        /* Get the binary repository sc */
        return_status = MHC_CONTAINER_GetSCDataPtrByType (
                            container_data,
                            MHC_API_SC_TYPE_BINARY_REPOSITORY, /* binary_repository_sc */
                            &brsc_length,
                            &brsc_data );

        if (MHC_API_STATUS_OK != return_status)
        {
            break;
        }

        /* ULive00877273 */
        /* Get the compressed modules sc */
        /* No harm. If none of the modules are compressed, this sc is not required */
        (void) MHC_CONTAINER_GetSCDataPtrByType (
                            container_data,
                            MHC_API_SC_TYPE_COMPRESSED, /* compressed_modules_sc */
                            &cmsc_length,
                            &cmsc_data );

        /* As per MHC Spec
         * receiver_bitmask_length - 2 bits
         * reserved - 6 bits
         * num_records - 16 bits
         */
        bits_processed = 0;
        reciever_byte_length = MHC_RetrieveByteBitsFromData(
                                    nmsc_data,
                                    &bits_processed,
                                    2);
        (void)MHC_RetrieveByteBitsFromData(nmsc_data, &bits_processed, 6);

        /* Get the total modules */
        total_modules = MHC_RetrieveShortFromData(nmsc_data, &bits_processed);

        /*
         * Check if module start index is >= total modules or module count >
         * total modules
         */
        if (module_start_index >= total_modules)
        {
            module_count = 0;
            return_status = MHC_API_STATUS_INVALID_PARAMETER;
            break;
        }

        bits_processed += (uint16_t)(module_start_index *
             (MHC_NAMED_MODULE_SC_MODULE_INFO_BITS +
             (reciever_byte_length * MHC_BITS_IN_BYTE)));

        /* Loop through the module list to get the module details */
        for (   mod_index = module_start_index, module_copied = 0;
                mod_index < total_modules;
                mod_index++)
        {
            /* Extract complete module detail */
            module_info[module_copied].name_offset =
                MHC_RetrieveShortFromData(nmsc_data, &bits_processed);

            (void)MHC_BRSC_GetObjectData(
                        container_data, /* brsc_data */
                        module_info[module_copied].name_offset, /* brsc_length */
                        MHC_API_BR_OBJECT_TYPE_ASCII_NULL_TERM,
                        MHC_API_MAX_STRING_LENGTH,
                        &module_info[module_copied].name[0],
                        &(module_info[module_copied].name_length));

            module_info[module_copied].mime_type_offset =
                MHC_RetrieveShortFromData(nmsc_data, &bits_processed);

            (void)MHC_BRSC_GetObjectData(
                        container_data,
                        module_info[module_copied].mime_type_offset,
                        MHC_API_BR_OBJECT_TYPE_ASCII_NULL_TERM,
                        MHC_API_MAX_STRING_LENGTH,
                        &module_info[module_copied].mime_type[0],
                        &(module_info[module_copied].mime_type_length));

            module_info[module_copied].module_id =
                MHC_RetrieveShortFromData(nmsc_data, &bits_processed);

            /* CQ 1002928: Need to read only 5bit version */
            module_info[module_copied].version =
                ((MHC_RetrieveByteFromData(nmsc_data, &bits_processed)) & 0x1F);

            module_info[module_copied].size.msb =
                MHC_RetrieveByteFromData(nmsc_data, &bits_processed);

            module_info[module_copied].size.lsb =
                ( ( MHC_RetrieveShortFromData (
                            nmsc_data,
                            &bits_processed) << 12 ) |
                    MHC_RetrieveShortBitsFromData (
                            nmsc_data,
                            &bits_processed, 12 ) );

            /* ULive00877273
             * Spec update : 3 bits reserved + 1 bit compressed flag.
             * Compression field is moved to compressed modules sc.
             */
            (void)MHC_RetrieveByteBitsFromData(nmsc_data, &bits_processed, 3);
            is_compressed = MHC_RetrieveByteBitsFromData(nmsc_data, &bits_processed, 1);
            module_info[module_copied].compression = MHC_API_MODULE_COMPRESSION_NO;
            if (is_compressed)
            {
                if (cmsc_data != NULL)
                {
                    MHC_ACNM_GetCompressedModuleInfo(cmsc_data,
                                                    module_info[module_copied].module_id,
                                                    &compressed_module_info);

                    module_info[module_copied].compression =
                           MHC_Compression_LocalMapping(compressed_module_info.module_compression);
                }
                else
                {
                    DIAG_LOG_ERROR(MHC_TRACE_INFO,(
                            "module is flaged as compressed but compressed sc is not available"));
                }
            }

            mantissa = MHC_RetrieveByteBitsFromData(
                                nmsc_data,
                                &bits_processed,
                                4);
            exponent = MHC_RetrieveByteBitsFromData(
                                nmsc_data,
                                &bits_processed,
                                4);
            module_info[module_copied].total_timeout_in_ms =
                (MHC_GetTimeoutFromMantissaExponent(mantissa, exponent) *
                 MHC_MS_PER_SEC);

            mantissa = MHC_RetrieveByteBitsFromData(
                                nmsc_data,
                                &bits_processed,
                                4);
            exponent = MHC_RetrieveByteBitsFromData(
                                nmsc_data,
                                &bits_processed,
                                4);
            module_info[module_copied].section_period_in_ms =
                (MHC_GetTimeoutFromMantissaExponent(mantissa, exponent) *
                 MHC_MS_PER_SEC);

            module_info[module_copied].receiver_mask_length = reciever_byte_length;
            for (loop_index = 0; loop_index < reciever_byte_length; loop_index++)
            {
                module_info[module_copied].receiver_bitmask_bytes[loop_index] =
                    MHC_RetrieveByteFromData(nmsc_data, &bits_processed);
            }

            /* Increment the module count and check if limit is reached */
            module_copied++;
            if (module_copied == module_count)
            {
                break;
            }
        }

        /* Update actual module copied */
        *total_module_info = module_copied;
        return_status = MHC_API_STATUS_OK;
    } while ( false );

    DIAG_LOG_NMSC(MHC_TRACE_INFO,(
            "module_count= %d modulename= %s module_id= %d return_status= 0x%X",
            module_count, module_info->name, module_info->module_id,
            return_status));

    DIAG_LOG_FN_EXIT(MHC_TRACE_INFO,return_status);

    return (return_status);
}

/******************************************************************************
 *  Function Name : MHC_NMSC_GetModuleCount
 *****************************************************************************/
 /*!
 *  \brief          Provides the module count for the given named module list
 *                  sub-container data.
 *
 *  \param[in]      container_data - Pointer to container data.
 *  \param[out]     module_count - Module count.
 *
 *  \return         MHC_API_STATUS_OK, MHC_API_STATUS_NOT_OK
 *
 *****************************************************************************/
static MHC_API_STATUS MHC_NMSC_GetModuleCount (
                            uint8_t *     container_data,
                            uint16_t *    module_count )
{
    MHC_API_STATUS    return_status;
    uint8_t *         nmsc_data;
    uint16_t          nmsc_length;
    uint16_t          bits_processed;

    DIAG_DECLARE_FUNCTION("MHC_NMSC_GetModuleCount");
    DIAG_LOG_FN_ENTRY(MHC_TRACE_INFO);

    /* Get named module sc */
    return_status = MHC_CONTAINER_GetSCDataPtrByType(
                        container_data,
                        MHC_API_SC_TYPE_NAMED_MODULES, /* Named_modules_sc */
                        &nmsc_length,
                        &nmsc_data );
    if (MHC_API_STATUS_OK == return_status)
    {
         /* As per MHC Spec
         * receiver_bitmask_length - 2 bits
         * reserved - 6 bits
         * num_records - 16 bits
         */
        bits_processed = 0;
        MHC_RetrieveByteFromData(nmsc_data, &bits_processed);

        *module_count = MHC_RetrieveShortFromData(nmsc_data, &bits_processed);

        return_status = MHC_API_STATUS_OK;
    }
    else
    {
        *module_count = 0;
    }

    DIAG_LOG_NMSC(MHC_TRACE_INFO,("module_count= %d", *module_count));
    DIAG_LOG_FN_EXIT(MHC_TRACE_INFO,return_status);
    return (return_status);
}

/******************************************************************************
 *  Function Name : MHC_BRSC_GetObjectData
 *****************************************************************************/
 /*!
 *  \brief          Provides the objects data from the binary repository sc.
 *
 *  \param[in]      container_data - Pointer to container data.
 *  \param[in]      object_offset - Object offset with in binary repository sc.
 *  \param[in]      object_type - Object type.
 *  \param[in]      buffer_length - Length of the buffer provided by caller.
 *  \param[out]     buffer - Pointer to buffer to store object data.
 *  \param[out]     actual_object_length - Actual length of the object.
 *
 *  \return         MHC_API_STATUS_OK, MHC_API_STATUS_NOT_OK
 *
 *****************************************************************************/
static MHC_API_STATUS MHC_BRSC_GetObjectData (
                            uint8_t *                 container_data,
                            uint16_t                  object_offset,
                            MHC_API_BR_OBJECT_TYPE    object_type,
                            uint16_t                  buffer_length,
                            uint8_t *                 buffer,
                            uint16_t *                actual_object_length )
{
    MHC_API_STATUS    return_status = MHC_API_STATUS_OK;
    uint8_t *         brsc_data = NULL;
    uint16_t          brsc_length = 0;
    uint16_t          br_index;

    DIAG_DECLARE_FUNCTION("MHC_BRSC_GetObjectData");
    DIAG_LOG_FN_ENTRY(MHC_TRACE_INFO);

    do
    {
        /* Get the binary repository sc */
        return_status = MHC_CONTAINER_GetSCDataPtrByType (
                            container_data,
                            MHC_API_SC_TYPE_BINARY_REPOSITORY, /* binary_repository_sc */
                            &brsc_length,
                            &brsc_data );

        if (MHC_API_STATUS_OK != return_status)
        {
            break;
        }

        /* Check if offset is greater than length */
        if (object_offset >= brsc_length)
        {
            return_status = MHC_API_STATUS_INVALID_PARAMETER;
            break;
        }

        /* Check the type of objects */
        if (MHC_API_BR_OBJECT_TYPE_ASCII_NULL_TERM == object_type)
        {
            /* ASCII null terminating string */
            *actual_object_length = 1;

            for (br_index = object_offset; br_index < brsc_length; br_index++)
            {
                if (brsc_data[br_index] != '\0')
                {
                    (*actual_object_length)++;
                }
                else
                {
                    break;
                }
            }

            if (*actual_object_length == 1)
            {
                return_status = MHC_API_STATUS_INVALID_PARAMETER;
            }
            else
            {
                /* Copy the object based on minimum length */
                if (*actual_object_length <= buffer_length)
                {
                    memcpy( buffer,
                            &brsc_data[object_offset],
                            *actual_object_length);
                }
                else
                {
                    memcpy( buffer,
                            &brsc_data[object_offset],
                            buffer_length - 1);
                    buffer[buffer_length - 1] = '\0';
                }
            }
        }
        else
        {
            return_status = MHC_API_STATUS_INVALID_PARAMETER;
        }
    } while (false);

    DIAG_LOG_NMSC(MHC_TRACE_INFO,("object_offset: %d buffer_length: %d "
        "actual_object_length: %d buffer: %s",
        object_offset, buffer_length, *actual_object_length, buffer));

    DIAG_LOG_FN_EXIT(MHC_TRACE_INFO,return_status);
    return (return_status);
}

/******************************************************************************
 *  Function Name : MHC_BRSC_GetObjectLength
 *****************************************************************************/
 /*!
 *  \brief          Provides the objects length from the binary repository sc.
 *
 *  \param[in]      container_data - Pointer to container data.
 *  \param[in]      object_offset - Object offset with in binary repository sc.
 *  \param[in]      object_type - Object type.
 *  \param[out]     object_length - Object length return by this function.
 *
 *  \return         MHC_API_STATUS_OK, MHC_API_STATUS_NOT_OK
 *
 *****************************************************************************/
static MHC_API_STATUS MHC_BRSC_GetObjectLength (
                            uint8_t *                 container_data,
                            uint16_t                  object_offset,
                            MHC_API_BR_OBJECT_TYPE    object_type,
                            uint16_t *                object_length )
{
    MHC_API_STATUS    return_status = MHC_API_STATUS_OK;
    uint8_t *         brsc_data = NULL;
    uint16_t          brsc_length = 0;
    uint16_t          br_index;

    DIAG_DECLARE_FUNCTION("MHC_BRSC_GetObjectLength");
    DIAG_LOG_FN_ENTRY(MHC_TRACE_INFO);

    do
    {
        /* Get the binary repository sc */
        return_status = MHC_CONTAINER_GetSCDataPtrByType (
                            container_data,
                            MHC_API_SC_TYPE_BINARY_REPOSITORY, /* binary_repository_sc */
                            &brsc_length,
                            &brsc_data );
        if (MHC_API_STATUS_OK != return_status)
        {
            break;
        }

        /* Check if offset is greater than length */
        if (object_offset >= brsc_length)
        {
            return_status = MHC_API_STATUS_INVALID_PARAMETER;
            break;
        }

        /* Check the type of objects */
        if (MHC_API_BR_OBJECT_TYPE_ASCII_NULL_TERM == object_type)
        {
            /* ASCII null terminating string */
            *object_length = 1;
            for (br_index = object_offset; br_index < brsc_length; br_index++)
            {
                if (brsc_data[br_index] != '\0')
                {
                    (*object_length)++;
                }
                else
                {
                    break;
                }
            }

            if (*object_length == 1)
            {
                return_status = MHC_API_STATUS_INVALID_PARAMETER;
            }
        }
        else
        {
            return_status = MHC_API_STATUS_INVALID_PARAMETER;
        }
    } while (false);

    DIAG_LOG_NMSC(MHC_TRACE_INFO,("object_length= %d", *object_length));

    DIAG_LOG_FN_EXIT(MHC_TRACE_INFO,return_status);
    return (return_status);
}

/******************************************************************************
 *  Function Name : MHC_CONTAINER_GetSCDataByType
 *****************************************************************************/
 /*!
 *  \brief          Get the sc data from the given container data and sc id.
 *
 *  \param[in]      container_data - Pointer to container data.
 *  \param[in]      sc_type - Sub-container type.
 *  \param[in/out]  sc_buffer_length - [in] buffer length, [out] actual sc
 *                  length.
 *  \param[out]     sc_buffer - Buffer to copy sc data (Raw).
 *
 *  \return         MHC_API_STATUS_OK, MHC_API_STATUS_NOT_OK
 *
 *****************************************************************************/
MHC_API_STATUS MHC_CONTAINER_GetSCDataByType (
                            uint8_t *             container_data,
                            MHC_API_SC_TYPE       sc_type,
                            uint16_t              sc_buffer_length,
                            uint8_t *             sc_buffer,
                            uint16_t *            actual_sc_length)
{
    MHC_API_STATUS    return_status = MHC_API_STATUS_SC_NOT_FOUND;
    uint16_t          bits_processed;
    uint16_t          sc_offset;
    uint16_t          sc_length;
    MHC_API_SC_TYPE   temp_sc_type;
    uint8_t *         data;
    uint8_t           sc_index;

    DIAG_DECLARE_FUNCTION("MHC_CONTAINER_GetSCDataByType");
    DIAG_LOG_FN_ENTRY(MHC_TRACE_INFO);

    /* Assign the container data to temporary variable */
    data = container_data;

    /* As per MHC Spec
     *      container_syntax    - 8 bits
     *      num_subcontainers   - 8 bits
     *
     * Increment data to point to the first entry of sub-container.
     */
    bits_processed = 16;

    /* We need to loop through and extract offset based on sc ID */
    for (sc_index = 0; sc_index < container_data[1]; sc_index++)
    {
        /* As per MHC Spec
         *      subcontainer_type       - 8 bits
         *      subcontainer_id         - 16 bits
         *      subcontainer_offset     - 16 bits
         *      subcontainer_length     - 16 bits
         */
        temp_sc_type = (MHC_API_SC_TYPE)MHC_RetrieveByteFromData(
                            data,
                            &bits_processed );

        /* Check if sc type matches */
        if (temp_sc_type == sc_type)
        {
            /* Skip ID field */
            bits_processed += 16;

            /* Extract offset and length of sc */
            sc_offset = MHC_RetrieveShortFromData (
                                data,
                                &bits_processed);
            sc_length = MHC_RetrieveShortFromData (
                            data,
                            &bits_processed);

            /* Check if length is enough to copy sc data */
             DIAG_LOG_NMSC(MHC_TRACE_INFO,(
                    "sc_buffer_length= %d actual_sc_length= %d sc_length= %d",
                    sc_buffer_length,*actual_sc_length,sc_length ));
            if (sc_length > sc_buffer_length)
            {
                return_status = MHC_API_STATUS_BUFFER_INSUFFICIENT;
                break;
            }
            else
            {
                /* Copy the sub-container data based on offset and length */
                memcpy(sc_buffer, (container_data + sc_offset), sc_length);

                /* Update the sc length and status */
                *actual_sc_length = sc_length;
                return_status = MHC_API_STATUS_OK;
                break;
            }
        }
        else
        {
            /* Jump to next entry, 6 Bytes as per MHC Spec */
            bits_processed  += 3 * MHC_BITS_IN_SHORT;
        }
    }
    DIAG_LOG_NMSC(MHC_TRACE_INFO,(
            "sc_buffer_length= %d actual_sc_length= %d  return_status:%x",
            sc_buffer_length,*actual_sc_length,return_status));

    DIAG_LOG_FN_EXIT(MHC_TRACE_INFO,return_status);
    return (return_status);
}

/******************************************************************************
 *  Function Name : MHC_CONTAINER_GetSCDataPtrByType
 *****************************************************************************/
 /*!
 *  \brief          Get the sc data pointer from the given container data.
 *
 *  \param[in]      container_data - Pointer to container data.
 *  \param[in]      sc_type - Sub-container type.
 *  \param[in/out]  sc_length - [in] buffer length, [out] actual sc
 *                  length.
 *  \param[out]     sc_data - Buffer to copy sc data (Raw).
 *
 *  \return         MHC_API_STATUS_OK, MHC_API_STATUS_NOT_OK
 *
 *****************************************************************************/
MHC_API_STATUS MHC_CONTAINER_GetSCDataPtrByType (
                            uint8_t *             container_data,
                            MHC_API_SC_TYPE       sc_type,
                            uint16_t *            sc_length,
                            uint8_t**             sc_data )
{
    MHC_API_STATUS    return_status = MHC_API_STATUS_SC_NOT_FOUND;
    uint16_t          bits_processed = 0;
    uint16_t          sc_offset;
    MHC_API_SC_TYPE   temp_sc_type;
    uint8_t *         data;
    uint8_t           sc_index;
    uint8_t           num_subcontainers;


    DIAG_DECLARE_FUNCTION("MHC_CONTAINER_GetSCDataPtrByType");
    DIAG_LOG_FN_ENTRY(MHC_TRACE_INFO);

    /* Assign the container data to temporary variable */
    data = container_data;

    /* As per MHC Spec
     *      container_syntax    - 8 bits
     *      num_subcontainers   - 8 bits
     *
     * Increment data to point to the first entry of sub-container.
     */

    bits_processed = 8;

    num_subcontainers = MHC_RetrieveByteFromData (
                            data,
                            &bits_processed );

    /* We need to loop through and extract offset based on sc ID */
    for (sc_index = 0; sc_index < num_subcontainers; sc_index++)
    {
        /* As per MHC Spec
         *      subcontainer_type       - 8 bits
         *      subcontainer_id         - 16 bits
         *      subcontainer_offset     - 16 bits
         *      subcontainer_length     - 16 bits
         */
        temp_sc_type = (MHC_API_SC_TYPE)MHC_RetrieveByteFromData (
                            data,
                            &bits_processed );

        /* Check if sc type matches */
        if (temp_sc_type == sc_type)
        {
            /* Skip ID field */
            bits_processed += 16;

            /* Extract offset and length of sc */
            sc_offset = MHC_RetrieveShortFromData (
                                data,
                                &bits_processed);

            *sc_length = MHC_RetrieveShortFromData (
                            data,
                            &bits_processed);

            *sc_data = container_data + sc_offset;

            /* Update the status */
            return_status = MHC_API_STATUS_OK;
            break;
        }
        else
        {
            /* Jump to next entry, 6 Bytes as per MHC Spec */
            bits_processed  += 3 * MHC_BITS_IN_SHORT;
        }
    }

    DIAG_LOG_NMSC(MHC_TRACE_INFO,("sc_length: %d", *sc_length));

    DIAG_LOG_FN_EXIT(MHC_TRACE_INFO,return_status);
    return (return_status);
}

/******************************************************************************
 *  Function Name : MHC_CONTAINER_GetSCDataById
 *****************************************************************************/
 /*!
 *  \brief          Get the sc data from the given container data and sc id.
 *
 *  \param[in]      container_data - Pointer to container data.
 *  \param[in]      sc_id - Sub-container ID.
 *  \param[in]      sc_buffer_length - [in] buffer length,
 *  \param[out]     sc_buffer - Buffer to copy sc data (Raw).
 *  \param[out]     actual sc length.
 *
 *  \return         MHC_API_STATUS_OK, MHC_API_STATUS_NOT_OK
 *
 *****************************************************************************/
static MHC_API_STATUS MHC_CONTAINER_GetSCDataById (
                            uint8_t *             container_data,
                            uint16_t              sc_id,
                            uint16_t              sc_buffer_length,
                            uint8_t *             sc_buffer,
                            uint16_t *            actual_sc_length)
{
    MHC_API_STATUS    return_status = MHC_API_STATUS_SC_NOT_FOUND;
    uint16_t          bits_processed;
    uint16_t          sc_offset;
    uint16_t          sc_length;
    uint16_t          temp_sc_id;
    uint8_t *         data;
    uint8_t           sc_index;

    DIAG_DECLARE_FUNCTION("MHC_CONTAINER_GetSCDataById");
    DIAG_LOG_FN_ENTRY(MHC_TRACE_INFO);

    /* Assign the container data to temporary variable */
    data = container_data;

    /* As per MHC Spec
     *      container_syntax    - 8 bits
     *      num_subcontainers   - 8 bits
     *
     * Increment data to point to the first entry of sub-container.
     */

    bits_processed = MHC_BITS_IN_SHORT;

    /* We need to loop through and extract offset based on sc ID */
    for (sc_index = 0; sc_index < container_data[1]; sc_index++)
    {
        /* As per MHC Spec
         *      subcontainer_type       - 8 bits
         *      subcontainer_id         - 16 bits
         *      subcontainer_offset     - 16 bits
         *      subcontainer_length     - 16 bits
         */
        /* Skip type byte */
          bits_processed += MHC_BITS_IN_BYTE;

        /* Extract sc ID */
        temp_sc_id = MHC_RetrieveShortFromData (
                        data,
                        &bits_processed);
        /* Check if sc ID matches */
        if (temp_sc_id == sc_id)
        {
            /* Extract offset and length of sc */
            sc_offset = MHC_RetrieveShortFromData (
                                data,
                                &bits_processed);
            sc_length = MHC_RetrieveShortFromData (
                            data,
                            &bits_processed);

            /* Check if length is enough to copy sc data */
            if (sc_length > sc_buffer_length)
            {
                return_status = MHC_API_STATUS_BUFFER_INSUFFICIENT;

                DIAG_LOG_NMSC(MHC_TRACE_INFO,(
                    "sc_buffer_length: %d sc_length: %d return_status: 0x%08x",
                    sc_buffer_length, sc_length, return_status));
                break;
            }
            else
            {
                /* Copy the sub-container data based on offset and length */
                memcpy(sc_buffer, (container_data + sc_offset), sc_length);

                /* Update the sc length and status */
                *actual_sc_length = sc_length;
                return_status = MHC_API_STATUS_OK;
                break;
            }
        }
        else
        {
            /* Jump to next entry, 4 Bytes as per MHC Spec */
            bits_processed  += 2 * MHC_BITS_IN_SHORT;
        }
    }

    DIAG_LOG_NMSC(MHC_TRACE_INFO,(
        "sc_buffer_length: %d actual_sc_length: %d sc_id: %d return_status: 0x%08x",
        sc_buffer_length, *actual_sc_length, sc_id, return_status));
    DIAG_LOG_FN_EXIT(MHC_TRACE_INFO,return_status);
    return (return_status);
}

/******************************************************************************
 *  Function Name : MHC_CONTAINER_GetSCInfo
 *****************************************************************************/
 /*!
 *  \brief          Provides the sub-container information for the given
 *                  container data.
 *
 *  \param[in]      container_data - Pointer to container data.
 *  \param[in]      sc_type - Sub-container type.
 *  \param[in]      sc_count - [in] Request sc count .
 *  \param[out]     sc_info - Request sc info.
 *  \param[out]     total_sc_info - actual copied
 *
 *  \return         MHC_API_STATUS_OK, MHC_API_STATUS_NOT_OK
 *
 *****************************************************************************/
static MHC_API_STATUS MHC_CONTAINER_GetSCInfo (
                        uint8_t *             container_data,
                        MHC_API_SC_TYPE       sc_type,
                        uint16_t              sc_count,
                        MHC_API_SC_INFO *     sc_info,
                        uint16_t *            total_sc_info)
{
    MHC_API_STATUS    return_status = MHC_API_STATUS_OK;
    uint16_t          bits_processed = 0;
    uint8_t *         data;
    uint8_t           sc_index;
    uint8_t           count;
    MHC_API_SC_TYPE   new_sc_type;

    DIAG_DECLARE_FUNCTION("MHC_CONTAINER_GetSCInfo");
    DIAG_LOG_FN_ENTRY(MHC_TRACE_INFO);

    /* Assign the container data to temporary variable */
    data = container_data;

    /* As per MHC Spec
     *      container_syntax    - 8 bits
     *      num_subcontainers   - 8 bits
     *
     * Increment data to point to the first entry of sub-container.
     */
      bits_processed = 16;

    /* Make count to zero */
    count = 0;

    /* We need to loop through and store info based on sc type */
    for (sc_index = 0; sc_index < container_data[1]; sc_index++)
    {
        /* As per MHC Spec
         *      subcontainer_type       - 8 bits
         *      subcontainer_id         - 16 bits
         *      subcontainer_offset     - 16 bits
         *      subcontainer_length     - 16 bits
         */
        /* Check if sc type matches and type is not invalid */
        new_sc_type = (MHC_API_SC_TYPE)MHC_RetrieveByteFromData (
                                            data,
                                            &bits_processed);

        if ( (MHC_API_SC_TYPE_INVALID == sc_type) || (new_sc_type == sc_type))
        {
            /* Copy the data */
            sc_info[count].type = (uint8_t)new_sc_type;
            sc_info[count].id = MHC_RetrieveShortFromData (
                                            data,
                                            &bits_processed);
            sc_info[count].offset = MHC_RetrieveShortFromData (
                                            data,
                                            &bits_processed);
            sc_info[count].length = MHC_RetrieveShortFromData (
                                            data,
                                            &bits_processed);
            count++;

            /* Stop if we have copied sc_count number of sub-containers */
            if (sc_count == count)
            {
                break;
            }
        }
        else
        {
            /* Jump to next entry, 7 Bytes as per MHC Spec */
            bits_processed  += (3 * MHC_BITS_IN_SHORT);
        }
    }
    /* Update the actual number of sub-containers copied */
    *total_sc_info = count;

    /* Check if atleast one SC is found */
    if (*total_sc_info == 0)
    {
        return_status = MHC_API_STATUS_SC_NOT_FOUND;
    }

    DIAG_LOG_NMSC(MHC_TRACE_INFO,("sc_type: %d, sc_count: %d", sc_type, *total_sc_info));

    DIAG_LOG_FN_EXIT(MHC_TRACE_INFO,return_status);
    return (return_status);
}

/******************************************************************************
 *  Function Name : MHC_CONTAINER_GetSCCount
 *****************************************************************************/
 /*!
 *  \brief          Provides the sub-container count for the given container
 *                  data.
 *
 *  \param[in]      container_data - Pointer to container data.
 *  \param[in]      sc_type - Sub-container type.
 *  \param[out]     sc_count - sc count.
 *
 *  \return         MHC_API_STATUS_OK, MHC_API_STATUS_NOT_OK
 *
 *****************************************************************************/
static MHC_API_STATUS MHC_CONTAINER_GetSCCount (
                            uint8_t *          container_data,
                            MHC_API_SC_TYPE    sc_type,
                            uint8_t *          sc_count )
{
    MHC_API_STATUS    return_status = MHC_API_STATUS_OK;
    uint8_t *         data;
    uint8_t           sc_index;

    DIAG_DECLARE_FUNCTION("MHC_CONTAINER_GetSCCount");
    DIAG_LOG_FN_ENTRY(MHC_TRACE_INFO);

    /* As per MHC Spec
     *      container_syntax    - 8 bits
     *      num_subcontainers   - 8 bits
     */
    if (sc_type == MHC_API_SC_TYPE_INVALID)
    {
        *sc_count = container_data[1];
    }
    else
    {
        /* Assign the container data to temporary variable */
        data = container_data;

        /* Increment data to point to the first entry of sub-container.
         *  One byte for container_syntax and other for num_subcontainers.
         */
        data += 2;

        /* Make count to zero */
        *sc_count = 0;

        /* We need to loop through and count only given sc types */
        for (sc_index = 0; sc_index < container_data[1]; sc_index++)
        {
            /* As per MHC Spec
             *      subcontainer_type       - 8 bits
             *      subcontainer_id         - 16 bits
             *      subcontainer_offset     - 16 bits
             *      subcontainer_length     - 16 bits
             */
            /* Check if sc type matches */
            if (*data == (uint8_t)sc_type)
            {
                (*sc_count)++;
            }

            /* Jump to next entry, 7 Bytes as per MHC Spec */
            data += 7;
        }
    }

    /* Check if atleast one SC is found */
    if (*sc_count == 0)
    {
        return_status = MHC_API_STATUS_SC_NOT_FOUND;
    }

    DIAG_LOG_NMSC(MHC_TRACE_INFO,("sc_type: %d sc_count: %d", sc_type, *sc_count));

    DIAG_LOG_FN_EXIT(MHC_TRACE_INFO,return_status);
    return (return_status);
}

/******************************************************************************
 *  Function Name : MHC_NM_OpenModuleByName
 *****************************************************************************/
 /*!
 *  \brief          Gets the module_info for the specified name and places
 *                  the open module request
 *
 *
 *  \return         MHC_API_STATUS_OK, MHC_API_STATUS_NOT_OK
 *
 *****************************************************************************/
static MHC_API_STATUS MHC_NM_OpenModuleByName (
                        uint8_t *                     container_data,
                        MHC_API_HANDLE                session_handle,
                        uint8_t *                     module_name,
                        MHC_API_MODULE_STORAGE_TYPE   storage_type,
                        MHC_API_TAG                   storage_pointer,
                        MHC_API_HANDLE *              module_handle,
                        uint8_t                       ac_version)
{
    MHC_API_STATUS            return_status = MHC_API_STATUS_NOT_OK;
    MHC_API_NM_MODULE_INFO    nm_module_info;
    MHC_API_MODULE_INFO       new_module_info;
    MHC_INT_SESSION_INFO *    session_info = NULL;

    DIAG_DECLARE_FUNCTION("MHC_NM_OpenModuleByName");
    DIAG_LOG_FN_ENTRY(MHC_TRACE_INFO);

    DIAG_LOG_PARAMS(MHC_TRACE_INFO,("session_handle= 0x%X",session_handle));
    do
    {
        /* ULive00877918 */
        return_status = MHC_ACNM_GetModuleInfoByName(
                                container_data,
                                module_name,
                                &nm_module_info);
        if(MHC_API_STATUS_OK != return_status)
        {
            break;
        }

        new_module_info.module_id            = nm_module_info.module_id;
        new_module_info.size                 = nm_module_info.size;
        new_module_info.total_timeout_in_ms  = nm_module_info.total_timeout_in_ms;
        new_module_info.section_timeout_in_ms= nm_module_info.section_period_in_ms;
        new_module_info.storage_type         = storage_type;
        new_module_info.block_size           = 0; /* reset value */

        session_info = MHC_SESSION_GetSessionInfo(
                                    session_handle,
                                    MHC_SESSION_STATE_INVALID);

        /*  CQ: 1269943: update block size which is cached in session info */
        if( 0 != session_info->block_size)
        {
            new_module_info.block_size = session_info->block_size;
        }

        /* ULive00773654 - client memory support */
        if(MHC_API_MODULE_STORAGE_TYPE_CLIENT_MEMORY == storage_type)
        {
            new_module_info.storage.client_memory =
                                    (MHC_API_CLIENT_MEMORY *)storage_pointer;
        }
        else if(MHC_API_MODULE_STORAGE_TYPE_RAM != storage_type)
        {
            new_module_info.storage.file_path =
                                    (uint8_t*)storage_pointer;
        }

        return_status = MHC_MODULE_OpenModule(
                                session_handle,
                                module_handle,
                                &new_module_info,
                                0,
                                ac_version);
    } while(false);

    DIAG_LOG_INFO(MHC_TRACE_INFO,(
            "module_name= %s module_handle= 0x%X",
            module_name, *module_handle));

    DIAG_LOG_FN_EXIT(MHC_TRACE_INFO,return_status);
    return(return_status);
}

/******************************************************************************
 *  Function Name : MHC_NM_OpenModuleByIndex
 *****************************************************************************/
 /*!
 *  \brief          Gets the module_ifo for the specified index and places
 *                  the open module request
 *
 *
 *  \return         MHC_API_STATUS_OK, MHC_API_STATUS_NOT_OK
 *
 *****************************************************************************/
static MHC_API_STATUS MHC_NM_OpenModuleByIndex (
                        uint8_t *                     container_data,
                        MHC_API_HANDLE                session_handle,
                        uint16_t                      module_index,
                        MHC_API_MODULE_STORAGE_TYPE   storage_type,
                        MHC_API_TAG                   storage_pointer,
                        MHC_API_HANDLE *              module_handle,
                        uint8_t                       ac_version)
{
    uint16_t                  mod_required;
    uint16_t                  total_module_info;
    MHC_API_STATUS            return_status = MHC_API_STATUS_NOT_OK;
    MHC_API_NM_MODULE_INFO    nm_module_info;
    MHC_API_MODULE_INFO       new_module_info;
    MHC_INT_SESSION_INFO *    session_info = NULL;
    MHC_INT_MODULE_INFO *     module_int_info = NULL;
    uint16_t                  module_name_length;

    DIAG_DECLARE_FUNCTION("MHC_NM_OpenModuleByIndex");
    DIAG_LOG_FN_ENTRY(MHC_TRACE_INFO);

    DIAG_LOG_PARAMS(MHC_TRACE_INFO,("session_handle= 0x%X",session_handle));

    do
    {
        mod_required = 1;
        return_status = MHC_NMSC_GetModuleInfoByIndex(container_data,
                                module_index, mod_required, &nm_module_info,
                                &total_module_info);
        if(MHC_API_STATUS_OK != return_status)
        {
            break;
        }

        new_module_info.module_id            = nm_module_info.module_id;
        new_module_info.size                 = nm_module_info.size;
        new_module_info.total_timeout_in_ms  = nm_module_info.total_timeout_in_ms;
        new_module_info.section_timeout_in_ms= nm_module_info.section_period_in_ms;
        new_module_info.storage_type         = storage_type;
        new_module_info.block_size           = 0;/* reset value */

        session_info = MHC_SESSION_GetSessionInfo( session_handle,
                                                   MHC_SESSION_STATE_INVALID);

        /* CQ: 1269943: update block size which is cached in session info */
        if( 0 != session_info->block_size)
        {
            new_module_info.block_size = session_info->block_size;
        }

        /* ULive00773654 - client memory support */
        if(MHC_API_MODULE_STORAGE_TYPE_CLIENT_MEMORY == storage_type)
        {
            new_module_info.storage.client_memory = (MHC_API_CLIENT_MEMORY *)storage_pointer;
        }
        else if(MHC_API_MODULE_STORAGE_TYPE_RAM != storage_type)
        {
           new_module_info.storage.file_path = (uint8_t*)storage_pointer;
        }

        /* ULive00960780 */
        /* Pass AC module version */
        return_status = MHC_MODULE_OpenModule(
                                    session_handle,
                                    module_handle,
                                    &new_module_info,
                                    0,
                                    ac_version);
         if (MHC_API_STATUS_OK != return_status)
         {
             DIAG_LOG_ERROR(MHC_TRACE_INFO,("MHC_MODULE_OpenModule() failed"));
             break;
         }

         module_int_info = MHC_MODULE_GetModuleInfo(*module_handle);
         if (NULL == module_int_info)
         {
             DIAG_LOG_ERROR(MHC_TRACE_INFO,("module_int_info is NULL"));
             break;
         }

         /* Store module name */
         module_name_length = (uint16_t)strlen((char *)nm_module_info.name);
         if (module_name_length != 0u)
         {
             if (MHC_API_STATUS_OK == MHC_MEM_POOL_AllocateMemory(
                                         (module_name_length + 1),
                                         (void **)&module_int_info->module_name))
             {
                 strcpy((char *)module_int_info->module_name,
                        (char *)nm_module_info.name);
                 module_int_info->module_name[module_name_length] = '\0';
             }
             else
             {
                 DIAG_LOG_ERROR(MHC_TRACE_INFO,
                        ("Failed to allocate memory for module name"));
             }
         }

    } while(false);

    DIAG_LOG_INFO(MHC_TRACE_INFO,(
                            "module_index= %d module_handle= 0x%x",
                            module_index, *module_handle));

    DIAG_LOG_FN_EXIT(MHC_TRACE_INFO,return_status);
    return(return_status);
}

/* ULive00877273 */
/******************************************************************************
 *  Function Name : MHC_ACNM_GetCompressedModuleInfo
 *****************************************************************************/
 /*!
 *  \brief          Provides the compressed sc info for the given module id from
 *                  the given compressed sc data.
 *
 *  \param[in]      compressed_sc_data - Pointer to compressed sub container data.
 *  \param[in]      module_id - module id.
 *  \param[out]     compressed_module_info - compressed sc info.
 *
 *  \return         MHC_API_STATUS
 *
 *****************************************************************************/
static MHC_API_STATUS MHC_ACNM_GetCompressedModuleInfo(
                        uint8_t *                   compressed_sc_data,
                        uint16_t                    module_id,
                        MHC_COMPRESSED_SC_INFO *    compressed_module_info)
{
    MHC_API_STATUS          return_status = MHC_API_STATUS_NOT_OK;
    uint16_t                bits_processed = 0;
    uint16_t                num_records = 0;
    uint16_t                loop_idx = 0;
    uint16_t                sc_module_id = 0;

    DIAG_DECLARE_FUNCTION("MHC_ACNM_GetCompressedModuleInfo");
    DIAG_LOG_FN_ENTRY(MHC_TRACE_INFO);

    /* As per MHC Spec
     * num_records - 16 bits
     * module_id - 16 bits
     * module_compression - 4 bits
     * uncompressed_size - 36 bits
     */
    bits_processed = 0;
    num_records = MHC_RetrieveShortFromData(compressed_sc_data, &bits_processed);
    for (loop_idx = 0; loop_idx < num_records; loop_idx++)
    {
        sc_module_id = MHC_RetrieveShortFromData(compressed_sc_data, &bits_processed);
        if (sc_module_id == module_id)
        {
            compressed_module_info->module_compression = MHC_RetrieveByteBitsFromData(
                                                            compressed_sc_data,
                                                            &bits_processed, 4);
            compressed_module_info->uncompressed_size.msb =
                                        MHC_RetrieveByteBitsFromData(compressed_sc_data,
                                        &bits_processed, 4);
            compressed_module_info->uncompressed_size.lsb =
                                        ( ( MHC_RetrieveShortFromData (
                                                    compressed_sc_data,
                                                    &bits_processed) << 16 ) |
                                            MHC_RetrieveShortFromData (
                                                    compressed_sc_data,
                                                    &bits_processed) );
            DIAG_LOG_INFO(MHC_TRACE_INFO,(
                "module_id: 0x%x module_compression: %d uncompressed_size[msb: 0x%x .lsb: 0x%x]",
                module_id, compressed_module_info->module_compression,
                compressed_module_info->uncompressed_size.msb,
                compressed_module_info->uncompressed_size.lsb));
            return_status = MHC_API_STATUS_OK;
            break;
        }
        else
        {
            bits_processed += 40; /* compression (4 bits) + size (36 bits) */
        }
    }

    DIAG_LOG_FN_EXIT(MHC_TRACE_INFO,return_status);
    return(return_status);
}

/******************************************************************************
 *  Function Name : MHC_Compression_LocalMapping
 *****************************************************************************/
 /*!
 *  \brief          This function does one to one mapping with actual value
 *                  of compression type from stream with MHC_API_MODULE_COMPRESSION
 *
 *  \param[in]      compression_type - actual value
 *                                  of compression type from stream.
 *
 *  \return         MHC_API_MODULE_COMPRESSION
 *
 *****************************************************************************/
static MHC_API_MODULE_COMPRESSION MHC_Compression_LocalMapping(
                                            uint8_t compression_type)
{
    MHC_API_MODULE_COMPRESSION  map_compression =
                                MHC_API_MODULE_COMPRESSION_START;

    DIAG_DECLARE_FUNCTION("MHC_ACNM_GetCompressedModuleInfo");

    switch(compression_type)
    {
        case 0:
        {
            map_compression = MHC_API_MODULE_COMPRESSION_NO;
        }
        break;

        case 1:
        {
            map_compression = MHC_API_MODULE_COMPRESSION_ZLIB;
        }
        break;

        default:
        {
            DIAG_LOG_ERROR(MHC_TRACE_INFO,("Invalid Compression Type"));
        }
        break;
    }

    return map_compression;
}


