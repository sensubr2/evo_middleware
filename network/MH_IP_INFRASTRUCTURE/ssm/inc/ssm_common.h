/*
    Copyright (c) NDS Limited 2008

    P R O P R I E T A R Y  & C O N F I D E N T I A L

    The copyright of this code and related documentation together with
    any other associated intellectual property rights are vested in
    NDS Limited and may not be used except in accordance with the terms
    of the licence that you have entered into with NDS Limited.
    Use of this material without an express licence from NDS Limited
    shall be an infringement of copyright and any other intellectual
    property rights that may be incorporated with this material.
*/

#ifndef SSM_COMMON_H
#define SSM_COMMON_H

/** @cond PUBLIC_API */

/** @addtogroup SSM_API
    @{
*/


#include "system_common.h"

#define SSM_API (0U)

/** @brief Status returned when the function completed successfully and
  * all output parameters are valid.
  */
#define SSM_STATUS_OK (SYSTEM_MAKE_COMPONENT_STATUS(SSM_COMP_ID, SSM_API, SEVERITY_NONE,0U))
#define SSM_UPNP_STATUS_OK SSM_STATUS_OK


/* WARNING SYSTEM_STATUS error codes */
/** @brief Status returned when the function completed successfully but
  * a non fatal problem has been detected.
  */
#define SSM_STATUS_WARNING (SYSTEM_MAKE_COMPONENT_STATUS(SSM_COMP_ID, SSM_API, SEVERITY_WARNING,100U))
#define SSM_UPNP_STATUS_WARNING SSM_STATUS_WARNING
#define SSM_STATUS_BAD_PARAMETER_WARNING                (SSM_STATUS_WARNING + 1U)   /*!< @brief Bad parameter warning */
#define SSM_STATUS_PRIVATE_DATA_TRUCATED_WARNING        (SSM_STATUS_WARNING + 2U)   /*!< @brief Private data truncated warning */
#define SSM_STATUS_NO_DATA_WARNING                      (SSM_STATUS_WARNING + 3U)   /*!< @brief No data warning */


/* ERROR SYSTEM STATUS error codes */
/** @brief Status returned when the function did not complete successfully due to an error
  */
