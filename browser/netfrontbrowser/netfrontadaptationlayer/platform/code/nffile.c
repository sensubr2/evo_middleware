
/*****************************************************************************
*  Copyright(c) 2000  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  NetFront Browser
*  Task/Module Name    :  NetFront File
*  File Name           :  nffile.c
*  Author              :  deepjyotis
*
*  Description         :  used for netfront file operations
*
******************************************************************************
*
*  Last Modification (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*
*
******************************************************************************/

#include <stdio.h>
#include <stdarg.h>
#include <string.h>
#include <ctype.h>
#include <time.h>
#include "type.h"
#include "device.h"

#if API >= 40
#include "xtvtypes.h"
#endif
#include "xtv1_037.h"
#include "hditype.h"
/* Middleware specific includes */
#include "apitype.h"
#include "apiofs.h"
#include "api_ffs.h"
#include "apievent.h"
#include "apigui.h"
#include "apisvm.h"
#include "apisienq.h"

#include "appmgr.h"

/* AppEngine specific headers */
#include "pinman.h"

/* NetFront Includes */
#include "nfengine.h"
#include "netappdef.h"
#include "nfcfg.h"
#include "nfmem.h"
#include "nffile.h"
#include "netfrontdebug.h"
#include "netfunctdec.h"
#include "netfrontconfig.h"


/* defines */
#ifdef NF_DEBUG
    #define NF_DBG(params)  NF_FILE_DBG(params)
#else
    #define NF_DBG(params)
#endif

typedef enum _NFFILE_RELATIVE_PATH
{
    NFFILE_RELATIVE_CURRENT_DIR,
    NFFILE_RELATIVE_PREVIOUS_DIR,
    NFFILE_RELATIVE_NONE
} NFFILE_RELATIVE_PATH;


/* Java Script Files needed for STB Centric Functionalities will be added baked
   and converted to binary and will be added as FAT table. This will be refered
   by the applicatons with indentifier "NDS_EXT" like "file:/NDS_EXT/IpInfo.js".
   The file will be opened using the below FAT pointer which will be part of
   nfresourcelis.c file by auto generation while building
*/
extern const FAT nf_filesys[];
static FILE_OP_LIST f_file_op_list[FS_MODULE_MAX];
static FILE_INFO *f_file_info_head = NULL;

/* schema in caps in not being considered, as while checking we will convert it to lower case */
static UBYTE f_schema_list[MAX_SCHEMA_LIST][MAX_SCHEMA_SIZE] = {"file:/", "http://", "https://", "dsmcc:/"};


static slim_int FileOpenFFS(slim_char *in_fname, slim_int in_flag);
static slim_int FileReadFFS(FILE_INFO* in_file_info, void *out_buf, slim_int in_len);
static slim_int FileWriteFFS(FILE_INFO* in_file_info, void *in_buf, slim_int in_len);
static slim_int FileSeekFFS(FILE_INFO* in_file_info, slim_int in_offset, slim_int in_origin);
static slim_int FileDeleteFFS(slim_char *in_fname);
static void     FileCloseFFS(FILE_INFO* in_file_info);

/* Refers to nf_filesys contents of nfresourcelist.c file */
static slim_int FileOpenRES(slim_char *in_fname, slim_int in_flag);
static slim_int FileReadRES(FILE_INFO* in_file_info, void *out_buf, slim_int in_len);
static slim_int FileWriteRES(FILE_INFO* in_file_info, void *in_buf, slim_int in_len);
static slim_int FileSeekRES(FILE_INFO* in_file_info, slim_int in_offset, slim_int in_origin);
static slim_int FileDeleteRES(slim_char *in_fname);
static void     FileCloseRES(FILE_INFO* in_file_info);


static slim_int FileOpenBFS(slim_char *in_fname, slim_int in_flag);
static slim_int FileReadBFS(FILE_INFO* in_file_info, void *out_buf, slim_int in_len);
static slim_int FileWriteBFS(FILE_INFO* in_file_info, void *in_buf, slim_int in_len);
static slim_int FileSeekBFS(FILE_INFO* in_file_info, slim_int in_offset, slim_int in_origin);
static slim_int FileDeleteBFS(slim_char *in_fname);
static void     FileCloseBFS(FILE_INFO* in_file_info);


static slim_int FileOpenOFSSync(slim_char *in_fname, slim_int in_flag);
static slim_int FileReadOFSSync(FILE_INFO* in_file_info, void *out_buf, slim_int in_len);
static slim_int FileWriteOFSSync(FILE_INFO* in_file_info, void *in_buf, slim_int in_len);
static slim_int FileSeekOFSSync(FILE_INFO* in_file_info, slim_int in_offset, slim_int in_origin);
static slim_int FileDeleteOFSSync(slim_char *in_fname);
static void     FileCloseOFSSync(FILE_INFO* in_file_info);

/* only open read and write are supported */
static slim_int FileOpenOFSAsync(slim_char *in_fname, slim_int in_flag);
static slim_int FileReadOFSAsync(FILE_INFO* in_file_info, void *out_buf, slim_int in_len);
static void     FileCloseOFSAsync(FILE_INFO* in_file_info);


static UBYTE*    GetFileLocationAndModule(UBYTE *file_name, FS_MODULE *module);
static STATUS    GetFileOpenModeFFS(slim_int in_flag, slim_int* open_mode, BOOLEAN* file_create);
static FFS_ERROR CreateFileUsingFFS(slim_char *in_fname, slim_int in_fmode, ULONG *in_file_id);
static STATUS    GetFileOpenModeOFSSync(slim_int in_flag, UBYTE *open_mode, BOOLEAN* file_create);
static slim_int  SetCurrentOffsetOfFile(FILE_INFO* in_file_info, slim_int in_offset, slim_int in_origin);
static STATUS    GetFileOpenModeBFS(slim_int in_flag, UBYTE* open_mode);

static slim_int AddFileInfoToList(FILE_INFO* file_information);
static void RemoveFileInfoFromList(FILE_INFO* in_data_info);
static FILE_INFO* LocateFileInfoNode(ULONG file_id);
static STATUS OFSObjectAcquiredHandler(void *payload);
static STATUS OFSObjectNotAcquiredHandler(void *payload);

static int ShiftFromCurrentLocation(UBYTE *src, BOOLEAN *is_root_dir, BOOLEAN *is_current_dir, NFFILE_RELATIVE_PATH* directory);
static int FindPostionForAbsoluteURLFromPaneURL(UBYTE *src, int count, BOOLEAN is_root_dir, BOOLEAN is_current_dir, NFFILE_RELATIVE_PATH directory);

STATUS NFFILE_Handler(_in_ ULONG event, _in_ void *payload)
{
    STATUS status = OK;
    NF_ENTRY_DBG(("NFFILE_Handler"));
    switch(event)
    {
        case EV_OFS_OBJECT_ACQUIRED:
            NF_DBG(("NFFILE_Handler: EV_OFS_OBJECT_ACQUIRED"));
            status = OFSObjectAcquiredHandler(payload);
            break;

        case EV_OFS_OBJECT_NOT_ACQUIRED:
            NF_DBG(("NFFILE_Handler: EV_OFS_OBJECT_NOT_ACQUIRED"));
            status = OFSObjectNotAcquiredHandler(payload);
            break;

        default:
            status = STATUS_DEFER_DEFAULT;
            break;
    }
    if(OK != status)
    {
        status = STATUS_DEFER_DEFAULT;
    }
    NF_EXIT_DBG(("NFFILE_Handler"));
    return status;
}


