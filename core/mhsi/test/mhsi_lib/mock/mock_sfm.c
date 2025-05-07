#include <stdint.h>
#include <stdbool.h>
#include <type.h>
#include "mcm_common.h"
#include "system_common.h"
#include "sfm_api.h"
#include "sfm_api_session.h"
#include "sfm_api_mpeg.h"


typedef void (*SFM_API_SESSION_STATE_LISTENER) (SFM_API_SESSION_HANDLE session_handle,
                                                SYSTEM_STATUS status);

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
                                      uint8_t **section_data)
{
    return SFM_API_STATUS_OK;
}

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

SYSTEM_STATUS SFM_API_MPEG_UserDefinedSectionRequestEx(SFM_API_SESSION_HANDLE session_handle,
                                                       SFM_API_MPEG_UserDefinedSectionFilter *filter_params,
                                                       bool persistent_request,
                                                       SFM_API_REQUEST_HANDLE *request_handle)
{
    return SFM_API_STATUS_OK;
}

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
SYSTEM_STATUS SFM_API_MPEG_CancelRequest(SFM_API_REQUEST_HANDLE request_handle)
{
    return SFM_API_STATUS_OK;
}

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
SYSTEM_STATUS SFM_API_MPEG_DeleteSection(SFM_API_SECTION_HANDLE section_handle)
{
    return SFM_API_STATUS_OK;
}

/*===========================================================================*/
/**  \brief Creates a session between a client and the SFM & assigns media connection handle.
  *  Creates a session between a client and Section Filter Management.
  *  Assign a media connection handle to a created SFM session.
  *  \param[out] session_handle - A pointer to the session handle.
  *  \param[in]  section_listener - A listener to be called as a result of certain events \ref SFM_API_SESSION_SECTION_LISTENER.
  *  \param[in] media_connection_handle - A media connection handle to associate with this session
  *  \retval #SFM_API_STATUS_OK on successful completion
  *  \retval #SFM_API_STATUS_MEMORY_FAILURE on any memory allocation failure
  * \retval #SFM_API_STATUS_INVALID_MC_HANDLE on failure to retrieve the media connection details
  *  \retval #SFM_API_STATUS_FAILURE on any other failure
  *  \post The SFM session associated with session_handle shall enter the suspended state.
  *  \see \link SFM_API_SESSION_DestroySession SFM_API_SESSION_DestroySession \endlink.
  */
/*===========================================================================*/
SYSTEM_STATUS SFM_API_SESSION_CreateSession(uint32_t max_buffer_size,
                                            SFM_API_SESSION_HANDLE *session_handle,
                                            SFM_API_SESSION_SECTION_LISTENER section_listener,
                                            SFM_API_SESSION_STATE_LISTENER state_listener)
{
    return SFM_API_STATUS_OK;
}
/*===========================================================================*/
/** @brief Assign a media connection handle to an SFM session.
  * This function shall associate an SFM session with a specific media connection handle. This function may only
  * be called in the suspended state. Upon calling this function SFM shall transition to the active state.
  * SFM shall use parameters defined in the SFM configuration file to configure the underlying hardware to
  * fulfill requests on this session.  Two or more sessions can share the same media connection.
  *
  * @param[in] session_handle - A unique identifier of this session, see @ref SFM_API_SESSION_CreateSession
  * @param[in] media_connection_handle - A media connection handle to associate with this session
  * @param[in] flow_rate - The suggested rate of flow of incoming sections. This shall be mapped to values in the configuration
  *                         file, to define various hardware configuration settings.
  * @retval #SFM_API_STATUS_OK on successful completion
  * @retval #SFM_API_STATUS_INVALID_HANDLE if the handle passed is invalid
  * @retval #SFM_API_STATUS_INVALID_MC_HANDLE on failure to retrieve the media connection details
  * @retval #SFM_API_STATUS_FAILURE on any other failure
  * @pre The SFM session associated with session_handle shall be in the suspended state
  * @post The SFM session associated with session_handle shall be in the active state
  */
/*===========================================================================*/
SYSTEM_STATUS SFM_API_SESSION_AssignConnection(SFM_API_SESSION_HANDLE session_handle,
                                               MCM_MEDIACONN_HANDLE media_connection_handle,
                                               SFM_API_SESSION_Flow flow_rate)
{
    return SFM_API_STATUS_OK;
}

/*===========================================================================*/
/**  \brief Destroys a previous created session.
  *  Destroys a previously created session between a client and the SFM.
  *  If a valid session_handle is provided then this will also remove any requests
  *  associated with this session and any memory also associated with this session.
  *
  *  \param[in] session_handle - The handle of the section to destroy.
  *  \retval #SFM_API_STATUS_OK on successful completion
  *  \retval #SFM_API_STATUS_INVALID_HANDLE if the handle passed is invalid
  *  \retval #SFM_API_STATUS_FAILURE on any other failure
  *  \pre The session shall exist and be in the suspended or active states
  */
/*===========================================================================*/
SYSTEM_STATUS SFM_API_SESSION_DestroySession(SFM_API_SESSION_HANDLE session_handle)
{
    return SFM_API_STATUS_OK;
}
