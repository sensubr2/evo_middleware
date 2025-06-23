/******************************************************************************
*           Copyright (c) 2013       : CISCo systems inc                      *
*                                                                             *
*            P R O P R I E T A R Y       C O N F I D E N T I A L              *
*******************************************************************************
* The copyright of this document is vested in News Digital Systems Ltd.       *
* without whose prior written permission its contents must not be published,  *
* adapted or reproduced in any form or disclosed or issued to any third party.*
*******************************************************************************
*                                                                             *
*  Project Name        :  AppEngine                                           *
*  Task/Module Name    :  Content Listing  module                             *
*  File Name           :  devicecontentlisting.c                              *
*  Author              :  Sairam                                              *
*  Originated          :                                                      *
*                                                                             *
*  Description         :   This module interacts with USB device & gets the   *
*                           content
*                                                                             *
*******************************************************************************
*                                                                             *
*  Last Modification  (Ref. PVCS for Modification History)                    *
*  -------------------------------------------------------                    *
*  $Revision:          $$Author:           $$Date:                        $   *
*                                                                             *
******************************************************************************/

/* ANSI includes */
#include <time.h>
#include <stdio.h>
#include <stdint.h>
#include <stdbool.h>
#include <string.h>
#include <errno.h>
#include "sys/stat.h"
#include "dirent.h"

/* General includes */
#include "xtvtypes.h"
#include "ucos.h"

/* HDI includes */
#include "type.h"

/* API includes */
#include "apitype.h"

/* SafeC includes */
#include "safe_types.h"
#include "safe_lib_errno.h"
#include "safec_str_lib.h"
#include "safec_mem_lib.h"

/* AppEngine internal includes */
#include "devicecontentlisting.h"

/* Logger Macro*/
#if (defined _DEBUG  || defined WIN32)
    #define EPGE_DBG(params)  printf params;printf("\n")
#else
    #define EPGE_DBG(params)
#endif

/* Logger Macro*/
#if (defined _DEBUG  || defined WIN32)
#define EPGE_ENTRY_DBG(params) printf params;printf("\n")
#else
#define EPGE_ENTRY_DBG(params)
#endif

/* Logger Macro*/
#if (defined _DEBUG  || defined WIN32)
#define EPGE_EXIT_DBG(params) printf params;printf("\n")
#else
#define EPGE_EXIT_DBG(params)
#endif

#define CHAR_DOT '.'

/* Content list info for the active request content list query */
static CONTENT_LIST_INFO fcontent_list_info = {0, 0, 0, 0, NULL};

/* Used to generate Unique list id */
static ULONG fcontent_list_id = 0;

/* Supported list of video tags */
static FILE_TAGS fvideo_tags;
/* Supported list of Audio tags */
static FILE_TAGS faudio_tags;
/* Supported list of Image tags */
static FILE_TAGS fimage_tags;

static char** AllocateMemory(int filter_cnt)
{
    char **mem_ptr = NULL;
    int indx = 0;

    EPGE_ENTRY_DBG(("AllocateMemory"));

    mem_ptr = APIMalloc(filter_cnt * sizeof(char *));
    for(; indx < filter_cnt; indx++)
    {
        mem_ptr[indx] =  APIMalloc(MAX_FILTER_STRING_SIZE);
        memset(mem_ptr[indx], 0, MAX_FILTER_STRING_SIZE);
    }

    EPGE_DBG(("AllocateMemory: filter_cnt %d mem_ptr 0x%X", filter_cnt, mem_ptr));

    EPGE_EXIT_DBG(("AllocateMemory"));

    return mem_ptr;
}

