/* *****************************************************************************
*  Copyright (c) 2013  : NDS Ltd.                                                                                          *
*                                                                                                                                        *
*  P R O P R I E T A R Y        C O N F I D E N T I A L                                                               *
*                                                                                                                                        *
*  The copyright of this document is vested in NDS Ltd. without                                                *
*  whose prior written permission its contents must not be published,adapted                            *
*  or reproduced in any form or disclosed or issued to any third party.                                      *
********************************************************************************
*  Project Name        :  EPGEngine                                                                                         *
*  Task/Module Name    :  Section Filter Native implementation                                                *
*  File Name           :  natsectionfilter.c                                                                                   *
*  Author              :  Kunal Kishor                                                                                          *
********************************************************************************/

/* System common headers */
#include <string.h>
#include "type.h"

/* System common headers */
#include "device.h"
#include "xtv1_037.h"

/* Middleware specific headers */
#include "apitype.h"
#include "apisvm.h"
#include "apievent.h"
#include "apierror.h"
#include "apisvm.h"

#include "apisienq.h"
#include "apigui.h"
#include "api_cmm.h"
#include "apicagen.h"
#include "apicaprv.h"
#include "apiinit.h"
#include "apiofs.h"
#include "api_ffs.h"
#include "apiprov.h"
#include "locator.h"
#include "apisectn.h"

/* Nvram Includes */
#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h"

/*Interactive Header Includes*/
#include "appbase.h"
#include "memcfg.h"
#include "dvbsim.h"
#include "dvbeim.h"
#include "stream.h"
#include "streamstate.h"
#include "context.h"
#include "appenglog.h"
#include "sectionfilter.h"

/* VMEngine specific headers */
#ifndef FEATURE_STANDARD_JNI
#include "vm_defs.h"
#endif
#include "nds_comm.h"
#include "jni.h"
#include "com_nds.h"
#include "natutil.h"
#include "natdata.h"
#include "natsectionfilter.h"
#include "nat.h"

#if (defined _DEBUG || defined WIN32)
    #define EPGE_DBG(params) EPGE_NAT_SECTION_FILTER_DBG(params)
#else
    #define EPGE_DBG(params)
#endif

 /*************Local structure***********************/

/**< Structure to hold requests for Application sections. */
typedef struct _SECTION_FILTER_REQUEST
{
    jint sectionHandle;
    jobject sectionFilterObj;
    jobject sectionFilterHandler;
    NAT_METHOD notifyStatusMethod;
    NatEnv *natEnv;
    struct _SECTION_FILTER_REQUEST *next;
} SECTION_FILTER_REQUEST;

/*************************** Static Variables. ********************************/
/* This list will manage list of section filter handler sessions. */
static SECTION_FILTER_REQUEST *f_sf_handlers_head = NULL;

/****************************** Static Functions ******************************/

static void RemoveSectionFilterRequestList(void);

static void RemoveSectionFilterRequest(_in_ FILTER_HANDLE sf_handle);

static SF_STATUS RegisterSectionFilterCallback(_in_ NatEnv *env, _in_ jobject jSectionFilterObj);

static SECTION_FILTER_REQUEST* GetSectionFilterRequest(_in_ FILTER_HANDLE sf_handle);

static STATUS NotifyJavaSectionFilterStatus(FILTER_HANDLE sf_handle, FILTER_STATUS status,
    USHORT slot_number , USHORT size);

static SF_STATUS SerializeSection(NatEnv* env, jobject jSectionData, UBYTE *section_data, ULONG data_size);

static SF_STATUS DeSerializeSectionFilterParams(_in_ NatEnv *env, _in_ jobject jSectionFilterObj,
    _out_ SECTION_FILTER_PARAMS *filter);

static void GetFilterParamsFromSectionFilterParams(_in_  SECTION_FILTER_PARAMS *section_filter_params,
    _out_ FILTER_PARAMS *filter_params);

