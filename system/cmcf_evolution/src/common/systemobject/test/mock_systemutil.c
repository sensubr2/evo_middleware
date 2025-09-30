/*
    Copyright (c) NDS Limited 2006

    P R O P R I E T A R Y  & C O N F I D E N T I A L

    The copyright of this code and related documentation together with
    any other associated intellectual property rights are vested in
    NDS Limited and may not be used except in accordance with the terms
    of the licence that you have entered into with NDS Limited.
    Use of this material without an express licence from NDS Limited
    shall be an infringement of copyright and any other intellectual
    property rights that may be incorporated with this material.
*/

#include "systemutil_handle.h"
#include "systemutil_mempool.h"
#include "mock_defs.h"

#define ACTION_SUCCEED          0U
#define ACTION_FAIL             1U
#define ACTION_PASS_THROUGH     2U

static uint32_t f_call_to_fail = MOCK_PASS_THROUGH;

void SO_MOCK_SYSTEMUTIL_SetCallToFail(uint32_t call_to_fail)
{
    f_call_to_fail = call_to_fail;
}

static uint32_t SO_MOCK_SYSTEMUTIL_action(void)
{
    uint32_t action = ACTION_PASS_THROUGH;

    if (f_call_to_fail != MOCK_PASS_THROUGH)
    {
        if ((f_call_to_fail == 1U)|| (f_call_to_fail == MOCK_ALWAYS_FAIL))
        {
            action = ACTION_FAIL;
        }
        else
        {
            action = ACTION_SUCCEED;
        }
        if ((f_call_to_fail > 0U)&& (f_call_to_fail != MOCK_ALWAYS_FAIL))
        {
            f_call_to_fail--;
        }
    }
    return action;
}


/**   @brief Terminate the SYSTEMUTIL library
      @return SYSTEMSTRING_STATUS_OK if successful, otherwise a failure code.

      Terminate the SYSTEMUTIL library.
*/
SYSTEM_STATUS SO_SYSTEMUTIL_Term(void)
{
    SYSTEM_STATUS status = SYSTEMUTIL_STATUS_FAILED;
    switch(SO_MOCK_SYSTEMUTIL_action())
    {
    case ACTION_SUCCEED:
        status = SYSTEMUTIL_STATUS_OK;
        break;
    case ACTION_FAIL:
        status = SYSTEMUTIL_STATUS_FAILED;
        break;
    case ACTION_PASS_THROUGH:
        status = SYSTEMUTIL_HDL_Term();
        break;
    default:
        break;
    }
    return status;
}

/**   @brief Destroy a clientid
      @param[in] clientid The clientid of the util.
      @return SYSTEMUTIL_STATUS_OK if successful, otherwise a failure code.

      Release the CLIENT used by the SYSTEMOBJECT
*/
SYSTEM_STATUS SO_SYSTEMUTIL_DestroyClient(SYSTEMUTIL_HDL_ClientID_t client_id)
{
    SYSTEM_STATUS status = SYSTEMUTIL_STATUS_FAILED;
    switch(SO_MOCK_SYSTEMUTIL_action())
    {
    case ACTION_SUCCEED:
        status = SYSTEMUTIL_STATUS_OK;
        break;
    case ACTION_FAIL:
        status = SYSTEMUTIL_STATUS_FAILED;
        break;
    case ACTION_PASS_THROUGH:
        status = SYSTEMUTIL_HDL_DestroyClient(client_id);
        break;
    default:
        break;
    }
    return status;
}

/**   @brief Destroy the context
      @param[in] context of The clientid of the util.
      @return SYSTEMUTIL_STATUS_OK if successful, otherwise a failure code.

      Release the Context  used by the SYSTEMOBJECT
*/
SYSTEM_STATUS SO_SYSTEMUTIL_CTX_ContextDestroy(SYSTEMUTIL_CTX_Context ctxContext)
{
    SYSTEM_STATUS status = SYSTEMUTIL_STATUS_FAILED;
    switch(SO_MOCK_SYSTEMUTIL_action())
    {
    case ACTION_SUCCEED:
        status = SYSTEMUTIL_STATUS_OK;
        break;
    case ACTION_FAIL:
        status = SYSTEMUTIL_STATUS_FAILED;
        break;
    case ACTION_PASS_THROUGH:
        status = SYSTEMUTIL_CTX_ContextDestroy(ctxContext);
        break;
    default:
        break;
    }
    return status;
}
/**   @brief create the context
      @param[out] context lD.
      @return SYSTEMUTIL_STATUS_OK if successful, otherwise a failure code.

      Release the Context  used by the SYSTEMOBJECT
*/

