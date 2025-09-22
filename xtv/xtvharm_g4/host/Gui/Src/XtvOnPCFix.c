#include<stdlib.h>
#include <string.h>

#ifdef __cplusplus
extern "C"
{
#endif
#include "XtvOnPCFix.h"
#include "XTVFSAPI.h"


XTVFSSTATUS CheckStreamFileSize(char* name);
XTVFSSTATUS CheckDataFileSize(char* name);

#define DATA			0x0001
#define MPEG			0x0002

int xtvpc_fix_cb(char *path, xtvfsStatusObject *pstat); 

int XtvDiskOnPCFix(char *root)
{
	XTVFSSTATUS fs;
	fs=XTVFS_Enumerate(root,XTVFS_MATCH_FILES,"*",3,xtvpc_fix_cb);
	if(fs==XTVFS_SUCCEED)
		return 1;
	return 0;
}

int xtvpc_fix_cb(char *path, xtvfsStatusObject *pstat)
{
	XTVFSSTATUS fs;
	int mpeg_or_data,i;
	char *tmpCharPtr,dotStr[5]=".STR";
	tmpCharPtr=strchr(path,'\0')-4;
	mpeg_or_data=MPEG;
	for(i=0;i<4;i++)
		if(toupper(tmpCharPtr[i]) != dotStr[i])
			mpeg_or_data=DATA;

	if(mpeg_or_data==MPEG)
		fs=CheckStreamFileSize(path);
	else
		fs=CheckDataFileSize(path);
	return fs;
}

#ifdef __cplusplus
}
#endif
