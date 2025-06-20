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
*  File Name           :  devicecontentlisting.h                              *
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

#ifndef _USB_CONTENT_LISTING_H_
#define _USB_CONTENT_LISTING_H_

#define INVALID_LIST_ID                     0xFFFF
#define RESOURCE_DOES_NOT_EXIST             0xAB
#define NO_MATCHING_CONTENT                 0xBC

#ifndef PNP_DEVICE_MOUNT_PATH_NAME
#define PNP_DEVICE_MOUNT_PATH_NAME          ("/mnt/usb")
#endif

/* Filter type strings */
#define CONTENT_FILE_TYPE_VIDEO_MP4_STRING   ".mp4"
#define CONTENT_FILE_TYPE_VIDEO_AVI_STRING   ".avi"
#define CONTENT_FILE_TYPE_VIDEO_MKV_STRING   ".mkv"
#define CONTENT_FILE_TYPE_VIDEO_FLV_STRING   ".flv"


#define CONTENT_FILE_TYPE_AUDIO_MP3_STRING   ".mp3"

#define CONTENT_FILE_TYPE_IMAGE_JEPG_STRING  ".jepg"
#define CONTENT_FILE_TYPE_IMAGE_JPG_STRING   ".jpg"
#define CONTENT_FILE_TYPE_IMAGE_PNG_STRING   ".png"

/* Filter type corrsponding values */
#define CONTENT_FILE_TYPE_NONE              0x0

#define CONTENT_FILE_TYPE_VIDEO_MP4         0x00000001
#define CONTENT_FILE_TYPE_VIDEO_AVI         0x00000002
#define CONTENT_FILE_TYPE_VIDEO_MKV         0x00000004
#define CONTENT_FILE_TYPE_VIDEO_FLV         0x00000008
#define CONTENT_FILE_TYPE_VIDEO_ALL         (CONTENT_FILE_TYPE_VIDEO_MP4 | CONTENT_FILE_TYPE_VIDEO_AVI | \
                                             CONTENT_FILE_TYPE_VIDEO_MKV | CONTENT_FILE_TYPE_VIDEO_FLV)

#define CONTENT_FILE_TYPE_AUDIO_MP3         0x00000100
#define CONTENT_FILE_TYPE_AUDIO_ALL         CONTENT_FILE_TYPE_AUDIO_MP3

#define CONTENT_FILE_TYPE_IMAGE_JEPG        0x00010000
#define CONTENT_FILE_TYPE_IMAGE_JPG         0x00020000
#define CONTENT_FILE_TYPE_IMAGE_PNG         0x00040000
#define CONTENT_FILE_TYPE_IMAGE_ALL         (CONTENT_FILE_TYPE_IMAGE_JEPG | CONTENT_FILE_TYPE_IMAGE_JPG | CONTENT_FILE_TYPE_IMAGE_PNG)

#define CONTENT_FILE_TYPE_ALL               (CONTENT_FILE_TYPE_VIDEO_ALL | CONTENT_FILE_TYPE_AUDIO_ALL | CONTENT_FILE_TYPE_IMAGE_ALL)

#ifdef NAME_MAX
    #define MAX_FILE_NAME_LENGTH            NAME_MAX /*Defined as a preprocessor macro in:include/uapi/linux/limits.h as 255 */
#else
    #define MAX_FILE_NAME_LENGTH            (255)
#endif

#ifdef PATH_MAX
    #define MAX_PATH_LENGTH                 PATH_MAX /*Defined as a preprocessor macro in:include/uapi/linux/limits.h as 4096 */
#else
    #define MAX_PATH_LENGTH                 (4096)
#endif

#ifndef EPGE_MAX_DEVICELIST_CACHE_SIZE_FILE
#define EPGE_MAX_DEVICELIST_CACHE_SIZE_FILE                 (1024)
#endif

#ifndef EPGE_MAX_DEVICELIST_CACHE_SIZE_FOLDER
#define EPGE_MAX_DEVICELIST_CACHE_SIZE_FOLDER               (256)
#endif

#define IS_DIR(m)                           (m == 4)  /* directory */
#define IS_REG(m)                           (m == 8)  /* reg file */

#define SET_VIDEO_CONTENT_FILE_TYPE(str) \
        (strcmp(str, CONTENT_FILE_TYPE_VIDEO_MP4_STRING) == 0)? CONTENT_FILE_TYPE_VIDEO_MP4: \
        (strcmp(str, CONTENT_FILE_TYPE_VIDEO_AVI_STRING) == 0)? CONTENT_FILE_TYPE_VIDEO_AVI: \
        (strcmp(str, CONTENT_FILE_TYPE_VIDEO_MKV_STRING) == 0)? CONTENT_FILE_TYPE_VIDEO_MKV: \
        (strcmp(str, CONTENT_FILE_TYPE_VIDEO_FLV_STRING) == 0)? CONTENT_FILE_TYPE_VIDEO_FLV: CONTENT_FILE_TYPE_NONE;