SYSTEM_STATUS SO_SYSTEMUTIL_CTX_ContextCreate(SYSTEMUTIL_CTX_Context *context_id,
											   SYSTEMUTIL_CTX_AllocMemFunc alloc_MemFunc,
                                               SYSTEMUTIL_CTX_FreeMemFunc free_MemFunc,
                                               SYSTEMUTIL_CTX_PrintMsgFunc printMsg_Func,
                                               SYSTEMUTIL_CTX_PrintErrFunc printErr_Func)
{
	SYSTEM_STATUS status = SYSTEMUTIL_STATUS_FAILED;
    switch(SO_MOCK_SYSTEMUTIL_action())
    {
    case ACTION_SUCCEED:
        status = SYSTEMUTIL_STATUS_OK;
        break;
    case ACTION_FAIL:
        status = SYSTEMUTIL_STATUS_FAILED;
        break;
    case ACTION_PASS_THROUGH:
        status = SYSTEMUTIL_CTX_ContextCreate(context_id,alloc_MemFunc,free_MemFunc,printMsg_Func,printErr_Func);
        break;
    default:
        break;
    }
    return status;
}

/**   @brief create the pool
      @param[out] poolid.
      @return SYSTEMUTIL_STATUS_OK if successful, otherwise a failure code.

      Release the Context  used by the SYSTEMOBJECT
*/

SYSTEM_STATUS SO_SYSTEMUTIL_THR_CreateMemoryPool(MEMMAN_API_MemoryPoolHandle ** pool,
                                              const char *configFileName,
                                              const char *poolNamePrefix, bool appendProcessName)
{
	SYSTEM_STATUS status = SYSTEMUTIL_STATUS_FAILED;
	switch(SO_MOCK_SYSTEMUTIL_action())
	{
		case ACTION_SUCCEED:
			status = SYSTEMUTIL_STATUS_OK;
			break;
		case ACTION_FAIL:
			status = SYSTEMUTIL_STATUS_FAILED;
			break;
		case ACTION_PASS_THROUGH:
			status = SYSTEMUTIL_THR_CreateMemoryPool(pool,configFileName,poolNamePrefix,appendProcessName);
			break;
		default:
			break;
	}
	return status;
}

/**   @brief initthread 
	@param[in] .
      @return SYSTEMUTIL_STATUS_OK if successful, otherwise a failure code.
      
*/

SYSTEM_STATUS SO_SYSTEMUTIL_THR_Init()
{
	SYSTEM_STATUS status = SYSTEMUTIL_STATUS_FAILED;
	switch(SO_MOCK_SYSTEMUTIL_action())
	{
	case ACTION_SUCCEED:
		 status = SYSTEMUTIL_STATUS_OK;
		 break;
	case ACTION_FAIL:
		 status = SYSTEMUTIL_STATUS_FAILED;
		 break;
	case ACTION_PASS_THROUGH:
		 status = SYSTEMUTIL_THR_Init();
		 break;
	default:
		break;
	}
	return status;

}
SYSTEM_STATUS SO_SYSTEMUTIL_HDL_Init()
	
{
	SYSTEM_STATUS status = SYSTEMUTIL_STATUS_FAILED;
	switch(SO_MOCK_SYSTEMUTIL_action())
	{
	case ACTION_SUCCEED:
		 status = SYSTEMUTIL_STATUS_OK;
		 break;
	case ACTION_FAIL:
		 status = SYSTEMUTIL_STATUS_FAILED;
		 break;
	case ACTION_PASS_THROUGH:
		 status = SYSTEMUTIL_HDL_Init();
		 break;
	default:
		break;
	}
	return status;

}
SYSTEM_STATUS SO_SYSTEMUTIL_HDL_CreateClient(SYSTEMUTIL_HDL_ClientID_t * client_id,
                                          SYSTEMUTIL_CTX_Context ctx)
{
	SYSTEM_STATUS status = SYSTEMUTIL_STATUS_FAILED;
		switch(SO_MOCK_SYSTEMUTIL_action())
		{
		case ACTION_SUCCEED:
			 status = SYSTEMUTIL_STATUS_OK;
			 break;
		case ACTION_FAIL:
			 status = SYSTEMUTIL_STATUS_FAILED;
			 break;
		case ACTION_PASS_THROUGH:
			 status = SYSTEMUTIL_HDL_CreateClient(client_id,ctx);
			 break;
		default:
			break;
		}
		return status;
}

