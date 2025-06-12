#include "CppUTestExt/MockSupport.h"
#include <stdint.h>
extern "C" {
#include "systemobject.h"
}

SYSTEM_STATUS SYSTEMOBJECT_Create(SYSTEMOBJECT_TYPE sys_object_type,
                                  SYSTEMOBJECT_HANDLE *sys_object_handle)
{
    mock().actualCall("SYSTEMOBJECT_Create").withParameter("type", sys_object_type);;

    return mock().returnIntValueOrDefault(SYSTEMOBJECT_STATUS_OK);
}

SYSTEM_STATUS SYSTEMOBJECT_SetByteArray(SYSTEMOBJECT_HANDLE sys_object_handle,
                                        SYSTEMOBJECT_PROPID property_id,
                                        const uint8_t *byte_array,
                                        uint32_t num_bytes)
{
    mock().actualCall("SYSTEMOBJECT_SetByteArray").withParameter("property", property_id);

    return mock().returnIntValueOrDefault(SYSTEMOBJECT_STATUS_OK);
}

SYSTEM_STATUS SYSTEMOBJECT_Delete(SYSTEMOBJECT_HANDLE sys_object_handle)
{
    mock().actualCall("SYSTEMOBJECT_Delete");

    return mock().returnIntValueOrDefault(SYSTEMOBJECT_STATUS_OK);
}