#define SET_AUDIO_CONTENT_FILE_TYPE(str) \
        (strcmp(str, CONTENT_FILE_TYPE_AUDIO_MP3_STRING) == 0)? CONTENT_FILE_TYPE_AUDIO_MP3: CONTENT_FILE_TYPE_NONE;

#define SET_IMAGE_CONTENT_FILE_TYPE(str) \
        (strcmp(str, CONTENT_FILE_TYPE_IMAGE_JEPG_STRING) == 0)? CONTENT_FILE_TYPE_IMAGE_JEPG: \
        (strcmp(str, CONTENT_FILE_TYPE_IMAGE_JPG_STRING) == 0)? CONTENT_FILE_TYPE_IMAGE_JPG: \
        (strcmp(str, CONTENT_FILE_TYPE_IMAGE_PNG_STRING) == 0)? CONTENT_FILE_TYPE_IMAGE_PNG: CONTENT_FILE_TYPE_NONE;

#define MAX_VIDEO_FILTERS                   5

#define MAX_AUDIO_FILTERS                   2

#define MAX_IMAGE_FILTERS                   5

#define MAX_FILTER_STRING_SIZE              5

#define MAX_QUERY_CONTENT_LIMIT             100

typedef uint32_t CONTENT_FILE_TYPE;

typedef enum _USB_DIR_TYPE_
{
    USB_DIR_TYPE_FOLDER             = 4,
    USB_DIR_TYPE_FILE               = 8
}USB_DIR_TYPE;

typedef enum _CONTENT_SORT_TYPE_
{
    CONTENT_SORT_TYPE_ASCENDING     = 1,
    CONTENT_SORT_TYPE_DESCENDING
}CONTENT_SORT_TYPE;

typedef struct _USB_ENTRY_INFO_
{
    char self[MAX_FILE_NAME_LENGTH];
    CONTENT_FILE_TYPE file_type;
}USB_ENTRY_INFO;

typedef struct _USB_CONTENT_INFO_
{
    USB_ENTRY_INFO entry_info;
    USB_DIR_TYPE entry_type;
}USB_CONTENT_INFO;

typedef struct _USB_CONTENT_RESULT_INFO_
{
    USB_CONTENT_INFO *list;
    char *path;
    uint32_t list_cnt;
    uint32_t total_count;               // total number of items if it is folder
    uint32_t list_id;
}USB_CONTENT_RESULT_INFO;

typedef struct _CONTENT_LIST_INFO_
{
    uint32_t list_id;
    uint32_t total_count;
    uint32_t folder_count;
    uint32_t file_count;
    char *list_path;
    CONTENT_FILE_TYPE file_type;        // Filter request
    CONTENT_SORT_TYPE sort_type;        // unused
    USB_CONTENT_INFO *result_folder;
    USB_CONTENT_INFO *result_file;
}CONTENT_LIST_INFO;

typedef struct _USB_CONTENT_QUERY_INFO_
{
    CONTENT_FILE_TYPE file_type;
    CONTENT_SORT_TYPE sort_type;        // unused
    SHORT offset;                       /* Only +ve Suppored curently */
    USHORT limit;
    USHORT list_id;
    char *path;
}USB_CONTENT_QUERY_INFO;

typedef struct _file_tags_
{
    char **tag;
    CONTENT_FILE_TYPE *file_type;
    uint8_t tag_cnt;
}FILE_TAGS;

/****************Function External to APPEngine******************************/

/****************************************************************************/
/* Function:     ENGAPIGetDeviceContentList                                 */
/*                                                                          */
/* Description:  Function to get the device content listing                 */
/*                                                                          */
/* Parameters:                                                              */
/*              _in_ query_info                                             */
/*              _out_ list_info                                             */
/****************************************************************************/
STATUS ENGAPIGetDeviceContentList (USB_CONTENT_QUERY_INFO *query_info,
                                   USB_CONTENT_RESULT_INFO *list_info);

/****************************************************************************/
/* Function:     ENGAPIDestroyContentList                                   */
/*                                                                          */
/* Description:  Function to deallocate the data used for content listing   */
/*                                                                          */
/****************************************************************************/
void ENGAPIDestroyContentList(void);

/****************************************************************************/
/* Function:     DeviceContentListing_Init                                  */
/*                                                                          */
/* Description:  Function to Init the module                                */
/*                                                                          */
/****************************************************************************/
STATUS DeviceContentListing_Init(void);

#endif