void NFFILE_Initialize(void)
{
    NF_ENTRY_DBG(("NFFile_Initialize"));

    f_file_op_list[FS_MODULE_FFS].open   = &FileOpenFFS;
    f_file_op_list[FS_MODULE_FFS].read   = &FileReadFFS;
    f_file_op_list[FS_MODULE_FFS].write  = &FileWriteFFS;
    f_file_op_list[FS_MODULE_FFS].seek   = &FileSeekFFS;
    f_file_op_list[FS_MODULE_FFS].delete = &FileDeleteFFS;
    f_file_op_list[FS_MODULE_FFS].close  = &FileCloseFFS;

    f_file_op_list[FS_MODULE_RES].open   = &FileOpenRES;
    f_file_op_list[FS_MODULE_RES].read   = &FileReadRES;
    f_file_op_list[FS_MODULE_RES].write  = &FileWriteRES;
    f_file_op_list[FS_MODULE_RES].seek   = &FileSeekRES;
    f_file_op_list[FS_MODULE_RES].delete = &FileDeleteRES;
    f_file_op_list[FS_MODULE_RES].close  = &FileCloseRES;


    f_file_op_list[FS_MODULE_BFS].open   = &FileOpenBFS;
    f_file_op_list[FS_MODULE_BFS].read   = &FileReadBFS;
    f_file_op_list[FS_MODULE_BFS].write  = &FileWriteBFS;
    f_file_op_list[FS_MODULE_BFS].seek   = &FileSeekBFS;
    f_file_op_list[FS_MODULE_BFS].delete = &FileDeleteBFS;
    f_file_op_list[FS_MODULE_BFS].close  = &FileCloseBFS;

    f_file_op_list[FS_MODULE_OFS_SYNC].open   = &FileOpenOFSSync;
    f_file_op_list[FS_MODULE_OFS_SYNC].read   = &FileReadOFSSync;
    f_file_op_list[FS_MODULE_OFS_SYNC].write  = &FileWriteOFSSync;
    f_file_op_list[FS_MODULE_OFS_SYNC].seek   = &FileSeekOFSSync;
    f_file_op_list[FS_MODULE_OFS_SYNC].delete = &FileDeleteOFSSync;
    f_file_op_list[FS_MODULE_OFS_SYNC].close  = &FileCloseOFSSync;

    f_file_op_list[FS_MODULE_OFS_ASYNC].open   = &FileOpenOFSAsync;
    f_file_op_list[FS_MODULE_OFS_ASYNC].read   = &FileReadOFSAsync;
    f_file_op_list[FS_MODULE_OFS_ASYNC].write  = NULL;
    f_file_op_list[FS_MODULE_OFS_ASYNC].seek   = NULL;
    f_file_op_list[FS_MODULE_OFS_ASYNC].delete = NULL;
    f_file_op_list[FS_MODULE_OFS_ASYNC].close  = &FileCloseOFSAsync;

    NF_EXIT_DBG(("NFFile_Initialize"));
}


slim_int NFFILE_Open(_in_ slim_char *in_fname, _in_ slim_int in_flag, _in_ NFFile_Callback callback, _in_ void* meta_data)
{
    slim_int ret = FILE_OPEN_ERROR;
    FS_MODULE fs_module = FS_MODULE_OFS_SYNC;   /*by default try to get file from OFS module*/
    UBYTE *file_name = NULL;
    FILE_INFO *file_info = NULL;
    NF_ENTRY_DBG(("NFFILE_Open"));

    NF_DBG(("NFFILE_Open: in_fname [%s], in_flag [%d]", in_fname, in_flag));

    if (in_fname != NULL)
    {
        file_name = GetFileLocationAndModule(in_fname, &fs_module);
        if (f_file_op_list[fs_module].open != NULL)
        {
            ret  = f_file_op_list[fs_module].open(file_name, in_flag);
        }
    }

    if((ret != -1) && (ret != -2)) 
    {
        file_info = (FILE_INFO*)ret;
        file_info->callback = callback;
        file_info->meta_data = meta_data;
    }
    else
    {
        NF_ERROR_DBG(("NFFILE_Open: File open failed"));
    }

    NF_DBG(("NFFILE_Open: return value [%d]", ret));

    NF_EXIT_DBG(("NFFILE_Open"));
    return ret;
}


slim_int NFFILE_Read(_in_ slim_int in_desc, _out_ void *out_buf, _in_ slim_int in_len)
{
    FILE_INFO *file_info = NULL;
    slim_int ret = -1;

    NF_ENTRY_DBG(("NFFILE_Read"));

    NF_DBG(("NFFILE_Read: in_desc [%d], out_buff [0x%x], in_len [%d]", in_desc, out_buf, in_len));

    if(in_desc != -1)
    {
        file_info = (FILE_INFO *)in_desc;
        if (file_info != NULL)
        {
            if (f_file_op_list[file_info->fs_module].read != NULL)
            {
                ret = f_file_op_list[file_info->fs_module].read(file_info, out_buf, in_len);
            }
        }
    }
    else
    {
        NF_ERROR_DBG(("NFFILE_Read: Invalid file descriptor in input param"));
    }

    NF_DBG(("NFFILE_Read: return value [%d]", ret));

    NF_EXIT_DBG(("NFFILE_Read"));
    return ret;
}

slim_int NFFILE_Write(_in_ slim_int in_desc, _out_ void *in_buf, _in_ slim_int in_len)
{
    FILE_INFO *file_info = NULL;
    slim_int ret = -1;

    NF_ENTRY_DBG(("NFFILE_Write"));

    NF_DBG(("NFFILE_Write: in_desc [%d], in_buf [0x%x], in_len [%d]", in_desc, in_buf, in_len));

    if(in_desc != -1)
    {
        file_info = (FILE_INFO *)in_desc;
        if (file_info != NULL)
        {
            if (f_file_op_list[file_info->fs_module].write != NULL)
            {
                ret = f_file_op_list[file_info->fs_module].write(file_info, in_buf, in_len);
            }
        }
    }
    else
    {
        NF_ERROR_DBG(("NFFILE_Write: Invalid file descriptor in input param"));
    }

    NF_DBG(("NFFILE_Write: return value [%d]", ret));

    NF_EXIT_DBG(("NFFILE_Write"));
    return ret;
}

void NFFILE_Close(_in_ slim_int in_desc)
{
    FILE_INFO *file_info = NULL;

    NF_ENTRY_DBG(("NFFILE_Close"));

    NF_DBG(("NFFILE_Close: in_desc [%d]", in_desc));

    if(in_desc != -1)
    {
        file_info = (FILE_INFO *)in_desc;
        if (file_info != NULL)
        {
            if (f_file_op_list[file_info->fs_module].close != NULL)
            {
                f_file_op_list[file_info->fs_module].close(file_info);
            }
        }
    }
    else
    {
        NF_ERROR_DBG(("NFFILE_Close: Invalid file descriptor in input param"));
    }

    NF_EXIT_DBG(("NFFILE_Close"));
}

slim_int NFFILE_Seek(_in_ slim_int in_desc, _in_ slim_int in_offset, _in_ slim_int in_origin)
{
    FILE_INFO *file_info = NULL;
    slim_int ret = -1;

    NF_ENTRY_DBG(("NFFILE_Seek"));

    NF_DBG(("NFFILE_Seek: in_desc [%d], in_offset [%d], in_origin [%d]", in_desc, in_offset, in_origin));

    if(in_desc != -1)
    {
        file_info = (FILE_INFO *)in_desc;
        if (file_info != NULL)
        {
            if (f_file_op_list[file_info->fs_module].seek != NULL)
            {
                ret = f_file_op_list[file_info->fs_module].seek(file_info, in_offset, in_origin);
            }
        }
    }
    else
    {
        NF_ERROR_DBG(("NFFILE_Seek: Invalid file descriptor in input param"));
    }

    NF_DBG(("NFFILE_Seek: return value [%d]", ret));

    NF_EXIT_DBG(("NFFILE_Seek"));
    return ret;
}

slim_int NFFILE_Delete(_in_ slim_char *in_fname)
{
    slim_int ret = FILE_OPEN_ERROR;
    FS_MODULE fs_module = FS_MODULE_OFS_SYNC;   /*by default try to get file from OFS module*/
    UBYTE * file_name = NULL;

    NF_ENTRY_DBG(("NFFILE_Delete"));

    NF_DBG(("NFFILE_Delete: in_fname [%s]", in_fname));

    if (in_fname != NULL)
    {
        file_name = GetFileLocationAndModule(in_fname, &fs_module);
        if (f_file_op_list[fs_module].delete != NULL)
        {
            ret = f_file_op_list[fs_module].delete(file_name);
        }
    }
    else
    {
        NF_ERROR_DBG(("NFFILE_Delete: Invalid input param"));
    }

    NF_DBG(("NFFILE_Delete: return value [%d]", ret));

    NF_EXIT_DBG(("NFFILE_Delete"));
    return ret;
}

slim_int NFFILE_GetSize(_in_ slim_int in_desc)
{
    FILE_INFO *file_info = NULL;
    slim_int file_size = 0;

    NF_ENTRY_DBG(("NFFILE_GetSize"));

    NF_DBG(("NFFILE_GetSize: in_desc [%d]", in_desc));

    if(in_desc != -1)
    {
        file_info = (FILE_INFO *)in_desc;
        if (file_info != NULL)
        {
            file_size = file_info->file_size;
        }
    }
    else
    {
        NF_ERROR_DBG(("NFFILE_GetSize: Invalid file descriptor in input param"));
    }

    NF_DBG(("NFFILE_GetSize: return value [%d]", file_size));

    NF_EXIT_DBG(("NFFILE_GetSize"));
    return file_size;
}

