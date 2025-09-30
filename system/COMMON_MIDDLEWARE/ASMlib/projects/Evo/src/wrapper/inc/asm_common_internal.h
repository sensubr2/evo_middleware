/*
    Copyright (c) NDS Limited 2005-2008

    P R O P R I E T A R Y  & C O N F I D E N T I A L

    The copyright of this code and related documentation together with
    any other associated intellectual property rights are vested in
    NDS Limited and may not be used except in accordance with the terms
    of the licence that you have entered into with NDS Limited.
    Use of this material without an express licence from NDS Limited
    shall be an infringement of copyright and any other intellectual
    property rights that may be incorporated with this material.
*/



#ifndef ASM_COMMON_INTERNAL_H_
#define ASM_COMMON_INTERNAL_H_

#include "system_common.h"
#include "systemutil_thread.h"

/*****************************************************************************\
  \MACROS
\*****************************************************************************/
/** @brief Defines the configuration filename */
#define ASM_CONFIG_FILENAME                 		("asm.cfg")
#define SYSTEMCOMMON_CONFIG_FILE			        "systemcommon.cfg"

#define FUSION_DYNAMIC_TSA_SECTION					"FUSION_DYNAMIC_TSA"
#define FUSION_DYNAMIC_TSA_B2B_DISABLED         	"FUSION_DYNAMIC_TSA_B2B_DISABLED"

#define ASM_BYTES_IN_KB                     		(1024u)
#define ASM_POSIX_ERROR         	            	((int)-1)       /*!< @brief ASM posix error */
#define ASM_POSIX_OK								((int)0)        /*!< @brief ASM posix OK */
#define ASM_SFM_MPEG_FILTER_LENGTH					(12U)          /*!< \brief The number of user defined filter bytes in a user defined section request. */
#define ASM_SFM_MPEG_COMMON_CONTROL_PRIORITY_LOW	(0x4000U) /*!< @brief This sets the priority of the request to low. */

#define ASM_SFM_SESSION_HANDLE_INVALID      		(0xFFFFFFFFU) /*!< \brief Invalid Handle for a Session Handle */
#define ASM_SFM_SECTION_HANDLE_INVALID  		    (0xFFFFFFFFU) /*!< \brief Invalid Handle for a Section Handle*/
#define ASM_SFM_SECTION_REQUEST_HANDLE_INVALID 		(NULL) /*!< \brief Invalid Handle for a Section Request */

#define ASM_SFM_ID 1U          /*!< \brief SFM Interface Id */

#define ASM_SFM_STATUS_OK                (SYSTEM_MAKE_COMPONENT_STATUS(SFM_COMP_ID, ASM_SFM_ID, SEVERITY_NONE,    0))  /*!< \brief Success status for SFM_API */
#define ASM_SFM_STATUS_TABLE_COMPLETE    (SYSTEM_MAKE_COMPONENT_STATUS(SFM_COMP_ID, ASM_SFM_ID, SEVERITY_NONE,    1))  /*!< \brief Indicates that this is the last section of a requested table or range of sections*/
#define ASM_SFM_STATUS_CANCEL_SUCCESSFUL (SYSTEM_MAKE_COMPONENT_STATUS(SFM_COMP_ID, ASM_SFM_ID, SEVERITY_NONE,    2))  /*!< \brief Indicates that the cancelling of a section has occurred
                                                                                                                            be freed*/
#define ASM_SFM_STATUS_SESSION_DESTROYED (SYSTEM_MAKE_COMPONENT_STATUS(SFM_COMP_ID, ASM_SFM_ID, SEVERITY_NONE,    3))  /*!< \brief Indicates that the destroying of a session has occurred successfully*/
#define ASM_SFM_STATUS_VERSION_CHANGED   (SYSTEM_MAKE_COMPONENT_STATUS(SFM_COMP_ID, ASM_SFM_ID, SEVERITY_WARNING, 4))  /*!< \brief Indicates that a table (private section request)
                                                                                                                            has changed version since the last section was received*/
