#include "CppUTestExt/MockSupport.h"
#include <stdint.h>
extern "C" {
#include "systemobject.h"
}

SYSTEM_STATUS SYSTEMOBJECT_Deserialise(uint8_t* sys_object_buffer,
                                       SYSTEMOBJECT_HANDLE *sys_object_handle,
                                       uint32_t *size)
{
    mock().actualCall("SYSTEMOBJECT_Deserialise");

    *sys_object_handle = ~SYSTEMOBJECT_HANDLE_INVALID;

    return mock().returnIntValueOrDefault(SYSTEMOBJECT_STATUS_OK);
}

