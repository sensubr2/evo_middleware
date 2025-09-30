/*
    Copyright (c) NDS Limited 2005

    P R O P R I E T A R Y  & C O N F I D E N T I A L

    The copyright of this code and related documentation together with
    any other associated intellectual property rights are vested in
    NDS Limited and may not be used except in accordance with the terms
    of the licence that you have entered into with NDS Limited.
    Use of this material without an express licence from NDS Limited
    shall be an infringement of copyright and any other intellectual
    property rights that may be incorporated with this material.
*/


#ifndef SSM_API_COMPONENT_RECORD
#define SSM_API_COMPONENT_RECORD


#include "ipc_server.h"
#include "ssm_api.h"

#ifdef __cplusplus
extern "C" {
#endif

/** @cond PUBLIC_API */


/** @addtogroup SSM_API
    @{
*/


/** @defgroup SSM_API_COMPONENT_RECORD SSM API ComponentRecord class

    A component record contains information about a particular component running somewhere on the local
    box or on the network.  This module defines functions for creating, querying and updating component
    records.
*/

/** @addtogroup SSM_API_COMPONENT_RECORD
    @{
*/

/** @brief Handle to a component record object. */
typedef uint32_t SSM_API_ComponentRecord_Hdl;
/** @brief Default value for component record object */
#define SSM_API_ComponentRecord_HANDLE_INVALID (0U)

#define SSM_API_ComponentRecord_MAX_PRIVATE_DATA_LENGTH (1024U) /*!< @brief Maximum private data length */
#define SSM_API_ComponentRecord_MAX_ADDRESS_LENGTH (256U)       /*!< @brief Maximum address length */
#define SSM_API_ComponentRecord_MAX_NAME_LENGTH (256U)          /*!< @brief Maximum name length */



/** @brief Create a component record object.
    @param[out] componentRecordHdl  Handle to the new component record object {HANDLE}
    @param[in] name Null terminated  String representing the component name.  Should be a maximum of #SSM_API_ComponentRecord_MAX_NAME_LENGTH characters long {SIZENULL SIZECONST(SSM_API_ComponentRecord_MAX_NAME_LENGTH)}
    @param[in] ipcAddress Component  Address as returned from a call to IPC_SERVER_Create.
    @retval #SSM_STATUS_OK
    @retval #SSM_STATUS_INPUT_PARAMETER_ERROR
    @retval #SSM_STATUS_MALLOC_ERROR
    @retval #SSM_STATUS_RECORD_NAME_ERROR
    @retval #SSM_STATUS_RECORD_IPC_ADDR_ERROR
    @retval #SSM_STATUS_ERROR
    @pre SSM client initialised.
    @post Component registered with SSM table.

    Create a component record object.  This is typically called by a component on startup to register itself in the SSM table.
    The record will not be added to the SSM's component table until SSM_API_ComponentRecord_Update is called.

    Reasons for failure:

    -# Failure to allocate memory for record structure or local IPC address.
    -# Failure to create new handle for record structure.


    Possible solutions to failures:

    -# Ensure current *.cfg files are present for each component.
    -# Ensure SSM client has been initialised.

    This is a BLOCKING method.

    @sa SSM_API_ComponentRecord_Update for an example component life cycle.
*/
SYSTEM_STATUS SSM_API_ComponentRecord_Create(SSM_API_ComponentRecord_Hdl* componentRecordHdl, const uint8_t* name, const IPC_SERVER_Address* ipcAddress);




/** @brief Get the IPC address for a component.
    @param[in] componentRecordHdl Handle to the component record to access.
    @param[out] ipcAddress Buffer into which will be copied the address of the component.  The buffer should be at least #SSM_API_ComponentRecord_MAX_ADDRESS_LENGTH bytes long.
    @retval #SSM_STATUS_OK
    @retval #SSM_STATUS_INAVLID_HANDLE_ERROR
    @retval #SSM_STATUS_INPUT_PARAMETER_ERROR
    @pre Component record must be created.
    @post

    Get the IPC address for a component.  SSM will return an address suitable for passing in to IPC_CLIENT_Open.

    Reasons for failure:

    -# Failure to lock/unlock handle.
    -# Failure to obtain IPC address.

    Possible solutions to failures:

    -# Ensure a valid handle is provided.

    This is a BLOCKING method.
*/
SYSTEM_STATUS SSM_API_ComponentRecord_GetIpcAddress(SSM_API_ComponentRecord_Hdl componentRecordHdl, uint8_t* ipcAddress);




/** @brief Get the name of a component.
    @param[in] componentRecordHdl Handle to the component record to access.
    @param[out] name Buffer into which will be copied the name of the component.
    @retval #SSM_STATUS_OK
    @retval #SSM_STATUS_INAVLID_HANDLE_ERROR
    @pre Component record must be created.
    @post

    The buffer should be at least SSM_API_ComponentRecord_MAX_NAME_LENGTH characters long.

    Reasons for failure:

    -# Failure to lock/unlock handle.

    Possible solutions to failures:

    -# Ensure a valid handle is provided.

    This is a BLOCKING method.
*/
SYSTEM_STATUS SSM_API_ComponentRecord_GetName(SSM_API_ComponentRecord_Hdl componentRecordHdl, uint8_t* name);




/** @brief Set private data for a component.
    @param[in] componentRecordHdl  Handle to the component record object to modify.
    @param[in] privateDataLength  Size of the private data to store.  Should be less than #SSM_API_ComponentRecord_MAX_PRIVATE_DATA_LENGTH {SIZECONST(SSM_API_ComponentRecord_MAX_PRIVATE_DATA_LENGTH)}
    @param[in] privateData  Pointer to memory buffer containing the private data to copy.
    @retval #SSM_STATUS_OK
    @retval #SSM_STATUS_INAVLID_HANDLE_ERROR
    @retval #SSM_STATUS_INPUT_PARAMETER_ERROR
    @retval #SSM_STATUS_PRIVATE_DATA_TRUCATED_WARNING
    @retval #SSM_STATUS_MALLOC_ERROR
    @pre  Create a component record and populate data buffer for adding to the component record.
    @post Private data for component record will be set.

    Set private data for a component.  Private data allows components to advertise additional state information about themselves.  For example,
    a component that records video to disk might store free disk space and resource information in private data:

    @code
    typedef struct
    {
        int freeSpace;
        int freeRecordingResources;
    } RecorderPrivateData;

    ...

    void UpdateMyPrivateData(RecorderPrivateData* data)
    {
        SSM_API_ComponentRecord_SetPrivateData(myHandle, sizeof(*data), (void*)data);
        SSM_API_ComponentRecord_Update(myHandle);
    }
    @endcode

    Reasons for failure:

    -# Failure to lock/unlock handle.
    -# Private data buffer provided is empty.
    -# Private data length too large.

    Possible solutions to failures:

    -# Ensure a valid handle is provided.
    -# Populate private data buffer.
    -# Ensure data length is NOT greater than MAX PRIVATE DATA LENGTH.

    This is a BLOCKING method.
*/
SYSTEM_STATUS SSM_API_ComponentRecord_SetPrivateData(SSM_API_ComponentRecord_Hdl componentRecordHdl, size_t privateDataLength, const uint8_t* privateData);



/** @brief Get the private data for a component.
    @param[in] componentRecordHdl Handle to the component record to access.
    @param[in] privateDataLength Maximum number of bytes that will be copied to the privateDataBuffer.
    @param[out] privateDataBuffer Buffer into which the private data will be copied.
    @retval #SSM_STATUS_OK
    @retval #SSM_STATUS_INAVLID_HANDLE_ERROR
    @retval #SSM_STATUS_NO_DATA_WARNING
    @pre Ensure private data has been set in the component record.
    @post

    Get the private data for a component.

    @sa SSM_API_ComponentRecord_SetPrivateData

    Reasons for failure:

    -# Failure to lock/unlock handle.
    -# No private data in component record.

    Possible solutions to failures:

    -# Ensure a valid handle is provided.
    -# Populate private data using SSM_API_ComponentRecord_SetPrivateData();

    This is a BLOCKING method.
*/
SYSTEM_STATUS SSM_API_ComponentRecord_GetPrivateData(SSM_API_ComponentRecord_Hdl componentRecordHdl, size_t privateDataLength, uint8_t* privateDataBuffer);




/** @brief Store an updated component record in the SSM's component table.
    @param[in] componentRecordHdl  Handle to the component record to store.
    @retval #SSM_STATUS_OK
    @retval #SSM_STATUS_NO_SERVER_HANDLE_ERROR
    @pre Create the component record
    @post Component record stored within component table.

    Store the updated component record in the SSM's component table.  This is necessary to store any new records or
    changes to existing records.  It also triggers communication to update other SSMs on the network.  It is possible
    to make several changes to a record and then call SSM_API_ComponentRecord_Update once to update the table with all
    preceding changes atomically.  Any changes will not be visible to other components until SSM_API_ComponentRecord_Update
    is called.

    The following example shows the typical life cycle of a component:

    @code
    #include "ssm_api_componentrecord.h"

    static SSM_API_ComponentRecord_Hdl myHandle;
    static uint8_t localAddress[SSM_API_ComponentRecord_MAX_ADDRESS_LENGTH];
    static uint8_t networkAddress[SSM_API_ComponentRecord_MAX_ADDRESS_LENGTH];

    // initialisation of IPC
    ...

    SSM_API_ComponentRecord_Create(&myHandle, "MyComponent", localAddress);
    SSM_API_ComponentRecord_Update(&myHandle);

    // initialisation of the rest of the component
    ...

    SSM_API_ComponentRecord_Update(&myHandle);

    // main loop
    ...

    // Closing down
    ...

    SSM_API_ComponentRecord_Update(&myHandle);

    // Tidying up
    ...

    SSM_API_ComponentRecord_Delete(&myHandle);
    @endcode

    Reasons for failure:

    -# Failure to lock/unlock handle.
    -# Failure to allocate memory for message buffer.
    -# Failure to send update message to the server.

    Possible solutions to failures:

    -# Ensure a valid handle is provided.
    -# Ensure current *.cfg files are included with project.
    -# Ensure SPM client is initialised

    This is a BLOCKING method.

*/
SYSTEM_STATUS SSM_API_ComponentRecord_Update(SSM_API_ComponentRecord_Hdl componentRecordHdl);



/** @brief Delete a component record.
    @param[in] componentRecordHdl  Handle to the component record to delete.
    @retval #SSM_STATUS_OK
    @retval #SSM_STATUS_INAVLID_HANDLE_ERROR
    @pre Ensure search record has been created and SSM component table updated.
    @post Search record will be removed from SSM component table.

    Delete a component record.  This is typically called by a component just before it exits to remove its record from the SSM table.

    The component is deleted from the SSM's component table immediately; there is no need to call SSM_API_ComponentRecord_Update.  The
    component record handle will become invalid after this function is called.

    Reasons for failure:

    -# Failure to lock/unlock handle.
    -# Failure to delete a non-search record.
    -# Failure to remove record from memory.

    Possible solutions to failures:

    -# Ensure a valid handle is provided.
    -# Provide a handle to a search record.
    -# Ensure current *.cfg files are included with project.
    -# Ensure SPM client is initialised

    This is a BLOCKING method.
*/
SYSTEM_STATUS SSM_API_ComponentRecord_Delete(SSM_API_ComponentRecord_Hdl componentRecordHdl);


/** @}
  * End of group SSM_API_COMPONENT_RECORD belonging
  */

/** @}
  * End of group SSM_API belonging
  */

/** @endcond PUBLIC_API */


#ifdef __cplusplus
}
#endif

#endif /* SSM_API_COMPONENT_RECORD */



