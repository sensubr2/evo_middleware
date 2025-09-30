#ifndef SFM_API_MPEG_H
#define SFM_API_MPEG_H

/** \defgroup SFM_API_MPEG SFM_API_MPEG Interface
  */

/** \addtogroup SFM_API_MPEG
  * \{
  */

/**
 *
 *
   <h2> SFM API interface, MPEG request class </h2>
   <p> This class shall be used to request MPEG sections/sub-tables/tables. There are three types of request available to the user
       of this class.</p>
   <ul>
   <li> <b>MPEG private section requests</b> - Request an MPEG private section format table/sub-table/section</li>
   <li> <b>User defined MPEG section requests</b> - Request an MPEG section using user defined value/mask/mode parameters</li>
   </ul>
   <p> A request for a section/sub-table/table shall be placed on a queue.
       When the section/sub-table/table reaches the top of the queue it shall be placed on a CDI filter and it's individual
       sections shall be acquired. A table/sub-table shall be returned to the user as individual sections, it is the responsiblity
       of the user to re-order and reform those sections in to a table/sub-table if required. </p>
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
#define SFM_API_MPEG_CONTROL_VERSION_FILTER_NONE      (0x0000U) /*!< @brief When set the filter shall get any version number. */

/* Currently Not Supported */
#if 0
#define SFM_API_MPEG_CONTROL_VERSION_FILTER_POS       (0x0001U) /*!< @brief When set the filter shall filter for the version number specified */
#endif

#define SFM_API_MPEG_CONTROL_VERSION_FILTER_NEG       (0x0002U) /*!< @brief When set the filter shall filter for any version apart from the version number specified */

/* Currently Not Supported */
#if 0
#define SFM_API_MPEG_CONTROL_ACQUIRE_SINGLE_SECTION   (0x0004U) /*!< @brief When set the filter shall acquire only a single section. */
#define SFM_API_MPEG_CONTROL_ACQUIRE_SECTION_RANGE    (0x0008U) /*!< @brief When set the filter shall acquire only sections in the range from first_section_number to last_section_number inclusive. */
#endif

#define SFM_API_MPEG_CONTROL_ACQUIRE_SUBTABLE         (0x000CU) /*!< @brief When set the filter shall acquire all section of the same sub table.*/
#define SFM_API_MPEG_CONTROL_MATCH_BYTE_8             (0x0010U) /*!< @brief If set match byte 8 of the section with byte filter_bytes[0]. */
#define SFM_API_MPEG_CONTROL_MATCH_BYTE_9             (0x0020U) /*!< @brief If set match byte 9 of the section with byte filter_bytes[1]. */
#define SFM_API_MPEG_CONTROL_MATCH_BYTE_10            (0x0040U) /*!< @brief If set match byte 10 of the section with byte filter_bytes[2]. */
#define SFM_API_MPEG_CONTROL_MATCH_BYTE_11		      (0x0080U) /*!< @brief If set match byte 11 of the section with byte filter_bytes[3]. */

/* Currently Not Supported */
#if 0
#define SFM_API_MPEG_CONTROL_MATCH_BYTE_12            (0x0100U) /*!< @brief If set match byte 12 of the section with byte filter_bytes[4]. */
#define SFM_API_MPEG_CONTROL_MATCH_BYTE_13            (0x0200U) /*!< @brief If set match byte 13 of the section with byte filter_bytes[5]. */
#endif

#define SFM_API_MPEG_CONTROL_MATCH_TABLE_ID_EXTENSION (0x0400U) /*!< @brief If set table_id_extension shall be matched. */
/**@}*/

/** @addtogroup COMMON_CONTROL Common control parameters
  * @{
  */
