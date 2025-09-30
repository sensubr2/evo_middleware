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


#include "systemstring.h"
#include "mock_defs.h"

#define ACTION_SUCCEED          0U
#define ACTION_FAIL             1U
#define ACTION_PASS_THROUGH     2U

static uint32_t f_call_to_fail = MOCK_PASS_THROUGH;

void SO_MOCK_SYSTEMSTRING_SetCallToFail(uint32_t call_to_fail)
{
    f_call_to_fail = call_to_fail;
}

static uint32_t SO_MOCK_SYSTEMSTRING_action(void)
{
    uint32_t action = ACTION_PASS_THROUGH;

    if (f_call_to_fail != MOCK_PASS_THROUGH)
    {
        if (f_call_to_fail == 1U)
        {
            action = ACTION_FAIL;
        }
        else
        {
            action = ACTION_SUCCEED;
        }
        if (f_call_to_fail > 0U)
        {
            f_call_to_fail--;
        }
    }
    return action;
}

/**   @brief Initialize the SYSTEMSTRING library.
      @return SYSTEMSTRING_STATUS_OK if successful, otherwise a failure code.

      Initialize SYSTEMSTRING library. This function must be called before
      using the SYSTEMSTRING interface functions.
*/
SYSTEM_STATUS SO_SYSTEMSTRING_Init(void)
{
    SYSTEM_STATUS status = SYSTEMSTRING_STATUS_FAILED;
    switch(SO_MOCK_SYSTEMSTRING_action())
    {
    case ACTION_SUCCEED:
        status = SYSTEMSTRING_STATUS_OK;
        break;
    case ACTION_FAIL:
        status = SYSTEMSTRING_STATUS_FAILED;
        break;
    case ACTION_PASS_THROUGH:
        status = SYSTEMSTRING_Init();
        break;
    default:
        break;
    }
    return status;
}

/**   @brief Terminate the SYSTEMSTRING library
      @return SYSTEMSTRING_STATUS_OK if successful, otherwise a failure code.

      Terminate the SYSTEMSTRING library.
*/
SYSTEM_STATUS SO_SYSTEMSTRING_Term(void)
{
    SYSTEM_STATUS status = SYSTEMSTRING_STATUS_FAILED;
    switch(SO_MOCK_SYSTEMSTRING_action())
    {
    case ACTION_SUCCEED:
        status = SYSTEMSTRING_STATUS_OK;
        break;
    case ACTION_FAIL:
        status = SYSTEMSTRING_STATUS_FAILED;
        break;
    case ACTION_PASS_THROUGH:
        status = SYSTEMSTRING_Term();
        break;
    default:
        break;
    }
    return status;
}

/**   @brief Destroy a string.
      @param[in] handle The handle of the string. {HANDLE}
      @return SYSTEMSTRING_STATUS_OK if successful, otherwise a failure code.

      Release the resources used by the string and invalidate its handle.
*/
SYSTEM_STATUS SO_SYSTEMSTRING_Destroy(SYSTEMSTRING_Handle handle)
{
    SYSTEM_STATUS status = SYSTEMSTRING_STATUS_FAILED;
    switch(SO_MOCK_SYSTEMSTRING_action())
    {
    case ACTION_SUCCEED:
        status = SYSTEMSTRING_STATUS_OK;
        break;
    case ACTION_FAIL:
        status = SYSTEMSTRING_STATUS_FAILED;
        break;
    case ACTION_PASS_THROUGH:
        status = SYSTEMSTRING_Destroy(handle);
        break;
    default:
        break;
    }
    return status;
}

/**   @brief Get the buffer length needed for a serialization.
      @param[in] handle The handle of the string. {HANDLE}
      @param[out] size size of buffer needed.

      Get the buffer length needed for a serialization.
*/
SYSTEM_STATUS SO_SYSTEMSTRING_GetSerializedSize(SYSTEMSTRING_Handle handle,
                                                uint32_t *size)
{
    SYSTEM_STATUS status = SYSTEMSTRING_STATUS_FAILED;
    switch(SO_MOCK_SYSTEMSTRING_action())
    {
    case ACTION_SUCCEED:
        *size = 0U;
        status = SYSTEMSTRING_STATUS_OK;
        break;
    case ACTION_FAIL:
        status = SYSTEMSTRING_STATUS_FAILED;
        break;
    case ACTION_PASS_THROUGH:
        status = SYSTEMSTRING_GetSerializedSize(handle, size);
        break;
    default:
        break;
    }
    return status;
}

/**   @brief Copy a SYSTEMSTRING to a buffer for transmission or storage.
      @param[in] handle The handle of the string. {HANDLE}
      @param[in] buffer The buffer to store the SYSTEMSTRING in.
                        {SIZEPARAM(bufferLength) SIZECONST(256)}
      @param[in,out] bufferLength The length of the buffer (in) and
                     the number of bytes written to the buffer (out).
      @return SYSTEMSTRING_STATUS_OK if successful, otherwise a failure code.

      Copy a SYSTEMSTRING to a buffer for transmission or storage.
*/
SYSTEM_STATUS SO_SYSTEMSTRING_Serialize(SYSTEMSTRING_Handle handle,
                                        uint8_t *buffer,
                                        uint32_t *bufferLength)
{
    SYSTEM_STATUS status = SYSTEMSTRING_STATUS_FAILED;
    switch(SO_MOCK_SYSTEMSTRING_action())
    {
    case ACTION_SUCCEED:
        status = SYSTEMSTRING_STATUS_OK;
        break;
    case ACTION_FAIL:
        status = SYSTEMSTRING_STATUS_FAILED;
        break;
    case ACTION_PASS_THROUGH:
        status = SYSTEMSTRING_Serialize(handle, buffer, bufferLength);
        break;
    default:
        break;
    }
    return status;
}

/**   @brief Copy a SYSTEMSTRING from a buffer where it was transmitted or stored.
      @param[out] handle The handle of the string. {HANDLE}
      @param[in] buffer The buffer to recover the SYSTEMSTRING from.
                        {SIZEPARAM(bufferLength) SIZECONST(256)}
      @param[in,out] bufferLength The length of the buffer (in) and
                     the number of bytes read from the buffer (out).
      @return SYSTEMSTRING_STATUS_OK if successful, otherwise a failure code.

      Copy a SYSTEMSTRING from a buffer where it was transmitted or stored.
*/
SYSTEM_STATUS SO_SYSTEMSTRING_DeSerialize(  SYSTEMSTRING_Handle *handle,
                                            uint8_t *buffer,
                                            uint32_t *bufferLength)
{
    SYSTEM_STATUS status = SYSTEMSTRING_STATUS_FAILED;
    switch(SO_MOCK_SYSTEMSTRING_action())
    {
    case ACTION_SUCCEED:
        status = SYSTEMSTRING_STATUS_OK;
        break;
    case ACTION_FAIL:
        status = SYSTEMSTRING_STATUS_FAILED;
        break;
    case ACTION_PASS_THROUGH:
        status = SYSTEMSTRING_DeSerialize(handle, buffer, bufferLength);
        break;
    default:
        break;
    }
    return status;
}