static SF_STATUS PopulateSectionArrayList(_in_ NatEnv *env, _out_ jobjectArray jSectionArrayList, 
   _in_  UBYTE *section_data,_in_ ULONG buffer_size);

/*******************************************************************************/

NATEXPORT jint NATCALL NATSECTIONFILTER_natStart(_in_ NatEnv *env,
    _in_ jobject jSectionFilterObj)
{
    SF_STATUS status = SF_STATUS_ERROR;
    FILTER_HANDLE sf_handle = (FILTER_HANDLE)ILLEGAL_FILTER_HANDLE;
    SECTION_FILTER_PARAMS section_filter_params = {{0}};
    FILTER_PARAMS filter_params = {{0}};
    JNI_SECTION_FILTER_REF jni_section_filter = NULLVAL;

    if ((env != NULL) && (jSectionFilterObj != 0))
    {
        jni_section_filter = (JNI_SECTION_FILTER_REF)NAT_GET_OBJREF(env, jSectionFilterObj);

        if (jni_section_filter != NULLVAL)
        {
            status = DeSerializeSectionFilterParams(env, NAT_GET_OBJECT(env, jni_section_filter, 
                                    filterParams, "Lcom/nds/core/mpeg/sections/SectionFilterImpl;"),
                                    &section_filter_params);
        }

        if (status == SF_STATUS_OK)
        {
            GetFilterParamsFromSectionFilterParams(&section_filter_params, &filter_params);
            status = ENGAPISectionFilterStart(&sf_handle, section_filter_params.filter_type,&filter_params);
            EPGE_DBG(("NATSECTIONFILTER_natStart: ENGAPISectionFilterStart() returns status [%d] sf_handle: [%d]",
                status, sf_handle));

            if (status == SF_STATUS_OK)
            {
                 /* Update the section filter handle in JAVA object. */
                NAT_SET_INT(env, jni_section_filter, handle, (ULONG)sf_handle);

                /* Update the object and the handle in the list and set the persistent flag. */
                status = RegisterSectionFilterCallback(env, jSectionFilterObj);
                if (status  != SF_STATUS_OK)
                {
                    EPGE_ERROR_DBG(("NATSECTIONFILTER_natStart: SetSectionNotificationCallback FAILED."));

                    /* Destroy section filter  handle if unable to add it in the list. */
                    ENGAPISectionFilterStop(sf_handle);

                    /* update section Handle as Invalid Filter Handle */
                    sf_handle = (FILTER_HANDLE)ILLEGAL_FILTER_HANDLE;

                    /* Refresh object referance */
                    jni_section_filter =
                        (JNI_SECTION_FILTER_REF)NAT_GET_OBJREF(env, jSectionFilterObj);
                    if (jni_section_filter != NULLVAL)
                    {
                        NAT_SET_INT(env, jni_section_filter, handle, (ULONG)sf_handle);
                    }
                }
            }
        }
        else
        {
            EPGE_ERROR_DBG(("NATSECTIONFILTER_natStart: error while deserializing."));
        }
    }
    EPGE_DBG(("NATSECTIONFILTER_natStart: returns status [%d] ", status));
    return (jint)status;
}

NATEXPORT jint NATCALL NATSECTIONFILTER_natStop(_in_ NatEnv *env,
    _in_ jobject jSectionFilterObj)
{
    SF_STATUS status = SF_STATUS_ERROR;
    JNI_SECTION_FILTER_REF jni_section_filter = NULLVAL;

    if ((env != NULL) && (jSectionFilterObj != 0))
    {
        jni_section_filter = (JNI_SECTION_FILTER_REF)NAT_GET_OBJREF(env, jSectionFilterObj);

        if (jni_section_filter != NULLVAL)
        {
            status = ENGAPISectionFilterStop((FILTER_HANDLE)NAT_GET_INT(env, jni_section_filter, handle));
            if (status == SF_STATUS_OK)
            {
                RemoveSectionFilterRequest((FILTER_HANDLE)NAT_GET_INT(env, jni_section_filter, handle));
            }
        }
    }
    else
    {
        EPGE_ERROR_DBG(("NATSECTIONFILTER_natStop: error while deserializing."));
    }

    EPGE_DBG(("NATSECTIONFILTER_natStop: status [%d]", status));
    return (jint)status;
}


