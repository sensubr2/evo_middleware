
extern "C"
{
#include "ms_vgc_drm_content.h"
#include "ms_vgc_drm.h"
}
#include "../inc/drm_sim_server.hpp"

#ifndef OUT
#define OUT
#endif


extern "C"
{
    VGC_DRM_STATUS VGC_DRM_CONTENT_Init ( void )
    {
	DRM_SERVER::Init();
	return VGC_DRM_STATUS_OK;
    }
    
    VGC_DRM_STATUS VGC_DRM_CONTENT_Term ( void )
    {
	DRM_SERVER::Term();
	return VGC_DRM_STATUS_OK;
    }
    
    VGC_DRM_STATUS VGC_DRM_CONTENT_CreateObject ( OUT VGC_DRM_HANDLE *obj_handle )
    {
	bool res = DRM_SERVER::GetInstance().CreateObject(obj_handle);
	if (true == res)
	    return VGC_DRM_STATUS_OK;
	else
	    return VGC_DRM_STATUS_FAIL;
    }
    
    VGC_DRM_STATUS VGC_DRM_CONTENT_DestroyObject (
	VGC_DRM_HANDLE obj_handle )
    {
	bool res = DRM_SERVER::GetInstance().DestroyObject(obj_handle);
	if (true == res)
	    return VGC_DRM_STATUS_OK;
	else
	    return VGC_DRM_STATUS_FAIL;
    }
    
    VGC_DRM_STATUS VGC_DRM_CONTENT_SetOperationNotify (
	VGC_DRM_HANDLE obj_handle, 
	VGC_DRM_CONTENT_OperationNotify* pNotify )
    {
	bool res = DRM_SERVER::GetInstance().SetOperationCallbcack(obj_handle, pNotify);
	if (true == res)
	    return VGC_DRM_STATUS_OK;
	else
	    return VGC_DRM_STATUS_FAIL;	
    }
    
    VGC_DRM_STATUS VGC_DRM_CONTENT_AssignLicenseByIdentifier (
	VGC_DRM_HANDLE obj_handle, 
	const uint8_t *lic_identifier, 
	uint32_t length)
    {
	bool res = DRM_SERVER::GetInstance().AssignLicenseByIdentifier(
	    obj_handle, 
	    lic_identifier,
	    length);
	if (true == res)
	    return VGC_DRM_STATUS_OK;
	else
	    return VGC_DRM_STATUS_FAIL;		
    }
    
    VGC_DRM_STATUS VGC_DRM_CONTENT_Prepare (
	VGC_DRM_HANDLE obj_handle)
    {
	bool res = DRM_SERVER::GetInstance().Prepare(obj_handle);
	if (true == res)
	    return VGC_DRM_STATUS_OK;
	else
	    return VGC_DRM_STATUS_FAIL;	
    }

    VGC_DRM_STATUS VGC_DRM_CONTENT_Free(
	VGC_DRM_HANDLE obj_handle)
    {
	bool res = DRM_SERVER::GetInstance().Free(obj_handle);
	if (true == res)
	    return VGC_DRM_STATUS_OK;
	else
	    return VGC_DRM_STATUS_FAIL;	
    }
    
    VGC_DRM_STATUS VGC_DRM_CONTENT_GetStatus (
	VGC_DRM_HANDLE obj_handle, 
	OUT uint32_t *status_flags, 
	OUT uint32_t *reserved )
    {
	bool res = DRM_SERVER::GetInstance().GetStatus(
	    obj_handle,
	    status_flags, 
	    reserved);
	if (true == res)
	    return VGC_DRM_STATUS_OK;
	else
	    return VGC_DRM_STATUS_FAIL;		
    }
    
    VGC_DRM_STATUS VGC_DRM_CONTENT_GetLicenseInfo(
	VGC_DRM_HANDLE obj_handle, 
	uint8_t* index, 
	uint32_t *length)
    {
	bool res = DRM_SERVER::GetInstance().GetSublicenseIndex(
	    obj_handle,
	    index,
	    length);
	if (true == res)
	    return VGC_DRM_STATUS_OK;
	else
	    return VGC_DRM_STATUS_FAIL;	
    }
    
    VGC_DRM_STATUS VGC_DRM_CONTENT_SetLicenseInfo(
	VGC_DRM_HANDLE obj_handle, 
	const uint8_t *index, 
	uint32_t length)
    {
	bool res = DRM_SERVER::GetInstance().SetSublicenseIndex(
	    obj_handle,
	    (uint8_t *)index,
	    length);
	if (true == res)
	    return VGC_DRM_STATUS_OK;
	else
	    return VGC_DRM_STATUS_FAIL;	
    }
    
    
    VGC_DRM_STATUS VGC_DRM_CONTENT_GetDrmParameters(
	VGC_DRM_HANDLE obj_handle, 
	VGC_DRM_CONTENT_DRIVERS_PARAMS* p_drv_params, 
	VGC_DRM_CONTENT_OPERATION_PARAMS* p_op_params)
    {
	DRM_SERVER::GetInstance().GetCryptoParameters(obj_handle, p_drv_params, p_op_params);
	return VGC_DRM_STATUS_OK;
    }
    
    VGC_DRM_STATUS VGC_DRM_CONTENT_ProcessChunk(
	VGC_DRM_HANDLE obj_handle, 
	const uint8_t* src, 
	uint8_t* inter, 
	uint8_t* dest, 
	uint32_t length, 
	uint32_t cookie,
	uint8_t* iv)
    {
	DRM_SERVER::GetInstance().Operate(obj_handle, src, inter, dest, length, cookie);
	return VGC_DRM_STATUS_OK;
    }

    VGC_DRM_STATUS VGC_DRM_SetObjectClientNotify (VGC_DRM_HANDLE obj_handle, VGC_DRM_ClientNotify *pNotify )
    {
	DRM_SERVER::GetInstance().SetNotifyCallback(obj_handle, pNotify);	
	return VGC_DRM_STATUS_OK;	
    }

    VGC_DRM_STATUS VGC_DRM_SetObjectClientData ( VGC_DRM_HANDLE obj_handle, uint32_t value )
    {
	DRM_SERVER::GetInstance().SetUserData(obj_handle, value);	
	return VGC_DRM_STATUS_OK;		
    }


    VGC_DRM_STATUS VGC_DRM_GetObjectClientData ( VGC_DRM_HANDLE obj_handle, uint32_t *value )
    {
	DRM_SERVER::GetInstance().GetUserData(obj_handle, value);	
	return VGC_DRM_STATUS_OK;	
    }    

    VGC_DRM_STATUS VGC_DRM_CONTENT_SetChunksProperties(
	VGC_DRM_HANDLE obj_handle, 
	VGC_DRM_CONTENT_CHUNKS_PARAMS* params)
    {
	bool res = DRM_SERVER::GetInstance().SetChunksProperties(
	    obj_handle,
	    params);
        if (true == res)
            return VGC_DRM_STATUS_OK;
        else
            return VGC_DRM_STATUS_FAIL;
    }


}