static STATUS FillVideoFilters(void)
{
    STATUS status = NOT_OK;
    char *filtertypes = NULL;
    int indx = 0;
    int tagindx = 0;

    EPGE_ENTRY_DBG(("FillVideoFilters"));

    status = CLIENT_GetDeviceVideoFilterTypes(&filtertypes);
    if(OK == status)
    {
        EPGE_DBG(("FillVideoFilters filter %s", filtertypes));
        while(*filtertypes)
        {
            EPGE_DBG(("FillVideoFilters filter %c", *filtertypes));
            if(*filtertypes == ',')
            {
                fvideo_tags.tag[indx][tagindx] = 0;
                fvideo_tags.file_type[indx] = SET_VIDEO_CONTENT_FILE_TYPE(fvideo_tags.tag[indx]);
                EPGE_DBG(("FillVideoFilters tag %s filtype %d",
                    fvideo_tags.tag[indx], fvideo_tags.file_type[indx]));
                tagindx = 0;
                indx += 1;
                filtertypes++;
                continue;
            }
            if(NULL == fvideo_tags.tag)
            {
                fvideo_tags.tag = AllocateMemory(MAX_VIDEO_FILTERS);
                fvideo_tags.file_type = APIMalloc(MAX_VIDEO_FILTERS * sizeof(CONTENT_FILE_TYPE));
            }
            EPGE_DBG(("FillVideoFilters add char"));
            fvideo_tags.tag[indx][tagindx] = *filtertypes;

            filtertypes++;
            tagindx++;
        }
        fvideo_tags.tag[indx][tagindx] = 0;
        fvideo_tags.file_type[indx] = SET_VIDEO_CONTENT_FILE_TYPE(fvideo_tags.tag[indx]);
        fvideo_tags.tag_cnt = indx + 1;
        EPGE_DBG(("FillVideoFilters Tag %s filtype %d cnt %d",
            fvideo_tags.tag[indx], fvideo_tags.file_type[indx], fvideo_tags.tag_cnt));
    }

    EPGE_DBG(("FillVideoFilters: status %d", status));

    EPGE_EXIT_DBG(("FillVideoFilters"));

    return status;
}

static STATUS FillAudioFilters(void)
{
    STATUS status = NOT_OK;
    char *filtertypes = NULL;
    int indx = 0;
    int tagindx = 0;

    EPGE_ENTRY_DBG(("FillAudioFilters"));

    status = CLIENT_GetDeviceAudioFilterTypes(&filtertypes);
    if(OK == status)
    {
        EPGE_DBG(("FillAudioFilters filter %s", filtertypes));
        while(*filtertypes)
        {
            if(*filtertypes == ',')
            {
                faudio_tags.tag[indx][tagindx] = 0;
                faudio_tags.file_type[indx] = SET_AUDIO_CONTENT_FILE_TYPE(faudio_tags.tag[indx]);
                EPGE_DBG(("FillAudioFilters tag %s filtype %d",
                    faudio_tags.tag[indx], faudio_tags.file_type[indx]));
                tagindx = 0;
                indx += 1;
                filtertypes++;
                continue;
            }
            if(faudio_tags.tag == NULL)
            {
                faudio_tags.tag = AllocateMemory(MAX_AUDIO_FILTERS);
                faudio_tags.file_type = APIMalloc(MAX_AUDIO_FILTERS * sizeof(CONTENT_FILE_TYPE));
            }
            faudio_tags.tag[indx][tagindx] = *filtertypes;

            filtertypes++;
            tagindx++;
        }
        faudio_tags.tag[indx][tagindx] = 0;
        faudio_tags.file_type[indx] = SET_AUDIO_CONTENT_FILE_TYPE(faudio_tags.tag[indx]);
        faudio_tags.tag_cnt = indx + 1;
        EPGE_DBG(("FillAudioFilters Tag %s  filtype %d cnt %d",
            faudio_tags.tag[indx], faudio_tags.file_type[indx], faudio_tags.tag_cnt));
    }

    EPGE_DBG(("FillAudioFilters: status %d", status));
    EPGE_EXIT_DBG(("FillAudioFilters"));
    return status;
}

