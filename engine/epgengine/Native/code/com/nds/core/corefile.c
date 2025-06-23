/*****************************************************************************
*  Copyright (c) 2002  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  Karakatoa
*  Task/Module Name    :  VM native methods
*  File Name           :  corefile.c
*  Author              :  James Wilson
*  Originated          :
*
*  Description         :  Native method implementation for com.nds.core.CoreFile class
*                      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.18  $$Author:   sreenathr  $$Date:   Nov 09 2006 16:25:50  $
*
******************************************************************************/
#include <string.h>

#ifndef FEATURE_STANDARD_JNI
#include "vm_defs.h"
#include "mchai.h"
#endif

#include "type.h"
#include "api_ffs.h"
#if API >= 40
#include "xtvtypes.h"
#endif
#include "natdata.h"
#include "nat.h"
#include "apitype.h"
#include "natutil.h"
#include "device.h"
#include "api_cmm.h"
#include "apievent.h"
#include "api_ieng.h"
#include "com_nds.h"
#include "apiofs.h"
#include "apigui.h"
#include "apisvm.h"
#include "apisienq.h"
#include "appmgr.h"
#include "apiofs.h"
#include "nds_comm.h"

#include "apiinit.h"
#include "applog.h"

#ifdef FEATURE_GIRGIT_MANAGER
#include "girgitmanageradapter.h"
#endif

#if (defined _DEBUG  || defined WIN32)
    #define EPGE_DBG(params) EPGE_COREFILE_DBG(params)
#else
    #define EPGE_DBG(params)
#endif

/* See com\nds\core\Core\FileListener.java */
#define FILE_FLAG_NOTIFY_ACQUIRED (0x1)
#define FILE_FLAG_NOTIFY_NOT_ACQUIRED (0x2)
#define FILE_FLAG_NOTIFY_UPDATED (0x4)

/* Information IDs for use with the generic interface for getting information
   associated with a particular Java CoreFile object */
#define COREFILE_INFO_ID_ERROR_CODE         (0)

/* Error codes that are used when a file could not be acquired. These must
   match the corresponding definitions within the com.nds.core.CoreFile class */
#define ERR_CODE_NO_ERROR                   (0)
#define ERR_CODE_UNKNOWN                    (1)
#define ERR_CODE_HTTP_BAD_REQUEST           (2)
#define ERR_CODE_HTTP_ACCESS_FORBIDDEN      (3)
#define ERR_CODE_HTTP_CONTENT_NOT_FOUND     (4)
#define ERR_CODE_HTTP_CONTENT_GONE          (5)
#define ERR_CODE_HTTP_SERVER_ERROR          (6)
#define ERR_FILE_DATA_INVALID               (7)
#define ERR_FILE_HTTP_ACK_NO_REPLY          (8)
#define ERR_FILE_FFS_ERROR                  (9)
#define ERR_CODE_HTTP_OBJECT_MOVED          (10)
#define ERR_CODE_HTTP_OBJECT_REDIRECTED     (11)

#define MAX_FILE_URL_SUPPORTED              (1024 + 8) /* As per core support max url len is 1024 + MAX_TAG_LEN i.e 8*/

#define LEGACY_FFS_SCHEMA       "file:/STB_FFS/"
#define FFS_SCHEMA              "ffs://"    /* API OFS will recognize this schema for FFS */
#define BFS_SCHEMA              "bfs://"
#define HDD_SCHEMA              "hdd://"
#define LINUXFS_SCHEMA          "linuxfs:"

/*Below Enum will define the mask value to indentify the properties for OFS object set*/
typedef enum _ofs_obj_property_type_mask
{
	OFS_PROPERTY_TYPE_MASK_NONE		= 0x00,
	OFS_HTTP_HEADER_ENTRY_MASK			= 0x01,
	OFS_HTTP_HEADER_FULL_MASK			= 0x02,
	OFS_HTTP_RESPONSE_HEADER_MASK		= 0x04,
	OFS_OBJECT_TIMEOUT_MASK				= 0x08,
	OFS_OBJECT_EXTRA_INFO_MASK			= 0x10,
	OFS_OBJECT_CACHING_PRIORITY_MASK 	= 0x20,
    OFS_HTTP_REDIRECTION_REQUIRED_MASK  = 0x40
}OFS_OBJ_PROPERTY_TYPE_MASK;

/*Below Enum will define the File type*/
typedef enum _file_type
{
    FILE_TYPE_REGULAR   = 0,
    FILE_TYPE_ARCHIVE   = 1
}file_type;

static ULONG f_ofsFileTag = 0;

typedef struct _ofsFileRequestData{
    UBYTE *fileName;
    OBJ_TAG tag;
}OFSFileRequestData;

typedef struct __FILE_LIST_ENTRY__ {
    struct __FILE_LIST_ENTRY__    *next;
    jobject                 handler;    /* The Java listener object ID */
    NAT_METHOD              methp;
    jobject                 core_file;  /* The Java CoreFile object ID */
    ULONG                   flags;      /* notify listener on : 1=acquired, 2=failed, 4=updated */
    OBJ_TAG                 tag;        /* The OFS tag - filled in on open request */
    TAG                     monitoringTag; /* The OFS monitoring TAG - filled in on open request
                                              if app has requested update monitoring */
    UBYTE                   *fileName;  /* Name of requested file*/
    UBYTE                   *data;      /* The OFS data ptr - filled in on acquire */
    ULONG                   fp;         /* Current file pointer */
    ULONG                   size;       /* file length in bytes - filled in on acquire  */

    UBYTE                   *error_data; /* The data ptr holds additional error - filled in on OFS not acquire */
    ULONG                   error_data_size; /* error data length in bytes - filled in OFS not acquire */
    
    UBYTE                   errorCode;  /* Error code set when the file could not be acquired */
    BOOLEAN                 verify;
    OFS_OBJ_PROPERTY_TYPE_MASK  property_mask; /*Mask to indicate the properties on OFS objects */
    NatEnv                  *env;
} FILE_LIST_ENTRY;

typedef struct _JNI_CORE_FILE
{
    jobject  url;
    jobject  pfl;
    jint     fileTag;
    jint     filePriority;
    jint     numOfRedirection;
    jboolean loaded;
    jboolean alreadyOpened;
}JNI_CORE_FILE;

#ifndef FEATURE_STANDARD_JNI
	typedef JNI_CORE_FILE * JNI_CORE_FILE_OBJREF;
#else
	typedef jobject JNI_CORE_FILE_OBJREF;
#endif

typedef struct _JNI_CORE_FILE_ERROR_INFO
{
    jbyteArray error_info;
    jint       error_code;
} JNI_CORE_FILE_ERROR_INFO;

#ifndef FEATURE_STANDARD_JNI
    typedef JNI_CORE_FILE_ERROR_INFO * JNI_CORE_FILE_ERROR_INFO_OBJREF;
#else
    typedef jobject JNI_CORE_FILE_ERROR_INFO_OBJREF;
#endif

static FILE_LIST_ENTRY *fFileListHead	   = NULL;

static jint   SendOFSRequest(FILE_LIST_ENTRY *fl);
static void   Process_event_OFS_objectAcquired(FILE_LIST_ENTRY *fl,PL_OFS_OBJECT_ACQUIRED *oa_payload );
static STATUS SetOfsObjectProperty(jobject core_file, OFS_OBJ_PROPERTY_TYPE type, jint jvalue);
static BOOLEAN IsOFSOpenAsync(UBYTE *fileName);

#ifdef FEATURE_APPLICATION_SIGNING

typedef struct _PENDING_FILE_REQ
{
	struct _PENDING_FILE_REQ *next;
	jobject coreFile;
	BOOLEAN sameContext;

}PENDING_FILE_REQ;


static PENDING_FILE_REQ *fPendingFileList  = NULL;
static int               no_of_ofs_request = 0;

static void   addCoreFileToPendingList(jobject coreFile);
static jint   ProcessNatOpenRequest(FILE_LIST_ENTRY *fl);
static void   sendRequestForNewContextFile(void);
static void   HashFileAcquired(UBYTE *szURL);
static void   Process_event_OFS_objectNotAcquired(FILE_LIST_ENTRY *fl);
static void   Process_event_OFS_objectAcquiredHashFileRequired(FILE_LIST_ENTRY *fl,PL_OFS_OBJECT_ACQUIRED *oa_payload );

#endif/*end of FEATURE_APPLICATION_SIGNING*/

/* This is a rather dodgy bit of coding.... the java.io.File constructors must only be
   called by an instance of the CoreFile class when the file has been acquired. In order
   to protect them from being called from an application directly, we must use this
   semaphore whcih is set in the CoreFile class and checked in the File & FileInputStream
   constructors. If it is 0, the constructor will throw and exception. */
jint g_CoreFileSemaphore = 0;

/* And more dodgy stuff.... this is used to pass the CoreFile object from the getFile or
   getFileInputStream methods of CoreFile to the File and FileInputStream constructors
   so that they can access the file. */
jobject g_CoreFileObject = 0;

#ifdef FEATURE_INTERACTIVES_SUPPORTED_FOR_FUSION
/* Use for allocating string variable*/
static UBYTE g_TempStringBuffer[MAX_STRING_BUFFER_SIZE];
#endif


/* return 0 on OK */
/* Params :
    core_file : The java CoreFile object to close.
    clearPersistentBit : Set to 1 if this routine should clear the persistent
                         flag on the file listener.
*/
static int fileClose(NatEnv *env, jobject core_file, BOOLEAN clearPersistentBit)
{
    FILE_LIST_ENTRY *fl = fFileListHead;
    FILE_LIST_ENTRY *prev_fl = NULL;
    i32 stat=-1;
    EPGE_ENTRY_DBG((" fileClose "));
    /* Remove this listener from our list */
    while (fl != NULL)
    {
        if (fl->core_file == core_file)
        {
            if (fl == fFileListHead)
            {
                /* reset the list of the head */
                fFileListHead = fl->next;
            }
            else
            {
                /* re-link the list around this node that will be removed */
                prev_fl->next = fl->next;
            }
            if (clearPersistentBit)
            {
                /* Clear the psrsistency bit on the file listener object so that
                it may be freed by GC */
		  NAT_CLEAR_PERSIST_OBJECT(env, fl->core_file);
            }
            if((fl->fileName != NULL) && (IsOFSOpenAsync(fl->fileName) == TRUE))
            {
                if (fl->tag != 0)
                {
                    EPGE_DBG(("fileClose -> calling APIOfsObjectClose tag = %ld", fl->tag));
                    /* The close code may be called from the finalizer before the file
                       has been acquired. In this case the tag is not yet valid. */
                    APIOfsObjectClose(fl->tag);
                }
                if (fl->monitoringTag != 0)
                {
                    EPGE_DBG(("fileClose -> calling APIOfsStopMonitoringObject monitoringTag = 0x%x", fl->monitoringTag));
                    /* Stop monitoring the file if it was previously being monitored */
                    APIOfsStopMonitoringObject(fl->monitoringTag);
                }
            }
            else/*FFS File - data was allocated locally - free it*/
            {
                if(fl->data != NULL)
                {
                    PDfree(fl->data);
                    fl->data = NULL;
                }
            }

            if(fl->fileName != NULL)
            {
               PDfree(fl->fileName);
               fl->fileName = NULL;
            }
            fl->property_mask = OFS_PROPERTY_TYPE_MASK_NONE;
            PDfree(fl);
            stat = 0;
            break;  /* from while */
        }
        prev_fl = fl;
        fl = fl->next;
    }

    EPGE_EXIT_DBG((" fileClose "));

    return (int)stat;
}

static void coreFileFinalizer(NatEnv *env, jobject core_file)
{
    EPGE_ENTRY_DBG((" coreFileFinalizer "));
    /* ignore return value of fileClose */
    fileClose(env, core_file, TRUE);
    EPGE_EXIT_DBG((" coreFileFinalizer "));
}

/* Return NULL on error */
static FILE_LIST_ENTRY *coreFileGetFileFromCoreFile(jobject core_file)
{
    FILE_LIST_ENTRY *fl = fFileListHead;
    EPGE_ENTRY_DBG((" coreFileGetFileFromCoreFile "));
    /* Find the linked list entry that relates to this file */
    while (fl != NULL)
    {
        if (fl->core_file == core_file)
        {
            break;  /* from while */
        }
        fl = fl->next;
    }
    EPGE_EXIT_DBG((" coreFileGetFileFromCoreFile "));
    return fl;
}

/* Return NULL on error */
static FILE_LIST_ENTRY *coreFileGetFileFromTagAndName(OBJ_TAG tag, UBYTE *fileName)
{
    FILE_LIST_ENTRY *fl = fFileListHead;
    EPGE_ENTRY_DBG((" coreFileGetFileFromTagAndName "));
    /* Find the linked list entry that relates to this file */
    while (fl != NULL)
    {
        if ((fl->tag == tag) && (strncmp((const char*)fileName, (const char*)fl->fileName, strlen((const char*)fileName)) == 0) )
        {
            break;  /* from while */
        }
        fl = fl->next;
    }
    EPGE_EXIT_DBG((" coreFileGetFileFromTagAndName "));
    return fl;
}

/* Return NULL on error */
static FILE_LIST_ENTRY *coreFileGetFileFromTag(OBJ_TAG tag)
{
    FILE_LIST_ENTRY *fl = fFileListHead;
    EPGE_ENTRY_DBG((" coreFileGetFileFromTag "));
    /* Find the linked list entry that relates to this file */
    while (fl != NULL)
    {
        if (fl->tag == tag)
        {
#ifdef FEATURE_FFS
            if ((strncmp((const char*)fl->fileName, (const char*)LEGACY_FFS_SCHEMA, strlen((const char*)LEGACY_FFS_SCHEMA)) != 0) &&
                (strncmp((const char*)fl->fileName, (const char*)FFS_SCHEMA, strlen((const char*)FFS_SCHEMA)) != 0))
#endif
            {
                EPGE_DBG(("This file was requested from OFS"));
                break;  /* from while */
            }
        }
        fl = fl->next;
    }
    EPGE_EXIT_DBG((" coreFileGetFileFromTag "));
    return fl;
}