#define SFM_API_MPEG_COMMON_CONTROL_ONE_SHOT          (0x0800U) /*!< @brief Indicates if the request should be taken off the queue once the acquisition is complete. */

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
#define SFM_API_MPEG_COMMON_CONTROL_PRIORITY_SYSTEM   (0x1000U) /*!< @brief This sets the priority of the request to system. */
#define SFM_API_MPEG_COMMON_CONTROL_PRIORITY_HIGH     (0x2000U) /*!< @brief This sets the priority of the request to high. */
/* Currently Not Supported */
#if 0
#define SFM_API_MPEG_COMMON_CONTROL_PRIORITY_MED      (0x3000U) /*!< @brief This sets the priority of the request to med. */
#endif

#define SFM_API_MPEG_COMMON_CONTROL_PRIORITY_LOW      (0x4000U) /*!< @brief This sets the priority of the request to low. */

/* Currently Not Supported */
#if 0
#define SFM_API_MPEG_COMMON_CONTROL_PRIORITY_UPDATE   (0x5000U) /*!< @brief This sets the priority of the request to update. */
#endif

/**@}*/

/* Currently Not Supported */
#if 0
#define SFM_API_MPEG_COMMON_CONTROL_NO_CRC            (0x8000U) /*!< @brief Indicates that sections arriving for this request should not undergo CRC checking. */
#endif

/**@}*/
#define SFM_API_MPEG_CONTROL_VERSION_MASK             (0x0003U) /*!< @brief Mask for extraction of just the version values. */
#define SFM_API_MPEG_CONTROL_ACQUIRE_MASK             (0x000CU) /*!< @brief Mask for extraction of just the acquisition type values. */
#define SFM_API_MPEG_COMMON_CONTROL_PRIORITY_MASK     (0x7000U) /*!< @brief Mask for extraction of just the priority values. */

#define SFM_API_MPEG_FILTER_LENGTH                    (12U)          /*!< \brief The number of user defined filter bytes in a user defined section request. */

/** \brief SFM MPEG Control type
 */
typedef uint16_t SFM_API_MPEG_CONTROL;  /*!< \brief Control parameters type */

/** \brief The filtering parameters for an SFM MPEG private section request.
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

typedef struct SFM_API_MPEG_UserDefinedSectionFilterTag
{
    uint32_t tpid;                              /*!< \brief The transport packet id of the required sections. */
    SFM_API_MPEG_CONTROL control;               /*!< \brief One or more of the SFM_API_MPEG_COMMON_CONTROL flags. Note there must be one and only one priority flag. */
    uint32_t timeout;                           /*!< \brief The duration (in msec) the request should be on a filter. If a request has been on the filter for this amount of time, then the request is taken off the filter and a notification send to the client. */
    uint32_t usertag;                           /*!< \brief An user defined identifier to be passed back in the listener. */
    uint8_t  value[SFM_API_MPEG_FILTER_LENGTH]; /*!< \brief An array of bytes that the section shall match when qualified with the mask. */
    uint8_t  mask[SFM_API_MPEG_FILTER_LENGTH];  /*!< \brief The qualifying mask which defines which bits of the filter value has to match the section being filtered. */
    uint8_t  mode[SFM_API_MPEG_FILTER_LENGTH];  /*!< \brief Section positive (mode bit=0) or negative (mode bit=1) filter. See above for operational details. */
}SFM_API_MPEG_UserDefinedSectionFilter;

/*===========================================================================*/
/**  \brief Request for an SFM section or table, using user defined filter bytes.
  *  This request sections/tables using the versatile mask, value, mode array to specify
  *  any combination of bytes to filter on.
  *
  *  \param[in] session_handle Handle to a session.
  *  \param[in] filter_params Pointer to the structure that contains the filter parameters.
  *             Note: What this pointer points to needs to remain valid until after the return of the
  *                   corresponding call to SFM_API_MPEG_CancelRequest, SFM_SESSION_CancelAllRequests or the corresponding
  *                   one shot filter has been acquired.
  *  \param[in] persistent_request If true, this request will remain on a section filter until it is explicitly
  *             cancelled by the client. If false, the request will be removed from the filter and requeued
  *             when a section is received. Note that incorrectly setting this to true can
  *             result in resource starvation for other clients and requests with the SFM.
  *  \param[out] request_handle A handle for the client to qualify listener.
  *  \retval #SFM_API_STATUS_OK on successful completion
  *  \retval #SFM_API_STATUS_INVALID_FILTER_PARAMETERS if the filter parameters are invalid
  *  \retval #SFM_API_STATUS_INVALID_HANDLE if the handle is invalid
  *  \retval #SFM_API_STATUS_FAILURE on any other failure
  *
  */