NATEXPORT jint NATCALL  NATSECTIONFILTER_natFreeSection(_in_ NatEnv *env,
    _in_ jobject jSectionFilterObj, _in_ jint  slotNumber)
{

    SF_STATUS status = SF_STATUS_ERROR;
    JNI_SECTION_FILTER_REF jni_section_filter = NULLVAL;

    if ((env != NULL) && (jSectionFilterObj != 0))
    {
        jni_section_filter = (JNI_SECTION_FILTER_REF)NAT_GET_OBJREF(env, jSectionFilterObj);
        if (jni_section_filter != NULLVAL)
        {
            status = ENGAPISectionFilterFreeSection((FILTER_HANDLE)NAT_GET_INT(env, jni_section_filter, handle), (USHORT)slotNumber);
        }
    }
    else
    {
        EPGE_ERROR_DBG(("NATSECTIONFILTER_natStop: error while deserializing."));
    }

    EPGE_DBG(("NATSECTIONFILTER_natFreeSection: status [%d]", status));
    return (jint)status;
}


NATEXPORT jint NATCALL NATSECTIONFILTER_natPopulateSection(_in_ NatEnv *env, 
    _in_ jobject jSectionObj , _in_ jint handle, _in_ jint slotNumber)
{
    SF_STATUS status = SF_STATUS_ERROR;
    JNI_SECTION_REF jni_section = NULL;
    USHORT section_buffer_size =0;
    UBYTE *section_buffer = NULL;
    
    if ((env != NULL) && (jSectionObj != 0))
    {
        jni_section = (JNI_SECTION_REF)NAT_GET_OBJREF(env, jSectionObj);
        if (jni_section != NULLVAL)
       {
            status = ENGAPISectionFilterGetLength((FILTER_HANDLE)handle,  (USHORT) slotNumber,
                 &section_buffer_size);
            EPGE_DBG(("NATSECTIONFILTER_natPopulateSection: ENGAPISectionFilterGetSize()"
                " status [%d] section_buffer_size [%d]", status, section_buffer_size));

            if ((status == SF_STATUS_OK) && (section_buffer_size > 0))
            {
                section_buffer = (UBYTE *)PDalloc(section_buffer_size);
                if (section_buffer != NULL)
                {
                    status = ENGAPISectionFilterGetData((FILTER_HANDLE) handle,  (USHORT) slotNumber,
                        section_buffer, &section_buffer_size);
                   EPGE_DBG(("NATSECTIONFILTER_natPopulateSection: ENGAPISectionFilterGetData()"
                        " status [%d] ", status));

                    if (status == SF_STATUS_OK)
                    {
                        status = SerializeSection(env, jSectionObj, section_buffer, section_buffer_size);
                    }
                    PDfree(section_buffer);
                    section_buffer =NULL;
                }
                else
                {
                    EPGE_ERROR_DBG(("NATSECTIONFILTER_natPopulateSection:  Failed Memory allocation."));
                }
            }
        }
    }

    EPGE_DBG(("NATSECTIONFILTER_natPopulateSection: status [%d]", status));
    return (jint)status;
}

NATEXPORT void NATCALL NATSECTIONFILTER_natDisposeAllSectionFilter(_in_ NatEnv  *env, jclass thisClass)
{
    RemoveSectionFilterRequestList();
    ENGAPISectionFilterDisposeAll();
    ENGAPISectionFilterRegisterHandler(NULL);
    EPGE_DBG(("NATSECTIONFILTER_natDisposeAllSectionFilter:"));
}