FILE_DATA_STATUS  NFFILE_GetDataRef(_in_ slim_int in_desc, _out_ UBYTE **data, _out_ ULONG *len)
{
    FILE_DATA_STATUS ret = FILE_DATA_STATUS_ERROR;
    FILE_INFO *file_info = NULL;

    NF_ENTRY_DBG(("NFFILE_GetDataRef"));

    NF_DBG(("NFFILE_GetDataRef: in_desc [%d], data [0x%x], len [0x%x]", in_desc, data, len));

    if((in_desc != -1) && (data != NULL) && (len != NULL))
    {
        file_info = (FILE_INFO *)in_desc;
        if (file_info->fs_module == FS_MODULE_OFS_ASYNC)
        {
            if(file_info->ofs_obj_status == OFS_OBJECT_ACQUIRED)
            {
                ret = FILE_DATA_STATUS_OK;
                *data = file_info->file_start_buf;
                *len = file_info->file_size;
            }
            else if(file_info->ofs_obj_status == OFS_OBJECT_NOT_ACQUIRED)
            {
                ret = FILE_DATA_STATUS_NOT_ACQUIRED;
            }
            else if(file_info->ofs_obj_status == OFS_OBJECT_ACQUIRE_REQUEST_INITIATED)
            {
                ret = FILE_DATA_STATUS_ACQUIRING;
            }
            else
            {
                NF_ERROR_DBG(("NFFILE_GetDataRef: FILE_DATA_STATUS_ERROR"));
                ret = FILE_DATA_STATUS_ERROR;
            }
        }
        else
        {
            ret = FILE_DATA_STATUS_READ;
        }
    }
    else
    {
        NF_ERROR_DBG(("NFFILE_GetDataRef: Invalid file descriptor in input param"));
        ret = FILE_DATA_STATUS_INVALID_FILE_DESCRIPTOR;
    }

    NF_DBG(("NFFILE_GetDataRef: return value [%d]", ret));

    NF_EXIT_DBG(("NFFILE_GetDataRef"));
    return ret;
}

void NFFILE_Finalize(void)
{

    NF_ENTRY_DBG(("NFFILE_Finalize"));

    while (f_file_info_head != NULL)
    {
        f_file_op_list[f_file_info_head->fs_module].close(f_file_info_head);
    }

    f_file_op_list[FS_MODULE_OFS_SYNC].open   = NULL;
    f_file_op_list[FS_MODULE_OFS_SYNC].read   = NULL;
    f_file_op_list[FS_MODULE_OFS_SYNC].write  = NULL;
    f_file_op_list[FS_MODULE_OFS_SYNC].seek   = NULL;
    f_file_op_list[FS_MODULE_OFS_SYNC].delete = NULL;
    f_file_op_list[FS_MODULE_OFS_SYNC].close  = NULL;

    f_file_op_list[FS_MODULE_OFS_ASYNC].open   = NULL;
    f_file_op_list[FS_MODULE_OFS_ASYNC].read   = NULL;
    f_file_op_list[FS_MODULE_OFS_ASYNC].write  = NULL;
    f_file_op_list[FS_MODULE_OFS_ASYNC].seek   = NULL;
    f_file_op_list[FS_MODULE_OFS_ASYNC].delete = NULL;
    f_file_op_list[FS_MODULE_OFS_ASYNC].close  = NULL;

    f_file_op_list[FS_MODULE_FFS].open   = NULL;
    f_file_op_list[FS_MODULE_FFS].read   = NULL;
    f_file_op_list[FS_MODULE_FFS].write  = NULL;
    f_file_op_list[FS_MODULE_FFS].seek   = NULL;
    f_file_op_list[FS_MODULE_FFS].delete = NULL;
    f_file_op_list[FS_MODULE_FFS].close  = NULL;

    f_file_op_list[FS_MODULE_RES].open   = NULL;
    f_file_op_list[FS_MODULE_RES].read   = NULL;
    f_file_op_list[FS_MODULE_RES].write  = NULL;
    f_file_op_list[FS_MODULE_RES].seek   = NULL;
    f_file_op_list[FS_MODULE_RES].delete = NULL;
    f_file_op_list[FS_MODULE_RES].close  = NULL;

    f_file_op_list[FS_MODULE_BFS].open   = NULL;
    f_file_op_list[FS_MODULE_BFS].read   = NULL;
    f_file_op_list[FS_MODULE_BFS].write  = NULL;
    f_file_op_list[FS_MODULE_BFS].seek   = NULL;
    f_file_op_list[FS_MODULE_BFS].delete = NULL;
    f_file_op_list[FS_MODULE_BFS].close  = NULL;

    NF_EXIT_DBG(("NFFILE_Finalize "));
}



BOOLEAN NFFILE_IsAbsoluteSrcURL(UBYTE *url_str)
{
    BOOLEAN is_abs_url = FALSE;
    UBYTE *ptr = NULL;
    USHORT i = 0;
    STATUS status = ERROR;
    USHORT str_length = 0;
    UBYTE *temp_string = NULL;
    UBYTE *lower_case_str = NULL;

	NF_ENTRY_DBG(("NFFILE_IsAbsoluteSrcURL"));
    /* if in upper case, convert it to lower */
    status = APIStrLen((const UBYTE *)url_str, &str_length);
    lower_case_str = APIMalloc(str_length);
    if (lower_case_str != NULL)
    {
        APIStrnCpy(lower_case_str, url_str, str_length);
        temp_string = lower_case_str;
        while(*temp_string)
        {
          *temp_string = (UBYTE)tolower(*temp_string);
           temp_string++;
        }
        for(i = 0; i < MAX_SCHEMA_LIST; i++)
        {
            ptr = (UBYTE *)strstr((const char *)lower_case_str, (const char *)f_schema_list[i]);
            if(ptr != NULL)
            {
                is_abs_url = TRUE;
                break;
            }
        }
        APIFree(lower_case_str);
    }
	NF_EXIT_DBG(("NFFILE_IsAbsoluteSrcURL is_abs_url : %d",is_abs_url));
    return is_abs_url;
}

STATUS NFFILE_CreateAbsoluteSrcURL(UBYTE *dst, USHORT dst_size, UBYTE *src, UBYTE *url_str)
{
    BOOLEAN is_root_dir = FALSE;
    BOOLEAN is_current_dir = FALSE;
    ULONG ret = 0;
    USHORT url_str_len = 0;
	USHORT src_len = 0;
	STATUS status = OK;
	ULONG no_dir_back = 0;
	ULONG shift_count = 0;
	NFFILE_RELATIVE_PATH directory = NFFILE_RELATIVE_NONE;
    NF_ENTRY_DBG(("NFFILE_CreateAbsoluteSrcURL"));


    APIStrLen(url_str, &url_str_len);
	/*This function will if requested URL is need to convert from root dir,
	* curent dir or from relative position.
	*/
    ret = ShiftFromCurrentLocation(src, &is_root_dir, &is_current_dir, &directory);
    if(ret == 0)
    {
		/* number of count is 0 in relative URL so it is either root or curent dir */
        if(is_root_dir == TRUE)
        {
            ret = FindPostionForAbsoluteURLFromPaneURL(url_str, 0, TRUE, FALSE, directory);
        }
        else
        {
            ret = FindPostionForAbsoluteURLFromPaneURL(url_str, 0, FALSE, TRUE, directory);
        }

		APIStrLen(src, &src_len);
		if(dst_size >= (url_str_len + src_len))
		{

			APIStrCpy(dst, url_str);
			APIStrCpy(&dst[ret], src);

		}
		else
		{
			status = ERROR;
			NF_ERROR_DBG(("NFFILE_CreateAbsoluteSrcURL: Destination array size is not adequate"));
		}
    }
    else
    {
        /* it is relative URL from  refernce URL not the curent dir or root dir*/
        no_dir_back = ret;
        ret = FindPostionForAbsoluteURLFromPaneURL(url_str, ret, FALSE, FALSE, directory);
        APIStrLen(src, &src_len);
        if (directory == NFFILE_RELATIVE_PREVIOUS_DIR)
        {
            shift_count = 3;
        }
        else
        {
            shift_count = 2;
        }
        src_len = src_len - (no_dir_back * shift_count );
        if (dst_size >= (url_str_len + src_len))
        {
            APIStrCpy(dst, url_str);
            APIStrCpy(&dst[ret], (src + (no_dir_back * shift_count)));
        }
        else
        {
            status = ERROR;
            NF_ERROR_DBG(("NFFILE_CreateAbsoluteSrcURL: Destination array size is not adequate"));
        }
    }

    NF_EXIT_DBG(("NFFILE_CreateAbsoluteSrcURL"));
	return status;
}


static slim_int AddFileInfoToList(FILE_INFO* file_information)
{
    slim_int ret = -1;
    FILE_INFO *current_head_node = f_file_info_head;

    f_file_info_head = (FILE_INFO*) NetfrontMemory_Malloc(sizeof(FILE_INFO));
    if (f_file_info_head != NULL)
    {
        f_file_info_head->file_id        = file_information->file_id;
        f_file_info_head->ofs_obj_status = file_information->ofs_obj_status;
        f_file_info_head->file_size      = file_information->file_size;
        f_file_info_head->file_start_buf = file_information->file_start_buf;
        f_file_info_head->current_offset = 0;
        f_file_info_head->fs_module      = file_information->fs_module;
        f_file_info_head->previous  = NULL;
        f_file_info_head->next      = current_head_node;
        if(current_head_node != NULL)
        {
            current_head_node->previous = f_file_info_head;
        }
        NF_DBG(("AddFileInfoToList: Added node succesfully"));
        ret = (slim_int) f_file_info_head;
    }
    else
    {
        f_file_info_head = current_head_node;
        NF_ERROR_DBG(("AddFileInfoToList: Unable to Allocate memory"));
    }
    return ret;
}

