#include "CppUTestExt/MockSupport.h"
extern "C"
{
  #include "systemlocator.h"
}

SYSTEM_STATUS SYSTEMLOCATOR_GetStringProperty(SYSTEMLOCATOR_Handle handle,
        SYSTEMLOCATOR_Propid property_id,
        uint32_t max_size,
        uint8_t *property_value)
{
    return mock().actualCall("SYSTEMLOCATOR_GetStringProperty")
        .withParameter("handle", handle)
        .withParameter("property_id", property_id)
        .withParameter("max_size",  max_size)
        .withOutputParameter("property_value", property_value)
        .returnUnsignedIntValueOrDefault(SYSTEMLOCATOR_STATUS_OK);
}
