/*
 * Copyright (c) NDS Limited 2013
 *
 * P R O P R I E T A R Y & C O N F I D E N T I A L
 *
 * The copyright of this code and related documentation together with
 * any other associated intellectual property rights are vested in NDS
 * Limited and may not be used except in accordance with the terms of
 * the licence that you have entered into with NDS Limited.  Use of
 * this material without an express licence from NDS Limited shall be
 * an infringement of copyright and any other intellectual property
 * rights that may be incorporated with this material.
 */

#ifndef UMS_TFM_H_
#define UMS_TFM_H_

#include <stdbool.h>
#include <stdint.h>

#include "nds/xstd.h"

#include "ums_cds_callbacks.h"

/** @defgroup UMS_CDS_TRANSFORMS CDS Transforms Interface
 *  @ingroup UMS_CDS
 *
 * If a MediaRenderer is not capable of playing back certain media items on a MediaServer
 * due to all kinds of incompatibilities (e.g. resolution, bit-rate, codec), then
 * the CDS Transform interface enables it to instruct the MediaServer to transform
 * these media items such that they are able to be played back, hence improving
 * the interoperability between devices.
 *
 * A Transform task is a set of one or more Transforms that are executed on one or
 * more object resources. Since it might take some time before the entire Transform
 * task has completed, the control point can monitor the progress and intermediate
 * results of the Transform task
 *
 * This interface allows the control point to perform the following actions:
 *
 * - discover all the available transforms.
 * - discover the available transforms for a particular resource.
 * - start a transform task for a resource.
 * - cancel a transform task in progress.
 * - get the transform settings for a transform task in progress.
 * - get the result of a transform task.
 * - get a list of transforms and their current status.
 * - subscribe for events for the current status of the transforms.
 *
 *
 * This UMS interface implements the server side of the interface i.e. it receives
 * XML requests from a control point, parses them and then invokes the appropriate
 * callback to inform the registered UMS client.
 *
 * UMS is unaware of the actual transforms supported or any pre-defined transforms
 * documented in the CDS transforms specification. It is just responsible for
 * parsing the XML requests and passing this information to the UMS client and for
 * formatting the XML response. This means that any business/project logic is
 * localised in the UMS client so if any new transforms are added then UMS does
 * not have to change.
 *
 * @section Usage
 *
 * Before calls are made to any of the APIs, the interface must be initialised via UMS_TFM_Init().
 * This must be after the UMS component has been initialised via UMS_Init() and
 * CDS has been initialised via UMS_CDS_Init(). The transform callbacks should
 * then be registered by calling UMS_TFM_RegisterCallbacks(). Finally the CDS
 * service can be started via UMS_CDS_StartService().
 *
 * @code

 SYSTEM_STATUS status;

 ...

 status = UMS_Init();
 if (!SYSTEM_STATUS_IS_OK(status))
 {
     // Error
 }

 status = UMS_CDS_Init();
 if (!SYSTEM_STATUS_IS_OK(status))
 {
     // Error
 }

 // CDS calls to register containers and properties

 status = UMS_TFM_Init();
 if (!SYSTEM_STATUS_IS_OK(status))
 {
     // Error
 }

 status = UMS_TFM_RegisterCallbacks(&transform_cbs);
 if (!SYSTEM_STATUS_IS_OK(status))
 {
     // Error
 }

 status = UMS_CDS_StartService();
 if (!SYSTEM_STATUS_IS_OK(status))
 {
     // Error
 }

 ...
 @endcode
 *
 * Similary when shutting down:
 *
 *@code
 SYSTEM_STATUS status;

 ...
 status = UMS_CDS_StopService();
 if (!SYSTEM_STATUS_IS_OK(status))
 {
     // Error
 }

 status = UMS_TFM_Term();
 if (!SYSTEM_STATUS_IS_OK(status))
 {
     // Error
 }

 status = UMS_CDS_Term();
 if (!SYSTEM_STATUS_IS_OK(status))
 {
     // Error
 }

 status = UMS_Term();
 if (!SYSTEM_STATUS_IS_OK(status))
 {
     // Error
 }
 ...
 @endcode

 * For each Transform action there is a corresponding callback and a response
 * function defined i.e. there is an asynchronous interface defined for each action.
 * When UMS receives a Transform action it will parse the action parameters and will
 * pass these to the UMS client via the appropriate callback along with a UMS
 * request handle. It is expected that the callback will typically post the
 * parameters to an internal thread for processing so as not to block UMS. When
 * the UMS client has performed the action it will call the response function to
 * supply the response details along with the original UMS request handle.
 *
 * @note The UMS client must always call the response function even if, for example,
 * the parameters supplied by UMS are invalid as UMS will need the request handle
 * in order to free dynamically allocated resources associated with the request.
 *
 * The response data supplied by the UMS client may contain dynamically allocated
 * data, so several of the response functions have a UMS_TFM_FreeResp() or
 * UMS_TFM_FreeRespArray() argument. UMS will call this function when it has
 * finished using the data to generate the response. If dynamically allocated
 * data is not used then this can be set to NULL.
 */

