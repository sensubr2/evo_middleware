#include "ssfAdapter.h"
#include "configParams.h"
#include "amsDebug.h"

#ifndef TDMB
#include <stdio.h>
#endif

static const unsigned char app_id_desc[] = {0x09,0x08,0xFF,0xFF,0xFF,0xFF,0xFF,0xFF,0xFF,0xFF};
static char certificate[500] =  CERTIFICATE;

AMS_DEBUG_DEFINE_FILE_INFO("ssfAdapter.cpp");
/************************************************
*
************************************************/
SsfAdapter* SsfAdapter::GetInstance()
{
	AMS_DEBUG_DEFINE_FUNC_INFO("SsfAdapter::GetInstance");

	static SsfAdapter ssfAdapter;
	return &ssfAdapter;
}

/************************************************
*
************************************************/
int SsfAdapter::Open(long file_name, int mode,int *file_handle)
{
	AMS_DEBUG_DEFINE_FUNC_INFO("SsfAdapter::Open");

	char name[15];
	sprintf(name, "%ld", file_name); 

	int rc = SsfApi_Open((char*)&app_id_desc, name ,mode , MEDIA_TYPE_ , file_handle);
	if(rc == SSFAPI_OK)
		rc = SsfApi_SetCertificate(*file_handle, certificate);
	AMS_DEBUG_TRACE(("file %d rc = %d\n",file_name,rc ));
	return rc;
}

/************************************************
*
************************************************/
int SsfAdapter::Open(char* file_name, int mode,int *file_handle)
{
	AMS_DEBUG_DEFINE_FUNC_INFO("SsfAdapter::Open");

	int rc = SsfApi_Open((char*)&app_id_desc, file_name ,mode , MEDIA_TYPE_ , file_handle);
	if(rc == SSFAPI_OK)
		rc = SsfApi_SetCertificate(*file_handle, certificate);
	AMS_DEBUG_TRACE(("file %s rc = %d\n",file_name,rc ));
	return rc;
}
/************************************************
*
************************************************/
int SsfAdapter::Seek(int file_handle, int offset, int origin)
{
	AMS_DEBUG_DEFINE_FUNC_INFO("SsfAdapter::Seek");

	return SsfApi_Seek(file_handle, offset, origin);
}

/************************************************
*
************************************************/
int SsfAdapter::Flush(int file_handle)
{
	AMS_DEBUG_DEFINE_FUNC_INFO("SsfAdapter::Flush");

	if( MEDIA_TYPE_ == SSF_FLASH)
	   return SsfApi_Flush(file_handle);
	else 
		return SSFAPI_OK;
}

/************************************************
*
************************************************/
int SsfAdapter::FreeSpace(int file_handle)
{
	AMS_DEBUG_DEFINE_FUNC_INFO("SsfAdapter::FreeSpace");

	int size = 0;

	SsfApi_GetFreeSpace(file_handle, &size);
	AMS_DEBUG_TRACE(("SsfApi_GetFreeSpace = %d\n", size));
	return size;
}

/************************************************
*
************************************************/
int SsfAdapter::Write(int file_handle, char *data, int data_length)
{
	AMS_DEBUG_DEFINE_FUNC_INFO("SsfAdapter::Write");

	int rc = SsfApi_Write(file_handle, data, data_length);
	AMS_DEBUG_TRACE(("SsfApi_write rc = %d\n", rc));
	return rc;
}

/************************************************
*
************************************************/
int SsfAdapter::Read(int file_handle, char *data, int *data_length)
{
	AMS_DEBUG_DEFINE_FUNC_INFO("SsfAdapter::Read");

	int rc = SsfApi_Read(file_handle, data, data_length);
    AMS_DEBUG_TRACE(("SsfApi_Read rc = %d\n", rc));
	return rc;
}

/************************************************
*
************************************************/
int SsfAdapter::Close(int file_handle, int mode)
{
	AMS_DEBUG_DEFINE_FUNC_INFO("SsfAdapter::Close");

	int rc = SsfApi_Close(file_handle, mode);
	AMS_DEBUG_TRACE(("SsfApi_Close rc = %d\n", rc));
	return rc;
}

/************************************************
*
************************************************/
int SsfAdapter::FileSize(int file_handle)
{
	AMS_DEBUG_DEFINE_FUNC_INFO("SsfAdapter::FileSize");

	int size = 0;
	SsfApi_GetFileSize(file_handle, &size);
    AMS_DEBUG_TRACE(("SsfApi_GetFileSize = %d\n", size));
	return size;
}

