/**
 * @mainpage Introduction
 * <p>The QuickSet API fully supports all the features available in QuickSet v3.8. This API Reference
 * is organized by module type. Each module (or feature Engine) is a group of functions that support a specific primary feature of
 * QuickSet. Each module contains methods and usage examples. This reference provides a detailed explanation
 * of the various APIs provided by QuickSet along with use cases. It also provides recommended implementations
 * for the target platform</p>
 */
/**
 * @file        qsp_core.h
 * @brief       QuickSet functions.
 */

/*
 * Copyright 2016 Universal Electronics Inc. All Rights
 * Reserved.
 *
 * NOTICE:  You are permitted to use this file only in
 * accordance with the terms of the Universal Electronic Inc.
 * license agreement under which it was obtained.
 * Redistribution, publication, or distribution in any form is
 * not permitted without a separate license.
 *
 * THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDER(S) "AS IS"
 * AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT
 * LIMITED TO, THE IMPLIED WARRANTIES OF MERCHANTABILITY AND
 * FITNESS FOR A PARTICULAR PURPOSE ARE DISCLAIMED. IN NO EVENT
 * SHALL THE COPYRIGHT OWNER(S) BE LIABLE FOR ANY DIRECT,
 * INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL
 * DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF
 * SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR PROFITS;
 * OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF
 * LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT
 * (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF
 * THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY
 * OF SUCH DAMAGE.
 */

#ifndef __qsp_core_h_
#define __qsp_core_h_

#include "uei_types.h"


