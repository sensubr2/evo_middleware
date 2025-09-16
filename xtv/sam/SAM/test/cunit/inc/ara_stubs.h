
#ifndef __NDS_ARA_API_H__
#define __NDS_ARA_API_H__
#include "xtvfsapi.h"
#include "xtvtypes.h"

#define NDS_ARA_DEBUG_ENABLED 1 
#ifdef NDS_ARA_DEBUG_ENABLED
#define NDS_ARA_DEBUG printf
#else
#define NDS_ARA_DEBUG print_debugs
static void print_debugs(XLONG n, ...) { }
#endif

#define XFS_SEEK_MODE_SET_AFTER_END_NO_ALLOC 3

#define MAX_FILE_NAME_LEN			255
#define ARA_MODULE_NUMBER 	(66)
#define ARA_ERR(num)		(num ? ((num == -1) ? ARA_ERROR : ((int) X_ERR_CREATE(ARA_MODULE_NUMBER, num, txt))) : ARA_OK )

#define ARA_OK							XSTATUS_OK
#define ARA_ERROR						X_ERROR	/*Error*/

#define	ARA_ACCESS_FORBIDDEN			ARA_ERR(1)
#define	ARA_SERVER_BUSY					ARA_ERR(2)
#define ARA_CONNECT_REQ_FAILED			ARA_ERR(3)	/**/
#define ARA_SERVER_NOT_AVAILABLE		ARA_ERR(4)
#define ARA_NETWORK_DOWN				ARA_ERR(5)
#define ARA_REQUEST_TIMEOUT				ARA_ERR(6)
#define ARA_MAX_SESSION_REACHED 		ARA_ERR(7)
#define ARA_PEER_SOCKET_CLOSED			ARA_ERR(8)



PUBFUNC XLONG ARAC_Open(XCHAR *filename, xtvfsMode mode,XI64 *pfilesize,XLONG *pfileHandle);
PUBFUNC XLONG ARAC_Read(XLONG fd, XCHAR *pbuff, XLONG rlen, XLONG * bytesRead);
PUBFUNC XLONG ARAC_Close(XLONG fd);
PUBFUNC XLONG ARAC_Write(XLONG fd, XCHAR *pbuff, XLONG len, XLONG * bytesWritten);
PUBFUNC XTVFSSTATUS ARAC_Seek(xtvfsFile handle, XI64* offset, XFS_SEEK_MODE origin, XI64* newoffset);
PUBFUNC XLONG ARAC_Flush(XLONG fd);
PUBFUNC XLONG ARAC_Rename(XCHAR *filename, XCHAR *newfile);
PUBFUNC XLONG ARAC_Delete(XCHAR *filename);
PUBFUNC XLONG ARAC_GetSize(XLONG fd, XI64 *size);
PUBFUNC XTVFSSTATUS ARAC_GetStat(XCHAR *filename, XTVFSFileStatus *info);
PUBFUNC XTVFSSTATUS ARAC_IsDir(XCHAR *path, XLONG *b_dir);
PUBFUNC XTVFSSTATUS ARAC_GetDirSize(XCHAR *DirectoryPath,XI64 *DirSize);
PUBFUNC XTVFSSTATUS ARAC_GetFirst( xtvfsStatusObject *statobj,XCHAR *pattern);
PUBFUNC XTVFSSTATUS ARAC_GetNext(xtvfsStatusObject *statobj);
PUBFUNC XTVFSSTATUS ARAC_GetDone(xtvfsStatusObject *statobj);
void ARAC_Asset(void);/*TODO: Redfine this*/
PUBFUNC XTVFSSTATUS ARAC_RmDir(XCHAR *path);
PUBFUNC XTVFSSTATUS ARAC_MkDir(XCHAR *path);
PUBFUNC XTVFSSTATUS ARAC_GetCwd(XCHAR *path);
PUBFUNC XLONG AracInit();
PUBFUNC XLONG AracTerm();

#define OPEN_REQUEST 1
#define OPEN_REPLY  2
#define READ_REQUEST 3
#define READ_REPLY  4
#define WRITE_REQUEST 5
#define WRITE_REPLY  6
#define LSEEK_REQUEST 7
#define LSEEK_REPLY  8
#define CLOSE_REQUEST 9
#define CLOSE_REPLY  10
#define DELETE_REQUEST  11
#define DELETE_REPLY  12
#define RENAME_REQUEST  13
#define RENAME_REPLY  14
#define GET_SIZE_REQUEST 15
#define GET_SIZE_REPLY 16
#define FLUSH_REQUEST 17
#define FLUSH_REPLY 18
#define GET_STAT_REQUEST 19
#define GET_STAT_REPLY 20

#define ISDIR_REQUEST 21
#define ISDIR_REPLY 22
#define GET_DIR_SIZE_REQUEST 23
#define GET_DIR_SIZE_REPLY 24
#define RM_DIR_REQUEST 25
#define RM_DIR_REPLY 26
#define MK_DIR_REQUEST 27
#define MK_DIR_REPLY 28
#define GET_CWD_REQUEST 29
#define GET_CWD_REPLY 30
#define GET_FIRST_REQUEST  31
#define GET_FIRST_REPLY  32
#define GET_NEXT_REQUEST  33
#define GET_NEXT_REPLY  34
#define GET_DONE_REQUEST  35
#define GET_DONE_REPLY  36


typedef struct xtvfs_file_data_t
{
	XCHAR file_name[MAX_FILE_NAME_LEN];
	XCHAR new_name[MAX_FILE_NAME_LEN];
	xtvfsMode mode;
	XI64 offset;
	XI64 newoffset;
	XFS_SEEK_MODE whence;
	XLONG len;
	XTVFSSTATUS ret_errno;
	XLONG retval;
	XLONG rfd;
	XI64 fsize;
}xtvfs_file_data;

typedef struct xtvfs_file_stat_t
{
	XCHAR file_name[MAX_FILE_NAME_LEN];
	XLONG retval;
	XTVFSFileStatus file_stat;
}xtvfs_file_stat;

typedef struct xtvfs_dir_data_t
{
	xtvfsStatusObject statobj;
	XCHAR pattern[124];
	XLONG retval;
}xtvfs_dir_data;

typedef union client_data_t
{
	xtvfs_file_data fdata;
	xtvfs_file_stat fstat;
	xtvfs_dir_data  ddata;
}client_data;

typedef struct client_request_t
{
	XLONG cmd;
	XLONG seq_num;
	client_data creq;
}client_request;



#endif

