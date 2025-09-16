#include "ms_vgc_drm_content.h"
#include "vgc_drm.h"

#include <cstdio>
#include <semaphore.h>

sem_t g_sem;

void StartSync()
{
    sem_wait(&g_sem);
}

void EndSync()
{
    sem_post(&g_sem);
}


VGC_DRM_STATUS ClientNotify (
    VGC_DRM_HANDLE obj_handle)
{
    printf ("ClientNotify\n");
    EndSync();
    return VGC_DRM_STATUS_OK;
}


VGC_DRM_STATUS OperationNotify (
    VGC_DRM_HANDLE obj_handle,
    uint32_t operation_id, 
    uint32_t op_status, 
    uint32_t cookie)
{
    printf ("OperationNotify\n");
    EndSync();
    return VGC_DRM_STATUS_OK;
}


void print_operation_params(VGC_DRM_CONTENT_OPERATION_PARAMS *params)
{
    printf("VGC_DRM_CONTENT_OPERATION_PARAMS params:\n"
	   "\tnum_op_required=%d\n", 
	   params->num_op_required);
}

void print_driver_params(VGC_DRM_CONTENT_DRIVERS_PARAMS *params)
{
    printf("VGC_DRM_CONTENT_DRIVERS_PARAMS params:\n"
	   "\talignmentd=%d\n"
	   "\tinplace_supported=%s\n", 
	   params->alignment,
	   (params->inplace_supported)? "VGC_YES":"VGC_NO");
}


int main(int argc, char *argv[])
{
    VGC_DRM_HANDLE handle; 
    uint32_t i;
    char *sub_license_index = "EREZ";
    uint8_t src_buff[] = {0x00, 0x00, 0x00, 0x00};
    uint8_t dest_buff[] = {0x01, 0x02, 0x03, 0x04};
    VGC_DRM_CONTENT_DRIVERS_PARAMS driver_params;
    VGC_DRM_CONTENT_OPERATION_PARAMS op_params;

    sem_init(&g_sem, 0, 0);


    VGC_DRM_CONTENT_Init();
    VGC_DRM_CONTENT_CreateObject(&handle);

    for(i=0; i< sizeof(src_buff); ++i)
    {
	printf("%x\t", dest_buff[i]);
    }
    printf("\n");


    printf("handle=%d, p_op_params=%p, p_drv_params=%p\n", 
	   handle,
	   &op_params,
	   &driver_params);

    
    VGC_DRM_CONTENT_GetDrmParameters(handle, &driver_params, &op_params);
    print_driver_params(&driver_params);
    print_operation_params(&op_params);

    VGC_DRM_CONTENT_SetLicenseInfo(handle, (uint8_t*)sub_license_index, 0x4);
    VGC_DRM_CONTENT_SetOperationNotify(handle, OperationNotify);

    VGC_DRM_SetObjectClientNotify(handle, ClientNotify);
    VGC_DRM_SetObjectClientData(handle, 0xC0FEE);

    VGC_DRM_CONTENT_Prepare(handle);
    StartSync();

   VGC_DRM_CONTENT_ProcessChunk(handle, src_buff, NULL, dest_buff, sizeof(src_buff), 0x0);
    StartSync();

    for(i=0; i<sizeof(src_buff); ++i)
    {
	printf("%x\t", dest_buff[i]);
    }
    printf("\n");


    VGC_DRM_CONTENT_Term();

    sem_destroy(&g_sem);
    return 0;
}
