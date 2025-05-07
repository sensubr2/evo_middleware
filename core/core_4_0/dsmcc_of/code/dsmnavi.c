/*****************************************************************************
*  Copyright (c) 1995-1999  : NDS Ltd
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :    Core 3
*  Task/Module Name    :    DSMCC
*  File Name           :    dsmnavi.c
*  Author              :    Nick Howroyd
*  Originated          :
*
*  Description         :    DSM Navigator
*                      :
*
******************************************************************************
*
*  Modification History
*  --------------------
*  Issue    Author   Date     Time     Comment
*
*  $Revision:   1.15  $$Author:   MCKEER  $$Date:   Jul 08 2003 10:29:30  $
*
******************************************************************************/

/* ANSI includes */
#include <string.h>
#include <stdlib.h>

/* General includes */
#include "type.h"
#include "ucos.h"
#include "xtvtypes.h"

#include "device.h"

/* API includes */
#include "apitype.h"
#include "apiofs.h"
#include "api_cmm.h"
#include "apisienq.h"
#include "apixdbg.h"
#include "apisvm.h"

/* Intermodule includes */
#include "ip_util.h"
#include "ofsevent.h"
#include "ofs.h"

/* Intramodule includes */
#include "dsmtask.h"
#include "dsm_pu_of.h"
#include "dsm_nq_of.h"
#include "dsm_err.h"
#include "dsmevent.h"
#include "dsmccdbm_of.h"
#include "dsmmcm.h"
#include "dsmnavi.h"
#include "cmi_cmm.h"
#include "dsmnvint.h"
#include "dsmcmint.h"

#include "coredbg.h"

extern void update_dsmcc_component_running(COMPONENT_STATUS comp_status);

static NAV_DATA *pf_nav_data;

/*******************************************************************************
 *
 *  Function Name : NAVInit
 *  Description   : Initialise Navigator
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
void NAVInit(void)
{
    /*Get pointer to data from dsmnvint.c*/
    pf_nav_data = NAVGetPointerToInternalData();

    /*Initialse Navigator data*/
    memset((void*)pf_nav_data, 0x00, sizeof(NAV_DATA));
    pf_nav_data->dsm_state = DSM_SLEEPING;
}

/*******************************************************************************
 *
 *  Function Name : NAVReadStartUrl for the specified carousel.
 *
 *  Parameters    : carousel_id   carousel of start url to read
 *                  ptr           where to copy URL
 *                  ptr_len       sizeof buffer at ptr
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
DSM_STATUS NAVReadStartUrl(ULONG carousel_id, UBYTE *ptr, UBYTE ptr_len)
{
    DSM_STATUS status = DSM_UNSPECIFIED;
    UBYTE *url_ptr;

    /*If we are running*/
    if(pf_nav_data->dsm_state == DSM_RUNNING)
    {
        /*Select the carousel*/
        if(carousel_id == pf_nav_data->srg_object_ref.ior.object_location.carousel_id)
        {
            if(pf_nav_data->url_memory != NULL)
            {
                if(CMIMemoryLock(pf_nav_data->url_memory, (void**)&url_ptr) == OK)
                {
                    /*Copy URL and unlock the memory*/
                    memcpy(ptr, url_ptr, ptr_len);
                    CMIMemoryUnlock(pf_nav_data->url_memory);

                    status = DSM_OK;
                }
                else /*Error : Failed to lock URL*/
                {
                    DSMError(DSM_RECOVERABLE_ERROR | GEN_DYNAMIC_MEMORY_FAILURE);
                }
            }
            else /*Error : URL has NULL tag*/
            {
                DSMError(DSM_RECOVERABLE_ERROR | GEN_DYNAMIC_MEMORY_FAILURE);
            }
        }
        else /*Error : No such carousel exists */
        {
            DSMError(DSM_RECOVERABLE_ERROR | NAV_CAROUSEL_NOT_AVAILABLE);
        }
    }
    else /*Error : DSMCC Engine not running*/
    {
        DSMError(DSM_RECOVERABLE_ERROR | NAV_READ_PREMATURE);
    }

    return (status);
}


/****************************************************************************
 *
 *  Function Name : NAVEnableDsmccEngine
 *  Description   : Enables the dsmcc engine and begins startup
 *
 *  Input Params  : payload
 *  Output Params :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
void NAVEnableDsmccEngine(DSM_PL_ENABLE_DSMCC_CAROUSEL* payload)
{
    USHORT dsi_pid;
    USHORT dsi_tid_ext;
    ULONG dsi_trans_id;
    ULONG dsi_timeout;

    /*If DSMCC engine not already enabled*/
    if(pf_nav_data->dsm_state == DSM_SLEEPING)
    {
        /*If we are now on a different TS then need to clear out all MCM*/
        if(payload->service_ref.transport_stream_id != pf_nav_data->service_ref.transport_stream_id)
        {
            MCMClearAllCache((UBYTE)TRUE);
        }

        /*Store present service details globally*/
        memcpy(&pf_nav_data->service_ref, &(payload->service_ref), sizeof(SERVICE_REF));
        pf_nav_data->dsm_start_pid = payload->es_pid;
        pf_nav_data->component_tag = payload->component_tag;

        /* Set DSI pid to the carousel requested enabled and extract start up params from PMT */
        dsi_pid = payload->es_pid;
        
        if(SIENQGetStartupParamsFromPmt(pf_nav_data->service_ref.service_id,
                                        dsi_pid,
                                        &dsi_trans_id,
                                        &dsi_timeout) == OK)
        {
            /*Convert timeout to NDS ticks*/
            ConvertDvbMicroSecToNds(&dsi_timeout);

            dsi_tid_ext = GET_LSB_16(dsi_trans_id);

            DSMCC_TRACE((CORE_SEVERITY_NONE, INS_FILE_LINE,"NAVEnableDsmccEngine", "entered with es_pid: %lu, dsi_tid_ext: %lu",
                        dsi_pid, dsi_tid_ext));

#ifdef CORE_DSMCC_OPEN_FILTER
            /*Schedule acquisition of DSI. This fn handles dont care (0xFFFF) table_id*/
            if(MCMAcquireDsi(dsi_pid, dsi_tid_ext, dsi_timeout) == ACQUIRING_MSG_NOW)
            {
                pf_nav_data->dsm_state = DSM_START_UP_AWAITING_DSI;
            }
#endif /* CORE_DSMCC_OPEN_FILTER */
        }
        /*else error - DSI acquisition couldnt be scheduled - MCM handles*/
        else /*Error -Failed to get start up params from PMT */
        {
            DSMError(DSM_UNRECOVERABLE_ERROR | NAV_PID_FROM_PMT_FAILURE);
        }
    }
    else /*Error - Enable occured when engine already enabled*/
    {
        DSMError(DSM_RECOVERABLE_ERROR | NAV_ENABLED_ALREADY);
    }
}