/* Return NULL on error */
static FILE_LIST_ENTRY *coreFileGetFileFromMonitoringTag(TAG tag)
{
    FILE_LIST_ENTRY *fl = fFileListHead;
    EPGE_ENTRY_DBG((" coreFileGetFileFromMonitoringTag "));
    /* Find the linked list entry that relates to this file */
    while (fl != NULL)
    {
        if (fl->monitoringTag == tag)
        {
            break;  /* from while */
        }
        fl = fl->next;
    }
    EPGE_EXIT_DBG((" coreFileGetFileFromMonitoringTag "));
    return fl;
}

static STATUS callFileListener(FILE_LIST_ENTRY *fl, i32 flag)
{
	STATUS ret = NOT_OK;
    EPGE_ENTRY_DBG((" callFileListener "));
    if (fl != NULL)
    {
		CALL_VOID_METHOD_NPARAMS(fl->env, /*env*/
								fl->methp,/*method id*/
								fl->handler,/*Object*/
								1, /*First param is a reference*/
								2, /*Num of params*/
								fl->core_file, /*param 1*/
								flag);/*Param 2*/
    }
    EPGE_EXIT_DBG((" callFileListener "));
    return ret;
}

STATUS OFSFileHandler(ULONG event, void *payload)
{
    STATUS ret_status = OK;
    ULONG file_size = 0;
    UBYTE *fileData = NULL;
    OFSFileRequestData *ofsFileReqData = NULL;
    FILE_LIST_ENTRY *fl = NULL;
    UBYTE *fileName = NULL;
    OBJ_TAG object_tag;
    OFS_OBJECT_ATTRIBUTES attributes;
    STATUS ofs_status = ERROR;

    EPGE_ENTRY_DBG((" OFSFileHandler "));

    if(payload != NULL)
    {
        ofsFileReqData = (OFSFileRequestData *)payload;
        fl = coreFileGetFileFromTagAndName(ofsFileReqData->tag, ofsFileReqData->fileName);

        if(fl != NULL)
        {
            if (strncmp((const char*)(fl->fileName), (const char*)LEGACY_FFS_SCHEMA, strlen((const char*)LEGACY_FFS_SCHEMA)) == 0)
            {
                strcpy((char*)tempStringBuffer,(char*)FFS_SCHEMA);
                strcat((char*)tempStringBuffer,(char*)(fl->fileName + strlen((const char*)LEGACY_FFS_SCHEMA)));
                fileName = tempStringBuffer;
            }
            else
            {
                fileName = fl->fileName;
            }

            EPGE_DBG(("OFSFileHandler: filename[%s]", fileName));

            ofs_status = APIOfsObjectOpen((const UBYTE *)(fileName),(UBYTE *)"r", file_size, &object_tag);
            if(ofs_status == OK)
            {
                ofs_status = APIOfsGetObjectAttributes(fileName,&attributes);
                if(ofs_status == OK)
                {
                    file_size = attributes.object_size.data[0];
                    EPGE_DBG(("OFSFileHandler: file_size[%d]", file_size));
                    fileData = APIMalloc(file_size);
                    if(fileData != NULL)
                    {
                        ofs_status = APIOfsObjectReadData(object_tag,fileData,file_size,TRUE,&file_size);
                        if(ofs_status == OK)
                        {
                            fl->data = fileData;
                            fl->size = file_size;
                            fl->errorCode = ERR_CODE_NO_ERROR;
                            fl->fp = 0; /* New file, so reset the fp */
                            /* is this listener interested in acquired notifications? */
                            if (fl->flags & FILE_FLAG_NOTIFY_ACQUIRED)
                            {
                                EPGE_DBG((" OFSFileHandler -> calling callFileListener(FILE_FLAG_NOTIFY_ACQUIRED)"));
                                callFileListener(fl, FILE_FLAG_NOTIFY_ACQUIRED);
                            }
                        }
                        else
                        {
                            EPGE_DBG((" OFSFileHandler -> APIOfsObjectReadData failed :: ErrorCode [%d]", ofs_status));
                            APIFree(fileData);
                            fileData = NULL;
                        }
                    }
                    else
                    {
                        EPGE_DBG((" OFSFileHandler -> Memory allocation failed for filedata :: size requested [%ld]", file_size));
                    }
                }
                else
                {
                    EPGE_DBG((" OFSFileHandler -> APIOfsGetObjectAttributes failed :: ErrorCode [%d]", ofs_status));
                }

                APIOfsObjectClose(object_tag);
            }
            else
            {
                EPGE_DBG((" OFSFileHandler -> APIOfsObjectOpen failed :: ErrorCode [%d]", ofs_status));
            }
            if(ofs_status != OK || fileData == NULL)/*Indicates error in accessing file from FFS*/
            {
                fl->errorCode = ERR_FILE_FFS_ERROR;
                /* is this listener interested in not acquired notifications? */
                if (fl->flags & FILE_FLAG_NOTIFY_NOT_ACQUIRED)
                {
                    EPGE_DBG(("OFSFileHandler -> calling callFileListener(FILE_FLAG_NOTIFY_NOT_ACQUIRED)"));
                    callFileListener(fl, FILE_FLAG_NOTIFY_NOT_ACQUIRED);
                }
            }
        }
        else
        {
            EPGE_DBG(("no valid file found in the list!!!!"));
        }
        PDfree(ofsFileReqData->fileName);
    }

    EPGE_EXIT_DBG((" OFSFileHandler "));
    return ret_status;
}

STATUS FileHandler(ULONG event, void *payload)
{
    STATUS  ret_status = STATUS_DEFER_DEFAULT;
    FILE_LIST_ENTRY  *fl = NULL;

    EPGE_ENTRY_DBG((" FileHandler "));
    switch (event)
    {
        case EV_OFS_OBJECT_ACQUIRED:
            {
                PL_OFS_OBJECT_ACQUIRED *oa_payload = (PL_OFS_OBJECT_ACQUIRED *)payload;
                EPGE_DBG(("FileHandler : EV_OFS_OBJECT_ACQUIRED"));
                fl = coreFileGetFileFromTag(oa_payload->object_tag);

                if (fl != NULL)
                {
#ifdef FEATURE_APPLICATION_SIGNING
					BOOLEAN hashfile_req = FALSE;
					APPMGRGetHashfileConfiguration(&hashfile_req);
                    EPGE_DBG(("FileHandler -> called APPMGRGetHashfileConfiguration  hashfile_req = %d ", hashfile_req));
					if(hashfile_req == FALSE) /**hash file not req.*/
					{
						Process_event_OFS_objectAcquired(fl, oa_payload);
					}
					else
					{
						Process_event_OFS_objectAcquiredHashFileRequired(fl, oa_payload);
					}
#else
					Process_event_OFS_objectAcquired(fl, oa_payload);
#endif /*FEATURE_APPLICATION_SIGNING*/
                    ret_status = OK;
                }
				else
				{
#ifdef FEATURE_GIRGIT_MANAGER
					ret_status = HandleGirgitEvent(event, payload);
					if(ret_status == STATUS_CONTINUE)
#endif
					{
						APPMGR_CB_RES_ACQUISITION_STATUS_DATA data = {0};
						data.obj_tag = (TAG)oa_payload->object_tag;
						data.status = 0;
						data.data = (UBYTE *)(oa_payload->obj_ptr);
			                    	data.size = oa_payload->object_size;

			                    	EPGE_DBG(("FileHandler -> received EV_OFS_OBJECT_ACQUIRED  invoking  APPMGRInvokeOperation(APPMGR_CB_RES_ACQUISITION_STATUS) fl = NULL , obj_tag = %ld, size = %ld",
	                                	data.obj_tag, data.size));
						ret_status = APPMGRInvokeOperation(APPMGR_CB_RES_ACQUISITION_STATUS, &data);
					}
                		}
            }
            break;
        case EV_OFS_OBJECT_NOT_ACQUIRED:
            {
#ifdef FEATURE_APPLICATION_SIGNING
                BOOLEAN hashfile_req = FALSE;
#endif /*FEATURE_APPLICATION_SIGNING*/
                PL_OFS_OBJECT_NOT_ACQUIRED *ona_payload = (PL_OFS_OBJECT_NOT_ACQUIRED *)payload;
                EPGE_DBG(("FileHandler : EV_OFS_OBJECT_NOT_ACQUIRED"));
                fl = coreFileGetFileFromTag(ona_payload->object_tag);
                EPGE_DBG(("FileHandler -> received EV_OFS_OBJECT_NOT_ACQUIRED fl = 0x%x, obj_tag = %ld, status = %d ",
                            fl, ona_payload->object_tag, ona_payload->status));
                if (fl != NULL)
                {
                    EPGE_DBG(("FileHandler -> received EV_OFS_OBJECT_NOT_ACQUIRED core_file = %ld, fileName = 0x%x, size = %ld ",
                               fl->core_file, fl->fileName, fl->size));
                    /* Set the error code according to the status code flagged by the OFS */
                    switch(ona_payload->status)
                    {
                        /* 400 - syntax not understood by the server */
                        case ERR_OFS_BAD_REQUEST:
                            fl->errorCode = ERR_CODE_HTTP_BAD_REQUEST;
                            break;

                        /* 403 - request refused by the server */
                        case ERR_OFS_ACCESS_FORBIDDEN:
                            fl->errorCode = ERR_CODE_HTTP_ACCESS_FORBIDDEN;
                            break;

                        /* 404 - Request-URI unmatched by the server */
                        case ERR_OFS_CONTENT_NOT_FOUND:
                            fl->errorCode = ERR_CODE_HTTP_CONTENT_NOT_FOUND;
                            break;

                        /* 410 - no longer available at the server */
                        case ERR_OFS_CONTENT_GONE:
                            fl->errorCode = ERR_CODE_HTTP_CONTENT_GONE;
                            break;

                        /* 5xx - error at the server */
                        case ERR_OFS_SERVER_ERROR:
                            fl->errorCode = ERR_CODE_HTTP_SERVER_ERROR;
                            break;

                        /* Requested object moved/redirected to a new location */
                        case ERR_OFS_OBJECT_MOVED:
                        case ERR_OFS_OBJECT_REDIRECTED:
                            fl->errorCode = (ona_payload->status == ERR_OFS_OBJECT_MOVED) ?
                                    ERR_CODE_HTTP_OBJECT_MOVED : ERR_CODE_HTTP_OBJECT_REDIRECTED;
                            if (NULL != ona_payload->additional_info)
                            {
                                EPGE_DBG(("ERR_OFS_OBJECT_MOVED/REDIRECTED:additional_info[%s] size[%d]",
                                           ona_payload->additional_info, strlen(ona_payload->additional_info)));

                                /* Update the Moved/Redirected server's URL/location from
                                 * the additional_info of the payload */
                                fl->error_data = ona_payload->additional_info;
                                fl->error_data_size = strlen((char *)ona_payload->additional_info);
                            }
                            break;

                        /* Unknown error */
                        default:
                            fl->errorCode = ERR_CODE_UNKNOWN;
                            break;
                    }
#ifdef FEATURE_APPLICATION_SIGNING


                    APPMGRGetHashfileConfiguration(&hashfile_req);
                    EPGE_DBG(("FileHandler -> called APPMGRGetHashfileConfiguration hashfile_req = %d ", hashfile_req));
                    if(hashfile_req == TRUE) /**hash file  req.*/
                    {
                        Process_event_OFS_objectNotAcquired(fl);
                    }

#endif /*FEATURE_APPLICATION_SIGNING*/
                    /* is this listener interested in not acquired notifications? */
                    if (fl->flags & FILE_FLAG_NOTIFY_NOT_ACQUIRED)
                    {
                        EPGE_DBG(("FileHandler -> calling callFileListener(FILE_FLAG_NOTIFY_NOT_ACQUIRED)"));
                        callFileListener(fl, FILE_FLAG_NOTIFY_NOT_ACQUIRED);
                    }
                    ret_status = OK;
                }
				else
				{
#ifdef FEATURE_GIRGIT_MANAGER
					ret_status = HandleGirgitEvent(event, payload);
					if(ret_status == STATUS_CONTINUE)
#endif
					{
						APPMGR_CB_RES_ACQUISITION_STATUS_DATA data = {0};
						data.obj_tag = (TAG)ona_payload->object_tag;
						data.status = 1;
						/*
						 * Structure is already initialized to 0
						 * no need to set data.data = NULL; and
						 * data.size = 0
						 */
	                    			EPGE_DBG(("FileHandler -> received EV_OFS_OBJECT_NOT_ACQUIRED  invoking APPMGRInvokeOperation(APPMGR_CB_RES_ACQUISITION_STATUS) fl = NULL , obj_tag = %ld, status = %d",
	                                	data.obj_tag, data.status));

						ret_status = APPMGRInvokeOperation(APPMGR_CB_RES_ACQUISITION_STATUS, &data);
					}
                }
            }
            break;
        case EV_OFS_MONITORED_OBJECT_UPDATED:
            {
                PL_OFS_MONITORED_OBJECT_UPDATED *ou_payload = (PL_OFS_MONITORED_OBJECT_UPDATED *)payload;
				#ifdef FEATURE_INTERACTIVES_SUPPORTED_FOR_FUSION
					fl = coreFileGetFileFromTag(ou_payload->tag); /* Monitor tag not used in FUSION*/
				#else
                	fl = coreFileGetFileFromMonitoringTag(ou_payload->tag);
				#endif
                EPGE_DBG(("FileHandler -> received EV_OFS_MONITORED_OBJECT_UPDATED fl = 0x%x, tag = %ld, core_file = %ld, fileName = 0x%x, size = %ld",
                            fl, (TAG)ou_payload->tag,
                            fl->core_file, fl->fileName, fl->size));

                if (fl != NULL)
                {
                    /* is this listener interested in update notifications? */
                    if (fl->flags & FILE_FLAG_NOTIFY_UPDATED)
                    {
                        EPGE_DBG(("FileHandler -> calling callFileListener(FILE_FLAG_NOTIFY_UPDATED)"));
                        callFileListener(fl, FILE_FLAG_NOTIFY_UPDATED);
                    }
                    ret_status = OK;
                }
            }
            break;
#if API >= 40
        case EV_OFS_REQUEST_ACK_NO_REPLY:
            {
#ifdef FEATURE_APPLICATION_SIGNING
                BOOLEAN hashfile_req = FALSE;
#endif /*FEATURE_APPLICATION_SIGNING*/

                PL_OFS_REQUEST_ACK_NO_REPLY *ona_payload = (PL_OFS_REQUEST_ACK_NO_REPLY *)payload;
                fl = coreFileGetFileFromTag(ona_payload->object_tag);
                EPGE_DBG(("FileHandler -> received EV_OFS_REQUEST_ACK_NO_REPLY fl = 0x%x, obj_tag = %ld, core_file = %ld, fileName = 0x%x, size = %ld",
                            fl, ona_payload->object_tag,
                            fl->core_file, fl->fileName, fl->size));
                if (fl != NULL)
                {
                    /* 204 - no content reply from server. */
                    fl->errorCode = ERR_FILE_HTTP_ACK_NO_REPLY;
#ifdef FEATURE_APPLICATION_SIGNING
                    APPMGRGetHashfileConfiguration(&hashfile_req);
                    EPGE_DBG(("FileHandler -> called APPMGRGetHashfileConfiguration hashfile_req = %d ", hashfile_req));
                    if(hashfile_req == TRUE) /**hash file  req.*/
                    {
                        Process_event_OFS_objectNotAcquired(fl);
                    }
#endif /*FEATURE_APPLICATION_SIGNING*/
                    /* is this listener interested in not acquired notifications? */
                    if (fl->flags & FILE_FLAG_NOTIFY_NOT_ACQUIRED)
                    {
                        EPGE_DBG(("FileHandler -> calling callFileListener(FILE_FLAG_NOTIFY_NOT_ACQUIRED)"));
                        callFileListener(fl, FILE_FLAG_NOTIFY_NOT_ACQUIRED);
                    }
                    ret_status = OK;
                }
                else
                {
#ifdef FEATURE_GIRGIT_MANAGER
                    ret_status = HandleGirgitEvent(event, payload);
                    if(ret_status == STATUS_CONTINUE)
#endif
                    {
                        APPMGR_CB_RES_ACQUISITION_STATUS_DATA data = {0};
                        data.obj_tag = (TAG)ona_payload->object_tag;
                        data.status = 1;
                        /*
                         * Structure is already initialized to 0
                         * no need to set data.data = NULL; and
                         * data.size = 0
                         */
                        EPGE_DBG(("FileHandler -> received EV_OFS_REQUEST_ACK_NO_REPLY  invoking APPMGRInvokeOperation(APPMGR_CB_RES_ACQUISITION_STATUS) fl = NULL , obj_tag = %ld, status = %d",
                            data.obj_tag, data.status));

                        ret_status = APPMGRInvokeOperation(APPMGR_CB_RES_ACQUISITION_STATUS, &data);
                    }
                }
            }
            break;
#endif
        default:
            EPGE_DBG(("FileHandler -> default case, event = %ld ", event));
            ret_status = STATUS_DEFER_DEFAULT;
            break;
    }

    if (ret_status == STATUS_CONTINUE)
    {
        ret_status = STATUS_DEFER_DEFAULT;
    }
    EPGE_DBG(("FileHandler final Status: 0x%04X", ret_status));
    EPGE_EXIT_DBG((" FileHandler "));
    return ret_status;
}
/* return 0 on success */
NATEXPORT jint NATCALL Java_com_nds_core_CoreFile_natOpen(NatEnv *env, jobject core_file, jstring name)
{
    jint ret = -1;
    FILE_LIST_ENTRY *fl = fFileListHead;
    int  url_len = 0;

    EPGE_ENTRY_DBG((" CoreFile_natOpen "));

    /* Firstly, find the linked list entry that relates to this file */
    while (fl != NULL)
    {
        if (fl->core_file == core_file)
        {
#ifdef FEATURE_APPLICATION_SIGNING
            BOOLEAN hashfile_required = FALSE;
#endif /*FEATURE_APPLICATION_SIGNING*/

            CollapseJavaStringToANSI( env, name );
            url_len = strlen((char *)tempStringBuffer );

            EPGE_DBG(("CoreFile_natOpen -> fl = 0x%x, tempStringBuffer = 0x%x, url_len = %d",
                        fl, tempStringBuffer, url_len));

            if(url_len >0 && url_len < MAX_FILE_URL_SUPPORTED)
                {
                    fl->fileName = (UBYTE *)PDalloc((url_len +1)*sizeof(UBYTE));
                    if(fl->fileName != NULL)
                     {
                        strcpy((char *)(fl->fileName), (char*)tempStringBuffer);

                        if(IsOFSOpenAsync(fl->fileName) == TRUE)
                        {
#ifdef FEATURE_APPLICATION_SIGNING
                            APPMGRGetHashfileConfiguration(&hashfile_required);
                            EPGE_DBG(("CoreFile_natOpen -> called APPMGRGetHashfileConfiguration hashfile_required = %d ", hashfile_required));

                            if(hashfile_required == FALSE)
                            {
                                ret = SendOFSRequest(fl);

                            }
                            else
                            {
                                fl->verify = TRUE;
                                ret = ProcessNatOpenRequest(fl);
                            }
#else
                            EPGE_DBG(("CoreFile_natOpen -> Requesting file from OFS"));
                            ret = SendOFSRequest(fl);
#endif /*FEATURE_APPLICATION_SIGNING*/
                        }
                        else
                        {
                            OFSFileRequestData ofsFileReqData = {0};
                            ofsFileReqData.fileName = APIMalloc(strlen((const char*)fl->fileName) + 1);
                            EPGE_DBG(("CoreFile_natOpen -> Requesting file from FFS.."));
                            if(ofsFileReqData.fileName != NULL)
                            {
                                strcpy((char *)ofsFileReqData.fileName, (const char*)fl->fileName);
                                ofsFileReqData.tag = f_ofsFileTag++;
                                fl->tag = ofsFileReqData.tag;
                                ret = APISendSelfEvent(EV_ACQUIRE_OFS_FILE,&ofsFileReqData,sizeof(OFSFileRequestData));
                            }
                            else
                            {
                                ret = -1;
                                EPGE_ERROR_DBG(("Memory ALlocation Failed for URL"));
                            }
                        }
                     }

                }
            break;  /* from while */
        }
        fl = fl->next;
    }

    EPGE_EXIT_DBG((" CoreFile_natOpen "));

    return ret;
}

