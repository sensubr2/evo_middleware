/*!******************************************************************************
*  Copyright (c) NDS Limited 2011-2012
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
*  Project Name         : MDM
*  Task/Module Name     : Stubs for the functions & variables of http.
*  File Name            : mdm_common_stubs.c
*  Author               : Shruthi G M
*  Originated           : 06/12/11
*
*  Description          : This file will have all stubs of HTTP client, to avoid
*                           compilation errors while HTTP Disable.
*
*******************************************************************************/
/*lint -e19 -e612 -e49 -e601 -e10 -e652 -e129 -e101 -e132 -e830*/
/* ANSI includes */
#include <string.h>
#include <stdbool.h>
#include <nds/xstd.h>


/* CMCF Inc */
#include "diag_log.h"
#include "system_common.h"
#include "systemtime.h"
#include "systemutil_ctx.h"
#include "systemutil_thread.h"
#include "systemutil_xml.h"
#include "systemitc_api.h"
#include "systemstring.h"
#include "systemlocator.h"
#include "systemconfig_common.h"
#include "systemconfig.h"
#include "memman_api.h"
#include "systemalarm.h"
#include "dbengine_api.h"


/* External includes */
/*lint -e760 */
#include "deviceman.h"
#include "content_util.h"
#include "sam.h"
/*lint +e760 */


/* MDM API Includes */
#include "apiofs.h"
#include "apimdm.h"

/* Intermodule includes */
#include "mdm_internal.h"
#include "mdm_interface.h"
#include "mdm_mdxcim_interface.h"
#include "dbengine_api.h"
#include "mdm_dbe_sqlite.h"
#include "mdm_storage.h"

/*lint +e19 +e612 +e49 +e601 +e10 +e652 +e129 +e101 +e132 +e830*/

/******************************************************************************
 *  Function Name : APIMdmConfigureDataAcquisitionParam
 *****************************************************************************/
/*!
 *
 * @Brief    This API is used to configure the data acquisition type for
 *           the appropriate source type with MDM. MDM will acquire and
 *           monitor data only for the sub type of data specified by the
 *           application through this API.
 *
 *
 *   Params[IN]  num_localization     num of localization to be configured
 *
 *   Params[IN]  localization_config  configure region id /catalogue id with
 *                                      corresponding instance.Instance is mandatory.
 *                                      each region id will be associated with one
 *                                      instance id. if user dont want the existing
 *                                      region id, then client set INVALID REGION ID
 *                                      with same instance id.
 *
 *   Param[IN]    data_config         Configure metadata to be acquired for
 *                                      source, data type and the data sub type specified.
 *
 *@return:
 *          API_MDM_STATUS_OK
 *          API_MDM_STATUS_NOT_OK
 *          API_MDM_STATUS_INVALID_PARAMETER
 *          API_MDM_STATUS_NOT_INITIALISED
 *****************************************************************************/
API_MDM_STATUS APIMdmConfigureDataAcquisitionParam(
                            uint32_t                     num_localization,
                            API_MDM_LOCALIZATION_INFO*   localization_config,
                            API_MDM_MEDIA_CONFIG_PARAMS* data_config)
{
    return (API_MDM_STATUS_NOT_OK);
}

/******************************************************************************
 *  Function Name : APIMdmClearDataAcquisitionParam
 *****************************************************************************/
/*!
 *
 * @Brief   This function is used for clearing the config values that is
 *          already set using APIMdmSetMetaDataAcquisitionParam
 *
 *             IN: *data_config          The number of tags that is specified
 *                                       in data_tag
 *@return:
 *          API_MDM_STATUS_OK
 *          API_MDM_STATUS_NOT_OK
 *          API_MDM_STATUS_INVALID_PARAMETER
 *          API_MDM_STATUS_NOT_INITIALISED
 ******************************************************************************/
API_MDM_STATUS APIMdmClearDataAcquisitionParam(
                                 API_MDM_MEDIA_CONFIG_PARAMS * data_config)
{
    return (API_MDM_STATUS_NOT_OK);
}


/******************************************************************************
 *  Function Name : APIMdmRequestMetaData
 *****************************************************************************/
