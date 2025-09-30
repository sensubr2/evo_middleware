#ifndef SSFAPI_H
#define SSFAPI_H

/* Generic file system API*/
int SsfApi_Open					(char *app_id_desc, char *file_name, int mode, int media_type, int *file_handle);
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
int SsfApi_Delete               (char *app_id_desc, char *name, int media_type, void *certificate);

/* Secure media API extensions */
int SsfApi_OverrideStoreParams	(int file_handle, char *descriptor);
int SsfApi_GetFreeSpace			(int file_handle, int *size);

/*	Secure forward API extensions */
int SsfApi_OverrideForwardParams(int file_handle, char *descriptor);
int SsfApi_SetForwardMode		(int file_handle, int mode, int flags);
int SsfApi_GetForwardStatus		  (char *app_id_desc, char *name, int media_type, void *certificate, int *status);
int	SsfApi_RequestImmediateForward(char *app_id_desc, char *name, int media_type, void *certificate, int rand_depth);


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
	SSFAPI_ERROR
};

#endif /* SSFAPI_H */