/****************************************************************************
 *
 *  Function Name : NAVDisableDsmccEngine
 *  Description   : Disable the dsmcc engine
 *
 *  Input Params  : BOOLEAN full_disable
 *  Output Params :
 *  Changes       :
 *  Returns       : void
 *
 ******************************************************************************/
void NAVDisableDsmccEngine(BOOLEAN full_disable)
{
    /* destroy start page URL if it exists */
    if(pf_nav_data->url_memory != NULL)
    {
        CMIMemoryRelease(&pf_nav_data->url_memory);

        pf_nav_data->url_memory = NULL;
    }

    if(pf_nav_data->open_filter_state_control_msg == DSM_OPEN_FILTER_ACQUISITION_ENABLED)
    {
        MCMDiscardOpenFilterControlMessage(pf_nav_data->dsm_start_pid);
    }

    if(pf_nav_data->open_filter_state_data_msg == DSM_OPEN_FILTER_ACQUISITION_ENABLED)
    {
        MCMDiscardOpenFilterDataMessage(pf_nav_data->dsm_start_pid);
    }

    if(full_disable == TRUE)
    {
        /*Destroy all DSI, DII and modules from cache*/
        MCMClearAllCache((UBYTE)TRUE);
    }
    else
    {
        /*Destroy all DSI and DII from cache but leave modules in cache*/
       MCMClearAllCache((UBYTE)FALSE);
    }

    pf_nav_data->dsm_state = DSM_SLEEPING;

    /*reset to unused component tag*/
    pf_nav_data->component_tag = INVALID_COMPONENT_TAG;

    UpdateOpenFilterState(DOWNLOAD_CONTROL_MSG, DSM_OPEN_FILTER_ACQUISITION_DISABLED);
    UpdateOpenFilterState(DOWNLOAD_DATA_BLOCK_MSG, DSM_OPEN_FILTER_ACQUISITION_DISABLED);

    /*Delete dynamic data (we are in DSM thread)*/
    NAVDeleteAllLinkedObjRefs();

#ifndef CORE_DSMCC_OPEN_FILTER
    /*Delete dynamic buffer for SRG*/
    NAVDeleteDynamicSrgBuffer();
#endif /* !CORE_DSMCC_OPEN_FILTER */

    /*Notify OFS that dsmcc engine now disabled*/
    /*It is then the OFS's responsibility to notify the app of
    the failure to acquire any objects it has requested*/

    PostMsgToOfs(OFS_EV_DSMCC_CAROUSEL_DISABLED, NULL, 0);
}

/****************************************************************************
 *
 *  Function Name : NAVRestartDsmccEngine
 *  Description   : Restart the dsmcc engine
 *
 *  Input Params  :
 *  Output Params :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
void NAVRestartDsmccEngine(BOOLEAN b_full_disable)
{
    DSM_PL_ENABLE_DSMCC_CAROUSEL enable_payload;

    /*Store present service details in enable_payload for recovery*/
    memcpy(&enable_payload.service_ref, &pf_nav_data->service_ref, sizeof(SERVICE_REF));
    enable_payload.es_pid = pf_nav_data->dsm_start_pid;
    enable_payload.component_tag = pf_nav_data->component_tag;

    /*In restart DSMCC engine, no need of restart the open filter, so FALSE is send as 2nd argument always*/
    NAVDisableDsmccEngine(b_full_disable);

    /*Restart navigation on this service*/
    NAVEnableDsmccEngine(&enable_payload);
}


/****************************************************************************
 *
 *  Function Name : NAVRequestObject
 *  Description   : Request for an object handled
 *
 *  Input Params  : p_obj_ref   object reference
 *  Output Params :
 *  Changes       :
 *  Returns       : OK, DSM_STARTUP_NOT_COMPLETE, DSM_INVALID_OBJECT_NAME
 *
 ******************************************************************************/