/*!
 *
 * @Brief    Go through prototype header.
 *
*
 * @Params:
 *             IN: data_config     requesting for particular asset type .
 *             IN: *data_info      The image data will be retrieved based on
 *                                       the mdm locator,the source type and the image
 *                                       type information specified by the Application
 *             IN: listener              Callback to post the event when acquisition is
 *                                       successful/ failed for the particular request.
 *             OUT:req_handle      A unique handle will be given. The same will be
 *                                       given on data acquire event for the respective
 *                                        request.
 *@return:
 *          API_MDM_STATUS_OK
 *          API_MDM_STATUS_NOT_OK
 *          API_MDM_STATUS_INVALID_PARAMETER
 *          API_MDM_STATUS_NOT_INITIALISED
 *****************************************************************************/
API_MDM_STATUS APIMdmRequestMetaData(
                                API_MDM_ASSET_CONFIG_PARAMS *   data_config,
                                API_MDM_IMAGE_DATA_INFO*        data_info,
                                API_MDM_APP_LISTENER            listener,
                                API_MDM_HANDLE *                req_handle)
{
    return (API_MDM_STATUS_NOT_OK);
}

/******************************************************************************
 *  Function Name : APIMdmRequestDatabaseDownload
 *****************************************************************************/
 /*!
 *
 * @Brief  This function requests for start downloading DB file based on 
 *         asset configuration parameters set.
 *
 * @Params:
 *             IN: data_config     requesting to download for particular asset 
 *                                 type and asset property.
 *@return:
 *          API_MDM_STATUS_OK
 *          API_MDM_STATUS_NOT_OK
 *          API_MDM_STATUS_INVALID_PARAMETER
 *          API_MDM_STATUS_NOT_INITIALISED
 *****************************************************************************/
    API_MDM_STATUS APIMdmRequestDatabaseDownload( 
                                    API_MDM_ASSET_CONFIG_PARAMS *            data_config)
{
    return (API_MDM_STATUS_NOT_OK);
}

/******************************************************************************
 *  Function Name : APIMdmDestroyData
 *****************************************************************************/
 /*!
 *
 * @Brief  This function clears/ frees the memory allocated while retrieving
 *         the image data by MDM and returns with status of API_MDM_STATUS_OK.
 *         The req_handle that is passed to the application when data was
 *         requested(APIMdmGetMetaData).
 *
 * @Params:
 *             IN: req_handle      The image tags associated with the
 *                                 request handle will be cleared
 *@return:
 *          API_MDM_STATUS_OK
 *          API_MDM_STATUS_NOT_OK
 *          API_MDM_STATUS_INVALID_PARAMETER
 *          API_MDM_STATUS_NOT_INITIALISED
 *****************************************************************************/
API_MDM_STATUS APIMdmDestroyData(
                    API_MDM_HANDLE  req_handle,
                    uint8_t*        data_ptr)
{
    return (API_MDM_STATUS_NOT_OK);
}

/******************************************************************************
 *  Function Name : APIMdmGetDownloadStatus
 *****************************************************************************/
/*!
 *
 * @Brief   This function will return the download status of the asset it
 *          has requested for.The download status will be true only if all
 *          the images present in the index are acquired. If there is at
 *          least one unacquired file it would return false..
 *
 * @Params:
 *             IN: asset config          the asset for which status is required.
 *             OUT: status               Status will be reported.
 *@return:
 *          API_MDM_STATUS_OK
 *          API_MDM_STATUS_NOT_OK
 *          API_MDM_STATUS_INVALID_PARAMETER
 *          API_MDM_STATUS_NOT_INITIALISED
 ******************************************************************************/
API_MDM_STATUS APIMdmGetDownloadStatus(
                                API_MDM_ASSET_CONFIG_PARAMS    asset_config,
                                bool *                         status)
{
    return (API_MDM_STATUS_NOT_OK);
}

/*****************************************************************************
 *  Function Name : MDM_SE_Initialize
 *****************************************************************************/
 /*!
 *  \brief          Storage Engine initializes the XTV or flash or persistance store related to the feature.
 *                    it is avoids reinitializing if already initialized for a specific storage type.
 *
 *  \param          None.
 *
 *  \return         MDM_INT_STATUS_OK
 *
 *****************************************************************************/
MDM_INT_STATUS MDM_SE_Initialize(MDM_STORAGE_TYPE storage_type)
{
    return (MDM_INT_STATUS_NOT_OK);
}

