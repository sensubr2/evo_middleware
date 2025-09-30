/*****************************************************************************
*  Copyright (c) 2015  : Cisco
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in Cisco Systems Inc. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
*
******************************************************************************/

#ifndef _INCLUDE_HSA_H_DEFINED_
#define _INCLUDE_HSA_H_DEFINED_

#include <stdint.h>

/* Add C Linkage if compiling with a C++ compiler */
#ifdef __cplusplus
extern "C" {
#endif


#ifndef _in_ 
#define _in_
#endif

#ifndef _out
#define _out_  
#endif

#ifndef _in_out_
#define _in_out_   
#endif

/**
 * @brief Successful API execution
 */
#define HSA_API_STATUS_OK                             (0x0)

/**
 * @brief Unsuccessful API execution
 */
#define HSA_API_STATUS_ERROR                          (0x1)

/**
 * @brief Execution failed due to Invalid/Bad API parameters
 */
#define HSA_API_STATUS_INVALID_PARAM                  (0x2)

/**
 * @brief Illegal execution trying to be performed - Invalid State
 */
#define HSA_API_STATUS_ILLEGAL_OPERATION              (0x3)

/**
 * @brief Execution failed due to no memory availability
 */
#define HSA_API_STATUS_OUT_OF_MEMORY                  (0x4)

/**
 * @brief This feature/API is not supported
 */
#define HSA_API_STATUS_FEATURE_NOT_SUPPORTED          (0x5)

/**
 * @brief This API is executed asychronously
 */
#define HSA_API_STATUS_ASYNC                          (0x6)

/** @brief HSA API Status type */
typedef uint32_t HSA_API_STATUS;


/*****************************************************************************
*
*  Function Name : HSA_Init
*
******************************************************************************/
/*!
  @brief API used to initialize HSA component.
             This should be called only once during system initiation,
             components using HSA componment should not call this function.

  @return #HSA_API_STATUS_OK               on successful execution
  @return #HSA_API_STATUS_ERROR            for any other error
*/
HSA_API_STATUS HSA_Init (void);            


/*****************************************************************************
*
*  Function Name : HSA_Term
*
******************************************************************************/
/*!
  @brief API used to terminate HSA component.
            This should be called only once during system Termination,
            components using HSA componment should not call this function.

  @return #HSA_API_STATUS_OK               on successful execution
  @return #HSA_API_STATUS_ERROR            for any other error
*/
HSA_API_STATUS HSA_Term (void);          

                                             
#ifdef __cplusplus
}
#endif

#endif /* _INCLUDE_HSA_H_DEFINED_ */