static STATUS FillImageFilters(void)
{
    STATUS status = NOT_OK;
    char *filtertypes = NULL;
    int indx = 0;
    int tagindx = 0;

    EPGE_ENTRY_DBG(("FillImageFilters"));

    status = CLIENT_GetDeviceImageFilterTypes(&filtertypes);
    if(OK == status)
    {
        EPGE_DBG(("FillImageFilters filter %s", filtertypes));
        while(*filtertypes)
        {
            if(*filtertypes == ',')
            {
                fimage_tags.tag[indx][tagindx] = 0;
                fimage_tags.file_type[indx] = SET_IMAGE_CONTENT_FILE_TYPE(fimage_tags.tag[indx]);
                EPGE_DBG(("FillImageFilters tag %s filtype %d",
                    fimage_tags.tag[indx], fimage_tags.file_type[indx]));
                tagindx = 0;
                indx += 1;
                filtertypes++;
                continue;
            }
            if(fimage_tags.tag == NULL)
            {
                fimage_tags.tag = AllocateMemory(MAX_IMAGE_FILTERS);
                fimage_tags.file_type = APIMalloc(MAX_IMAGE_FILTERS * sizeof(CONTENT_FILE_TYPE));
            }
            fimage_tags.tag[indx][tagindx] = *filtertypes;

            filtertypes++;
            tagindx++;
        }
        fimage_tags.tag[indx][tagindx] = 0;
        fimage_tags.file_type[indx] = SET_IMAGE_CONTENT_FILE_TYPE(fimage_tags.tag[indx]);
        fimage_tags.tag_cnt = indx+1;
        EPGE_DBG(("FillImageFilters Tag %s filtype %d cnt %d",
            fimage_tags.tag[indx], fimage_tags.file_type[indx], fimage_tags.tag_cnt));
    }

    EPGE_DBG(("FillImageFilters: status %d", status));
    EPGE_EXIT_DBG(("FillImageFilters"));
    return status;
}

static STATUS DeviceReadConfig(void)
{
    STATUS status = NOT_OK;

    EPGE_ENTRY_DBG(("DeviceReadConfig"));
    status = FillVideoFilters();
    if(status != OK)
    {
        EPGE_DBG(("Filling Video Filters Failed"));
    }

    status = FillAudioFilters();
    if(status != OK)
    {
        EPGE_DBG(("Filling Audio Filters Failed"));
    }

    status = FillImageFilters();
    if(status != OK)
    {
        EPGE_DBG(("Filling Image Filters Failed"));
    }

    EPGE_EXIT_DBG(("DeviceReadConfig"));
    return OK;
}

static bool IsMatchingFile(char * filename,
                                 USB_CONTENT_INFO *list_info,
                                 FILE_TAGS* file_tags)
{
    char *fileptr = NULL;
    char *filenameptr = NULL;
    int length = 0;
    errno_t error_no = EOK;
    int indx = 0;
    bool return_status = false;

    EPGE_ENTRY_DBG(("IsMatchingFile"));

    filenameptr = strrchr(filename, CHAR_DOT);
    if(filenameptr)
    {
        for(; indx < file_tags->tag_cnt; indx++)
        {
            length = strlen(file_tags->tag[indx]);

            error_no = strcasestr_s(filenameptr, MAX_FILE_NAME_LENGTH,
                    file_tags->tag[indx], length, &fileptr);

            EPGE_DBG(("IsMatchingFile: error_no %d str %s act %s fptr 0x%X", error_no, file_tags->tag[indx], filenameptr, fileptr));
            if((EOK == error_no) && (fileptr != NULL))
            {
                list_info->entry_info.file_type = file_tags->file_type[indx];
                strncpy(list_info->entry_info.self,
                        filename,
                        fileptr - filename);
                list_info->entry_info.self[fileptr - filename] = 0;
                return_status = true;
                break;
            }

            fileptr = NULL;
        }
    }

    EPGE_DBG(("IsMatchingFile: status %d", return_status));
    EPGE_EXIT_DBG(("IsMatchingFile"));
    return return_status;
}

static bool IsVideoFile(char * filename,
                             USB_CONTENT_INFO *list_info)
{
    bool return_status = false;

    EPGE_ENTRY_DBG(("IsVideoFile"));

    return_status = IsMatchingFile(filename,
                                   list_info,
                                   &fvideo_tags);

    EPGE_DBG(("IsVideoFile: status %d", return_status));
    EPGE_EXIT_DBG(("IsVideoFile"));
    return return_status;
}

static bool IsAudioFile(char * filename,
                             USB_CONTENT_INFO *list_info)
{
    bool return_status = false;

    EPGE_ENTRY_DBG(("IsAudioFile"));

    return_status = IsMatchingFile(filename,
                                   list_info,
                                   &faudio_tags);

    EPGE_DBG(("IsAudioFile: status %d", return_status));
    EPGE_EXIT_DBG(("IsAudioFile"));
    return return_status;
}