static void RemoveFileInfoFromList(FILE_INFO* in_data_info)
{
    if(in_data_info == f_file_info_head)
    {
        f_file_info_head = in_data_info->next;
        if(f_file_info_head != NULL)
        {
            f_file_info_head->previous = NULL;
        }
    }
    else
    {
        in_data_info->previous->next = in_data_info->next;
        if(in_data_info->next != NULL)
        {
            in_data_info->next->previous = in_data_info->previous;
        }
    }
    NF_DBG(("RemoveFileInfoFromList: Removed node succesfully"));
    NetfrontMemory_Free(in_data_info);
}


static STATUS OFSObjectAcquiredHandler(void *payload)
{
    STATUS status = OK;
    PL_OFS_OBJECT_ACQUIRED *pl = (PL_OFS_OBJECT_ACQUIRED*) payload;
    FILE_INFO* node = LocateFileInfoNode(pl->object_tag);
    if (node)
    {
        node->file_start_buf = pl->obj_ptr;
        node->file_size = pl->object_size;
        node->ofs_obj_status = OFS_OBJECT_ACQUIRED;
        if(node->callback != NULL)
        {
            node->callback(node->meta_data, TRUE);
        }
    }
    else
    {
         status = ERROR;
         /* If an entry is not existring in the list, this event cannot be processed further */
         NF_ERROR_DBG(("OFSObjectAcquiredHandler: Node entry not found in the list"));
    }
    return status;
}

static STATUS OFSObjectNotAcquiredHandler(void *payload)
{
    STATUS status = OK;
    PL_OFS_OBJECT_NOT_ACQUIRED *pl_error = (PL_OFS_OBJECT_NOT_ACQUIRED*) payload;
    FILE_INFO* node = LocateFileInfoNode(pl_error->object_tag);
    if (node)
    {
        /* If object is not acquired, then close the object and remove entry from list */
        node->ofs_obj_status = OFS_OBJECT_NOT_ACQUIRED;
        if(node->callback != NULL)
        {
            node->callback(node->meta_data, FALSE);
        }
    }
    else
    {
         status = ERROR;
         /* If an entry is not existring in the list, this event cannot be processed further */
         NF_ERROR_DBG(("OFSObjectNotAcquired_Handler: Node entry not found in the list"));
    }
    return status;
}


static FILE_INFO* LocateFileInfoNode(ULONG file_id)
{
    FILE_INFO* node = f_file_info_head;

    while(node)
    {
        /* check contents only if type is OFS obect info */
        if(node->fs_module == FS_MODULE_OFS_ASYNC)
        {
           if (node->file_id == file_id)
           {
               /* node found */
               NF_DBG(("LocateFileInfoNode: Node is found"));
               return node;
           }
        }
        node = node->next;
    }
    NF_ERROR_DBG(("LocateFileInfoNode: Node is NOT found"));
    return NULL;
}

/*****************************************************************************
 * GetFileLocationAndModule()
 * This function find the file system module & absolute URL
 * param [in] file_name :  name of file.
 * param [in] FS_MODULE * :  module type
 * return :  UBYTE *  file URL.
 *****************************************************************************/
static UBYTE* GetFileLocationAndModule(UBYTE *file_name, FS_MODULE *module)
{
    slim_int  start_loc = 0;

    if (file_name[start_loc] == '/')
    {
        start_loc++;
    }
    /* We need to support URLs which contain "file:/ or file:///" as well as URLs which do not
     *  contain "file:/ or file:///", hence this condition is added.
     */
    else if(strncmp((char*)&file_name[start_loc], FILE_IDENTIFIER_EXT, FILE_IDENTIFIER_EXT_LEN) == 0)
    {
        start_loc += FILE_IDENTIFIER_EXT_LEN;
	}
    else if (strncmp((char*)&file_name[start_loc], FILE_IDENTIFIER, FILE_IDENTIFIER_LEN) == 0)
    {
        start_loc += FILE_IDENTIFIER_LEN;
    }


    if (strncmp((char*)&file_name[start_loc], BFS_IDENTIFIER, BFS_IDENTIFIER_LEN) == 0)
    {
        *module = FS_MODULE_BFS;
        start_loc += BFS_IDENTIFIER_LEN + 1; /* +1 has added for '/'*/
    }
    else if (strncmp((char*)&file_name[start_loc], FFS_IDENTIFIER, FFS_IDENTIFIER_LEN) == 0)
    {
        *module = FS_MODULE_FFS;
        start_loc += FFS_IDENTIFIER_LEN + 1; /* +1 has added for '/'*/
    }
    else if (strncmp((char*)&file_name[start_loc], RES_IDENTIFIER, RES_IDENTIFIER_LEN) == 0)
    {
        *module = FS_MODULE_RES;
        start_loc += RES_IDENTIFIER_LEN;
    }
    else if ((strncmp((char*)&file_name[start_loc], DVB_LOWER_CASE_IDENTIFIER, DVB_IDENTIFIER_LEN) == 0) ||
             (strncmp((char*)&file_name[start_loc], DVB_UPPER_CASE_IDENTIFIER, DVB_IDENTIFIER_LEN) == 0))
    {
        *module = FS_MODULE_OFS_ASYNC;
    }
    else if ((strncmp((char*)&file_name[start_loc], HTTP_LOWER_CASE_IDENTIFIER, HTTP_IDENTIFIER_LEN) == 0) ||
             (strncmp((char*)&file_name[start_loc], HTTP_UPPER_CASE_IDENTIFIER, HTTP_IDENTIFIER_LEN) == 0))
    {
        *module = FS_MODULE_OFS_ASYNC;
    }
    else if ((strncmp((char*)&file_name[start_loc], HTTPS_LOWER_CASE_IDENTIFIER, HTTPS_IDENTIFIER_LEN) == 0) ||
             (strncmp((char*)&file_name[start_loc], HTTPS_UPPER_CASE_IDENTIFIER, HTTPS_IDENTIFIER_LEN) == 0))
    {
        *module = FS_MODULE_OFS_ASYNC;
    }

    NF_DBG(("GetFileLocationAndModule: Returning file name as [%s], module [%d]", (file_name + start_loc), *module));
    return &file_name[start_loc];
}


/*****************************************************************************
 * FileOpen_FFS()
 * Open the file using FFS
 * Please see the detail discription in slimFileOpenPeer
 *****************************************************************************/

static slim_int FileOpenFFS(slim_char *in_fname, slim_int in_flag)
{
    slim_int   open_mode = -1;
    slim_int   ret       =  -1;
    BOOLEAN    create    = FALSE;
    STATUS     status    = OK;
    slim_char  *token    = NULL;
    FFS_ERROR  ffs_error = FFS_ERR_FILE;
    ULONG      file_id   = 0;
    ULONG      file_size = 0;
    slim_char  *split_file_name  = NULL;
    FILE_INFO file_information;

    status = GetFileOpenModeFFS(in_flag, &open_mode, &create);
    if(status == OK)
    {
        if(create == TRUE)
        {
            ffs_error = CreateFileUsingFFS(in_fname, open_mode, &file_id);
        }
        else
        {
             /* "//" authority path "?" query "#" fragment */
             /* Ex file:///C:/test/sunspider/sunspider-results.html?{"3d-cube":[407],"3d-morph":[344],"3d-raytrace":[422]} */
             /* File name may contain page parameters "?" as input */
             /* in that case the file name has to be split before opening */

             split_file_name = NetfrontMemory_Malloc(strlen((char*)in_fname) + 1);
             if(split_file_name != NULL)
             {
                 strcpy((char*)split_file_name, (char*)in_fname);
                 token     = (UBYTE*)strtok((char*)split_file_name, "?");
                 ffs_error = APIFFS_Open(token, open_mode, file_size, create, &file_id, 0);
                 NetfrontMemory_Free(split_file_name);
             }
             else
             {
                 NF_ERROR_DBG(("FileOpenFFS: Unable to split the file [%s] - NetfrontMemory_Malloc Failed", in_fname));
             }
         }
         if(ffs_error == FFS_ERR_OK)
         {
             APIFFS_GetFileSize(file_id, &file_size);

             file_information.file_id = file_id;
             file_information.file_start_buf = NULL;
             file_information.file_size = file_size;
             file_information.fs_module = FS_MODULE_FFS;
             file_information.ofs_obj_status = OFS_OBJECT_ACQUIRED;

             ret = AddFileInfoToList(&file_information);
             if(ret == -1)
             {
                 NF_ERROR_DBG(("FileOpenFFS: AddFileInfoToList has failed"));
                 APIFFS_Close(file_id);
             }
         }
         else if (ffs_error == FFS_ERR_FILE_NOT_FOUND)
         {
             ret = FILE_OPEN_ERROR_NOT_FOUND;
         }
    }
    return ret;
}