/************************************************
*
************************************************/
int SsfAdapter::Delete(long name)
{
	AMS_DEBUG_DEFINE_FUNC_INFO("SsfAdapter::Delete");

	char delName[15];
	int rc = 0;

	sprintf(delName, "%ld", name); 
	rc = SsfApi_Delete((char*)&app_id_desc, delName, MEDIA_TYPE_, certificate);
	if( ( SSFAPI_FILE_NOT_FOUND == rc ) || ( SSFAPI_OK ==rc ) )
	{
		AMS_DEBUG_TRACE(("SsfApi_Delete file %d rc = %d\n", name, rc ));
	}
	else
	{
		AMS_DEBUG_ERROR(("SsfApi_Delete file %d rc = %d\n", name, rc ));
	}
	return rc;
}

/************************************************
*
************************************************/
int SsfAdapter::Delete(char* file_name)
{
	AMS_DEBUG_DEFINE_FUNC_INFO("SsfAdapter::Delete");

	int rc = 0;

	rc = SsfApi_Delete((char*)&app_id_desc, file_name, MEDIA_TYPE_, certificate);
	if( ( SSFAPI_FILE_NOT_FOUND == rc ) || ( SSFAPI_OK ==rc ) )
	{
		AMS_DEBUG_TRACE(("SsfApi_Delete file %s rc = %d\n", file_name, rc ));
	}
	else
	{
		AMS_DEBUG_ERROR(("SsfApi_Delete file %s rc = %d\n", file_name, rc ));
	}
	return rc;
}

/************************************************
*
************************************************/
int SsfAdapter::FileProperty(int file_handle, int property_id, int *property_length,unsigned char *property)
{
	AMS_DEBUG_DEFINE_FUNC_INFO("SsfAdapter::FileProperty");

	return SsfApi_GetFileProperty(file_handle, property_id, property_length, property);
}

/************************************************
*
************************************************/
int SsfAdapter::SetForwardMode(int file_handle, int mode, int flags)
{
	AMS_DEBUG_DEFINE_FUNC_INFO("SsfAdapter::SetForwardMode");

	return SsfApi_SetForwardMode(file_handle, mode, flags);
}

/************************************************
*
************************************************/
int SsfAdapter::RequestImmediateForward(long name, int rand_depth)
{
	AMS_DEBUG_DEFINE_FUNC_INFO("SsfAdapter::RequestImmediateForward");

	char filename[15];
	sprintf(filename, "%ld", name);
	AMS_DEBUG_TRACE(("Request forward for file %d\n", name));
	return SsfApi_RequestImmediateForward((char*)&app_id_desc, filename, MEDIA_TYPE_, certificate, rand_depth);
}

/************************************************
*
************************************************/
int SsfAdapter::RegisterNativeClient(int client_id, NP_NATIVE_CLIENT *func, unsigned char usage_group,unsigned short min_name, unsigned short max_name)
{
	AMS_DEBUG_DEFINE_FUNC_INFO("SsfAdapter::RegisterNativeClient");

	return NPRegisterNativeClient(client_id, func, usage_group, min_name, max_name);
}

/************************************************
*
************************************************/
int SsfAdapter::NativeClientGetItem(int client_id, unsigned char usage_group, unsigned short name, int *length, char *data)
{
	AMS_DEBUG_DEFINE_FUNC_INFO("SsfAdapter::NativeClientGetItem");

	return NPNativeClientGetItem(client_id, usage_group, name, length, data);
}

/************************************************
*
************************************************/
#ifndef VERIFIER_WITHOUT_NATIVE_NOTIFICATION_API
int SsfAdapter::RegisterForwardCallback(void* callback, int* handle)
{
	AMS_DEBUG_DEFINE_FUNC_INFO("SsfAdapter::RegisterForwardCallback");

#ifndef FS_GROUP_ID
#define FS_GROUP_ID 0x01
#endif

	NC_NOTIFICATION notification;
	char buf[] = { SSF_NC_GROUP_ID_DESC_TAG, 4, 0x00, 0x00, 0x00, FS_GROUP_ID };
	notification.notify = (CB_PFVOID)callback;
	notification.param1 = buf;
	notification.param2 = sizeof(buf);

	return X_NativeClient_Register( X_NC_SSF_NOTIFICATON_TYPE,
									&notification, 
									0, /*notification_num,  hmm... */
									handle );
}
#endif /* VERIFIER_WITHOUT_NATIVE_NOTIFICATION_API */