static bool IsImageFile(char * filename,
                             USB_CONTENT_INFO *list_info)
{
    bool return_status = false;

    EPGE_ENTRY_DBG(("IsImageFile"));

    return_status = IsMatchingFile(filename,
                                   list_info,
                                   &fimage_tags);

    EPGE_DBG(("IsImageFile: status %d", return_status));
    EPGE_EXIT_DBG(("IsImageFile"));

    return return_status;
}

static void ResetDeviceContentCache(void)
{
    EPGE_ENTRY_DBG(("ResetDeviceContentCache"));

    if(fcontent_list_info.list_path)
    {
        APIFree(fcontent_list_info.list_path);
        fcontent_list_info.list_path = NULL;
    }
    if(fcontent_list_info.result_folder)
    {
        APIFree(fcontent_list_info.result_folder);
        fcontent_list_info.result_folder = NULL;
    }
    if(fcontent_list_info.result_file)
    {
        APIFree(fcontent_list_info.result_file);
        fcontent_list_info.result_file = NULL;
    }
    fcontent_list_info.total_count = 0;
    fcontent_list_info.list_id = INVALID_LIST_ID;

    EPGE_EXIT_DBG(("ResetDeviceContentCache"));
}

static bool IsFilterMatched(USB_CONTENT_QUERY_INFO *query_info,
                            USB_CONTENT_INFO *list_info,
                            struct dirent *dir_entry)
{
    bool filter_matched = false;
    bool check_video = false;
    bool check_audio = false;
    bool check_image = false;

    EPGE_ENTRY_DBG(("IsFilterMatched"));

    if(CONTENT_FILE_TYPE_VIDEO_ALL == fcontent_list_info.file_type)
    {
        EPGE_DBG(("IsFilterMatched: VIDEO ALL"));
        check_video = true;
    }
    if(CONTENT_FILE_TYPE_AUDIO_ALL == fcontent_list_info.file_type)
    {
        EPGE_DBG(("IsFilterMatched: AUDIO  ALL"));
        check_audio = true;
    }
    if(CONTENT_FILE_TYPE_IMAGE_ALL == fcontent_list_info.file_type)
    {
        EPGE_DBG(("IsFilterMatched: IMAGE ALL"));
        check_image = true;
    }

    if(check_video)
    {
        filter_matched = IsVideoFile(dir_entry->d_name, list_info);
    }

    if(!filter_matched && check_audio)
    {
        filter_matched = IsAudioFile(dir_entry->d_name, list_info);
    }

    if(!filter_matched && check_image)
    {
        filter_matched = IsImageFile(dir_entry->d_name, list_info);
    }

    EPGE_DBG(("IsFilterMatched: filter_matched %d", filter_matched));
    EPGE_EXIT_DBG(("IsFilterMatched"));

    return filter_matched;
}

static STATUS GetContentListFromCache(USB_CONTENT_QUERY_INFO *query_info,
                                      USB_CONTENT_RESULT_INFO *list_info,
                                      int *copied_items)
{
    uint32_t indx = 0;
    STATUS status = NOT_OK;

    // This logic is meant to retrieve only one index at a time.
    // If the limit is greater than 1, this will fail.

    EPGE_ENTRY_DBG(("GetContentListFromCache"));
    if(query_info->offset > fcontent_list_info.total_count)
    {
        EPGE_DBG(("GetContentListFromCache qoffset %d qlimit %d - No Cache for this offset",
                                query_info->offset,
                                query_info->limit));
        *copied_items = 0;
    }
    else
    {
        EPGE_DBG(("GetContentListFromCache qoffset %d qlimit %d",
                                query_info->offset,
                                query_info->limit));

        if(query_info->offset < fcontent_list_info.folder_count)
        {
            list_info->list = &fcontent_list_info.result_folder[query_info->offset];
        }
        else
        {
            list_info->list = &fcontent_list_info.result_file[query_info->offset - fcontent_list_info.folder_count];
        }
        *copied_items = query_info->limit;

        status = OK;
    }

    EPGE_EXIT_DBG(("GetContentListFromCache status %d", status));

    return status;
}

static int comparestringfunc(const void *a, const void *b)
{
    const USB_CONTENT_INFO *da = (const USB_CONTENT_INFO *) a;
    const USB_CONTENT_INFO *db = (const USB_CONTENT_INFO *) b;

    int cmp_ret = strcasecmp(da->entry_info.self, db->entry_info.self);

    return cmp_ret;
}

