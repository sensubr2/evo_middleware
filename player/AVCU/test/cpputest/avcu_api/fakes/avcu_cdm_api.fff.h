#include "fff.h"
#include <pthread.h>
#include "avcu_common.h"
#include "avcu_cdm_api.h"

FAKE_VALUE_FUNCTION(AVCU_CDM_API_INSTANCE_HANDLE, AVCU_CDM_API_GetInstanceHandleForAvcuSession, uint32_t )


FAKE_VALUE_FUNCTION7(SYSTEM_STATUS, AVCU_CDM_API_CreateDecrypterInstance, AVCU_CDM_API_INSTANCE_HANDLE, const uint8_t *, const uint8_t *, uint32_t, const uint8_t *, uint32_t, AVCU_CDM_API_DECRYPTER_HANDLE *)

FAKE_VALUE_FUNCTION4(SYSTEM_STATUS, AVCU_CDM_API_GenerateKey, AVCU_CDM_API_DECRYPTER_HANDLE, uint8_t, const void *, AVCU_CDM_API_SessionCallback)

FAKE_VALUE_FUNCTION(SYSTEM_STATUS, AVCU_CDM_API_MediaKeyClose, AVCU_CDM_API_DECRYPTER_HANDLE )

FAKE_VALUE_FUNCTION(SYSTEM_STATUS, AVCU_CDM_API_MediaKeyRemove, AVCU_CDM_API_DECRYPTER_HANDLE, const void *, AVCU_CDM_API_SessionCallback )

FAKE_VALUE_FUNCTION2(SYSTEM_STATUS, AVCU_CDM_API_UpdateDecrypterDeviceInstance, AVCU_CDM_API_DECRYPTER_HANDLE, uint32_t)

FAKE_VALUE_FUNCTION7(SYSTEM_STATUS,
                     AVCU_CDM_API_SessionDecrypt,
                     AVCU_CDM_API_DECRYPTER_HANDLE,
                     int,
                     uint8_t *,
                     uint32_t,
                     const uint8_t *,
                     uint32_t,
                     uint8_t *)

FAKE_VALUE_FUNCTION2(SYSTEM_STATUS,
                     AVCU_CDM_API_SessionGetDecryptionParams,
                     AVCU_CDM_API_DECRYPTER_HANDLE,
                     AVCU_CDM_API_SESSION_DECRYPTION_PARAMS *)

FAKE_VALUE_FUNCTION1(AVCU_CDM_API_SessionCallback, AVCU_CDM_Server_Get_SessionCallback, uint32_t );

FAKE_VALUE_FUNCTION1(void * , AVCU_CDM_Server_Get_SessionCallbackData, uint32_t );

FAKE_VALUE_FUNCTION2(SYSTEM_STATUS, AVCU_CDM_API_SetCacheDirectory, AVCU_CDM_API_INSTANCE_HANDLE, SYSTEMLOCATOR_Handle);

FAKE_VALUE_FUNCTION3(SYSTEM_STATUS,
                                AVCU_CDM_API_SetServiceCert,
                                AVCU_CDM_API_INSTANCE_HANDLE,
                                AVCU_CDM_API_DECRYPTER_HANDLE,
                                AVCU_CDM_API_SERVICE_CERT_INFO *);

