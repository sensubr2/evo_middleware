#ifndef SFM_API_SESSION_H
#define SFM_API_SESSION_H
#if 0
#include "sfm_common.h"
#endif
#include "mcm_common.h"
#include "system_common.h"
#include "sfm_api.h"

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
/** @addtogroup SFM_API
  *@{*/
/**
 * @mainpage SFM - Section Filter Management component API interface SESSION class header file
 *
 *
 *
 * @author Chris Mills
 * @version 2.0.0 Draft A
 * @date 18/12/2006
 *
   <h2> SFM API interface, Session class </h2>
   <p> This class allows a user to create, manage and destroy an SFM session. A session
       shall be associated with a buffer, in which acquired sections shall be used, and a media
       connection, from which appropriate resources shall be acquired for the acquisition of sections.</p>

   <p> An SFM session has a lifecycle which takes it from an inactive state, through to a suspended state
       and then, through the association of the session with a mediaconnection, to an active state. During the
       suspended state no section acquisitions shall be made, and no resources associated with a specific media
       connection shall be used. During the active state section acquisitions shall begin, using appropriate
       resources associated with a specific media connection. A user may transition the session from the active
       to the standby state, and vice-versa, at any point. A user may close the session at any point, the closing
       of a session shall release all resources associated with that session, and any memory associated with that
       session.</p>

   <p> Each session in active state is associated with a hardware profile.  Hardware profiles are defined in the
       SFM configuration file.  The parameters are implementation-specific and may control settings such as
       hardware section buffer size.  The default profile can fulfill all requests but may not offer best
       performance in all situations.</p>
 */
/** @defgroup SFM_API_SESSION SFM_API_SESSION Interface

  */

/** @addtogroup SFM_API_SESSION
  * @{
  */

