/**
 * @verbatim
 *
 * Copyright (c) NDS Limited 2005-2008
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
 * @brief   Generic handle library implementation.
 */

#ifndef _SYSTEMUTIL_HANDLE_H_
#define _SYSTEMUTIL_HANDLE_H_

#include <stdbool.h>

#include "system_common.h"

#include "systemutil_common.h"
#include "systemutil_thread.h"
#include "systemutil_ctx.h"

#ifdef __cplusplus
extern  "C"
{
#endif

/**
   @addtogroup SYSTEMUTIL_HDL 
  
   This library is a generic handle implementation. It allows the creation of
   handles which are numeric values.

   @par Example Code
   
   @par
   Creating a client id:
   @code
   SYSTEMUTIL_HDL_ClientID_t   client_id;
   SYSTEMUTIL_CTX_Context      my_ctx;
  
   // initialize my_ctx
  
   if(SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_HDL_CreateClient(&client_id,my_ctx))
   {
      // handle error
   }
   @endcode
   
   @par
   Destroying a client id:
   @code
   SYSTEMUTIL_HDL_ClientID_t   client_id;
  
   if(SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_HDL_DestroyClient(client_id))
   {
      // handle error
   }
   @endcode

   @par
   Creating a handle:
   @code
   SYSTEMUTIL_HDL_ClientID_t   client_id;
   SYSTEMUTIL_HDL_Handle_t     handle;
   SYSTEMUTIL_CTX_Context      my_ctx;
  
   void * my_object = 0x12345678;
  
   //initialize my_ctx
  
   if(SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_HDL_CreateClient(&client_id,my_ctx))
   {
      // handle error
   }
  
   if(SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_HDL_Create(client_id,my_object, &handle))
   {
      // handle error
   }
   @endcode

   @par
   Locking a handle and accessing its value:
   @code
   SYSTEMUTIL_HDL_ClientID_t   client_id;
   SYSTEMUTIL_HDL_Handle_t     handle;
   SYSTEMUTIL_CTX_Context      my_ctx;
  
   void * my_object;
  
   //initialize my_ctx, client_id & handle
  
   if(SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_HDL_LockHandle(handle,&my_object))
   {
      // handle error
   }
   @endcode
   @par
   Iterating on handles:
   @code
   SYSTEM_STATUS COMP_CallerFn(void)
   {
      SYSTEM_STATUS status;
      SYSTEMUTIL_HDL_ClientID_t client_id;
      SYSTEMUTIL_HDL_Iterator_t handle_iterator;
      SYSTEMUTIL_HDL_Handle_t handle;
  
      // create client with SYSTEMUTIL_HDL_CreateClient()
      // create handles with SYSTEMUTIL_HDL_Create()
  
      if(!SYSTEM_STATUS_IS_OK(SYSTEMUTIL_HDL_IteratorInit(client_id, &handle_iterator))
      {
            return COMP_STATUS_KO;
      }
  
      while(SYSTEMUTIL_STATUS_EMPTY != (status = SYSTEMUTIL_HDL_IteratorNext(&handle_iterator, &handle)))
      {
            if(!SYSTEM_STATUS_IS_OK(status)) break; // Handle errors
  
            // Do something with handle: SYSTEMUTIL_HDL_GetObject, SYSTEMUTIL_HDL_LockHandle
      }
  
      // destroy handles with SYSTEMUTIL_HDL_Destroy()
      // destroy client with SYSTEMUTIL_HDL_Destroy Client()
  
      return status;
   }
   @endcode
  
   @{ 
 */

/*****************************************************************************/
/*** D E F I N E S ***********************************************************/
/*****************************************************************************/

#define SYSTEMUTIL_INVALID_HANDLE      (0xFFFFFFFFU)

/*****************************************************************************/
/*** T Y P E D E F S *********************************************************/
/*****************************************************************************/

/** @brief Handle value. */
    typedef uint32_t SYSTEMUTIL_HDL_Handle_t;    

/** @brief Client ID used to manipulate a pool of handles. */
    typedef uint32_t SYSTEMUTIL_HDL_ClientID_t;

/** @brief Handle iterator. */
    typedef uint32_t SYSTEMUTIL_HDL_Iterator_t;


/*****************************************************************************/
/*** F U N C T I O N S *******************************************************/
/*****************************************************************************/

/**
 * @brief Initialise the handle library.
 * @retval #SYSTEMUTIL_STATUS_OK
 */
extern SYSTEM_STATUS SYSTEMUTIL_HDL_Init(void);




/**
 * @brief Terminate the handle library.
 * @retval #SYSTEMUTIL_STATUS_OK
 */
extern SYSTEM_STATUS SYSTEMUTIL_HDL_Term(void);




/**
 * @brief Create a client ID.
 * @param[out] client_id      Client ID used to create handles.
 * @param[in]  ctx            SystemUtil context.
 * @retval #SYSTEMUTIL_STATUS_OK successful.
 * @retval #SYSTEMUTIL_STATUS_NULL_POINTER client_id is a null pointer.
 * @retval #SYSTEMUTIL_STATUS_INVALID_PARAMETER invalid systemutil context.
 * @retval #SYSTEMUTIL_STATUS_FULL no more available client ids.
 * @retval #SYSTEMUTIL_STATUS_NO_MEMORY not enough memory.
 * 
 * Create a client ID within the current process. Up to 64 simultaneous clients
 * IDs can be created per process.
 *
 * @code
 *
 * SYSTEMUTIL_HDL_ClientID_t   client_id;
 * SYSTEMUTIL_CTX_Context      my_ctx;
 *
 * // initialize my_ctx
 *
 * if(SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_HDL_CreateClient(&client_id,my_ctx))
 * {
 *    // handle error
 * }
 *
 * @endcode
 *
 */
extern SYSTEM_STATUS SYSTEMUTIL_HDL_CreateClient(SYSTEMUTIL_HDL_ClientID_t  * client_id, SYSTEMUTIL_CTX_Context ctx);




/**
 * @brief Destroy a client ID.
 * @param[in] client_id      Client ID used to create handles .
 * @retval #SYSTEMUTIL_STATUS_OK successful.
 * @retval #SYSTEMUTIL_STATUS_INVALID_PARAMETER invalid client id.
 * 
 * @code
 *
 * SYSTEMUTIL_HDL_ClientID_t   client_id;
 *
 * if(SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_HDL_DestroyClient(client_id))
 * {
 *    // handle error
 * }
 *
 * @endcode
 *
 * @note To avoid ressource leak the client application shall insure that 
 * SYSTEMUTIL_HDL_Destroy() has been called on all handle created by SYSTEMUTIL_HDL_Create().
 */
extern SYSTEM_STATUS SYSTEMUTIL_HDL_DestroyClient(SYSTEMUTIL_HDL_ClientID_t client_id);




/**
 * @brief Create a handle.
 * @param[in] client_id      ID created with SYSTEMUTIL_HDL_CreateClient.
 * @param[in] object         Address of the object referenced by the handle (must not be NULL).
 * @param[out] handle        New handle value.
 * @retval #SYSTEMUTIL_STATUS_OK successful.
 * @retval #SYSTEMUTIL_STATUS_INVALID_PARAMETER invalid client id.
 *
 * Create a handle. Up to 8192 handles can be created per client.
 *
 * @code
 *
 * SYSTEMUTIL_HDL_ClientID_t   client_id;
 * SYSTEMUTIL_HDL_Handle_t     handle;
 * SYSTEMUTIL_CTX_Context      my_ctx;
 *
 * void * my_object = 0x12345678;
 *
 * //initialize my_ctx
 *
 * if(SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_HDL_CreateClient(&client_id,my_ctx))
 * {
 *    // handle error
 * }
 *
 * if(SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_HDL_Create(client_id,my_object, &handle))
 * {
 *    // handle error
 * }
 *
 * @endcode
 *
 */
extern SYSTEM_STATUS SYSTEMUTIL_HDL_Create(SYSTEMUTIL_HDL_ClientID_t client_id, void * object, SYSTEMUTIL_HDL_Handle_t * handle);




/**
 * @brief Destroy a handle.
 * @param[in] handle         Handle value.
 * @retval #SYSTEMUTIL_STATUS_OK successful.
 * @retval #SYSTEMUTIL_STATUS_INVALID_PARAMETER invalid handle.
 * 
 */
extern SYSTEM_STATUS SYSTEMUTIL_HDL_Destroy(SYSTEMUTIL_HDL_Handle_t handle);



/**
 * @brief Check if a handle is valid. The behavior is undefined is the handle is being destroyed in another thread at the same time.
 * @param[in] handle         Handle value.
 * @param[out] valid         Boolean to indicate whether the handle is valid or not.
 * @retval #SYSTEMUTIL_STATUS_OK successful.
 * 
 */
extern SYSTEM_STATUS SYSTEMUTIL_HDL_IsValidHandle(SYSTEMUTIL_HDL_Handle_t handle, bool * valid);



/**
 * @brief Get object from handle. The behavior is undefined is the handle is being destroyed in another thread at the same time.
 * @param[in] handle         Handle value.
 * @param[out] object        Object associated with handle.
 * @retval #SYSTEMUTIL_STATUS_OK successful.
 * @retval #SYSTEMUTIL_STATUS_NULL_POINTER object is a null pointer.
 * @retval #SYSTEMUTIL_STATUS_INVALID_PARAMETER invalid handle.
 * 
 */
extern SYSTEM_STATUS SYSTEMUTIL_HDL_GetObject(SYSTEMUTIL_HDL_Handle_t handle, void ** object);


/**
 * @brief Lock a handle and get its object. The behavior is undefined is the handle is being destroyed in another thread at the same time.
 * @param[in] handle         Handle value.
 * @param[out] object        Object associated with handle.
 * @retval #SYSTEMUTIL_STATUS_OK successful.
 * @retval #SYSTEMUTIL_STATUS_NULL_POINTER object is a null pointer.
 * @retval #SYSTEMUTIL_STATUS_INVALID_PARAMETER invalid handle.
 * @retval #SYSTEMUTIL_STATUS_FAILED error when locking the object.
 * 
 * @code
 *
 * SYSTEMUTIL_HDL_ClientID_t   client_id;
 * SYSTEMUTIL_HDL_Handle_t     handle;
 * SYSTEMUTIL_CTX_Context      my_ctx;
 *
 * void * my_object;
 *
 * //initialize my_ctx, client_id & handle
 *
 * if(SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_HDL_LockHandle(handle,&my_object))
 * {
 *    // handle error
 * }
 *
 * @endcode

 *
 */
extern SYSTEM_STATUS SYSTEMUTIL_HDL_LockHandle(SYSTEMUTIL_HDL_Handle_t handle, void ** object);

/**
 * @brief Try to lock a handle and get its object. The behavior is undefined is the handle is being destroyed in another thread at the same time.
 * @param[in] handle         Handle value.
 * @param[out] object        Object associated with handle.
 * @retval #SYSTEMUTIL_STATUS_OK successful.
 * @retval #SYSTEMUTIL_STATUS_NULL_POINTER object is a null pointer.
 * @retval #SYSTEMUTIL_STATUS_INVALID_PARAMETER invalid handle.
 * @retval #SYSTEMUTIL_STATUS_FAILED object is in use.
 * 
 */
extern SYSTEM_STATUS SYSTEMUTIL_HDL_TryLockHandle(SYSTEMUTIL_HDL_Handle_t handle, void ** object);

/**
 * @brief Unlock a handle. The behavior is undefined is the handle is being destroyed in another thread at the same time.
 * @param[in] handle         Handle value.
 * @retval #SYSTEMUTIL_STATUS_OK successful.
 * @retval #SYSTEMUTIL_STATUS_INVALID_PARAMETER invalid handle.
 * @retval #SYSTEMUTIL_STATUS_FAILED internal error.
 * 
 */
extern SYSTEM_STATUS SYSTEMUTIL_HDL_UnlockHandle(SYSTEMUTIL_HDL_Handle_t handle);


/**
 * @brief Initialise a handle iterator.
 * @param[in] client_id       ID created with SYSTEMUTIL_HDL_CreateClient().
 * @param[out] handle_iterator pointer to handle iterator (allocated by the client).
 *
 * @retval #SYSTEMUTIL_STATUS_OK successful.
 * @retval #SYSTEMUTIL_STATUS_INVALID_PARAMETER invalid client id.
 * @retval #SYSTEMUTIL_STATUS_NULL_POINTER handle_iterator is a null pointer.
 *
 */
extern SYSTEM_STATUS SYSTEMUTIL_HDL_IteratorInit(SYSTEMUTIL_HDL_ClientID_t client_id, SYSTEMUTIL_HDL_Iterator_t * handle_iterator);

 

/**
 * @brief Handle iterator. Get the next handle of a client.
 * @param[in]  handle_iterator  handle iterator initialised with SYSTEMUTIL_HDL_IteratorInit().
 * @param[out] handle     pointer to handle value (allocated by the client).
 *
 * @retval #SYSTEMUTIL_STATUS_OK successful.
 * @retval #SYSTEMUTIL_STATUS_EMPTY no more handle, last handle was reached.
 * @retval #SYSTEMUTIL_STATUS_NULL_POINTER handle or handle_iterator is a null pointer.
 * @retval #SYSTEMUTIL_STATUS_INVALID_PARAMETER invalid iterator.
 * 
 * @code
 * SYSTEM_STATUS COMP_CallerFn(void)
 * {
 *    SYSTEM_STATUS status;
 *    SYSTEMUTIL_HDL_ClientID_t client_id;
 *    SYSTEMUTIL_HDL_Iterator_t handle_iterator;
 *    SYSTEMUTIL_HDL_Handle_t handle;
 *
 *    // create client with SYSTEMUTIL_HDL_CreateClient()
 *    // create handles with SYSTEMUTIL_HDL_Create()
 *
 *    if(!SYSTEM_STATUS_IS_OK(SYSTEMUTIL_HDL_IteratorInit(client_id, &handle_iterator))
 *    {
 *          return COMP_STATUS_KO;
 *    }
 *
 *    while(SYSTEMUTIL_STATUS_EMPTY != (status = SYSTEMUTIL_HDL_IteratorNext(&handle_iterator, &handle)))
 *    {
 *          if(!SYSTEM_STATUS_IS_OK(status)) break; // Handle errors
 *
 *          // Do something with handle: SYSTEMUTIL_HDL_GetObject, SYSTEMUTIL_HDL_LockHandle
 *    }
 *
 *    // destroy handles with SYSTEMUTIL_HDL_Destroy()
 *    // destroy client with SYSTEMUTIL_HDL_Destroy Client()
 *
 *    return status;
 * }
 * @endcode
 */

extern SYSTEM_STATUS SYSTEMUTIL_HDL_IteratorNext(SYSTEMUTIL_HDL_Iterator_t * handle_iterator, SYSTEMUTIL_HDL_Handle_t * handle);



/** @} */

#ifdef __cplusplus
};
#endif

#endif         /* _SYSTEMUTIL_HANDLE_H_ */
