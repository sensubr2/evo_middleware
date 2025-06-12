#include "fff.h"

EXTERN_C
#include "avcu_api.h"
#include "avcu_cdm_api.h"
#include "avcu_server_ipc.h"
#include "avcu_ipc_common.h"
#include "avcu_common.h"
#include "avcu_mem.h"
#include "systemstring.h"
END_EXTERN_C

FAKE_VALUE_FUNCTION1(SYSTEM_STATUS,AVCU_CDM_Server_GetInstanceHandleForAvcuSession,uint32_t);

FAKE_VALUE_FUNCTION2(SYSTEM_STATUS,AVCU_CDM_Server_GenerateKeyNonIpc,AVCU_CDM_API_DECRYPTER_HANDLE,
                                                                     AVCU_CDM_API_SessionCallback);

FAKE_VALUE_FUNCTION1(SYSTEM_STATUS,AVCU_CDM_Server_MediaKeyRemoveNonIpc,AVCU_CDM_API_DECRYPTER_HANDLE);

FAKE_VALUE_FUNCTION1(SYSTEM_STATUS,AVCU_CDM_Server_MediaKeyCloseNonIpc,AVCU_CDM_API_DECRYPTER_HANDLE);

FAKE_VALUE_FUNCTION4(SYSTEM_STATUS,AVCU_CDM_Server_CreateDecrypterInstance, AVCU_CDM_API_INSTANCE_HANDLE,
                                                                            const uint8_t *,
                                                                            uint16_t,
                                                                            AVCU_CDM_API_DECRYPTER_HANDLE *);

FAKE_VALUE_FUNCTION2(SYSTEM_STATUS, AVCU_CDM_Server_UpdateDecrypterDeviceInstance, AVCU_CDM_API_DECRYPTER_HANDLE,
                                                                                   uint32_t);

FAKE_VALUE_FUNCTION8(SYSTEM_STATUS, AVCU_CDM_Server_SessionDecrypt, AVCU_CDM_API_DECRYPTER_HANDLE, uint32_t, uint8_t *, uint32_t, uint8_t *, uint32_t, uint8_t *, uint8_t *);

FAKE_VALUE_FUNCTION2(SYSTEM_STATUS, AVCU_CDM_Server_SessionGetDecryptionParams, AVCU_CDM_API_DECRYPTER_HANDLE, AVCU_CDM_API_SESSION_DECRYPTION_PARAMS *);

FAKE_VALUE_FUNCTION2(SYSTEM_STATUS, AVCU_CDM_Server_SetCacheDirectory, AVCU_CDM_API_INSTANCE_HANDLE, SYSTEMLOCATOR_Handle);
