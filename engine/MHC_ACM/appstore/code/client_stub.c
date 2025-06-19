#include <stdio.h>
#include <stdlib.h>
#ifdef FEATURE_NGBH_SUPPORT
#include "type.h"
#include "apitype.h"
#include "appinfo.h"
#include "string.h"
#include "apiofs.h"

#include "api_cmm.h"
#include "applog.h"
#include "ctype.h"
#include "apigui.h"


#include <sys/types.h>
#include <sys/stat.h>
#include <fcntl.h>

#include <sys/types.h>
#include <sys/stat.h>
#include <unistd.h>


#define EPGE_ENTRY_DBG(params) printf params
#define EPGE_DBG(params) printf params
#define EPGE_EXIT_DBG(params) printf params

#define ROOT_DIR "/mnt/flash/"

typedef enum
{
    FFS_ERR_OK = 0,   /*!< Successful */

    FFS_ERR_END_OF_FILE = 1,  /*!< Attempt to write beyond end of file */

    FFS_ERR_FILE = 2,  /*!< Corrupt file */

    FFS_ERR_OUT_OF_SPACE = 3,  /*!< Out of storage space - write operation failed*/

    FFS_ERR_FILE_NOT_FOUND = 4,  /*!< File not found in volume */

    FFS_ERR_FLASH_FAILED = 5,  /*!<  Flash erase or program failure */

    FFS_ERR_PARAMETER = 6,  /*!< Invalid parameter passed to function */

    FFS_ERR_FILE_EXISTS = 7, /*!<  File already exists - on file creation */

    FFS_ERR_NOT_REQUIRED = 8,  /*!< Requested consolidation process is not required*/

    FFS_ERR_TIMEOUT = 9, /*!< Timeout */

    FFS_ERR_OK_CONSOLIDATED = 10,  /*!< Completed OK with a consolidation process */

    FFS_ERR_OPEN_MODE = 11, /*!< wrong open mode */

    FFS_ERR_NOT_SUPPORTED = 12, /*!< FFS is not supported */

    FFS_ERR_MAX_OPEN_FILES_REACHED = 13, /*!< Many files are opened */

    FFS_ERR_FILE_ALLREADY_OPENED = 14, /*!< File is allready opened */

    FFS_ERR_DIR_ALREADY_EXISTS = 15,  /*!< Directory already exists for the requested path */

    FFS_ERR_ACCESS_DENIED = 16,  /* !<  if there is no enough permission given to application to create the directory.*/

    FFS_ERR_DIR_PATH_NOT_FOUND = 17,  /* !< One of the directory / subdirectory in the given path name - is not found */

    FFS_ERR_NOT_A_DIR = 18, /* !< given pathname is not a directory */

    FFS_ERR_DIR_IS_NOT_EMPTY = 19, /* !< One or more files in the directory are not yet deleted */

    FFS_ERR_DIR_BUSY = 20 /* !< Directory is in use by application or system */


} FFS_ERROR;


int getLinuxFileMode(int ffsmod);
FFS_ERROR APIFFS_Delete(const UBYTE *filename);
FFS_ERROR APIFFS_Open(const UBYTE *filename,ULONG open_mode, const ULONG file_size, const BOOLEAN create, ULONG *file_id, const ULONG open_flag);
FFS_ERROR APIFFS_Close(const ULONG file_id);
FFS_ERROR APIFFS_Write(const ULONG file_id, const ULONG offset, const UBYTE *data, const ULONG length,ULONG write_flag);
FFS_ERROR APIFFS_Read(const ULONG file_id, const ULONG offset, UBYTE *data,  ULONG * length);
FFS_ERROR APIFFS_GetFileSize(const ULONG file_id, ULONG *file_size);
LONG APIVsnPrintf(char *buffer, size_t max_len, const char *format, void * args);
STATUS APIDebug(UBYTE comp_id, char *file_name, char *func_name, ULONG line, ULONG severity, const char *msg, ...);
STATUS APIStrnCpy(UBYTE *dest, const UBYTE *src, USHORT count);
STATUS APIRegisterCompXDebug (const char *comp_name, UBYTE *comp_id, UBYTE enabled, ULONG default_levels, const char *version_string, void *unit_test_cb);


STATUS APIStrLen(const UBYTE *string, USHORT *length)
{
    *length = strlen(string);
    return ERROR;
}

void* APIMalloc(unsigned int size)
{
	void *ptr = NULL;
	ptr = malloc(size);
	//printf("\nstub:: allocated 0x%x\n",ptr);
	return ptr;
}

void APIFree(void *ptr)
{
	//printf("\nstub:: freeing 0x%x\n",ptr);
	free(ptr);
}

void* APIRealloc(void* ptr, size_t newsize)
{
	return realloc(ptr, newsize);
}