/*****************************************************************************
 *  Function Name : MDM_SE_Register
 *****************************************************************************/
 /*!
 *  \brief          Each of the feature registers itself the callback for the relevant storage events
 *
 *  \param          None.
 *
 *  \return         MDM_INT_STATUS_OK
 *
 *****************************************************************************/
MDM_INT_STATUS MDM_SE_Register(MDM_STORAGE_TYPE storage_type,
                                    MDM_STORAGE_CLBK storage_clblk)
{
    return (MDM_INT_STATUS_NOT_OK);
}

/*****************************************************************************
 *  Function Name : MDM_SE_DeRegisterStorageCallback
 *****************************************************************************/
 /*!
 *  \brief          This function removes the client from the list of registered clients
 *                  HDD will be blocked on this client, if this client is left unattended
 *
 *  \param          None.
 *
 *  \return         MDM_INT_STATUS_OK
 *
 *****************************************************************************/
MDM_INT_STATUS MDM_SE_DeRegisterStorageCallback(MDM_STORAGE_TYPE storage_type,
                                                              MDM_STORAGE_CLBK storage_clblk)
{
    return (MDM_INT_STATUS_NOT_OK);
}

/*****************************************************************************
 *  Function Name : MDM_SE_WriteData
 *****************************************************************************/
 /*!
 * \brief      .This function is for writing data in an file.
 *              Obtains a file specified by the object_tag parameter, writes
 *              the block of data length (ULONG bytes_to_write) pointed by pbuffer
 *              to the current position in the file.
 *              In case of BFS:// or OFS:// schema the total bytes written successfully
 *              is returned as bytes_written (ULONG * bytes_written).
 *              If the sync_flag is true the synchronous write is done
 *              else it will be asynchronous.
 *
 *              As of current implementation based on schema sync read is
 *              supported for BFS://,FFS:// and FILE://.
 *
 * \param[in]     filename          : filename in which data to be written.
 *
 * \param[in]     pbuffer           : pointer to buffer to write data into file.
 *
 * \param[in]     size              : number of bytes to write to buffer
 *
 *  \return     Returns the status of the request as MDM_INT_STATUS.
 *              possible values are
 *              MDM_INT_STATUS_OK - Request executed successfully.
 *              MDM_INT_STATUS_INVALID_PARAM - Invalid parameter.
 *              MDM_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
MDM_INT_STATUS MDM_SE_WriteData(
                    uint8_t *         filename,
                    const uint8_t *   pbuffer,
                    uint32_t          size)
{
    return (MDM_INT_STATUS_NOT_OK);
}

/*****************************************************************************
 *  Function Name : MDM_SE_Initialize
 *****************************************************************************/
 /*!
 *  \brief
 *
 *  \param          None.
 *
 *  \return         MDM_INT_STATUS_OK
 *
 *****************************************************************************/
MDM_INT_STATUS MDM_SE_Close(OBJ_TAG obj_tag)
{
    return (MDM_INT_STATUS_NOT_OK);
}

