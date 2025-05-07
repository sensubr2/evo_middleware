#include "stdafx.h"
#define __wtypes_h__

#include <SsfMngr/inc/ssfAdapter.h>
#include <SsfMngr/inc/VerifierAdapter.h>

BMOCK_METHOD(int,SsfAdapter,Open,3,(IN(long, file_name), IN(int, mode),OUT(int *, file_handle)))
BMOCK_METHOD(int,SsfAdapter,Open,3,(IN(char *, file_name), IN(int, mode),OUT(int *, file_handle)))
BMOCK_METHOD(int,SsfAdapter,FreeSpace,1,(IN(int, file_handle)))
BMOCK_METHOD(int,SsfAdapter,Write,3,(IN(int, file_handle),RAW_MEM(IN,char *,data, data_length),IN(int, data_length)))
BMOCK_METHOD(int,SsfAdapter,Close ,2,(IN(int, file_handle),IN(int, mode)))
BMOCK_METHOD(int,SsfAdapter,FileSize,1,(IN(int, file_handle)))
BMOCK_METHOD(int,SsfAdapter,Delete,1,(IN(long, name)))
BMOCK_METHOD(int,SsfAdapter,Delete,1,(IN(char *, name)))
BMOCK_METHOD(int,SsfAdapter,FileProperty,4,(IN(int, file_handle),IN(int, property_id),IN (int *,property_length),IN(unsigned char *,property)))
BMOCK_METHOD(int,SsfAdapter,SetForwardMode,3,(IN(int, file_handle),IN(int, mode),IN(int, flags)))
BMOCK_METHOD(int,SsfAdapter,RequestImmediateForward,2,(IN(long,name),IN(int, rand_depth)))
BMOCK_METHOD(int,SsfAdapter,RegisterNativeClient,5,(IN(int, client_id),IN_PTR(NP_NATIVE_CLIENT *,func), IN(unsigned char, usage_group),IN(unsigned short, min_name), IN(unsigned short, max_name )))
BMOCK_METHOD(int,SsfAdapter,NativeClientGetItem,5,(IN(int, client_id),IN(unsigned char, usage_group), IN(unsigned short ,name),OUT(int *,length), RAW_MEM(OUT,char *,data,40)))

BMOCK_METHOD(int,SsfAdapter,Seek,3,(IN(int,file_handle),IN(int, offset), IN(int,origin)))
BMOCK_METHOD(long,VerifierAdapter,GetCardId,0,())
 
BMOCK_METHOD(int, SsfAdapter,Read,3,(IN(int, file_handle), RAW_MEM(OUT, char *,data,4), OUT(int *, data_length)))
BMOCK_METHOD(int, SsfAdapter,Flush,1,(IN(int, file_handle)))

#ifndef VERIFIER_WITHOUT_NATIVE_NOTIFICATION_API
BMOCK_METHOD(int, SsfAdapter,RegisterForwardCallback,2,(IN(void*, callback), OUT(int*, handle)))
#endif
SsfAdapter* SsfAdapter::GetInstance()
{
	static SsfAdapter ssfAdapter;
	return &ssfAdapter;
}

VerifierAdapter* VerifierAdapter::GetInstance()
{
	static VerifierAdapter VerAdapter;
	return &VerAdapter;
}

