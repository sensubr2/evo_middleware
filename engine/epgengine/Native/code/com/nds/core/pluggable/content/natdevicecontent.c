/******************************************************************************
*           Copyright (c) 2006       : NDS - News Digital Systems             *
*                                                                             *
*            P R O P R I E T A R Y       C O N F I D E N T I A L              *
*******************************************************************************
* The copyright of this document is vested in News Digital Systems Ltd.       *
* without whose prior written permission its contents must not be published,  *
* adapted or reproduced in any form or disclosed or issued to any third party.*
*******************************************************************************
*                                                                             *
*  Project Name        :  EPGEngine                                           *
*  Task/Module Name    :  Native part of Device Content Module                *
*  File Name           :  NatDeviceContent.c                                  *
*  Author              :  Sairam G                                            *
*  Originated          :                                                      *
*                                                                             *
*  Description         :                                                      *
*                      :                                                      *
*                                                                             *
*******************************************************************************
*                                                                             *
*  Last Modification  (Ref. PVCS for Modification History)                    *
*  -------------------------------------------------------                    *
*  $Revision:   1.10  $$Author:   Sairam G  $$Date:   Jan 04 2018 16:23:34  $ *
*                                                                             *
******************************************************************************/

#include <stdint.h>

/* System common headers  */
#include "type.h"

#include "device.h"

/* XTV includes */
#include "xtv1_037.h"

/* Middleware specific headers */
#include "apitype.h"
#include "apiofs.h"
#include "apisvm.h"
#include "apidev.h"
#include "apicontext.h"

/* VMEngine specific headers */
#ifndef FEATURE_STANDARD_JNI
#include "vm_defs.h"
#include "nat.h"
#endif
#include "jni.h"
#include "natdata.h"
#include "natutil.h"
#include "nds_comm.h"

#include "locator.h"
#include "xtvsim.h"
#include "xtvcontrol.h"
#include "pluggabledevice.h"
#include "xtvdevicevalidation.h"
#include "devicecontentlisting.h"
#include "natdevicecontent.h"

#if (defined _DEBUG  || defined WIN32)
    #define EPGE_DBG(params) printf("[USBCONTENTLISTING] "); printf params; printf("\n")
#else
    #define EPGE_DBG(params)
#endif

/* Logger Macro*/
#if (defined _DEBUG  || defined WIN32)
#define EPGE_ENTRY_DBG(params) printf("[USBCONTENTLISTING] "); printf params; printf("\n")
#else
#define EPGE_ENTRY_DBG(params)
#endif

/* Logger Macro*/
#if (defined _DEBUG  || defined WIN32)
#define EPGE_EXIT_DBG(params) printf("[USBCONTENTLISTING] "); printf params; printf("\n")
#else
#define EPGE_EXIT_DBG(params)
#endif

#define HTTP_LOCAL_HOST_ADDRESS "http://127.0.0.1:80"

static USB_CONTENT_RESULT_INFO f_list_info;

static STATUS DeSerialiseContentQueryInfo(_in_ NatEnv *env,_out_ USB_CONTENT_QUERY_INFO *query_info,
    _in_ jobject jobjContentQuery)
{
    STATUS status = ERROR;
    jstring temp_object=0;
    JNI_CONTENT_QUERY *jQueryInfo;
    char *qpath = NULL;

    EPGE_ENTRY_DBG(("DeSerialiseContentQueryInfo"));

    jQueryInfo = (JNI_CONTENT_QUERY_REF)NAT_GET_OBJREF(env, jobjContentQuery);

    if (NULLVAL != jQueryInfo)
    {
        temp_object = NAT_GET_OBJECT(env, jQueryInfo, path, "Ljava/lang/String;");

        /* create c ubyte array from the java string */
        if (0 != temp_object)
        {
            qpath = APIMalloc(MAX_PATH_LENGTH);
            JavaStringToCUBYTEArray(env, temp_object, qpath, MAX_PATH_LENGTH) ;
        }

        query_info->file_type = (CONTENT_FILE_TYPE)NAT_GET_INT(env, jQueryInfo, fileType);
        query_info->sort_type = (CONTENT_SORT_TYPE)NAT_GET_INT(env, jQueryInfo, sortType);
        query_info->path = qpath;
        EPGE_DBG(("DeSerialiseContentQueryInfo - fil type %d qpath %s", query_info->file_type, qpath));

        status = OK;
    }

    EPGE_EXIT_DBG(("DeSerialiseContentQueryInfo"));
    return status;
}