/****************************************************************************
 *  Function Name : Java_com_nds_core_CoreFile_natOpenWithData__Ljava_lang_String_2_3BII
 *  Description   : Native method implementation for CoreFile::natOpenWithData
 *                  jumped.
 *
 *  Arguments     : env					Java context
 *					core_file			Java Corefile object
 *					name				Java Corefile name String Object
 *					jdata				Java byte array for send data
 *					joffset				Offset into array for 1st byte.
 *					jlength				Number of bytes to transmit.
 *
 *  Returns       : 0 for Okay, -1 otherwise
 *
 ******************************************************************************/
NATEXPORT jint NATCALL Java_com_nds_core_CoreFile_natOpenWithData__Ljava_lang_String_2_3BII(NatEnv *env, jobject core_file,
												jstring name, jbyteArray jdata,
												jint joffset, jint jlength)
{
	STATUS status;
    jint ret = -1;
    FILE_LIST_ENTRY *fl = fFileListHead;
	jbyte *toPost = NULL;
	ULONG sizeToPost = 0;
    int  url_len = 0;
	jsize alen = NAT_GET_ARRAY_LEN(env, jdata);

    EPGE_ENTRY_DBG((" CoreFile_natOpenWithData__Ljava_lang_String_2_3BII "));

	toPost = NAT_GET_BYTEARRAY_ELEMENTS(env, jdata);
	if (toPost == NULL)
	{
        EPGE_ERROR_DBG(("CoreFile_natOpenWithData__Ljava_lang_String_2_3BII -> ERROR - toPost == NULL "));
		NAT_SIGNAL_EXCEPTION(env, NAT_EXCEPTION_NULLPOINTER, "Null string from Java", 0);
	}
	else
	{
		if (joffset<0)
		{
            EPGE_ERROR_DBG(("CoreFile_natOpenWithData__Ljava_lang_String_2_3BII -> ERROR - joffset<0 "));
			NAT_SIGNAL_EXCEPTION(env, NAT_EXCEPTION_ARRAYINDEXOUTOFBOUND, "Invalide Offset", 0);
		}
		else
		{
			if ((ULONG)joffset>alen)
			{
                EPGE_ERROR_DBG(("CoreFile_natOpenWithData__Ljava_lang_String_2_3BII -> ERROR - joffset>alen joffset = %d, alen = %ld", joffset, alen ));
				NAT_SIGNAL_EXCEPTION(env, NAT_EXCEPTION_ARRAYINDEXOUTOFBOUND, "Invalide Offset", 0);
			}
			else
			{
				toPost+=joffset;
				sizeToPost=(ULONG)jlength;

				/* Firstly, find the linked list entry that relates to this file */
				while (fl != NULL)
				{
					if (fl->core_file == core_file)
					{
						CollapseJavaStringToANSI( env, name );
						fl->verify = FALSE;

                        url_len = strlen((char *)tempStringBuffer );
                        fl->fileName = (UBYTE *)PDalloc((url_len +1)*sizeof(UBYTE));
                        strcpy((char *)(fl->fileName), (char*)tempStringBuffer);

                        if (!((fl->property_mask) & OFS_HTTP_HEADER_ENTRY_MASK)) /*if HTTP header is not set*/
                        {
                            EPGE_DBG((" CoreFile_natOpenWithData__Ljava_lang_String_2_3BII, fl->property_mask == FALSE"));

                            /* Indicates a post wherein the header is composed by the core */
                            status = APIOfsPostData(tempStringBuffer, sizeToPost, toPost, &(fl->tag));
                            if(status == OK)
                            {
                                ret = 0;
                                EPGE_DBG((" CoreFile_natOpenWithData__Ljava_lang_String_2_3BII called APIOfsPostData, status = %d, fl->tag = %ld ",
                                            status, fl->tag));
                            }
                            else
                            {
                                EPGE_ERROR_DBG((" CoreFile_natOpenWithData__Ljava_lang_String_2_3BII called APIOfsPostData FAILED, status = %d, fl->tag = %ld ",
                                            status, fl->tag));
                            }


                        }
                        else
                        {
                            /*  Indicates a post wherein the header entry & value is provided by the app
                                & the rest is composed by the core
                            */
                            EPGE_DBG((" CoreFile_natOpenWithData__Ljava_lang_String_2_3BII, fl->property_mask== TRUE"));

                            if( fl->tag == 0 )
                            {
                                EPGE_DBG((" CoreFile_natOpenWithData__Ljava_lang_String_2_3BII, fl->tag == 0, ret = -1"));
                                ret = -1;
                            }
                            else
                            {
                                status = APIOfsPostDataEx( tempStringBuffer,
                                                            jlength,
                                                            toPost,
                                                            fl->tag,
                                                            OFSFunction_Callback );

                                if( status == OK )
                                {
                                    ret = 0;
                                    EPGE_DBG((" CoreFile_natOpenWithData__Ljava_lang_String_2_3BII called APIOfsPostDataEx, tempStringBuffer = 0x%x, jlength = %d, fl->tag = %ld ",
                                            tempStringBuffer, jlength, fl->tag));
                                }
                                else
                                {
                                    EPGE_ERROR_DBG((" CoreFile_natOpenWithData__Ljava_lang_String_2_3BII called APIOfsPostDataEx FAILED, tempStringBuffer = 0x%x, jlength = %d, fl->tag = %ld ",
                                            tempStringBuffer, jlength, fl->tag));
                                }
                                fl->property_mask &= ~OFS_HTTP_HEADER_ENTRY_MASK  ; /*clear the HTTP header property flag*/

                            }
                        }

                        break;  /* from while */
                    }
                    fl = fl->next;
                }
            }
        }
    }

	if(NULL != toPost)
	{
		NAT_RELEASE_BYTEARRAY_ELEMENTS(env, jdata, toPost);
	}
    EPGE_DBG(("  natOpenWithData__Ljava_lang_String_2_3BII, ret = %d", ret));

    EPGE_EXIT_DBG((" CoreFile_natOpenWithData__Ljava_lang_String_2_3BII "));

    return ret;
}
/****************************************************************************
 *
 *  Function Name : Java_com_nds_core_CoreFile_natOpenWithData__Ljava_lang_String_2_3B_3BII
 *  Description   : Native method implementation for CoreFile::natOpenWithData
 *                  jumped.
 *
 *  Arguments     : env                 Java context
 *                  core_file           Java Corefile object
 *                  name                Java Corefile name String Object
*                   jheader             Java byte array for http Header data
 *                  jdata               Java byte array for send data
 *                  joffset             Offset into array for 1st byte.
 *                  jlength             Number of bytes to transmit.
 *
 *  Returns       : 0 for Okay, -1 otherwise
 *
 ******************************************************************************/