/*****************************************************************************
 *  Function Name : MDM_SE_ReadData
 *****************************************************************************/
 /*!
 * \brief       This function is for reading file data. Obtains a file specified by
 *              the object_tag parameter, reads an array of bytes_to_read
 *              (ULONG * bytes_to_read) elements and stores them in the block
 *              of memory specified by buffer.
 *              In case of BFS:// or OFS:// schema the total bytes read successfully
 *              is returned as bytes_read (ULONG * bytes_read).
 *              If the sync_flag is true the synchronous read is done else it
 *              will be asynchronous.
 *
 *              As of current implementation based on schema sync read is
 *              supported for BFS://,FFS:// and FILE://.
 *
 * \param[in]     filename          : filename from which data to be read.
 *
 * \param[in]     pbuffer           : pointer to buffer in which data to be read.
 *
 * \param[in]     size              : number of bytes to be read.
 *
 *  \return         Returns the status of the request as MDM_INT_STATUS.
 *                  possible values are
 *                  MDM_INT_STATUS_OK - Request executed successfully.
 *                  MDM_INT_STATUS_INVALID_PARAM - Invalid parameter.
 *                  MDM_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
MDM_INT_STATUS MDM_SE_ReadData(
                    uint8_t *         filename,
                    uint8_t *         pbuffer,
                    uint32_t          size)
{
    return (MDM_INT_STATUS_NOT_OK);
}

/*****************************************************************************
 *  Function Name : MDM_SE_ClearData
 *****************************************************************************/
 /*!
 *  \brief
 *
 * \param[in]
 *
 *  \return         Returns the status of the request as MDM_INT_STATUS.
 *                  possible values are
 *                  MDM_INT_STATUS_OK - Request executed successfully.
 *                  MDM_INT_STATUS_INVALID_PARAM - Invalid parameter.
 *                  MDM_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
MDM_INT_STATUS MDM_SE_DeleteData(
                    const uint8_t *     filename)
{
    return (MDM_INT_STATUS_NOT_OK);
}

/*****************************************************************************
 *  Function Name : MDM_SE_DeleteDirectoryAsync
 *****************************************************************************/
 /*!
 *  \brief           This function delete the given MDM Directory storage path.
 *
 *  \param[in]
 *
 *  \return         Returns the status of the request as MDM_INT_STATUS.
 *                  possible values are
 *                  MDM_INT_STATUS_OK - Request executed successfully.
 *                  MDM_INT_STATUS_INVALID_PARAM - Invalid parameter.
 *                  MDM_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
MDM_INT_STATUS MDM_SE_DeleteDirectoryAsync(
                                            uint8_t *directory_path,
                                            MDM_STORAGE_CLBK storage_clbk)
{
    return (MDM_INT_STATUS_NOT_OK);
}

/*****************************************************************************
 *  Function Name : MDM_SE_Open
 *****************************************************************************/
 /*!
 * \brief      .
 *              As of current implementation based on schema sync read is
 *              supported for BFS://,FFS:// and FILE://.
 *
 * \param[in]     filename          : filename in which data to be written.
 *
 * \param[in]     object_tag           : pointer to buffer to write data into file.
 *

 *  \return     Returns the status of the request as MDM_INT_STATUS.
 *              possible values are
 *              MDM_INT_STATUS_OK - Request executed successfully.
 *              MDM_INT_STATUS_INVALID_PARAM - Invalid parameter.
 *              MDM_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
MDM_INT_STATUS MDM_SE_Open(
                        UBYTE *     filename,
                        UBYTE  *    open_mode,
                        OBJ_TAG*    object_tag)
{
    return (MDM_INT_STATUS_NOT_OK);
}

/*****************************************************************************
 *  Function Name : MDM_SE_Write
 *****************************************************************************/
 /*!
 * \brief
 *
 * \param[in]
 *

 *  \return     Returns the status of the request as MDM_INT_STATUS.
 *              possible values are
 *              MDM_INT_STATUS_OK - Request executed successfully.
 *              MDM_INT_STATUS_INVALID_PARAM - Invalid parameter.
 *              MDM_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
MDM_INT_STATUS MDM_SE_Write(
                            uint8_t *         filename,
                            const uint8_t *   pbuffer,
                            uint32_t          size,
                            OBJ_TAG          obj_tag)
{
    return (MDM_INT_STATUS_NOT_OK);
}

/*****************************************************************************
 *  Function Name : MDM_DBE_Init
 *****************************************************************************/
 /*!
 *  \brief          This Function allocates the data structure which is required
 *                  to manage database engine
 *
 *  \param[in]      dbe_config : reference which will hold no of data structure to
 *                               be allocated
 *
 *  \return         Returns the status of the request as MDM_INT_STATUS.
 *                  possible values are
 *                  MDM_INT_STATUS_OK - Request executed successfully.
 *                  MDM_INT_STATUS_INVALID_PARAM - Invalid parameter.
 *
 *****************************************************************************/
MDM_INT_STATUS MDM_DBE_Init(
                    MDM_DBE_CONFIG * dbe_config)
{
    return (MDM_INT_STATUS_NOT_OK);
}