static STATUS SerialiseFolderInfo(_in_ NatEnv *env,_out_ FOLDER_INFO *folder_info,
    _in_ jobject jobjFolder)
{
    STATUS status = ERROR;
    JNI_FOLDER_INFO jFolderInfo_local = {0};
    JNI_FOLDER_INFO_REF jFolderInfo = NULLVAL;
    jstring         jTemp1       = 0;

    EPGE_ENTRY_DBG(("SerialiseFolderInfo"));

    jFolderInfo_local.name = JavaStringFromCByteArray(env, folder_info->name);
    jTemp1 = NAT_SET_PERSIST_OBJECT(env, jFolderInfo_local.name);

    jFolderInfo = (JNI_FOLDER_INFO_REF)NAT_GET_OBJREF(env, jobjFolder);

    if (NULLVAL != jFolderInfo)
    {
        jFolderInfo = (JNI_FOLDER_INFO_REF)NAT_GET_OBJREF(env, jobjFolder);

        NAT_SET_INT(env, jFolderInfo, type, (jint)folder_info->type);
        NAT_SET_INT(env, jFolderInfo, isEmpty, (jint)folder_info->isEmpty);

        NAT_SET_OBJECT(env, jFolderInfo, name,"Ljava/lang/String;", jFolderInfo_local.name);

        NAT_CLEAR_PERSIST_OBJECT(env, jTemp1);

        status = OK;
    }

    EPGE_EXIT_DBG(("SerialiseFolderInfo"));
    return status;
}


static STATUS SerialiseMediaFileInfo(_in_ NatEnv *env,_out_ MEDIA_FILE_INFO *file_info,
    _in_ jobject jobjFile)
{
    STATUS status = ERROR;
    JNI_MEDIA_FILE_INFO jFileInfo_local = {0};
    JNI_MEDIA_FILE_INFO_REF jFileInfo = NULLVAL;
    jstring         jTemp1       = 0;

    EPGE_ENTRY_DBG(("SerialiseMediaFileInfo"));

    jFileInfo_local.name = JavaStringFromCByteArray(env, (UBYTE*)file_info->name);
    jTemp1 = NAT_SET_PERSIST_OBJECT(env, jFileInfo_local.name);

    jFileInfo = (JNI_MEDIA_FILE_INFO_REF)NAT_GET_OBJREF(env, jobjFile);

    if (NULLVAL != jFileInfo)
    {
        NAT_SET_INT(env, jFileInfo, type, (jint)file_info->type);
        NAT_SET_INT(env, jFileInfo, fileType, (jint)file_info->fileType);
        EPGE_DBG(("SerialiseMediaFileInfo filetype added %d", file_info->fileType));

        NAT_SET_OBJECT(env, jFileInfo, name,"Ljava/lang/String;", jFileInfo_local.name);

        NAT_CLEAR_PERSIST_OBJECT(env, jTemp1);

        status = OK;
    }

    EPGE_EXIT_DBG(("SerialiseMediaFileInfo"));
    return status;
}

static STATUS SerialiseContentListInfo(_in_ NatEnv *env,_out_ USB_CONTENT_RESULT_INFO *file_info,
    _in_ jobject jobjContentList)
{
    STATUS status = ERROR;
    JNI_CONTENT_LIST_INFO_REF jobjContentListInfo = NULLVAL;

    EPGE_ENTRY_DBG(("SerialiseContentListInfo"));
    jobjContentListInfo = (JNI_CONTENT_LIST_INFO_REF)NAT_GET_OBJREF(env, jobjContentList);

    if (NULLVAL != jobjContentListInfo)
    {
        NAT_SET_INT(env, jobjContentListInfo, listId, (jint)file_info->list_id);
        NAT_SET_INT(env, jobjContentListInfo, size, (jint)file_info->total_count);

        status = OK;
    }

    EPGE_EXIT_DBG(("SerialiseContentListInfo"));
    return status;
}

