
#include "avcu_cdm_server.h"
#include "avcu_cdm_decrypter.hpp"

using namespace CDMCPP;

void CallPrivate_AVCU_CDM_Server_InstanceCallback(CdmInstance *cdmInstanceObject,
                                             SYSTEM_EXCEPTION_Type exception,
                                             SYSTEMOBJECT_HANDLE objectHandle,
                                             void *priv);