#ifdef __cplusplus
extern "C"
{
#endif

/*
********************************************************************************
* Constants/Macros.
********************************************************************************
*/
/*
********************************************************************************
* Prototypes.
********************************************************************************
*/

/**
 * @defgroup ControlPlusEngine Control+ Engine with IR & CEC Services
 * @brief Powered by local SDK, enabling full execution of commands and control of devices.
 * @{
 */

/** @} */ /* end of ControlPlusEngine */

/**
 * @defgroup DiscoveryEngine Discovery Engine
 * @brief Automatically detects connected devices through a series of HDMI fingerprints and through IP fingerprints (Online Only).
 * @{
 */

/** @} */ /* end of DiscoveryEngine */

/**
 * @defgroup SearchEngine Search Engine
 * @brief A wizard driven “search engine” for infrared codes - allows users to quickly narrow down the list of eligible codesets for their device based on
 *  a series of optimized key tests.
 * @{
 */

/** @} */ /* end of SearchEngine */


/**
 * @defgroup PrioritizationEngine Prioritization Engine
 * @brief Intelligent filtering and prioritization based on market &  location specific meta-data to show only what is relevant.
 * @{
 */

/** @} */ /* end of PrioritizationEngine */


/**
 * @defgroup ActivityEngine Activity Engine
 * @brief For automatic generation and management of optimized configurations -
 * allows for automatic generation and control of activities, including OTV and
 * Original Service Provider Labels to provide a familiar user interface (Online Only).
 * @{
 */

/** @} */ /* end of ActivityEngine */


/**
 * @defgroup Predictive Predictive Engine
 * @brief These APIs will provide the predictive device characteristics and capabilities ( Attributes )
 * with level of confidence (Online Only).
 * @{
 */

/** @} */ /* end of Predictive */


/**
 * @defgroup AirCon Complex AirCon Engine
 * @brief Enables control of state driven Air Conditioning products.
 * @{
 */

/** @} */ /* end of AirCon */


/**
 * @defgroup ConfigurationSharing Configuration Sharing Engine
 * @brief Enhanced XML configuration format for backup and synchronization across screens.
 * @{
 */

/** @} */ /* end of ConfigurationSharing */



/**
 * @defgroup WebServices_Access QuickSet Cloud Access
 * @brief This module identifies the functions with which to obtain online database look up.
 * @{
 */

/** @} */ /* end of WebServices_Access */




/**
 * @defgroup SetupandInitialization Setup and Initialization
 * @ingroup ControlPlusEngine
 * @brief This module identifies the functions that are used to initialize QuickSet.
 * QuickSet requires that the caller obtain a session ID and pass it to the QuickSet APIs. Only one session
 * is allowed.
 * @{
 */

/**
 * @brief       Obtain a lookup session. This session ID
 *              is required for all QuickSet APIs. Until QSP_release_lookup_session is called all other
 *              QSP clients, including automatic detection in Control Plus Technology, will be unavailable.
 *              It is recommended that a lookup session be released as soon as possible.
 *
 * @param       in_config_path Path to configuration file.
 * @param       in_mode Session mode.
 * @param       out_session Session ID used with other QSP APIs.
 * @since       4.0
 * @return      Result code.
 */
LIBQSP_API
UEI_result_t  QSP_get_lookup_session(UEI_name_t in_config_path, QSP_session_mode_t in_mode,
                                     UEI_session_t *out_session );

/**
 * @brief       See QSP_get_lookup_session().
 *
 * @param       session_type Type of lookup session to get
 * @param       in_config_path Path to configuration file.
 * @param       in_mode Session mode.
 * @param       timeout Time in sec to wait (0 means no wait).
 * @param       out_session Session ID used with other QSP APIs.
 * @since       3.0
 * @return      Result code.
 */
LIBQSP_API
UEI_result_t QSP_get_and_wait_for_lookup_session(UEI_name_t in_config_path, QSP_session_mode_t in_mode,
    UEI_s32 timeout, UEI_session_t *out_session);

/**
 * @brief       <a name="REF3_QSP_release_lookup_session"></a>End a QuickSet setup session.
 * @param       in_session the session ID.
 * @since       3.0
 * @return      Result code.
 * @see         <a href="../../resource/samples/QSP_release_lookup_session.html#BM_QSP_release_lookup_session">Usage example</a>
 */
LIBQSP_API
UEI_result_t QSP_release_lookup_session( UEI_session_t in_session );


/**
 * @brief       Update an valid session's query mode, local, online, or auto
 *
 * @param       in_session the session ID.
 * @param       in_mode Session mode.
 * @since       3.4
 * @return      Result code.
 */
LIBQSP_API
UEI_result_t QSP_set_session_mode( UEI_session_t in_session, QSP_session_mode_t in_mode );


/**
 * @brief       <a name="REF3_QSP_get_version_string"></a>Return the QuickSet version string.
 * @param       in_session Session ID.
 * @param       out_version Version string. Do not release the
 *              memory occupied by the string.
 * @since       3.0
 * @return      Result code.
 * @see         <a href="../../resource/samples/QSP_get_version_string.html#BM_QSP_get_version_string">Usage example</a>
 */
LIBQSP_API
UEI_result_t QSP_get_version_string( UEI_session_t in_session, UEI_name_t *out_version );

/**
 * @brief       <a name="REF3_QSP_get_local_db_version_string"></a>Return the local QuickSet database version
 *              string.
 * @param       in_session Session ID.
 * @param       out_db_version Version string. Do not release the
 *              memory occupied by the string.
 * @since       3.0
 * @return      Result code.
 * @see         <a href="../../resource/samples/QSP_get_local_db_version_string.html#BM_QSP_get_local_db_version_string">Usage example</a>
 */
LIBQSP_API
UEI_result_t QSP_get_local_db_version_string( UEI_session_t in_session, UEI_name_t *out_db_version );

/**
 * @brief       <a name="REF3_QSP_get_db_query_mode"></a>Get the current query mode. The query mode is
 *              UEI_query_no_model after 100 codeset downloads is
 *              reached, disabling further downloads until
 *              QSP_db_query_mode_reset is called.
 * @param       in_session The session ID.
 * @param       out_mode One of the following values: \n
 *                  UEI_query_normal - All supported query
 *                      methods are enabled. \n
 *                  UEI_query_no_model - Model data querying
 *                      is disabled. \n
 *                  UEI_query_invalid - QuickSet did not start properly.
 * @since       3.0
 * @return      Result code.
 * @see         <a href="../../resource/samples/QSP_get_db_query_mode.html#BM_QSP_get_db_query_mode">Usage example</a>
 */
LIBQSP_API
UEI_result_t QSP_get_db_query_mode( UEI_session_t in_session, UEI_query_mode_t *out_mode );

/**
 * @brief       <a name="REF3_QSP_db_query_mode_reset"></a>Reset the query mode, and clear the codeset
 *              download counter to 0. When the download counter
 *              reaches 100, further downloads are not allowed
 *              until the query mode is reset via the
 *              in_reset_flag parameter.
 * @param       in_session Session ID.
 * @param       in_reset_flag Has 2 possible values, \n
 *                  UEI_query_reset_normal - Reset the counter
 *                      and set the download threshold to normal (100) \n
 *                  UEI_query_reset_test - reset the counter and
 *                      set the download threshold to test level(5)
 * @since       3.0
 * @return      Result code.
 * @see         <a href="../../resource/samples/QSP_db_query_mode_reset.html#BM_QSP_db_query_mode_reset">Usage example</a>
 * */
LIBQSP_API
UEI_result_t QSP_db_query_mode_reset( UEI_session_t in_session, UEI_query_mode_reset_t in_reset_flag );

/**
 * @brief       <a name="REF3_QSP_get_last_error_name"></a>Gets the error code string for the last
 *              failed method.
 * @param       in_session Session ID.
 * @param       out_name The string version of error code of the last
 *              failed method. Do not release the memory
 *              occupied by the string.
 * @since       3.0
 * @return      Result code.
 * @see         <a href="../../resource/samples/QSP_get_last_error_name.html#BM_QSP_get_last_error_name">Usage example</a>
 */
LIBQSP_API
UEI_result_t QSP_get_last_error_name( UEI_session_t in_session, UEI_name_t *out_name );

/** @} */ /* end of SetupandInitialization */



/**
 * @defgroup Manual_Codeset_Retrieval Manual Codeset Retrieval
 * @ingroup SearchEngine
 * @brief This module identifies the functions with which the user can add, change, or remove devices to QuickSet and its
 * Activities that were not automatically detected. Manual setup can also be used to add
 * additional information about devices that are detected.
 * @{
 */


/**
 * @brief       Add or Update a device. Use
 *              in_json_data_values_str to update attributes may
 *              not listed. Example {
 *              "attr1":"value1","attr2":"value2" }
 * @param       in_session Session ID.
 * @param       in_device_type Device type name, i.e. "TV".
 * @param       in_brand Brand name.
 * @param       in_json_data_values_str data value pair json
 *                                      string (optional, can be
 *                                      NULL. Empty value string
 *                                      clears the device
 *                                      attribute ).
 * @param       in_codeset_name Codeset name.
 * @param       in_physical_address Device physical address
 *              (optional, may be NULL).
 * @param       in_clear_existing, set to UEI_true if need to
 *                               clear the existing data.
 * @since       3.7.2
 * @return      Result code.
 */

LIBQSP_API
UEI_result_t
QSP_add_device_with_attr( UEI_session_t                     in_session,
                          UEI_name_t                        in_device_type,
                          UEI_name_t                        in_brand,
                          UEI_name_t                        in_json_data_values_str,
                          UEI_name_t                        in_codeset_name,
                          UEI_name_t                        in_physical_address,
                          UEI_device_idx_t                  in_device_index,
                          UEI_u32                           in_user_ctrl_mask,
                          UEI_size_t                        in_activity_count,      /* activity count           */
                          const UEI_device_activity_t *in_activity_data,      /* activity data            */
                          UEI_size_t                        in_ard_count,
                          const UEI_u32 *in_ard_data,
                          UEI_dev_add_method_t              in_add_method,
                          UEI_bool_t                        in_clear_existing );


/**
 * @brief       Create a UCP device from information collected
 *              with the QSP APIs.
 * @param       in_session Session ID.
 * @param       in_device_type Device type name, i.e. "TV".
 * @param       in_brand Brand name.
 * @param       in_model Model name (optional, may be NULL).
 * @param       in_codeset_name Codeset name.
 * @param       in_physical_address Device physical address
 *              (optional, may be NULL).
 * @since       3.0
 * @return      Result code.
 */
LIBQSP_API
UEI_result_t QSP_add_device( UEI_session_t in_session, UEI_name_t in_device_type, UEI_name_t in_brand, UEI_name_t in_model, UEI_name_t in_codeset_name, UEI_name_t in_physical_address );


/**
 * @brief       <a name="REF3_QSP_retrieve_device_types_total"></a>Retrieve the total number of device types in the
 *              local database.
 * @param       in_session Session ID.
 * @param       out_device_types_count Number of device types
 *              in the database.
 * @since       3.0
 * @return      Result code.
 * @see         <a href="../../resource/samples/QSP_retrieve_device_types_total.html#BM_QSP_retrieve_device_types_total">Usage example</a>
 */
LIBQSP_API
UEI_result_t QSP_retrieve_device_types_total( UEI_session_t in_session, UEI_u32 *out_device_types_count );

/**
 * @brief       <a name="REF3_QSP_get_device_type_name"></a>Retrieve the device type name at the specified
 *              index.
 * @param       in_session Session ID.
 * @param       in_device_index Index of device type name to
 *              retrieve. Valid values are from 0..N-1, where N
 *              is the out_device_types_count parameter returned
 *              by #QSP_retrieve_device_types_total.
 * @param       out_device_name Name of device type at index. Do
 *                              not free this memory.
 * @since       3.0
 * @return      Result code.
 * @see         <a href="../../resource/samples/QSP_get_device_type_name.html#BM_QSP_get_device_type_name">Usage example</a>
 */
LIBQSP_API
UEI_result_t QSP_get_device_type_name( UEI_session_t in_session, UEI_index_t in_device_index, UEI_name_t *out_device_name );

/**
 * @brief       <a name="REF3_QSP_retrieve_brands_total"></a>Retrieve the number of brands associated with
 *              the specified device type and starting with the
 *              specified prefix.
 * @param       in_session Session ID.
 * @param       in_device_type_name Device type name.
 * @param       in_prefix Brand prefix.
 * @param       in_flags For online or auto modes, determines
 *              how online data is merged with the local data. \n
 *               UEI_append - discards the data common to
 *                  local database and appends the rest to the
 *                  internal data cache. \n
 *               UEI_replace - replaces the existing data
 *                  list with the new data from online database. \n
 *               UEI_exclude_old - discards the data common to
 *                  local database and replaces the internal cache
 *                  with data only available in the online
 *                  database.
 * @param       out_brands_count Number of brands that match.
 * @since       3.0
 * @return      Result code.
 * @see         <a href="../../resource/samples/QSP_retrieve_brands_total.html#BM_QSP_retrieve_brands_total">Usage example</a>
 */
LIBQSP_API
UEI_result_t QSP_retrieve_brands_total( UEI_session_t in_session, UEI_name_t in_device_type_name, UEI_name_t in_prefix, UEI_data_flag_t in_flags, UEI_u32 *out_brands_count );

/**
 * @brief       <a name="REF3_QSP_get_brand_name"></a>Get the brand name at the specified index.
 * @param       in_session Session ID.
 * @param       in_brand_index Index of brand. Valid values are
 *              from 0..N-1 where N is the out_brands_count
 *              value returned by #QSP_retrieve_brands_total.
 * @param       out_name Name of brand. Do not free this memory.
 * @since       3.0
 * @return      Result code.
 * @see         <a href="../../resource/samples/QSP_get_brand_name.html#BM_QSP_get_brand_name">Usage example</a>
 */
LIBQSP_API
UEI_result_t QSP_get_brand_name( UEI_session_t in_session, UEI_index_t in_brand_index, UEI_name_t *out_name );

/**
 * @brief       <a name="REF3_QSP_get_provider_name"></a>Get the provider name at the specified index.
 * @param       in_session Session ID.
 * @param       in_provider_index Index of provider. Valid
 *              values are 0..N-1 where N is the
 *              out_providers_count result from
 *              #QSP_online_retrieve_providers_total.
 * @param       out_name Name of provider. Do not release the
 *              memory used by the string.
 * @since       3.0
 * @return      Result code.
 * @see         <a href="../../resource/samples/QSP_get_provider_name.html#BM_QSP_get_provider_name">Usage example</a>
 */
LIBQSP_API
UEI_result_t QSP_get_provider_name( UEI_session_t in_session, UEI_index_t in_provider_index, UEI_name_t *out_name );

/**
 * @brief       <a name="REF3_QSP_retrieve_models_total"></a>Retrieve the number of models from the database
 *              for the brand identified by the brand index.
 * @param       in_session Session ID.
 * @param       in_brand_index Index of brand.
 * @param       in_prefix Prefix of the model. Online searching
 *              requires at least 3 characters in the prefix.
 * @param       in_flags This flag defines as to how to
 *              treat the data obtained from the online
 *              database. \n
 *               UEI_append - discards the data common to
 *                  local database and appends the rest to the
 *                  internal data cache. \n
 *               UEI_replace - replaces the existing data
 *                  list with the new data from online database. \n
 *               UEI_exclude_old - discards the data common to
 *                  local database and replaces the internal cache
 *                  with data only available in the online
 *                  database.
 * @param       out_model_count The model count.
 * @since       3.0
 * @return      Result code.
 * @see         <a href="../../resource/samples/QSP_retrieve_models_total.html#BM_QSP_retrieve_models_total">Usage example</a>
 */
LIBQSP_API
UEI_result_t QSP_retrieve_models_total( UEI_session_t in_session, UEI_index_t in_brand_index, UEI_name_t in_prefix, UEI_data_flag_t in_flags, UEI_u32 *out_model_count );

/**
 * @brief       <a name="REF3_QSP_get_model_name"></a>Get the model name at the specified index.
 * @param       in_session Session ID.
 * @param       in_model_index Index of model. Valid values are
 *              from 0..N-1, where N is the out_model_count
 *              value from #QSP_retrieve_models_total.
 * @param       out_name Name of model. Do not free this memory.
 * @since       3.0
 * @return      Result code.
 * @see         <a href="../../resource/samples/QSP_get_model_name.html#BM_QSP_get_model_name">Usage example</a>
 */
LIBQSP_API
UEI_result_t QSP_get_model_name( UEI_session_t in_session, UEI_index_t in_model_index, UEI_name_t *out_name );

/**
 * @brief       <a name="REF3_QSP_get_model_fuzzy_value"></a>Get the fuzzy value of the model at the
 *              specified index.
 * @param       in_session Session ID.
 * @param       in_model_index Index of model.
 * @param       out_fuzzy_value Fuzzy value of model. The value
 *              ranges from 0 (no match) to 100 (full match),
 *              depending on how well the model matches the
 *              in_prefix parameter to
 *              #QSP_retrieve_models_total.
 * @since       3.0
 * @return      Result code.
 * @see         <a href="../../resource/samples/QSP_get_model_fuzzy_value.html#BM_QSP_get_model_fuzzy_value">Usage example</a>
 */
LIBQSP_API
UEI_result_t QSP_get_model_fuzzy_value( UEI_session_t in_session, UEI_index_t in_model_index, UEI_u32 *out_fuzzy_value );

/**
 * @brief       <a name="REF3_QSP_retrieve_codesets_by_model_total"></a>Retrieve codesets with the selected model index.
 * @param       in_session Session ID.
 * @param       in_model_index Index of model. Valid values are
 *              from 0..N-1, where N is the out_model_count
 *              value from #QSP_retrieve_models_total.
 * @param       out_codeset_count Number of codesets available.
  * @since       3.0
 * @return      Result code.
 * @see         <a href="../../resource/samples/QSP_retrieve_codesets_by_model_total.html#BM_QSP_retrieve_codesets_by_model_total">Usage example</a>
 */
LIBQSP_API
UEI_result_t QSP_retrieve_codesets_by_model_total( UEI_session_t in_session, UEI_index_t in_model_index, UEI_u32 *out_codeset_count );

/**
 * @brief       <a name="REF3_QSP_retrieve_codesets_by_brand_total"></a>Retrieves the codeset with the selected brand
 *              index.
 * @param       in_session Session ID.
 * @param       in_brand_index Index of model. Valid values are
 *              from 0..N-1, where N is the out_model_count
 *              value from #QSP_retrieve_models_total.
 * @param       out_codeset_count Number of codesets available.
 * @since       3.0
 * @return      Result code.
 * @see         <a href="../../resource/samples/QSP_retrieve_codesets_by_brand_total.html#BM_QSP_retrieve_codesets_by_brand_total">Usage example</a>
 */
LIBQSP_API
UEI_result_t QSP_retrieve_codesets_by_brand_total( UEI_session_t in_session, UEI_index_t in_brand_index, UEI_u32 *out_codeset_count );

/**
 *
 * @brief       <a name="REF3_QSP_get_codeset_name"></a>Gets the codeset name string from the retrieved
 *              results of the method
 *              QSP_retrieve_codesets_by_brand_total.
 * @param       in_session Session ID.
 * @param       in_codeset_index The index of codeset
 *              needed. Valid index must be between 0..N-1 where
 *              N is the out_codeset_count returned by
 *              QSP_retrieve_codesets_by_brand_total or
 *              QSP_retrieve_codesets_by_model_total. A special
 *              index of -1 can be passed in to get the "next"
 *              codeset name.
 * @param       out_codeset_name Name of the codeset. The
 *              caller must not release this memory.
 * @since       3.0
 * @return      Result code.
 * @see         <a href="../../resource/samples/QSP_get_codeset_name.html#BM_QSP_get_codeset_name">Usage example</a>
 */
LIBQSP_API
UEI_result_t QSP_get_codeset_name( UEI_session_t in_session, UEI_index_t in_codeset_index, UEI_name_t *out_codeset_name );

/**
 *
 * @brief       <a name="REF3_QSP_get_codesets_total"></a>Gets
 *              the total codeset count from the retrieved
 *              results of the method
 *              QSP_retrieve_codesets_by_brand_total or
 *              QSP_retrieve_codesets_by_model_total.
 * @param       in_session Session ID.
 * @param       out_codeset_count number of codesets.
 * @since       3.8
 * @return      Result code.
 * @see         <a href="../../resource/samples/QSP_get_codeset_name.html#BM_QSP_get_codeset_name">Usage example</a>
 */
LIBQSP_API
UEI_result_t QSP_get_codesets_total( UEI_session_t in_session, UEI_size_t *out_codeset_count );

/**
* @brief       <a name="REF3_QSP_retrieve_codesets_by_model_search"></a>Retrieves codeset list for given brand index and
*              model search string. The search result list can
*              be modified using the in_fuzzy_threshold value.
*              All the searched model names must have fuzzy
*              values great than or equal to fuzzy_threshold to
*              be returned in this codeset list.
* @param       in_session Session ID.
* @param       in_brand_index Index of brand.
* @param       in_model_prefix The prefix of the model name.
*              For online queries the in_model_prefix must be 3
*              characters or longer.
* @param       in_fuzzy_threshold Minimum fuzzy threshold
*              value for model search. Only models that have an
*              equal or greater value than in_fuzzy_threshold
*              will be returned.
* @param       out_codeset_count Number of codesets available.
* @since       3.0
* @return      Result code.
* @see         <a href="../../resource/samples/QSP_retrieve_codesets_by_model_search.html#BM_QSP_retrieve_codesets_by_model_search">Usage example</a>
*/
LIBQSP_API
UEI_result_t QSP_retrieve_codesets_by_model_search( UEI_session_t in_session, UEI_index_t in_brand_index, UEI_name_t in_model_prefix, UEI_index_t in_fuzzy_threshold, UEI_u32 *out_codeset_count );

/**
 * @brief       <a name="REF3_QSP_cancel_online_request"></a>Request cancellation of an online query. This function
 *              MUST be called from a separate thread, not from
 *              the thread which is issuing an online request to
 *              the server.
 * @param       in_session Session ID.
 * @since       3.0
 * @return      Result code.
 * @see         <a href="../../resource/samples/QSP_cancel_online_request.html#BM_QSP_cancel_online_request">Usage example</a>
 */
LIBQSP_API
UEI_result_t QSP_cancel_online_request( UEI_session_t in_session );

/**
 * @brief       <a name="REF3_QSP_send_codeset"></a>Sends the codeset binary code to the 2 way
 *              enabled remote control device.
 * @param       in_session Session ID.
 * @param       in_codeset_index Index of codeset. Valid
 *              values must be between 0..N-1 where N is the
 *              out_codeset_count returned by
 *              #QSP_retrieve_codesets_by_brand_total or
 *              #QSP_retrieve_codesets_by_model_total.
 * @param       in_mode_key The mode key on the target
 *              remote to be programmed. Valid values are:
 *                  unlocked - Unspecified mode key, program
 *                      basic remote functionality. \n
 *                  cable_mode - Cable button. \n
 *                  tv_mode - TV button. \n
 *                  dvd_mode - DVD button. \n
 *                  aud_mode - Audio/AVR mode. \n
 *                  aux_mode  - Auxiliary mode. \n
 *                  sat_mode - Satellite mode. \n
 *                  aux2_mode - Auxiliary mode 2. \n
 *                  aux3_mode - Auxiliary mode 3. \n
 * @since       3.0
 * @return      Result code.
 * @see         <a href="../../resource/samples/QSP_send_codeset.html#BM_QSP_send_codeset">Usage example</a>
 */
LIBQSP_API
UEI_result_t QSP_send_codeset( UEI_session_t in_session, UEI_index_t in_codeset_index, remote_mode_t in_mode_key );

/**
 * @brief       <a name="REF3_QSP_send_codeset_by_name"></a>Sends the codeset binary code to the 2 way
 *              enabled remote control device.
 * @param       in_session Session ID.
 * @param       in_codeset_name Name of codeset. Valid values
 *              are the out_codeset_name parameter from
 *              #QSP_get_codeset_name.
 * @param       in_mode_key The mode key on the target
 *              remote to be programmed. Valid values are:
 *                  unlocked - Unspecified mode key, program
 *                      basic remote functionality. \n
 *                  cable_mode - Cable button. \n
 *                  tv_mode - TV button. \n
 *                  dvd_mode - DVD button. \n
 *                  aud_mode - Audio/AVR mode. \n
 *                  aux_mode  - Auxiliary mode. \n
 *                  sat_mode - Satellite mode. \n
 *                  aux2_mode - Auxiliary mode 2. \n
 *                  aux3_mode - Auxiliary mode 3. \n
 * @since       3.0
 * @return      Result code.
 * @see         <a href="../../resource/samples/QSP_send_codeset_by_name.html#BM_QSP_send_codeset_by_name">Usage example</a>
 */
LIBQSP_API
UEI_result_t QSP_send_codeset_by_name( UEI_session_t in_session, UEI_name_t in_codeset_name, remote_mode_t in_mode_key );

/**
 * @brief       <a name="REF3_QSP_get_codeset_binary"></a>Retrieves codeset in binary form. This API
 *              is for remote (non-IR Blaster) products only.
 *              For IR Blaster products #QSP_send_codeset or
 *              #QSP_send_codeset_by_name is to be used.
 * @param       in_session Session ID.
 * @param       in_codeset_name Name of codeset. Valid values
 *              are the out_codeset_name parameter from
 *              #QSP_get_codeset_name.
 * @param       out_buffer Codeset binary buffer. This buffer
 *              is owned by QuickSet and should not be released.
 *              If you want a copy of the buffer, make the copy
 *              immediately after this call.
 * @param       out_buffer_size Size of the binary buffer.
 * @since       3.0
 * @return      Result code.
 * @see         <a href="../../resource/samples/QSP_get_codeset_binary.html#BM_QSP_get_codeset_binary">Usage example</a>
 */
LIBQSP_API
UEI_result_t QSP_get_codeset_binary( UEI_session_t in_session, UEI_name_t in_codeset_name, UEI_u8 **out_buffer, UEI_s32 *out_buffer_size );

/**
 * @brief       Retrieves codeset in binary in ZipIR form. If
 *              locally not found, and online access is
 *              available, then downloads from web server.
 * @param       in_session Session ID.
 * @param       in_codeset_name Name of codeset. Valid values
 *              are the out_codeset_name parameter from
 *              #QSP_get_codeset_name.
 * @param       out_buffer Codeset binary buffer. This buffer
 *              is owned by QuickSet and should not be released.
 *              If you want a copy of the buffer, make the copy
 *              immediately after this call.
 * @param       out_buffer_size Size of the binary buffer.
 * @since       3.1
 * @return      Result code.
 */
LIBQSP_API
UEI_result_t QSP_get_codeset_binary_zipir( UEI_session_t in_session, UEI_name_t in_codeset_name, UEI_u8 **out_buffer, UEI_s32 *out_buffer_size );

/**
 * @brief       Retrieves codeset in binary form from the web
 *              services given the blaster product id for the
 *              codeset to be downloaded. This API is for remote
 *              products only. For Blaster products
 *              QSP_send_codeset or QSP_send_codeset_by_name is
 *              to be used.  The returned buffer must be
 *              released by the caller using free().
 * @param       in_session Session ID.
 * @param       in_codeset_name. Name of codeset.
 * @param       in_blaster_id. Blaster product id.
 * @param       out_buffer. Codeset binary buffer. This buffer
 *              should be released by the caller using free().
 * @param       out_buffer_size. Size of the binary buffer.
 * @since       3.1
 * @return      Result code.
 */
LIBQSP_API
UEI_result_t QSP_online_get_codeset_binary_by_blaster_id( UEI_session_t in_session, UEI_name_t in_codeset_name, UEI_name_t in_blaster_id, UEI_u8 **out_buffer, UEI_s32 *out_buffer_size );

/**
 * @brief       Retrieves codeset in binary form from the
 *              specified file. This API is for remote products
 *              only. For Blaster products QSP_send_codeset or
 *              QSP_send_codeset_by_name is to be used. This API
 *              does not require a UEI_session_t argument, and
 *              unlike other QSP APIs does not keep ownership of
 *              the returned buffer. The returned buffer must be
 *              released by the caller using free().
 * @param       in_config_file_path. Path to config file.
 * @param       in_codeset_name. Name of codeset.
 * @param       in_db_file_name. Full path and filename of the
 *              database file to use.
 * @param       out_buffer. Codeset binary buffer. This buffer
 *              should be released by the caller using free().
 * @param       out_buffer_size. Size of the binary buffer.
 * @ingroup     Private
 * @since       3.0
 * @return      Result code.
 */
LIBQSP_API
UEI_result_t QSP_get_codeset_binary_from_file( UEI_name_t in_config_file_path,
                                               UEI_name_t in_codeset_name,
                                               UEI_name_t in_db_file_name,
                                               UEI_u8 **out_buffer,
                                               UEI_s32 *out_buffer_size );

/**
 * @brief       <a name="REF3_QSP_option_set_minimum_fuzzy_threshold"></a>Sets the minimum allowed fuzzy logic threshold.
 *              This only affects the #QSP_retrieve_models_total
 *              method. All the returned model names will have
 *              fuzzy values great than or equal to the minimum
 *              threshold.
 * @param       in_session Session ID.
 * @param       in_threshold Threshold value. Valid values are
 *              from 0..100.
 * @since       3.0
 * @return      Result code.
 * @see         <a href="../../resource/samples/QSP_option_set_minimum_fuzzy_threshold.html#BM_QSP_option_set_minimum_fuzzy_threshold">Usage example</a>
 */
LIBQSP_API
UEI_result_t QSP_option_set_minimum_fuzzy_threshold( UEI_session_t in_session, UEI_u32 in_threshold );

/**
 * @brief       <a name="REF3_QSP_option_get_minimum_fuzzy_threshold"></a>Gets the minimum allowed fuzzy logic threshold.
 * @param       in_session Session ID.
 * @param       out_threshold Threshold value.
 * @since       3.0
 * @return      Result code.
 * @see         <a href="../../resource/samples/QSP_option_get_minimum_fuzzy_threshold.html#BM_QSP_option_get_minimum_fuzzy_threshold">Usage example</a>
 */
LIBQSP_API
UEI_result_t QSP_option_get_minimum_fuzzy_threshold( UEI_session_t in_session, UEI_u32 *out_threshold );

/**
 * @brief       <a name="REF3_QSP_option_set_fuzzy_properties"></a>Sets the fuzzy logic search properties. Flags
 *              can be combined for multiple properties.
 * @param       in_session Session ID.
 * @param       in_flags Flags value. See #ueic_fuzzyFlags_t.
 * @since       3.0
 * @return      Result code.
 * @see         <a href="../../resource/samples/QSP_option_set_fuzzy_properties.html#BM_QSP_option_set_fuzzy_properties">Usage example</a>
 */
LIBQSP_API
UEI_result_t QSP_option_set_fuzzy_properties( UEI_session_t in_session, ueic_fuzzyFlags_t in_flags );

/**
 * @brief       <a name="REF3_QSP_option_get_fuzzy_properties"></a>Gets the fuzzy logic search properties.
 * @param       in_session Session ID.
 * @param       out_flags Flags value. See #ueic_fuzzyFlags_t.
 * @since       3.0
 * @return      Result code.
 * @see         <a href="../../resource/samples/QSP_option_get_fuzzy_properties.html#BM_QSP_option_get_fuzzy_properties">Usage example</a>
 */
LIBQSP_API
UEI_result_t QSP_option_get_fuzzy_properties( UEI_session_t in_session, ueic_fuzzyFlags_t *out_flags );


/** @} */ /* end of Manual_Codeset_Retrieval */

/**
 * @defgroup Status Status
 * @ingroup ControlPlusEngine
 * @brief This module identifies functions that return information about the last selected brand, codeset, device, or model.
 * @{
 */
/**
 * @brief       <a name="REF3_QSP_status_device_type"></a>Return the last selected device type by the
 *              method #QSP_retrieve_brands_total.
 * @param       in_session Session ID.
 * @param       out_device_name Device name. The caller must
 *              not free this memory.
 * @since       3.0
 * @return      Result code.
 * @see         <a href="../../resource/samples/QSP_status_device_type.html#BM_QSP_status_device_type">Usage example</a>
 */
LIBQSP_API
UEI_result_t QSP_status_device_type( UEI_session_t in_session, UEI_name_t *out_device_name );

/**
 * @brief       <a name="REF3_QSP_status_brand_name"></a>Return the last selected brand name by the
 *              method #QSP_retrieve_models_total.
 * @param       in_session Session ID.
 * @param       out_brand_name Brand name. The caller must
 *              not free this memory.
 * @since       3.0
 * @return      Result code.
 * @see         <a href="../../resource/samples/QSP_status_brand_name.html#BM_QSP_status_brand_name">Usage example</a>
 */
LIBQSP_API
UEI_result_t QSP_status_brand_name( UEI_session_t in_session, UEI_name_t *out_brand_name );

/**
 * @brief       <a name="REF3_QSP_status_model_name"></a>Return the last selected model name by the
 *              method #QSP_retrieve_codesets_by_model_total.
 * @param       in_session Session ID.
 * @param       out_model_name Model name. The caller must
 *              not free this memory.
 * @since       3.0
 * @return      Result code.
 * @see         <a href="../../resource/samples/QSP_status_model_name.html#BM_QSP_status_model_name">Usage example</a>
 */
LIBQSP_API
UEI_result_t QSP_status_model_name( UEI_session_t in_session, UEI_name_t *out_model_name );

/**
 * @brief       <a name="REF3_QSP_status_model_name"></a>Return the last selected codeset name by the
 *              method #QSP_send_codeset.
 * @param       in_session Session ID.
 * @param       out_codeset_name Codeset name. The caller must
 *              not free this memory.
 * @since       3.0
 * @return      Result code.
 * @see         <a href="../../resource/samples/QSP_status_model_name.html#BM_QSP_status_model_name">Usage example</a>
 */
LIBQSP_API
UEI_result_t QSP_status_codeset_name( UEI_session_t in_session, UEI_name_t *out_codeset_name );

/** @} */ /* end of Status */

/**
 * @defgroup OSM Optimized Setup Maps
 * @ingroup SearchEngine
 * @brief This module identifies the functions with which the user can quickly refine
 * the list of eligible codesets for their device.
 * @{
 */

/**
 * @brief       <a name="REF3_QSP_osm_retrieve_test_keys_total"></a>Returns the total number of IR keys that can be
 *              used for testing the device.
 * @param       in_session Session ID.
 * @param       in_device_name it can be device name for primary codesets or predefined string kstr_UEI_OSM_discrete_cs for discrete codesets.
 * @param       in_brand_name Brand name.
 * @param       out_num_keys Number of keys available for testing.
 * @since       3.0
 * @return      Result code.
 * @see         <a href="../../resource/samples/QSP_osm_retrieve_test_keys_total.html#BM_QSP_osm_retrieve_test_keys_total">Usage example</a>
 */
LIBQSP_API
UEI_result_t QSP_osm_retrieve_test_keys_total( UEI_session_t in_session, UEI_name_t in_device_name, UEI_name_t in_brand_name, UEI_u32 *out_num_keys );

/**
 * @brief       <a name="REF3_QSP_osm_pre_validate_codesets"></a>Retrieves the total number of test keys that can
 *               Marks the input codesets as valid, and all other
 *              codesets as invalid. This call should be made
 *              directly after #QSP_osm_retrieve_test_keys_total().
 * @param       in_session Session ID.
 * @param       in_valid_codesets Array of valid codeset names.
 * @param       in_valid_codesets_count The number of codesets
 *              in the in_valid_codesets array.
 * @since       3.0
 * @return      Result code.
 * @see         <a href="../../resource/samples/QSP_osm_pre_validate_codesets.html#BM_QSP_QSP_osm_pre_validate_codesets">Usage example</a>
 */
LIBQSP_API
UEI_result_t QSP_osm_pre_validate_codesets( UEI_session_t in_session, UEI_name_t *in_valid_codesets, UEI_index_t in_valid_codesets_count );

/**
 * @brief       <a name="REF3_QSP_osm_get_first_test_key"></a>Get the first key to test.
 * @param       in_session Session ID.
 * @param       out_key Key to test.
 * @since       3.0
 * @return      Result code.
 * @see         <a href="../../resource/samples/QSP_osm_get_first_test_key.html#BM_QSP_QSP_osm_get_first_test_key">Usage example</a>
 */
LIBQSP_API
UEI_result_t QSP_osm_get_first_test_key( UEI_session_t in_session, UEI_osm_key_t *out_key );

/**
 * @brief       <a name="REF3_QSP_osm_get_next_test_key"></a>Get the next key to test.
 * @param       in_session Session ID.
 * @param       out_key Next key to test.
 * @since       3.0
 * @return      Result code.
 * @see         <a href="../../resource/samples/QSP_osm_get_next_test_key.html#BM_QSP_osm_get_next_test_key">Usage example</a>
 */
LIBQSP_API
UEI_result_t QSP_osm_get_next_test_key( UEI_session_t in_session, UEI_osm_key_t *out_key );

/**
 * @brief       <a name="REF3_QSP_osm_report_test_result"></a>Reports to QuickSet the testing result of a key.
 * @param       in_session Session ID.
 * @param       in_response User response to key testing. Valid
 *              values are: \n
 *                  WORKED - The user reported that the tested
 *                  key works. \n
 *                  DID_NOT_WORK - The user reported that the
 *                  tested key did not work. \n
 * @param       out_response Next action to take.  \n
 *                  kResult_GET_NEXT - Get the next key for
 *                      testing. \n
 *                  kResult_SUCCESS - A matching codeset was
 *                      found, and testing should stop. \n
 *                  kResult_FAILED - A matching codeset was not
 *                      found, and testing should stop. \n
 *                  kResult_ERROR - An error occurred and
 *                      testing should stop.
 * @since       3.0
 * @return      Result code.
 * @see         <a href="../../resource/samples/QSP_osm_report_test_result.html#BM_QSP_osm_report_test_result">Usage example</a>
 */
LIBQSP_API
UEI_result_t QSP_osm_report_test_result( UEI_session_t in_session, UEI_osm_user_response_t in_response, UEI_osm_test_result_response_t *out_response );

/**
 * @brief       <a name="REF3_QSP_osm_get_current_codeset_name"></a>Return the name of the current codeset being tested.
 * @param       in_session Session ID.
 * @param       out_name Codeset name. The caller must not free
 *              this memory.
 * @since       3.0
 * @return      Result code.
 * @see         <a href="../../resource/samples/QSP_osm_get_current_codeset_name.html#BM_QSP_osm_get_current_codeset_name">Usage example</a>
 */
LIBQSP_API
UEI_result_t QSP_osm_get_current_codeset_name( UEI_session_t in_session, UEI_name_t *out_name );

/**
 * @brief       <a name="REF3_QSP_osm_get_all_active_codeset_names"></a>Return the names of all the current codesets
 *              that have not been eliminated at the time of the call.
 * @param       in_session Session ID.
 * @param       out_name_array Array of codeset names. The
 *              caller must not free this memory. It will be
 *              released by QuickSet upon the next call to this
 *              function or when QuickSet is shut down.
 * @param       out_name_array_count The number of elements in
 *              out_name_array.
 * @since       3.0
 * @return      Result code.
 * @see         <a href="../../resource/samples/QSP_osm_get_all_active_codeset_names.html#BM_QSP_osm_get_all_active_codeset_names">Usage example</a>
 */
LIBQSP_API
UEI_result_t QSP_osm_get_all_active_codeset_names( UEI_session_t in_session, UEI_name_t **out_name_array, UEI_u32 *out_name_array_count );


/**
 * @brief       <a name="REF3_QSP_osm_get_all_active_disc_cs_names"></a>Return the names of all the current codesets
 *              that have not been eliminated at the time of the call, the codesets are either primary or discrete depended on current online osm mode,
 *              if the current session is for primary codesets it will return primary codesets otherwise return discrete codesets.
 * @param       in_session Session ID.
 * @param       out_name_array Array of codeset names. The
 *              caller must not free this memory. It will be
 *              released by QuickSet upon the next call to this
 *              function or when QuickSet is shut down.
 * @param       out_name_array_count The number of elements in
 *              out_name_array.
 * @since       3.8.5
 * @return      Result code.
 * note :       *
 */

LIBQSP_API
UEI_result_t QSP_osm_retrieve_codesets_total( UEI_session_t in_session, UEI_u32 *out_total_codesets_count );

/**
 * @brief       <a name="REF3_QSP_osm_get_codesets_tested"></a>Return the number of codesets that have been
 *              tested.  This number divided by the
 *              total number of codesets being tested yields the
 *              completion percentage.
 * @param       in_session Session ID.
 * @param       out_tested_codesets_count The total number of
 *              codesets that have been tested.
  * @since       3.0
 * @return      Result code.
 * @see         <a href="../../resource/samples/QSP_osm_get_codesets_tested.html#BM_QSP_osm_get_codesets_tested">Usage example</a>
 */
LIBQSP_API
UEI_result_t QSP_osm_get_codesets_tested( UEI_session_t in_session, UEI_u32 *out_tested_codesets_count );

/**
 * @brief Add a QSP device based on the results of OSM searching. Call this function once #QSP_osm_report_test_result
 *          returns kResult_SUCCESS to add the device identified by OSM to the QuickSet device list.
 * @param in_session QuickSet session.
 * @param in_device_type Device type, i.e. "TV".
 * @param in_brand Device brand.
 * @param in_physical_address Physical address (optional, may be NULL).
 * @return UEI_result_t result code.
 */
LIBQSP_API
UEI_result_t QSP_osm_add_device( UEI_session_t in_session, UEI_name_t in_device_type, UEI_name_t in_brand, UEI_name_t in_physical_address );

/** @} */ /*  end of OSM */

/**
 * @defgroup Regions Regional Filters
 * @ingroup PrioritizationEngine
 * @brief This module identifies functions with which to obtain location-specific device information.
 * @{
 */

/**
 * @brief       <a name="REF3_QSP_locale_retrieve_type_count"></a>Retrieves the number of device type records in
 *              the location database file.
 * @param       in_session Session ID.
 * @param       out_count type count.
 * @since       3.1
 * @return      Result code.
 * @see         <a href="../../resource/samples/QSP_locale_retrieve_type_count.html#BM_QSP_locale_retrieve_type_count">Usage example</a>
 */
LIBQSP_API
UEI_result_t QSP_locale_retrieve_type_count( UEI_session_t in_session, UEI_u32 *out_count );

/**
 * @brief       <a
 *              name="REF3_QSP_locale_retrieve_type_name"></a>Retrieve
 *              the device type name at the specified index.
 * @param       in_session Session ID.
 * @param       in_index Index of region type. Valid values are
 *              from 0..N-1, where N is the out_count result of
 *              QSP_region_retrieve_type_count.
 * @param       out_name Type name. The caller must not
 *              free this memory.
 * @since       3.1
 * @return      Result code.
 * @see         <a
 *              href="../../resource/samples/QSP_locale_retrieve_type_name.html#BM_QSP_locale_retrieve_type_name">Usage
 *              example</a>
 */
LIBQSP_API
UEI_result_t QSP_locale_retrieve_type_name( UEI_session_t in_session, UEI_u32 in_index, UEI_name_t *out_name );

/**
 * @brief       <a
 *              name="REF3_QSP_locale_retrieve_brand_count"></a>Retrieve
 *              the number of brands using the specified lookup
 *              method, within the index of the specified device
 *              type. If brands could not be retrieved using
 *              preferred method because location data was not
 *              available or brands do not exist for that
 *              location, next best location info is used to get
 *              the brands. User needs to call
 *              QSP_set_host_locale_info for this call to be
 *              successful. If QSP_set_host_locale_info API
 *              returns an error and there was already a
 *              location set up either from config xml or
 *              previous successful call to
 *              QSP_set_host_locale_info, this API will return
 *              data using the existing location.
 *              \n Note that this brand count is not compatible
 *              with the brand list and count produced by
 *              calling #QSP_retrieve_brands_total.
 * @param       in_session Session ID.
 * @param       in_device_type_index Device Type index.
 * @param       in_preferred_lookup_method Value should be one
 *                                         of UEI_REGION_LOOKUP,
 *                                         UEI_ZIPCODE_LOOKUP,
 *                                         UEI_PROVINCE_LOOKUP,
 *                                         UEI_CITY_LOOKUP and
 *                                         UEI_DEFAULT_LOOKUP.
 * @param       out_brand_count Number of brands.
 * @param       out_used_lookup_method Actual lookup method
 *                                     used.
 * @since       3.1
 * @return      Result code.
 * @see         <a
 *              href="../../resource/samples/QSP_locale_retrieve_brand_count.html#BM_QSP_locale_retrieve_brand_count">Usage
 *              example</a>
 */
LIBQSP_API
UEI_result_t    QSP_locale_retrieve_brand_count( UEI_session_t in_session,
                                                 UEI_index_t in_dev_type_index,
                                                 UEI_locale_lookup_t in_preferred_lookup_method,
                                                 UEI_size_t *out_brand_count,
                                                 UEI_locale_lookup_t *out_used_lookup_method );

/**
 * @brief       <a
 *              name="REF3_QSP_locale_retrieve_brand_count"></a>Retrieve
 *              the regional brand name at the specified index.
 * @param       in_session Session ID.
 * @param       in_brand_index Brand index. Valid values are
 *              from 0..N-1, where N is the out_brand_count
 *              result of #QSP_locale_retrieve_brand_count.
 * @param       out_brand_name Brand name. Do not free this
 *                             memory.
 * @since       3.1
 * @return      Result code.
 * @see         <a
 *              href="../../resource/samples/QSP_locale_retrieve_brand_count.html#BM_QSP_locale_retrieve_brand_count">Usage
 *              example</a>
 */
LIBQSP_API
UEI_result_t QSP_locale_retrieve_brand_name( UEI_session_t in_session, UEI_index_t in_brand_index, UEI_name_t *out_brand_name );

/**
 * @brief       <a
 *              name="REF3_QSP_locale_retrieve_codeset_count"></a>Retrieves
 *              the number of codesets in the region database
 *              file.
 * @param       in_session Session ID.
 * @param       in_brand_index Brand index.
 * @param       out_count Codeset count.
 * @since       3.1
 * @return      Result code.
 * @see         <a
 *              href="../../resource/samples/QSP_locale_retrieve_codeset_count.html#BM_QSP_locale_retrieve_codeset_count">Usage
 *              example</a>
 */
LIBQSP_API
UEI_result_t QSP_locale_retrieve_codeset_count( UEI_session_t in_session, UEI_index_t in_brand_index, UEI_size_t *out_codeset_count );


/**
 * @brief       <a name="REF3_QSP_locale_retrieve_codeset_name"></a>Retrieve
 *              the codeset name at the specified index.
 * @param       in_session Session ID.
 * @param       in_index Index of codeset.
 * @param       out_name Codeset name. The caller must not
 *              free this memory.
 * @since       3.1
 * @return      Result code.
 * @see         <a href="../../resource/samples/QSP_locale_retrieve_codeset_name.html#BM_QSP_locale_retrieve_codeset_name">Usage
 *              example</a>
 */
LIBQSP_API
UEI_result_t QSP_locale_retrieve_codeset_name( UEI_session_t in_session, UEI_index_t in_codeset_index, UEI_name_t *out_codeset_name );

/**
* @brief       <a
*              name="REF3_QSP_region_get_all_regions_count"></a>Retrieves
*              all regions the dac9a file.
* @param       in_session Session ID.
* @param       out_region_count. Total number of regions
*               available. A negative number indicates an error.
* @since       3.1
* @return      Result code.
*/
LIBQSP_API
UEI_result_t QSP_region_get_all_regions_count( UEI_session_t in_session, UEI_u32 *out_region_count );

/**
* @brief       <a
*              name="REF3_QSP_region_get_region_name_from_index"></a>Retrieves
*              name of the selected region. Typically the value
*              is regioncode+subregioncode.
* @param       in_session Session ID.
* @param       in_region_idx Region index should lie between 0
*                      and total available region count.
* @param       out_region_name Name of the region. NULL in case
*              of an error.
* @since       3.1
* @return      Result code.
*/
LIBQSP_API
UEI_result_t QSP_region_get_region_name_from_index( UEI_session_t in_session, UEI_index_t in_region_index, UEI_name_t *out_region_name );

/**
 * @brief       Set the host location information such as
 *              region, country, zipcode, province, city to
 *              configuration.
 *
 * @param       in_session Session ID.
 * @param       in_reg_index Valid region index where values
 *                           vary from -1 to N-1 where N comes
 *                           from
 *                           QSP_region_get_all_regions_count.
 *                           -1 indicates that there is no
 *                            region data available.
 * @param       in_zipcode Valid zipcode or NULL if zipcode is
 *                         not present.
 * @param       in_province_index Valid province index
 *                           where values vary from -1 to N-1
 *                           where N comes from
 *                           QSP_locale_get_province_count_by_region
 *                           -1 indicates that there is no
 *                            province data available.
 * @param       in_city_index Valid city index
 *                           where values vary from -1 to N-1
 *                           where N comes from
 *                           QSP_province_get_city_count.
 *                           -1 indicates that there is no
 *                            city data available.
 * @param       langauge UEI standard language code string. QS3.0 only
 *                 supports English. For QS3.1, value passed
 *                 should be NULL.
 *
 * @since       3.1
 * @return      ueic_success or other status code.If this API
 *              returns an error and there was already a
 *              location set up either from config xml or
 *              previous successful call to
 *              QSP_set_host_locale_info,
 *              QSP_locale_retrieve_brand_count will return data
 *              using the existing location.
 */
LIBQSP_API
UEI_result_t QSP_set_host_locale_info( UEI_session_t in_session, UEI_index_t in_reg_index, UEI_name_t in_zipcode, UEI_index_t in_province_index, UEI_index_t in_city_index, UEI_name_t in_language );

/** @} */ /* end of Regions  */


/**
 * @defgroup Provinces Province and City Filters
 * @ingroup PrioritizationEngine
 * @brief This module identifies functions with which to obtain province and city specific device information.
 * @{
 */
/**
 * @brief       <a
 *              name="QSP_locale_get_province_count_by_region"></a>Return
 *              the number of provinces within a country that is
 *              specified by region. Note that this API will not
 *              return province count in case the region
 *              contains "**" or "WW". In this case
 *              QSP_province_get_country_count should be used to
 *              select country and then retrieve province count
 *              for that country.
 * @param       in_session Session ID.
 * @param       in_reg_index The index of the region.
 *              Valid values are from 0..N-1 where N is the
 *              out_region_count result of
 *              #QSP_region_get_all_regions_count.
 * @param       out_province_count The number of provinces.
 * @since       3.0
 * @return      Result code.
 * @see         <a
 *              href="../../resource/samples/QSP_locale_get_province_count_by_region.html#BM_QSP_locale_get_province_count_by_region">Usage
 *              example</a>
 */
LIBQSP_API
UEI_result_t   QSP_locale_get_province_count_by_region( UEI_session_t in_session, UEI_index_t in_reg_index, UEI_size_t *out_province_count );

/**
 * @brief       <a name="REF3_QSP_province_get_province_name"></a>Return the name of a province.
 * @param       in_session Session ID.
 * @param       in_province_index  The index of the province
 *              within a country.
 *              Valid values are from 0..N-1 where N is the
 *              out_province_count result of
 *              #QSP_province_get_province_count.
 * @param       out_province_name Province name. Do not free
 *                                this memory.
 * @since       3.0
 * @return      Result code.
 * @see         <a href="../../resource/samples/QSP_province_get_province_name.html#BM_QSP_province_get_province_name">Usage example</a>
 */
LIBQSP_API
UEI_result_t QSP_province_get_province_name( UEI_session_t in_session, UEI_index_t in_province_index, UEI_name_t *out_province_name );

/**
 * @brief       <a name="REF3_QSP_province_get_city_count"></a>Return the number of cities within a province.
 * @param       in_session Session ID.
 * @param       in_province_index The index of the province
 *              within a country.
 *              Valid values are from 0..N-1 where N is the
 *              out_province_count result of
 *              #QSP_locale_get_province_count_by_region
 * @param       out_city_count The number of cities.
 * @since       3.0
 * @return      Result code.
 * @see         <a href="../../resource/samples/QSP_province_get_city_count.html#BM_QSP_province_get_city_count">Usage example</a>
 */
LIBQSP_API
UEI_result_t QSP_province_get_city_count( UEI_session_t in_session, UEI_index_t in_province_index, UEI_u32 *out_city_count );

/**
 * @brief       <a name="REF3_QSP_province_get_city_name"></a>Return the name of a city.
 * @param       in_session Session ID.
 * @param       in_city_index  The index of the city within a
 *              province. Valid values are from 0..N-1, where N
 *              is the out_city_count result of
 *              #QSP_province_get_city_count.
 * @param       out_city_name City name. Do not free this
 *                            memory.
 * @since       3.0
 * @return      Result code.
 * @see         <a href="../../resource/samples/QSP_province_get_city_name.html#BM_QSP_province_get_city_name">Usage example</a>
 */
LIBQSP_API
UEI_result_t QSP_province_get_city_name( UEI_session_t in_session, UEI_index_t in_city_index, UEI_name_t *out_city_name );

/** @} */ /* end of Provinces */



/**
 * @defgroup autoDiscover Auto-Lookup (Synchronous)
 * @ingroup DiscoveryEngine
 * @brief This module identifies the functions that are used to discover devices through EDID, CEC, Infoframe and IP.
 * QuickSet requires that the caller obtain a session ID and pass it to the QuickSet APIs. Only one session is allowed at a time.
 * These calls are synchronous and do not require a callback function.
 * @{
 */

/**
 * @brief       discover device through edid
 * @param       in_session Session ID.
 * @param       edid_data   EDID data byte arrary
 * @param       edid_data_size byte size of the EDID data
 * @since       3.4
 * @return      Result code.
 */
LIBQSP_API
UEI_result_t    QSP_discover_retrieve_info_edid( UEI_session_t           in_session,
                                                 const UEI_u8 *edid_data,
                                                 UEI_size_t              edid_data_size );

/**
 * @brief       discover device through infoframe
 * @param       in_session Session ID.
 * @param       infoframe  infoframe data byte arrary
 * @param       infoframe_size byte size of the infoframe data
 * @since       3.4
 * @return      Result code.
 */
LIBQSP_API
UEI_result_t    QSP_discover_retrieve_info_infoframe( UEI_session_t           in_session,
                                                      const UEI_u8     *infoframe,
                                                      UEI_size_t              infoframe_size  );



/**
 * @brief       discover device through upnp XML datat
 * @param       in_session Session ID.
 * @param       upnp_xml   null terminated upnp xml data ascii
 *                         string
 * @since       3.4
 * @return      Result code.
 */
LIBQSP_API
UEI_result_t    QSP_discover_retrieve_info_upnp( UEI_session_t           in_session,
                                                 UEI_name_t              upnp_xml );


/**
 * @brief       discover device through CEC data
 * @param       in_session Session ID.
 * @param       vendor_id vendor ID of the device
 * @param       logic_address logic address of the device
 * @param       osd  null terminated On Screen display ascii
 *                   string
 * @since       3.4
 * @return      Result code.
 */
LIBQSP_API
UEI_result_t    QSP_discover_retrieve_info_cec( UEI_session_t           in_session,
                                                UEI_u32                 vendor_id,
                                                UEI_u16                 logic_address,
                                                UEI_name_t              osd );

/**
 * @brief       Get complete discovered device information, this
 *              API can only be called after
 *              QSP_discover_retrieve_info_xxx returns
 *              ueic_success.
 * @param       in_session Session ID.
 * @param       out_device_type  discovered device type name
 * @param       out_brand_count  discovered device's
 *                                brand count
 * @param       out_brands       discovered device's
 *                               brand names
 * @param       out_manufacture  if discovered device type is
 *                               MSO, the out_manufacture of the
 *                               device
 * @param       out_model_count  discovered device's model count
 * @param       out_models       discovered device model names
 * @param       out_codeset_count discovered device's codeset
 *                                count
 * @param       out_codesets     discovered device's codesets
 * @param       out_ard_count    discovered device's ARD count
 * @param       out_ard_data     discovered device's ARDs
 * @param       out_ard_level    discovered device's ARD level
 * @since       3.4
 * @return      Result code.
 */
LIBQSP_API
UEI_result_t    QSP_discover_device_info_get_all( UEI_session_t         in_session,
                                                  UEI_name_t *out_device_type,
                                                  UEI_size_t *out_brand_count,
                                                  UEI_name_t **out_brands,
                                                  UEI_name_t *out_manufacture,
                                                  UEI_size_t *out_model_count,
                                                  UEI_name_t **out_models,
                                                  UEI_size_t *out_codeset_count,
                                                  UEI_name_t **out_codesets,
                                                  UEI_size_t *out_ard_count,
                                                  UEI_u32    **out_ard_data,
                                                  UEI_u8     **out_ard_level         );

/**
 * @brief       Get region info for codesets. API can only be
 *              called after QSP_discover_retrieve_info_xxx
 *              returns ueic_success. Only local database
 *              discovery provides codeset region info.
 *
 * @param       in_session Session ID.
 * @param       in_codeset_index            index of the codeset
 * @param       out_codeset_region_name     codeset's region
 *                                          data
 * @since       3.9
 * @return      Result code.
 */
LIBQSP_API
UEI_result_t
QSP_discover_device_info_get_codeset_region ( UEI_session_t  in_session,
                                              UEI_index_t    in_codeset_index,
                                              UEI_name_t    *out_codeset_region_name );

/**
 * @brief       get discovered device information, this API can
 *              only be called after
 *              QSP_discover_retrieve_info_xxx returns
 *              ueic_success.
 * @param       in_session Session ID.
 * @param       out_type  discovered device type name
 * @param       out_brand discovered device brand name
 * @param       out_codeset discovered device codeset name
 * @since       3.4
 * @return      Result code.
 */
LIBQSP_API
UEI_result_t   QSP_discover_device_info_get( UEI_session_t           in_session,
                                             UEI_name_t  *out_type,
                                             UEI_name_t  *out_brand,
                                             UEI_name_t  *out_codeset,
                                             UEI_u8      *rule_level );

/**
 * @brief       add discovered device, this API can only be
 *              called after QSP_discover_retrieve_info_xxx
 *              returns ueic_success.
 * @param       option_device_idx optional input data, if it is
 *                                valid (not -1), the discovered
 *                                device will be added to the
 *                                device index specified.
 * @param       option_physical_address optional input data, if
 *                                   valid (not NULL), the
 *                                   physcal address will be
 *                                   saved to be part of the
 *                                   device information.
 * @since       3.4
 * @return      Result code.
 */
LIBQSP_API
UEI_result_t    QSP_discover_device_add( UEI_session_t           in_session,
                                         UEI_device_idx_t        option_device_idx,
                                         UEI_name_t              option_physical_address );

/**
 * @brief       Retrieve a list of MSO names and manufacture
 *              name from a ARD.
 *              Caller shall not free the MSO_list and MFG_name
 *              outputs, and they are automatically freed when
 *              the session is released.
 *
 * @param       in_session session ID.
 * @param       ARD  input ARD key
 * @param       MSO_list list of matched MSO names.
 * @param       MSO_list_sz number of the MSO in the list
 * @param       MFG_name the name of Manufacturer
 * @since       3.4
 * @return      Result code. Use #QSP_result_to_string to get
 *               the actual error name.
 *
 */

LIBQSP_API
UEI_result_t    QSP_discover_ARD_to_MSO( UEI_session_t           in_session,
                                         UEI_u32                  ARD,
                                         UEI_name_t  **MSO_list,
                                         UEI_size_t  *MSO_list_sz,
                                         UEI_name_t  *MFG_name );


/** @} */ /* end of autoDiscover */




/**
 * @brief       ues preditive feature to discover device. If successfull, call QSP_discover_device_add to add device.
 *
 * @param       in_session Session ID.
 * @param       signature_type  can be UEI_sig_type_edid or
 *                              UEI_sig_type_infoframe
 * @param       signature_data  the byte array for the signature_data
 * @param       signature_data_size byte size of the
 *                                  signature_data data
 * @ingroup     Predictive
 * @since       3.8
 * @return      Result code.
 */
LIBQSP_API
UEI_result_t    QSP_predictive_retrieve_device_info( UEI_session_t           in_session,
                                                     UEI_signature_type_t    signature_type,
                                                     const UEI_u8 *signature_data,
                                                     UEI_size_t              signature_data_size );

/**
 * @brief       get total count of  predictive record's attributes.
 * @param       sys_config system configuration data block
 * @param       in_dev_index device index
 * @param       in_opt_flag     optional flag, set to 0
 * @param       out_pred_attrs output, attribute name list of
 *                                   predictive record
 * @param       out_attributes_count output, number of attribute
 *                                   names of predictive record.
 * @ingroup     Predictive
 * @since       3.8
 * @return      Result code.
 */
LIBQSP_API
UEI_result_t    QSP_predictive_attributes_total( UEI_sys_config_vt  sys_config,
                                                 UEI_device_idx_t   in_dev_index,
                                                 UEI_u32            in_opt_flag,
                                                 UEI_name_t     **out_pred_attrs,
                                                 UEI_size_t     *out_attributes_count );


/**
 * @brief       get total count of predictive
 *              QSP_discover_addrecord's attributes.
 * @param       sys_config system configuration data block
 * @param       in_dev_index device index
 * @param       in_opt_flag     optional flag, set to 0
 * @param       in_pred_attr attribute name of predictive
 *                         record.
 * @param       out_pred_values output, value of matching
 *                                   attribute's values
 * @param       out_pred_confs, confidence data of matching
 *                                   attribute's values
 *
 * @param       out_pred_count output, number of attribute
 *                                   values and confidence data
 *                                   of matching predictive
 *                                   records.
 *
 * @ingroup     Predictive
 * @since       3.8
 * @return      Result code.
 */
LIBQSP_API
UEI_result_t    QSP_predictive_attribute_value( UEI_sys_config_vt   sys_config,
                                                UEI_device_idx_t    in_dev_index,
                                                UEI_u32             in_opt_flag,
                                                UEI_name_t          in_pred_attr,
                                                UEI_name_t     **out_pred_values,
                                                const UEI_s32  **out_pred_confs,
                                                UEI_size_t     *out_pred_count  );




#ifdef __cplusplus
}
#endif

#endif /* QSP_H */