/*****************************************************************************
 * FileOpen_OFS()
 * Open the file using OFS
 * Please see the detail discription in slimFileOpenPeer
 *****************************************************************************/
static slim_int FileOpenOFSSync(slim_char *in_fname, slim_int in_flag)
{
    STATUS status              = OK;
    UBYTE file_open_mode[FILE_OPEN_MODE_SIZE] = {0};
    slim_int ret               = -1;
    slim_char  *token          = NULL;
    BOOLEAN   file_create      = FALSE;
	UBYTE     *file_start_buf  = NULL;
	ULONG     file_size        = 0;
	slim_char *split_file_name = NULL;
	OBJ_TAG   file_id = 0;
	FILE_INFO file_information;

	status = GetFileOpenModeOFSSync(in_flag, file_open_mode, &file_create);
	if(status == OK)
	{
	    /* "//" authority path "?" query "#" fragment */
		/* Ex file:///C:/test/sunspider/sunspider-results.html?{"3d-cube":[407],"3d-morph":[344],"3d-raytrace":[422]} */
		/* File name may contain page parameters "?" as input */
		/* in that case the file name has to be split before opening */


		split_file_name = NetfrontMemory_Malloc(strlen((char*)in_fname) + FILE_SCHEMA_LEN );
		if(split_file_name != NULL)
		{
	        APIStrCpy(split_file_name, (UBYTE*)FILE_SCHEMA);
			APIStrCat(split_file_name, in_fname);

			token  = (UBYTE*)strtok((char*)split_file_name, "?");
			status = APIOfsObjectOpenSync(token,file_open_mode, &file_start_buf, &file_size, &file_id);
			NetfrontMemory_Free(split_file_name);
		}
		else
		{
			status = ERROR;
			NF_ERROR_DBG(("FileOpenOFSSync: Unable to split the file [%s] - NetfrontMemory_Malloc Failed", in_fname));
		}
		if(status == OK)
		{
			file_information.file_id = file_id;
			file_information.file_start_buf = file_start_buf;
			file_information.file_size = file_size;
			file_information.fs_module = FS_MODULE_OFS_SYNC;
			file_information.ofs_obj_status = OFS_OBJECT_ACQUIRED;

			ret = AddFileInfoToList(&file_information);
			if(ret == -1)
			{
			    NF_ERROR_DBG(("FileOpenOFSSync: AddFileInfoToList has failed"));
			    APIOfsObjectClose(file_id);
	        }
		}
		else
		{
            NF_ERROR_DBG(("FileOpenOFSSync: APIOfsObjectOpenSync failed"));
		}
	}
    return ret;
}

static slim_int FileOpenOFSAsync(slim_char *in_fname, slim_int in_flag)
{

    STATUS status = ERROR;
    FILE_INFO file_information;
    OBJ_TAG object_tag = 0;
    slim_int ret_val = SLIM_E_GENERIC;
    slim_char* new_fname = slim_nil;
    slim_int new_fname_length = 0;

    NF_DBG(("FileOpenOFSAsync: url is [%s]", in_fname));

    /* handle the file url if url is in form dvb:// */
    if ((0 == strncmp((char *)in_fname, DVB_LOWER_CASE_IDENTIFIER, DVB_IDENTIFIER_LEN))
        || (0 == strncmp((char *)in_fname, DVB_UPPER_CASE_IDENTIFIER, DVB_IDENTIFIER_LEN)))
    {
        status = APIStrLen(in_fname, (USHORT *)&new_fname_length);
        if (status == OK)
        {
            new_fname = NetfrontMemory_Malloc(new_fname_length + 1);
            if (new_fname != NULL)
            {
                sprintf((char *)new_fname, "%s", DSMCC_LOWER_CASE_IDENTIFIER);
                APIStrnCpy(new_fname + DSMCC_IDENTIFIER_LEN, in_fname + DVB_IDENTIFIER_LEN, (new_fname_length - DVB_IDENTIFIER_LEN));
                NF_DBG(("FileOpenOFSAsync: Modified url is [%s]", new_fname));
                status = APIOfsObjectOpen(new_fname, (UBYTE *)OFS_FILE_OPEN_MODE_READ, 0, &object_tag);
                NetfrontMemory_Free(new_fname);
            }
            else
            {
                NF_ERROR_DBG(("FileOpenOFSAsync: url conversion not possible as NetfrontMemory_Malloc failed"));
            }
        }
    }
    else
    {
        status = APIOfsObjectOpen(in_fname, (UBYTE *)OFS_FILE_OPEN_MODE_READ, 0, &object_tag);
    }

    if (status == OK)
    {
        file_information.file_id = object_tag;
        file_information.file_start_buf = NULL;
        file_information.file_size = 0;
        file_information.fs_module = FS_MODULE_OFS_ASYNC;
        file_information.ofs_obj_status = OFS_OBJECT_ACQUIRE_REQUEST_INITIATED;
        ret_val = AddFileInfoToList(&file_information);
        if (ret_val == -1)
        {
             NF_ERROR_DBG(("FileOpenOFSAsync: AddFileInfoToList has failed"));
        }
    }
    else
    {
        NF_ERROR_DBG(("FileOpenOFSAsync: APIOfsObjectOpen failed"));
        ret_val = -1;
    }
    return ret_val;
}


/*****************************************************************************
 * FileOpen_BFS()
 * Open the file using BFS
 * Please see the detail discription in slimFileOpenPeer
 *****************************************************************************/
static slim_int FileOpenBFS(slim_char *in_fname, slim_int in_flag)
{
    STATUS status        = ERROR;
    UBYTE file_open_mode[FILE_OPEN_MODE_SIZE] = {0};
    UBYTE *file_name     = NULL;
    slim_int ret         = SLIM_E_GENERIC;
    ULONG file_id        = 0;
    ULONG file_size      = 0;
    ULONG len            = 0;
    FILE_INFO file_information;

    status = GetFileOpenModeBFS(in_flag, file_open_mode);
    if(status == OK)
    {
        APIStrLen((UBYTE *)in_fname, (USHORT *)&len);
        file_name = NetfrontMemory_Malloc(len + BFS_FILE_SCHEMA_LEN);
        if(file_name != NULL)
        {
            memset(file_name, 0, (len + BFS_FILE_SCHEMA_LEN));
            APIStrCpy(file_name, (UBYTE*)BFS_FILE_SCHEMA);
            APIStrCat(file_name, in_fname);
            status = APIOfsObjectOpen(file_name, file_open_mode, file_size, &file_id);
            NetfrontMemory_Free(file_name);
            file_name = NULL;
        }
        else
        {
            status = ERROR;
            NF_ERROR_DBG(("FileOpenBFS: Memory alloction failed"));
        }

       if(status == OK)
       {
           file_information.file_id = file_id;
           file_information.file_start_buf = NULL;
           file_information.file_size = file_size;
           file_information.fs_module = FS_MODULE_BFS;
           file_information.ofs_obj_status = OFS_OBJECT_ACQUIRED;

           ret = AddFileInfoToList(&file_information);
           if(ret == -1)
           {
               NF_ERROR_DBG(("FileOpenBFS: AddFileInfoToList failed"));
               APIOfsObjectClose(file_id);
           }
       }
       else
       {
           NF_ERROR_DBG(("FileOpenBFS: APIOfsObjectOpen failed status[%d]", status));
       }
   }
   else
   {
        NF_ERROR_DBG(("FileOpenBFS: GetFileOpenModeBFS failed status[%d]", status));
   }
   return ret;
}

static slim_int FileReadFFS(FILE_INFO* in_file_info, void *out_buf, slim_int in_len)
{
	STATUS      status          =   ERROR;
    ULONG       file_size       =   in_file_info->file_size;
    slim_int    read_length     =   -1;

    if (file_size > 0)
    {
        if ((file_size - in_file_info->current_offset) < in_len)
        {
            read_length = file_size - in_file_info->current_offset;
        }
        else
        {
            read_length = in_len;
        }

		if (read_length > 0)
        {
			status = APIFFS_Read(in_file_info->file_id, in_file_info->current_offset, out_buf, (ULONG *)&read_length);
            if (status == FFS_ERR_OK)
            {
				in_file_info->current_offset += read_length;
            }
            else if (status == FFS_ERR_END_OF_FILE)
            {
                read_length = 0; /* reached end of file */
            }
            else
            {
                NF_ERROR_DBG(("FileReadFFS: Error in file reading"));
                read_length = -1; /* error in reading */
            }
        }

	}
	else
	{
	    NF_ERROR_DBG(("FileReadFFS: File size is NOT greater than 0"));
	}
	return read_length;
}