NATEXPORT jint NATCALL NATDEVICECONTENT_natCreateDeviceContentList(NatEnv* env, jclass thisClass,
                                        jobject jobjContentListInfo, jobject jobjStorageDevice, jobject jobjContentQuery)
    {
        jint        jRet        = JNI_ERROR ;
        STATUS      status      = ERROR     ;
        USB_CONTENT_QUERY_INFO query_info = {0};
        USB_CONTENT_RESULT_INFO list_info;
        jint item_type = 0;

        EPGE_ENTRY_DBG(("NATDEVICECONTENT_natCreateDeviceContentList"));

        if ((env == NULL) || /*(jobjStorageDevice == 0) ||*/ (jobjContentQuery == 0))
        {
            EPGE_DBG(("NATDEVICECONTENT_natCreateDeviceContentList: invalid parameter"));
        }
        else if(OK != DeSerialiseContentQueryInfo(env, &query_info, jobjContentQuery))
        {
            EPGE_DBG(("NATDEVICECONTENT_natCreateDeviceContentList: DeSerialising ContentQueryInfo failed"));
        }
        else
        {
            query_info.offset = 0;
            query_info.list_id = INVALID_LIST_ID;
            query_info.limit = 1;
            EPGE_DBG(("NATDEVICECONTENT_natCreateDeviceContentList - file type %d", query_info.file_type));
            status = ENGAPIGetDeviceContentList(&query_info, &list_info);
            if(OK == status)
            {
                status = SerialiseContentListInfo(env, &list_info, jobjContentListInfo);
                jRet = JNI_OK;
            }

            APIFree(query_info.path);
        }

        EPGE_EXIT_DBG(("NATDEVICECONTENT_natCreateDeviceContentList"));
        return jRet;
    }


NATEXPORT jint NATCALL NATDEVICECONTENT_natGetContentType(NatEnv* env, jclass thisClass,
                                        jint listId, jint index)
    {
        jint        contentType = -1;
        STATUS      status      = ERROR;
        USB_CONTENT_QUERY_INFO query_info = {0};

        EPGE_ENTRY_DBG(("NATDEVICECONTENT_natGetContentType"));

        if ((env == NULL) || (index < 0))
        {
            EPGE_DBG(("NATDEVICECONTENT_natGetContentType: invalid parameter"));
        }
        else
        {
            query_info.list_id = listId;
            query_info.offset = index;
            query_info.limit = 1;
            query_info.path = NULL;
            EPGE_DBG(("NATDEVICECONTENT_natGetContentType - gettype ind %d id %d", index, listId));
            status = ENGAPIGetDeviceContentList(&query_info, &f_list_info); //  write new ENGAPI get content type for simplicity
            if(OK == status)
            {
                EPGE_DBG(("NATDEVICECONTENT_natGetContentType - listcnt %d type %d", f_list_info.list_cnt, f_list_info.list[0].entry_type));
                if(f_list_info.list_cnt == 1)
                {
                    contentType = f_list_info.list[0].entry_type;
                }
            }
        }

        EPGE_EXIT_DBG(("NATDEVICECONTENT_natGetContentType"));
        return contentType;
    }

NATEXPORT jstring NATCALL NATDEVICECONTENT_natGetPath(NatEnv* env, jclass thisClass)
    {
        jstring jPath = 0;

        EPGE_ENTRY_DBG(("NATDEVICECONTENT_natGetPath"));

        EPGE_DBG(("NATDEVICECONTENT_natGetPath -  path %d", f_list_info.path));

        jPath = JavaStringFromCByteArray(env, f_list_info.path);

        EPGE_EXIT_DBG(("NATDEVICECONTENT_natGetPath"));
        return jPath;
    }

