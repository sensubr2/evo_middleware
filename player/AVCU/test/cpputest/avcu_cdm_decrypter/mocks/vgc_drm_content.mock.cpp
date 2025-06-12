#include "CppUTestExt/MockSupport.h"
#include <stdint.h>
extern "C" {
#include "vgc_drm_content.h"
}

VGC_DRM_STATUS VGC_DRM_CONTENT_SetChunksProperties(VGC_DRM_HANDLE obj_handle, VGC_DRM_CONTENT_CHUNKS_PARAMS* params)
{
    mock().actualCall("VGC_DRM_CONTENT_SetChunksProperties")
          .withParameter("chunk_flags", params->chunk_flags)
          .withParameter("src_device_instance", params->src_device_instance)
          .withParameter("dest_device_instance", params->dest_device_instance)
          .withParameter("valid_mask", params->valid_mask);

    return VGC_DRM_STATUS_OK;
}

VGC_DRM_STATUS VGC_DRM_CONTENT_SetLicenseInfoByType(VGC_DRM_HANDLE obj_handle,
                                                    uint8_t info_type,
                                                    const uint8_t **info_body_list,
                                                    const uint32_t *length_list,
                                                    const uint32_t num_list_items)
{
    // This unfortunately doesn't verify that the contents of the arrays
    // pointed to by the elements of info_body_list are correct, but that
    // shouldn't matter as it's just a pointer being passed through from
    // CdmVGCDRMSession to VGC anyway.
    mock().actualCall("VGC_DRM_CONTENT_SetLicenseInfoByType")
          .withParameter("info_type", info_type)
          .withMemoryBufferParameter("info_body_list", (const unsigned char *) info_body_list, num_list_items * sizeof(uint8_t *))
          .withMemoryBufferParameter("length_list", (const unsigned char *) length_list, num_list_items * sizeof(uint32_t))
          .withParameter("num_list_items", num_list_items);

	return VGC_DRM_STATUS_OK;
}