/******************************************************************************
 *  Function Name : MDM_MDXCIM_ProcessMsg
 *****************************************************************************/
 /*!
 *  \brief            This function process call respective property Message
 *                    handler as per the asset property type.
 *
 *  \param[in]      event - Message event.
 *  \param[in]      payload - Payload of the event. This is variable length
 *                  parameter size should be specified by payload_size parameter.
 *  \param[in]      payload_size - Size of the payload in bytes.
 *
 *  \return           Returns the status of the request as MDM_INT_STATUS.
 *                    Possible values are
 *                    MDM_STATUS_OK - Request executed successfully.
 *                    MDM_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
MDM_INT_STATUS MDM_MDXCIM_ProcessMsg(
                            uint32_t    event,
                            void *      event_payload,
                            uint32_t    payload_size)
{
    return (MDM_INT_STATUS_NOT_OK);
}

/*****************************************************************************
 *  Function Name : MDM_DBE_GetNextRecord
 *****************************************************************************/
 /*!
 *  \brief          This function is used to fetch a next record. Some time we need
 *                  to fetch database information record by record. assume, during
 *                  image download, we need to pickup a record and go for download and
 *                  again we need to fetch another record to download. Once all the
 *                  record read is over,this api will take care of reset prepare stmt
 *
 *  \param[in]      dbe_handle        : dbe handle of specific client
 *  \param[in]      db_file_handle    : particular file handle( it could be toc/cfg)
 *  \param[in]      query_statement   : specific enum value of query
 *  \param[out]     output_data       : next record information will be filled in this
 *                                      data structure
 *  \return         Returns the status of the request as MDM_INT_STATUS.
 *                  possible values are
 *                  MDM_INT_STATUS_OK   - a record read is successful.
 *                  MDM_INT_STATUS_DB_READ_OVER - read is over and no more record to read
 *                  MDM_INT_STATUS_NOT_OK - failed to read
 *
 *****************************************************************************/
MDM_INT_STATUS MDM_DBE_GetNextRecord(
                            MDM_DBE_HANDLE      dbe_handle,
                            MDM_DB_HANDLE       db_file_handle,
                            uint16_t            query_statement,
                            void *              output_data)
{
    return (MDM_INT_STATUS_NOT_OK);
}

/*****************************************************************************
 *  Function Name : MDM_DBE_Execute
 *****************************************************************************/
 /*!
 *  \brief          This function is used to execute the given query statement
 *
 *  \param[in]      dbe_handle        : dbe handle of specific client
 *
 *  \param[in]      db_file_handle    : particular file handle( it could be toc/cfg)
 *
 *  \param[in]      query_statement   : specific enum value of query
 *
 *  \param[out]     output_data       : record information will be filled in this
 *                                      data structure
 *
 *  \return         Returns the status of the request as MDM_INT_STATUS.
 *                  possible values are
 *                  MDM_INT_STATUS_OK - Request executed successfully.
 *                  MDM_INT_STATUS_NOT_OK - error occured during bind or execution
 *
 *****************************************************************************/
MDM_INT_STATUS MDM_DBE_Execute(
                    MDM_DBE_HANDLE     dbe_handle,
                    MDM_DB_HANDLE      db_file_handle,
                    uint16_t            query_statement,
                    void *              output_data)
{
    return (MDM_INT_STATUS_NOT_OK);
}

/*****************************************************************************
 *  Function Name : MDM_DBE_ExecBind
 *****************************************************************************/
 /*!
 *  \brief          This function will bind required input data to the given prepare stmt
 *
 *  \param[in]      db_file_handle    : particular file handle( it could be toc/cfg)
 *
 *  \param[in]      bind_info       : which has the bind value as well no of values to be binded
 *
 *  \param[in]      query_statement : specific enum value of query
 *
 *  \return         Returns the status of the request as MDM_INT_STATUS.
 *                  possible values are
 *                  MDM_INT_STATUS_OK - if all values are binded successfully.
 *                  MDM_INT_STATUS_NOT_OK - error occurred during binding.
 *
 *****************************************************************************/
MDM_INT_STATUS MDM_DBE_ExecBind(
                        MDM_DB_HANDLE           db_file_handle,
                        DBE_BIND_INFO*          bind_info,
                        uint16_t                query_statement)
{
    return (MDM_INT_STATUS_NOT_OK);
}

/*****************************************************************************
 *  Function Name : MDM_DBE_GetRowCount
 *****************************************************************************/
 /*!
 *  \brief          This function is used to get number of records from the db based on
 *                  query statement
 *
 *  \param[in]      db_file_handle    : particular file handle( it could be toc/cfg)
 *
 *  \param[out]     row_count         : total row count will be filled
 *
 *  \param[in]      query_statement   : specific enum value of query
 *
 *  \return         Returns the status of the request as MDM_INT_STATUS.
 *                  possible values are
 *                  MDM_INT_STATUS_OK - Request executed successfully.
 *                  MDM_INT_STATUS_NOT_OK - error occured during execution
 *
 *****************************************************************************/