NATEXPORT jint NATCALL NATSECTIONFILTER_natPopulateSectionData(_in_ NatEnv *env,jclass thisClass ,
    jint tableType, jobjectArray sectionArrayList)
{
    SF_STATUS status = SF_STATUS_ERROR;
    XSTATUS xstatus = XSTATUS_ERROR;
    XCONNECTION xconn = XCONNECTION_INVALID;
    TID_EXTENSIONS tid_extn ={0};
    ULONG buffer_size =0;
    UBYTE *buffer = NULL;

    if (sectionArrayList != 0)
    {
        xstatus = ENGAPIStreamStateGetCurrentDecoderInfo(&xconn,NULL);
        if (xstatus == XSTATUS_OK)
        {
            status = ENGAPISectionFilterGetTableSize((TABLE_TYPE) tableType, 
                    tid_extn, xconn, &buffer_size);
            if ((status == SF_STATUS_OK) && (buffer_size > 0))
            {
                buffer = (UBYTE *) PDalloc (buffer_size);
                if (buffer != NULL)
                 {
                    status = ENGAPISectionFilterGetTableData((TABLE_TYPE) tableType, 
                            tid_extn, buffer, xconn, &buffer_size);
                    if ((status == SF_STATUS_OK) && (buffer_size > 0))
                    {
                        status = PopulateSectionArrayList(env, sectionArrayList, buffer,buffer_size);
                    }
                    PDfree(buffer);
                    buffer = NULL;
                    
                }
                else
                {
                    EPGE_ERROR_DBG(("NATSECTIONFILTER_natPopulateSectionData:  Failed Memory allocation."));
                }
            }
        }
   }

    EPGE_DBG(("NATSECTIONFILTER_natPopulateSectionData: status [%d]", status));
    return (jint)status;
}

NATEXPORT jint NATCALL NATSECTIONFILTER_natGetNumberOfSection(_in_ NatEnv *env,
    jclass thisClass , jint tableType)
{
    SF_STATUS status = SF_STATUS_ERROR;
    XSTATUS xstatus = XSTATUS_ERROR;
    jint ret = JNI_ERROR;
    TID_EXTENSIONS tid_extn = {0};
    XCONNECTION xconn = XCONNECTION_INVALID;
    ULONG  table_size = 0;

    xstatus = ENGAPIStreamStateGetCurrentDecoderInfo(&xconn,NULL);
    if (xstatus == XSTATUS_OK)
    {
       status = ENGAPISectionFilterGetTableSize((TABLE_TYPE) tableType, 
               tid_extn, xconn, &table_size);
    }

    if ((status == SF_STATUS_OK) && (table_size > 0))
    {
        ret = GET_NO_OF_SECTIONS(table_size);
    }

    EPGE_DBG(("NATSECTIONFILTER_natGetNumberOfSection: status [%d]", ret));
    return ret;
}

/***************************** Internal Functions **********************************/
static STATUS NotifyJavaSectionFilterStatus(FILTER_HANDLE sf_handle, FILTER_STATUS status,
    USHORT slot_number, USHORT size)
{
    STATUS ret_status = ERROR;
    SECTION_FILTER_REQUEST *notification_handler = NULL;

    EPGE_DBG(("NotifyJavaSectionFilterStatus: session_handle: [%x] status[%d]",
        sf_handle, status));

    notification_handler = GetSectionFilterRequest(sf_handle);
    if (notification_handler != NULL)
    {
        CALL_VOID_METHOD_NPARAMS(notification_handler->natEnv,
                                 notification_handler->notifyStatusMethod,
                                 notification_handler->sectionFilterHandler,
                                 0x00, 2, (jint)status, (jint)slot_number);
        ret_status = OK;
    }
    else
    {
        EPGE_DBG(("NotifyJavaSectionFilterStatus: no handler entry found in the list."
            " Hence not notifying application."));
    }

    EPGE_DBG(("NotifyJavaSectionFilterStatus: status %d", ret_status));
    return ret_status;
}


