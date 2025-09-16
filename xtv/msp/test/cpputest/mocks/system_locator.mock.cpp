#include "CppUTestExt/MockSupport.h"
extern "C"
{
    #include "systemlocator.h"

    SYSTEM_STATUS SYSTEMLOCATOR_CreateEmpty(SYSTEMLOCATOR_Protocol protocol,
                                        SYSTEMLOCATOR_Type type,
                                        SYSTEMLOCATOR_Handle *handle)
   {
       return mock().actualCall("SYSTEMLOCATOR_CreateEmpty")
                    .withParameter("protocol",  protocol)
                    .withParameter("type",  type)
                    .withOutputParameter("handle",  handle)
                    .returnUnsignedIntValueOrDefault(0);
   }

   SYSTEM_STATUS SYSTEMLOCATOR_Delete(SYSTEMLOCATOR_Handle handle)
   {
       return mock().actualCall("SYSTEMLOCATOR_Delete")
                    .withParameter("handle",  handle)
                    .returnUnsignedIntValueOrDefault(0);
   }

   SYSTEM_STATUS SYSTEMLOCATOR_SetStringProperty(SYSTEMLOCATOR_Handle handle,
                                              SYSTEMLOCATOR_Propid property_id,
                                              uint8_t *property_value)
   {
       return mock().actualCall("SYSTEMLOCATOR_SetStringProperty")
                    .withParameter("handle",  handle)
                    .withParameter("property_id",  property_id)
                    .returnUnsignedIntValueOrDefault(0);
   }

   SYSTEM_STATUS SYSTEMLOCATOR_GetStringProperty(SYSTEMLOCATOR_Handle handle,
                                               SYSTEMLOCATOR_Propid property_id,
                                               uint32_t max_size,
                                               uint8_t *property_value)
   {
       return mock().actualCall("SYSTEMLOCATOR_GetStringProperty")
                    .withParameter("handle",  handle)
                    .withParameter("property_id",  property_id)
                    .withParameter("max_size",  max_size)
                    .returnUnsignedIntValueOrDefault(0);
   }

}

