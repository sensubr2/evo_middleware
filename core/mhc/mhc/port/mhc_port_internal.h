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
*  Task/Module Name    : MHC Porting header file
*  File Name           : mhc_port_internal.h
*  Author              : Mahind P G
*  Originated          : 14/04/2011
*
*  Description         : All Internal MHC porting related things should be added here
*                        to provide proper interface between mhc & port layer.
*
******************************************************************************/
#ifdef __cplusplus

    extern "C" {

#endif

#ifndef __INC_MHC_PORT_INT__
#define __INC_MHC_PORT_INT__

#include "systemutil_thread.h"


/******************************************************************************
###############################################################################
#                   MHC Configuration Area                                    #
###############################################################################
******************************************************************************/

/******************************************************************************
###############################################################################
#               MHC Diagnostics Configuration Area                            #
###############################################################################
******************************************************************************/

/******************************************************************************
###############################################################################
#                       General enumerations                                  #
###############################################################################
******************************************************************************/

/******************************************************************************
###############################################################################
#                       General Typedefs                                      #
###############################################################################
******************************************************************************/
/*
 * Default module cycle multiplier to be used along with module_period timeout
 * module_timeout = (N * module_period) + (3 * section_period).
 * Here 'N' is the default module cycle configured below.
 *
 * Changing this configuration will affect timeout for the modules acquired by MHC if a
 * valid timeout value is provided in AC. Need to be careful in chosing right multiplier value
 * so that we don't wait long to acquire critical modules.
 */

#ifdef MHC_CALC_BLOCKSIZE_WITHOUT_ROOT
/* There are cases where the cycle is not configured in HE properly and hence
 * the dropping of first section leads to failure of acquisition of module
 * with in 2 cycles. So, Increase to 3 to avoid acquisition failures */
#define MHC_PORT_INTERNAL_DEFAULT_MODULE_CYCLE_MULTIPLIER       (3u)
#else
#define MHC_PORT_INTERNAL_DEFAULT_MODULE_CYCLE_MULTIPLIER       (2u)
#endif /* MHC_CALC_BLOCKSIZE_WITHOUT_ROOT */

/******************************************************************************
###############################################################################
#                   General Unions & Structures                               #
###############################################################################
******************************************************************************/
/*! \ingroup mhc_port_internal_structs
 * @{
 */

/*! @} */

/******************************************************************************
###############################################################################
#                        General Function prototypes.                         #
###############################################################################
******************************************************************************/
/*! \ingroup mhc_port_internal_functions
 * @{
 */

/******************************************************************************
*  Function Name : MHCP_Section_RequestAcquisition
*****************************************************************************/
/*!
*  \brief          This function shall place a request to acquire the MHC
*                  section with the given parameter. Middleware shall filter
*                  the section based on the given pid, table_id, app_id,
*                  module_id and version number using given media connection.
*                  There is callback function that needs to be called by
*                  middleware on receipt of requested section data.
*                  Once the request is successfully registered, middleware shall
*                  return a valid request handle that will be used for further
*                  communications.
*                  If duplicate request found, then MHC check that whether previous
*                  duplicate module is in monitoring state.
*                  Means: Acquired & Module state is Scheduled/Updating State.
*                  If so, due to limitation of the CDI, MHC can't request same
*                  module again. So, need to request with particular version, (whatever
*                  acquired) & with mode=0(Section +ve request). So that, MHC
*                  can get particular Version from the filter.
*                  This is a synchronous call.
*
*  \param[out]     request_handle   - Once the request is successfully register
*                  by middleware, it shall return a valid handle to MHC.
*                  This will be used by MHC for future communication.
*                  This shall be an unique handle to each request.
*  \param[in]      sfm_req_module_handle - This is module handle (user data) that
*                  shall be provided to the MHC through callback function.
*  \param[in]      session_info - Pointer to the MHC Internal session
*                        structure
*  \param[in]      module_info  - Pointer to the MHC Internal module
*                        structure
*  \param[in]      table_id       - Table ID of MHC, it is fixed to be 0x9E as
*                                   per MHC  specification.
*  \param[in]      version_number - Version number of the section that is
*                  requested. If the value of this parameter is
*                  "MHC_INVALID_SECTION_VERSION_NUMBER" then middleware is
*                  expected to get any version data.
*  \param[in]      section_callback_fnc - Callback function to be called by
*                  middleware on acquisition of requested section.
*  \param[in]      positive_version_number - Specific Module version need to request
*                       for the duplicate module request, if previous duplicate module
*                       request for monitoring.
*
*  \return         Returns the status of the request as MHC_API_STATUS.
*                  Possible values are
*                    MHC_API_STATUS_OK - Request executed successfully.
*                    MHC_API_STATUS_NOT_OK - Unknown error occurred
*
*  \pre            If applicable, the relevant SFM session should be created already
*
*  \post           Given section request will be registered with the middleware.
*
*****************************************************************************/
MHC_API_STATUS MHCP_Section_RequestAcquisition (
                    MHC_API_TAG *               request_handle,
                    MHC_API_HANDLE              module_handle,
                    MHC_INT_SESSION_INFO *      session_info,
                    MHC_INT_MODULE_INFO *       module_info,
                    uint8_t                     table_id,
                    uint8_t                     version_number,
                    MHCX_SECTION_CALLBACK       section_callback_fnc,
                    uint8_t                     positive_version_number);

/******************************************************************************
*  Function Name : MHCP_Section_CancelAquisition
*****************************************************************************/
/*!
*  \brief          This function shall cancel the previous section request made
*                  by MHC. It shall provide request handle, module handle and
*                  media connection to middleware to identify the particular
*                  request. Once the cancel request is successfully executed,
*                  middleware shall not make any calls to using callback
*                  function registered during the section request.
*                  This is a synchronous call.
*
*  \param[in]      request_handle   - This a unique request handle returned from
*                  middleware during section acquisition.
*  \param[in]      module_handle    - This is module handle (user data) that is
*                  provided by MHC.
*  \param[in]      media_connection - Media connection for which the section
*                  request was made.

*  \return         Returns the status of the request as MHC_API_STATUS.
*                  Possible values are
*                    MHC_API_STATUS_OK - Request executed successfully.
*                    MHC_API_STATUS_NOT_OK - Unknown error occurred
*
*  \pre            None.
*
*  \post           Given section request will be cancelled by the middleware.
*
*****************************************************************************/
MHC_API_STATUS MHCP_Section_CancelAquisition (
                    MHC_API_TAG                  request_handle,
                    MHC_API_HANDLE               module_handle,
                    MHC_API_MEDIA_CONNECTION     media_connection );

/******************************************************************************
*  Function Name : MHCP_Section_RequestCancelSuccess
*****************************************************************************/
/*!
*  \brief          This function shall free both memories ( filter memory pointer
*                   and the MHCP_SFM_REQUEST pointer) which were allocated previously.
*
*  \param[in]      sfm_req - pointer to MHCP_SFM_REQUEST which need to be freed
*
*  \return         Returns the status of the request as MHC_API_STATUS.
*                  Possible values are
*                    MHC_API_STATUS_OK - Request executed successfully.
*                    MHC_API_STATUS_NOT_OK - if given pointer is NULL
*
*  \pre            MHC have already allocated memory for this pointer.
*
*  \post           NIL.
*
*****************************************************************************/
MHC_API_STATUS MHCP_Section_RequestCancelSuccess ( void * sfm_req);


/******************************************************************************
*  Function Name : MHCP_MODULE_ActionSectionAcquired
*****************************************************************************/
/*!
*  \brief            This function shall be called after receiving the section
*                    from SFM to process further.
*
*  \param[in]     MHC_PL_SECTION_ACQUIRE * section_details
*
*  \return        mem_handle pointing a block.
*  \pre            memory pool is created
*
*****************************************************************************/
MHC_API_STATUS MHCP_MODULE_ActionSectionAcquired (
                    MHC_PL_SECTION_ACQUIRE * section_details );

/******************************************************************************
*  Function Name : MHCP_FreeSectionMemory
*****************************************************************************/
/*!
*  \brief          This function shall free the memory held by the given section
*                  handle. This section is provided by the middleware via
*                  section acquired callback function (provided during section
*                  acquisition request).Upon this call middleware can free the
*                  section memory. This call is made by MHC to indicate that the
*                  section data is stored in the respective storage location
*                  and is no longer required by MHC.
*                  This is a synchronous call.
*
*  \param[in]      section_handle - This a unique section handle returned from
*                  middleware via section callback.
*
*  \return         Returns the status of the request as MHC_API_STATUS.
*                  Possible values are
*                    MHC_API_STATUS_OK - Request executed successfully.
*                    MHC_API_STATUS_NOT_OK - Unknown error occurred
*
*  \pre            MHC has processed the section data.
*
*  \post           Middleware will free the memory held by the given section
*                  handle.
*
*****************************************************************************/
MHC_API_STATUS MHCP_FreeSectionMemory (
                    MHC_API_TAG handle );

/******************************************************************************
*  Function Name : MHCP_Assert
*****************************************************************************/
/*!
*  \brief          This function with will be used by MHC to assert when MHC
*                  reaches an expected and non-recoverable condition. It has
*                  variable parameter list (just like printf in c) to specify
*                  the reason for assert along with data (if any).
*                  This is a synchronous call.
*
*                  Note:
*                  Middleware shall log/print the reason before killing
*                      or asserting the system.
*
*  \param[in]      reason - Pointer to format string specifying the reason
*                  followed by the data.
*
*  \return         Returns the status of the request as MHC_API_STATUS.
*                  Possible values are
*                     MHC_API_STATUS_OK - Request executed successfully.
*                     MHC_API_STATUS_NOT_OK - Unknown error occurred
*
*  \pre            Unexpected and non-recoverable error occurred in MHC.
*
*  \post           System (STB) should halt..
*
*****************************************************************************/
MHC_API_STATUS MHCP_Assert ( char *reason, ... );

/******************************************************************************
*  Function Name : MHCP_File_Open
*****************************************************************************/
/*!
*  \brief          This function shall be used by MHC to open the file with the
*                  given name and size. This provides the type of storage based
*                  on which middleware can make call to respective component to
*                  open a file. On success it shall return a valid file_handle
*                  for future operation on this file.
*                  This is a synchronous call.
*
*                  Note:
*                  Middleware shall take care of supporting all file based
*                      on storage type.
*
*  \param[in]      storage_type - Type of storage as per
*                  "MHC_API_MODULE_STORAGE_TYPE" enum.
*  \param[in]      file_name - Null terminating string containing file
*                  name to be opened.
*  \param[in]      file_size - Maximum size of a file.
*  \param[out]     file_handle - An unique handle to the opened file.
*                  This will set on success.
*  \param[in]      extra_data - Reserved for future.
*
*  \return         Returns the status of the request as MHC_API_STATUS.
*                  Possible values are
*                     MHC_API_STATUS_OK - Request executed successfully.
*                     MHC_API_STATUS_NOT_OK - Unknown error occurred.
*
*  \pre            None.
*
*  \post           Requested file shall be opened.
*
*****************************************************************************/
MHC_API_STATUS MHCP_File_Open (
                    MHC_API_MODULE_STORAGE_TYPE     type,
                    uint8_t *                       file_name,
                    MHC_API_MODULE_SIZE             file_size,
                    MHC_API_TAG *                   handle,
                    MHC_API_TAG                     extra_data );

/******************************************************************************
*  Function Name : MHCP_File_Close
*****************************************************************************/
/*!
*  \brief          This function shall be used by MHC to close the opened the
*                  file with the given file handle. This will be called by MHC
*                  once all the data is written to the file.
*                  This is a synchronous call.
*
*  \param[in]      storage_type - Type of storage as per
*                  "MHC_API_MODULE_STORAGE_TYPE" enum.
*  \param[in]      file_handle - An unique handle to the opened file.
*
*  \return         Returns the status of the request as MHC_API_STATUS.
*                  Possible values are
*                     MHC_API_STATUS_OK - Request executed successfully.
*                     MHC_API_STATUS_NOT_OK - Unknown error occurred.
*
*  \pre            Requested file was opened.
*
*  \post           Requested file shall be closed.
*
*****************************************************************************/
MHC_API_STATUS MHCP_File_Close (
                    MHC_API_MODULE_STORAGE_TYPE     type,
                    MHC_API_TAG                     handle );

/******************************************************************************
*  Function Name : MHCP_File_Seek
*****************************************************************************/
/*!
*  \brief          This function shall be used by MHC to seek with in the opened
*                  file at the required location. This is a synchronous call.
*
*                  Note:
*                  MHC shall take care not to seek beyond the file size
*                      specified during the open call.
*                  Offset shall always be from beginning of the file.
*
*  \param[in]     storage_type - Type of storage as per
*                 "MHC_API_MODULE_STORAGE_TYPE" enum.
*  \param[in]     file_handle - An unique handle to the opened file.
*  \param[in]     offset - An offset within the file starting from the
*                 beginning of the file
*
*  \return         Returns the status of the request as MHC_API_STATUS.
*                  Possible values are
*                     MHC_API_STATUS_OK - Request executed successfully.
*                     MHC_API_STATUS_NOT_OK - Unknown error occurred.
*
*  \pre            Requested file was opened..
*
*  \post           None.
*
*****************************************************************************/
MHC_API_STATUS MHCP_File_Seek (
                    MHC_API_MODULE_STORAGE_TYPE     type,
                    MHC_API_TAG                     handle,
                    MHC_API_MODULE_SIZE             offset );

/******************************************************************************
*  Function Name : MHCP_File_Write
*****************************************************************************/
/*!
*  \brief          This function shall be used by MHC to write the required
*                  data to the opened file. This is a synchronous call.
*
*                  Note:
*                  This call shall write the data from current position
*                      in the file.
*
*  \param[in]      storage_type - Type of storage as per
*                  "MHC_API_MODULE_STORAGE_TYPE" enum.
*  \param[in]      file_handle - An unique handle to the opened file.
*  \param[in]      buffer - Buffer containing the data to be written.
*  \param[in]      number_of_bytes - Number of bytes to be written.
*  \param[in]      extra_data - Reserved for future.
*
*  \return         Returns the status of the request as MHC_API_STATUS.
*                  Possible values are
*                     MHC_API_STATUS_OK - Request executed successfully.
*                     MHC_API_STATUS_NOT_OK - Unknown error occurred.
*
*  \pre            Requested file was opened.
*
*  \post           None.
*
*****************************************************************************/
MHC_API_STATUS MHCP_File_Write (
                    MHC_API_MODULE_STORAGE_TYPE     type,
                    MHC_API_TAG                     handle,
                    uint8_t *                       buffer,
                    uint32_t                        number_of_bytes,
                    MHC_API_TAG                     extra_data );


/******************************************************************************
*  Function Name : MHCP_RECURSIVETHREAD_Set
*****************************************************************************/
/*!
*  \brief        dummy function( used in fusion port) this is to set the recursive attribute for the thread
*  \param[in]
*  \return         Returns the status of the request as MHC_API_STATUS.
*                  Possible values are
*                     MHC_API_STATUS_OK - Request executed successfully.
*                     MHC_API_STATUS_NOT_OK - Unknown error occurred.
*
*  \pre
*  \post           None.
*
*****************************************************************************/
MHC_API_STATUS MHCP_RECURSIVETHREAD_Set(void);

/******************************************************************************
*  Function Name : MHCP_RECURSIVETHREAD_Get
*****************************************************************************/
/*!
*  \brief        dummy function( used in fusion port).this is to get the recursive attribute for the thread.
*  \param[in]
*  \return         Returns the status of the request as MHC_API_STATUS.
*                  Possible values are
*                     MHC_API_STATUS_OK - Request executed successfully.
*                     MHC_API_STATUS_NOT_OK - Unknown error occurred.
*
*  \pre
*  \post           None.
*
*****************************************************************************/
SYSTEMUTIL_THR_MutexAttr_t* MHCP_RECURSIVETHREAD_Get(void);

/******************************************************************************
 *  Function Name : MHCP_SetModuleTimer
 *****************************************************************************/
 /*!
 *   \brief         This function check the timeout value which need to be set.
 *                  If module timeout & section timeout is Zero, mhc wont set any
 *                  timeout.
 *
 *  \param[in]      module_info - Pointer to the MHC Internal module
 *                        structure which holds the information of the module request
 *                        handle with which alarm handle as to set.
 *  \param[in]      session_flag - External Session flag used to check whether
 *                                 Open filter flag set/reset.
 *
 *  \return
 *
 *****************************************************************************/
MHC_API_STATUS MHCP_SetModuleTimer (
                    MHC_INT_MODULE_INFO *   module_info,
                    uint32_t                session_flag);

/******************************************************************************
 *  Function Name : MHCP_SFM_CreateSession
 *****************************************************************************/
 /*!
 *   \brief         This function creats a session for section filter module.
 *
 *  \param[in]      media_connection - handle to media connection
 *
 *  \return         Returns the status of the request as MHC_API_STATUS.
 *                  Possible values are
 *                     MHC_API_STATUS_OK - Request executed successfully.
 *                     MHC_API_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
MHC_API_STATUS MHCP_SFM_CreateSession (uint32_t media_connection);

/******************************************************************************
 *  Function Name : MHCP_SFM_DestroySession
 *****************************************************************************/
 /*!
 *   \brief         This function destroys SFM session.
 *
 *  \param[in]      sfm_session_handle - handle to the sfm session
 *                              that needs to be deleted
 *
 *  \return         Returns the status of the request as MHC_API_STATUS.
 *                  Possible values are
 *                     MHC_API_STATUS_OK - Request executed successfully.
 *                     MHC_API_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
MHC_API_STATUS MHCP_SFM_DestroySession (uint32_t sfm_session_handle);

/*******************************************************************************
 *  Function Name: MHCP_SetModuleCycleMultiplier
 ******************************************************************************/
 /*!
  * \brief          This function sets module cycle multiplier to be used along with
  *                 module period to calculate timeout along with section timeout.
  *
  * \param[in]      module_cycle_multiplier - Module cycle multiplier.
  *
  * \return         None
  *****************************************************************************/
void MHCP_SetModuleCycleMultiplier(uint32_t module_cycle_multiplier);

/******************************************************************************
*  Function Name : MHCP_RequestAllModules
*****************************************************************************/
/*!
*  \brief          This function shall place a request to acquire the MHC
*                  section with the given parameter. Middleware shall filter
*                  the section based on the given pid, table_id, app_id,
*                  using given media connection.
*                  Once the request is successfully registered, middleware shall
*                  return a valid request handle that will be used for further
*                  communications.
*                  This is a synchronous call.
*
*  \param[out]     request_handle   - Once the request is successfully register
*                  by middleware, it shall return a valid handle to MHC.
*                  This will be used by MHC for future communication.
*                  This shall be an unique handle to each request.
*  \param[in]      sfm_req_module_handle - This is module handle (user data) that
*                  shall be provided to the MHC through callback function.
*  \param[in]      session_info - Pointer to the MHC Internal session
*                        structure
*  \param[in]      table_id       - Table ID of MHC, it is fixed to be 0x9E as
*                                   per MHC  specification.
*  \param[in]      section_callback_fnc - Callback function to be called by
*                  middleware on acquisition of requested section.
*
*  \return         Returns the status of the request as MHC_API_STATUS.
*                  Possible values are
*                    MHC_API_STATUS_OK - Request executed successfully.
*                    MHC_API_STATUS_NOT_OK - Unknown error occurred
*
*  \pre            None.
*
*  \post           Given section request will be registered with the middleware.
*
*****************************************************************************/

MHC_API_STATUS MHCP_RequestAllModules (
                    MHC_API_TAG *               request_handle,
                    MHC_API_HANDLE              sfm_req_module_handle,
                    MHC_INT_SESSION_INFO *      session_info,
                    UBYTE                       table_id,
                    MHCX_SECTION_CALLBACK       section_callback_fnc);


/*! @} */
#endif /* __INC_MHC_PORT_INT__ */

#ifdef __cplusplus

}

#endif /* __INC_MHC_PORT_INT__ */