#define SSM_STATUS_ERROR (SYSTEM_MAKE_COMPONENT_STATUS(SSM_COMP_ID, SSM_API, SEVERITY_SEVERE,200U))
#define SSM_UPNP_STATUS_ERROR SSM_STATUS_ERROR
#define SSM_STATUS_MALLOC_ERROR                         (SSM_STATUS_ERROR + 1U)     /*!< @brief Memory allocation error */
#define SSM_STATUS_FREE_ERROR                           (SSM_STATUS_ERROR + 2U)     /*!< @brief Memory de-allocation error */
#define SSM_STATUS_IPC_SEND_ERROR                       (SSM_STATUS_ERROR + 3U)     /*!< @brief IPC send error */
#define SSM_STATUS_INAVLID_HANDLE_ERROR                 (SSM_STATUS_ERROR + 4U)     /*!< @brief Invalid handle error */
#define SSM_STATUS_MSG_BUFF_ALLOCATION_ERROR            (SSM_STATUS_ERROR + 5U)     /*!< @brief Message buffer allocation error */
#define SSM_STATUS_RECORD_NAME_ERROR                    (SSM_STATUS_ERROR + 6U)     /*!< @brief Record name error */
#define SSM_STATUS_RECORD_IPC_ADDR_ERROR                (SSM_STATUS_ERROR + 7U)     /*!< @brief Record IPC error */
#define SSM_STATUS_SERVER_RECORD_INSERT_ERROR           (SSM_STATUS_ERROR + 8U)     /*!< @brief Record insert error */
#define SSM_STATUS_SERVER_TLV_SIZE_MISMATCH_ERROR       (SSM_STATUS_ERROR + 9U)     /*!< @brief TLV (Type, Length, Value data) size error */
#define SSM_STATUS_FIFO_INVALID_PARAM_ERROR             (SSM_STATUS_ERROR + 10U)    /*!< @brief FIFO invalid param error */
#define SSM_STATUS_FIFO_FULL_ERROR                      (SSM_STATUS_ERROR + 11U)    /*!< @brief FIFO full error */
#define SSM_STATUS_FIFO_NOT_INITIALISED_ERROR           (SSM_STATUS_ERROR + 12U)    /*!< @brief FIFO init error */
#define SSM_STATUS_IPC_RECEIVE_ERROR                    (SSM_STATUS_ERROR + 13U)    /*!< @brief IPC receive error */
#define SSM_STATUS_TLV_DECODE_ERROR                     (SSM_STATUS_ERROR + 14U)    /*!< @brief TLV (Type, Length, Value data) decode error */
#define SSM_STATUS_NO_SERVER_HANDLE_ERROR               (SSM_STATUS_ERROR + 15U)    /*!< @brief No server handle error */
#define SSM_STATUS_BAD_MSG_SETUP_ERROR                  (SSM_STATUS_ERROR + 16U)    /*!< @brief Bad message setup error */
#define SSM_STATUS_BAD_MSG_FORMAT_ERROR                 (SSM_STATUS_ERROR + 17U)    /*!< @brief Bad message format error */
#define SSM_STATUS_MSG_BUFF_DEALLOCATION_ERROR          (SSM_STATUS_ERROR + 18U)    /*!< @brief Message buffer deallocation error */
#define SSM_STATUS_MSG_SEND_ERROR                       (SSM_STATUS_ERROR + 19U)    /*!< @brief Message send error */
#define SSM_STATUS_MSG_UNPACK_ERROR                     (SSM_STATUS_ERROR + 20U)    /*!< @brief Message unpack error */
#define SSM_STATUS_INPUT_PARAMETER_ERROR                (SSM_STATUS_ERROR + 21U)    /*!< @brief Input parameter error */
#define SSM_STATUS_RECORD_REMOVE_ERROR                  (SSM_STATUS_ERROR + 22U)    /*!< @brief Record remove error */


/* FATAL SYSTEM STATUS error codes */
/** @brief status returned when the function has catastrophical failed
  * and SSM cannot continue
  */
#define SSM_STATUS_FATAL (SYSTEM_MAKE_COMPONENT_STATUS(SSM_COMP_ID, SSM_API, SEVERITY_FATAL,300U))
#define SSM_UPNP_STATUS_FATAL SSM_STATUS_FATAL
#define SSM_STATUS_IPC_CREATE_FAILURE                   (SSM_STATUS_FATAL+1U)       /*!< @brief IPC create failure */
#define SSM_STATUS_FATAL_MALLOC_FAILURE                 (SSM_STATUS_FATAL+2U)       /*!< @brief Memory allocation failure */
#define SSM_STATUS_FATAL_INIT_FAILURE                   (SSM_STATUS_FATAL+3U)       /*!< @brief Init failure */
#define SSM_STATUS_FATAL_TERM_FAILURE                   (SSM_STATUS_FATAL+4U)       /*!< @brief Term failure */


/** @endcond PUBLIC_API */

/** @cond PRIVATE_API */

/** @defgroup SSM_COMMON
    @{
*/

/** @brief Function to initialise the SSM server
  * @retval SSM_STATUS_OK
  * @retval SSM_STATUS_FATAL_INIT_FAILURE
  *
  *
  */

SYSTEM_STATUS SSM_Server_Evo_Init(void);

/** @brief Function to terminate the SSM server
  * @retval SSM_STATUS_OK
  * @retval SSM_STATUS_FATAL
  *
  *
  */
SYSTEM_STATUS SSM_Server_Evo_Term(void);

/** @}
  * End of group SSM_COMMON belonging
  */

/** @endcond PRIVATE_API */


/** @}
  * End of group SSM_API belonging
  */


#endif /* SSM_COMMON_H */