NATEXPORT jint NATCALL Java_com_nds_core_CoreFile_natOpenWithData__Ljava_lang_String_2_3B_3BII(NatEnv *env,
                                                jobject core_file,
                                                jstring name,
                                                jbyteArray jheader,
                                                jbyteArray jdata,
                                                jint joffset,
                                                jint jlength)
{
    STATUS status;
    jint ret = -1;
    FILE_LIST_ENTRY *fl = fFileListHead;
	jbyte *toPostData = NULL, *toPostHeader = NULL;
    ULONG sizeToPost = 0;
    /*ULONG datalen = (ULONG)JARRAY_LEN(env,jdata);
	    ULONG headerlen = (ULONG)JARRAY_LEN(env,jheader);*//*JNi stand*/
    int  url_len = 0;

    OBJ_TAG objtag = 0;
    OFS_OBJ_PROPERTY   objproperty = { 0, {{0}} };

	jsize datalen = NAT_GET_ARRAY_LEN(env,jdata);
	jsize headerlen = NAT_GET_ARRAY_LEN(env,jheader);
    EPGE_ENTRY_DBG((" CoreFile_natOpenWithData__Ljava_lang_String_2_3B_3BII "));

    if( datalen < jlength )
    {
        EPGE_ERROR_DBG(("CoreFile_natOpenWithData__Ljava_lang_String_2_3B_3BII -> ERROR - datalen < jlength  "));
		NAT_SIGNAL_EXCEPTION(env, NAT_EXCEPTION_ARRAYINDEXOUTOFBOUND, "Invalid length", 0);
    }

	toPostHeader = NAT_GET_BYTEARRAY_ELEMENTS(env,jheader);
    if (toPostHeader == NULL)
    {
        EPGE_ERROR_DBG(("CoreFile_natOpenWithData__Ljava_lang_String_2_3B_3BII -> ERROR - toPostHeader == NULL "));
		NAT_SIGNAL_EXCEPTION(env, NAT_EXCEPTION_NULLPOINTER, "Null array from Java", 0);
    }

	toPostData = NAT_GET_BYTEARRAY_ELEMENTS(env,jdata);
    if (toPostData == NULL)
    {
        EPGE_ERROR_DBG(("CoreFile_natOpenWithData__Ljava_lang_String_2_3B_3BII -> ERROR - toPostData == NULL "));
		NAT_SIGNAL_EXCEPTION(env, NAT_EXCEPTION_NULLPOINTER, "Null array from Java", 0);
    }
    else
    {
        if (joffset<0)
        {
            EPGE_ERROR_DBG(("CoreFile_natOpenWithData__Ljava_lang_String_2_3B_3BII -> ERROR - joffset<0 "));
			NAT_SIGNAL_EXCEPTION(env, NAT_EXCEPTION_ARRAYINDEXOUTOFBOUND, "Invalid length", 0);
        }
        else
        {
            if ((ULONG)joffset> (ULONG)datalen)
            {
                EPGE_ERROR_DBG(("CoreFile_natOpenWithData__Ljava_lang_String_2_3B_3BII -> ERROR - joffset>datalen "));
				NAT_SIGNAL_EXCEPTION(env, NAT_EXCEPTION_ARRAYINDEXOUTOFBOUND, "Invalid length", 0);
            }
            else
            {
                toPostData+=joffset;
                sizeToPost=(ULONG)(jlength);

                /* Firstly, find the linked list entry that relates to this file */
                while (fl != NULL)
                {
                    if (fl->core_file == core_file)
                    {
                        CollapseJavaStringToANSI( env, name );
                        fl->verify = FALSE;

                        url_len = strlen((char *)tempStringBuffer );
                        fl->fileName = (UBYTE *)PDalloc((url_len +1)*sizeof(UBYTE));
                        strcpy((char *)(fl->fileName), (char*)tempStringBuffer);

                        status = APIOfsCreateObjectTag(&objtag, OFSFunction_Callback);
                        if (status == OK)
                        {
                            objproperty.type = OFS_HTTP_HEADER_FULL;
                            objproperty.property.full_http_header.header_full = toPostHeader;
                            objproperty.property.full_http_header.full_header_length = (ULONG *)&headerlen;

                            status = APIOfsSetObjectProperty( objtag, &objproperty );
                            EPGE_DBG((" CoreFile_natOpenWithData__Ljava_lang_String_2_3B_3BII called APIOfsSetObjectProperty, status = %d, objtag = %ld, headerlen = %d ",
                                        status, objtag, headerlen));
                        }
                        else
                        {
                            EPGE_ERROR_DBG((" CoreFile_natOpenWithData__Ljava_lang_String_2_3B_3BII called APIOfsCreateObjectTag FAILED"));
                        }

                        if (status == OK)
                        {
                            fl->tag = objtag;
                            status = APIOfsPostDataEx(   tempStringBuffer,
                                                jlength,
                                                toPostData,
                                                fl->tag,
                                                OFSFunction_Callback);
                            if(status == OK)
                            {
                                ret = 0;

                                EPGE_DBG((" CoreFile_natOpenWithData__Ljava_lang_String_2_3B_3BII called APIOfsPostDataEx, status = %d, tempStringBuffer = 0x%x, jlength = %d, fl->tag = %ld ",
                                        status, tempStringBuffer, jlength, fl->tag ));
                            }
                            else
                            {
                                EPGE_ERROR_DBG((" CoreFile_natOpenWithData__Ljava_lang_String_2_3B_3BII called APIOfsPostDataEx FAILED , status = %d, tempStringBuffer = 0x%x, jlength = %d, fl->tag = %ld ",
                                        status, tempStringBuffer, jlength, fl->tag ));
                            }
                            fl->property_mask &= ~OFS_HTTP_HEADER_ENTRY_MASK; /*clear the HTTP header property flag*/
                        }
                        else
                        {
                            EPGE_ERROR_DBG((" CoreFile_natOpenWithData__Ljava_lang_String_2_3B_3BII called APIOfsSetObjectProperty FAILED , status = %d, objtag = %ld, headerlen = %d ",
                                        status, objtag, headerlen));
                        }
                        break;  /* from while */
                     }
                    fl = fl->next;
                }
            }
        }
    }

	if(NULL != toPostHeader)
	{
		NAT_RELEASE_BYTEARRAY_ELEMENTS(env, jheader, toPostHeader);
	}
	if(NULL != toPostData)
	{
		NAT_RELEASE_BYTEARRAY_ELEMENTS(env, jdata, toPostData);
	}
    EPGE_DBG(("  CoreFile_natOpenWithData__Ljava_lang_String_2_3B_3BII, ret = %d", ret));

    EPGE_EXIT_DBG((" CoreFile_natOpenWithData__Ljava_lang_String_2_3B_3BII "));

    return ret;
}


/****************************************************************************
 *
 *  Function Name : Java_com_nds_core_CoreFile_natSetHTTPHeaderField
 *  Description   : Native method implementation for CoreFile::natSetHTTPHeaderField
 *
 *  Arguments     : env                 Java context
 *                  core_file           Java Corefile object
 *                  name                Java Corefile name String Object
*                   jheaderFieldName        Header field entry name
 *                  jheaderFieldValue       Header field entry value
 *
 *  Returns       : 0 for Okay, -1 otherwise
 *
 ******************************************************************************/
NATEXPORT jint NATCALL Java_com_nds_core_CoreFile_natSetHTTPHeaderField(NatEnv *env,
                                                    jobject core_file,
                                                    jbyteArray jheaderFieldName,
                                                    jbyteArray jheaderFieldValue)
{
    STATUS status;
    jint ret = -1;
    FILE_LIST_ENTRY *fl = fFileListHead;
    jbyte *toPostHeaderName = NULL, *toPostHeaderValue = NULL;

/*    ULONG headernamelen = (ULONG)JARRAY_LEN(env,jheaderFieldName);
    	ULONG headervaluelen = (ULONG)JARRAY_LEN(env,jheaderFieldValue);*//*JNI stand*/

    OBJ_TAG objtag = 0;
    OFS_OBJ_PROPERTY   objproperty = { 0, {{0}} };

    jsize headernamelen = NAT_GET_ARRAY_LEN(env,jheaderFieldName);
    jsize headervaluelen = NAT_GET_ARRAY_LEN(env,jheaderFieldValue);
    EPGE_ENTRY_DBG((" CoreFile_natSetHTTPHeaderField "));

	toPostHeaderName = NAT_GET_BYTEARRAY_ELEMENTS(env,jheaderFieldName);
    if (toPostHeaderName == NULL)
    {
        EPGE_ERROR_DBG(("CoreFile_natSetHTTPHeaderField -> ERROR - toPostHeaderName == NULL  "));
		NAT_SIGNAL_EXCEPTION(env, NAT_EXCEPTION_NULLPOINTER, "Null array from Java", 0);
    }

   	toPostHeaderValue = NAT_GET_BYTEARRAY_ELEMENTS(env,jheaderFieldValue);
    if (toPostHeaderValue == NULL)
    {
        EPGE_ERROR_DBG(("CoreFile_natSetHTTPHeaderField -> ERROR - toPostHeaderValue == NULL  "));
		NAT_SIGNAL_EXCEPTION(env, NAT_EXCEPTION_NULLPOINTER, "Null array from Java", 0);
    }

    /* Firstly, find the linked list entry that relates to this file */
    while (fl != NULL)
    {
        if (fl->core_file == core_file)
        {
            fl->verify = FALSE;


            if(fl->tag == 0)
            {
                status = APIOfsCreateObjectTag(&objtag, OFSFunction_Callback);
                if(status == OK)
                {
                    fl->tag = objtag;
                    EPGE_DBG((" CoreFile_natSetHTTPHeaderField called APIOfsCreateObjectTag, status = %d, fl->tag = %ld",
                            status, fl->tag));
                }
                else
                {
                    EPGE_ERROR_DBG((" CoreFile_natSetHTTPHeaderField called APIOfsCreateObjectTag FAILED, status = %d, fl->tag = %ld",
                            status, fl->tag));
                }

            }
            else /* Another header entry-value is already provided */
            {
                EPGE_DBG((" CoreFile_natSetHTTPHeaderField, fl->tag = %ld already exists", fl->tag));
                status = OK;
            }

            if (status == OK)
            {
                objproperty.type = OFS_HTTP_HEADER_ENTRY;
                objproperty.property.one_header_entry.entry = toPostHeaderName;
                objproperty.property.one_header_entry.entry_length = headernamelen;

                objproperty.property.one_header_entry.value = toPostHeaderValue;
                objproperty.property.one_header_entry.value_length = (ULONG *)&headervaluelen;
                status = APIOfsSetObjectProperty(fl->tag, &objproperty);
                if(status == OK)
                {
                    ret = 0;
                    fl->property_mask |= OFS_HTTP_HEADER_ENTRY_MASK; /*Set the HTTP header flag */
                    EPGE_DBG((" CoreFile_natSetHTTPHeaderField called APIOfsSetObjectProperty, status = %d, toPostHeaderName = 0x%x, headernamelen = %d, toPostHeaderValue = 0x%x, headervaluelen = %d",
                            status, toPostHeaderName, headernamelen, toPostHeaderValue, headervaluelen));
                }
                else
                {
                    EPGE_ERROR_DBG((" CoreFile_natSetHTTPHeaderField called APIOfsSetObjectProperty FAILED, status = %d, toPostHeaderName = 0x%x, headernamelen = %d, toPostHeaderValue = 0x%x, headervaluelen = %d",
                            status, toPostHeaderName, headernamelen, toPostHeaderValue, headervaluelen));
                }
            }
          break;  /* from while */
         }

        fl = fl->next;
    }

	if(NULL != toPostHeaderName)
	{
		NAT_RELEASE_BYTEARRAY_ELEMENTS(env,jheaderFieldName,toPostHeaderName);
	}
	if(NULL != toPostHeaderValue)
	{
		NAT_RELEASE_BYTEARRAY_ELEMENTS(env,jheaderFieldValue,toPostHeaderValue);
	}
    EPGE_EXIT_DBG((" Java_com_nds_core_CoreFile_natSetHTTPHeaderField "));

    return ret;
}

/* return 0 on success */
NATEXPORT jint NATCALL Java_com_nds_core_CoreFile_natPreload(NatEnv *env, jclass thisClass, jstring name)
{
    STATUS status;
    jint ret = -1;

    EPGE_ENTRY_DBG((" CoreFile_natPreload "));

    CollapseJavaStringToANSI( env, name );
    status = APIOfsObjectPreload (tempStringBuffer);
    EPGE_DBG(("CoreFile_natPreload -> called APIOfsObjectPreload status = %d, tempStringBuffer = 0x%x",
                 status, tempStringBuffer));

    if (status == OK)
    {
        ret = 0;
    }

    EPGE_EXIT_DBG((" CoreFile_natPreload "));

    return ret;
}

/* return -1 when EOF reached, -2 on I/O error, else num of bytes read */
/* b : byte array buffer to place read data
   off : offset in buffer to place data
   len : number of bytes to read
   */
NATEXPORT jint NATCALL Java_com_nds_core_CoreFile_natRead(NatEnv *env,
                                        jobject core_file,
                                        jbyteArray b,
                                        jint off,
                                        jint len)
{
    jint ret = -1;  /* Default to EOF */
    FILE_LIST_ENTRY *fl = coreFileGetFileFromCoreFile(core_file);

    EPGE_ENTRY_DBG((" CoreFile_natRead "));

    if (fl != NULL)
    {
		jbyte *j_buf_ptr;
        j_buf_ptr = NAT_GET_BYTEARRAY_ELEMENTS(env, b);
        if (j_buf_ptr)
        {
            if ((off + len) <= NAT_GET_ARRAY_LEN(env, b))
            {
                if (fl->fp + len < fl->size)
                {
                    /* Reading less than file size */
                    memcpy (j_buf_ptr + off, fl->data+fl->fp,(size_t) len);
                    /* inc file pointer */
                    fl->fp += len;
                    ret = len;
                }
                else if (fl->fp == fl->size)
                {
                    /* file pointer @ EOF */
                    ret = -1;
                }
                else
                {
                    /* attempt to read beyond EOF, just read up to EOF */
                    memcpy (j_buf_ptr + off, fl->data+fl->fp, (size_t)( fl->size-fl->fp));
                    ret = fl->size-fl->fp;
                    /* Set file pointer to EOF */
                    fl->fp = fl->size;  /*CQ55573. Earlier it was not taking the last character. So changed from (size-1) to size.*/
                }
            }
            else
            {
                ret = -2;   /* op would overflow buffer : I/O error */
            }
			NAT_RELEASE_BYTEARRAY_ELEMENTS(env,b,j_buf_ptr);
        }
        else
        {
            ret = -2;   /* no buffer?? : I/O error */
        }
    }
    else
    {
        ret = -2;
    }

    EPGE_EXIT_DBG((" CoreFile_natRead "));

    return ret;
}

NATEXPORT jint NATCALL Java_com_nds_core_CoreFile_natAvailable(NatEnv *env, jobject core_file)
{
    ULONG available=0;
    FILE_LIST_ENTRY *fl = coreFileGetFileFromCoreFile(core_file);

    EPGE_ENTRY_DBG((" CoreFile_natAvailable "));

    if (fl != NULL)
    {
        available = fl->size - fl->fp;
    }

    EPGE_DBG(("CoreFile_natAvailable -> fl->size = %ld, fl->fp = %ld, available = %ld ",
                fl->size, fl->fp, available));

    EPGE_EXIT_DBG((" CoreFile_natAvailable "));

    return available;
}

NATEXPORT jlong NATCALL Java_com_nds_core_CoreFile_natLength(NatEnv *env, jobject core_file)
{
    ULONG length=0;
    jlong length_to_return;
    FILE_LIST_ENTRY *fl = coreFileGetFileFromCoreFile(core_file);

    EPGE_ENTRY_DBG((" CoreFile_natLength "));

    if (fl != NULL)
    {
        length = fl->size;
    }

    EPGE_DBG(("CoreFile_natLength -> fl->size = %ld, length = %ld ",
                fl->size, length));

    EPGE_EXIT_DBG((" CoreFile_natLength "));

    NAT_SET_LONG_VAL(length_to_return,0,length);
    return length_to_return;
}

