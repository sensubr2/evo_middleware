#ifndef __FILE_DB_H__
#define __FILE_DB_H__
#include "xtvfs_2_ara_api.h"

#define BASE_DESCRIPTOR 10000

#ifdef WIN32
#define MAX_FILES_LIST  10
#else
#define MAX_FILES_LIST  100
#endif

#define MAX_FCB_HANDLES 32
PUBFUNC XLONG GetFreeDescriptor(void);
PUBFUNC XLONG SetDescriptorFree(XLONG fd);
PUBFUNC XLONG Display(void);

typedef struct file_info_t
{
	struct file_info_t *next;
	struct file_info_t *prev;
	XLONG fd;
	XLONG rfd;
	XCHAR file_name[MAX_FILE_NAME_LEN];
	XCHAR file_path[MAX_FILE_NAME_LEN];
	XLONG mode;
	XLONG is_locked;
	XI64 offset;
	XLONG whence;
	XLONG retval;
	XI64 fsize;
	XLONG HandleIndex;
}file_info;

typedef struct creq_open_t
{
	XCHAR file_name[MAX_FILE_NAME_LEN];
	XCHAR file_path[MAX_FILE_NAME_LEN];
	XLONG mode;
}creq_open;

typedef struct fd_list_t
{
	XLONG is_free;
	XLONG descriptor;
}fd_list;

PUBFUNC XLONG AddFcbToList(file_info *fcb);
PUBFUNC file_info * FdCheck(XLONG fd);
PUBFUNC XLONG RemoveFcbFromList(XLONG fd);
PUBFUNC XLONG Update_Fcb(file_info *fcb);
PUBFUNC void FileDbInit(void);
PUBFUNC XLONG SetDescriptorFree(XLONG fd);
PUBFUNC void FileDbInit(void);
PUBFUNC XLONG AddFcbToList(file_info *fcb);
PUBFUNC XLONG RemoveFcbFromList(XLONG fd);
PUBFUNC file_info * FdCheck(XLONG fd);
PUBFUNC XLONG ReleaseFCBHandle( file_info *FcbHandle );
PUBFUNC XLONG FcbHandleInit(void);


#endif