static SECTION_FILTER_REQUEST* GetSectionFilterRequest(_in_ FILTER_HANDLE sf_handle)
{
    SECTION_FILTER_REQUEST *notification_handler = f_sf_handlers_head;

    if (notification_handler == NULL)
    {
        EPGE_DBG(("GetSectionFilterRequest: f_sf_handlers_head is NULL"));
        return NULL;
    }

    while (notification_handler != NULL)
    {
        if (notification_handler->sectionHandle == (jint)sf_handle)
        {
            break;
        }
        notification_handler = notification_handler->next;
    }

    EPGE_DBG(("GetSectionFilterRequest: notification_handler [%x]", notification_handler));
    return notification_handler;
}

static void RemoveSectionFilterRequest(_in_ FILTER_HANDLE sf_handle)
{
    SECTION_FILTER_REQUEST *request_header = f_sf_handlers_head;
    SECTION_FILTER_REQUEST *prev_request_header = f_sf_handlers_head;
    SECTION_FILTER_REQUEST *head = f_sf_handlers_head;

    if (head == NULL)
    {
        EPGE_DBG(("GetSectionFilterRequest: f_sf_handlers_head is NULL"));
        return;
    }

    EPGE_DBG(("RemoveSectionFilterRequest: sf_handle: [%x] ", sf_handle));

    /* Remove this listener from the linked list */
    while (request_header != NULL)
    {
        if (request_header->sectionHandle == (jint)sf_handle)
        {
            if (request_header == head)
            {
                /* reset the head of the linked-list */
                head = request_header->next;
            }
            else
            {
                /* re-link the list around the node being removed */
                if (prev_request_header != NULL)
                {
                    prev_request_header->next = request_header->next;
                }
            }

            NAT_CLEAR_PERSIST_OBJECT(request_header->natEnv,
                request_header->sectionFilterHandler);

            PDfree(request_header);
            request_header = NULL;
            break;  /* from while */
        }
        prev_request_header = request_header;
        request_header = request_header->next;
    }

    if (f_sf_handlers_head == NULL)
    {
        EPGE_DBG(("RemoveSectionFilterRequest: Deregister the section  listener with AppEngine"
            " as handlers_head is NULL."));
        /* Deregister the handler from appengine */
        ENGAPISectionFilterRegisterHandler(NULL);
    }

    return;
}

static void RemoveSectionFilterRequestList(void)
{
    SECTION_FILTER_REQUEST *request_header = NULL;

    /* Remove  listener linked list */
    request_header = f_sf_handlers_head;
    while (request_header != NULL)
    {
        /* reset the head of the linked-list */
        f_sf_handlers_head = request_header->next;
        NAT_CLEAR_PERSIST_OBJECT(request_header->natEnv,
                                 request_header->sectionFilterHandler);

        PDfree(request_header);
        request_header = f_sf_handlers_head;
    }
    return;
}