/* skip forward n bytes in the file
   return number of bytes actually skipped */
NATEXPORT jlong NATCALL Java_com_nds_core_CoreFile_natSkip(NatEnv *env, jobject core_file, jlong n)
{
    FILE_LIST_ENTRY *fl = coreFileGetFileFromCoreFile(core_file);
    ULONG skipped=0;
    jlong temp_long;
    EPGE_ENTRY_DBG((" CoreFile_natSkip "));

    if (fl != NULL)
    {
        if (fl->fp + NAT_GET_LONG_LO(n) > fl->size)
        {
            skipped = fl->size - fl->fp;
        }
        else
        {
            skipped = NAT_GET_LONG_LO(n);
        }
        fl->fp += skipped;
    }

    EPGE_DBG(("CoreFile_natSkip -> n = %ld, fl->size = %ld, fl->fp = %ld, skipped = %ld",
                n, fl->size, fl->fp, skipped));

    EPGE_EXIT_DBG((" CoreFile_natSkip "));
    NAT_SET_LONG_VAL(temp_long,0,skipped);
    return temp_long;
}

/* return 0 on OK */
NATEXPORT jint NATCALL Java_com_nds_core_CoreFile_natReset(NatEnv *env, jobject core_file)
{
    i32 ret = -1;
    FILE_LIST_ENTRY *fl = coreFileGetFileFromCoreFile(core_file);

    EPGE_ENTRY_DBG((" CoreFile_natReset "));

    if (fl != NULL)
    {
        fl->fp = 0;
        ret = 0;
    }

    EPGE_DBG(("CoreFile_natReset -> ret = %d", ret));

    EPGE_EXIT_DBG((" CoreFile_natReset "));

    return (jint) ret;
}

NATEXPORT void NATCALL Java_com_nds_core_CoreFile_natSetCoreFileSemaphore(NatEnv *env, jclass thisClass, jint value)
{
    EPGE_ENTRY_DBG((" CoreFile_natSetCoreFileSemaphore "));

    g_CoreFileSemaphore = value;

    EPGE_EXIT_DBG((" CoreFile_natSetCoreFileSemaphore "));
}

NATEXPORT void NATCALL Java_com_nds_core_CoreFile_natSetCoreFileObject(NatEnv *env, jobject o)
{
    EPGE_ENTRY_DBG((" CoreFile_natSetCoreFileObject "));

    g_CoreFileObject = o;

    EPGE_EXIT_DBG((" CoreFile_natSetCoreFileObject "));
}


NATEXPORT void NATCALL Java_com_nds_core_CoreFile_natAddListener(NatEnv *env, jobject core_file,
                                               jobject listener, jint flags)
{
    int meth_index = 0;
    NAT_CLASSREF clsp;
    FILE_LIST_ENTRY *fl;

    EPGE_ENTRY_DBG((" CoreFile_natAddListener "));

    /* Add this listener to our list */
    fl = PDalloc(sizeof (FILE_LIST_ENTRY));
    if ((fl != NULL)&&(listener != 0))
    {
        EPGE_DBG(("CoreFile_natAddListener -> core_file = %ld, flags = %ld, listener = %ld",
                core_file, flags, listener));

        clsp = NAT_GET_OBJCLASSREF(env,listener);
        if(clsp != NULL)
        {
            fl->handler = listener;
            fl->core_file = core_file;
            fl->flags = flags;
#ifndef FEATURE_STANDARD_JNI
            meth_index = clsp->first_method_index;
#endif
            fl->tag = 0;        /* Don't know the tag until open is called */
            fl->methp =NAT_GET_METHOD(env, clsp, meth_index, "FileAction", "(II)V");
            fl->monitoringTag = 0;
            fl->data = NULL;    /* Don't know the data until file is acquired */
            fl->fp = 0;
            fl->fileName = NULL;
            fl->size = 0;
            fl->verify = FALSE;
            fl->property_mask = OFS_PROPERTY_TYPE_MASK_NONE ; /*clear the object properties mask*/
            fl->env = env;
            fl->error_data = NULL;
            fl->error_data_size = 0;
            if (fFileListHead == NULL)
            {
                /* 1st element in list */
                fl->next = NULL;
            }
            else
            {
                /* link into existing list */
                fl->next = fFileListHead;
            }
            fFileListHead = fl;
#ifndef FEATURE_STANDARD_JNI
            uChaiSetFinalizeCallback(env, core_file, coreFileFinalizer );/*<<TODO>> How to set finalizer in standard JNI..?*/
#endif
        }
        else
        {
            PDfree(fl);
            fl = NULL;
        }
    }
    else
    {
        if(fl != NULL)
        {
            PDfree(fl);
            fl = NULL;
        }
        /* TODO : out of memory */
    }

    EPGE_EXIT_DBG((" CoreFile_natAddListener "));

}

NATEXPORT jint NATCALL Java_com_nds_core_CoreFile_natClose(NatEnv *env, jobject core_file)
{
    return fileClose(env, core_file, FALSE);
}

void coreFileGetData( jobject jFile, UBYTE **dataPointer, ULONG *sizePointer )
{
    FILE_LIST_ENTRY *fl = coreFileGetFileFromCoreFile(jFile);

    EPGE_ENTRY_DBG((" coreFileGetData "));

	if ( fl != NULL )
	{
		*dataPointer = fl->data;
		*sizePointer = fl->size;
	} else {
		*dataPointer = NULL;
		*sizePointer = 0;
	}

    EPGE_EXIT_DBG((" coreFileGetData "));
}

/*****************************************************************************
*
* Function Name : Java_com_nds_core_CoreFile_natGetInfo
* Description   : Generic interface for getting information relating to a
*                 Java CoreFile object.
*
* Parameters    : IN : env       - Run time environment
*                 IN : core_file - Java CoreFile object
*                 IN : info_id   - Information ID that identifies the
*                                  information required
* Changes       :
* Returns       : The requested information or -1 if an error occurs
*
*****************************************************************************/
NATEXPORT jint NATCALL Java_com_nds_core_CoreFile_natGetInfo(NatEnv *env, jobject core_file, jint info_id)
{
    jint info = -1;
    FILE_LIST_ENTRY *fl;

    EPGE_ENTRY_DBG((" CoreFile_natGetInfo "));

    switch(info_id)
    {
        case COREFILE_INFO_ID_ERROR_CODE:
            fl = coreFileGetFileFromCoreFile(core_file);

            if (fl != NULL)
            {
                info = (jint)fl->errorCode;
            }
            break;

        default:
            break;
    }

    EPGE_EXIT_DBG((" CoreFile_natGetInfo "));

    return info;
}

/*****************************************************************************
*
* Function Name : Java_com_nds_core_CoreFile_natGetErrorInfo
* Description   : Generic interface for getting error information relating to
*                 a Java CoreFile object.
*
* Parameters    : IN : env       - Run time environment
*                 IN : core_file - Java CoreFile object
*                 IN : info_id   - Information ID that identifies the
*                                  information required
* Changes       :
* Returns       : The requested information or -1 if an error occurs
*
*****************************************************************************/
NATEXPORT jint NATCALL Java_com_nds_core_CoreFile_natGetErrorInfo(
            NatEnv *env, jobject coreFile, jobject coreFileErrorInfo)
{
    jint jRet = -1;
    FILE_LIST_ENTRY *fileEntry = coreFileGetFileFromCoreFile(coreFile);
    JNI_CORE_FILE_ERROR_INFO_OBJREF jni_error_info = NULLVAL;
    jbyteArray jTempErrorInfo = 0;

    EPGE_ENTRY_DBG((" CoreFile_natGetErrorInfo "));

    jni_error_info = (JNI_CORE_FILE_ERROR_INFO_OBJREF)NAT_GET_OBJREF(env, coreFileErrorInfo);
    if (NULLVAL != jni_error_info)
    {
        if (NULL != fileEntry->error_data)
        {
            jTempErrorInfo = JavaByteArrayFromCDataArray(env, fileEntry->error_data, fileEntry->error_data_size);
            jni_error_info = (JNI_CORE_FILE_ERROR_INFO_OBJREF)NAT_GET_OBJREF(env, coreFileErrorInfo);
            if (NULLVAL != jni_error_info)
                {
                    NAT_SET_OBJECT(env, jni_error_info, error_info, "[B", jTempErrorInfo);
                }
        }
        NAT_SET_INT(env, jni_error_info, error_code, fileEntry->errorCode);

        jRet = 0;
    }

    EPGE_EXIT_DBG((" CoreFile_natGetErrorInfo "));

    return jRet;
}

/*****************************************************************************
* Function Name : Java_com_nds_core_CoreFile_natCreateObjectTag
* Description       : Generic interface to create the OFS object tag for  Java CoreFile object.
* Parameters        : IN : env - Run time environment
* Returns               : The requested object TAG or 0 if an error occurs
*****************************************************************************/
NATEXPORT jint NATCALL Java_com_nds_core_CoreFile_natCreateObjectTag(NatEnv *env,jobject core_file)
{
    jint file_tag   = 0;
    OBJ_TAG obj_tag = 0;
    FILE_LIST_ENTRY *fl = fFileListHead;
    STATUS status = ERROR;

    EPGE_ENTRY_DBG((" natCreateObjectTag "));
    /* Firstly, find the linked list entry that relates to this core file object*/
    while (fl != NULL)
    {
        if (fl->core_file == core_file)
        {
            fl->verify = FALSE;
            if(fl->tag == 0)
            {
                status = APIOfsCreateObjectTag(&obj_tag, OFSFunction_Callback);
                EPGE_DBG(("APIOfsCreateObjectTag status [=%d]",status));
                if (OK == status)
                {
                    fl->tag  = obj_tag;
                    file_tag = obj_tag;
                }
            }
            else
            {
                EPGE_DBG(("natCreateObjectTag Object already created"));
            }
            break;
        }
        fl = fl->next;
    }
    EPGE_EXIT_DBG((" natCreateObjectTag "));
    return file_tag;
}

static STATUS SetOfsObjectProperty(jobject core_file, OFS_OBJ_PROPERTY_TYPE type, jint jvalue)
{
    STATUS status = ERROR;
    jint   ret    = -1;
    BOOLEAN found = FALSE;
    FILE_LIST_ENTRY * fl = fFileListHead;
    OFS_OBJ_PROPERTY obj_property = { 0, {{0}} };
    OFS_OBJ_PROPERTY_TYPE_MASK old_property_mask = OFS_PROPERTY_TYPE_MASK_NONE;

    EPGE_ENTRY_DBG(("SetOfsObjectProperty"));

    /* Firstly, find the linked list entry that relates to this file */
    while (fl != NULL && !found)
    {
        if (fl->core_file == core_file)
        {
            fl->verify = FALSE;
            found = TRUE;
            break;
        }
        fl = fl->next;
    }

    /*if found if true fl will always have valid pointer*/
    if (found && fl->tag != 0) /*Valid TAG*/
    {
        old_property_mask = fl->property_mask;
        obj_property.type = type;

        switch (type)
        {
        case OFS_OBJECT_CACHING_PRIORITY:
            /*Assign the priority paased by Application*/
            obj_property.property.caching_priority.caching_priority = (OFS_OBJ_CACHING_PRIORITY)jvalue;
            fl->property_mask |= OFS_OBJECT_CACHING_PRIORITY_MASK;
            status = OK;
            break;
#ifndef FEATURE_INTERACTIVES_SUPPORTED_FOR_FUSION /*Redirection not supported in FUSION*/

        case OFS_HTTP_AUTO_REDIRECTION_SUPPORT:
            /*Assign the number of redirection requested by Application, if redirection happens. */
            obj_property.property.ofs_http_redirection_prop.num_redirects = (UBYTE)jvalue;
            fl->property_mask |= OFS_HTTP_REDIRECTION_REQUIRED_MASK;
            status = OK;
            break;
#endif

        default:
            EPGE_ERROR_DBG(("SetOfsObjectProperty: invalid type passed [%d].", type));
            break;
        }

        if (status == OK)
        {
            status = APIOfsSetObjectProperty(fl->tag, &obj_property);
            EPGE_DBG(("APIOfsSetObjectProperty status [=%d]", status));
        }

        if (OK == status)
        {
            ret = 0;
        }
        else
        {
            fl->property_mask = old_property_mask;
        }
    }

    EPGE_EXIT_DBG((" SetOfsObjectProperty "));
    return ret;
}


/*****************************************************************************
* Function Name : Java_com_nds_core_CoreFile_natSetPriority
* Description   : Generic interface to set the core file priority.
* Parameters    : IN : env - Run time environment
*               : IN : jobject.
*               : IN : Priority.
* Returns       : The requested information or -1 if an error occurs
*****************************************************************************/
NATEXPORT jint NATCALL Java_com_nds_core_CoreFile_natSetPriority(NatEnv *env,
    jobject core_file, jint jpriority)
{
    return SetOfsObjectProperty(core_file, OFS_OBJECT_CACHING_PRIORITY, jpriority);
}

#ifndef FEATURE_INTERACTIVES_SUPPORTED_FOR_FUSION
/*****************************************************************************
* Function Name : Java_com_nds_core_CoreFile_natSetRedirection
* Description   : Generic interface to set the core file redirection property.
* Parameters    : IN : env - Run time environment
*               : IN : jobject.
*               : IN : jNumOfRetries.
* Returns       : 0 on success or -1 if an error occurs
*****************************************************************************/
NATEXPORT jint NATCALL Java_com_nds_core_CoreFile_natSetRedirection(NatEnv *env,
    jobject core_file, jint jNumOfRetries)
{
    return SetOfsObjectProperty(core_file, OFS_HTTP_AUTO_REDIRECTION_SUPPORT, jNumOfRetries);
}
#endif

