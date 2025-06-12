
#include "avcu_cdm_server.cpp"

void CallPrivate_AVCU_CDM_Server_InstanceCallback(CdmInstance *cdmInstanceObject,
                                             SYSTEM_EXCEPTION_Type exception,
                                             SYSTEMOBJECT_HANDLE objectHandle,
                                             void *priv)
{
    return AVCU_CDM_Server_InstanceCallback(cdmInstanceObject, exception, objectHandle, priv);
}
