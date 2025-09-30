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


#include "systemlocator.h"
#include "mock_defs.h"

#define ACTION_SUCCEED          0U
#define ACTION_FAIL             1U
#define ACTION_PASS_THROUGH     2U

static uint32_t f_call_to_fail = MOCK_PASS_THROUGH;

void SO_MOCK_SYSTEMLOCATOR_SetCallToFail(uint32_t call_to_fail)
{
    f_call_to_fail = call_to_fail;
}

static uint32_t SO_MOCK_SYSTEMLOCATOR_action(void)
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

/**
 Initialises the system locator. This must be called before any of the
 other systemlocator interfaces are used

 This is a BLOCKING method.

 @return SYSTEMLOCATOR_STATUS_OK if successful, otherwise a failure code.
*/
SYSTEM_STATUS SO_SYSTEMLOCATOR_Init(void)
{
    SYSTEM_STATUS status = SYSTEMLOCATOR_STATUS_FAILED;
    switch(SO_MOCK_SYSTEMLOCATOR_action())
    {
    case ACTION_SUCCEED:
        status = SYSTEMLOCATOR_STATUS_OK;
        break;
    case ACTION_FAIL:
        status = SYSTEMLOCATOR_STATUS_FAILED;
        break;
    case ACTION_PASS_THROUGH:
        status = SYSTEMLOCATOR_Init();
        break;
    default:
        break;
    }
    return status;
}

/**
 Delete a locator.

 Releases the resources used by the locator and invalidates its handle.
 Objects retrieved using this locator remain in existence after the locator
 itself is deleted, and must be eventually deleted with the
 Delete method of their own class.

 This is a BLOCKING method.

 @param[in] handle - The handle of the locator
 @return SYSTEMLOCATOR_STATUS_OK if successful, otherwise a failure code.
*/

SYSTEM_STATUS SO_SYSTEMLOCATOR_Delete(SYSTEMLOCATOR_Handle handle)
{
    SYSTEM_STATUS status = SYSTEMLOCATOR_STATUS_FAILED;
    switch(SO_MOCK_SYSTEMLOCATOR_action())
    {
    case ACTION_SUCCEED:
        status = SYSTEMLOCATOR_STATUS_OK;
        break;
    case ACTION_FAIL:
        status = SYSTEMLOCATOR_STATUS_FAILED;
        break;
    case ACTION_PASS_THROUGH:
        status = SYSTEMLOCATOR_Delete(handle);
        break;
    default:
        break;
    }
    return status;
}

/** Serializes the content of the Locator into the provided buffer.
    This creates an endian safe respresentation of the locator that can be transferred across IPC.
    The data serialized and copied into the buffer will not exceed the size passed in.
    The length of the serialized data copied into the buffer is returned in size.

    This is a BLOCKING method.

 @param[in] handle   - Handle to the locator buffer
 @param[in] buffer   - The buffer for serialized data to be copied to {SIZEPARAM(size) SIZECONST(256)}
 @param[in,out] size - Size of the buffer.  The number of bytes copied to the buffer is returned
 @return SYSTEMLOCATOR_STATUS_OK if successful, otherwise a failure code.
*/
SYSTEM_STATUS SO_SYSTEMLOCATOR_Serialize(   const SYSTEMLOCATOR_Handle handle,
                                            uint8_t* const buffer,
                                            uint32_t* const size)
{
    SYSTEM_STATUS status = SYSTEMLOCATOR_STATUS_FAILED;
    switch(SO_MOCK_SYSTEMLOCATOR_action())
    {
    case ACTION_SUCCEED:
        status = SYSTEMLOCATOR_STATUS_OK;
        break;
    case ACTION_FAIL:
        status = SYSTEMLOCATOR_STATUS_FAILED;
        break;
    case ACTION_PASS_THROUGH:
        status = SYSTEMLOCATOR_Serialize(   handle,
                                            buffer,
                                            size);
        break;
    default:
        break;
    }
    return status;
}

/** De-serializes the content of the serialized locator, creates the locator and returns a
    handle to the locator.
    The length of de-serialized data copied into the locator is returned in bytesRead.

    This is a BLOCKING method.

 @param[in] serializedBuffer - The buffer for serialized data to be copied to {SIZECONST(256)}
 @param[out] *handle         - Handle to the locator buffer {HANDLE}
 @param[out] *bytesRead      - Number of bytes read from the serializedBuffer
 @return SYSTEMLOCATOR_STATUS_OK if successful, otherwise a failure code.
*/

SYSTEM_STATUS SO_SYSTEMLOCATOR_DeSerialize( const uint8_t* const serializedBuffer,
                                            SYSTEMLOCATOR_Handle* const handle,
                                            uint32_t* const bytesReadPtr)
{
    SYSTEM_STATUS status = SYSTEMLOCATOR_STATUS_FAILED;
    switch(SO_MOCK_SYSTEMLOCATOR_action())
    {
    case ACTION_SUCCEED:
        status = SYSTEMLOCATOR_STATUS_OK;
        break;
    case ACTION_FAIL:
        status = SYSTEMLOCATOR_STATUS_FAILED;
        break;
    case ACTION_PASS_THROUGH:
        status = SYSTEMLOCATOR_DeSerialize( serializedBuffer,
                                            handle,
                                            bytesReadPtr);
        break;
    default:
        break;
    }
    return status;
}

/** Returns the size of buffer required to hold a serialised locator

    This is a BLOCKING method

 @param[in] handle - Handle to the locator buffer
 @param[out] size  - Size of the buffer.in bytes required to store a serialised buffer
 @return SYSTEMLOCATOR_STATUS_OK if successful, otherwise a failure code.
*/
SYSTEM_STATUS SO_SYSTEMLOCATOR_GetSerializedSize(   const SYSTEMLOCATOR_Handle handle,
                                                    uint32_t* const size)
{
    SYSTEM_STATUS status = SYSTEMLOCATOR_STATUS_FAILED;
    switch(SO_MOCK_SYSTEMLOCATOR_action())
    {
    case ACTION_SUCCEED:
        *size = 0U;
        status = SYSTEMLOCATOR_STATUS_OK;
        break;
    case ACTION_FAIL:
        status = SYSTEMLOCATOR_STATUS_FAILED;
        break;
    case ACTION_PASS_THROUGH:
        status = SYSTEMLOCATOR_GetSerializedSize(   handle,
                                                    size);
        break;
    default:
        break;
    }
    return status;
}

/** Terminates the system locator.

    This is a NON-BLOCKING method.

 @return SYSTEMLOCATOR_STATUS_OK if successful, otherwise a failure code.
*/
SYSTEM_STATUS SO_SYSTEMLOCATOR_Term(void)
{
    SYSTEM_STATUS status = SYSTEMLOCATOR_STATUS_FAILED;
    switch(SO_MOCK_SYSTEMLOCATOR_action())
    {
    case ACTION_SUCCEED:
        status = SYSTEMLOCATOR_STATUS_OK;
        break;
    case ACTION_FAIL:
        status = SYSTEMLOCATOR_STATUS_FAILED;
        break;
    case ACTION_PASS_THROUGH:
        status = SYSTEMLOCATOR_Term();
        break;
    default:
        break;
    }
    return status;
}