DSM_STATUS NAVRequestObject(DSMCC_OBJECT_REF *p_obj_ref)
{
    DSM_STATUS return_status = DSM_UNSPECIFIED;
    ULONG request_carousel_id;
    UBYTE *dummy_end_ptr;
    UBYTE *object_name;
    STATUS intern_status;
    
#ifndef CORE_DSMCC_OPEN_FILTER
    USHORT dii_assoc_tag;
    ULONG  dii_timeout;
    USHORT dii_tid_ext;
    USHORT dii_pid;
    MEMORY_TAG srg_buffer_tag;
    UBYTE *p_srg_buffer;
#endif /* !CORE_DSMCC_OPEN_FILTER */

    /*Get abs pointer to the object name*/
    if(CMIMemoryLock(p_obj_ref->object_name_tag, (void**)&object_name) == OK)
    {
        /*Carousel_ID that the object is requested from*/
        request_carousel_id = strtoul((char*)object_name, (char**)&dummy_end_ptr, 16); /*Hex base*/

        /*PHASE 2 to be done: Select this carousel from carousel linked list if it exists for this service*/
        if(pf_nav_data->srg_object_ref.ior.object_location.carousel_id == request_carousel_id)
        {
            /*If DSMCC component exists and SRG acquired*/
            /*NOTE : SRG will always be available once acquired!*/
            if(pf_nav_data->dsm_state == DSM_RUNNING)
            {
#ifdef CORE_DSMCC_OPEN_FILTER
                /*Incase of open filter, CORE has support of retrieving the files from sub directory also.
                   So, CORE can get the file request from upper layer which contains the multilevel sub directory path.
                   This is introduced to parse the each directory to  reach the exact requested file */
                intern_status = NAVCreateObjectRequest(p_obj_ref,
                                                       &object_name[RELATIVE_OBJECT_NAME_START_INDEX],
                                                       (p_obj_ref->object_name_len - RELATIVE_OBJECT_NAME_START_INDEX),
                                                       NAV_OBJECT_REQUEST_FOR_FILE,
                                                       NULL);
                
                if((intern_status == MSG_ALREADY_IN_CACHE) || 
                   (intern_status == ACQUIRING_MSG_NOW))
                {
                    return_status = DSM_OK;
                }
#else       
                /*Get memory tag for SRG*/
                srg_buffer_tag = NAVGetMemTagToSrgBuffer();
                
                if((srg_buffer_tag != NULL) &&
                   (CMIMemoryLock(srg_buffer_tag, (void**)&p_srg_buffer) == OK))
                {
                    /*Search for object name in the directory and extract IOR for this object*/
                    /*Pass string after "dsmcc:/<carousel_id>/ */
                    if(SIENQGetNamedObjsIorFromSrg(p_srg_buffer,
                                                   &object_name[RELATIVE_OBJECT_NAME_START_INDEX],
                                                   (p_obj_ref->object_name_len - RELATIVE_OBJECT_NAME_START_INDEX),
                                                   &(p_obj_ref->ior)) == OK)
                    {
                        dii_assoc_tag = p_obj_ref->ior.conn_binder.assoc_tag;
                        dii_tid_ext = GET_LSB_16(p_obj_ref->ior.conn_binder.trans_id);
                        dii_timeout = p_obj_ref->ior.conn_binder.timeout;

                        /*Request acquisition of DII describing requested object and determine DII PID*/
                        intern_status = NAVAcquireDii(dii_assoc_tag, dii_tid_ext, dii_timeout, &dii_pid, TRUE);

                        /*If DII already in cache*/
                        if(intern_status == MSG_ALREADY_IN_CACHE)
                        {
                            /*Schedule acquisition of module for object*/
                            intern_status = NAVScheduleModAcqForObj(dii_pid, dii_tid_ext, p_obj_ref);
                        }
                        else if(intern_status == ACQUIRING_MSG_NOW) /*Acquiring DII now*/
                        {
                            /*Save obj ref and set its state accordingly (awaiting DII)*/
                            intern_status = NAVDiiNotInSectionMemory(p_obj_ref);
                        }

                        if((intern_status == MSG_ALREADY_IN_CACHE) || 
                           (intern_status == ACQUIRING_MSG_NOW))
                        {
                            return_status = DSM_OK;
                        }
                    }
                    else /*Error - Object not found in SRG*/
                    {
                        return_status = DSM_INVALID_OBJECT_NAME;
                        DSMError(DSM_RECOVERABLE_ERROR | NAV_OBJECT_NOT_FOUND_IN_SRG);
                    }
                    /*Unlock SRG now finished with*/
                    CMIMemoryUnlock(srg_buffer_tag);
                }
                else /*Error - SRG buffer is not valid*/
                {
                    return_status = DSM_UNABLE_TO_ACCESS_DATA;
                    DSMError(DSM_RECOVERABLE_ERROR | NAV_SRG_BUFFER_INVALID);
                }
#endif /* CORE_DSMCC_OPEN_FILTER */
            }
            else if(pf_nav_data->dsm_state == DSM_UPDATING)
            {
                /*We cannot service this request until the new SRG arrives*/
                p_obj_ref->acq_status = OBJ_AWAITING_SRG;
                return_status = OK;
            }
            else
            {
                /*Request for object made before SRG received*/
                return_status = DSM_STARTUP_NOT_COMPLETE;
                DSMError(DSM_RECOVERABLE_ERROR | NAV_REQUEST_PREMATURE);/*Phase 1 only*/
            }

            /*Unlock the name tag memory*/
            CMIMemoryUnlock(p_obj_ref->object_name_tag);
        }
        else /*This carousel not available*/
        {
            return_status = DSM_CAROUSEL_NOT_AVAILABLE;
            DSMError(DSM_RECOVERABLE_ERROR | NAV_CAROUSEL_NOT_AVAILABLE );
        }
    }
    else /*Failed to Lock the object name*/
    {
        DSMError(DSM_RECOVERABLE_ERROR | GEN_DYNAMIC_MEMORY_FAILURE );
    }

    return (return_status);
}


