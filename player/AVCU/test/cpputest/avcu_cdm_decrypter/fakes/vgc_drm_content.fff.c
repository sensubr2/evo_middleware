#include "vgc_drm_content.fff.h"
#define GENERATE_FAKES 1
#include "vgc_drm_content.fff.h"

static VGC_DRM_CONTENT_OperationNotify * contentOperationNotifyCallback;

VGC_DRM_STATUS VGC_DRM_CONTENT_CreateObject_Successfully(VGC_DRM_HANDLE * handle)
{
	VGC_DRM_STATUS status = VGC_DRM_STATUS_OUT_OF_RESOURCES;
	if (handle != NULL)
	{
		*handle = DEFAULT_VGC_DRM_HANDLE;
		status = VGC_DRM_STATUS_OK;
	}
	return status;
}

VGC_DRM_STATUS VGC_DRM_CONTENT_SetOperationNotify_Successfully(VGC_DRM_HANDLE handle, VGC_DRM_CONTENT_OperationNotify * callback)
{
	VGC_DRM_STATUS status;

	if (handle == DEFAULT_VGC_DRM_HANDLE)
	{
		contentOperationNotifyCallback = callback;
		status =  VGC_DRM_STATUS_OK;
	}
	else
	{
		status = VGC_DRM_STATUS_OBJECT_NOT_FOUND;
	}
	return status;
}

VGC_DRM_STATUS VGC_DRM_CONTENT_Prepare_Successfully(VGC_DRM_HANDLE handle)
{
	VGC_DRM_STATUS status;

	if (handle == DEFAULT_VGC_DRM_HANDLE)
	{
		if (contentOperationNotifyCallback != NULL)
		{
			contentOperationNotifyCallback(handle, VGC_DRM_CONTENT_OPERATION_ID_PREPARE, VGC_DRM_CONTENT_OPERATION_STATUS_OK, 0, 0, NULL);
			status = VGC_DRM_STATUS_OK;
		}
		else
		{
			status = VGC_DRM_STATUS_FAIL;
		}
	}
	else
	{
		status = VGC_DRM_STATUS_OBJECT_NOT_FOUND;
	}
	return status;
}

VGC_DRM_STATUS VGC_DRM_CONTENT_Prepare_Unsuccessfully(VGC_DRM_HANDLE handle)
{
	VGC_DRM_STATUS status;

	if (handle == DEFAULT_VGC_DRM_HANDLE)
	{
		if (contentOperationNotifyCallback != NULL)
		{
			contentOperationNotifyCallback(handle, VGC_DRM_CONTENT_OPERATION_ID_PREPARE, VGC_DRM_CONTENT_OPERATION_STATUS_FAILED, 0, 0, NULL);
			status = VGC_DRM_STATUS_OK;
		}
		else
		{
			status = VGC_DRM_STATUS_FAIL;
		}
	}
	else
	{
		status = VGC_DRM_STATUS_OBJECT_NOT_FOUND;
	}
	return status;
}

VGC_DRM_STATUS VGC_DRM_CONTENT_Free_Successfully(VGC_DRM_HANDLE handle)
{
	VGC_DRM_STATUS status;

	if (handle == DEFAULT_VGC_DRM_HANDLE)
	{
		if (contentOperationNotifyCallback != NULL)
		{
			contentOperationNotifyCallback(handle, VGC_DRM_CONTENT_OPERATION_ID_FREE, VGC_DRM_CONTENT_OPERATION_STATUS_OK, 0, 0, NULL);
			status = VGC_DRM_STATUS_OK;
		}
		else
		{
			status = VGC_DRM_STATUS_FAIL;
		}
	}
	else
	{
		status = VGC_DRM_STATUS_OBJECT_NOT_FOUND;
	}
	return status;
}

static VGC_DRM_CONTENT_DRIVERS_PARAMS default_drv_params =
{
	.inplace_supported = VGC_YES,
	.data_size_min = 32,
	.data_size_max = 0xffffffff,
	.data_size_granularity = 32,
	.alignment = 32
};

