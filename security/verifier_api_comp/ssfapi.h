#ifndef SSFAPI_H
#define SSFAPI_H

#ifdef __cplusplus
extern "C" {
#endif

/* Generic file system API*/
#ifdef PHASE4_API_SUPPORT
int SsfApi_Open(                    char *file_name, int mode, int media_type, int *file_handle);
#else
int SsfApi_Open(char *app_ids_desc, char *file_name, int mode, int media_type, int *file_handle);
#endif
int SsfApi_SetCertificate		(int file_handle, void *certificate);
int SsfApi_SetEncryptionKey		(int file_handle, char *encryption_key, int encryption_key_length);
int SsfApi_Seek					(int file_handle, int offset, int origin);
int SsfApi_Tell					(int file_handle, int *offset);
int SsfApi_Write				(int file_handle, char *data, int data_length);
int SsfApi_Read					(int file_handle, char *data, int *data_length);
int SsfApi_Cut					(int file_handle, int data_length);
int SsfApi_Flush				(int file_handle);
int SsfApi_Close				(int file_handle, int mode);
int SsfApi_GetFileSize			(int file_handle, int *size);
#ifdef PHASE4_API_SUPPORT
int SsfApi_Delete (                    char *name, int media_type, void *certificate);
#else
int SsfApi_Delete (char *app_ids_desc, char *name, int media_type, void *certificate);
#endif
int SsfApi_GetFileProperty		(int file_handle, int property_id, int *property_length,unsigned char *property);

/* Secure media API extensions */
int SsfApi_OverrideStoreParams	(int file_handle, char *descriptor);
int SsfApi_GetFreeSpace			(int file_handle, int *size);

/*	Secure forward API extensions */
int SsfApi_OverrideForwardParams(int file_handle, char *descriptor);
int SsfApi_SetForwardMode		(int file_handle, int mode, int flags);

#ifdef PHASE4_API_SUPPORT
int SsfApi_GetForwardStatus(                          char *name, int media_type, void *certificate, int *status);
int SsfApi_RequestImmediateForward(                   char *name, int media_type, void *certificate, int rand_depth);
int SsfApi_GetFilePropertyEx       (char *name, int media_type, void *certificate,  int property_id, int *property_length, unsigned char *property);
#else
int SsfApi_GetForwardStatus		  (char *app_id_desc, char *name, int media_type, void *certificate, int *status);
int	SsfApi_RequestImmediateForward(char *app_id_desc, char *name, int media_type, void *certificate, int rand_depth);
int SsfApi_GetFilePropertyEx       (char *app_id_desc, char *name, int media_type, void *certificate,  int property_id, int *property_length, unsigned char *property);
#endif

/* SSFAPI Return Values */
enum{
	SSFAPI_OK,
	SSFAPI_MEDIA_IS_NOT_SUPPORTED,
	SSFAPI_OUT_OF_RESOURCES,
 	SSFAPI_BAD_CERTIFICATE,
	SSFAPI_INVALID_ENCRYPTION_KEY,
	SSFAPI_INSUFFICIENT_RIGHTS,
	SSFAPI_FILE_ALREADY_EXISTS,
	SSFAPI_FILE_IS_ALREADY_OPENED,
	SSFAPI_FILE_NOT_FOUND,
	SSFAPI_BAD_ARGUMENT,
	SSFAPI_ERROR,
	SSFAPI_MEDIA_BUSY
};

#ifdef __cplusplus
}
#endif

#endif /* SSFAPI_H */


