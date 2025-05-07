/*
   Copyright (c) NDS Limited 2013

   P R O P R I E T A R Y  &  C O N F I D E N T I A L

   The copyright of this code and related documentation together with
   any other associated intellectual property rights are vested in
   NDS Limited and may not be used except in accordance with the terms
   of the licence that you have entered into with NDS Limited.
   Use of this material without an express licence from NDS Limited
   shall be an infringement of copyright and any other intellectual
   property rights that may be incorporated with this material.
*/

/**************************************************************************************************
 *  INCLUDES                                                                                      *
 **************************************************************************************************/
#include <pthread.h>

#include "diag_log.h"
#include "diag_common.h"
#include "sfm_api_mpeg.h"
#include "mhc_internal.h"

/**************************************************************************************************
 *  TYPEDEFS AND MACROS                                                                           *
 **************************************************************************************************/

/**
 * @brief Structure to represent the calback section parameters
 */
typedef struct mhc_mock_sfm_section_tag
{
    uint32_t                        ms_delay;           /**< The delay in ms before sending the response back to the callback */
    SYSTEM_STATUS                   status;             /**< The status to send back to the callback */
    uint32_t                        section_length;     /**< The length of the section */
    uint8_t                         *p_section_data;    /**< The section data */
    uint32_t                        when;               /**< When the section has to be returned through section callback. */
    struct mhc_mock_sfm_section_tag *next;
} MHC_MOCK_SFM_SECTION;

/**
 * @brief The callback function to set the section data to return for a user request
 *
 * @param[in]      request_handle            Handle of request
 * @param[in]      media_connection_handle   The media connection the request has been made on
 * @param[in]      p_filter_params           The filter parameters for the request
 * @param[in,out]  p_total_items             When in, the number of available sections. On out, the number of populated sections
 * @param[out]     p_sections                The section data to be returned.
 *
 * @return  0, On success.
 * @return -1, On error.
 */
typedef void (*MHC_MOCK_SFM_USER_REQUEST_HANDLER)(SFM_API_REQUEST_HANDLE                 request_handle,
                                                  MCM_MEDIACONN_HANDLE                   media_connection_handle,
                                                  SFM_API_MPEG_UserDefinedSectionFilter *p_filter_params,
                                                  uint32_t                              *p_total_items,
                                                  MHC_MOCK_SFM_SECTION                  *p_sections);

/**************************************************************************************************
 *  External interfaces.
 **************************************************************************************************/

/**
 * @brief Initial mock sfm interfaces.
 */
MHC_INT_STATUS  MHC_MOCK_SFM_Init(void);

/**
 * @brief Terminate mock sfm interfaces.
 */
MHC_INT_STATUS MHC_MOCK_SFM_Term(void);

/**
 * @brief Initialise mock SFM thread.
 */
MHC_INT_STATUS MHC_MOCK_SFM_THREAD_Init(void);

/**
 * @brief Terminate SFM mock thread.
 */
MHC_INT_STATUS MHC_MOCK_SFM_THREAD_Term(void);

/**
 * @brief Register user defined section request. This function will be called to
 *        when user defined section request is called.
 *
 * @param[in]   user_request_cb     User request callback.
 *
 * @retval #MHC_INT_STATUS_OK      If un-register is successful.
 * @retval #MHC_INT_STATUS_NOT_OK  In case of any failure.
 */
MHC_INT_STATUS MHC_MOCK_SFM_RegisterUserRequestCb(MHC_MOCK_SFM_USER_REQUEST_HANDLER user_request_cb);

/**
 * @brief Un-register given user request callback.
 *
 * @param[in]   user_request_cb User request callback registered already.
 *
 * @retval #MHC_INT_STATUS_OK      If un-register is successful.
 * @retval #MHC_INT_STATUS_NOT_OK  In case of any failure.
 */
MHC_INT_STATUS MHC_MOCK_SFM_UnRegisterUserRequestCb(MHC_MOCK_SFM_USER_REQUEST_HANDLER user_request_cb);



