#include "fff.h"
#include "vgc_drm_content.h"

FAKE_VALUE_FUNCTION0(VGC_DRM_STATUS, VGC_DRM_CONTENT_Init);
FAKE_VALUE_FUNCTION0(VGC_DRM_STATUS, VGC_DRM_CONTENT_Term);
FAKE_VALUE_FUNCTION1(VGC_DRM_STATUS, VGC_DRM_CONTENT_CreateObject, VGC_DRM_HANDLE *);
FAKE_VALUE_FUNCTION2(VGC_DRM_STATUS, VGC_DRM_CONTENT_SetOperationNotify, VGC_DRM_HANDLE, VGC_DRM_CONTENT_OperationNotify *);
FAKE_VALUE_FUNCTION2(VGC_DRM_STATUS, VGC_DRM_CONTENT_SetOperation, VGC_DRM_HANDLE, int32_t);
FAKE_VALUE_FUNCTION3(VGC_DRM_STATUS, VGC_DRM_CONTENT_AssignLicenseByIdentifier, VGC_DRM_HANDLE, const uint8_t *, uint32_t);
FAKE_VALUE_FUNCTION1(VGC_DRM_STATUS, VGC_DRM_CONTENT_Prepare, VGC_DRM_HANDLE);
FAKE_VALUE_FUNCTION3(VGC_DRM_STATUS, VGC_DRM_CONTENT_GetStatus, VGC_DRM_HANDLE, uint32_t *, uint32_t *);
FAKE_VALUE_FUNCTION3(VGC_DRM_STATUS, VGC_DRM_CONTENT_GetDrmParameters, VGC_DRM_HANDLE, VGC_DRM_CONTENT_DRIVERS_PARAMS *, VGC_DRM_CONTENT_OPERATION_PARAMS *);
FAKE_VALUE_FUNCTION1(VGC_DRM_STATUS, VGC_DRM_CONTENT_Free, VGC_DRM_HANDLE);
FAKE_VALUE_FUNCTION1(VGC_DRM_STATUS, VGC_DRM_CONTENT_DestroyObject, VGC_DRM_HANDLE);
FAKE_VALUE_FUNCTION3(VGC_DRM_STATUS, VGC_DRM_CONTENT_SetLicenseInfo, VGC_DRM_HANDLE, const uint8_t *, uint32_t);
FAKE_VALUE_FUNCTION7(VGC_DRM_STATUS, VGC_DRM_CONTENT_ProcessChunk, VGC_DRM_HANDLE, const uint8_t*, uint8_t*, uint8_t*, uint32_t, uint32_t, uint8_t*);


#define DEFAULT_VGC_DRM_HANDLE 0x12345678

VGC_DRM_STATUS VGC_DRM_CONTENT_CreateObject_Successfully(VGC_DRM_HANDLE *);
VGC_DRM_STATUS VGC_DRM_CONTENT_SetOperationNotify_Successfully(VGC_DRM_HANDLE handle, VGC_DRM_CONTENT_OperationNotify * operationNotifyCallback);
VGC_DRM_STATUS VGC_DRM_CONTENT_Prepare_Successfully(VGC_DRM_HANDLE);
VGC_DRM_STATUS VGC_DRM_CONTENT_Prepare_Unsuccessfully(VGC_DRM_HANDLE);
VGC_DRM_STATUS VGC_DRM_CONTENT_Free_Successfully(VGC_DRM_HANDLE);
VGC_DRM_STATUS VGC_DRM_CONTENT_GetDrmParameters_Default(VGC_DRM_HANDLE obj_handle, VGC_DRM_CONTENT_DRIVERS_PARAMS* p_drv_params, VGC_DRM_CONTENT_OPERATION_PARAMS* p_op_params);
VGC_DRM_STATUS VGC_DRM_CONTENT_ProcessChunk_Successfully(VGC_DRM_HANDLE  handle, 
                                                         const uint8_t  *src, 
                                                         uint8_t        *intermediate, 
                                                         uint8_t        *dest, 
                                                         uint32_t        length, 
                                                         uint32_t        cookie, 
                                                         uint8_t        *iv);
VGC_DRM_STATUS VGC_DRM_CONTENT_ProcessChunk_OpStatusFailed(VGC_DRM_HANDLE  handle, 
                                                           const uint8_t  *src, 
                                                           uint8_t        *intermediate, 
                                                           uint8_t        *dest, 
                                                           uint32_t        length, 
                                                           uint32_t        cookie, 
                                                           uint8_t        *iv);