/*****************************************************************************
* Function Name : Java_com_nds_core_CoreFile_natgetMimeType
* Description   : Interface to know MIME TYPE.
* Parameters    : IN : env - Run time environment
*               : IN : jobject.
*               : IN : jfileTag
* Returns       : The requested information.
*****************************************************************************/
NATEXPORT jstring NATCALL Java_com_nds_core_CoreFileInfo_natgetMIMEType(NatEnv *env,
                                    jobject CoreFileInfo, jint jfileTag)
{
    STATUS status = ERROR;
    jstring jMIMEType  = 0;
    OFS_OBJECT_INFORMATION obj_info = {0};

    EPGE_ENTRY_DBG((" natgetMIMEType "));
    if (env != NULL)
    {
        status = APIOfsGetObjectInformation((ULONG)jfileTag, &obj_info);
        EPGE_DBG(("APIOfsGetObjectInformation status [=%d]",status));
        if (OK == status)
        {
            jMIMEType = JavaStringFromCDataArray(env, (UBYTE*)(*(obj_info.information.http_info.mime_type))
                                                , obj_info.information.http_info.mime_type_len);
        }
    }
    EPGE_EXIT_DBG((" natgetMIMEType "));
    return jMIMEType;
}

/*****************************************************************************
* Function Name : Java_com_nds_core_CoreFile_natIsArchiveFile
* Description   : Interface to know it is archive file or not.
* Parameters    : IN : env - Run time environment
*               : IN : jobject.
* Returns       : 0 if not a archive file, 1 if archive file.
*****************************************************************************/
NATEXPORT jint NATCALL Java_com_nds_core_CoreFile_natIsArchiveFile(NatEnv *env,jclass obj,
                        jobject CoreFile)
{
    jint is_archive_file = -1;
    STATUS status   = ERROR;
    OFS_OBJ_PROPERTY obj_property = { 0, {{0}} };
	JNI_CORE_FILE_OBJREF jObjPtr = NULLVAL;
	jint int_vl;
    FILE_LIST_ENTRY *fl      = fFileListHead;

    EPGE_ENTRY_DBG((" natIsArchiveFile "));
    if ((env != NULL)&&(CoreFile != (jobject)0))
    {
	jObjPtr = (JNI_CORE_FILE_OBJREF)NAT_GET_OBJREF(env, CoreFile);
		int_vl=NAT_GET_INT(env,jObjPtr,fileTag);
        while (fl != NULL)
        {
            if( fl->core_file ==  CoreFile && jObjPtr != NULLVAL )
            {
                int_vl= fl->tag;
		NAT_SET_INT(env, jObjPtr, fileTag, int_vl);
                break;
            }
            fl = fl->next;
        }
        obj_property.type = OFS_OBJECT_IS_ARCHIVE;
        status = APIOfsGetObjectProperty( fl->tag, &obj_property);
        EPGE_DBG(("APIOfsGetObjectProperty status [=%d]",status));
        if (OK == status)
        {
            if (obj_property.property.ofs_archive_obj_prop.is_archive)
                is_archive_file = (jint)FILE_TYPE_ARCHIVE;
            else
                is_archive_file = (jint)FILE_TYPE_REGULAR;
        }
    }
    else
    {
	  EPGE_DBG((" natIsArchiveFile -> invalid object \n"));
    }
    EPGE_EXIT_DBG((" natIsArchiveFile "));
    return is_archive_file;
}


#ifndef FEATURE_INTERACTIVES_SUPPORTED_FOR_FUSION
/*****************************************************************************
* Function Name : Java_com_nds_core_ArchiveFileInfo_natGetArchiveFileRoot
* Description   : Interface to Get the root directory of the archive file members.
* Parameters    : IN : env - Run time environment
*               : IN : jobject.
* Returns       : The requested information or -1 if an error occurs
*****************************************************************************/
NATEXPORT jstring NATCALL Java_com_nds_core_ArchiveFileInfo_natGetArchiveFileRoot(NatEnv *env,
                                    jobject ArchiveFileInfo, jint jfileTag)
{
    STATUS status = ERROR;
    jstring archive_root  = 0;
    OFS_ARCHIVE_INFO_REQUEST ofs_archive_info_req = {0, 0, 0, 0};
    OFS_ARCHIVE_INFORMATION archive_obj_info      = {0, 0, 0, 0, 0, {0}, NULL};

    EPGE_ENTRY_DBG((" natGetArchiveFileRoot "));
    if (env != NULL)
    {
        ofs_archive_info_req.object_tag = (ULONG)jfileTag;

        status = APIOfsGetArchiveInformation(&ofs_archive_info_req, &archive_obj_info);
        EPGE_DBG(("natGetArchiveFileRoot : APIOfsGetArchiveInformation: status [= %d]",status));
        if (OK == status)
        {
            archive_root = JavaStringFromCDataArray(env, archive_obj_info.root_locator_url, OFS_NSA_MAX_ROOT_LOCATOR_URL_LENGTH);
        }
    }
    EPGE_EXIT_DBG((" natGetArchiveFileRoot "));
    return archive_root  ;
}

/*****************************************************************************
* Function Name : Java_com_nds_core_ArchiveFileInfo_natGetNumOfFilesInArchive
* Description   : Interface to get the no of files in Archive .
* Parameters    : IN : env - Run time environment
*               : IN : jobject.
* Returns       : The requested information or -1 if an error occurs
*****************************************************************************/
NATEXPORT jint NATCALL Java_com_nds_core_ArchiveFileInfo_natGetNumOfFilesInArchive(NatEnv *env,
                                    jobject ArchiveFileInfo, jint jfileTag)
{
    STATUS status   = ERROR;
    jint num_of_files = -1;
    OFS_ARCHIVE_INFO_REQUEST ofs_archive_info_req = {0, 0, 0, 0};
    OFS_ARCHIVE_INFORMATION archive_obj_info      = {0, 0, 0, 0, 0, {0}, NULL};

    EPGE_ENTRY_DBG((" natGetNumOfFilesInArchive "));
    if (env != NULL)
    {
        ofs_archive_info_req.object_tag = (ULONG)jfileTag;

        /* this will give the number of archive files */
        status = APIOfsGetArchiveInformation(&ofs_archive_info_req, &archive_obj_info);
        EPGE_DBG(("natGetNumOfFilesInArchive:APIOfsGetArchiveInformation: status [= %d]",status));

        if (OK == status)
        {
            num_of_files = (jint)archive_obj_info.total_num_of_files;
        }
    }
    EPGE_EXIT_DBG((" natGetNumOfFilesInArchive "));
    return num_of_files;
}

/*****************************************************************************
* Function Name : Java_com_nds_core_ArchiveFileInfo_natGetArchiveFileMembers
* Description   : Interface to get the Archive File member.
* Parameters    : IN : env - Run time environment
*               : IN : jobject.
* Returns       : The requested information or -1 if an error occurs
*****************************************************************************/
NATEXPORT jint NATCALL Java_com_nds_core_ArchiveFileInfo_natGetArchiveFileMembers(NatEnv *env,
                                jobject ArchiveFileInfo, jint jfileTag, jint jnumOfFiles,jobjectArray jObjArray)
{
    jint ret = -1;
    STATUS status = ERROR;
    ULONG member_index = 0;
    ULONG numOfFiles = 0;
    OFS_ARCHIVE_INFO_REQUEST ofs_archive_info_req = {0, 0, 0, 0};
    OFS_ARCHIVE_INFORMATION archive_obj_info = {0, 0, 0, 0, 0, {0}, NULL};
    jstring jTempString = 0;

    EPGE_ENTRY_DBG((" natGetArchiveFileMembers "));
    if (env != NULL)
    {
        ofs_archive_info_req.object_tag = (ULONG)jfileTag;
        numOfFiles = (ULONG)jnumOfFiles;

        ofs_archive_info_req.num_of_files = numOfFiles;
        archive_obj_info.nsa_file_info = (NSA_FILE_INFORMATION *)APIMalloc(numOfFiles*sizeof(NSA_FILE_INFORMATION));
        memset(archive_obj_info.nsa_file_info, 0, (numOfFiles)*sizeof(NSA_FILE_INFORMATION));
        status = APIOfsGetArchiveInformation(&ofs_archive_info_req, &archive_obj_info);
        EPGE_DBG(("natGetArchiveFileMembers:APIOfsGetArchiveInformation: status [= %d]",status));
        if (OK == status)
        {
            for (member_index=0; member_index < numOfFiles ; member_index++)
            {
                archive_obj_info.nsa_file_info[member_index].content_url = (UBYTE *)APIMalloc((archive_obj_info.nsa_file_info[member_index].content_url_length)*sizeof(UBYTE));
            }

            status = APIOfsGetArchiveInformation(&ofs_archive_info_req, &archive_obj_info);
            EPGE_DBG(("natGetArchiveFileMembers:APIOfsGetArchiveInformation: status [= %d]",status));
            if (OK == status)
            {
                for(member_index=0; member_index < numOfFiles ; member_index++)
                {
                    jTempString = JavaStringFromCDataArray(env,
                                  archive_obj_info.nsa_file_info[member_index].content_url,
                                  archive_obj_info.nsa_file_info[member_index].content_url_length);

                	NAT_SET_OBJECTARRAY_ELEMENT(env, jObjArray, member_index, jTempString);

                }
                ret = 0;
            }
            for (member_index=0; member_index < jnumOfFiles ; member_index++)
            {
                if (archive_obj_info.nsa_file_info[member_index].content_url != NULL)
                    APIFree(archive_obj_info.nsa_file_info[member_index].content_url);
            }
        }
        if (archive_obj_info.nsa_file_info != NULL)
            APIFree(archive_obj_info.nsa_file_info);
    }
    EPGE_EXIT_DBG((" natGetArchiveFileMembers "));
    return ret;
}
#endif


/*****************************************************************************
*
* Function Name : Java_com_nds_core_CoreFile_natClearUnusedObjects
* Description   : Generic interface for clearing unused objects from requested source
*
* Parameters    :
*
*
* Changes       :
* Returns       : MC_TRUE if clear operation was successful
*
*****************************************************************************/

NATEXPORT jboolean NATCALL Java_com_nds_core_CoreFile_natClearUnusedObjects(NatEnv * env, jclass thisclass, jbyte jsourceType)
{
	STATUS status	=	ERROR;
	jboolean ret=NAT_FALSE;

	EPGE_ENTRY_DBG((" CoreFile_natClearUnusedObjects "));
	EPGE_DBG(("CoreFile_natClearUnusedObjects -> calling APIOfsCacheClear jsourceType = %ld", jsourceType));

    status = APIOfsCacheClear((OBJECT_SOURCE)jsourceType,NULL);
    if(status == OK)
	{
		ret= NAT_TRUE;
	}
	EPGE_DBG(("CoreFile_natClearUnusedObjects -> APIOfsCacheClear returned status = %ld", status));
	EPGE_EXIT_DBG((" CoreFile_natClearUnusedObjects "));
	return ret;
}

/*****************************************************************************
*
* Description   : Clean up when CoreFile object is being destroyed:
*
* Parameters    : env          java environment
*                 	     me           this CoreAudio object
*
*****************************************************************************/

NATEXPORT void NATCALL Java_com_nds_core_CoreFile_natCoreFileFinalizer(NatEnv *env,jobject obj, jobject core_file)
{
	EPGE_ENTRY_DBG((" CoreFile_natCoreFileFinalizer "));
	if(core_file != (jobject)0)
	{
		coreFileFinalizer(env,core_file);
	}
	EPGE_EXIT_DBG((" CoreFile_natCoreFileFinalizer "));
}

#ifdef FEATURE_INTERACTIVES_SUPPORTED_FOR_FUSION
NATEXPORT jint NATCALL Java_com_nds_core_CoreFile_natReadInt(NatEnv *env, jobject core_file)
{
	FILE_LIST_ENTRY *fl = coreFileGetFileFromCoreFile(core_file);
	jint ret = 0;
	jint temp = 0;


	EPGE_ENTRY_DBG((" CoreFile_natReadInt "));

    if (fl != NULL)
    {
    	temp = fl->data[fl->fp]<<24;
		ret|=temp;
		temp = fl->data[fl->fp+1]<<16;
		ret|=temp;
		temp = fl->data[fl->fp+2]<<8;
		ret|=temp;
		temp = fl->data[fl->fp+3];
		ret|=temp;
		fl->fp+=4;
    }


    EPGE_EXIT_DBG((" CoreFile_natReadInt "));

    return ret;
}

NATEXPORT jshort NATCALL Java_com_nds_core_CoreFile_natReadShort(NatEnv *env, jobject core_file)
{
	FILE_LIST_ENTRY *fl = coreFileGetFileFromCoreFile(core_file);
	jshort ret = 0;
	jshort temp = 0;


	EPGE_ENTRY_DBG((" CoreFile_natReadShort "));

    if (fl != NULL)
    {
		temp = fl->data[fl->fp]<<8;
		ret|=temp;
		temp = fl->data[fl->fp+1];
		ret|=temp;
		fl->fp+=2;
    }


    EPGE_EXIT_DBG((" CoreFile_natReadShort "));

    return ret;
}

NATEXPORT jchar NATCALL Java_com_nds_core_CoreFile_natReadChar(NatEnv *env, jobject core_file)
{
	FILE_LIST_ENTRY *fl = coreFileGetFileFromCoreFile(core_file);
	jchar ret = 0;
	jchar temp = 0;


	EPGE_ENTRY_DBG((" CoreFile_natReadChar "));

    if (fl != NULL)
    {
    	temp = fl->data[fl->fp];
		ret|=temp;
		fl->fp+=1;
    }


    EPGE_EXIT_DBG((" CoreFile_natReadChar "));

    return ret;
}

NATEXPORT jstring NATCALL Java_com_nds_core_CoreFile_natReadString(NatEnv *env,
                                    jobject CoreFile)
{
    jstring retString  = 0;
	int i = 0;
	FILE_LIST_ENTRY *fl = coreFileGetFileFromCoreFile(CoreFile);

    EPGE_ENTRY_DBG((" natReadString "));

	while((fl->data[fl->fp+i]!=0) && (i< MAX_STRING_BUFFER_SIZE))
	{
		i++;
	}

	memcpy(&g_TempStringBuffer,&(fl->data[fl->fp]),i);

    retString = JavaStringFromCDataArray(env, g_TempStringBuffer, i);

	fl->fp+=(i+1);

    EPGE_EXIT_DBG((" natReadString "));
    return retString;
}
#endif

/*****************************************************************************
*
* Function Name : SendOFSRequest
* Description   : appsigning is not required, it send the request to ofs
*
*
* Parameters    : FILE_LIST_ENTRY **
* Changes       :
* Returns       : jint
*
*****************************************************************************/