static STATUS GetContentListFromDevice(USB_CONTENT_QUERY_INFO *query_info,
                                       char* folder_path)
{
    DIR *dir_stream = NULL;
    struct dirent *dir_entry  = NULL;
    STATUS status = NOT_OK;
    USB_CONTENT_INFO *list_info_folder;
    int folder_cnt = 0;
    USB_CONTENT_INFO *list_info_file;
    int file_cnt = 0;
    bool readdir_failed = false;
    bool skip = false;

    EPGE_ENTRY_DBG(("GetContentListFromDevice"));
    EPGE_DBG(("GetContentListFromDevice folder_path %s", folder_path));

#ifdef TIME_STATS
    ULONG prev_time = OSTimeGet();
    EPGE_DBG(("time start is @ %lu - folder_path %s\n", prev_time, folder_path));
#endif

    dir_stream = opendir(folder_path);
    if(!dir_stream)
    {
        EPGE_DBG(("GetContentListFromDevice Failed to open Directory %s", folder_path));
        status = RESOURCE_DOES_NOT_EXIST;
        return status;
    }

    for(;;)
    {
        status = NOT_OK;
        if((dir_entry = readdir(dir_stream)) != NULL)
        {
            EPGE_DBG(("GetContentListFromDevice d_name %s", dir_entry->d_name));

            if(dir_entry->d_name[0] == '.')
            {
                if(dir_entry->d_name[1] == '.')
                {
                    if(dir_entry->d_name[2] == 0)
                    {
                        skip = true;
                    }
                }
                else if(dir_entry->d_name[1] == 0)
                {
                    skip = true;
                }

                if(skip)
                {
                    /* Ignore only '.' && '..'. Any other file like '.mp3.mp3' should be displayed */
                    EPGE_DBG(("GetContentListFromDevice Skip Directory Entry - %s : Not required", dir_entry->d_name));
                    skip = false;
                    continue;
                }
            }

            if(IS_DIR(dir_entry->d_type))
            {
                if(NULL == fcontent_list_info.result_folder)
                {
                    EPGE_DBG(("Fol Allocate %d\n", sizeof(USB_CONTENT_INFO) * EPGE_MAX_DEVICELIST_CACHE_SIZE_FOLDER));
                    fcontent_list_info.result_folder = APIMalloc(sizeof(USB_CONTENT_INFO) * EPGE_MAX_DEVICELIST_CACHE_SIZE_FOLDER);
                    if(NULL == fcontent_list_info.result_folder)
                    {
                        EPGE_DBG(("Failed to allocate %d, %d\n", (sizeof(USB_CONTENT_INFO) * EPGE_MAX_DEVICELIST_CACHE_SIZE_FOLDER), __LINE__));
                        break;
                    }
                    list_info_folder = fcontent_list_info.result_folder;
                }
                else if((folder_cnt > 1) && ((folder_cnt % EPGE_MAX_DEVICELIST_CACHE_SIZE_FOLDER) == 0))
                {
                    EPGE_DBG(("folder_cnt %d Fol Re Allocate %d\n", folder_cnt, (sizeof(USB_CONTENT_INFO) * EPGE_MAX_DEVICELIST_CACHE_SIZE_FOLDER) *
                                                                ((folder_cnt / EPGE_MAX_DEVICELIST_CACHE_SIZE_FOLDER) + 1)));
                    fcontent_list_info.result_folder = APIRealloc(fcontent_list_info.result_folder,
                                                                (sizeof(USB_CONTENT_INFO) * EPGE_MAX_DEVICELIST_CACHE_SIZE_FOLDER) *
                                                                ((folder_cnt / EPGE_MAX_DEVICELIST_CACHE_SIZE_FOLDER) + 1));
                    if(NULL == fcontent_list_info.result_folder)
                    {
                        EPGE_DBG(("Failed to allocate %d\n", (sizeof(USB_CONTENT_INFO) * EPGE_MAX_DEVICELIST_CACHE_SIZE_FOLDER) *
                                                                (folder_cnt / EPGE_MAX_DEVICELIST_CACHE_SIZE_FOLDER)));
                        break;
                    }
                    list_info_folder = fcontent_list_info.result_folder;
                }

                list_info_folder[folder_cnt].entry_type = dir_entry->d_type;

                strcpy_s(list_info_folder[folder_cnt].entry_info.self,
                         MAX_FILE_NAME_LENGTH,
                         (const char *)dir_entry->d_name);

                folder_cnt++;
                status = OK;
            }
            else if(IS_REG(dir_entry->d_type))
            {
                if(NULL == fcontent_list_info.result_file)
                {
                    EPGE_DBG(("File Allocate %d\n", sizeof(USB_CONTENT_INFO) * EPGE_MAX_DEVICELIST_CACHE_SIZE_FILE));
                    fcontent_list_info.result_file = APIMalloc(sizeof(USB_CONTENT_INFO) * EPGE_MAX_DEVICELIST_CACHE_SIZE_FILE);
                    if(NULL == fcontent_list_info.result_file)
                    {
                        EPGE_DBG(("Failed to allocate %d, %d\n", (sizeof(USB_CONTENT_INFO) * EPGE_MAX_DEVICELIST_CACHE_SIZE_FOLDER), __LINE__));
                        break;
                    }
                    list_info_file = fcontent_list_info.result_file;
                }
                else if((file_cnt > 1) && ((file_cnt % EPGE_MAX_DEVICELIST_CACHE_SIZE_FILE) == 0))
                {
                    EPGE_DBG(("file_cnt %d File Re Allocate %d\n", file_cnt, (sizeof(USB_CONTENT_INFO) * EPGE_MAX_DEVICELIST_CACHE_SIZE_FILE) *
                                                                ((file_cnt / EPGE_MAX_DEVICELIST_CACHE_SIZE_FILE) + 1)));
                    fcontent_list_info.result_file = APIRealloc(fcontent_list_info.result_file,
                                                                (sizeof(USB_CONTENT_INFO) * EPGE_MAX_DEVICELIST_CACHE_SIZE_FILE) *
                                                                ((file_cnt / EPGE_MAX_DEVICELIST_CACHE_SIZE_FILE) + 1));
                    if(NULL == fcontent_list_info.result_file)
                    {
                        EPGE_DBG(("Failed to allocate %d, %d\n", (sizeof(USB_CONTENT_INFO) * EPGE_MAX_DEVICELIST_CACHE_SIZE_FILE) *
                                                                (file_cnt / EPGE_MAX_DEVICELIST_CACHE_SIZE_FILE), __LINE__));
                        break;
                    }
                    list_info_file = fcontent_list_info.result_file;
                }

                if(true == IsFilterMatched(query_info, &list_info_file[file_cnt], dir_entry))
                {
                    list_info_file[file_cnt].entry_type = dir_entry->d_type;
                    file_cnt++;
                    status = OK;
                }
            }
        }
        else
        {
            EPGE_DBG(("GetContentListFromDevice readdir failed %d", errno));
            readdir_failed = true;
            status = OK;
            break;
        }

    }   /* end for(;;) */

    if ((status == OK) && (folder_cnt > 1))
    {
        /* Sort the folder contents if atleast 2 directory contents are there */
        qsort((void*) fcontent_list_info.result_folder, folder_cnt, sizeof(USB_CONTENT_INFO), comparestringfunc);
    }
    fcontent_list_info.folder_count = folder_cnt;

    if ((status == OK) && (file_cnt > 1))
    {
        /* Sort the file contents */
        qsort((void*) fcontent_list_info.result_file, file_cnt, sizeof(USB_CONTENT_INFO), comparestringfunc);
    }
    fcontent_list_info.file_count = file_cnt;

#ifdef TIME_STATS
    EPGE_DBG(("time end is @ %lu .., diff is %lu\n", OSTimeGet(), OSTimeGet() - prev_time));
#endif
    EPGE_DBG(("folder cnt=%d file cnt=%d total count=%d\n", folder_cnt, file_cnt, fcontent_list_info.total_count));

    fcontent_list_info.total_count = folder_cnt + file_cnt;

    EPGE_DBG(("folder cnt %d file cnt %d total count %d size %d MAX_FILE_NAME_LENGTH %d\n",
            folder_cnt, file_cnt, fcontent_list_info.total_count, sizeof(USB_CONTENT_INFO), MAX_FILE_NAME_LENGTH));

#ifdef TIME_STATS
    PrintfList();
#endif
    if(dir_stream)
    {
        EPGE_DBG(("GetContentListFromDevice Close the dir"));
        closedir(dir_stream);
    }

    if(0 == fcontent_list_info.total_count)
    {
        status = NO_MATCHING_CONTENT;
    }

    EPGE_EXIT_DBG(("GetContentListFromDevice"));
    return status;
}

