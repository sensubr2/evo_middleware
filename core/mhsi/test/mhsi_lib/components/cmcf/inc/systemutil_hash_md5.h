/**
 * @verbatim
 *
 * Copyright (c) NDS Limited 2008
 *
 * P R O P R I E T A R Y  & C O N F I D E N T I A L
 *
 * The copyright of this code and related documentation together with
 * any other associated intellectual property rights are vested in
 * NDS Limited and may not be used except in accordance with the terms
 * of the licence that you have entered into with NDS Limited.
 * Use of this material without an express licence from NDS Limited
 * shall be an infringement of copyright and any other intellectual
 * property rights that may be incorporated with this material.
 *
 * @endverbatim
 *
 */


#ifndef _SYSTEMUTIL_HASH_MD5_H_
#define _SYSTEMUTIL_HASH_MD5_H_


/******************************************************************************/
/*** I N C L U D E S **********************************************************/
/******************************************************************************/

#include "system_common.h"
#include "systemutil_common.h"
#include "systemutil_ctx.h"
#include <systemutil_hash_md5_private.h>


#ifdef __cplusplus
extern "C" {
#endif


/******************************************************************************/
/***************************** D E F I N I T I O N S **************************/
/******************************************************************************/

/**

   @addtogroup SYSTEMUTIL_HASH_MD5

   This library provides a means to calculate a MD5 digest.

   @par Example Code
   @code

   SYSTEM_STATUS status;
   SYSTEMUTIL_CTX_Context gContext; // created by calling SYSTEMUTIL_CTX_ContextCreate()
   SYSTEMUTIL_HASH_MD5_Context_t mdContext;
   uint8_t digest[SYSTEMUTIL_HASH_MD5_DIGEST_SIZE];
#define TEST_MD5_STRING "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789"


   // Initialise the library
   status = SYSTEMUTIL_HASH_MD5_Init();
   // Check that status is ok

   // Create the MD5 context
   status = SYSTEMUTIL_HASH_MD5_CreateContext(&mdContext, gContext);
   // Check that status is ok

   // Update the context with the buffer we want to compute the digest
   status = SYSTEMUTIL_HASH_MD5_Update(
                   mdContext,
                   (uint8_t *)TEST_MD5_STRING,
                   strlen(TEST_MD5_STRING));
   // Check that status is ok

   // Compute the digest
   status = SYSTEMUTIL_HASH_MD5_Final(mdContext, digest);
   // Check that status is ok

   // Destroy the MD5 context
   status = SYSTEMUTIL_HASH_MD5_DestroyContext(&mdContext, gContext);
   // Check that status is ok

   // Terminate the library
   status = SYSTEMUTIL_HASH_MD5_Term();
   // Check that status is ok

   @endcode

   @{
 */


/**
 * @brief   Size in bytes of an MD5 digest.
 */
#define SYSTEMUTIL_HASH_MD5_DIGEST_SIZE     (16U)


/**
 * @brief   Handle to the data structure for MD5 (Message Digest) computation.
 */
typedef SYSTEMUTIL_HASH_MD5_CONTEXT_OPAQUE_TYPE  SYSTEMUTIL_HASH_MD5_Context_t;


/**
 * @brief   Initialize internal resources of SYSTEMUTIL_HASH_MD5 library.
 *
 * @retval #SYSTEMUTIL_STATUS_OK            action successfully performed.
 */
extern SYSTEM_STATUS SYSTEMUTIL_HASH_MD5_Init(void);

/**
 * @brief   Finalize internal resources of SYSTEMUTIL_HASH_MD5 library.
 *
 * @pre     The library must have been initialized with SYSTEMUTIL_HASH_Init_MD5().
 *
 * @retval #SYSTEMUTIL_STATUS_OK            action successfully performed.
 */
extern SYSTEM_STATUS SYSTEMUTIL_HASH_MD5_Term(void);

/**
 * @brief  Instantiate and initialize a MD5 context.
 *
 * @param[out]  mdContext       pointer to a pointer on an allocated MD5 context.
 * @param[in]   ctx             pointer to a SYSTEMUTIL context created by calling SYSTEMUTIL_CTX_ContextCreate() function.
 *
 * @note    The MD5 context is dynamically allocated.
 *
 * @retval #SYSTEMUTIL_STATUS_OK                action successfully performed.
 * @retval #SYSTEMUTIL_STATUS_NULL_POINTER      at least one of the input parameters is a NULL pointer.
 * @retval #SYSTEMUTIL_STATUS_INVALID_OBJECT    the SYSTEMUTIL context is not valid
 *                          (not created by SYSTEMUTIL_CTX_ContextCreate() function).
 * @retval #SYSTEMUTIL_STATUS_NO_MEMORY         no more memory to create a new MD5 context.
 */
extern SYSTEM_STATUS SYSTEMUTIL_HASH_MD5_CreateContext(
                    SYSTEMUTIL_HASH_MD5_Context_t * mdContext,
                    SYSTEMUTIL_CTX_Context  ctx);


/**
 * @brief  Update the MD5 context with an input buffer.
 *
 * @param[in]  mdContext    the MD5 context.
 * @param[in]  inBuf        pointer to the input buffer.
 * @param[in]  inLen        length of the input buffer.
 *
 * @retval #SYSTEMUTIL_STATUS_OK            action successfully performed.
 * @retval #SYSTEMUTIL_STATUS_NULL_POINTER  at least one of the input parameters is a NULL pointer.
 */
extern SYSTEM_STATUS SYSTEMUTIL_HASH_MD5_Update(
                    SYSTEMUTIL_HASH_MD5_Context_t mdContext,
                    uint8_t * inBuf,
                    uint32_t inLen);


/**
 * @brief  Generate the MD5 digest from the context.
 *
 * @param[in]  mdContext    the MD5 context.
 * @param[out] digest       pointer to the output buffer where will be stored the digest. The available size must be @ref SYSTEMUTIL_HASH_MD5_DIGEST_SIZE.
 *
 * @retval #SYSTEMUTIL_STATUS_OK            action successfully performed.
 * @retval #SYSTEMUTIL_STATUS_NULL_POINTER  at least one of the input parameters is a NULL pointer.
 */
extern SYSTEM_STATUS SYSTEMUTIL_HASH_MD5_Final(
                    SYSTEMUTIL_HASH_MD5_Context_t mdContext,
                    uint8_t * digest);


/**
 * @brief  Destroy the MD5 context and free the memory.
 *
 * @param[in]  mdContext    pointer to the MD5 context.
 * @param[in]  ctx          pointer to a SYSTEMUTIL context created by calling SYSTEMUTIL_CTX_ContextCreate() function.
 *
 * @retval #SYSTEMUTIL_STATUS_OK                action successfully performed.
 * @retval #SYSTEMUTIL_STATUS_NULL_POINTER      at least one of the input parameters is a NULL pointer.
 * @retval #SYSTEMUTIL_STATUS_INVALID_OBJECT    the SYSTEMUTIL context is not valid
 *                          (not created by SYSTEMUTIL_CTX_ContextCreate() function).
 */
extern SYSTEM_STATUS SYSTEMUTIL_HASH_MD5_DestroyContext(
                    SYSTEMUTIL_HASH_MD5_Context_t * mdContext,
                    SYSTEMUTIL_CTX_Context  ctx);



/**
 * @}
 */

#ifdef __cplusplus
};
#endif

#endif         /* _SYSTEMUTIL_HASH_MD5_H_ */