/****************************************************************************
 *
 *  Function Name : NAVReadDsmccObject
 *  Description   : Read a DSMCC object from section memory. This call will
 *                  delete all references to the object - Assuming finished with.
 *
 *  Input Params  : object_tag  tag identifying object
 *                  buffer      ptr to where object to be wriutten to
 *                  buffer_size size of buffer where object to be written
 *  Output Params :
 *  Changes       :
 *  Returns       : OK, DSM_INVALID_OBJ_REF, DSM_AWAITING_OBJ_ACQ,
 *                  DSM_BUFFER_TOO_SMALL
 *
 ******************************************************************************/
DSM_STATUS NAVReadDsmccObject(OBJ_TAG object_tag, UBYTE *buffer, ULONG buffer_size)
{
    DSM_STATUS status = DSM_UNSPECIFIED;
    STATUS intern_status = NOT_OK;   
    DSMCC_OBJECT_REF* p_obj_ref;

#ifdef CORE_DSMCC_OPEN_FILTER
    DSM_PARSE_MOD_INFO dsm_parse_mod_info = { 0 };
#endif /* CORE_DSMCC_OPEN_FILTER */

    /* Get object ref from object tag*/
    if(NAVGetObjectRefFromObjTag(object_tag, &p_obj_ref) == OK)
    {
        /*Makesure object has been acquired OK*/
        if(p_obj_ref->acq_status == OBJ_ACQUIRED)
        {
            /*Makesure buffer will not overflow and is valid*/
            if( (buffer_size >= p_obj_ref->obj_data.object_size)&&(buffer != NULL) )
            {
#ifdef CORE_DSMCC_OPEN_FILTER
                intern_status = SIENQReadObjContents(p_obj_ref,
                                                     buffer,
                                                     buffer_size,
                                                     &dsm_parse_mod_info,
                                                     DSM_SI_TIMEOUT);
#else
                intern_status = SIENQReadObjContents(p_obj_ref,
                                                     buffer,
                                                     buffer_size,
                                                     DSM_SI_TIMEOUT);
#endif /* CORE_DSMCC_OPEN_FILTER */
                if(intern_status != OK)
                {
                    DSMError(DSM_RECOVERABLE_ERROR | NAV_READ_SECTIONS_FAILURE);
                }
                else
                {
                    status = DSM_OK;
                }
            }
            else /*Error -Buffer not large enough to read object into*/
            {
                status = DSM_BUFFER_TOO_SMALL;
                DSMError(DSM_RECOVERABLE_ERROR | NAV_READ_BUFFER_ERROR);
            }

            /*Notify MCM that this object's module has been read - even if not successfuly*/
            MCMObjectInModuleClosed(p_obj_ref->ior.object_location.module_id,
                                    p_obj_ref->mod_data.es_pid,
                                    p_obj_ref->ior.object_location.carousel_id);

            /*Delete the reference of this object from the linked list*/
            NAVDeleteLinkedObjRef(p_obj_ref); /*Ignore return as we know this obj_ref OK*/

        }
        else /*Error - Premature read occured*/
        {
            status = DSM_AWAITING_OBJ_ACQ;
            DSMError(DSM_RECOVERABLE_ERROR | NAV_READ_PREMATURE);
        }
    }
    else /*Error -Invalid Object reference passed*/
    {
        status = DSM_INVALID_OBJ_REF;
        DSMError(DSM_RECOVERABLE_ERROR | NAV_READ_INVALID_OBJ_REF);
    }

    return (status);
}


/****************************************************************************
 *
 *  Function Name : NAVCancelObjectAcquisition
 *  Description   : Delete object request entry from linked list
 *
 *  Input Params  : object_tag  tag identifying object
 *  Output Params :
 *  Changes       :
 *  Returns       : OK, DSM_INVALID_OBJ_REF
 *
 ******************************************************************************/
DSM_STATUS NAVCancelObjectAcquisition(OBJ_TAG object_tag)
{
    DSM_STATUS status = DSM_OK;
    DSMCC_OBJECT_REF* p_obj_ref;

    if(NAVGetObjectRefFromObjTag(object_tag, &p_obj_ref) == OK)
    {
        /*If object has been acquired then close containing module*/
        /*This is necessary because once object acquired, module auto opened*/
        if(p_obj_ref->acq_status == OBJ_ACQUIRED)
        {
            MCMObjectInModuleClosed(p_obj_ref->ior.object_location.module_id,
                                    p_obj_ref->mod_data.es_pid,
                                    p_obj_ref->ior.object_location.carousel_id);
        }

        /*Delete the reference of this object from the linked list*/
        if(NAVDeleteLinkedObjRef(p_obj_ref) != OK)
        {
        DSMError(DSM_RECOVERABLE_ERROR | NAV_CANCEL_INVALID_OBJ_REF);
        status = DSM_INVALID_OBJ_REF;
        }
    }/*else possibly already deleted*/

    return (status);
}


/****************************************************************************
 *
 *  Function Name : NAVEnquireDsmccObjectVersion
 *  Description   : Enquire version number for an object
 *
 *  Input Params  : object_name     name of object
 *                  object_name_len lengthof object name
 *                  p_version       version of object to be returned
 *  Output Params :
 *  Changes       :
 *  Returns       : OK, DSM_INVALID_OBJ_REF
 *
 ******************************************************************************/