/********************************************Function External to APPEngine******************************/

STATUS DeviceContentListing_Init(void)
{
    STATUS status = NOT_OK;

    EPGE_ENTRY_DBG(("DeviceContentListing_Init"));

    status = DeviceReadConfig();

    EPGE_EXIT_DBG(("DeviceContentListing_Init"));
    return status;
}

STATUS ENGAPIGetDeviceContentList (USB_CONTENT_QUERY_INFO *query_info,
                                               USB_CONTENT_RESULT_INFO *list_info)
{
    int copied_items = 0;
    STATUS status = NOT_OK;

    EPGE_ENTRY_DBG(("ENGAPIGetDeviceContentList"));

    if(list_info == NULL)
    {
        EPGE_DBG(("ENGAPIGetDeviceContentList - Invalid Parameter"));
        status = ILLEGAL_PARAMETER;
        return status;
    }

    if((query_info == NULL) ||
       (query_info->limit > MAX_QUERY_CONTENT_LIMIT) ||
       (query_info->offset < 0))
    {
        EPGE_DBG(("ENGAPIGetDeviceContentList - Limit Exceeded"));
        status = ILLEGAL_PARAMETER;
        return status;
    }

    EPGE_DBG(("ENGAPIGetDeviceContentList - path %s filter 0x%X limit %d offset %d listid %d",
                (query_info->path != NULL)? query_info->path: "NULL", query_info->file_type,
                        query_info->limit, query_info->offset, query_info->list_id));

    if(query_info->list_id == INVALID_LIST_ID)
    {
        ResetDeviceContentCache();
        fcontent_list_info.list_path = APIMalloc(MAX_PATH_LENGTH);
        fcontent_list_info.file_type = query_info->file_type;
        fcontent_list_info.sort_type = query_info->sort_type;
        if(NULL == query_info->path)
        {
            EPGE_DBG(("ENGAPIGetDeviceContentList - Default Path retrieval request %s", PNP_DEVICE_MOUNT_PATH_NAME));

            if(EOK != strcpy_s(fcontent_list_info.list_path, MAX_PATH_LENGTH, PNP_DEVICE_MOUNT_PATH_NAME))
            {
                EPGE_DBG(("ENGAPIGetDeviceContentList - Failed to strcpy !!!!!!!!!!!!"));
            }
        }
        else
        {
            EPGE_DBG(("ENGAPIGetDeviceContentList - retrieval request %s", query_info->path));
            if(EOK != strcpy_s(fcontent_list_info.list_path, MAX_PATH_LENGTH, query_info->path))
            {
                EPGE_DBG(("ENGAPIGetDeviceContentList - Failed to strcpy !!!!!!!!!!!!"));
            }
            EPGE_DBG(("ENGAPIGetDeviceContentList - Complete path is %s", fcontent_list_info.list_path));
        }

        fcontent_list_id++;
        fcontent_list_info.list_id = fcontent_list_id;
        status = GetContentListFromDevice(query_info, fcontent_list_info.list_path);
    }

    /*
     * case 0: No matching content -> For new directory & no matching content.
     * case 1: (status == OK) -> For new directory request this will be set ok by GetContentListFromDevice.
     * case 2: list id should match if retrieval is for active list.
     */
    if(NO_MATCHING_CONTENT == status)
    {
        list_info->list_cnt = 0;
        list_info->total_count = fcontent_list_info.total_count;
        list_info->list_id = fcontent_list_info.list_id;
        status = OK;
        EPGE_DBG(("ENGAPIGetDeviceContentList - No Matching content available in this folder %s", fcontent_list_info.list_path));
    }
    else if((fcontent_list_info.list_id == query_info->list_id) || (OK == status))
    {
        list_info->list_cnt = 0;
        /* try to get content from cache*/
        status = GetContentListFromCache(query_info, list_info, &copied_items);
        EPGE_DBG(("ENGAPIGetDeviceContentList status %d copied %d limit %d", status, copied_items, query_info->limit));
        if(OK == status)
        {
            list_info->list_cnt = copied_items;
            list_info->total_count = fcontent_list_info.total_count;
            list_info->list_id = fcontent_list_info.list_id;
            list_info->path = fcontent_list_info.list_path;
            EPGE_DBG(("ENGAPIGetDeviceContentList check copied %d limit %d tc %d id %d",
                    copied_items, query_info->limit, list_info->total_count, list_info->list_id));
        }
        else
        {
            EPGE_DBG(("ENGAPIGetDeviceContentList already at end of list -  No more content available"));
        }
    }
    else
    {
        EPGE_DBG(("Invalid request: Cached ListId %d Query ListId %d", fcontent_list_info.list_id, query_info->list_id));
    }

    EPGE_EXIT_DBG(("ENGAPIGetDeviceContentList"));
    return status;
}