#define ASM_SFM_STATUS_TIMEOUT           (SYSTEM_MAKE_COMPONENT_STATUS(SFM_COMP_ID, ASM_SFM_ID, SEVERITY_WARNING, 5))  /*!< \brief Request timed out */
#define ASM_SFM_STATUS_INVALID_FILTER_PARAMETERS (SYSTEM_MAKE_COMPONENT_STATUS(SFM_COMP_ID, ASM_SFM_ID, SEVERITY_WARNING, 6))  /*!< \brief The filter parameters were invalid */
#define ASM_SFM_STATUS_MEMORY_FAILURE    (SYSTEM_MAKE_COMPONENT_STATUS(SFM_COMP_ID, ASM_SFM_ID, SEVERITY_WARNING, 7))  /*!< \brief Ran out of memory for the operation */
#define ASM_SFM_STATUS_INVALID_HANDLE    (SYSTEM_MAKE_COMPONENT_STATUS(SFM_COMP_ID, ASM_SFM_ID, SEVERITY_SEVERE,  8))  /*!< \brief Invalid handle */
#define ASM_SFM_STATUS_INVALID_MC_HANDLE (SYSTEM_MAKE_COMPONENT_STATUS(SFM_COMP_ID, ASM_SFM_ID, SEVERITY_SEVERE,  9))  /*!< \brief The media connection does not exist */
#define ASM_SFM_STATUS_FAILURE           (SYSTEM_MAKE_COMPONENT_STATUS(SFM_COMP_ID, ASM_SFM_ID, SEVERITY_SEVERE,  10)) /*!< \brief Failure status for SFM_API */
#define ASM_SFM_STATUS_SESSION_SUSPENDED (SYSTEM_MAKE_COMPONENT_STATUS(SFM_COMP_ID, ASM_SFM_ID, SEVERITY_NONE,    11)) /*!< \brief Indicates that a session suspend operation completed */
#define ASM_SFM_STATUS_CANCEL_ALL        (SYSTEM_MAKE_COMPONENT_STATUS(SFM_COMP_ID, ASM_SFM_ID, SEVERITY_NONE,    12)) /*!< \brief Indicates that a cancel all operation completed */

/*****************************************************************************\
  \User defined types
\*****************************************************************************/
typedef void* ASM_SFM_SECTION_REQUEST_HANDLE; /*!< \brief Handle of section filter request*/
typedef uint32_t ASM_SFM_SECTION_HANDLE;  /*!< \brief Section handle (i.e. Not using now)*/
typedef uint32_t ASM_SFM_SESSION_HANDLE;  /*!< \brief Session Handle type */
typedef usUsertag_t ASM_SFM_UserTag;
/** \brief SFM MPEG Control type
 */
typedef uint16_t ASM_SFM_MPEG_CONTROL;  /*!< \brief Control parameters type */

/* General definitions */
typedef enum ASM_RUN_LEVEL_REQUEST_Tag
{
	ASM_RUN_LEVEL_REQUEST_Undef = 0,
	ASM_RUN_LEVEL_REQUEST_Initialise,
	ASM_RUN_LEVEL_REQUEST_Prepare,
	ASM_RUN_LEVEL_REQUEST_Active,
	ASM_RUN_LEVEL_REQUEST_PVR,
	ASM_RUN_LEVEL_REQUEST_LOWPOWER,
	ASM_RUN_LEVEL_REQUEST_Standby,
	ASM_RUN_LEVEL_REQUEST_Shutdown,
	ASM_RUN_LEVEL_REQUEST_The_End, /* terminate ASM thread */
	ASM_RUN_LEVEL_REQUEST_LastValue
} ASM_RUN_LEVEL_REQUEST;

/** @defgroup Y BYTE FORMATTING FOR SECTION REQUEST
 * The filtering parameters for an SFM MPEG private section request.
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
typedef struct ASM_SFM_MPEG_UserDefinedSectionFilterTag
{
    uint32_t tpid;                              /*!< \brief The transport packet id of the required sections. */
    ASM_SFM_MPEG_CONTROL control;               /*!< \brief One or more of the SFM_API_MPEG_COMMON_CONTROL flags. Note there must be one and only one priority flag. */
    uint32_t timeout;                           /*!< \brief The duration (in msec) the request should be on a filter. If a request has been on the filter for this amount of time, then the request is taken off the filter and a notification send to the client. */
    uint32_t usertag;                           /*!< \brief An user defined identifier to be passed back in the listener. */
    uint8_t  value[ASM_SFM_MPEG_FILTER_LENGTH]; /*!< \brief An array of bytes that the section shall match when qualified with the mask. */
    uint8_t  mask[ASM_SFM_MPEG_FILTER_LENGTH];  /*!< \brief The qualifying mask which defines which bits of the filter value has to match the section being filtered. */
    uint8_t  mode[ASM_SFM_MPEG_FILTER_LENGTH];  /*!< \brief Section positive (mode bit=0) or negative (mode bit=1) filter. See above for operational details. */
}ASM_SFM_MPEG_UserDefinedSectionFilter;