static jint SendOFSRequest(FILE_LIST_ENTRY *fl)
{
	jint ret = -1;
	STATUS status = ERROR;
    EPGE_ENTRY_DBG((" SendOFSRequest "));

    if( fl->property_mask == OFS_PROPERTY_TYPE_MASK_NONE ) /*if none of object property set use APIOfsObjectOpen else  use APIOfsObjectOpenEx*/
    {
        EPGE_DBG(("  SendOFSRequest property_mask == FALSE "));

        status = APIOfsObjectOpen (fl->fileName, (UBYTE *)"r", 0, &(fl->tag));
        EPGE_DBG(("  SendOFSRequest called APIOfsObjectOpen, status = %d, fl->tag = %ld ",
                    status, fl->tag));
        if (status == OK)
        {
          /* Now we have put in the open request, check to see if the app has
             requested update notification, and if so request it from the CORE */
          if ((fl->flags & FILE_FLAG_NOTIFY_UPDATED) == FILE_FLAG_NOTIFY_UPDATED)
          {
              EPGE_DBG(("  SendOFSRequest called APIOfsStartMonitoringObject"));
#ifdef FEATURE_INTERACTIVES_SUPPORTED_FOR_FUSION
              APIOfsStartMonitoringObject(fl->fileName, &(fl->tag));
#else
              APIOfsStartMonitoringObject(fl->fileName, &(fl->monitoringTag));
#endif
          }
          ret = 0;
        }
        else
        {
            EPGE_ERROR_DBG(("  SendOFSRequest called APIOfsObjectOpen FAILED, status = %d, fl->tag = %ld ",
                    status, fl->tag));
        }
    }
    else
    {
        /* If the header is set, there should be a valid tag available.
           Also, Since the header is set, there is no need to monitor
           since this should be a HTTP request.
        */
        EPGE_DBG((" SendOFSRequest property_mask == TRUE "));

        if( fl->tag == 0 )
        {
            EPGE_DBG((" SendOFSRequest, fl->tag == 0, ret = -1"));
            /* If the OFS object property is set, there should be a valid tag
               available. If application request to monitor these object as
               well we need to add monitor object call as well */
            ret = -1;
        }
        else /* fl->tag is set when header is provided */
        {
            status = APIOfsObjectOpenEx( fl->fileName,
                                (UBYTE *)"r",
                                0,
                                fl->tag,
                                OFSFunction_Callback
                               );
            EPGE_DBG((" SendOFSRequest called APIOfsObjectOpenEx, status = %d, fl->fileName = 0x%x, fl->tag = %ld ",
                    status, fl->fileName, fl->tag));

             if( status == OK )
             {
                ret = 0;
             }
             else
             {
                EPGE_ERROR_DBG((" SendOFSRequest called APIOfsObjectOpenEx FAILED , status = %d, fl->fileName = 0x%x, fl->tag = %ld ",
                    status, fl->fileName, fl->tag));
             }
            fl->property_mask &= ~ OFS_HTTP_HEADER_ENTRY_MASK; /*Clear the HTTP header bit  in property mask*/
        }
    }

    EPGE_DBG((" SendOFSRequest, ret = %d", ret));

    EPGE_EXIT_DBG((" SendOFSRequest "));

   return ret;
}


/*****************************************************************************
*
* Function Name : Process_event_OFS_objectAcquired
* Description   : Core file acquire, no need to validate as appsign is desable
*
*
* Parameters    : FILE_LIST_ENTRY *fl
* Changes       :
* Returns       : void
*
*****************************************************************************/


static void Process_event_OFS_objectAcquired(FILE_LIST_ENTRY *fl, PL_OFS_OBJECT_ACQUIRED *oa_payload )
{
	fl->data = oa_payload->obj_ptr;
	fl->size = oa_payload->object_size;
	fl->errorCode = ERR_CODE_NO_ERROR;
    fl->fp = 0; /* New file, so reset the fp */
    EPGE_ENTRY_DBG((" Process_event_OFS_objectAcquired "));

	/* is this listener interested in acquired notifications? */
	if (fl->flags & FILE_FLAG_NOTIFY_ACQUIRED)
	{
        EPGE_DBG((" Process_event_OFS_objectAcquired -> calling callFileListener(FILE_FLAG_NOTIFY_ACQUIRED)"));
		callFileListener(fl, FILE_FLAG_NOTIFY_ACQUIRED);
	}

    EPGE_EXIT_DBG((" Process_event_OFS_objectAcquired "));
}


#ifdef FEATURE_APPLICATION_SIGNING


/*****************************************************************************
*
* Function Name : HashfileHandler
* Description   : Handler for EV_IENG_HASHFILE_STATUS events
*
*
* Parameters    : ULONG, void *
* Changes       :
* Returns       : STATUS_DEFER_DEFAULT
*
*****************************************************************************/

STATUS HashfileHandler(ULONG event, void *payload)
{

    STATUS status = STATUS_DEFER_DEFAULT;

	PL_HASHFILE_STATUS_NOTIFICATION *pl = (PL_HASHFILE_STATUS_NOTIFICATION *) payload;

    EPGE_ENTRY_DBG((" HashfileHandler "));

    if (pl)
    {
        APPSIGN_ACTION appSignAction = ACTION_DO_NOTHING;
        APPMGRGetApplicationSigningAction(&appSignAction);

        EPGE_DBG(("HashfileHandler -> called APPMGRGetApplicationSigningAction appSignAction = %d", appSignAction));

        switch(appSignAction)
        {

             case ACTION_ACQURE_APP_FILE:
                 {

                  EPGE_DBG(("HashfileHandler -> calling APPMGRSetApplicationSigningAction(ACTION_DO_NOTHING)"));

                  APPMGRSetApplicationSigningAction(ACTION_DO_NOTHING);
                  HashFileAcquired(pl->szURL);
                  status = OK;
                 }
                  break;
             default:
                  status = STATUS_DEFER_DEFAULT;

        }
    }

    EPGE_DBG(("HashfileHandler -> status = %d", status));

    EPGE_EXIT_DBG((" HashfileHandler "));
	return status;
}

/*****************************************************************************
*
* Function Name : ProcessNatOpenRequest
* Description   : AppSigning enable, send a ofs req if requested file is from same context
*		  other wise save this request in pending list
*
* Parameters    : FILE_LIST_ENTRY **
* Changes       :
* Returns       : jint
*
*****************************************************************************/


static jint ProcessNatOpenRequest(FILE_LIST_ENTRY *fl)
{
	HASHFILE_STATUS hashfile_status = HASHFILE_INVALID;

	STATUS status  = ERROR;
	jint   ret     = -1;

    EPGE_ENTRY_DBG((" ProcessNatOpenRequest "));

    status = APIGetHashfileStatus(&hashfile_status);
    EPGE_DBG(("ProcessNatOpenRequest -> called APIGetHashfileStatus status = %d, hashfile_status = %d",
                status, hashfile_status));

    if(hashfile_status == HASHFILE_VALID)
    {
        BOOLEAN isSameContext = TRUE;


        isSameContext = APIIsSameStartTriggerContext(fl->fileName);

        EPGE_DBG(("ProcessNatOpenRequest -> called APIIsSameStartTriggerContext isSameContext = %d, fl->fileName = 0x%x",
                    isSameContext , fl->fileName));

        if(isSameContext == TRUE) /*send a OFS request*/
        {
            if( fl->property_mask == OFS_PROPERTY_TYPE_MASK_NONE) /*if none of object property set use APIOfsObjectOpen else use APIOfsObjectOpenEx*/
            {
                EPGE_DBG(("ProcessNatOpenRequest -> fl->property_mask == FALSE "));

                status = APIOfsObjectOpen (fl->fileName, (UBYTE *)"r", 0, &(fl->tag));

                EPGE_DBG(("ProcessNatOpenRequest -> called APIOfsObjectOpen status = %d, fl->fileName = 0x%x, fl->tag = %ld",
                            status, fl->fileName, fl->tag));
            }
            else
            {
                /* If the header is set, there should be a valid tag available.
                   Also, Since the header is set, there is no need to monitor
                   since this should be a HTTP request.
                */

                EPGE_DBG((" ProcessNatOpenRequest property_mask == TRUE "));

                if( fl->tag == 0 )
                {
                    EPGE_DBG((" ProcessNatOpenRequest, fl->tag == 0, ret = -1"));
                    ret = -1;
                    status  = ERROR;
                }
                else
                {
                    status = APIOfsObjectOpenEx( fl->fileName,
                                        (UBYTE *)"r",
                                        0,
                                        fl->tag,
                                        OFSFunction_Callback
                                       );
                    EPGE_DBG((" ProcessNatOpenRequest called APIOfsObjectOpenEx, status = %d, fl->fileName = 0x%x, fl->tag = %ld ",
                            status, fl->fileName, fl->tag));

                     if(status == OK)
                        {ret = 0; }
                     else
                     {
                        EPGE_ERROR_DBG((" ProcessNatOpenRequest called APIOfsObjectOpenEx FAILED , status = %d, fl->fileName = 0x%x, fl->tag = %ld ",
                            status, fl->fileName, fl->tag));
                     }
                     fl->property_mask &= ~OFS_HTTP_HEADER_ENTRY_MASK;/*Clear HTTP Header bit in property mask*/
                }
            }
            if (status == OK)
            {
                no_of_ofs_request++;
              /* Now we have put in the open request, check to see if the app has
                 requested update notification, and if so request it from the CORE */
              if ((fl->flags & FILE_FLAG_NOTIFY_UPDATED) == FILE_FLAG_NOTIFY_UPDATED)
              {
                  EPGE_DBG(("ProcessNatOpenRequest -> calling APIOfsStartMonitoringObject "));
#ifdef FEATURE_INTERACTIVES_SUPPORTED_FOR_FUSION
              	  APIOfsStartMonitoringObject(fl->fileName, &(fl->tag));
#else
                  APIOfsStartMonitoringObject(fl->fileName, &(fl->monitoringTag));
#endif
              }
              ret = 0;
            }

        }
        else /*Requested File is from some different context*/
        {
            addCoreFileToPendingList(fl->core_file);
            if(no_of_ofs_request == 0) /* Send a request to acquire new nds.hashfile*/
            {

                EPGE_DBG(("HashfileHandler -> calling APPMGRSetApplicationSigningAction(ACTION_ACQURE_APP_FILE)"));
                APPMGRSetApplicationSigningAction(ACTION_ACQURE_APP_FILE);
                status = APIInitAppVerification(fl->fileName);
                EPGE_DBG(("HashfileHandler -> called APIInitAppVerification status = %d, fl->fileName = 0x%x",
                            status, fl->fileName));
                if(status == OK)
                {

                  fPendingFileList->sameContext = TRUE;
                }


            }
            ret = 0;
        }
    }
    else if(hashfile_status == HASHFILE_ACQUISITION_IN_PROGRESS)
    {
        addCoreFileToPendingList(fl->core_file);
        ret = 0;
    }
    else if(hashfile_status == HASHFILE_INVALID)
    {
        BOOLEAN isSameContext = FALSE;
        isSameContext = APIIsSameStartTriggerContext(fl->fileName);
        EPGE_DBG(("HashfileHandler -> called APIIsSameStartTriggerContext isSameContext = %d, fl->fileName = 0x%x",
            isSameContext, fl->fileName));

        if(isSameContext == FALSE)
        {
            EPGE_DBG(("HashfileHandler -> calling APPMGRSetApplicationSigningAction(ACTION_ACQURE_APP_FILE)"));

            APPMGRSetApplicationSigningAction(ACTION_ACQURE_APP_FILE);
            addCoreFileToPendingList(fl->core_file);
            status = APIInitAppVerification(fl->fileName);
            EPGE_DBG(("HashfileHandler -> called APIInitAppVerification status = %d, fl->fileName = 0x%x",
                status, fl->fileName));
            if(status == OK)
            {
              ret = 0;
              fPendingFileList->sameContext = TRUE;
            }
        }
    }
    EPGE_DBG(("HashfileHandler -> ret = %d", ret));
    EPGE_EXIT_DBG((" ProcessNatOpenRequest "));

    return ret;

}


/*****************************************************************************
*
* Function Name : addCoreFileToPendingList
* Description   : AppSigning enable, but requested file is from some other context save the rquest to pending list
*
*
* Parameters    : jobject
* Changes       :
* Returns       : void
*
*****************************************************************************/

static void addCoreFileToPendingList(jobject coreFile)
{

  PENDING_FILE_REQ *temp = NULL;

  EPGE_ENTRY_DBG((" addCoreFileToPendingList "));

  temp = APIMalloc(sizeof(PENDING_FILE_REQ));
  if(temp != NULL)
  {
    temp->coreFile    = coreFile;
    temp->next        = fPendingFileList;
    fPendingFileList  = temp;
  }

    EPGE_EXIT_DBG((" addCoreFileToPendingList "));
}


/*****************************************************************************
*
* Function Name : sendRequestForNewContextFile
* Description   : core file is from new context. it will send a request to acquire new nds.hashfile
*
*
* Parameters    :
* Changes       :
* Returns       : void
*
*****************************************************************************/

static void sendRequestForNewContextFile()
{
   FILE_LIST_ENTRY		  *fl = NULL;

   HASHFILE_STATUS  hashfile_status = HASHFILE_INVALID;
   PENDING_FILE_REQ *pfileReq       = fPendingFileList;

   EPGE_ENTRY_DBG((" sendRequestForNewContextFile "));

   APIGetHashfileStatus(&hashfile_status);

   EPGE_DBG(("sendRequestForNewContextFile -> called APIGetHashfileStatus hashfile_status = %d", hashfile_status));

   if(hashfile_status != HASHFILE_ACQUISITION_IN_PROGRESS)
   {

		while(pfileReq != NULL)
		{
			if(pfileReq->sameContext != TRUE)
			{
				fl = fFileListHead;
				while(fl)
				{
					if(fl->core_file == pfileReq->coreFile)
					{
						STATUS status = ERROR;
                        EPGE_DBG(("sendRequestForNewContextFile -> calling APPMGRSetApplicationSigningAction(ACTION_ACQURE_APP_FILE)"));
                        APPMGRSetApplicationSigningAction(ACTION_ACQURE_APP_FILE);
                        status = APIInitAppVerification(fl->fileName);
                        EPGE_DBG(("sendRequestForNewContextFile -> called APIInitAppVerification status = %d, fl->fileName = 0x%x",
                                    status, fl->fileName));

                        if(status == OK)
						{

						  pfileReq->sameContext = TRUE;
						  break;
						}

					}
					fl = fl->next;
				}
				break;
			}
			pfileReq = pfileReq->next;
		}
   }

    EPGE_EXIT_DBG((" sendRequestForNewContextFile "));

}

