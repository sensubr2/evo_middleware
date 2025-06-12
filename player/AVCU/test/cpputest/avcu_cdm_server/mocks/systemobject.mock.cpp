#include "CppUTestExt/MockSupport.h"
#include <stdint.h>
extern "C" {
#include "systemobject.h"
}

SYSTEM_STATUS SYSTEMOBJECT_GetSize(SYSTEMOBJECT_HANDLE sys_object_handle, uint32_t *sys_object_size)
{
    mock().actualCall("SYSTEMOBJECT_GetSize");

    *sys_object_size = 0u;

    return mock().returnIntValueOrDefault(SYSTEMOBJECT_STATUS_OK);
}

SYSTEM_STATUS SYSTEMOBJECT_Serialise(SYSTEMOBJECT_HANDLE sys_object_handle,
                                     uint8_t *sys_object_buffer,
                                     uint32_t *size)
{
    mock().actualCall("SYSTEMOBJECT_Serialise");

    return mock().returnIntValueOrDefault(SYSTEMOBJECT_STATUS_OK);
}
