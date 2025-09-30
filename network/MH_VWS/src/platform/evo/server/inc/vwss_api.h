/*
  Copyright (c) Cisco Systems, Inc. 2013-

  P R O P R I E T A R Y & C O N F I D E N T I A L

  The copyright of this code and related documentation together with
  any other associated intellectual property rights are vested in
  Cisco and may not be used except in accordance with the terms
  of the licence that you have entered into with Cisco.
  Use of this material without an express licence from Cisco
  shall be an infringement of copyright and any other intellectual
  property rights that may be incorporated with this material.

 Scope: Definition of Videoscape Web Service Server API
 ======

 History
 ========

 +----------+-------------+------------------------------------------------------+
 |  Author  |   Date      |  Comments                                            |
 +----------+-------------+------------------------------------------------------+
 | Y. CHEN  |  14/02/2013 |                                                      |
 +----------+-------------+------------------------------------------------------+


 PUBLIC FUNCTIONS :
 =================
  VWSS_API_Init()              : Initialize VWS Server API
  VWSS_API_Terminate()         : Terminate VWS Server API
  VWSS_API_processRestfulRequestAsync(): Process restful request asynchronously


*/

#ifndef _VWSS_API_H_
#define _VWSS_API_H_

#include "system_common.h"
#include "stdbool.h"

#ifdef __cplusplus
extern "C" {
#endif

#define VWSS_REF_GRID_COMMAND_PREFIX                 "/agg/grid"
#define VWSS_REF_GRID_COMMAND_PREFIX_LEN             (9)

/**
@if STANDALONE_ICD
@mainpage VWSS_API ICD Main Page
@par Darwin Platform Components
- @ref VWSS_API
@endif
*/

/** @defgroup VWSS_API VWSS_API: Videoscape Web Service Server API Common functions
 *
 *  The Videoscape Web Service server provides VWS client with services necessary to access
 *  SIM or other middleware components through RESTful API.
 *
 *  Application Platform Interface to VWS Server
 *  <ul>
 *    <li> TODO
 *    <li> ...
 *
 *  </ul>
 *
@par Example Code :

@par Example code to initialize VWSS API
@code

static void VWSS_API_Test_Init(void);

static void VWSS_API_Test_Init(void)
{
   //--------------------------- //
   //__VAR__//

   SYSTEM_STATUS status = VWS_STATUS_ERROR;

   // Initialize VWSS
   status = VWSS_API_Init();

   if (!SYSTEM_STATUS_IS_OK(status))
   {
      // Error
      printf("Error in VWSS_API_Init() : %d\n", status );
   }
   else
   {
      // Initialization is OK :
      printf("VWSS_API_Init() is OK\n");
   }
}


@endcode


@par Example code to terminate VWSS API
@code

static void VWSS_API_Test_Terminate(void)
{
   //--------------------------- //
   //__VAR__//

   SYSTEM_STATUS status = VWS_STATUS_ERROR;

   //--------------------------- //
   //__CODE__//

   // Initialize VWS
   status = VWSS_API_Terminate();

   if (!SYSTEM_STATUS_IS_OK(status))
   {
      // Error
      printf("Error in VWSS_API_Terminate() : %d\n", status );
   }
   else
   {
      // VWSS termination is OK :
      printf("VWSS_API_Terminate() is OK\n");
   }
}

@endcode

@par Example code to terminate VWSS API
@code

static void VWSS_API_Test_restfulResponseCallback(void *userData,
                                                  uint32_t httpCode, int32_t respSize, const char* contentType,
                                                  bool completed, const char *respBuffer,
                                                  uint32_t respBufferSize)
{
   // Process restful response as in respBuffer
}

static void vWSS_API_Test_restfulRequest(void)
{
   //--------------------------- //
   //__VAR__//

   SYSTEM_STATUS status = VWS_STATUS_ERROR;
   const char *method = "GET";
   const char *path = "/cmdc/services";
   const char *query = "count=2";
   void *userData;

   //--------------------------- //
   //__CODE__//

   // Initialize VWS
   status = VWSS_API_processRestfulRequestAsync(method,
                                                path, strlen(path),
                                                query, strlen(query),
                                                VWSS_API_Test_restfulResponseCallback, userData);

   if (!SYSTEM_STATUS_IS_OK(status))
   {
      // Error
      printf("Error in VWSS_API_processRestfulRequestAsync() : %d\n", status );
   }
   else
   {
      // VWSS process asynchronous restful request is OK :
      printf("VWSS_API_proessRestfulRequestAsync() is OK\n");
   }
}

@endcode

 *
 *
 *  @addtogroup VWSS_API
 *  @{
 */

/** @brief Initializes the VWSS's API interface
 *  @retval #VWS_STATUS_OK if the call is successful.
 *  @retval #VWS_STATUS_ERROR if an error occurred during the call.
 *
 *  Initializes the VWSS's API interface
 */
SYSTEM_STATUS VWSS_API_Init(void);


/** @brief Terminates the VWSS's API interface
 *  @retval #VWS_STATUS_OK if the call is successful.
 *  @retval #VWS_STATUS_ERROR if an error occurred during the call.
 *
 *  Terminates the component's API interface and free all resources
 */
SYSTEM_STATUS VWSS_API_Terminate(void);


/** @brief Free response buffer
 *         This function should be called by VWSC when it is done with response buffer
 *  @param buffer
 */
void VWSS_API_Free_RespBuffer(char *buffer);

#ifdef  ENABLE_REF_API_SUPPORT
/** @brief Form and send HTTP response
 *         This function to form and send http response
 *  @param *resp_cb
 *  @param *user_data
 *  @param status
 */
    void VWSS_API_REF_FormAndSendHttpResponse(void *resp_cb, void *user_data,
                                                SYSTEM_STATUS  status);
#endif

/** @} */

#ifdef __cplusplus
}
#endif

#endif   /* !_VWSS_API_H_ */