static SF_STATUS RegisterSectionFilterCallback(_in_ NatEnv *env, _in_ jobject jSectionFilterObj)
{
    STATUS status = SF_STATUS_ERROR;
    JNI_SECTION_FILTER_REF jni_section_filter = NULLVAL;
    SECTION_FILTER_REQUEST *section_filter_request = NULL;
    jobject JSectionFilterHandlerObj = 0;
    NAT_CLASSREF clsp = NULLVAL;
    i16 firstMethodIndx = 0;

    if ((env != NULL) && (jSectionFilterObj != 0))
    {
        jni_section_filter = (JNI_SECTION_FILTER_REF)NAT_GET_OBJREF(env, jSectionFilterObj);

        if (jni_section_filter != NULLVAL)
        {
            section_filter_request = GetSectionFilterRequest((FILTER_HANDLE)NAT_GET_INT(env,
                jni_section_filter, handle));
            if (section_filter_request == NULL)
            {
                /* Entry not found, hence add a new entry in the list. */
                section_filter_request = (SECTION_FILTER_REQUEST *)PDalloc (sizeof(SECTION_FILTER_REQUEST));
                if (section_filter_request != NULL)
                {
                    section_filter_request->sectionHandle =
                        (ULONG)NAT_GET_INT(env, jni_section_filter, handle);

                    JSectionFilterHandlerObj =
                        NAT_GET_OBJECT(env, jni_section_filter, sectionFilterHandler,
                                       "Lcom/nds/core/mpeg/sections/SectionFilterImpl$SectionFilterHandler;");

                    section_filter_request->sectionFilterObj = jSectionFilterObj;
                    section_filter_request->sectionFilterHandler = JSectionFilterHandlerObj;
                    section_filter_request->natEnv = env;
                   clsp = NAT_GET_OBJCLASSREF(env, JSectionFilterHandlerObj);
                    if (clsp != NULLVAL)
                    {
#ifndef FEATURE_STANDARD_JNI
                        firstMethodIndx = clsp->first_method_index;
#endif
                        section_filter_request->notifyStatusMethod =
                        NAT_GET_METHOD(env, clsp, firstMethodIndx, "notifyStatus", "(II)V");

                        NAT_SET_PERSIST_OBJECT(env, JSectionFilterHandlerObj);
                        if (f_sf_handlers_head == NULL)
                        {
                            EPGE_DBG(("RegisterSectionFilterCallback: 1st Entry in the List. Registering "
                                "Listener with AppEngine."));
                            section_filter_request->next = NULL;
                            /* Register the listener only once with appengine */
                            ENGAPISectionFilterRegisterHandler(NotifyJavaSectionFilterStatus);
                        }
                        else
                        {
                            section_filter_request->next = f_sf_handlers_head;
                        }
                        f_sf_handlers_head = section_filter_request;
                        status = SF_STATUS_OK;
                    }
                    else
                    {
                        EPGE_ERROR_DBG(("RegisterSectionFilterCallback: NULL SectionFilterHandler"));
                        PDfree(section_filter_request);
                        section_filter_request = NULL;
                    }
                }
                else
                {
                    EPGE_ERROR_DBG(("RegisterSectionFilterCallback: Failed Memory allocation"));
                }
            }
            else
            {
                status = SF_STATUS_OK;
                EPGE_DBG(("RegisterSectionFilterCallback: Entry already present"));
            }
        }
    }
    EPGE_DBG(("RegisterSectionFilterCallback: status [%d] ", status));
    return status;
}


static SF_STATUS DeSerializeSectionFilterParams(_in_ NatEnv *env, _in_ jobject jSectionFilterObj,
    _out_ SECTION_FILTER_PARAMS *filter)
{
    STATUS status = SF_STATUS_ERROR;
    JNI_SECTION_FILTER_PARAMS_REF jni_section_filter_params = NULL;

    if ((env != NULL) && (jSectionFilterObj != 0) && (filter != NULL))
    {
        jni_section_filter_params = (JNI_SECTION_FILTER_PARAMS_REF)NAT_GET_OBJREF(env, jSectionFilterObj);

        if (jni_section_filter_params != NULLVAL)
        {
            filter->pid= NAT_GET_INT(env, jni_section_filter_params, pid);
            filter->time_out = NAT_GET_INT(env, jni_section_filter_params, timeOut);
            filter->filter_type = NAT_GET_INT(env, jni_section_filter_params, filterType);
            filter->num_of_section = NAT_GET_INT(env, jni_section_filter_params, numOfSection);

            JavaByteArrayToCUBYTEArray(env, NAT_GET_OBJECT(env, jni_section_filter_params, posFilterDef, "[B"),
                filter->pos_filter_def, EPGE_MAX_SECTION_FILTER_LEN);

            JavaByteArrayToCUBYTEArray(env, NAT_GET_OBJECT(env, jni_section_filter_params, posFilterMask, "[B"),
                filter->pos_filter_mask, EPGE_MAX_SECTION_FILTER_LEN);

            JavaByteArrayToCUBYTEArray(env, NAT_GET_OBJECT(env, jni_section_filter_params, negFilterDef, "[B"),
                filter->neg_filter_def, EPGE_MAX_SECTION_FILTER_LEN);
            status = SF_STATUS_OK;
        } 
      }

    EPGE_DBG(("DeSerializeSectionFilterParams: status [%d] ", status));
    return status;
}