DSM_STATUS NAVEnquireDsmccObjectVersion(UBYTE *object_name, UBYTE object_name_len, UBYTE *p_version)
{
#ifndef CORE_DSMCC_OPEN_FILTER
    USHORT dii_assoc_tag;
    USHORT dii_tid_ext;
    USHORT dii_pid;
    ULONG dii_timeout;
    MEMORY_TAG srg_buffer_tag;
    UBYTE *p_srg_buffer;
#endif /* !CORE_DSMCC_OPEN_FILTER */
    STATUS intern_status;
    DSMCC_OBJECT_REF obj_ref;
    ULONG request_carousel_id;
    UBYTE *dummy;
    DSM_STATUS return_status = DSM_OK;

    (void)memset((void*)&obj_ref, 0, sizeof(DSMCC_OBJECT_REF));

    /*Carousel_ID that the enquiry is from*/
    request_carousel_id = strtoul((char*)object_name, (char**)&dummy, 16); /*Hex base*/

    /*PHASE 2 to be done: Select this carousel if it exists for this service*/
    if(pf_nav_data->srg_object_ref.ior.object_location.carousel_id == request_carousel_id)
    {

        /*If DSMCC component exists and SRG acquired*/
        if(pf_nav_data->dsm_state == DSM_RUNNING)
        {
#ifdef CORE_DSMCC_OPEN_FILTER
            intern_status = NAVCreateObjectRequest(&obj_ref,
                                                   &object_name[RELATIVE_OBJECT_NAME_START_INDEX],
                                                   (object_name_len - RELATIVE_OBJECT_NAME_START_INDEX),
                                                   NAV_OBJECT_REQUEST_FOR_FILE_VERSION,
                                                   (void*)p_version);
            
            if(intern_status != OK)
            {
                return_status = DSM_UNABLE_TO_ACCESS_DATA;
            }
#else       
            /*Get memory tag for SRG*/
            srg_buffer_tag = NAVGetMemTagToSrgBuffer();

            if((srg_buffer_tag != NULL) &&
               (CMIMemoryLock(srg_buffer_tag, (void**)&p_srg_buffer) == OK))
            {
                /*Search for object name in the directory and extract IOR for this object*/
                if(SIENQGetNamedObjsIorFromSrg(p_srg_buffer,
                                               &object_name[RELATIVE_OBJECT_NAME_START_INDEX],
                                               (object_name_len - RELATIVE_OBJECT_NAME_START_INDEX),
                                               &(obj_ref.ior)) == OK)
                {
                    dii_assoc_tag = obj_ref.ior.conn_binder.assoc_tag;
                    dii_tid_ext = GET_LSB_16(obj_ref.ior.conn_binder.trans_id);
                    dii_timeout = obj_ref.ior.conn_binder.timeout;

                    /*Request acquisition of DII describing requested object and determine DII PID*/
                    intern_status = NAVAcquireDii(dii_assoc_tag, dii_tid_ext, dii_timeout, &dii_pid, TRUE);

                    /*If DII already in cache*/
                    if(intern_status == MSG_ALREADY_IN_CACHE)
                    {
                        /*Get the version number as required*/
                        intern_status = SIENQGetModuleVersionNoFromDii(dii_pid, 
                                                                       dii_tid_ext, 
                                                                       obj_ref.ior.object_location.module_id,
                                                                       p_version, 
                                                                       DSM_SI_TIMEOUT);
                        if(intern_status != OK)
                        {
                            return_status = DSM_UNABLE_TO_ACCESS_DATA;
                        }
                    }
                    else if(intern_status == ACQUIRING_MSG_NOW) /*Acquiring DII now*/
                    {
                        /*We do not have the DII to be able to find out the version number right now*/
                        return_status = DSM_UNABLE_TO_ACCESS_DATA;
                    }
                }
                else /*Error - Object not found in SRG*/
                {
                    return_status = DSM_INVALID_OBJECT_NAME;
                    DSMError(DSM_RECOVERABLE_ERROR | NAV_OBJECT_NOT_FOUND_IN_SRG);
                }

                /*Unlock the SRG buffer now finished with*/
                CMIMemoryUnlock(srg_buffer_tag);
            }
            else /*Error - SRG buffer is not valid*/
            {
                return_status = DSM_UNABLE_TO_ACCESS_DATA;
                DSMError(DSM_RECOVERABLE_ERROR | NAV_SRG_BUFFER_INVALID);
            }
#endif /* CORE_DSMCC_OPEN_FILTER */

        }
        else /*Error - Engine not running possibly updating*/
        {
            return_status = DSM_UNABLE_TO_ACCESS_DATA;
        }
    }
    else /*This carousel not available*/
    {
        return_status = DSM_CAROUSEL_NOT_AVAILABLE;
        DSMError(DSM_RECOVERABLE_ERROR | NAV_CAROUSEL_NOT_AVAILABLE );
    }

    return (return_status);
}


/****************************************************************************
 *
 *  Function Name : NAVDsiAcquired
 *  Description   : Handles DSI arrival
 *
 *  Input Params  : payload
 *  Output Params :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
void NAVDsiAcquired(DSM_PL_NEW_DSMCC_MSG *payload)
{
    switch(pf_nav_data->dsm_state)
    {
        case DSM_START_UP_AWAITING_DSI:

            /*Scheduled DSI acquired for start up process*/
            if(NAVProcessStartUpDsi(payload) == OK)
            {
                pf_nav_data->dsm_state = DSM_START_UP_AWAITING_DII;
            }
            break;

        case DSM_START_UP_AWAITING_DII:
        case DSM_START_UP_AWAITING_SRG_MODULE:
            /* A new DSI has occured whilst waiting for either DII or SRG from
              startup, so best to restart whilst maintaining module cache. */
            NAVRestartDsmccEngine(SEMI_FLUSH);
            break;

        case DSM_RUNNING:
        case DSM_UPDATING:

            /*A DSI indicating carousel update has been acquired*/
            if(NAVProcessUpdatedDsi(payload) == OK)
            {
                pf_nav_data->dsm_state = DSM_UPDATING;
            }
            break;


        case DSM_SLEEPING:
        default:

            /*DSI arrived when not expected*/
            DSMError(DSM_RECOVERABLE_ERROR | NAV_UNSCHEDULED_DSI_ARRIVAL);
            break;
    }
}