#ifdef __cplusplus
extern "C" {
#endif

/** @addtogroup UMS_CDS_TRANSFORMS
 * @{
 */

/** @brief Macro for constructing return status for TFM interface. */
#define UMS_TFM_STATUS(status, severity)                     \
    SYSTEM_MAKE_COMPONENT_STATUS(UMS_COMP_ID, UMS_MAKE_IF_ID(UMS_TFM_IF_ID), \
                                 (severity), (status))

/** @brief Generic success */
#define UMS_TFM_STATUS_OK UMS_TFM_STATUS(0u, SEVERITY_NONE)

/** @brief Generic failure, unknown reason. */
#define UMS_TFM_STATUS_FAILED UMS_TFM_STATUS(1u, SEVERITY_SEVERE)

/** @brief Invalid input parameter passed into API (null pointer, array index
 * out of range, size too large)
 */
#define UMS_TFM_STATUS_INVALID_PARAMETER UMS_TFM_STATUS(2u, SEVERITY_SEVERE)

/** @brief Defines the current state of a Transform task */
enum UMS_TFM_TransformTaskState
{
    UMS_TFM_ST_UNDEF,
    UMS_TFM_ST_NOT_STARTED,
    UMS_TFM_ST_IN_PROGRESS,
    UMS_TFM_ST_STOPPED,
    UMS_TFM_ST_PAUSED,
    UMS_TFM_ST_ERROR,
    UMS_TFM_ST_COMPLETED,
    UMS_TFM_ST_LASTVALUE
};

/** @brief Describes the reason why a particular Transform has incurred an error */
enum UMS_TFM_ErrorReason
{
    UMS_TFM_ERR_UNDEF,
    UMS_TFM_ERR_NOT_FOUND,
    UMS_TFM_ERR_NOT_SUPPORTED,
    UMS_TFM_ERR_MODIFIED,
    UMS_TFM_ERR_ROLLBACK_NOT_POSSIBLE,
    UMS_TFM_ERR_UNKNOWN,
    UMS_TFM_ERR_LASTVALUE
};

/** @brief Structure used to identify a resource.
 *
 * \c object identifies the CDS object with the resource identified by \c res_id to be
 * transformed etc. \c cont_priv is the private data supplied in the call to
 * UMS_CDS_RegisterContainer() and associated with \c object.
 *
 * @note For Transform actions such as GetAllowedTransforms and StartTransformTask,
 * UMS will invoke the UMS_CDS_GetLocatedObject() callback in order to get the
 * corresponding object for a CDS object. It will maintain ownership of the
 * object even when passing the object to the client via UMS_TFM_GetAllAvailTransfm()
 * or UMS_TFM_StartTransfmTask() i.e. it is responsible for calling UMS_CDS_FreeObject().
 * Therefore the UMS client must clone the object if it still needs to reference
 * it after the callback has terminated.
 */
struct UMS_TFM_ResourceDesc
{
    UMS_CDS_OBJECT_HANDLE object;
    void *cont_priv;
    const UMS_String res_id;
};

/** @brief Defines a range and resolution for a set of numeric values that are
 *  allowed for a particular Transform parameter.
 *
 *  \c param_name is the name of the Transform parameter.
 *  \c required is true if this is a required parameter for StartTransformTask. Otherwise, this parameter
 *     may be omitted, and the value used for this parameter will be \c default_value.
 *  \c unit indicates the unit of measure in which the Transform parameter values are expressed.
 *  \c scale indicates the scale of this Transform parameter e.g. linear or logarithmic.
 *  \c minimum indicates the inclusive lower bound.
 *  \c maximum indicates the inclusive upper bound.
 *  \c step indicates the numeric difference between adjacent valid values.
 *  \c default_value indicates the default value that will be used by the Transform
 *  if the control point does not specify this parameter in the invocation of the
 *  StartTransformTask() action.
 */
struct UMS_TFM_ValueRangeParam
{
    UMS_String param_name;
    bool       required;
    UMS_String unit;
    UMS_String scale;
    UMS_String minimum;
    UMS_String maximum;
    UMS_String step;
    UMS_String default_value;
};

/** @brief Enumerates a set of values that are allowed for a particular Transform
 *  parameter.
 *
 *  \c param_name is the name of the Transform parameter.
 *  \c required is true if this is a required parameter for StartTransformTask.
 *  \c unit indicates the unit of measure in which the Transform parameter values are expressed.
 *  \c scale indicates the scale of this Transform parameter  e.g. linear or logarithmic.
 *  \c allowed_value_array is an array of values that are allowed for this parameter.
 *  \c num_allowed_values is the number of elements in \c allowed_value_array.
 *  \c default_value indicates the default value that will be used by the Transform
 *  if the control point does not specify this parameter in the invocation of the
 *  StartTransformTask() action.
 */
struct UMS_TFM_ValueListParam
{
    UMS_String param_name;
    bool       required;
    UMS_String unit;
    UMS_String scale;
    UMS_String *allowed_value_array;
    uint32_t num_allowed_values;
    UMS_String default_value;
};

/** @brief Structure describing a Transform.
 *
 *  A Transform has a \c name which is used in a StartTransformTask action along
 *  with a \c friendly name. The Transform has an associated set of parameters
 *  which are described via \c range_param_array and \c list_param_array.
 */
struct UMS_TFM_Transfm
{
    UMS_String name;
    UMS_String friendly_name;
    struct UMS_TFM_ValueRangeParam *range_param_array;
    uint32_t num_range_params;
    struct UMS_TFM_ValueListParam *list_param_array;
    uint32_t num_list_params;
};

/** @brief Structure describing Transform Task result filter.
 *
 *  Used to filter the information returned by the GetTransformTaskResult action.
 *  GetTransformTaskResult will restrict the returned result to only the transforms
 *  that are in one of the defined states.
 *  Multiple states below can be set to true and at least one must be set to true.
 */
struct UMS_TFM_TransfmTaskResultFilter
{
    bool active;    /*!< @brief The transform task is ongoing */
    bool completed; /*!< @brief The transform task has completed */
    bool pending;   /*!< @brief The transform task has yet to start */
    bool error;     /*!< @brief The transform task has incurred an error */
};

/** @brief Structure containing a list of allowed transforms for a CDS object. */
struct UMS_TFM_TransformList
{
    struct UMS_TFM_Transfm *transform_list; /*!< @brief Array of transforms */
    uint32_t num_transform_list_entries;     /*!< @brief Number of transforms */
};

/** @brief Describes the name and the value of a Transform's parameter. */
struct UMS_TFM_Parameter
{
    const UMS_String name;
    const UMS_String value;
};

/** @brief Defines a transform and its set of parameter values. */
struct UMS_TFM_Setting
{
    const UMS_String transform_name;
    const struct UMS_TFM_Parameter *param_array;
    uint32_t num_params;
};


/** @brief Used when providing a Transform result. Defines the original CDS object
 *  and resource that was transformed (\c object_id, \c res_id) along with the
 *  Transform state. \c state must be set to only one of the following
 *  - #UMS_TFM_ST_IN_PROGRESS
 *  - #UMS_TFM_ST_COMPLETED
 *  - #UMS_TFM_ST_NOT_STARTED
 *  - #UMS_TFM_ST_PAUSED
 *  - #UMS_TFM_ST_ERROR
 *
 * If \c state is set to #UMS_TFM_ST_ERROR then \c error_reason must be defined
 * else it must be set to #UMS_TFM_ERR_UNDEF.
 * The resultant transformed resource is defined by \c result_object_id and
 * \c result_res_id along with its length, \c result_length with its progress percentage
 * \c result_percentage.
 *
 * @note The UMS client can create the CDS object ids \c object_id and \c result_object_id
 * by calling UMS_CDS_CreateCdsObjId(). The UMS client must then free this via
 * UMS_CDS_FreeCdsObjId() when UMS calls the appropriate UMS_TFM_FreeResp() callback.
 */
struct UMS_TFM_TransfmObject
{
    UMS_String object_id;
    UMS_String res_id;
    enum UMS_TFM_TransformTaskState state;
    enum UMS_TFM_ErrorReason error_reason;
    UMS_String result_object_id;
    UMS_String result_res_id;
    xuint64_t result_length;
    uint32_t result_percentage;
};

/** @brief Describes the result of a Transform task identified by \c transform_task_id.
 *  It includes the current state of the transform task, \c transform_task_state,
 *  a percentage value representing the amount of completed work, \c transform_task_percentage,
 *  a message about progress of Transform task, \c transform_task_progress_message
 *  and an array of objects (\c object_array) that were submitted in the invocation
 *  of the SetTransforms action. */
struct UMS_TFM_TransformTaskResult
{
    UMS_String transform_task_id;
    enum UMS_TFM_TransformTaskState transform_task_state;
    uint32_t transform_task_percentage;
    UMS_String transform_task_progress_message;
    struct UMS_TFM_TransfmObject *object_array;
    uint32_t num_objects;
};

/** @brief Describes the current \c state of a Transform task identified by \c transform_task_id
 *  with a message about progress of Transform task, \c transform_task_progress_message
 *  producing the result CDS objects identified by \c  result_object_ids of size \c num_result_obj_ids.
 */
struct UMS_TFM_TransformStatus
{
    UMS_String transform_task_id;
    enum UMS_TFM_TransformTaskState state;
    UMS_String transform_task_progress_message;
    UMS_String *result_object_ids;
    uint32_t num_result_obj_ids;
};

/** @brief Frees the response identified by \p response_data.
 *  @param[in] response_data - response data to be freed.
 *
 *  The response data that the UMS client provides may have been stored in
 *  dynamically allocated memory etc. Therefore for many of the response
 *  APIs the client will supply a free callback that UMS can call when it has
 *  finished processing the response data.
 */
typedef void (*UMS_TFM_FreeResp)(void *response_data);

/** @brief Frees the array of response data identified by \p response_data_array.
 *  @param[in] response_data_array - response data array to be freed.
 *  @param[in] num_elements - number of elements in \p response_data_array.
 *
 *  The response data that the UMS client provides may have been stored in
 *  dynamically allocated memory etc. Therefore for many of the response
 *  APIs the client will supply a free callback that UMS can call when it has
 *  finished processing the response data.
 */
typedef void (*UMS_TFM_FreeRespArray)(void *response_data_array,
                                      uint32_t num_elements);

/** @brief Callback for CDS:GetAllowedTransforms action.
 *  @param[in] resource - resource to query for list of supported transforms.
 *  @param[in] request_handle - UMS action request handle to be used when calling
 *             UMS_TFM_GetAllowedTranformsResp().
 *  @retval #UMS_TFM_STATUS_OK
 *  @retval #UMS_TFM_STATUS_FAILED
 *
 *  This returns a list of Transforms that the ContentDirectory service supports for the content
 *  identified by \p resource.
 */
typedef SYSTEM_STATUS (*UMS_TFM_GetAllowedTransfms)(const struct UMS_TFM_ResourceDesc *resource,
                                                    void *request_handle);

/** @brief Callback for CDS:GetAllAvailableTransforms action.
 *  @param[in] request_handle - UMS action request handle to be used when calling
 *             UMS_TFM_GetAllAvailTransfmsResp().
 *  @retval #UMS_TFM_STATUS_OK
 *  @retval #UMS_TFM_STATUS_FAILED
 *
 *  This returns a list of all the Transforms that the ContentDirectory service supports.
 */

typedef SYSTEM_STATUS (*UMS_TFM_GetAllAvailTransfms)(void *request_handle);

/** @brief Callback for CDS:StartTransformTask action.
 *  @param[in] resource_array - array of resources to be transformed.
 *  @param[in] num_resources - number of resources in \p resource_array.
 *  @param[in] settings - settings for the transform.
 *  @param[in] overwrite - true if transform will overwrite the existing resource.
 *  @param[in] rollback - true to verify that rollback using the RollbackTransformTask()
 *                        action is possible for the specified transform.
 *  @param[in] request_handle - UMS action request handle to be used when calling
 *             UMS_TFM_GetAllowedTransfmsResp().
 *  @retval #UMS_TFM_STATUS_OK
 *  @retval #UMS_TFM_STATUS_FAILED
 */
typedef SYSTEM_STATUS (*UMS_TFM_StartTransfmTask)(const struct UMS_TFM_ResourceDesc *resource_array,
                                                  uint32_t num_resources,
                                                  const struct UMS_TFM_Setting *settings,
                                                  bool overwrite,
                                                  bool rollback,
                                                  void *request_handle);

/** @brief Callback for CDS:CancelTransformTask action.
 *  @param[in] transform_task_id - identifies the transform task to cancel.
 *  @param[in] request_handle - UMS action request handle to be used when calling
 *             UMS_TFM_CancelTransfmTaskResp().
 *  @retval #UMS_TFM_STATUS_OK
 *  @retval #UMS_TFM_STATUS_FAILED
 */
typedef SYSTEM_STATUS (*UMS_TFM_CancelTransfmTask)(const UMS_String transform_task_id,
                                                   void *request_handle);

/** @brief Callback for CDS:GetTransformTaskResult action.
 *  @param[in] transform_task_id - identifies the transform task to query.
 *  @param[in] result_filter - used to restrict the returned result to only the
 *             objects that are in one of the states as specified by the value
               of this argument.
 *  @param[in] request_handle - UMS action request handle to be used when calling
 *             UMS_TFM_GetTransfmTaskResultResp().
 *  @retval #UMS_TFM_STATUS_OK
 *  @retval #UMS_TFM_STATUS_FAILED
 */
typedef SYSTEM_STATUS (*UMS_TFM_GetTransfmTaskResult)(const UMS_String transform_task_id,
                                                      const struct UMS_TFM_TransfmTaskResultFilter *result_filter,
                                                      void *request_handle);

/** @brief Callback for CDS:GetTransforms action.
 *  @param[in] transform_task_id - identifies the transform task to query.
 *  @param[in] request_handle - UMS action request handle to be used when calling
 *             UMS_TFM_GetTransfmsResp().
 *  @retval #UMS_TFM_STATUS_OK
 *  @retval #UMS_TFM_STATUS_FAILED
 *
 *  This action returns the current parameter settings of the Transform
 *  associated with the \p transform_id argument
 */
typedef SYSTEM_STATUS (*UMS_TFM_GetTransfms)(const UMS_String transform_task_id,
                                             void *request_handle);

/** @brief Callback for CDS:GetCurrentTransformStatusList action.
 *  @param[in] request_handle - UMS action request handle to be used when calling
 *             UMS_TFM_GetCurTransfmStListResp().
 *  @retval #UMS_TFM_STATUS_OK
 *  @retval #UMS_TFM_STATUS_FAILED
 *
 *  This action returns a list of TransformIDs with their current status.
 */
typedef SYSTEM_STATUS (*UMS_TFM_GetCurTransfmStList)(void *request_handle);

/** @brief Gets the current TransformStatus to be evented.
 *  @param[in] request_handle - Request handle to identify the notification which was
 *                              passed in UMS_TFM_TransfmStatusUpdate()
 *  @param[out] transfm_status_array - array of transform statuses to be evented.
 *  @param[out] num_status_entries - number of elements in \p transfm_status_array.
 *  @retval #UMS_TFM_STATUS_OK
 *  @retval #UMS_TFM_STATUS_FAILED
 *
 *  If there is a change in TransformStatus then the UMS client calls
 *  UMS_TFM_TransfmStatusUpdate(). UMS sets a moderation period timer and when
 *  this expires it invokes this callback to get the current status to event.
 *  UMS_TFM_FreeTransfmStatus() is then called to free the supplied current status.
 */
typedef SYSTEM_STATUS (*UMS_TFM_GetTransfmStatus)(void *request_handle,
                                                  struct UMS_TFM_TransformStatus **transfm_status_array,
                                                  uint32_t *num_status_entries);

/** @brief Frees the TransformStatus retrieved using UMS_TFM_GetTransfmStatus()
 *  @param[in] request_handle - Request handle passed in UMS_TFM_TransfmStatusUpdate()
 *  @param[in] transfm_status_array - array of evented transform statuses.
 *  @param[in] num_status_entries - number of elements in \p transfm_status_array.
 *  @retval #UMS_TFM_STATUS_OK
 *  @retval #UMS_TFM_STATUS_FAILED
 *
 *  After UMS has evented the TransformStatus it invokes this callback to free
 *  the supplied status. This can be set to NULL if the UMS client is not
 *  dynamically allocating memory for \p transfm_status_array.
 *  The request_handle itself may be dynamically allocated by client in that case this
 *  callback can be used to free it
 */
typedef SYSTEM_STATUS (*UMS_TFM_FreeTransfmStatus)(void *request_handle,
                                                   struct UMS_TFM_TransformStatus *transfm_status_array,
                                                   uint32_t num_status_entries);

/** @brief Gets the position of the Transform Task in the queue as a result of a CDS:X_NDS_GetTransformTaskQueuePosition action.
 *  @param[in] transform_task_id - Transform Task of id of the transform
 *  @param[in] request_handle - UMS action request handle to be used when calling
 *             UMS_TFM_GetTransfmTaskQueuePositionResp().
 *  @retval #UMS_TFM_STATUS_OK
 *  @retval #UMS_TFM_STATUS_FAILED
 *
 *  This action returns the current position of the transform task in the queue and the
 *  total no. of tasks in the transform queue
 */
typedef SYSTEM_STATUS (*UMS_TFM_GetTransfmTaskQueuePosition)(const UMS_String transform_task_id,
                                                             void *request_handle);

/** @brief Sets the position of the Transform Task in the queue as a result of a CDS:X_NDS_SetTransformTaskQueuePosition action.
 *  @param[in] transform_task_id - Transform Task of id of the transform
 *  @param[in] queue_position - Position to be set for \p transform_task_id
 *  @param[in] request_handle - UMS action request handle to be used when calling
 *             UMS_TFM_SetTransfmTaskQueuePositionResp().
 *  @retval #UMS_TFM_STATUS_OK
 *  @retval #UMS_TFM_STATUS_FAILED
 *
 *  This action sets the current position of the transform task in the queue.
 *  The range of the position values are (1 - queue_size) with 1 being the head of queue
 */
typedef SYSTEM_STATUS (*UMS_TFM_SetTransfmTaskQueuePosition)(const UMS_String transform_task_id,
                                                             uint32_t queue_position,
                                                             void *request_handle);

/** @brief Transform action callbacks */
struct UMS_TFM_Callbacks
{
    UMS_TFM_GetAllAvailTransfms  get_all_avail_transfm;
    UMS_TFM_GetAllowedTransfms   get_allowed_transfms;
    UMS_TFM_StartTransfmTask     start_transfm_task;
    UMS_TFM_CancelTransfmTask    cancel_transfm_task;
    UMS_TFM_GetTransfms          get_transfms;
    UMS_TFM_GetTransfmTaskResult get_transfm_task_result;
    UMS_TFM_GetCurTransfmStList  get_cur_transfm_st_list;
    UMS_TFM_GetTransfmStatus     get_transfm_status;
    UMS_TFM_FreeTransfmStatus    free_transfm_status;
    UMS_TFM_GetTransfmTaskQueuePosition get_transfm_task_position;
    UMS_TFM_SetTransfmTaskQueuePosition set_transfm_task_position;
};

/** @brief Initialises the CDS Transform interface.
 *  @retval #UMS_TFM_STATUS_OK
 *  @retval #UMS_TFM_STATUS_FAILED
 *  @pre UMS_Init() and UMS_CDS_Init() must have been called. This must be called
 *  before UMS_CDS_StartService().
 */
SYSTEM_STATUS UMS_TFM_Init(void);

/** @brief Terminates the CDS Transform interface.
 *  @retval #UMS_TFM_STATUS_OK
 *  @retval #UMS_TFM_STATUS_FAILED
 *  @pre CDS Service has been stopped by calling UMS_CDS_StopService().
 */
SYSTEM_STATUS UMS_TFM_Term(void);

/** @brief Registers callbacks with UMS for handling Transform actions.
 *  @param[in] cbs - callbacks for Transform actions.
 *  @retval #UMS_TFM_STATUS_OK
 *  @retval #UMS_TFM_STATUS_INVALID_PARAMETER
 *  @retval #UMS_TFM_STATUS_FAILED
 */
SYSTEM_STATUS UMS_TFM_RegisterCallbacks(const struct UMS_TFM_Callbacks *cbs);

/** @brief Informs UMS of the result of a GetAllowedTransforms action.
 *  @param[in] request_handle - supplied in call to UMS_TFM_GetAllowedTransfms() callback.
 *  @param[in] transform_list - list of allowed transforms.
 *  @param[in] free_cb - callback to free resources for \p transform_list.
 *  @param[in] upnp_error_code - upnp error code for GetAllowedTransforms response.
 *  @retval #UMS_TFM_STATUS_OK
 *  @retval #UMS_TFM_STATUS_INVALID_PARAMETER
 *  @retval #UMS_TFM_STATUS_FAILED
 *
 *
 *  This function is part of an asynchronous interface. Following a
 *  UMS_TFM_GetAllowedTransfms() callback this function should be called to
 *  post the response.
 *
 *  When UMS has finished using \p transform_list it will call \p free_cb
 *  passing in \p transform_list. This will allow the UMS client to free any
 *  dynamic memory associated with the list. If dynamic memory allocation is not
 *  being used then this can be set to NULL.
 */
SYSTEM_STATUS UMS_TFM_GetAllowedTransfmsResp(void *request_handle,
                                             struct UMS_TFM_TransformList *transform_list,
                                             UMS_TFM_FreeResp free_cb,
                                             uint32_t upnp_error_code);

/** @brief Informs UMS of the result of a StartTransformTask action.
 *  @param[in] request_handle - supplied in call to UMS_TFM_StartTransfmTask() callback.
 *  @param[in] transform_task_id - identifies transform task just started.
 *  @param[in] upnp_error_code - upnp error code for StartTransformTask response.
 *  @retval #UMS_TFM_STATUS_OK
 *  @retval #UMS_TFM_STATUS_INVALID_PARAMETER
 *  @retval #UMS_TFM_STATUS_FAILED
 *
 *
 *  This function is part of an asynchronous interface. Following a
 *  UMS_TFM_StartTransfmTask() callback this function should be called to
 *  post the response.
 */
SYSTEM_STATUS UMS_TFM_StartTransfmTaskResp(void *request_handle,
                                           const UMS_String transform_task_id,
                                           uint32_t upnp_error_code);

/** @brief Informs UMS of the result of a CancelTransformTask action.
 *  @param[in] request_handle - supplied in call to UMS_TFM_CancelTransfmTask() callback.
 *  @param[in] upnp_error_code - upnp error code for CancelTransformTask response.
 *  @retval #UMS_TFM_STATUS_OK
 *  @retval #UMS_TFM_STATUS_INVALID_PARAMETER
 *  @retval #UMS_TFM_STATUS_FAILED
 *
 *
 *  This function is part of an asynchronous interface. Following a
 *  UMS_TFM_CancelTransfmTask() callback this function should be called to
 *  post the response.
 */
SYSTEM_STATUS UMS_TFM_CancelTransfmTaskResp(void *request_handle,
                                            uint32_t upnp_error_code);

/** @brief Informs UMS of the result of a GetAllAvailableTransforms action.
 *  @param[in] request_handle - supplied in call to UMS_TFM_GetAllAvailTransfms() callback.
 *  @param[in] transform_list - list of allowed transforms.
 *  @param[in] free_cb - callback to free resources for \p transform_list.
 *  @param[in] upnp_error_code - upnp error code for GetAllAvailableTransforms response.
 *  @retval #UMS_TFM_STATUS_OK
 *  @retval #UMS_TFM_STATUS_INVALID_PARAMETER
 *  @retval #UMS_TFM_STATUS_FAILED
 *
 *
 *  This function is part of an asynchronous interface. Following a
 *  UMS_TFM_GetAllAvailTransfms() callback this function should be called to
 *  post the response.
 *
 *  When UMS has finished using \p transform_list it will call \p free_cb
 *  passing in \p transform_list. This will allow the UMS client to free any
 *  dynamic memory associated with the list. If dynamic memory allocation is not
 *  being used then this can be set to NULL.
 */
SYSTEM_STATUS UMS_TFM_GetAllAvailTransfmsResp(void *request_handle,
                                              struct UMS_TFM_TransformList *transform_list,
                                              UMS_TFM_FreeResp free_cb,
                                              uint32_t upnp_error_code);

/** @brief Informs UMS of the result of a CDS:GetTransformTaskResult action.
 *  @param[in] request_handle - supplied in call to UMS_TFM_GetTransfmTaskResult() callback.
 *  @param[in] transform_task_result - status of each object that was submitted to be
 *             transformed using the StartTransformTask action, and where the result can be located.
 *  @param[in] free_cb - callback to free resources for \p transform_result.
 *  @param[in] upnp_error_code - upnp error code for GetAllowedTransforms response.
 *  @retval #UMS_TFM_STATUS_OK
 *  @retval #UMS_TFM_STATUS_INVALID_PARAMETER
 *  @retval #UMS_TFM_STATUS_FAILED
 *
 *
 *  This function is part of an asynchronous interface. Following a
 *  UMS_TFM_GetTransfmTaskResult() callback this function should be called to
 *  post the response.
 *
 *  When UMS has finished using \p transform_result it will call \p free_cb
 *  passing in \p transform_result. This will allow the UMS client to free any
 *  dynamic memory associated with it. If dynamic memory allocation is not
 *  being used then this can be set to NULL.
 */
SYSTEM_STATUS UMS_TFM_GetTransfmTaskResultResp(void *request_handle,
                                               struct UMS_TFM_TransformTaskResult *transform_task_result,
                                               UMS_TFM_FreeResp free_cb,
                                               uint32_t upnp_error_code);

/** @brief Informs UMS of the result of a CDS:GetTransform action.
 *  @param[in] request_handle - supplied in call to UMS_TFM_GetTransfms() callback.
 *  @param[in] settings - settings for the transform.
 *  @param[in] free_cb - callback to free resources for \p settings.
 *  @param[in] upnp_error_code - upnp error code for GetTransforms response.
 *  @retval #UMS_TFM_STATUS_OK
 *  @retval #UMS_TFM_STATUS_INVALID_PARAMETER
 *  @retval #UMS_TFM_STATUS_FAILED
 *
 *
 *  This function is part of an asynchronous interface. Following a
 *  UMS_TFM_GetTransfms() callback this function should be called to
 *  post the response.
 *
 *  When UMS has finished using \p settings it will call \p free_cb
 *  passing in \p settings. This will allow the UMS
 *  client to free any dynamic memory associated with it. If dynamic memory
 *  allocation is not being used then this can be set to NULL.
 */
SYSTEM_STATUS UMS_TFM_GetTransfmsResp(void *request_handle,
                                      struct UMS_TFM_Setting *settings,
                                      UMS_TFM_FreeResp free_cb,
                                      uint32_t upnp_error_code);



/** @brief Informs UMS of the result of a CDS:GetCurrentTransformStatusList action.
 *  @param[in] request_handle - supplied in call to UMS_TFM_GetCurTransfmStList() callback.
 *  @param[in] status_array - array of all submitted transforms and their status.
 *  @param[in] num_statuses - number of entries in \p status_array.
 *  @param[in] free_cb - callback to free resources for \p status_array.
 *  @param[in] upnp_error_code - upnp error code for GetCurrentTransformStatusList response.
 *  @retval #UMS_TFM_STATUS_OK
 *  @retval #UMS_TFM_STATUS_INVALID_PARAMETER
 *  @retval #UMS_TFM_STATUS_FAILED
 *
 *
 *  This function is part of an asynchronous interface. Following a
 *  UMS_TFM_GetCurTransfmStList() callback this function should be called to
 *  post the response.
 *
 *  When UMS has finished using \p status_array it will call \p free_cb
 *  passing in \p status_array and \p num_statuses. This will allow the UMS client
 *  to free any dynamic memory associated with it. If dynamic memory allocation
 *  is not being used then this can be set to NULL.
 */
SYSTEM_STATUS UMS_TFM_GetCurTransfmStListResp(void *request_handle,
                                              struct UMS_TFM_TransformStatus *status_array,
                                              uint32_t num_statuses,
                                              UMS_TFM_FreeRespArray free_cb,
                                              uint32_t upnp_error_code);

/** @brief Informs UMS of the result of a CDS:X_NDS_GetTransformTaskQueuePosition .
 *  @param[in] request_handle - supplied in call to UMS_TFM_GetTransfmTaskQueuePosition() callback.
 *  @param[in] queue_position - current position of the transform task in the queue
 *  @param[in] queue_size - size of the queue
 *  @param[in] upnp_error_code - upnp error code for X_NDS_GetTransformTaskQueuePosition response.
 *  @retval #UMS_TFM_STATUS_OK
 *  @retval #UMS_TFM_STATUS_INVALID_PARAMETER
 *  @retval #UMS_TFM_STATUS_FAILED
 *
 *
 *  This function is part of an asynchronous interface. Following a
 *  UMS_TFM_GetTransfmTaskQueuePosition() callback this function should be called to
 *  post the response.
 *  The range of the position values are (1 - queue_size) with 1 being the head of queue
 */

SYSTEM_STATUS UMS_TFM_GetTransfmTaskQueuePositionResp(void *request_handle,
                                                      uint32_t queue_position,
                                                      uint32_t queue_size,
                                                      uint32_t upnp_error_code);

/** @brief Informs UMS of the result of a CDS:X_NDS_SetTransformTaskQueuePosition .
 *  @param[in] request_handle - supplied in call to UMS_TFM_SetTransfmTaskQueuePosition() callback.
 *  @param[in] upnp_error_code - upnp error code for X_NDS_SetTransformTaskQueuePosition response.
 *  @retval #UMS_TFM_STATUS_OK
 *  @retval #UMS_TFM_STATUS_INVALID_PARAMETER
 *  @retval #UMS_TFM_STATUS_FAILED
 *
 *
 *  This function is part of an asynchronous interface. Following a
 *  UMS_TFM_SetTransfmTaskQueuePosition() callback this function should be called to
 *  post the response.
 *
 */
SYSTEM_STATUS UMS_TFM_SetTransfmTaskQueuePositionResp(void *request_handle,
                                                      uint32_t upnp_error_code);

/** @brief Informs UMS of a TransformStatus update and triggers UMS to event it
 *  after the moderation period has expired.
 *  @param[in] request_handle - Request handle to identify the notification which shall be passed in
 *             the callbacks UMS_TFM_GetTransfmStatus() and UMS_TFM_FreeTransfmStatus()
 *  @retval #UMS_TFM_STATUS_OK
 *  @retval #UMS_TFM_STATUS_INVALID_PARAMETER
 *  @retval #UMS_TFM_STATUS_FAILED
 *
 *
 *  UMS will call UMS_TFM_GetTransfmStatus() to get the current status
 *  and then UMS_TFM_FreeTransfmStatus() to free the supplied status. The update
 *  is evented after updated interval expires
 */
SYSTEM_STATUS UMS_TFM_TransfmStatusUpdate(void *request_handle);

/** @} */

#ifdef __cplusplus
};
#endif

#endif /* UMS_TFM_H_ */

