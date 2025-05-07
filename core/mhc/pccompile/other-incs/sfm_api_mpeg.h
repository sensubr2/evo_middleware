#ifndef SFM_API_MPEG_H
#define SFM_API_MPEG_H

#if 0
#include "sfm_common.h"
#endif
#include "system_common.h"
#include "sfm_api_session.h"

/*
Copyright (c) NDS Limited 2006

P R O P R I E T A R Y & C O N F I D E N T I A L

The copyright of this code and related documentation together with
any other associated intellectual property rights are vested in
NDS Limited and may not be used except in accordance with the terms
of the licence that you have entered into with NDS Limited.
Use of this material without an express licence from NDS Limited
shall be an infringement of copyright and any other intellectual
property rights that may be incorporated with this material.
*/



#ifdef __cplusplus
extern "C" {
#endif
/** @addtogroup SFM_API
  *@{*/
/** @addtogroup SFM_API_MPEG SFM_API_MPEG Interface
  * @{
  */
/**
 * @mainpage SFM - Section Filter Management component API interface class MPEG header file
 *
 *
 *
 * @author Chris Mills
 * @version 2.0.0 Draft A
 * @date 18/12/2006
 *
   <h2> SFM API interface, MPEG request class </h2>
   <p> This class shall be used to request MPEG sections/sub-tables/tables. There are three types of request available to the user
       of this class.</p>
   <ul>
   <li> <b>MPEG private section requests</b> - Request an MPEG private section format table/sub-table/section</li>
   <li> <b>User defined MPEG section requests</b> - Request an MPEG section using user defined value/mask/mode parameters</li>
   </ul>
   <p> A request for a section/sub-table/table shall be placed on a queue in priority order (see priorities below).
       When the section/sub-table/table reaches the top of the queue it shall be placed on a CDI filter and it's individual
       sections shall be acquired. A table/sub-table shall be returned to the user as individual sections, it is the responsiblity
       of the user to re-order and reform those sections in to a table/sub-table if required. Upon acquisiton of a
       section/sub-table/table the request shall be returned to the queue, in the lowest position availaible for that sections
       requested priority. However, if a acquisition request is flagged as single shot the request shall not return to the queue. A
       request may be removed from the queue (pre-empted) if a request of a higher priority is added to the queue.</p>
   <p> All requests are accomponied by a timeout, once a request has reached the top of a queue and it's acquisition has begun a timer shall
       begin for the duration of the stated timeout. If the timeout occurs a notification shall be sent to the user and the request returned
       to the queue, in the lowest position available for that sections requested priority. If a section is acquired, or a request is pre-empted,
       before the timeout has occured the timer shall be stopped.</p>
   <p> A section/sub-table/table request can be cancelled by a call to either SFM_API_MPEG_CancelRequest, to cancel a single request, or SFM_SESSION_CancelAllRequests,
       to cancel all requests associated with a given session.</p>
 *
 */
/** @addtogroup PRIVATE_SECTION_CONTROL Control flags relevant only to private section requests
  * @{
  */
#define SFM_API_MPEG_CONTROL_VERSION_FILTER_NONE      (0x00000000U) /*!< @brief When set the filter shall get any version number. */
#define SFM_API_MPEG_CONTROL_VERSION_FILTER_POS       (0x00000001U) /*!< @brief When set the filter shall filter for the version number specified */
#define SFM_API_MPEG_CONTROL_VERSION_FILTER_NEG       (0x00000002U) /*!< @brief When set the filter shall filter for any version apart from the version number specified */
#define SFM_API_MPEG_CONTROL_ACQUIRE_SINGLE_SECTION   (0x00000004U) /*!< @brief When set the filter shall acquire only a single section. */
#define SFM_API_MPEG_CONTROL_ACQUIRE_SECTION_RANGE    (0x00000008U) /*!< @brief When set the filter shall acquire only sections in the range from first_section_number to last_section_number inclusive. */
#define SFM_API_MPEG_CONTROL_ACQUIRE_SUBTABLE         (0x0000000CU) /*!< @brief When set the filter shall acquire all section of the same sub table.*/
#define SFM_API_MPEG_CONTROL_MATCH_BYTE_8             (0x00000010U) /*!< @brief If set match byte 8 of the section with byte filter_bytes[0]. */
#define SFM_API_MPEG_CONTROL_MATCH_BYTE_9             (0x00000020U) /*!< @brief If set match byte 9 of the section with byte filter_bytes[1]. */
#define SFM_API_MPEG_CONTROL_MATCH_BYTE_10            (0x00000040U) /*!< @brief If set match byte 10 of the section with byte filter_bytes[2]. */
#define SFM_API_MPEG_CONTROL_MATCH_BYTE_11		      (0x00000080U) /*!< @brief If set match byte 11 of the section with byte filter_bytes[3]. */
#define SFM_API_MPEG_CONTROL_MATCH_BYTE_12            (0x00000100U) /*!< @brief If set match byte 12 of the section with byte filter_bytes[4]. */
#define SFM_API_MPEG_CONTROL_MATCH_BYTE_13            (0x00000200U) /*!< @brief If set match byte 13 of the section with byte filter_bytes[5]. */
#define SFM_API_MPEG_CONTROL_MATCH_TABLE_ID_EXTENSION (0x00000400U) /*!< @brief If set table_id_extension shall be matched. */
#define SFM_API_MPEG_CONTROL_TABLE_DROP_DETECTION     (0x00000800U) /*!< @brief Indicates if the request should monitor for PSI information removal.*/
/**@}*/

/** @addtogroup COMMON_CONTROL Common control parameters
  * @{
  */
#define SFM_API_MPEG_COMMON_CONTROL_ONE_SHOT          (0x08000000U) /*!< @brief Indicates if the request should be taken off the queue once the acquisition is complete. */
/**@defgroup PRIORITY Priority flags
 * The priority flags determine what other requests this request can pre-empt and what other requests
 * this request take priority over.
 *
 * The following table summarises the relationship of the priority levels.
 *
 *Table 1: Priority Matrix
 * <table>
 *  <tr><th> Priority Name </th><th> Pre-empts              </th><th> Takes Priority Over    </th></tr>
 *  <tr><td> System        </td><td> Update, Low, Med, High </td><td> Update, Low, Med, High </td></tr>
 *  <tr><td> High          </td><td> Update                 </td><td> Update, Low, Med       </td></tr>
 *  <tr><td> Med           </td><td> Update                 </td><td> Update, Low            </td></tr>
 *  <tr><td> Low           </td><td> None                   </td><td> Update                 </td></tr>
 *  <tr><td> Update        </td><td> None                   </td><td> None                   </td></tr>
 *  </table>
 *
 * @{
 */
#define SFM_API_MPEG_COMMON_CONTROL_PRIORITY_SYSTEM   (0x10000000U) /*!< @brief This sets the priority of the request to system. */
#define SFM_API_MPEG_COMMON_CONTROL_PRIORITY_HIGH     (0x20000000U) /*!< @brief This sets the priority of the request to high. */
#define SFM_API_MPEG_COMMON_CONTROL_PRIORITY_MED      (0x30000000U) /*!< @brief This sets the priority of the request to med. */
#define SFM_API_MPEG_COMMON_CONTROL_PRIORITY_LOW      (0x40000000U) /*!< @brief This sets the priority of the request to low. */
#define SFM_API_MPEG_COMMON_CONTROL_PRIORITY_UPDATE   (0x50000000U) /*!< @brief This sets the priority of the request to update. */
/**@}*/
#define SFM_API_MPEG_COMMON_CONTROL_NO_CRC            (0x80000000U) /*!< @brief Indicates that sections arriving for this request should not undergo CRC checking. */
/**@}*/
#define SFM_API_MPEG_CONTROL_VERSION_MASK             (0x00000003U) /*!< @brief Mask for extraction of just the version values. */
#define SFM_API_MPEG_CONTROL_ACQUIRE_MASK             (0x0000000CU) /*!< @brief Mask for extraction of just the acquisition type values. */
#define SFM_API_MPEG_COMMON_CONTROL_PRIORITY_MASK     (0x70000000U) /*!< @brief Mask for extraction of just the priority values. */

#define SFM_API_MPEG_PRIVATE_SECTION_FILTER_LENGTH    (6U)           /*!< @brief The number of user defined filter bytes in a private section request. */
#define SFM_API_MPEG_FILTER_LENGTH                    (12U)          /*!< @brief The number of user defined filter bytes in a user defined section request. */

/** @brief SFM MPEG Control type
 */
typedef uint32_t SFM_API_MPEG_CONTROL;  /*!< @brief Control parameters type */

/** @brief The filtering parameters for an SFM MPEG private section request.
 * The filter_bytes parameter bytes shall map to the following MPEG section bytes.
   <table>
   <tr><th> Section Filter byte </th><th> MPEG Section byte </th></tr>
   <tr><td>          0          </td><td>          8        </td></td>
   <tr><td>          1          </td><td>          9        </td></td>
   <tr><td>          2          </td><td>         10        </td></td>
   <tr><td>          3          </td><td>         11        </td></td>
   <tr><td>          4          </td><td>         12        </td></td>
   <tr><td>          5          </td><td>         13        </td></td>
   </table>
 */
typedef struct SFM_API_MPEG_PrivateSectionFilterTag
{
    uint32_t                tpid;                   /*!< @brief The transport packet id of the required sections. */
    SFM_API_MPEG_CONTROL    control;                /*!< @brief One or more of the SFM_API_MPEG_CONTROL or SFM_API_MPEG_COMMON_CONTROL flags. Note there must be one and only one priority flag, and one and only one acquisition flag. */
    uint32_t                timeout;                /*!< @brief The duration (in msec) the request should be on a filter. If a request has been on the filter for this amount of time, then the request is taken off the filter and a notification send to the client.*/
    uint32_t                usertag;                /*!< @brief An user defined identifier to be passed back in the listener. */
    uint8_t                 first_section_number;   /*!< @brief The first section number to be acquired if SFM_API_MPEG_AcquisitionType_SectionRange is set. */
    uint8_t                 last_section_number;    /*!< @brief The last section number to be acquired if SFM_API_MPEG_AcquisitionType_SectionRange is set. */
    uint8_t                 version_number;         /*!< @brief The version number. See SFM_API_MPEG_CONTROLVERSIONFILTER* for flags. */
    uint8_t                 table_id;               /*!< @brief The table id of the required sections - byte 0 of the section. */
    uint16_t                table_id_extension;     /*!< @brief The table id extension of the required section - bytes 3 & 4 of the section.*/
    uint8_t                 filter_bytes[SFM_API_MPEG_PRIVATE_SECTION_FILTER_LENGTH]; /*!< @brief An array of bytes that the section shall match when qualified with the mask flags. */
}SFM_API_MPEG_PrivateSectionFilter;


/** @brief The filtering parameters for an SFM MPEG user defined section request.
  * SFM supports positive and negative filtering modes.  For a section to pass filtering, either
  * of the following conditions shall be met:
  * 1. if all the bits selected for positive filtering (the corresponding mask bit is 1 and the
  * mode bit is 0) match all the corresponding bits in the section;
  * 2. if any of the bits selected for negative filtering (the corresponding mask bit is 1 and the
  * mode bit is 1) do not match the corresponding bits in the section.
  * The value/mask/mode parameter bytes shall map to the following MPEG section bytes
   <table>
   <tr><th> Section Filter byte </th><th> MPEG Section byte </th></tr>
   <tr><td>          0          </td><td>          0        </td></td>
   <tr><td>          1          </td><td>          3        </td></td>
   <tr><td>          2          </td><td>          4        </td></td>
   <tr><td>          3          </td><td>          5        </td></td>
   <tr><td>          4          </td><td>          6        </td></td>
   <tr><td>          5          </td><td>          7        </td></td>
   <tr><td>          6          </td><td>          8        </td></td>
   <tr><td>          7          </td><td>          9        </td></td>
   <tr><td>          8          </td><td>         10        </td></td>
   <tr><td>          9          </td><td>         11        </td></td>
   <tr><td>         10          </td><td>         12        </td></td>
   <tr><td>         11          </td><td>         13        </td></td>
   </table>
 */
typedef struct SFM_API_MPEG_UserDefinedSectionFilterTag
{
    uint32_t tpid;                              /*!< @brief The transport packet id of the required sections. */
    SFM_API_MPEG_CONTROL control;               /*!< @brief One or more of the SFM_API_MPEG_COMMON_CONTROL flags. Note there must be one and only one priority flag. */
    uint32_t timeout;                           /*!< @brief The duration (in msec) the request should be on a filter. If a request has been on the filter for this amount of time, then the request is taken off the filter and a notification send to the client. */
    uint32_t usertag;                           /*!< @brief An user defined identifier to be passed back in the listener. */
    uint8_t  value[SFM_API_MPEG_FILTER_LENGTH]; /*!< @brief An array of bytes that the section shall match when qualified with the mask. */
    uint8_t  mask[SFM_API_MPEG_FILTER_LENGTH];  /*!< @brief The qualifying mask which defines which bits of the filter value has to match the section being filtered. */
    uint8_t  mode[SFM_API_MPEG_FILTER_LENGTH];  /*!< @brief Section positive (mode bit=0) or negative (mode bit=1) filter. See above for operational details. */
}SFM_API_MPEG_UserDefinedSectionFilter;

/**  @brief Request for an SFM section or table, using a private section filter.
  *  This request sections/tables using the versatile mask, value, mode array to specify
  *  any combination of bytes to filter on. The tables shall be carried in the MPEG private
  *  section format with the section_syntax_indicator set to true.
  *
  *  @param[in] session_handle Handle to a session.
  *  @param[in] filter_params Pointer to the structure that contains the filter parameters.
  *               - Note: What this pointer points to needs to remain valid until after the return of the
  *                       corresponding call to #SFM_API_MPEG_CancelRequest, #SFM_API_SESSION_CancelAllRequests or the corresponding
  *                       one shot filter has been acquired.
  *               - Note: If filter_params->control has the flag #SFM_API_MPEG_COMMON_CONTROL_ONE_SHOT set, the acquisition is
  *                       not considered to be complete until all sections required to satisfy filter_params->type have been acquired.
  *  				      Please see the Design Specification for information on how this is implemented.
  *  		      - Note: If filter_params->control has the flag #SFM_API_MPEG_CONTROL_TABLE_DROP_DETECTION and the flag
  *  					  #SFM_API_MPEG_COMMON_CONTROL_ONE_SHOT, #SFM_API_MPEG_CONTROL_TABLE_DROP_DETECTION will be ignored and one shot actioned.
  * 					  This will be considered to be an invalid combination
  *  			  - Note: If filter_params->control has the	flag #SFM_API_MPEG_CONTROL_TABLE_DROP_DETECTION the worst case time before the client
  *  	  				  will be notified of table infomation loss will be 2xSFM_API_MPEG_UserDefinedSectionFilter->timeout
  *  @param[out] request_handle A handle for the client to qualify listener.
  *  @retval #SFM_API_STATUS_OK on successful completion
  *  @retval #SFM_API_STATUS_INVALID_FILTER_PARAMETERS if the filter parameters are invalid
  *  @retval #SFM_API_STATUS_INVALID_HANDLE if the handle is invalid
  *  @retval #SFM_API_STATUS_FAILURE on any other failure
  *
  */
SYSTEM_STATUS SFM_API_MPEG_PrivateSectionRequest(SFM_API_SESSION_HANDLE session_handle,
                                                 SFM_API_MPEG_PrivateSectionFilter *filter_params,
                                                 SFM_API_REQUEST_HANDLE *request_handle);
#ifdef  __SFM_DEBUG_REQUEST_LIFECYCLE__
SYSTEM_STATUS SFM_API_MPEG_PrivateSectionRequestDebug(SFM_API_SESSION_HANDLE session_handle,
                                                      SFM_API_MPEG_PrivateSectionFilter *filter_params,
                                                      SFM_API_REQUEST_HANDLE *request_handle,
                                                      const char *file,
                                                      int line);
#define SFM_API_MPEG_PrivateSectionRequest(SH, FP, RH) SFM_API_MPEG_PrivateSectionRequestDebug(SH, FP, RH,__FILE__, __LINE__)
#endif  /* __SFM_DEBUG_REQUEST_LIFECYCLE__ */


/**  @brief Request for an SFM section or table, using user defined filter bytes.
  *  This request sections/tables using the versatile mask, value, mode array to specify
  *  any combination of bytes to filter on.
  *
  *
  *  @param[in] session_handle Handle to a session.
  *  @param[in] filter_params Pointer to the structure that contains the filter parameters.
  *              - Note: What this pointer points to needs to remain valid until after the return of the
  *                      corresponding call to #SFM_API_MPEG_CancelRequest, #SFM_API_SESSION_CancelAllRequests or the corresponding
  *                      one shot filter has been acquired.
  *  @param[in] persistent_request If true, this request will remain on a section filter until it is explicitly
  *             cancelled by the client. If false, the request will be removed from the filter and requeued when
  *             a section is received. Note that incorrectly setting this to true can
  *             result in resource starvation for other clients and requests with the SFM.
  *  @param[out] request_handle A handle for the client to qualify listener.
  *  @retval #SFM_API_STATUS_OK on successful completion
  *  @retval #SFM_API_STATUS_INVALID_FILTER_PARAMETERS if the filter parameters are invalid
  *  @retval #SFM_API_STATUS_INVALID_HANDLE if the handle is invalid
  *  @retval #SFM_API_STATUS_FAILURE on any other failure
  */
SYSTEM_STATUS SFM_API_MPEG_UserDefinedSectionRequestEx(SFM_API_SESSION_HANDLE session_handle,
                                                       SFM_API_MPEG_UserDefinedSectionFilter *filter_params,
                                                       bool persistent_request,
                                                       SFM_API_REQUEST_HANDLE *request_handle);
#ifdef  __SFM_DEBUG_REQUEST_LIFECYCLE__
SYSTEM_STATUS SFM_API_MPEG_UserDefinedSectionRequestExDebug(SFM_API_SESSION_HANDLE session_handle,
                                                            SFM_API_MPEG_UserDefinedSectionFilter *filter_params,
                                                            bool persistent_request,
                                                            SFM_API_REQUEST_HANDLE *request_handle,
                                                            const char *file,
                                                            int line);
#define SFM_API_MPEG_UserDefinedSectionRequestEx(SH, FP, PR, RH) SFM_API_MPEG_UserDefinedSectionRequestExDebug(SH, FP, PR, RH, __FILE__, __LINE__)
#endif  /* __SFM_DEBUG_REQUEST_LIFECYCLE__ */

/**  @brief Request for an SFM section or table, using user defined filter bytes.
  *  This request sections/tables using the versatile mask, value, mode array to specify
  *  any combination of bytes to filter on.
  *
  *  @deprecated This function is now deprecated, in favour of #SFM_API_MPEG_UserDefinedSectionRequestEx. Note that
  *              a call to SFM_API_MPEG_UserDefinedSectionRequestEx is functionally identical to calling
  *              #SFM_API_MPEG_UserDefinedSectionRequest with the persistent_request argument set to false.
  *
  *  @param[in] session_handle Handle to a session.
  *  @param[in] filter_params Pointer to the structure that contains the filter parameters.
  *              - Note: What this pointer points to needs to remain valid until after the return of the
  *                      corresponding call to #SFM_API_MPEG_CancelRequest, #SFM_API_SESSION_CancelAllRequests or the corresponding
  *                      one shot filter has been acquired.
  *  @param[out] request_handle A handle for the client to qualify listener.
  *  @retval #SFM_API_STATUS_OK on successful completion
  *  @retval #SFM_API_STATUS_INVALID_FILTER_PARAMETERS if the filter parameters are invalid
  *  @retval #SFM_API_STATUS_INVALID_HANDLE if the handle is invalid
  *  @retval #SFM_API_STATUS_FAILURE on any other failure
  */
SYSTEM_STATUS SFM_API_MPEG_UserDefinedSectionRequest(SFM_API_SESSION_HANDLE session_handle,
                                                     SFM_API_MPEG_UserDefinedSectionFilter *filter_params,
                                                     SFM_API_REQUEST_HANDLE *request_handle);
#ifdef  __SFM_DEBUG_REQUEST_LIFECYCLE__
SYSTEM_STATUS SFM_API_MPEG_UserDefinedSectionRequestDebug(SFM_API_SESSION_HANDLE session_handle,
                                                          SFM_API_MPEG_UserDefinedSectionFilter *filter_params,
                                                          SFM_API_REQUEST_HANDLE *request_handle,
                                                          const char *file,
                                                          int line);
#define SFM_API_MPEG_UserDefinedSectionRequest(SH, FP, RH) SFM_API_MPEG_UserDefinedSectionRequestDebug(SH, FP, RH, __FILE__, __LINE__)
#endif  /* __SFM_DEBUG_REQUEST_LIFECYCLE__ */


/**  @brief Cancel Request.
  *  A call to this function shall cancel the request for a specific section, as specified by
  *  the parameter request_handle, and free any stored sections associated with that request.
  *  @note This function need not be called for single shot requests which have completed.
  *  @note This function must never be called from within the context of an SFM callback.
  *  @param[in] request_handle The handle of the Request that is required to be cancelled.
  *  @retval #SFM_API_STATUS_OK on successful completion
  *  @retval #SFM_API_STATUS_INVALID_HANDLE if the handle is invalid
  *  @retval #SFM_API_STATUS_FAILURE on any other failure
  *  @pre A request, associated with request_handle shall have been created and not already cancelled.
  */
SYSTEM_STATUS SFM_API_MPEG_CancelRequest(SFM_API_REQUEST_HANDLE request_handle);
#ifdef  __SFM_DEBUG_REQUEST_LIFECYCLE__
SYSTEM_STATUS SFM_API_MPEG_CancelRequestDebug(SFM_API_REQUEST_HANDLE request_handle,
                                              const char *file,
                                              int line);
#define SFM_API_MPEG_CancelRequest(RH) SFM_API_MPEG_CancelRequestDebug(RH, __FILE__, __LINE__)
#endif  /* __SFM_DEBUG_REQUEST_LIFECYCLE__ */


/**  @brief Provides the user with a pointer to an SFM section.
  *  Allows the client to retrieve section data. The size of data is returned in *section_length and a pointer to the data
  *  is returned in *section_data. Returns SFM_API_STATUS_OK if section data is retrieved successfully, otherwise returns
  *  SFM_API_STATUS_ERROR. The data is available until SFM_API_MPEG_DeleteSection is called.
  *  @note This function must never be called from within the context of an SFM callback.
  *
  *  @param[in] section_handle The handle of the section to be copied.
  *  @param[out] section_length A pointer used to store the length of the retrieved data.
  *  @param[in] section_data Address of the pointer used to store pointer to the section data.
  *  @retval #SFM_API_STATUS_OK on successful completion
  *  @retval #SFM_API_STATUS_INVALID_HANDLE if the handle is invalid
  *  @retval #SFM_API_STATUS_FAILURE on any other failure
  *  @pre The user shall have been informed of the incoming section via the listener function.
  */
SYSTEM_STATUS SFM_API_MPEG_GetSection(SFM_API_SECTION_HANDLE section_handle,
                                      uint32_t *section_length,
                                      uint8_t **section_data);
#ifdef  __SFM_DEBUG_REQUEST_LIFECYCLE__
SYSTEM_STATUS SFM_API_MPEG_GetSectionDebug(SFM_API_SECTION_HANDLE section_handle,
                                           uint32_t *section_length,
                                           uint8_t **section_data,
                                           const char *file,
                                           int line);
#define SFM_API_MPEG_GetSection(SH, SL, SD) SFM_API_MPEG_GetSectionDebug(SH, SL, SD,__FILE__, __LINE__)
#endif  /* __SFM_DEBUG_REQUEST_LIFECYCLE__ */



/**  @brief Deletes a previously stored section.
  *  Deletes the section associated to the section_handle. Returns SFM_API_STATUS_OK if
  *  sucessful, SFM_API_STATUS_INVALID_HANDLE if the section_handle is invalid.
  *  Note, this function must never be called from within the context of an SFM callback.
  *
  *  @param[in] section_handle The handle of the section that can be deleted.
  *  @retval #SFM_API_STATUS_OK on successful completion
  *  @retval #SFM_API_STATUS_INVALID_HANDLE if the handle is invalid
  *  @retval #SFM_API_STATUS_FAILURE on any other failure
  *  @pre The user shall have been informed of the incoming section via the listener function.
  */
SYSTEM_STATUS SFM_API_MPEG_DeleteSection(SFM_API_SECTION_HANDLE section_handle);

#ifdef  __SFM_DEBUG_REQUEST_LIFECYCLE__
SYSTEM_STATUS SFM_API_MPEG_DeleteSectionDebug(SFM_API_SECTION_HANDLE section_handle,
                                              const char *file,
                                              int line);
#define SFM_API_MPEG_DeleteSection(SH) SFM_API_MPEG_DeleteSectionDebug(SH, __FILE__, __LINE__)
#endif  /* __SFM_DEBUG_REQUEST_LIFECYCLE__ */


/** @}
 */
/**@}*/
#ifdef __cplusplus
}
#endif
#endif /*SFM_API_MPEG_H*/