/*===========================================================================*/
SYSTEM_STATUS SFM_API_MPEG_UserDefinedSectionRequestEx(
                          SFM_API_SESSION_HANDLE session_handle,
                          SFM_API_MPEG_UserDefinedSectionFilter *filter_params,
                          bool persistent_request,
                          SFM_API_REQUEST_HANDLE *request_handle);

/*===========================================================================*/
/**  \brief Cancel Request.
  *  A call to this function shall cancel the request for a specific section, as specified by
  *  the parameter request_handle, and free any stored sections associated with that request.
  *  \note This function need not be called for single shot requests which have completed.
  *  \note This function must never be called from within the context of an SFM callback.
  *  \param[in] request_handle The handle of the Request that is required to be cancelled.
  *  \retval #SFM_API_STATUS_OK on successful completion
  *  \retval #SFM_API_STATUS_INVALID_HANDLE if the handle is invalid
  *  \retval #SFM_API_STATUS_FAILURE on any other failure
  *  \pre A request, associated with request_handle shall have been created and not already cancelled.
  *
  */
 /*===========================================================================*/
SYSTEM_STATUS SFM_API_MPEG_CancelRequest(SFM_API_REQUEST_HANDLE request_handle);


/*===========================================================================*/
/**  \brief Provides the user with a pointer to an SFM section.
  *  Allows the client to retrieve section data.
  *  The size of data is returned in *section_length and a pointer to the data
  *  is returned in *section_data.
  *  Returns SFM_API_STATUS_OK if section data is retrieved successfully,
  *  otherwise returns  SFM_API_STATUS_ERROR.
  *  The data is available until SFM_API_MPEG_DeleteSection is called.
  *
  *  \note This function must never be called from within the
  *        context of an SFM callback.
  *
  *  \param[in] section_handle The handle of the section to be copied.
  *  \param[out] section_length A ptr used to store the length of the retrieved data.
  *  \param[in] section_data Address of the pointer used to store
  *             pointer to the section data.
  *  \retval #SFM_API_STATUS_OK on successful completion
  *  \retval #SFM_API_STATUS_INVALID_HANDLE if the handle is invalid
  *  \retval #SFM_API_STATUS_FAILURE on any other failure
  *  \pre The user shall have been informed of the incoming section
  *       via the listener function.
  *
  */
/*===========================================================================*/
SYSTEM_STATUS SFM_API_MPEG_GetSection(SFM_API_SECTION_HANDLE section_handle,
                                      uint32_t *section_length,
                                      uint8_t **section_data);

/*===========================================================================*/
/**  \brief Deletes a previously stored section.
  *  Deletes the section associated to the section_handle. Returns SFM_API_STATUS_OK if
  *  sucessful, SFM_API_STATUS_INVALID_HANDLE if the section_handle is invalid.
  *  Note, this function must never be called from within the context of an SFM callback.
  *
  *  \param[in] section_handle The handle of the section that can be deleted.
  *  \retval #SFM_API_STATUS_OK on successful completion
  *  \retval #SFM_API_STATUS_INVALID_HANDLE if the handle is invalid
  *  \retval #SFM_API_STATUS_FAILURE on any other failure
  *  \pre The user shall have been informed of the incoming section via the listener function.
  *
  */
/*===========================================================================*/
SYSTEM_STATUS SFM_API_MPEG_DeleteSection(SFM_API_SECTION_HANDLE section_handle);

/** \}
   */
#endif    /* SFM_API_MPEG_H */