MDM_INT_STATUS MDM_DBE_GetRowCount(
                    MDM_DB_HANDLE       db_file_handle,
                    uint32_t*           row_count,
                    uint16_t            query_statement)
{
    return (MDM_INT_STATUS_NOT_OK);
}

/*****************************************************************************
 *  Function Name : MDM_DBE_GetRowCountWithoutLock
 *****************************************************************************/
 /*!
 *  \brief          This function is used to get number of records from the db based on
 *                  query statement . Before calling this function for caller should have acquired mutex i.e., it can be done by binding.
 *                   Clients are only executing the SQL query and not binding any value since SQL Query is not expecting any value to be bind. 
 *                       Hence we are just increasing mutex count.This will allow multiple take to access the same prepare statement handle which 
 *                      will cause the sqlite crash issue. 
 *..................P.S: This should be used only if it not acquired mutex prior to calling
 *
 *  \param[in]      db_file_handle    : particular file handle( it could be toc/cfg)
 *
 *  \param[out]     row_count         : total row count will be filled
 *
 *  \param[in]      query_statement   : specific enum value of query
 *
 *  \return         Returns the status of the request as MDM_INT_STATUS.
 *                  possible values are
 *                  MDM_INT_STATUS_OK - Request executed successfully.
 *                  MDM_INT_STATUS_NOT_OK - error occured during execution
 *
 *****************************************************************************/
MDM_INT_STATUS MDM_DBE_GetRowCountWithoutLock(
                    MDM_DB_HANDLE       db_file_handle,
                    uint32_t*           row_count,
                    uint16_t            query_statement)
{
    return (MDM_INT_STATUS_NOT_OK);
}

/*****************************************************************************
 *  Function Name : MDM_SE_IsStorageActive
 *****************************************************************************/
 /*!
 *  \brief
 *
 *  \param[in]
 *
 *  \return         bool
 *
 *****************************************************************************/
bool MDM_SE_IsStorageActive(
                    uint8_t *         filename)
{
    return (false);
}



/*****************************************************************************
 *  Function Name : MDM_SE_HandleQuota
 *****************************************************************************/
 /*!
 *  \brief          This function operates on the geiven size and the output size.
 *                  The operation performed arre add,sub and compare if it is HDD,
 *                  which supports quota else for flash it returs OK.
 *
 *  \param          file_path- path of the file(HDD, FLASH)
 *  \param          file_size_in- input file size
 *  \param          fiile_size_out - output filesize
 *  \param          value_operation - opeartion to be performed
 *
 *  \return         MDM_INT_STATUS_OK
 *
 *****************************************************************************/
MDM_INT_STATUS MDM_SE_HandleQuota(uint8_t * file_path,
                                    uint32_t file_size_in,
                                    uint32_t *file_size_out,
                                    MDM_SE_QUOTA_OPERATE value_operation)
{

    return (MDM_INT_STATUS_NOT_OK);

}

MDM_INT_STATUS MDM_DBE_ResetStmt(MDM_DB_HANDLE db_file_handle,uint16_t query_statement)
{
    return (MDM_INT_STATUS_NOT_OK);
}

MDM_DBE_CLIENT_TYPE MDM_DBE_GetClientType(MDM_DB_HANDLE db_file_handle)
{
    return (MDM_DBE_CLIENT_TYPE_INVALID);
}

MDM_INT_STATUS MDM_DBE_LockDbAccessMutex(MDM_DBE_CLIENT_TYPE mdm_dbe_client_type)
{
    return (MDM_INT_STATUS_NOT_OK);

}

MDM_INT_STATUS MDM_DBE_UnLockDbAccessMutex(MDM_DBE_CLIENT_TYPE mdm_dbe_client_type)
{
    return (MDM_INT_STATUS_NOT_OK);
}

MDM_INT_STATUS MDM_SE_ChangeStorageStatus(bool to_be_spinned_down)
{
    return (MDM_INT_STATUS_NOT_OK);
}

MDM_INT_STATUS MDM_SE_AcknowledgeStorage(uint8_t * storage_path, MDM_STORAGE_STATE storage_state)
{
    return (MDM_INT_STATUS_NOT_OK);
}