/*****************************************************************************
*
* Function Name : HashFileAcquired
* Description   : Got the notification of new nds.hashfile
*
*
* Parameters    : UBYTE *
* Changes       :
* Returns       : void
*
*****************************************************************************/


static void HashFileAcquired(UBYTE *szURL)
{
	FILE_LIST_ENTRY		         *fl = NULL;
    HASHFILE_STATUS  hashfile_status = HASHFILE_INVALID;
    PENDING_FILE_REQ       *pfileReq = fPendingFileList;

    EPGE_ENTRY_DBG((" HashFileAcquired "));
    APIGetHashfileStatus(&hashfile_status);
    EPGE_DBG(("HashFileAcquired -> called APIGetHashfileStatus hashfile_status = %d",
                hashfile_status));

    if(hashfile_status == HASHFILE_VALID)
    {
        fl = fFileListHead;
        while(pfileReq)
        {
            fl = fFileListHead;
            while(fl)
            {
                if(fl->core_file == pfileReq->coreFile)
                {
                    BOOLEAN isSameContext = FALSE;
                    isSameContext = APIIsSameStartTriggerContext(fl->fileName);

                    EPGE_DBG(("HashFileAcquired -> called APIIsSameStartTriggerContext isSameContext = %d, fl->fileName = 0x%x",
                        isSameContext , fl->fileName));

                    if(isSameContext == TRUE) /*send a OFS request*/
                    {
                        STATUS status = ERROR;

                        if( fl->property_mask == OFS_PROPERTY_TYPE_MASK_NONE ) /*if none of object property  set use APIOfsObjectOpen else  use APIOfsObjectOpenEx*/
                        {
                            EPGE_DBG(("HashFileAcquired -> fl->property_mask  == FALSE "));

                            status = APIOfsObjectOpen (fl->fileName, (UBYTE *)"r", 0, &(fl->tag));
                        }
                        else
                        {
                            /* If the header is set, there should be a valid tag available.
                               Also, Since the header is set, there is no need to monitor
                               since this should be a HTTP request.
                            */

                            EPGE_DBG((" HashFileAcquired property_mask == TRUE "));

                            if( fl->tag == 0 )
                            {
                                EPGE_DBG((" HashFileAcquired, fl->tag == 0, ret = -1"));
                                status = ERROR;
                            }
                            else
                            {
                                status = APIOfsObjectOpenEx( fl->fileName,
                                                    (UBYTE *)"r",
                                                    0,
                                                    fl->tag,
                                                    OFSFunction_Callback
                                                   );
                                EPGE_DBG((" HashFileAcquired called APIOfsObjectOpenEx, status = %d, fl->fileName = 0x%x, fl->tag = %ld ",
                                        status, fl->fileName, fl->tag));

								fl->property_mask &= ~OFS_HTTP_HEADER_ENTRY_MASK;/*Clear HTTP Header bit in property flag*/
                            }
                        }

                        if (status == OK)
                        {
                            pfileReq->sameContext = TRUE;
							no_of_ofs_request++;
							/* Now we have put in the open request, check to see if the app has
							 requested update notification, and if so request it from the CORE */
							if ((fl->flags & FILE_FLAG_NOTIFY_UPDATED) == FILE_FLAG_NOTIFY_UPDATED)
							{
#ifdef FEATURE_INTERACTIVES_SUPPORTED_FOR_FUSION
              					APIOfsStartMonitoringObject(fl->fileName, &(fl->tag));
#else
							  APIOfsStartMonitoringObject(fl->fileName, &(fl->monitoringTag));
#endif
							}

						}
					}
					break;
				}
				fl = fl->next;
			}
			pfileReq = pfileReq->next;
		}
	}
	else if(hashfile_status == HASHFILE_INVALID || hashfile_status == HASHFILE_NOT_ACQUIRED)
	{
		APPMGRApplicationFinished(FALSE);
	}
	else
	{
		PENDING_FILE_REQ *tmp;
		tmp = pfileReq;
		while(pfileReq)
		{
			if(pfileReq->sameContext == TRUE)
			{
				if(pfileReq == fPendingFileList)
				{
					fPendingFileList = pfileReq->next;
					pfileReq->next = NULL;
					APIFree(pfileReq);
				}
				else
				{
					tmp->next = pfileReq->next;
					pfileReq->next = NULL;
					APIFree(pfileReq);
				}
			}
			tmp      = pfileReq;
			pfileReq = pfileReq->next;
		}

	}

    EPGE_EXIT_DBG((" HashFileAcquired "));

}


/*****************************************************************************
*
* Function Name : Process_event_OFS_objectNotAcquired
* Description   : Core file not acquire
*
*
* Parameters    : FILE_LIST_ENTRY *fl
* Changes       :
* Returns       : void
*
*****************************************************************************/

static void Process_event_OFS_objectNotAcquired(FILE_LIST_ENTRY *fl)
{
	PENDING_FILE_REQ *tmp;
	PENDING_FILE_REQ *pfileReq = fPendingFileList;

    EPGE_ENTRY_DBG((" Process_event_OFS_objectNotAcquired "));

	tmp = pfileReq;
	while(pfileReq)
	{
		if(pfileReq->coreFile == fl->core_file)
		{
			if(pfileReq == fPendingFileList)
			{
				fPendingFileList = pfileReq->next;
				APIFree(pfileReq);
			}
			else
			{
				tmp->next      = pfileReq->next;
				APIFree(pfileReq);
			}
			break;
		}
		tmp      = pfileReq;
		pfileReq = pfileReq->next;
	}
	if(no_of_ofs_request > 0)
	{
		no_of_ofs_request--;

        EPGE_DBG(("Process_event_OFS_objectNotAcquired -> no_of_ofs_request = %d ", no_of_ofs_request));

        if(no_of_ofs_request == 0)
        {
            EPGE_DBG(("Process_event_OFS_objectNotAcquired -> calling sendRequestForNewContextFile"));

            sendRequestForNewContextFile();
        }
    }

    EPGE_EXIT_DBG((" Process_event_OFS_objectNotAcquired "));
}

/*****************************************************************************
*
* Function Name : Process_event_OFS_objectAcquiredHashFileRequired
* Description   : Core file acquire, do the validation
*
*
* Parameters    : FILE_LIST_ENTRY *fl
* Changes       :
* Returns       : void
*
*****************************************************************************/


static void Process_event_OFS_objectAcquiredHashFileRequired(FILE_LIST_ENTRY *fl, PL_OFS_OBJECT_ACQUIRED *oa_payload )
{

	PENDING_FILE_REQ *tmp;
    STATUS status = OK;
    BOOLEAN hashfile_required = TRUE;
    PENDING_FILE_REQ *pfileReq = fPendingFileList;

    EPGE_ENTRY_DBG((" Process_event_OFS_objectAcquiredHashFileRequired "));

    fl->data = oa_payload->obj_ptr;
	fl->size = oa_payload->object_size;
	fl->errorCode = ERR_CODE_NO_ERROR;
    fl->fp = 0; /* New file, so reset the fp */


    status = APPMGRGetHashfileConfiguration(&hashfile_required);

    EPGE_DBG(("Process_event_OFS_objectAcquiredHashFileRequired -> called APPMGRGetHashfileConfiguration status = %d, hashfile_required = %d, fl->verify = %d ",
                status, hashfile_required, fl->verify));

    if(hashfile_required == FALSE || fl->verify == FALSE)
    {
		if (fl->flags & FILE_FLAG_NOTIFY_ACQUIRED)
		{
            EPGE_DBG((" Process_event_OFS_objectAcquiredHashFileRequired -> calling callFileListener(FILE_FLAG_NOTIFY_ACQUIRED)"));
			callFileListener(fl, FILE_FLAG_NOTIFY_ACQUIRED);
		}
	}

   else
   {
        status = APIValidateFile(fl->fileName,fl->data,fl->size );
        EPGE_DBG(("Process_event_OFS_objectAcquiredHashFileRequired -> called APIValidateFile status = %d, fl->fileName = 0x%x, fl->data = 0x%x ,fl->size = %ld ",
                    status, fl->fileName, fl->data, fl->size));

   	 	tmp = pfileReq;
		while(pfileReq)
		{
			if(pfileReq->coreFile == fl->core_file)
			{
          		if(pfileReq == fPendingFileList)
          		{
				  fPendingFileList = pfileReq->next;
				  pfileReq->next   = NULL;
				  APIFree(pfileReq);
		  		}
		  		else
		  		{
				  tmp->next      = pfileReq->next;
				  pfileReq->next = NULL;
				  APIFree(pfileReq);
		  		}
		  		break;
			}
			tmp      = pfileReq;
			pfileReq = pfileReq->next;
		}

		if(no_of_ofs_request>0)
		{
            no_of_ofs_request--;
            EPGE_DBG(("Process_event_OFS_objectAcquiredHashFileRequired -> no_of_ofs_request = %d ", no_of_ofs_request));
            if(no_of_ofs_request == 0)
            {
                EPGE_DBG(("Process_event_OFS_objectAcquiredHashFileRequired -> calling sendRequestForNewContextFile"));
                sendRequestForNewContextFile();
            }
		}

		if(status == OK)
			{
				if (fl->flags & FILE_FLAG_NOTIFY_ACQUIRED)
				{
                    EPGE_DBG((" Process_event_OFS_objectAcquiredHashFileRequired -> calling callFileListener(FILE_FLAG_NOTIFY_ACQUIRED)"));
                    callFileListener(fl, FILE_FLAG_NOTIFY_ACQUIRED);
                }
            }
        else
        {
            fl->errorCode = ERR_FILE_DATA_INVALID;
            if (fl->flags & FILE_FLAG_NOTIFY_ACQUIRED)
            {
                EPGE_DBG((" Process_event_OFS_objectAcquiredHashFileRequired -> calling callFileListener(FILE_FLAG_NOTIFY_NOT_ACQUIRED)"));
                callFileListener(fl, FILE_FLAG_NOTIFY_NOT_ACQUIRED);
            }
        }
    }

    EPGE_EXIT_DBG((" Process_event_OFS_objectAcquiredHashFileRequired "));

}

#endif /*FEATURE_APPLICATION_SIGNING*/

void com_nds_core_core_file_clear_pending_list(void)
{
#ifdef FEATURE_APPLICATION_SIGNING
	PENDING_FILE_REQ *tmp = fPendingFileList;

    EPGE_ENTRY_DBG((" core_file_clear_pending_list "));

    while(fPendingFileList != NULL)
    {
        tmp = fPendingFileList;
        fPendingFileList = fPendingFileList->next;
        APIFree(tmp);
    }
    tmp = NULL;
    fPendingFileList = NULL;
    no_of_ofs_request = 0;

    EPGE_EXIT_DBG((" core_file_clear_pending_list "));

#endif /*FEATURE_APPLICATION_SIGNING*/
}

/****************************************************************************
 *  Function Name	: OFSFN_Callback
 *  Description		: Posts a event to Application task
 *  Arguments		: event -Event to be posted
 *                 		: payload -Payload associated to the event
 *                  		: payload_size -Sizeof the payload
 *  Returns       	: void
 ******************************************************************************/
void OFSFunction_Callback(ULONG event, void *payload, UBYTE payload_size)
{
	/* Post an event to TaskApp */
	APISendSelfEvent(event, payload, payload_size);
}

void com_nds_core_corefile_shutdown(NatEnv *gp)
{
 	FILE_LIST_ENTRY *fl = fFileListHead;

    EPGE_ENTRY_DBG((" corefile_shutdown "));

    while (fl != NULL)
    {
            fFileListHead = fFileListHead->next;
            if ((fl->handler != 0) && (gp != 0))
            {
			NAT_CLEAR_PERSIST_OBJECT(gp, fl->handler);
                EPGE_DBG(("corefile_shutdown -> clear_persistent_flag() tag = %ld", fl->tag));
            }
            if (fl->tag != 0)
            {
                EPGE_DBG(("corefile_shutdown -> calling APIOfsObjectClose tag = %ld", fl->tag));

                /* The close code may be called from the finalizer before the file
                   has been acquired. In this case the tag is not yet valid. */
                APIOfsObjectClose(fl->tag);
                fl->tag = 0;
            }
            if (fl->monitoringTag != 0)
            {
                EPGE_DBG(("corefile_shutdown -> calling APIOfsStopMonitoringObject monitoringTag = 0x%x", fl->monitoringTag));

                /* Stop monitoring the file if it was previously being monitored */
                APIOfsStopMonitoringObject(fl->monitoringTag);
                fl->monitoringTag = 0;
            }
            if(fl->fileName != NULL)
            {
              PDfree(fl->fileName);
              fl->fileName = NULL;
            }
			fl->property_mask = OFS_PROPERTY_TYPE_MASK_NONE;
            PDfree(fl);
            fl = fFileListHead;
    }

    EPGE_EXIT_DBG((" corefile_shutdown "));

}

static BOOLEAN IsOFSOpenAsync(UBYTE *fileName)
{
    BOOLEAN is_async = TRUE;

    if ((strncmp((const char*)fileName, (const char*)LEGACY_FFS_SCHEMA, strlen((const char*)LEGACY_FFS_SCHEMA)) == 0) ||
        (strncmp((const char*)fileName, (const char*)BFS_SCHEMA, strlen((const char*)BFS_SCHEMA)) == 0) ||
        (strncmp((const char*)fileName, (const char*)FFS_SCHEMA, strlen((const char*)FFS_SCHEMA)) == 0) ||
        (strncmp((const char*)fileName, (const char*)HDD_SCHEMA, strlen((const char*)HDD_SCHEMA)) == 0) ||
		(strncmp((const char*)fileName, (const char*)LINUXFS_SCHEMA, strlen((const char*)LINUXFS_SCHEMA)) == 0))
    {
        is_async = FALSE;
    }
    return is_async;
}

