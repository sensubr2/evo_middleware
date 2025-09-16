#ifndef _PPM_REQUEST_H_
#define _PPM_REQUEST_H_

/* @brief - reset all ppm requests */
void PPM_ResetRequests(void);

/* @brief - create a ppm request */
PPM_INT_STATUS PPM_CreateRequest(
                        PPM_API_CLIENT_HANDLE           client_handle,
                        PPM_API_REQUEST_OPERATION_TYPE  request_operation_type,
                        PPM_API_REQUEST_HANDLE          *request_handle);

/* @brief - set request parameters for giver request handle */
PPM_INT_STATUS PPM_SetParameters(PPM_API_REQUEST_HANDLE request_handle,
                                 uint32_t            no_of_params,
                                 PPM_API_PARAMETER  *params);

/* @brief - post task to PPM to execute request for given handle*/
PPM_INT_STATUS PPM_ExecuteRequest(
                            PPM_API_REQUEST_HANDLE              request_handle,
                            PPM_API_USER_TAG                   *user_tag,
                            PPM_API_EXECUTION_RESPONSE_LISTENER exe_listener);

/* @brief - execute request for given handle (callback from PPM task) */
void PPM_ExecuteRequestHandler(void*       payload, 
                               uint32_t    payload_length);

#endif
