#ifndef SFM_API_SESSION_H
#define SFM_API_SESSION_H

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

/** \addtogroup SFM
  * \{
  */  

/** \defgroup SFM_API_SESSION

  */

/**
 *
 *
 *
 *
   <h2> SFM API interface, Session class </h2>
   <p> This class allows a user to create, manage and destroy an SFM session. A session
       shall be associated with a  media  connection, from which appropriate resources shall be acquired for the acquisition of sections.</p>

   <p> A user may close the session at any point, the closing
       of a session shall release all resources associated with that session, and any memory associated with that
       session.</p>

 */

/** \addtogroup SFM_API_SESSION
  * \{
  */

/** \brief Listener for section acquisition.
  *  This listener is called when a matching section to a request is acquired, or when the timeout completes.
  *  \Note The client code for the listener should use minimal Stack space, and processing cycles.
  *        It should return as swiftly as possible.
  *
  *  \param[in] request_handle Handle for the client to qualify listener from the component, or #SFM_API_REQUEST_HANDLE_INVALID.
  *  \param[in] status The status acts as an event indication. The possible events are:
  *                    - #SFM_API_STATUS_OK:                A section was received ok. Its section handle is as indicated.
  *                    - #SFM_API_STATUS_TABLE_COMPLETE:    A section was received which represents the final section required to
  *                                                         complete a request for a whole table, its section handle is as indicated.
  *                                                         If this request was a one shot then the request was also
  *                                                         successfully cancelled for the user, and the user may free any memory
  *                                                         associated with the request parameters.
  *                    - #SFM_API_STATUS_VERSION_CHANGED:   Whilst attempting to complete a request for a table a version number of the
  *                                                         table changed. This is reported only if the version changes after an initial
  *                                                         section has been received and before all the sections required to complete
  *                                                         the table have been received. I.e. If this is a multi-shot request and a
  *                                                         whole table has already been received, and a new section for the next
  *                                                         acquisition of the same table has not yet been received, then no change in
  *                                                         version will be reported.
  *                    - #SFM_API_STATUS_CANCEL_SUCCESSFUL: A user requested a cancel of a request, and it was completed successfully.
  *                                                         The section handle shall be set to SFM_API_SECTION_HANDLE_INVALID.
  *                                                         The user shall not free any memory associated with the request parameters
  *                                                         until this cancel notification has been received.
  *                    - #SFM_API_STATUS_TIMEOUT:           The acquisition of a table or section failed (and the request was placed
  *                                                         to the back of the queue) due to a timeout occurring.
  *  \param[in] usertag The tag passed in as part of the request structure. May be used by the client to help identify this request.
  *  \param[in] section_handle The handle for the section acquired or #SFM_API_SECTION_HANDLE_INVALID.
  *  \retval void
  */
typedef void (*SFM_API_SESSION_SECTION_LISTENER) (SFM_API_REQUEST_HANDLE request_handle,
                                                  SYSTEM_STATUS status,
                                                  uint32_t usertag,
                                                  SFM_API_SECTION_HANDLE section_handle);

/**
 * @brief Listener for session state changes.
 *
 * This listener is called when a state change occurs on a session.
 * @Note The client code for the listener should use minimal Stack space, and processing cycles.
 *       It should return as swiftly as possible.
 *
 * @param[in] session_handle    Handle for the client to qualify listener from the component.
 * @param[in] status            The status acts as an event indication. The possible events are:
 *                              - #SFM_API_STATUS_CANCEL_ALL:           A user requested to cancel all requests on a session, which was completed
 *                                                                      successfully. The user shall not free any memory associated with any
 *                                                                      requests on the session until this cancel notification has been received.
 *                              - #SFM_API_STATUS_SESSION_DESTROYED:    Indicates that a request to destroy a session has completed successfully.
 *                                                                      Following a call to session destroy the user shall not free any memory
 *                                                                      associated with the request parameters of requests associated with this
 *                                                                      session until this notification has been received.
 *                              - #SFM_API_STATUS_SESSION_SUSPENDED:    Indicates that a request to suspend a session has completed successfully.
 *                                                                      All the requests for the session have been placed in the suspended queue.
 */
typedef void (*SFM_API_SESSION_STATE_LISTENER)(SFM_API_SESSION_HANDLE session_handle,
                                               SYSTEM_STATUS          status);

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
SYSTEM_STATUS SFM_API_SESSION_CreateSimpleSession(
                             SFM_API_SESSION_HANDLE *session_handle,
                             SFM_API_SESSION_SECTION_LISTENER section_listener,
                             MCM_MEDIACONN_HANDLE media_connection_handle);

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
SYSTEM_STATUS SFM_API_SESSION_DestroySession(SFM_API_SESSION_HANDLE session_handle);

/**
  * \}
  */

/** 
  * \}
  */

#endif /*SFM_API_SESSION_H*/