static void GetFilterParamsFromSectionFilterParams(_in_ SECTION_FILTER_PARAMS *section_filter_params,
    _out_ FILTER_PARAMS *filter_params)
{
    memcpy((void *)filter_params->value, (void *)section_filter_params->pos_filter_def, EPGE_MAX_SECTION_FILTER_LEN);
    memcpy((void *)filter_params->mask, (void *)section_filter_params->pos_filter_mask, EPGE_MAX_SECTION_FILTER_LEN);
    memcpy((void *)filter_params->mode, (void *)section_filter_params->neg_filter_def, EPGE_MAX_SECTION_FILTER_LEN);
    filter_params->num_of_sections = section_filter_params->num_of_section;
    filter_params->pid = section_filter_params->pid;
    filter_params->timeout =section_filter_params->time_out;
}

static SF_STATUS SerializeSection(NatEnv* env, jobject jSectionData , UBYTE *section_data, ULONG data_size)
{
    SF_STATUS status = SF_STATUS_ERROR;
    JNI_SECTION_REF jni_section = NULL;
    jbyteArray jTempSectionData = 0;

    if (0 != jSectionData) 
    {
        jni_section = (JNI_SECTION_REF)NAT_GET_OBJREF(env, jSectionData);
        if (jni_section != NULLVAL)
        {
            jTempSectionData = JavaByteArrayFromCDataArray(env, section_data, data_size);
            jni_section = (JNI_SECTION_REF)NAT_GET_OBJREF(env, jSectionData);
            if (jni_section != NULLVAL)
            {
                NAT_SET_OBJECT(env, jni_section, jSectionData, "[B", jTempSectionData);
                 status = SF_STATUS_OK;
            }
        }
    }
    EPGE_DBG(("SerializeSection: status [%d] ", status));
    return status;
}

static SF_STATUS PopulateSectionArrayList(_in_ NatEnv *env, _out_ jobjectArray jSectionArrayList, 
   _in_  UBYTE *section_data,_in_ ULONG  buffer_size)
{
    SF_STATUS  status = SF_STATUS_ERROR;
    USHORT sectn_idx = 0;
    USHORT sectn_num = 0;
    USHORT section_num_to_copy = 0;
    USHORT section_data_to_copy = 0;
    USHORT section_data_offset = 0;
    jobject jSectnListElement = 0;

    sectn_num = GET_NO_OF_SECTIONS(buffer_size);
    section_num_to_copy = (sectn_num > NAT_GET_ARRAY_LEN(env, jSectionArrayList)) ? 
        NAT_GET_ARRAY_LEN(env, jSectionArrayList) : sectn_num;

    EPGE_DBG(("PopulateSectionArrayList: sectn_num [%d] section_num_to_copy [%d]",
        sectn_num, section_num_to_copy));

    for (sectn_idx = 0; sectn_idx < section_num_to_copy; sectn_idx++)
   {
        section_data_to_copy = (sectn_idx == section_num_to_copy -1) ? (buffer_size -\
            (EPGE_MAX_SECTION_SIZE *sectn_idx)) : EPGE_MAX_SECTION_SIZE;
        jSectnListElement = NAT_GET_OBJECTARRAY_ELEMENT(env, jSectionArrayList, sectn_idx);
        if (jSectnListElement != 0)
        {
              status = SerializeSection(env, jSectnListElement, &section_data[section_data_offset], section_data_to_copy);
              if (status == SF_STATUS_ERROR)
              {
                   break;
              }
        }
        section_data_offset += EPGE_MAX_SECTION_SIZE;
   }
    EPGE_DBG(("PopulateSectionArrayList: status [%d] ", status));
    return status;
}