static slim_int FileReadOFSSync(FILE_INFO* in_file_info, void *out_buf, slim_int in_len)
{
    slim_int    read_length     =   -1;

    if ((in_file_info->file_size - in_file_info->current_offset) < in_len)
	{
		read_length = in_file_info->file_size - in_file_info->current_offset;
	}
	else
	{
		read_length = in_len;
	}
	if(read_length > 0)
	{
		memcpy(out_buf, in_file_info->file_start_buf + in_file_info->current_offset , read_length);
		in_file_info->current_offset += read_length;
	}

    return read_length;
}

static slim_int FileReadOFSAsync(FILE_INFO* in_file_info, void *out_buf, slim_int in_len)
{
    slim_int ret_val = SLIM_E_GENERIC;
    ULONG data_size = 0;
    ULONG current_offset = 0;
    ULONG bytes_remaining = 0;

    /* First check the status of the object */
    switch(in_file_info->ofs_obj_status)
    {

        case OFS_OBJECT_ACQUIRED:
            data_size = in_file_info->file_size;
            current_offset = in_file_info->current_offset;
            bytes_remaining = data_size - current_offset;
            if (bytes_remaining)
            {
                /* if max bytes (in_len) is greater than or equal to bytes remaining to read */
                if (in_len >= bytes_remaining)
                {
                    in_len = bytes_remaining;
                }
                memcpy(out_buf, in_file_info->file_start_buf + current_offset, in_len);
                in_file_info->current_offset+= in_len;
                ret_val = in_len;
            }
            else
            {
                ret_val = SLIM_E_EOF;
            }
            break;

        case OFS_OBJECT_ACQUIRE_REQUEST_INITIATED:
            ret_val = SLIM_E_WOULDBLOCK;
            break;


        case OFS_OBJECT_NOT_ACQUIRED:
        default:
            NF_ERROR_DBG(("FileReadOFSAsync: OFS_OBJECT_NOT_ACQUIRED or default"));
            break;
    }
    NF_DBG(("FileReadOFSAsync: read_length = %d", ret_val));
    return ret_val;
}


static slim_int FileReadBFS(FILE_INFO* in_file_info, void *out_buf, slim_int in_len)
{
    STATUS status        = ERROR;
    slim_int ret         = SLIM_E_GENERIC;
    ULONG read_length = 0;

    if((in_file_info != NULL) && (in_file_info->file_id))
    {
        status = APIOfsObjectReadData(in_file_info->file_id, (UBYTE*)out_buf, in_len, TRUE, &read_length);
        if(status == OK)
        {
            ret = (slim_int)read_length;
        }
        else if(status == ERR_OFS_END_OF_FILE)
        {
            ret = read_length;
        }
        else
        {
            NF_ERROR_DBG(("FileReadBFS: APIOfsObjectReadData failed status[%d]", status));
        }
    }
    else
    {
        NF_ERROR_DBG(("FileReadBFS: Invalid File "));
    }
    NF_DBG(("FileReadBFS: read_length = %d", ret));
    return ret;
}

static slim_int FileWriteFFS(FILE_INFO* in_file_info, void *in_buf, slim_int in_len)
{
	FFS_ERROR err = FFS_ERR_OK;
	slim_int  ret = -1;
	err = APIFFS_Write(in_file_info->file_id, in_file_info->current_offset, in_buf, in_len, 0);
	if(err == FFS_ERR_OK)
	{
		in_file_info->current_offset += in_len;
		ret = in_len;
	}
	else
	{
	    NF_ERROR_DBG(("FileWriteFFS: APIFFS_Write returned ERROR"));
	}
	return ret ;
}

static slim_int FileWriteOFSSync(FILE_INFO* in_file_info, void *in_buf, slim_int in_len)
{
    NF_ERROR_DBG(("FileWriteOFSSync: NOT SUPPORTED"));
    /* Currently this feature is not supported by Core*/
    return -1;
}

static slim_int FileWriteBFS(FILE_INFO* in_file_info, void *in_buf, slim_int in_len)
{
    STATUS status         = ERROR;
    slim_int  ret         = SLIM_E_GENERIC;
    ULONG write_length = 0;

    if((in_file_info != NULL) && (in_file_info->file_id))
    {
        status = APIOfsObjectWriteData(in_file_info->file_id, (const UBYTE *)in_buf, in_len, TRUE, &write_length);
        if(status == OK)
        {
            ret = (slim_int)write_length;
        }
        else
        {
            NF_ERROR_DBG(("FileWriteBFS: APIOfsObjectWriteData failed status[%d]", status));
        }
    }
    else
    {
        NF_ERROR_DBG(("FileWriteBFS: Invalid File"));
    }
    NF_DBG(("FileWriteBFS: write_length = %d", ret ));
    return ret ;
}

static slim_int FileSeekFFS(FILE_INFO* in_file_info, slim_int in_offset, slim_int in_origin)
{
	slim_int ret    = -1;
	ULONG file_size = 0;
	FFS_ERROR ffs_error = FFS_ERR_OK;

	ffs_error = APIFFS_GetFileSize(in_file_info->file_id, &file_size);
	if(ffs_error == FFS_ERR_OK)
	{
		in_file_info->file_size = file_size;
		ret = SetCurrentOffsetOfFile(in_file_info, in_offset, in_origin);
	}
	else
	{
	    NF_ERROR_DBG(("FileSeekFFS: APIFFS_GetFileSize returned ERROR"));
	}
	return ret;
}

static slim_int FileSeekOFSSync(FILE_INFO* in_file_info, slim_int in_offset, slim_int in_origin)
{
	slim_int ret = -1;
	ret = SetCurrentOffsetOfFile(in_file_info, in_offset, in_origin);
	return ret;
}

static slim_int FileSeekBFS(FILE_INFO* in_file_info, slim_int in_offset, slim_int in_origin)
{
    STATUS status           = ERROR;
    slim_int ret            = SLIM_E_GENERIC;
    OFS_SEEK_MODE seek_type = OFS_SEEK_SET;
    MW_LONG64 offset = {{0}};

    if((in_file_info != NULL) && (in_file_info->file_id))
    {
        switch(in_origin)
        {
            case SLIM_SEEK_SET:
                seek_type = OFS_SEEK_SET;
                break;
            case SLIM_SEEK_CUR:
                seek_type = OFS_SEEK_CURRENT;
                break;
            case SLIM_SEEK_END:
                seek_type = OFS_SEEK_END;
                break;
            default:
                ret = -1;
                break;
        }

        offset.data[0] = (LONG)in_offset;

        status = APIOfsObjectSeek(in_file_info->file_id, seek_type, &offset);
        if(status == OK)
        {
            ret = in_offset;
        }
        else
        {
            NF_ERROR_DBG(("FileSeekBFS: APIOfsObjectSeek failed status[%d]", status));
        }
    }
    NF_DBG(("FileSeekBFS:ret: %d", ret));
    return ret;
}

static slim_int FileDeleteFFS(slim_char *in_fname)
{
	FFS_ERROR err = FFS_ERR_OK;
    slim_int ret  = SLIM_E_OK;

    err = APIFFS_Delete(in_fname);
    NF_DBG(("FileDeleteFFS: Delete File [%s] ",in_fname));
    if (err == FFS_ERR_OK)
    {
		ret = SLIM_E_OK;
    }
    else
    {
        NF_ERROR_DBG(("FileDeleteFFS: APIFFS_Delete failed"));
		ret = SLIM_E_GENERIC;
    }
	return ret;
}

static slim_int FileDeleteOFSSync(slim_char *in_fname)
{
    return SLIM_E_GENERIC;
}

static slim_int FileDeleteBFS(slim_char *in_fname)
{
    STATUS status        = ERROR;
    USHORT  len           = 0;
    slim_int ret         = SLIM_E_GENERIC;
    UBYTE *file_name     = NULL;

    APIStrLen((const UBYTE *)in_fname, &len);
    file_name = NetfrontMemory_Malloc(len + BFS_FILE_SCHEMA_LEN);

    if(file_name != NULL)
    {
         memset(file_name, 0, (len + BFS_FILE_SCHEMA_LEN));
         APIStrCpy(file_name, (UBYTE*)BFS_FILE_SCHEMA);
         APIStrCat(file_name, in_fname);
         status = APIOfsObjectRemove(file_name);
         NetfrontMemory_Free(file_name);
         file_name = NULL;
         if(status == OK)
         {
            ret = SLIM_E_OK;
         }
         else
         {
            NF_ERROR_DBG(("FileDeleteBFS: APIOfsObjectRemove failed status[%d], status"));
            ret = SLIM_E_GENERIC;
         }
    }
    else
    {
        status = ERROR;
        NF_ERROR_DBG(("FileDeleteBFS: Memory alloction failed"));
    }
    NF_DBG(("FileDeleteBFS: ret = %d",ret));
    return ret;
}