/** \brief Listener for section acquisition.
  *  This listener is called when a matching section to a request is acquired, or when the timeout completes.
  *  \Note The client code for the listener should use minimal Stack space, and processing cycles.
  *        It should return as swiftly as possible.
  *
  *  \param[in] request_handle Handle for the client to qualify listener from the component, or #SFM_API_REQUEST_HANDLE_INVALID.
  *  \param[in] status The status acts as an event indication. The possible events are:
  *                    - #ASM_SFM_STATUS_OK:                A section was received ok. Its section handle is as indicated.
  *                    - #ASM_SFM_STATUS_TABLE_COMPLETE:    A section was received which represents the final section required to
  *                                                         complete a request for a whole table, its section handle is as indicated.
  *                                                         If this request was a one shot then the request was also
  *                                                         successfully cancelled for the user, and the user may free any memory
  *                                                         associated with the request parameters.
  *                    - #ASM_SFM_STATUS_VERSION_CHANGED:   Whilst attempting to complete a request for a table a version number of the
  *                                                         table changed. This is reported only if the version changes after an initial
  *                                                         section has been received and before all the sections required to complete
  *                                                         the table have been received. I.e. If this is a multi-shot request and a
  *                                                         whole table has already been received, and a new section for the next
  *                                                         acquisition of the same table has not yet been received, then no change in
  *                                                         version will be reported.
  *                    - #ASM_SFM_STATUS_CANCEL_SUCCESSFUL: A user requested a cancel of a request, and it was completed successfully.
  *                                                         The section handle shall be set to SFM_API_SECTION_HANDLE_INVALID.
  *                                                         The user shall not free any memory associated with the request parameters
  *                                                         until this cancel notification has been received.
  *                    - #ASM_SFM_STATUS_TIMEOUT:           The acquisition of a table or section failed (and the request was placed
  *                                                         to the back of the queue) due to a timeout occurring.
  *  \param[in] usertag The tag passed in as part of the request structure. May be used by the client to help identify this request.
  *  \param[in] section_handle The handle for the section acquired or #SFM_API_SECTION_HANDLE_INVALID.
  *  \retval void
  */
typedef void (*ASM_SFM_SESSION_SECTION_LISTENER) (ASM_SFM_SECTION_REQUEST_HANDLE request_handle,
                                                  SYSTEM_STATUS status,
                                                  ASM_SFM_UserTag usertag,
                                                  ASM_SFM_SECTION_HANDLE section_handle);
/**
 * @brief Listener for session state changes.
 *
 * This listener is called when a state change occurs on a session.
 * @Note The client code for the listener should use minimal Stack space, and processing cycles.
 *       It should return as swiftly as possible.
 *
 * @param[in] session_handle    Handle for the client to qualify listener from the component.
 * @param[in] status            The status acts as an event indication. The possible events are:
 *                              - #ASM_SFM_STATUS_CANCEL_ALL:           A user requested to cancel all requests on a session, which was completed
 *                                                                      successfully. The user shall not free any memory associated with any
 *                                                                      requests on the session until this cancel notification has been received.
 *                              - #ASM_SFM_STATUS_SESSION_DESTROYED:    Indicates that a request to destroy a session has completed successfully.
 *                                                                      Following a call to session destroy the user shall not free any memory
 *                                                                      associated with the request parameters of requests associated with this
 *                                                                      session until this notification has been received.
 *                              - #ASM_SFM_STATUS_SESSION_SUSPENDED:    Indicates that a request to suspend a session has completed successfully.
 *                                                                      All the requests for the session have been placed in the suspended queue.
 */
typedef void (*ASM_SFM_SESSION_STATE_LISTENER)(ASM_COMMON_SESSION_HANDLE session_handle,
                                               SYSTEM_STATUS          status);

/*****************************************************************************\
  \PROTOTYPES
\*****************************************************************************/
SYSTEM_STATUS ASM_GetContext(SYSTEMUTIL_CTX_Context* pContext);

#endif  /* ASM_COMMON_INTERNAL_H_ */