/****************************************************************************
 *
 *  Function Name : NAVDiiAcquired
 *  Description   : Handles DII arrival
 *
 *  Input Params  : payload
 *  Output Params :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
void NAVDiiAcquired(DSM_PL_NEW_DSMCC_MSG *payload)
{
    switch(pf_nav_data->dsm_state)
    {
        case DSM_START_UP_AWAITING_DII:
        case DSM_START_UP_AWAITING_SRG_MODULE:
            /*DII acquired for SRG*/
            if(NAVProcessStartUpDii(payload)==OK)
            {
                pf_nav_data->dsm_state = DSM_START_UP_AWAITING_SRG_MODULE;
            }
        break;

        case DSM_UPDATING:
            /*Updated DII arrived*/
            /*This call can put state to DSM_RUNNING if SRG found to have not updated*/
            if(NAVProcessUpdatedDii(payload)==OK)
            {
                if(pf_nav_data->dsm_state == DSM_RUNNING)
                {
                    /*Re-request all the objects in the list with the new SRG details*/
                    NAVServiceLinkedObjRefs();
                }
            }
        break;

        case DSM_RUNNING:
            (void)NAVProcessRequestedModDii(payload);
        break;

        case DSM_SLEEPING:
        case DSM_START_UP_AWAITING_DSI:
        default:
            /*DII arrived when not expected*/
            DSMError(DSM_RECOVERABLE_ERROR | NAV_UNSCHEDULED_DII_ARRIVAL);
        break;
    }
}


/****************************************************************************
 *
 *  Function Name : NAVModAcquired
 *  Description   : Handles Module arrival
 *
 *  Input Params  : payload
 *  Output Params :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
void NAVModAcquired(DSM_PL_NEW_DSMCC_MSG *payload)
{
    switch(pf_nav_data->dsm_state)
    {
        case DSM_START_UP_AWAITING_SRG_MODULE:

            /*If expecting to recieve a module containing SRG*/
            if(NAVProcessSrgModule(payload)==OK)
            {
                pf_nav_data->dsm_state = DSM_RUNNING;
                ResetRecoveryAttempts();
                NAVStartUpComplete();
                update_dsmcc_component_running(CS_RUNNING); /* CQ1254151 */
            }
            break;

        case DSM_UPDATING:

            /*If expecting a module update containing new SRG*/
            if(NAVProcessUpdatedModule(payload)==OK)
            {
                pf_nav_data->dsm_state = DSM_RUNNING;

                ResetRecoveryAttempts();

                /*Re-request all the objects in the list with the new SRG details*/
                NAVServiceLinkedObjRefs();

                NAVUpdateComplete();
            }
            break;

        case DSM_RUNNING:

            /*If expecting a module for a requested object*/
            NAVProcessRequestedObjModule(payload);
            break;

        case DSM_START_UP_AWAITING_DSI:
        case DSM_START_UP_AWAITING_DII:
        case DSM_SLEEPING:
        default:

            DSMError(DSM_RECOVERABLE_ERROR | NAV_UNSCHEDULED_MOD_ARRIVAL);
            break;
    }
}


/****************************************************************************
 *
 *  Function Name : NAVDsiTimedOut
 *  Description   : The acquisition of a DSI timeout expired
 *
 *  Input Params  : payload
 *  Output Params :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
void NAVDsiTimedOut(DSM_PL_DSMCC_TIMEOUT_MSG *payload)
{
    switch(pf_nav_data->dsm_state)
    {
        case DSM_START_UP_AWAITING_DSI:

            DSMCC_TRACE((CORE_SEVERITY_NONE, INS_FILE_LINE,"NAVDsiTimedOut", "entered with es_pid: %lu",
                         payload->es_pid));

            DSMCC_TRACE((CORE_SEVERITY_NONE, INS_FILE_LINE,"NAVDsiTimedOut", "Notify Appln DSMCC Not Running"));

            update_dsmcc_component_running(CS_RUNNING_TIMEOUT); /* CQ1254151 */

            DSMError(DSM_UNRECOVERABLE_ERROR | NAV_DSI_TIMEOUT);
            break;

        case DSM_START_UP_AWAITING_DII:
        case DSM_START_UP_AWAITING_SRG_MODULE:
        case DSM_RUNNING:
        case DSM_UPDATING:
        case DSM_SLEEPING:
        default:

            DSMCC_TRACE((CORE_SEVERITY_NONE, INS_FILE_LINE,"NAVDsiTimedOut", "entered with es_pid: %lu",
                        payload->es_pid));

            /*This will occur commonly in between updates - Reschedule*/
            MCMAcquireDsi( payload->es_pid, payload->identity, NDS_DEFAULT_ACQ_TIMEOUT);
            break;
    }
}