static void FileCloseFFS(FILE_INFO* in_file_info)
{
    APIFFS_Close(in_file_info->file_id );
    RemoveFileInfoFromList(in_file_info);
}

static void FileCloseOFSSync(FILE_INFO* in_file_info)
{
    APIOfsObjectClose(in_file_info->file_id);
    RemoveFileInfoFromList(in_file_info);
}


static void FileCloseOFSAsync(FILE_INFO* in_file_info)
{
    APIOfsObjectClose(in_file_info->file_id);
    RemoveFileInfoFromList(in_file_info);
}

static void FileCloseBFS(FILE_INFO* in_file_info)
{
    APIOfsObjectClose(in_file_info->file_id);
    RemoveFileInfoFromList(in_file_info);
}

static FFS_ERROR CreateFileUsingFFS(slim_char *in_fname, slim_int in_fmode, ULONG *in_file_id)
{
	FFS_ERROR ret = FFS_ERR_FILE;
	ULONG file_size = 0;
	FS_MODULE fs_module = FS_MODULE_OFS_SYNC;   /*by default try to get file from OFS module*/
	UBYTE *file_name = NULL;

	if(NETFRONTCONFIG_IsPersistantCookie() == TRUE)
	{
		file_name = GetFileLocationAndModule((UBYTE*)NETFRONT_COOKIES_FILE_NAME,&fs_module);

	    if (strcmp((char*)file_name, (char*)in_fname) == 0)
	    {
	        NF_ENGINE_API_saveCookiesToBuffer(nfc.engine_instance.appEzFront, NULL, (slim_int *)&file_size);
			APIFFS_Delete(file_name);
	        ret = APIFFS_Open(file_name, in_fmode, file_size, TRUE, in_file_id, 0);

	    }
	}
	return ret;
}


static STATUS GetFileOpenModeFFS(slim_int in_flag, slim_int* open_mode, BOOLEAN* file_create)
{
	STATUS status = OK;

	switch (in_flag & (SLIM_STREAM_READ|SLIM_STREAM_WRITE|SLIM_STREAM_READWRITE))
	{
		case SLIM_STREAM_READ:
			*open_mode = O_RDONLY;
			break;
		case SLIM_STREAM_WRITE:
			*open_mode = O_WRONLY;
			break;
		case SLIM_STREAM_READWRITE:
			*open_mode = O_RDWR;
			break;
		default:
			/*invalid acces mode : error*/
			status = ERROR;
			break;
	}

	switch ( in_flag & ( SLIM_STREAM_CREATE | SLIM_STREAM_TRUNCATE | SLIM_STREAM_EXCLUSIVE ) )
	{
		case SLIM_STREAM_CREATE:
			/* If TRUE, the file is created.  If a file
			* already exists with the same name error FFS_ERR_FILE_EXISTS is
			* generated..Ok but does it open the file anyway? :P
			*/
			*file_create = TRUE;
			break;
		case SLIM_STREAM_CREATE | SLIM_STREAM_TRUNCATE:
			/* if file doesnot exists create a new one
			if it exists, open it and set the size to Zero!
			*/
			*file_create = TRUE;
			break;
		case SLIM_STREAM_TRUNCATE:
			/* create   : If FALSE, the file must already exist
			*           otherwise the error FFS_ERR_FILE_NOT_FOUND is
			*           generated.
			*/
			*file_create = FALSE;
			/* if file exists, open the file and set the size to zero */
			*open_mode = O_WRONLY;
			break;
		case SLIM_STREAM_CREATE  | SLIM_STREAM_EXCLUSIVE:
		case SLIM_STREAM_CREATE | SLIM_STREAM_TRUNCATE | SLIM_STREAM_EXCLUSIVE:
			*file_create = FALSE;
			*open_mode   = O_RDWR;
			break;
		default:
			*file_create = FALSE;
			break;
	}
	return status ;
}



static STATUS GetFileOpenModeOFSSync(slim_int in_flag, UBYTE *open_mode, BOOLEAN* file_create)
{
	STATUS status = OK;

	switch(in_flag & (SLIM_STREAM_READ|SLIM_STREAM_WRITE|SLIM_STREAM_READWRITE))
	{
		case SLIM_STREAM_READ:
			APIStrCpy(open_mode, (UBYTE*)OFS_FILE_OPEN_MODE_READ);
			break;
		case SLIM_STREAM_WRITE:
			APIStrCpy(open_mode, (UBYTE*)OFS_FILE_OPEN_MODE_WRITE);
			status = ERROR; /*Currently write mode is not supported from core, once supported make status=OK */
			break;
		case SLIM_STREAM_READWRITE:
			APIStrCpy(open_mode, (UBYTE*)OFS_FILE_OPEN_MODE_NONE);
			status = ERROR;
			break;
		default:
			/*invalid acces mode : error*/
			APIStrCpy(open_mode, (UBYTE*)OFS_FILE_OPEN_MODE_NONE);
			status = ERROR;
			break;
	}

	switch ( in_flag & ( SLIM_STREAM_CREATE | SLIM_STREAM_TRUNCATE | SLIM_STREAM_EXCLUSIVE ) )
	{
		case SLIM_STREAM_CREATE:
			/* If TRUE, the file is created.  If a file
			* already exists with the same name error FFS_ERR_FILE_EXISTS is
			* generated..Ok but does it open the file anyway? :P
			*/
			*file_create = TRUE;
			break;
		case SLIM_STREAM_CREATE | SLIM_STREAM_TRUNCATE:
			/* if file doesnot exists create a new one
			if it exists, open it and set the size to Zero!
			*/
			*file_create = TRUE;
			break;
		case SLIM_STREAM_TRUNCATE:
			/* create   : If FALSE, the file must already exist
			*           otherwise the error FFS_ERR_FILE_NOT_FOUND is
			*           generated.
			*/
			*file_create = FALSE;
			/* if file exists, open the file and set the size to zero */
			/*Currently this is not supported by OFS*/
			APIStrCpy(open_mode, (UBYTE*)OFS_FILE_OPEN_MODE_NONE);
			break;
		case SLIM_STREAM_CREATE  | SLIM_STREAM_EXCLUSIVE:
		case SLIM_STREAM_CREATE | SLIM_STREAM_TRUNCATE | SLIM_STREAM_EXCLUSIVE:
			*file_create = FALSE;
			/*Currently this is not supported by OFS i.e. read - write */
			APIStrCpy(open_mode, (UBYTE*)OFS_FILE_OPEN_MODE_NONE);
			break;
		default:
			*file_create = FALSE;
			break;
	}
	return status ;
}

static STATUS GetFileOpenModeBFS(slim_int in_flag, UBYTE *open_mode)
{
    STATUS status = OK;

    switch(in_flag & (SLIM_STREAM_READ|SLIM_STREAM_WRITE|SLIM_STREAM_READWRITE))
    {
        case SLIM_STREAM_READ:
             APIStrCpy(open_mode, (UBYTE*)BFS_FILE_OPEN_MODE_READ);
             break;
        case SLIM_STREAM_WRITE:
             APIStrCpy(open_mode, (UBYTE*)BFS_FILE_OPEN_MODE_WRITE);
             break;
        case SLIM_STREAM_READWRITE:
             APIStrCpy(open_mode, (UBYTE*)BFS_FILE_OPEN_MODE_READ_WRITE);
             break;
        default:
             status = ERROR; /*invalid access mode*/
             break;
    }

    switch (in_flag & (BFS_FILE_CREATE_W_MODE | BFS_FILE_CREATE_RW_MODE | BFS_FILE_CREATE_W_TRUNCATE_MODE))
    {
        case BFS_FILE_CREATE_W_MODE:
             APIStrCpy(open_mode, (UBYTE*)BFS_FILE_OPEN_MODE_WRITE);
             break;
        case BFS_FILE_CREATE_RW_MODE:
             APIStrCpy(open_mode, (UBYTE*)BFS_FILE_OPEN_MODE_WRITE_FROM_BEGINNING);
             break;
        case BFS_FILE_CREATE_W_TRUNCATE_MODE:
             APIStrCpy(open_mode, (UBYTE*)BFS_FILE_OPEN_MODE_WRITE);
             break;
        default:
             break;

    }
    NF_DBG(("GetFileOpenModeBFS: GetFileOpenModeBFS status = %d", status));
    return status ;
}