void ENGAPIDestroyContentList(void)
{
    EPGE_ENTRY_DBG(("ENGAPIDestroyContentList"));
    ResetDeviceContentCache();
    EPGE_EXIT_DBG(("ENGAPIDestroyContentList"));
}

#ifdef TIME_STATS
void GetList(int start, BOOLEAN use_zero)
{
    USB_CONTENT_QUERY_INFO query;
    USB_CONTENT_RESULT_INFO result;
    ULONG prev_time = 0;
    ULONG current_time = 0;
    STATUS status = NOT_OK;

    EPGE_DBG(("%s %d result allocated size is %d fcontent_list_info.list_id %d",
        __FUNCTION__, __LINE__, sizeof(USB_CONTENT_INFO) * 100, fcontent_list_info.list_id));
    query.file_type = CONTENT_FILE_TYPE_AUDIO_ALL;
    query.limit = 1;
    query.offset = start;
    if(!use_zero)
        query.list_id = fcontent_list_info.list_id;
    else
        query.list_id = INVALID_LIST_ID;
    query.path = "/mnt/usb";

    prev_time = OSTimeGet();
    status = ENGAPIGetDeviceContentList(&query, &result);
    if(status == OK)
        printf("First result name is %s - %s - \n", result.list[0].entry_info.self,
                    result.list[1].entry_info.self);
    current_time = OSTimeGet();

    EPGE_DBG(("%s %d time taken to retrieve %d from %d is %u",
        __FUNCTION__, __LINE__, query.limit, start, current_time - prev_time));
}