FFS_ERROR APIFFS_Delete(const UBYTE *filename)
{
	return FFS_ERR_OK;
}

/*SARATH: Dont know if linux file modes and FFS file modes are same. So writing a functio to map FFS modes to linux modes.
Notice that we have not included any FFS header files here, so this mapping is expected to work fine.*/
int getLinuxFileMode(int ffsmod)
{
	int lnxmod = 0;
	printf("getLinuxFileMode-->Given mOd = %d \n", ffsmod);
	switch(ffsmod)
	{
		case 0:
			lnxmod = O_RDONLY;
			break;
		case 1:
			lnxmod = O_WRONLY;
			break;	
		case 2:
			lnxmod = O_RDWR;
			break;			
		default:
			lnxmod = O_RDWR;			
			break;
	}
	
	printf("getLinuxFileMode-->Return %d\n", lnxmod);
	return lnxmod;
}

FFS_ERROR APIFFS_Open(const UBYTE *filename,ULONG open_mode, const ULONG file_size,
                          const BOOLEAN create, ULONG *file_id, const ULONG open_flag)
{
	FFS_ERROR ret = FFS_ERR_FILE_NOT_FOUND;
	int fileID = 0;
	int len = 0;
	char *absname = NULL;
	int lnx_mode = 0;
	
	printf("APIFFS_Open-->Given name = %s \n", filename);
	len = strlen(filename);
	len += strlen(ROOT_DIR);
	
	absname = malloc(len + 1);
	if(absname)
	{
		strcpy(absname, ROOT_DIR);
		strcat(absname, filename);
		
		printf("APIFFS_Open-->Absolute name = %s \n", absname);
		lnx_mode = getLinuxFileMode(open_mode);
		fileID = open(absname, lnx_mode);
		if(fileID != -1)
		{
			printf("APIFFS_Open-->Opening file Success fileID = %d ", fileID);
			*file_id = fileID;
			ret = FFS_ERR_OK;
		}
		free(absname);
	}
	printf("APIFFS_Open-->Opening Ends\n");
	return ret;
}

FFS_ERROR APIFFS_Close(const ULONG file_id)
{
	printf("APIFFS_Close-->fileID = %d \n", file_id);
	close(file_id);
	return FFS_ERR_OK;
}



FFS_ERROR APIFFS_Write(const ULONG file_id, const ULONG offset,
                           const UBYTE *data, const ULONG length,ULONG write_flag)
{
	ssize_t size = 0;
	printf("APIFFS_Write-->fileID = %d Writing lenght = %d \n", file_id, length);
	
	size = write(file_id, data, length);
	printf("%d bytes written \n", size);
	return FFS_ERR_OK;
}

FFS_ERROR APIFFS_Read(const ULONG file_id, const ULONG offset,
                        UBYTE *data,  ULONG * length)
{
	ssize_t size= 0;
	ssize_t read(int fd, void *buf, size_t count);
	printf("fileID = %d Reading %d bytes fo data\n", file_id, *length);
	
	size = read(file_id, data, *length);
	printf("%d bytes read\n", size);

	return FFS_ERR_OK;
}

FFS_ERROR APIFFS_GetFileSize(const ULONG file_id, ULONG *file_size)
{

	struct stat buf = {0};
	int ret = 0;
	printf("Getting statistics for fd = %d \n", file_id);
	ret = fstat(file_id, &buf);
	if(!ret)
	{
		*file_size = buf.st_size;
		printf("File size = %d", *file_size);
	}

    return FFS_ERR_OK;
}
/*Stubs to avoid link erros in iengine. should be replaced with proper impl*/

LONG APIVsnPrintf(char *buffer, size_t max_len, const char *format, void * args)
{
	return 0;
}

STATUS APIDebug(UBYTE comp_id, char *file_name, char *func_name, ULONG line, ULONG severity, const char *msg, ...)
{
	return ERROR;
}

STATUS APIStrnCpy(UBYTE *dest, const UBYTE *src, USHORT count)
{
	return ERROR;
}

STATUS APIRegisterCompXDebug (const char *comp_name, UBYTE *comp_id, UBYTE enabled, ULONG default_levels, const char *version_string, void *unit_test_cb)
{
	return ERROR;
}

FFS_ERROR APIFFS_GetFileInfo(UBYTE *paitFileName, ULONG *file_id, ULONG *file_size)
{
	FFS_ERROR ret = FFS_ERR_FILE_NOT_FOUND;

	if(APIFFS_Open(paitFileName, O_RDONLY, 0, FALSE, file_id, 0) == FFS_ERR_OK)
	{
		ret = APIFFS_GetFileSize(*file_id, file_size);
	}
	return ret;
}	


FFS_ERROR APIFFS_CreateDirectory(UBYTE *dir_name)
{
    return FFS_ERR_FILE_NOT_FOUND;
}



#endif