static slim_int SetCurrentOffsetOfFile(FILE_INFO* in_file_info, slim_int in_offset, slim_int in_origin)
{
    slim_int ret    = -1;
    switch (in_origin)
    {
        case SLIM_SEEK_SET:
        if(in_offset >= 0 && in_offset <= in_file_info->file_size )
        {
            in_file_info->current_offset = in_offset;
            ret = 0;
        }
        break;
        case SLIM_SEEK_CUR:
        if(in_offset >= 0)
        {
            if((in_offset + in_file_info->current_offset) <= in_file_info->file_size )
            {
                in_file_info->current_offset += in_offset;
                ret = 0;
            }
        }
        else
        {
            if((in_offset + in_file_info->current_offset) > 0)
            {
                in_file_info->current_offset += in_offset;
                ret = 0;
            }
        }
        break;
        case SLIM_SEEK_END:
        if(in_offset < 0)
        {
            if(( in_offset + in_file_info->file_size) > 0)
            {
                in_file_info->current_offset = in_file_info->file_size + in_offset;
                ret = 0;
            }
        }
        break;
        default:
        ret = -1;
        break;
    }
    return ret;
}

static slim_int FileOpenRES(slim_char *in_fname, slim_int in_flag)
{
    BOOLEAN is_same_name = FALSE;
    USHORT file_index = 0;
    slim_int file_id = SLIM_E_GENERIC;
    FILE_INFO file_information;

    while (nf_filesys[file_index].file_start != NULL)
    {
        APIStrCmp(nf_filesys[file_index].filename, in_fname, &is_same_name);
        if (is_same_name == TRUE)
        {
            file_information.file_id = file_index;
            file_information.file_start_buf = (UBYTE*) nf_filesys[file_index].file_start;
            file_information.file_size = nf_filesys[file_index].file_length;
            file_information.fs_module = FS_MODULE_RES;
            file_information.ofs_obj_status = OFS_OBJECT_STATUS_NOT_APPLICABLE;

            file_id = AddFileInfoToList(&file_information);
            break;
        }
        file_index++;
    }

    return file_id;
}

static slim_int FileReadRES(FILE_INFO* in_file_info, void *out_buf, slim_int in_len)
{
    slim_int read_length = SLIM_E_GENERIC;

    if ((in_file_info->file_size - in_file_info->current_offset) < in_len)
    {
        read_length = in_file_info->file_size - in_file_info->current_offset;
    }
    else
    {
        read_length = in_len;
    }

    if (read_length > 0)
    {
        memcpy(out_buf, in_file_info->file_start_buf + in_file_info->current_offset , read_length);
        in_file_info->current_offset += read_length;
    }

    return read_length;
}

static slim_int FileWriteRES(FILE_INFO* in_file_info, void *in_buf, slim_int in_len)
{
    return SLIM_E_GENERIC;
}

static slim_int FileSeekRES(FILE_INFO* in_file_info, slim_int in_offset, slim_int in_origin)
{
    slim_int ret = SLIM_E_GENERIC;

    ret = SetCurrentOffsetOfFile(in_file_info, in_offset, in_origin);

    return ret;
}

static slim_int FileDeleteRES(slim_char *in_fname)
{
    return SLIM_E_GENERIC;
}

static void FileCloseRES(FILE_INFO* in_file_info)
{
    RemoveFileInfoFromList(in_file_info);
}

static int ShiftFromCurrentLocation(UBYTE *src, BOOLEAN *is_root_dir, BOOLEAN *is_current_dir, NFFILE_RELATIVE_PATH *directory)
{
    UBYTE *ptr = NULL;
    USHORT count = 0;

    *is_root_dir = FALSE;
    *is_current_dir = FALSE;
    /* number of ../ present in the relative URL
    * This is required to know the shift in refernce URL
    * Currently only ./ and ../ is supported if present only at beginning of URL not in between URL
    * Combination of ./../ is also not supported as of now.
    */
    ptr = (UBYTE *)strstr((const char *)src, (const char *)"../");
    while (ptr != NULL)
    {
        count++;
        ptr = (UBYTE *)strstr((const char *)ptr + 3, (const char *)"../");
    }
    if (count == 0)
    {
        /* To check if ./ is present in the relative URL
        * This is required to know the shift in reference URL */
        ptr = (UBYTE *)strstr((const char *)src, (const char *)"./");
        if (ptr != NULL)
        {
            count++;
            *directory = NFFILE_RELATIVE_CURRENT_DIR;
        }
        else
        {
            NF_DBG(("ShiftFromCurrentLocation: ./ is not present"));
        }
        if (count == 0)
        {
            /* ../ or ./ is not present so might be it is curent dir or root dir */
            ptr = (UBYTE *)strstr((const char *)src, (const char *)"/");
            if (ptr == src)
            *is_root_dir = TRUE;
            else
            *is_current_dir = TRUE;
        }
    }
    else
    {
        *directory = NFFILE_RELATIVE_PREVIOUS_DIR;
    }
    return count;
}

static int FindPostionForAbsoluteURLFromPaneURL(UBYTE *src, int count, BOOLEAN is_root_dir, BOOLEAN is_current_dir, NFFILE_RELATIVE_PATH directory)
{
    UBYTE *ptr = NULL;
	UBYTE *next = NULL;
    SHORT ret = 0;
    USHORT len = 0;
    BOOLEAN is_http = FALSE;
	UBYTE temp[12];
	SHORT str_index = 0;
	USHORT ptr_count = 0,
	       count_val = 0;
	BOOLEAN is_stb_ffs = FALSE;
	BOOLEAN is_stb_bfs = FALSE;
	BOOLEAN is_nds_ext = FALSE;

	/*refernce URL need to be evaluted i.e. if it is
	* http:// or https:// or file:/ or file:///
	*/
    ptr = (UBYTE *)strstr((const char *)src, (const char *)"://");
    if(ptr != NULL && (tolower(src[0]) == 'h'))
    {
        ret = (ptr + 3) - src;
        is_http = TRUE;
    }
    else
    {
    	ptr = (UBYTE *)strstr((const char *)src, (const char *)":///");
		if(ptr != NULL)
		{
	        ptr_count = 4;
		}
		else
		{
            ptr = (UBYTE *)strstr((const char *)src, (const char *)":/");
            ptr_count = 2;
		}
        if(ptr != NULL)
        {
            if (is_root_dir == TRUE)
            {

				/*if it is file:/  it evaluate the URL
				* falls under which sub file schema
				*/
                APIStrnCpy(temp, ptr + ptr_count, 8);
				temp[7] = '\0';
                APIStrCmp(temp, (const UBYTE *)"STB_FFS", &is_stb_ffs);
                APIStrCmp(temp, (const UBYTE *)"STB_BFS", &is_stb_bfs);
                APIStrCmp(temp, (const UBYTE *)"NDS_EXT", &is_nds_ext);

                if (is_stb_ffs || is_stb_bfs || is_nds_ext)
                {
                    ptr_count += 8;
                    ret = (ptr + ptr_count) - src;
                }
            }
            else
            {
                ret = (ptr + ptr_count) - src;
            }
        }
        else
        {
            ret = -1;
        }
    }
    if(is_http == TRUE)
    {
	   /*http url sig is 'http:// IP /' need to shift after IP '/' */
        ptr = (UBYTE *)strstr((const char *)(src + ret), (const char *)"/");
		if(ptr == NULL)
		{
			APIStrLen(src, (USHORT *)&ret);

		}
		else
		{
			ptr++;
			ret = ptr - src;
		}

    }
    else
    {
		if(ret == -1)
		{
			ret = 0;
		}
		ptr = src + ret;

    }
    if(is_root_dir == TRUE)
    {
		/*root dir relative URL start from '/' so need to reduce the location otherwise
		* while copying the URL it will be //
		*/
		if(ret > 0)
		{
			ret--;
		}
		else
		{
			ret = 0;
		}
    }
    else if (is_current_dir == TRUE)
    {
        if (NULL != ptr)
        {
    		/*curent dir, from the refrence URL last char we have to traverse in back word direction
    		* until '/' this is reached.
    		*/
            APIStrLen(ptr, &len);
            while(len > 0 && ptr[len - 1] != '/')
               len--;
            ptr = ptr + len;
            ret =  ptr - src;
        }
    }
    else
    {
        /*This is a relative URL so from reference URL last char it should
        * go that number of '/' back
        */
        next = ptr;
        while (next != NULL)
        {
            /* To find number of occurances for '/' */
            next = (UBYTE*)strstr((const char*)next, (const char*)"/");
            if (next != NULL)
            {
                count_val++;
                next++;
            }
        }
        APIStrLen(ptr, &len);
        if (directory == NFFILE_RELATIVE_PREVIOUS_DIR)
        {
            count = count_val - count;
        }
        else
        {
            count = count_val;
        }
        for (str_index =0; str_index < len && count > 0; str_index++)
        {
            if (ptr[str_index] == '/')
            {
                count--;
            }
        }
        ptr = ptr + str_index;
        ret = ptr - src;
    }
    return ret;
}