/****************************************************************************
 *
 *  Function Name : NAVDiiTimedOut
 *  Description   : The acquisition of a DII timeout expired
 *
 *  Input Params  : payload (Not accessed in PHASE 1)
 *  Output Params :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
void NAVDiiTimedOut(DSM_PL_DSMCC_TIMEOUT_MSG *payload)
{
    switch(pf_nav_data->dsm_state)
    {

        case DSM_START_UP_AWAITING_DII:

            DSMCC_TRACE((CORE_SEVERITY_NONE, INS_FILE_LINE,"NAVDiiTimedOut", "Notify Appln DSMCC Not Running"));

            update_dsmcc_component_running(CS_RUNNING_TIMEOUT);   /* CQ1254151 */

            DSMError(DSM_UNRECOVERABLE_ERROR | NAV_DII_TIMEOUT);
            break;

        case DSM_RUNNING:
        case DSM_UPDATING:

            /*Check if any objects are awaiting this DII.*/
            /*If there are, notify OFS that these objects are not available*/
            NAVProcessTimedOutDii(payload);

            /*Fall through*/

        case DSM_START_UP_AWAITING_DSI:
        case DSM_START_UP_AWAITING_SRG_MODULE:
        case DSM_SLEEPING:
        default:

            DSMError(DSM_RECOVERABLE_ERROR | NAV_DII_TIMEOUT);
            break;
    }
}


/****************************************************************************
 *
 *  Function Name : NAVModTimedOut
 *  Description   : The acquisition of a module timeout expired
 *
 *  Input Params  : payload (Not accessed in PHASE 1)
 *  Output Params :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
void NAVModTimedOut(DSM_PL_DSMCC_TIMEOUT_MSG *payload)
{
    switch(pf_nav_data->dsm_state)
    {
        case DSM_START_UP_AWAITING_SRG_MODULE:

            DSMCC_TRACE((CORE_SEVERITY_NONE, INS_FILE_LINE,"NAVModTimedOut", "Notify Appln DSMCC Not Running"));

            update_dsmcc_component_running(CS_RUNNING_TIMEOUT);   /* CQ1254151 */

            DSMError(DSM_UNRECOVERABLE_ERROR | NAV_SRG_TIMEOUT);
            break;

        case DSM_RUNNING:
        case DSM_UPDATING:

            /*Check if any objects are awaiting this Module.*/
            /*If there are, notify OFS that these objects not available*/
            NAVProcessTimedOutMod(payload);

            /*Fall through*/

        case DSM_START_UP_AWAITING_DSI:
        case DSM_START_UP_AWAITING_DII:
        case DSM_SLEEPING:
        default:

            DSMError(DSM_RECOVERABLE_ERROR | NAV_MOD_TIMEOUT);
            break;
    }
}


/****************************************************************************
 *
 *  Function Name : GetServiceRefHandle
 *  Description   : Returns handle to service refernce
 *
 *  Input Params  :
 *
 *  Output Params :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
SERVICE_REF *NAVGetServiceRefHandle(void)
{
    return (&pf_nav_data->service_ref);
}

/****************************************************************************
 *
 *  Function Name : NAVGetSRGObjectNameList
 *  Description   : Gets the list of object names or the no of objects depending on
 *                  count_only_flag is FALSE or TRUE
 *  Parameters    : start_url     input: string describing the schema type & the id
 *                                 based on which search is to be performed
 *                  no_of_objects  i/o : no of objects requested & gets updated
 *                                       with no of objects returned
 *                  object_request   input : request structure
 *                  obj_name_list    output : response structure
 *                  count_only_flag  input : specifies whether only count is needed for the
 *                                           objects or both count & the object name list
 *  Changes       :
 *  Returns       : DSM_STATUS
 *
 ******************************************************************************/
