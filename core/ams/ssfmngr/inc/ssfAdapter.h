#ifndef SSF_ADAPTER_H
#define SSF_ADAPTER_H

extern "C"{
    #include "configParams.h"
	#include "ssfapi.h"
	#include "ssftypes.h"
	#include "dvernpnc.h"
#ifndef VERIFIER_WITHOUT_NATIVE_NOTIFICATION_API
#ifdef SSF_60_API
    #include "n3t060.h"
#else
	#include "n3t054.h"
#endif	
	#include "n3t009.h"
	#include "ssfnc.h"
#endif /* VERIFIER_WITHOUT_NATIVE_NOTIFICATION_API */
}
#define IVGSSF		0x02

class SsfAdapter{
public:
	static SsfAdapter*  GetInstance();
	int Open(long file_name, int mode, int *file_handle);
	int Open(char* file_name, int mode, int *file_handle);
	int Seek(int file_handle, int offset, int origin);
	int FreeSpace(int file_handle);
	int Write(int file_handle, char *data, int data_length);
	int Read(int file_handle, char *data, int *data_length);
	int Close(int file_handle, int mode);
	int FileSize(int file_handle);
	int Delete(long name);
	int Delete(char* file_name);
	int Flush(int file_handle);
	int FileProperty(int file_handle, int property_id, int *property_length,unsigned char *property);
	int SetForwardMode(int file_handle, int mode, int flags);
	int RequestImmediateForward(long name, int rand_depth);
	int RegisterNativeClient ( int client_id, NP_NATIVE_CLIENT *func, unsigned char usage_group,unsigned short min_name, unsigned short max_name );
	int NativeClientGetItem (int client_id, unsigned char usage_group, unsigned short name, int *length, char *data);
	long GetCardId();
#ifndef VERIFIER_WITHOUT_NATIVE_NOTIFICATION_API
	int RegisterForwardCallback(void* callback, int* handle);
#endif /* VERIFIER_WITHOUT_NATIVE_NOTIFICATION_API */

private:
	SsfAdapter(){}
};


#endif