NATEXPORT jstring NATCALL NATDEVICECONTENT_natGetHttpURLPath(NatEnv* env, jclass thisClass,
                                        jint fileType, jstring jname)
    {
        char *postfix = NULL;
        jstring jHttpUrlPath = 0;
        UBYTE name[MAX_FILE_NAME_LENGTH] = {0};

        EPGE_ENTRY_DBG(("NATDEVICECONTENT_natGetHttpURLPath"));

        switch(fileType)
        {
            case CONTENT_FILE_TYPE_VIDEO_MP4:
                postfix = CONTENT_FILE_TYPE_VIDEO_MP4_STRING;
                break;

            case CONTENT_FILE_TYPE_VIDEO_AVI:
                postfix = CONTENT_FILE_TYPE_VIDEO_AVI_STRING;
                break;

            case CONTENT_FILE_TYPE_VIDEO_MKV:
                postfix = CONTENT_FILE_TYPE_VIDEO_MKV_STRING;
                break;

            case CONTENT_FILE_TYPE_VIDEO_FLV:
                postfix = CONTENT_FILE_TYPE_VIDEO_FLV_STRING;
                break;

            case CONTENT_FILE_TYPE_AUDIO_MP3:
                postfix = CONTENT_FILE_TYPE_AUDIO_MP3_STRING;
                break;

            default:
                break;

        }

        JavaStringToCUBYTEArray(env, jname, name, MAX_FILE_NAME_LENGTH);

        snprintf(tempStringBuffer, MAX_PATH_LENGTH, "%s%s/%s%s", HTTP_LOCAL_HOST_ADDRESS, f_list_info.path, name, postfix);

        EPGE_DBG(("NATDEVICECONTENT_natGetHttpURLPath -  url %s", tempStringBuffer));
        jHttpUrlPath = JavaStringFromCByteArray(env, tempStringBuffer);

        EPGE_EXIT_DBG(("NATDEVICECONTENT_natGetHttpURLPath"));
        return jHttpUrlPath;
    }

NATEXPORT jint NATCALL NATDEVICECONTENT_natGetDeviceContentFromIndex(NatEnv* env, jclass thisClass,
                                        jint listId, jint index, jobject content)
    {
        int         contentType = -1;
        jint        jRet        = JNI_ERROR ;
        STATUS      status      = ERROR;

        EPGE_ENTRY_DBG(("NATDEVICECONTENT_natGetDeviceContentFromIndex"));

        if ((env == NULL) || (index < 0))
        {
            EPGE_DBG(("NATDEVICECONTENT_natGetDeviceContentFromIndex: invalid parameter"));
        }
        else
        {
            /*
             * Directly use f_list_info without invoking ENGAPIGetDeviceContentList
             * It is assumed that this funciton is called in sequence to natContentType
             */
            EPGE_DBG(("NATDEVICECONTENT_natGetDeviceContentFromIndex -  copy content , type %d", f_list_info.list[0].entry_type));
            if(f_list_info.list_cnt == 1)
            {
                contentType = f_list_info.list[0].entry_type;

                if(USB_DIR_TYPE_FOLDER == contentType)
                {
                    FOLDER_INFO folder_info;
                    folder_info.isEmpty = 0;
                    folder_info.type = contentType;
                    folder_info.name = f_list_info.list[0].entry_info.self;
                    status = SerialiseFolderInfo(env, &folder_info, content);
                }
                else if(USB_DIR_TYPE_FILE == contentType)
                {
                    MEDIA_FILE_INFO file_info;
                    file_info.type = contentType;
                    file_info.fileType = f_list_info.list[0].entry_info.file_type;
                    file_info.name = f_list_info.list[0].entry_info.self;
                    status = SerialiseMediaFileInfo(env, &file_info, content);
                }
            }
        }

        if(OK == status)
        {
            jRet = JNI_OK;
        }

        EPGE_EXIT_DBG(("NATDEVICECONTENT_natGetDeviceContentFromIndex"));
        return contentType;
    }

NATEXPORT jint NATCALL NATDEVICECONTENT_natdestroyDeviceContentList(NatEnv* env, jclass thisClass,
                                        jint listId)
    {
        jint        jRet        = JNI_ERROR ;
        EPGE_ENTRY_DBG(("NATDEVICECONTENT_natdestroyDeviceContentList"));

        if (env == NULL)
        {
            EPGE_DBG(("NATDEVICECONTENT_natdestroyDeviceContentList: invalid parameter"));
        }
        else
        {
            ENGAPIDestroyContentList();
            jRet = JNI_OK;
        }

        EPGE_EXIT_DBG(("NATDEVICECONTENT_natdestroyDeviceContentList"));
        return jRet;
    }