static VGC_DRM_CONTENT_OPERATION_PARAMS default_op_params =
{
	.num_op_required = 1,
	.required_params = VGC_DRM_CONTENT_CHUNK_REQ_PARAMS_MASK_POLARITY |
	                   VGC_DRM_CONTENT_CHUNK_REQ_PARAMS_MASK_FLAGS |
	                   VGC_DRM_CONTENT_CHUNK_REQ_PARAMS_MASK_IV,
	.license_info_type = VGC_DRM_CONTENT_LIC_INFO_TYPE_URI |
	                     VGC_DRM_CONTENT_LIC_INFO_TYPE_HLS_KEY_TAG |
	                     VGC_DRM_CONTENT_LIC_INFO_TYPE_PSSH_KEYID,
	.iv_length = 16,
	.padding_enabled = VGC_YES
};

static uint8_t default_next_iv[] = { 15, 14, 13, 12, 11, 10, 9, 8, 7, 6, 5, 4, 3, 2, 1, 0 };

VGC_DRM_STATUS VGC_DRM_CONTENT_GetDrmParameters_Default(VGC_DRM_HANDLE handle,
	                                                    VGC_DRM_CONTENT_DRIVERS_PARAMS* p_drv_params,
	                                                    VGC_DRM_CONTENT_OPERATION_PARAMS* p_op_params)
{
	VGC_DRM_STATUS status;

	if (handle == DEFAULT_VGC_DRM_HANDLE)
	{
		if (p_drv_params == NULL || p_op_params == NULL)
		{
			status = VGC_DRM_STATUS_INVALID_REQUEST;
		}
		else
		{
			*p_drv_params = default_drv_params;
			*p_op_params = default_op_params;
			status = VGC_DRM_STATUS_OK;
		}
	}
	else
	{
		status = VGC_DRM_STATUS_OBJECT_NOT_FOUND;
	}
	return status;
}

VGC_DRM_STATUS VGC_DRM_CONTENT_ProcessChunk_Successfully(VGC_DRM_HANDLE  handle, 
                                                         const uint8_t  *src, 
                                                         uint8_t        *intermediate, 
                                                         uint8_t        *dest, 
                                                         uint32_t        length, 
                                                         uint32_t        cookie, 
                                                         uint8_t        *iv)
{
    VGC_DRM_STATUS status;

    if (handle == DEFAULT_VGC_DRM_HANDLE)
    {
        if (contentOperationNotifyCallback != NULL)
        {
            contentOperationNotifyCallback(handle,
                                           VGC_DRM_CONTENT_OPERATION_ID_PROCESS_CHUNK,
                                           VGC_DRM_CONTENT_OPERATION_STATUS_OK,
                                           cookie,
                                           length,
                                           default_next_iv);
            status = VGC_DRM_STATUS_OK;
        }
        else
        {
            status = VGC_DRM_STATUS_FAIL;
        }
    }
    else
    {
        status = VGC_DRM_STATUS_OBJECT_NOT_FOUND;
    }
    return status;
}

VGC_DRM_STATUS VGC_DRM_CONTENT_ProcessChunk_OpStatusFailed(VGC_DRM_HANDLE  handle, 
                                                           const uint8_t  *src, 
                                                           uint8_t        *intermediate, 
                                                           uint8_t        *dest, 
                                                           uint32_t        length, 
                                                           uint32_t        cookie, 
                                                           uint8_t        *iv)
{
    VGC_DRM_STATUS status;

    if (handle == DEFAULT_VGC_DRM_HANDLE)
    {
        if (contentOperationNotifyCallback != NULL)
        {
            contentOperationNotifyCallback(handle,
                                           VGC_DRM_CONTENT_OPERATION_ID_PROCESS_CHUNK,
                                           VGC_DRM_CONTENT_OPERATION_STATUS_FAILED,
                                           cookie,
                                           length,
                                           default_next_iv);
            status = VGC_DRM_STATUS_OK;
        }
        else
        {
            status = VGC_DRM_STATUS_FAIL;
        }
    }
    else
    {
        status = VGC_DRM_STATUS_OBJECT_NOT_FOUND;
    }
    return status;
}
