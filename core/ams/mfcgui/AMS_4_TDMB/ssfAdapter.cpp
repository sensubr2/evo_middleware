#include <amsportinglayer/inc/System.h>
#include <framework/inc/utils.h>
#include <config/inc/config.h>
#include "amsDebug.h"
#include "configParams.h"
#include <string>
#include "TCHAR.h"
#include <windows.h>
#include <wininet.h>

#define WEB_AGENT _T("InetURL/1.1")
#define BUF_SIZE  1024
/*#define HTTP_PATH _T("http://10.63.14.23:8080/ssp/StoreData.aspx")*/

extern "C"{
#include "amsAPI.h"
}


FILE* file;
char fileName[] = {0};
int isFileOpen = 0;
int fileSize = 0;
/************************************************
*
************************************************/
SsfAdapter* SsfAdapter::GetInstance()
{
	static SsfAdapter ssfAdapter;
	return &ssfAdapter;
}

/************************************************
*
************************************************/
int SsfAdapter::Open(long file_name, int mode,int *file_handle)
{
	if (file){
		file = 0;
		Close(0,0);
	}

	sprintf((char*)fileName, "%ld", file_name); 
	file = fopen(fileName, "w+b");
	if (file){
		*file_handle = file_name;
		isFileOpen   = 1;
		fileSize = 0;
		return 0;
	}

	return 1;
}

/************************************************
*
************************************************/
int SsfAdapter::Seek(int file_handle, int offset, int origin)
{
	return 0;
}

/************************************************
*
************************************************/
int SsfAdapter::FreeSpace(int file_handle)
{   
	return (MAXFILESIZE - FileSize(0));
}

/************************************************
*
************************************************/
int SsfAdapter::Write(int file_handle, char *data, int data_length)
{
	if(!file)
		Open(0,0,0);

	int rc = fwrite(data, sizeof(char), data_length, file);
	if (rc <= 0)
		return 1;
	fileSize += rc;
	return 0;
}

/************************************************
*
************************************************/
int SsfAdapter::Read(int file_handle, char *data, int *data_length)
{
	FILE* fileTmp;
	char fileNameTmp[5];
	int rc = -1;

	if (!isFileOpen) {
		sprintf((char*)fileNameTmp, "%ld", file_handle); 
		fileTmp = fopen(fileNameTmp, "r+b");
	}
	else {
		fileTmp = file;
	}

	if (fileTmp) {
		fseek(fileTmp, 0, SEEK_SET);
		rc = fread(data, sizeof(char), *data_length, fileTmp);
	}

	return rc;
}

/************************************************
*
************************************************/
int SsfAdapter::Close(int file_handle, int mode)
{
	RequestImmediateForward(0,0);
	/*fclose(file);
	file = 0;
	isFileOpen = 0;
	fileSize = 0;*/
	return 0;
}

/************************************************
*
************************************************/
int SsfAdapter::FileSize(int file_handle)
{
	/*fpos_t pos; 
	fgetpos(file,&pos); 
	return (int)pos;*/
	return fileSize;
}

/************************************************
*
************************************************/
int SsfAdapter::Delete(long name)
{
	if (name ==0){
		DeleteFile((LPCTSTR)fileName);
		file = 0;
		isFileOpen = 0;
		fileSize = 0;
	}
	else{
		sprintf((char*)fileName, "%ld", name); 
		DeleteFile((LPCWSTR)fileName);
	}
	return 0;
}

/************************************************
*
************************************************/
int SsfAdapter::FileProperty(int file_handle, int property_id, int *property_length,unsigned char *property)
{
	return 0;
}

/************************************************
*
************************************************/
int SsfAdapter::SetForwardMode(int file_handle, int mode, int flags)
{
	return 0;
}

/************************************************
*
************************************************/

/*char ServerName[50];
char PageName[50];*/
LPCWSTR ServerName;
LPCWSTR PageName;

int SsfAdapter::RequestImmediateForward(long name, int rand_depth)
{
	HINTERNET hINetp=0, hConnection=0, handle=0;
	int bufSize = FileSize(0);
	char buf[BUF_SIZE];
	int rc;	

	LPTSTR  AcceptTypes[2] = {_T("*/*"), NULL};
	InternetCloseHandle(hINetp);
	SetLastError(0);
	int err= GetLastError();
	hINetp = InternetOpen(WEB_AGENT,  INTERNET_OPEN_TYPE_DIRECT, NULL, NULL, 0 );
	err = GetLastError();
	if (0 == err) {
		hConnection =	InternetConnect( hINetp, ServerName, 80, NULL, NULL, INTERNET_SERVICE_HTTP, 0, 0 );
		err = GetLastError();
		if (0 == err) {
			handle = HttpOpenRequest( hConnection, _T("POST"), PageName, NULL, NULL, (LPCTSTR*)AcceptTypes,INTERNET_FLAG_KEEP_CONNECTION | INTERNET_FLAG_NO_CACHE_WRITE | INTERNET_FLAG_NO_UI , 0 );
			err = GetLastError();

			if (0 == err) {
				rc = Read(0, buf,&bufSize);
				if (rc > 0) {
					if (HttpSendRequest( handle, NULL, 0, buf, rc) == TRUE ) {
						if (isFileOpen == 1) {
							fclose(file);
						}
						Delete(0);
					}
					else {
						err = GetLastError();
					}
				}				
			}
		}
	}

	InternetCloseHandle(handle);
	InternetCloseHandle(hConnection);
	InternetCloseHandle(hINetp);

	return 0;
}

/************************************************
*
************************************************/
int SsfAdapter::RegisterNativeClient ( int client_id, NP_NATIVE_CLIENT *func, unsigned char usage_group,unsigned short min_name, unsigned short max_name )
{
	return 0;
}

/************************************************
*
************************************************/
int SsfAdapter::NativeClientGetItem (int client_id, unsigned char usage_group, unsigned short name, int *length, char *data)
{
	return 0;
}

/************************************************
*
************************************************/
void* _UniqueId;
long SsfAdapter::GetCardId()
{
	return *(long*)_UniqueId;
}