DSM_STATUS NAVGetSRGObjectNameList(UBYTE *carousel_id_tag,
                                   USHORT *no_of_objects,
                                   OBJECT_REQUEST *object_request,
                                   BOOLEAN count_only_flag,
                                   OBJ_NAME_LIST *obj_name_list)
{
    DSMCC_OBJECT_REF obj_ref;
    DSM_OBJECT_REQUEST dsm_object_request;
    MEMORY_TAG srg_buffer_tag;
    UBYTE *p_srg_buffer;
    DSM_STATUS return_status = DSM_OK;
    STATUS status = NOT_OK;
    ULONG request_carousel_id;
    UBYTE *dummy_end_ptr;
#ifdef CORE_DSMCC_OPEN_FILTER
    UBYTE object_name_len = 0;
    UBYTE obj_name[MAX_OBJ_NAME_LENGTH] = {0};
#endif /* CORE_DSMCC_OPEN_FILTER */

    if(NULL != carousel_id_tag)
    {       
        (void)memset((void*)&obj_ref, 0, sizeof(DSMCC_OBJECT_REF));
        
        (void)memset((void*)&dsm_object_request, 0, sizeof(DSM_OBJECT_REQUEST));

        if(pf_nav_data->dsm_state != DSM_SLEEPING)
        {
            /*Carousel_ID that the object is requested from*/
            request_carousel_id = strtoul((char*)&carousel_id_tag[DSMCC_SCHEME_LEN], (char**)&dummy_end_ptr, 16); /*Hex base*/
            
            /*PHASE 2 to be done: Select this carousel if it exists for this service*/
            if(pf_nav_data->srg_object_ref.ior.object_location.carousel_id == request_carousel_id)
            {
                /*If DSMCC component exists and SRG acquired*/
                if(pf_nav_data->dsm_state == DSM_RUNNING)
                {
#ifdef CORE_DSMCC_OPEN_FILTER
                    if(object_request->obj_path != NULL)
                    {
                        dsm_object_request.count_only_flag = count_only_flag;
                        dsm_object_request.object_request  = object_request;
                        dsm_object_request.obj_name_list   = obj_name_list;
                        dsm_object_request.no_of_objects   = *no_of_objects;
                        dsm_object_request.object_name     = carousel_id_tag;

                        (void)strcpy((char*)obj_name, (char*)object_request->obj_path);
                        object_name_len = strlen((char*)obj_name);

                        if((status = NAVCreateObjectRequest(&obj_ref,
                                                            obj_name,
                                                            object_name_len,
                                                            NAV_OBJECT_REQUEST_FOR_FILE_LIST,
                                                           (void*)&dsm_object_request)) != OK)
                        {
                            if(DSM_INSUFFICIENT_MEMORY == status)
                            {
                                return_status = DSM_BUFFER_TOO_SMALL;
                            }
                            else
                            {
                                return_status = DSM_INVALID_OBJECT_NAME;
                                DSMError(DSM_RECOVERABLE_ERROR | NAV_OBJECT_NOT_FOUND_IN_SRG);
                            }
                        }
                        else
                        {
                            *no_of_objects = dsm_object_request.no_of_objects;
                        }
                    }
                    else
#endif /* CORE_DSMCC_OPEN_FILTER */
                    {
                        status = NAVFindSRGObjectFromModule(&srg_buffer_tag,
                                                            &p_srg_buffer);

                        if(status == OK)
                        {
                            /*Search for object name in the directory */
                            if((status = SIENQGetNamedObjsFromSrg(p_srg_buffer,
                                                                  carousel_id_tag,
                                                                  no_of_objects,
                                                                  object_request,
                                                                  count_only_flag,
                                                                  obj_name_list,
                                                                  (UBYTE)TRUE)) != OK)
                            {
                                if(DSM_INSUFFICIENT_MEMORY == status)
                                {
                                    return_status = DSM_BUFFER_TOO_SMALL;
                                }
                                else
                                {
                                    return_status = DSM_INVALID_OBJECT_NAME;
                                    DSMError(DSM_RECOVERABLE_ERROR | NAV_OBJECT_NOT_FOUND_IN_SRG);
                                }
                            }

                            /*Unlock the SRG buffer now finished with*/
                            CMIMemoryUnlock(srg_buffer_tag);
                        }
                        else /*Error - SRG buffer is not valid*/
                        {
                            return_status = DSM_UNABLE_TO_ACCESS_DATA;
                            DSMError(DSM_RECOVERABLE_ERROR | NAV_SRG_BUFFER_INVALID);
                        }
                    }
                }
                else /*Error - Engine not running possibly updating*/
                {
                    return_status = DSM_SRG_NOT_ACQUIRED;
                }
            }
            else /*This carousel not available*/
            {
                return_status = DSM_CAROUSEL_NOT_AVAILABLE;
                DSMError(DSM_RECOVERABLE_ERROR | NAV_CAROUSEL_NOT_AVAILABLE);
            }
        }
        else
        {
            return_status = DSM_COMPONENT_NOT_AVAILABLE;
        }
    }
    else
    {
        return_status = DSM_UNSPECIFIED;
    }

    return (return_status);
}


/*******************************************************************************
*
*  Function Name : NAVFindSrgModule
*  Description   : Find the SRG module with es_pid and mod_id
*                  
*  Parameters    : USHORT es_pid, USHORT mod_id
*  Changes       : 
*  Returns       : STATUS
*    
******************************************************************************/
STATUS NAVFindSrgModule(USHORT es_pid, USHORT mod_id)
{
    STATUS status = NOT_OK;
    
#ifdef CORE_DSMCC_OPEN_FILTER
    if((pf_nav_data->srg_object_ref.mod_data.es_pid == es_pid) &&
       (pf_nav_data->srg_object_ref.ior.object_location.module_id == mod_id))
    {
        status = OK;
    }
#endif /* CORE_DSMCC_OPEN_FILTER */

    return status;
}


/*******************************************************************************
*
*  Function Name : GetOpenFilterState
*  Description   : To get the open filter state in MCM layer
*                  
*  Parameters    : dsmcc_msg_type
*  Changes       : 
*  Returns       : UBYTE - open filter state
*    
******************************************************************************/
UBYTE GetOpenFilterState(UBYTE dsmcc_msg_type)
{
    UBYTE open_filter_state = 0;
    
    if(dsmcc_msg_type == DOWNLOAD_DATA_BLOCK_MSG)
    {
        open_filter_state = pf_nav_data->open_filter_state_data_msg;
    }
    else
    {
        open_filter_state = pf_nav_data->open_filter_state_control_msg;
    }
    
    return(open_filter_state);
}

#ifdef CORE_DSMCC_OPEN_FILTER
/*******************************************************************************
*
*  Function Name : UpdateOpenFilterState
*  Description   : Open filter state maintanance in NAV layer
*                  
*  Parameters    : dsmcc_msg_type, open_filter_state
*  Changes       : 
*  Returns       : void
*    
******************************************************************************/
void UpdateOpenFilterState(UBYTE dsmcc_msg_type, UBYTE open_filter_state)
{
    if(dsmcc_msg_type == DOWNLOAD_DATA_BLOCK_MSG)
    {
        pf_nav_data->open_filter_state_data_msg = open_filter_state;
    }
    else
    {
        pf_nav_data->open_filter_state_control_msg = open_filter_state;
    }
}
#endif /*CORE_DSMCC_OPEN_FILTER*/