#ifdef __cplusplus
extern "C" {
#endif

/** @brief Defines the flow rate of sections in this session.
  */
typedef enum SFM_API_SESSION_FlowTag
{
  SFM_API_SESSION_FlowUNDEF=0,
  SFM_API_SESSION_FlowLowRateSmallSections,    /*!< @brief Small sections arriving at a low rate. */
  SFM_API_SESSION_FlowMediumRateSmallSections, /*!< @brief Small sections arriving at a medium rate. */
  SFM_API_SESSION_FlowHighRateSmallSections,   /*!< @brief Small sections arriving at a high rate. */
  SFM_API_SESSION_FlowLowRateLargeSections,    /*!< @brief Large sections arriving at a low rate. */
  SFM_API_SESSION_FlowMediumRateLargeSections, /*!< @brief Large sections arriving at a medium rate. */
  SFM_API_SESSION_FlowHighRateLargeSections,   /*!< @brief Large sections arriving at a high rate. */
  SFM_API_SESSION_FlowLastValue
} SFM_API_SESSION_Flow;

/** @brief Listener for section acquisition.
  *  This listener is called when a matching section to a request is acquired, or when the timeout completes.
  *  @Note The client code for the listener should use minimal Stack space, and processing cycles.
  *        It should return as swiftly as possible.
  *
  *  @param[in] request_handle Handle for the client to qualify listener from the component, or #SFM_API_REQUEST_HANDLE_INVALID.
  *  @param[in] status The status acts as an event indication. The possible events are:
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
  *  @param[in] usertag The tag passed in as part of the request structure. May be used by the client to help identify this request.
  *  @param[in] section_handle The handle for the section acquired or #SFM_API_SECTION_HANDLE_INVALID.
  *  @retval void
  */
typedef void (*SFM_API_SESSION_SECTION_LISTENER) (SFM_API_REQUEST_HANDLE request_handle,
                                                  SYSTEM_STATUS status,
                                                  uint32_t usertag,
                                                  SFM_API_SECTION_HANDLE section_handle);


/** @brief Listener for session state changes.
  *  This listener is called when a state change occurs on a session.
  *  @Note The client code for the listener should use minimal Stack space, and processing cycles.
  *        It should return as swiftly as possible.
  *
  *  @param[in] session_handle Handle for the client to qualify listener from the component.
  *  @param[in] status The status acts as an event indication. The possible events are:
  *                     - #SFM_API_STATUS_CANCEL_ALL:        A user requested to cancel all requests on a session, which was completed
  *                                                          successfully. The user shall not free any memory associated with any
  *                                                          requests on the session until this cancel notification has been received.
  *                     - #SFM_API_STATUS_SESSION_DESTROYED: Indicates that a request to destroy a session has completed successfully.
  *                                                          Following a call to session destroy the user shall not free any memory
  *                                                          associated with the request parameters of requests associated with this
  *                                                          session until this notification has been received.
  *                     - #SFM_API_STATUS_SESSION_SUSPENDED: Indicates that a request to suspend a session has completed successfully.
  *                                                          All the requests for the session have been placed in the suspended queue.
  *  @retval void
  */
typedef void (*SFM_API_SESSION_STATE_LISTENER) (SFM_API_SESSION_HANDLE session_handle,
                                                SYSTEM_STATUS status);


/**  @brief Creates a session between a client and the SFM.
  *  Creates a session between a client and Section Filter Management. This gives
  *  context to calls to request sections, as well as specifying the max buffer size for storing
  *  sections. A buffer of the specified size is allocated for the entire session, not for each
  *  request within the session. The session shall be created in the suspened state, with no
  *  assigned MCM media connection.
  *
  *  @param[in] max_buffer_size - The max size in Kbytes of memory that a session can use to store sections.
  *  @param[out] session_handle - A pointer to the session handle.
  *  @param[in]  session_listener - A listener to be called as a result of certain events @ref SFM_API_SESSION_SECTION_LISTENER.
  *  @param[in]  state_listener - A listener to be called as a result of state changes to a session @ref SFM_API_SESSION_STATE_LISTENER.
  *  @retval #SFM_API_STATUS_OK on successful completion
  *  @retval #SFM_API_STATUS_MEMORY_FAILURE on any memory allocation failure
  *  @retval #SFM_API_STATUS_FAILURE on any other failure
  *  @post The SFM session associated with session_handle shall enter the suspended state.
  *  @see @link SFM_API_SESSION_DestroySession SFM_API_SESSION_DestroySession @endlink.
  */
SYSTEM_STATUS SFM_API_SESSION_CreateSession(uint32_t max_buffer_size,
                                            SFM_API_SESSION_HANDLE *session_handle,
                                            SFM_API_SESSION_SECTION_LISTENER section_listener,
                                            SFM_API_SESSION_STATE_LISTENER state_listener);

#ifdef  __SFM_DEBUG_SESSION_LIFECYCLE__
SYSTEM_STATUS SFM_API_SESSION_CreateSessionDebug(uint32_t max_buffer_size,
                                                 SFM_API_SESSION_HANDLE *session_handle,
                                                 SFM_API_SESSION_SECTION_LISTENER section_listener,
                                                 SFM_API_SESSION_STATE_LISTENER state_listener,
                                                 const char * file,
                                                 int line);
#define SFM_API_SESSION_CreateSession(BS, SH, SEL, STL) SFM_API_SESSION_CreateSessionDebug(BS, SH, SEL, STL, __FILE__,__LINE__)
#endif  /* __SFM_DEBUG_SESSION_LIFECYCLE__ */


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
SYSTEM_STATUS SFM_API_SESSION_AssignConnection(SFM_API_SESSION_HANDLE session_handle,
                                               MCM_MEDIACONN_HANDLE media_connection_handle,
                                               SFM_API_SESSION_Flow flow_rate);
#ifdef  __SFM_DEBUG_SESSION_LIFECYCLE__
SYSTEM_STATUS SFM_API_SESSION_AssignConnectionDebug(SFM_API_SESSION_HANDLE session_handle,
                                                    MCM_MEDIACONN_HANDLE media_connection_handle,
                                                    SFM_API_SESSION_Flow flow_rate,
                                                    const char * file,
                                                    int line);
#define SFM_API_SESSION_AssignConnection(SH,MC,FR) SFM_API_SESSION_AssignConnectionDebug(SH,MC,FR, __FILE__,__LINE__)
#endif  /* __SFM_DEBUG_SESSION_LIFECYCLE__ */

/** @brief Place the session in the suspended state.
  * Place a session in the suspended state, and disassociate the current session
  * from it's media connection. During the suspended state no sections shall be filtered for, but
  * all requests shall be maintained. The session may be moved back in to the active state with
  * a call to SFM_API_SESSION_AssignConnection(), at which point all section filtering shall resume.
  *
  * @param[in] session_handle - A unique identifier of this session
  * @retval #SFM_API_STATUS_OK on successful completion
  * @retval #SFM_API_STATUS_INVALID_HANDLE if the handle passed is invalid
  * @retval #SFM_API_STATUS_FAILURE on any other failure
  * @pre The SFM session associated with session_handle shall be in the active state
  * @post The SFM session associated with session_handle shall be in the suspended state
  */
SYSTEM_STATUS SFM_API_SESSION_Suspend(SFM_API_SESSION_HANDLE session_handle);
#ifdef  __SFM_DEBUG_SESSION_LIFECYCLE__
SYSTEM_STATUS SFM_API_SESSION_SuspendDebug(SFM_API_SESSION_HANDLE session_handle,
                                           const char * file,
                                           int line);
#define SFM_API_SESSION_Suspend(SH) SFM_API_SESSION_SuspendDebug(SH, __FILE__,__LINE__)
#endif  /* __SFM_DEBUG_SESSION_LIFECYCLE__ */


/** @brief Cancel all requests associated with a specific SFM session
  * @param[in] session_handle - A unique identifier of this session
  * @retval #SFM_API_STATUS_OK on successful completion
  * @retval #SFM_API_STATUS_INVALID_HANDLE if the handle passed is invalid
  * @retval #SFM_API_STATUS_FAILURE on any other failure
  * @pre The session shall exist and be in the suspended or active states
  */
SYSTEM_STATUS SFM_API_SESSION_CancelAllRequests(SFM_API_SESSION_HANDLE session_handle);

#ifdef  __SFM_DEBUG_SESSION_LIFECYCLE__
SYSTEM_STATUS SFM_API_SESSION_CancelAllRequestsDebug(SFM_API_SESSION_HANDLE session_handle,
                                                     const char * file,
                                                     int line);
#define SFM_API_SESSION_CancelAllRequests(SH) SFM_API_SESSION_CancelAllRequestsDebug(SH, __FILE__,__LINE__)
#endif  /* __SFM_DEBUG_SESSION_LIFECYCLE__ */

/**  @brief Destroys a previous created session.
  *  Destroys a previously created session between a client and the SFM.
  *  If a valid session_handle is provided then this will also remove any requests
  *  associated with this session and any memory also associated with this session.
  *
  *  @param[in] session_handle - The handle of the section to destroy.
  *  @retval #SFM_API_STATUS_OK on successful completion
  *  @retval #SFM_API_STATUS_INVALID_HANDLE if the handle passed is invalid
  *  @retval #SFM_API_STATUS_FAILURE on any other failure
  *  @pre The session shall exist and be in the suspended or active states
  */
SYSTEM_STATUS SFM_API_SESSION_DestroySession(SFM_API_SESSION_HANDLE session_handle);

#ifdef  __SFM_DEBUG_SESSION_LIFECYCLE__
SYSTEM_STATUS SFM_API_SESSION_DestroySessionDebug(SFM_API_SESSION_HANDLE session_handle,
                                                  const char * file,
                                                  int line);
#define SFM_API_SESSION_DestroySession(SH) SFM_API_SESSION_DestroySessionDebug(SH, __FILE__, __LINE__)
#endif  /* __SFM_DEBUG_SESSION_LIFECYCLE__ */

  /**@}
  */
/**@}*/
#ifdef __cplusplus
}
#endif
#endif /*SFM_API_SESSION_H*/