void GetListIn(int start, BOOLEAN use_zero)
{
    USB_CONTENT_QUERY_INFO query;
    USB_CONTENT_RESULT_INFO result;
    ULONG prev_time = 0;
    ULONG current_time = 0;
    STATUS status = NOT_OK;

    EPGE_DBG(("%s %d result allocated size is %d fcontent_list_info.list_id %d",
        __FUNCTION__, __LINE__, sizeof(USB_CONTENT_INFO) * 100, fcontent_list_info.list_id));
    query.file_type = CONTENT_FILE_TYPE_AUDIO_ALL;
    query.limit = 7;
    query.offset = start;
    if(!use_zero)
        query.list_id = fcontent_list_info.list_id;
    else
        query.list_id = INVALID_LIST_ID;
    query.path = "/mnt/usb/new";

    result.list = APIMalloc(sizeof(USB_CONTENT_INFO) * 10);

    prev_time = OSTimeGet();
    ENGAPIGetDeviceContentList(&query, &result);
    if(status == OK)
        printf("First result name is %s\n", result.list[0].entry_info.self);
    current_time = OSTimeGet();
    APIFree(result.list);
    EPGE_DBG(("%s %d time taken to retrieve %d from %d is %u",
        __FUNCTION__, __LINE__, query.limit, start, current_time - prev_time));
}

void PrintfList(void)
{
    int indx = 0;
    for(indx = 0; indx < fcontent_list_info.folder_count; indx++)
    {
        printf("F %s T %d FT %d\n", fcontent_list_info.result_folder[indx].entry_info.self,
                        fcontent_list_info.result_folder[indx].entry_type,
                        fcontent_list_info.result_folder[indx].entry_info.file_type);
    }
    for(indx = 0; indx < fcontent_list_info.file_count; indx++)
    {
        printf("F %s T %d FT %d\n", fcontent_list_info.result_file[indx].entry_info.self,
                        fcontent_list_info.result_file[indx].entry_type,
                        fcontent_list_info.result_file[indx].entry_info.file_type);
    }
}
#endif

