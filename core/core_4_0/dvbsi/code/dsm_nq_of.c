/*****************************************************************************
*  Copyright (c) 2001  : NDS
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : XTV Core
*  Task/Module Name    : DVBSI: DSM-CC SI Enquiries
*  File Name           : dsm_nq.c
*  Author              : Chris Power
*  Originated          : 27/6/01
*
*  Description         :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.25  $$Author:   dharmendrap  $$Date:   Jul 03 2007 15:08:12  $
*
******************************************************************************/
/* ANSI includes */
#include <string.h>

/* General includes */
#include "type.h"
#include "xtvtypes.h"

/* HDI includes */
#include "device.h"

/* API includes */
#include "apitype.h"
#include "apiofs.h"
#include "apixdbg.h"
#include "apisienq.h"

/* Intermodule includes */
#include "database.h"
#include "enqutils.h"
#include "cmi_cmm.h"
#include "dsm_pu_of.h"
#include "dsm_nq_of.h"
#include "dsm_err.h"
#include "apisvm.h"
#include "coredbg.h"
#include "xt_t048.h"
#include "xconn.h"
#include "sienq.h"

/* Intramodule includes */
#include "dsm_util_of.h"
#include "dsm_biop_of.h"

/*********DSMCC SIENQ Interface Functions***********/
/***************************************************/

static ULONG f_start_dsi_trans_id;
static UBYTE f_start_obj_name[MAX_START_OBJECT_NAME_LEN];
static UBYTE f_start_obj_name_len = 0;

/****************************************************************************
 *
 *  Function Name : SIENQGetSrgAcqParamsFromDsi
 *  Description   : Attempt to retrieve the association tag and module timeout
 *                  from the dsi msg
 *
 *  Input Params  : es_pid
 *                  table_id_ext
 *                  nq_timeout
 *
 *  Output Params : p_srg_ior
 *  Changes       :
 *  Returns       : OK,
 *                  DSM_FAILED_TO_ACCESS_DATA,
 *                  NOT_FOUND
 *
 ***************************************************************************/

STATUS SIENQGetSrgAcqParamsFromDsi(USHORT es_pid,
                                   USHORT table_id_ext,
                                   IOP_IOR *p_srg_ior,
                                   USHORT nq_timeout)
{
    DB_ACCESS_CONTROL access = {NULL,NULL,NULL,0,0};
    UBYTE *section;
    USHORT compatability_desc_len;
    ULONG bits_processed = 0;
    DSMCC_SEC_HDR dsm_sec_hdr;
    STATUS status = DSM_FAILED_TO_ACCESS_DATA;

    if(InitDsmccAccess(&access,
                       &section,
                       es_pid,
                       DOWNLOAD_SERVER_INITIATE_MSG,
                       table_id_ext,
                       nq_timeout) == OK)
    {
        ProcessSectionHeader(section,
                             &bits_processed,
                             &dsm_sec_hdr);

        SkipDsmccMsgHeader(section,
                           &bits_processed);

        bits_processed += BITS_SERVER_ID;
        compatability_desc_len = ULRetrieveShortFromSection(section, &bits_processed);
        bits_processed += compatability_desc_len * BITS_IN_BYTE;
        bits_processed += BITS_PRIVATE_DATA_LEN;

        status = ExtractIopIorForKind(section,
                                      &bits_processed,
                                      p_srg_ior,
                                      (UBYTE*)SRG_STRING);

        /*While we are parsing DSI, parse DBD descriptor if present*/
        /*If present, this will convey carousel details such as, start object name and DSI transaction ID*/
        if(ExtractDbdDescriptor(section, &bits_processed, f_start_obj_name, &f_start_obj_name_len, &f_start_dsi_trans_id, MAX_START_OBJECT_NAME_LEN)!=OK)
        {
            f_start_obj_name_len = 0;
        }
        CloseTable(&access);
    }
    return(status);
}


/****************************************************************************
 *
 *  Function Name : SIENQGetModuleAcqParamsFromDii
 *  Description   : Attempt to retrieve the association tag and module timeout
 *                  from the dii msg
 *
 *  Input Params  : es_pid
 *                  dii_tid_ext
 *                  target_mod
 *                  nq_timeout
 *
 *  Output Params : p_assoc_tag
 *                  p_timeout
 *                  p_size
 *                  p_version
 *                  p_block_size
 *  Changes       :
 *  Returns       : OK,
 *                  DSM_FAILED_TO_ACCESS_DATA,
 *                  NOT_FOUND
 *
 ******************************************************************************/
STATUS SIENQGetModuleAcqParamsFromDii(USHORT es_pid,
                                      USHORT dii_tid_ext,
                                      USHORT target_mod,
                                      USHORT *p_assoc_tag,
                                      USHORT *p_block_size,
                                      ULONG *p_timeout,
                                      ULONG *p_size,
                                      UBYTE *p_version,
                                      USHORT nq_timeout)
{
    UBYTE *section = NULL;
    ULONG bits_processed = 0;
    USHORT compatibility_length = 0;
    USHORT module_count = 0;
    USHORT module_block_size = 0;
    DSMCC_SEC_HDR dsm_sec_hdr = { 0 };
    STATUS status = DSM_FAILED_TO_ACCESS_DATA;

    if(SIENQGetDiiSection(es_pid, dii_tid_ext, &section, nq_timeout) == OK)
    {
        ProcessSectionHeader(section,
                             &bits_processed,
                             &dsm_sec_hdr);

        SkipDsmccMsgHeader(section,
                           &bits_processed);

        bits_processed  += BITS_DOWNLOAD_ID;

        module_block_size = ULRetrieveShortFromSection(section, &bits_processed);

        bits_processed  += BITS_WINDOW_SIZE
                        +  BITS_ACK_PERIOD
                        +  BITS_CODE_DOWNLOAD_WINDOW
                        +  BITS_CODE_DOWNLOAD_SCENARIO;

        compatibility_length = ULRetrieveShortFromSection(section, &bits_processed);
        bits_processed += compatibility_length * BITS_IN_BYTE;
        module_count =  ULRetrieveShortFromSection(section, &bits_processed);

        status = SIENQFindModuleFromDii(section,
                                        module_count,
                                        target_mod,
                                        &bits_processed,
                                        p_assoc_tag,
                                        p_timeout,
                                        p_size,
                                        p_version);
        if(status == OK)
        {
            *p_block_size = module_block_size;
        }
    }

    return(status);
}


/****************************************************************************
 *
 *  Function Name : SIENQGetModuleVersionNoFromDii
 *  Description   : Attempt to retrieve the version number from dii msg
 *
 *  Input Params  : es_pid
 *                  dii_tid_ext
 *                  target_mod
 *                  nq_timeout
 *
 *  Output Params : p_version
 *  Changes       :
 *  Returns       : OK,
 *                  DSM_FAILED_TO_ACCESS_DATA,
 *                  NOT_FOUND
 *
 ******************************************************************************/
STATUS SIENQGetModuleVersionNoFromDii( USHORT es_pid,
                                       USHORT dii_tid_ext,
                                       USHORT target_mod,
                                       UBYTE *p_version,
                                       USHORT nq_timeout)
{
    USHORT assoc_tag;
    ULONG timeout;
    ULONG size;
    USHORT mod_block_size;
    STATUS status;

    status = SIENQGetModuleAcqParamsFromDii(es_pid,
                                            dii_tid_ext,
                                            target_mod,
                                            &assoc_tag,
                                            &mod_block_size,
                                            &timeout,
                                            &size,
                                            p_version,
                                            nq_timeout);

    return (status);
}


/****************************************************************************
 *
 *  Function Name : SIENQGetModuleVersionNoFromModule
 *  Description   : Retrieve the version number from the module's first section
 *                  header
 *
 *  Input Params  : es_pid
 *                  mod_id
 *                  nq_timeout
 *
 *  Output Params : p_version
 *  Changes       :
 *  Returns       : OK,
 *                  DSM_FAILED_TO_ACCESS_DATA,
 *
 ******************************************************************************/
STATUS SIENQGetModuleVersionNoFromModule(USHORT es_pid,
                                         USHORT mod_id,
                                         UBYTE *p_version,
                                         USHORT nq_timeout)
{
    DB_ACCESS_CONTROL access;
    UBYTE *section;
    ULONG bits_processed = 0;
    STATUS status = DSM_FAILED_TO_ACCESS_DATA;

    if(InitDsmccAccess(&access,
                       &section,
                       es_pid,
                       DOWNLOAD_DATA_BLOCK_MSG,
                       mod_id,
                       nq_timeout) == OK)
    {
        /*Skip over section header*/
        bits_processed += (BYTES_SECTION_HDR*BITS_IN_BYTE);

        /*Skip over DDB header*/
        SkipDsmccDldDataHeader(section, &bits_processed);

        /*Skip over module ID*/
        bits_processed += BITS_MODULE_ID;

        /*Get the 8 bit version number*/
        *p_version = ULRetrieveByteFromSection(section, &bits_processed);

        status = OK;
    }

    CloseTable(&access);

    return (status);
}


/*******************************************************************************
 *
 *  Function Name : SIENQGetNamedObjsIorFromSrg
 *  Description   : Search dir for object with a matching name and extract its IOR
 *
 *                  NOTE: This fn processes a SRG BIOP body that is stored contiguously
 *                  in a static buffer (p_data). Not In Section Memory!!
 *
 *  Parameters    :
 *  input         : p_data
 *                  object_name_len
 *                  object_name
 *                  nq_timeout
 *
 *  output        : p_obj_ior
 *  Changes       :
 *  Returns       : OK,
 *                  DSM_FAILED_TO_ACCESS_DATA,
 *                  DSM_OBJECT_NOT_FOUND
 *******************************************************************************/
STATUS SIENQGetNamedObjsIorFromSrg(UBYTE *p_data,
                                   UBYTE *object_name,
                                   UBYTE object_name_len,
                                   IOP_IOR *p_obj_ior)
{
    ULONG bits_processed = 0;
    USHORT number_of_bindings;
    USHORT binding_count = 0;
    STATUS status = DSM_OBJECT_NOT_FOUND;

    DSMCC_TRACE((CORE_SEVERITY_NONE, INS_FILE_LINE,"SIENQGetNamedObjsIorFromSrg", "entered with p_data: 0x%X, object_name: [0x%X], object_name_len: %lu, p_obj_ior: 0x%X",
                p_data,object_name,object_name_len,p_obj_ior));

    /*We do not need to protect access to this buffer because
    only one thread has access to it, the DSMCC thread!*/

    number_of_bindings = ULRetrieveShortFromSection(p_data, &bits_processed);

    /*Search all object bindings*/
    while((binding_count < number_of_bindings) && (status == DSM_OBJECT_NOT_FOUND))
    {
        status = ProcessMatchedIorInDir(p_data,
                                        &bits_processed,
                                        object_name,
                                        object_name_len,
                                        p_obj_ior);
        binding_count++;
    }

    if (binding_count == 0)
    {
        DSMCC_TRACE((CORE_SEVERITY_NONE, INS_FILE_LINE,"SIENQGetNamedObjsIorFromSrg", "ERROR: No SRG Objects, binding_count: %lu, number_of_bindings: %lu",
                     binding_count, number_of_bindings));
    }

    DSMCC_TRACE((CORE_SEVERITY_NONE, INS_FILE_LINE,"SIENQGetNamedObjsIorFromSrg", "exit with status: 0x%X for p_data: 0x%X, object_name: [0x%X], object_name_len: %lu, p_obj_ior: 0x%X",
                 status, p_data,object_name,object_name_len,p_obj_ior));

    return(status);
}


/****************************************************************************
 *
 *  Function Name : SIENQGetNamedObjsFromSrg
 *  Description   : Gets the list of object names or the no of objects depending on 
 *                  count_only_flag is FALSE or TRUE 
 *  Parameters    : p_data - input : srg buffer pointer
 *                  start_url     input: string describing the schema type & the id 
 *                                 based on which search is to be performed
 *                  no_of_objects  i/o : no of objects requested & gets updated 
 *                                       with no of objects returned              
 *                  object_request   input : request structure
 *                  obj_name_list    output : response structure
 *                  count_only_flag  input : specifies whether only count is needed for the 
 *                                           objects or both count & the object name list               
 *  Changes       :
 *  Returns       :  STATUS        
 *                                  
 ******************************************************************************/
STATUS SIENQGetNamedObjsFromSrg(UBYTE *p_data,
                                UBYTE *carousel_id_tag,
                                USHORT *no_of_objects,
                                OBJECT_REQUEST *object_request,
                                BOOLEAN count_only_flag,
                                OBJ_NAME_LIST *obj_name_list,
                                UBYTE file_list_from_srg)
{
    ULONG bits_processed = 0;
    USHORT number_of_bindings;
    USHORT binding_count = 0;
    USHORT max_no_of_objects = *no_of_objects;
    STATUS status = DSM_OBJECT_NOT_FOUND;
    UBYTE current_index = 0;
    STATUS return_status = DSM_OBJECT_NOT_FOUND;
    UBYTE obj_name[MAX_OBJ_NAME_LENGTH] = {0};          
    OBJ_NAME_LIST *temp_obj_name_list;
    UBYTE obj_kind = 0;
  
  
    DSMCC_TRACE((CORE_SEVERITY_NONE, INS_FILE_LINE,"SIENQGetNamedObjsFromSrg", "entered with p_data: 0x%X",
                      p_data));
  
    *no_of_objects = 0;
  
    /*We do not need to protect access to this buffer because
    only one thread has access to it, the DSMCC thread!*/
  
    number_of_bindings = ULRetrieveShortFromSection(p_data, &bits_processed);
  
    /*Search all object bindings*/
    if(FALSE == count_only_flag)
    {
        temp_obj_name_list = obj_name_list;
  
        while ( (binding_count < number_of_bindings) && (status != DSM_INSUFFICIENT_MEMORY) )
        {
            status = GetObjectNameAndKindList(p_data,
                                              &bits_processed,
                                              no_of_objects,
                                              object_request,
                                              &current_index,
                                              max_no_of_objects,
                                              obj_name,
                                              &obj_kind,
                                              file_list_from_srg);
    
            if((OK == status)||(DSM_INSUFFICIENT_MEMORY == status))
            {  
                if(OK == status)
                { 
                    memset(temp_obj_name_list->obj_name, '\0' , MAX_OBJ_NAME_LENGTH);
    
                    strcpy((char *)temp_obj_name_list->obj_name, (char *)carousel_id_tag);
    
                    if((file_list_from_srg == (UBYTE)FALSE) &&
                       (object_request->obj_path != NULL))
                    {
                        strcat((char *)temp_obj_name_list->obj_name, (char *)object_request->obj_path);
                        strcat((char *)temp_obj_name_list->obj_name, (char *)"/");
                    }
#ifdef CORE_DSMCC_OPEN_FILTER
#if 0
                    switch(obj_kind)
                    {
                        case FIL_OBJECT_KIND:
                        {
                            strcat((char *)temp_obj_name_list->obj_name, (char *)"fil_"); 
                        }
                        break;

                        case DIR_OBJECT_KIND:
                        {
                            strcat((char *)temp_obj_name_list->obj_name, (char *)"dir_"); 
                        }
                            break;

                        default:
                        break;
                    }
#endif /* #if 0 */
#endif /* CORE_DSMCC_OPEN_FILTER */

                    strcat((char *)temp_obj_name_list->obj_name, (char *)obj_name); 
    
                    temp_obj_name_list++;
                }
                return_status = status;  
            }
    
            binding_count++;
        }
    }
    else
    {
        while (binding_count < number_of_bindings)
        {
          status = GetNoOfNamedObjects(p_data,
                                       &bits_processed,
                                       no_of_objects,
                                       object_request,
                                       file_list_from_srg);
          if(OK == status)
          {  
              return_status = status;  
          }
          binding_count++;
        }
    }
  
    if (binding_count == 0)
    {
        DSMCC_TRACE((CORE_SEVERITY_NONE, INS_FILE_LINE,"SIENQGetNamedObjsFromSrg", "ERROR: No SRG Objects, binding_count: %lu, number_of_bindings: %lu",
                      binding_count, number_of_bindings));
    }
  
    DSMCC_TRACE((CORE_SEVERITY_NONE, INS_FILE_LINE,"SIENQGetNamedObjsFromSrg", "exit with status: 0x%X for p_data: 0x%X",
                      return_status, p_data));
  
    return(return_status);
}


/*******************************************************************************
 *
 *  Function Name : SIENQGetObjInfoFromMod
 *  Description   : ULRetrieve information on a specified object (e.g. size)
 *
 *  Parameters    :
 *  input         : p_target_obj_ref
 *                  nq_timeout
 *
 *
 *  output        : p_target_obj_ref.obj_data
 *  Changes       :
 *  Returns       : OK,
 *                  DSM_OBJECT_NOT_FOUND
 * ******************************************************************************/

STATUS SIENQGetObjInfoFromMod(DSMCC_OBJECT_REF *p_target_obj_ref,
                              USHORT nq_timeout)
{
    DB_ACCESS_CONTROL access;
    UBYTE *section;
    DSMCC_SEC_HDR dsm_sec_hdr;
    ULONG bits_processed = 0;
    STATUS status = DSM_FAILED_TO_ACCESS_DATA;

    if(InitDsmccAccess(&access,
                       &section,
                       p_target_obj_ref->mod_data.es_pid,
                       DOWNLOAD_DATA_BLOCK_MSG,
                       p_target_obj_ref->ior.object_location.module_id,
                       nq_timeout) == OK)
    {
        status = LocateObjectInModule(&access,
                                      &section,
                                      &bits_processed,
                                      &dsm_sec_hdr,
                                      p_target_obj_ref);
    }

    CloseTable(&access);

    return(status);
}


#ifndef CORE_DSMCC_OPEN_FILTER
/****************************************************************************
 *
 *  Function Name : SIENQReadObjContents
 *  Description   : Attempt to read object from section memory
 *
 *  Input Params  : target_obj_ref
 *                  num_bytes
 *                  nq_timeout
 *
 *  Output Params : buffer
 *  Changes       :
 *  Returns       : OK,
 *                  DSM_FAILED_TO_ACCESS_DATA,
 *                  DSM_OBJECT_EXHAUSTED
 *
 ******************************************************************************/
STATUS SIENQReadObjContents(DSMCC_OBJECT_REF *p_target_obj_ref,
                            UBYTE *buffer,
                            ULONG buffer_size,
                            USHORT nq_timeout)
{
    UBYTE *section;
    DB_ACCESS_CONTROL access;
    STATUS status = DSM_FAILED_TO_ACCESS_DATA;

    if(InitDsmccAccess(&access,
                       &section,
                       p_target_obj_ref->mod_data.es_pid,
                       DOWNLOAD_DATA_BLOCK_MSG,
                       p_target_obj_ref->ior.object_location.module_id,
                       nq_timeout) == OK)
    {
        status = ReadSectionData(&access,
                                 &section,
                                 p_target_obj_ref,
                                 buffer,
                                 buffer_size);
    }

    CloseTable(&access);

    return(status);
}
#endif /*!CORE_DSMCC_OPEN_FILTER*/


/****************************************************************************
 *
 *  Function Name : SIENQGetPidFromPmt
 *  Description   : Map association_tag to PID
 *
 *  Input Params  : service_id
 *                  assoc_tag
 *
 *  Output Params : p_pid
 *  Changes       :
 *  Returns       : OK,
 *                  DSM_FAILED_TO_ACCESS_DATA,
 *                  DSM_OBJECT_EXHAUSTED
 *
 ******************************************************************************/
STATUS SIENQGetPidFromPmt(USHORT service_id, USHORT assoc_tag, USHORT *p_pid)
{
    STATUS status = OK;

#ifdef DSM_USE_I_PACKAGER

    /*Simulate DSMCC PMT descriptor if necessary*/
    switch(service_id)
    {
        case I_SERVICE_ID_A1:
        case I_SERVICE_ID_A2:
            *p_pid = I_PID_A;
            status = OK;
        break;

        case I_SERVICE_ID_B1:
        case I_SERVICE_ID_B2:
            *p_pid = I_PID_B;
            status = OK;
        break;

        case I_SERVICE_ID_C1:
        case I_SERVICE_ID_C2:
            *p_pid = I_PID_C;
            status = OK;
        break;

        default:
            /*Perform PMT enquiry*/
            status = ExtractDsmPidFromAssocTag(service_id, assoc_tag, p_pid, XCGetDecXconnection());
        break;
    }

#else

    /*Perform PMT enquiry*/
    status = ExtractDsmPidFromAssocTag(service_id, assoc_tag, p_pid, XCGetDecXconnection());

#endif /*DSM_USE_I_PACKAGER*/

    return (status);
}


/****************************************************************************
 *
 *  Function Name : SIENQGetStartupParamsFromPmt
 *  Description   : Get the parameters from the PMT required to acquire the DSI
 *
 *  Input Params  : service_id
 *
 *  Output Params : p_es_pid
 *                  p_table_id_ext
 *                  p_timeout
 *  Changes       :
 *  Returns       : OK,
 *                  DSM_FAILED_TO_ACCESS_DATA,
 *
 ******************************************************************************/
STATUS SIENQGetStartupParamsFromPmt(USHORT service_id, USHORT es_pid, ULONG *p_trans_id, ULONG *p_timeout)
{
    STATUS status;

#ifdef DSM_USE_I_PACKAGER

    /*Simulate DSMCC PMT descriptor if necessary*/
    switch(service_id)
    {
        case I_SERVICE_ID_A1:
        case I_SERVICE_ID_A2:
            es_pid = I_PID_A;
            *p_trans_id = 0xFFFFFFFF;
            *p_timeout = 0xFFFFFFFF;
            status = OK;
        break;

        case I_SERVICE_ID_B1:
        case I_SERVICE_ID_B2:
            es_pid = I_PID_B;
            *p_trans_id = 0xFFFFFFFF;
            *p_timeout = 0xFFFFFFFF;
            status = OK;
        break;

        case I_SERVICE_ID_C1:
        case I_SERVICE_ID_C2:
            es_pid = I_PID_C;
            *p_trans_id = 0xFFFFFFFF;
            *p_timeout = 0xFFFFFFFF;
            status = OK;
        break;

        default:
            /*Perform enquiries on PMT*/
            status = ExtractDsmStartupParams(service_id,
            es_pid,
            p_trans_id,
            p_timeout, XCGetDecXconnection());
        break;
    }

#else

    /*Perform enquiries on PMT*/
    status = ExtractDsmStartupParams(service_id,
                                     es_pid,
                                     p_trans_id,
                                     p_timeout,
                                     XCGetDecXconnection());

#endif /*DSM_USE_I_PACKAGER*/

    return (status);
}


/****************************************************************************
 *
 *  Function Name : SIENQGetObjCarouselDetails
 *  Description   : Get details on carousel's such as start-up name and DSI transaction ID
 *                  NOTE: For extraction of carousel details from DSI, the function
 *                        SIENQGetSrgAcqParamsFromDsi must have been previosly called.
 *
 *  Input Params  : p_serv_ref
 *                  max_name_len
 *
 *  Output Params : p_dsi_trans_id
 *                  obj_name
 *                  p_obj_name_len
 *  Changes       :
 *  Returns       : OK,
 *                  DSM_FAILED_TO_ACCESS_DATA,
 *
 ******************************************************************************/
STATUS SIENQGetObjCarouselDetails( SERVICE_REF *p_serv_ref,
                                   ULONG *p_dsi_trans_id,
                                   UBYTE *obj_name,
                                   UBYTE *p_obj_name_len,
                                   UBYTE max_name_len)
{
    STATUS status = DSM_FAILED_TO_ACCESS_DATA;

    /*Check if the Carousel details in DSI*/
    /*The name and length globals extracted in prev. call to SIENQGetSrgAcqParamsFromDsi*/
    if(f_start_obj_name_len!= 0)
    {
        memcpy(obj_name, f_start_obj_name, f_start_obj_name_len);
        *p_obj_name_len = f_start_obj_name_len;
        *p_dsi_trans_id = f_start_dsi_trans_id;
        status = OK;
    }
    else
    {
        /*Check if the Carousel details in SDT*/
        status = GetObjCarouselDetails(p_serv_ref, p_dsi_trans_id, obj_name, p_obj_name_len, max_name_len);

        if(status != OK)
        {
            /* ULive01107281 - Suppressing DSMCC default start object notification */
            /* Usually start object of the DSMCC object carousel is notified through DSI / SDT. In that case 
               we will notify application as this as START OBJECT. In case if no start object is mentioned, 
               CORE will notify default object “index.html” as a START OBJECT. 
               Bharti EPG doesn’t want this notification if APP SINALLING is enabled. 
               So to support this from CORE we are avoiding this default object (index.html) notification.
               This will be implemented under FEATURE_CORE_SUPPRESS_DSMCC_DEFAULT_START_OBJECT_NOTIFICATION */

#ifndef FEATURE_CORE_SUPPRESS_DSMCC_DEFAULT_START_OBJECT_NOTIFICATION   
            /*If not in DSI or SDT, then use hardcoded values*/
            memcpy(obj_name, "index.htm", 9);
            *p_obj_name_len = 9;
            *p_dsi_trans_id = 0xFFFFFFFF;
            status = OK;

#endif /* FEATURE_CORE_SUPPRESS_DSMCC_DEFAULT_START_OBJECT_NOTIFICATION */    
        }
    }

    return (status);
}


/*******************************************************************************
 *
 *  Function Name : SIENQGetModBlockNumFromSection
 *  Description   : To get the Block Number from DSMCC section
 *
 *  Parameters    : UBYTE *p_section, USHORT *p_mod_block_num
 *
 *  Changes       : USHORT *p_mod_block_num
 *  Returns       : void
 *
 ******************************************************************************/
void SIENQGetModBlockNumFromSection(UBYTE *p_section, USHORT *p_mod_block_num)
{
    ULONG bits_processed;
    DSMCC_SEC_HDR dsm_sec_hdr = { 0 };
    
    SkipToBlockDataByte(p_section, &bits_processed, &dsm_sec_hdr, p_mod_block_num);
}

/*******************************************************************************
 *
 *  Function Name : SIENQGetDiiSection
 *  Description   : To get the DII section from subtable
 *
 *  Parameters    : USHORT es_pid, USHORT dii_tid_ext,
                    UBYTE **section, USHORT nq_timeout
 *
 *  Changes       : USHORT *p_mod_block_num
 *  Returns       : STATUS
 *
 ******************************************************************************/\
STATUS SIENQGetDiiSection(USHORT es_pid,
                          USHORT dii_tid_ext,
                          UBYTE **section,
                          USHORT nq_timeout)
{
    
    DB_ACCESS_CONTROL access;
    STATUS status;

    status = InitDsmccAccess(&access,
                             section,
                             es_pid,
                             DOWNLOAD_INFO_INDICATION_MSG,
                             dii_tid_ext,
                             nq_timeout);

    CloseTable(&access);
    
    return (status);
}


/****************************************************************************
 *  Function Name : SIENQFindModuleFromDii
 *  Description   : Attempt to retrieve the association tag and module timeout
 *                  from the dii msg for the matched mod_id
 *
 *  Input Params  : module_count
 *                  target_mod
 *
 *  Output Params : p_assoc_tag
 *                  p_timeout
 *                  p_size
 *                  p_version
 *                  p_block_size
 *
 *  Changes       : p_bits_processed
 *  Returns       : OK,
 *                  DSM_MODULE_NOT_FOUND,
 ******************************************************************************/
STATUS SIENQFindModuleFromDii(UBYTE *section,
                              USHORT module_count,
                              USHORT target_mod,
                              ULONG *p_bits_processed,
                              USHORT *p_assoc_tag,
                              ULONG *p_timeout,
                              ULONG *p_size,
                              UBYTE *p_version)
{
    ULONG module_timeout = 0;
    ULONG module_size = 0;
    USHORT module_id = 0;
    UBYTE module_version = 0;
    USHORT tap_use = 0;
    UBYTE tap_count = 0;
    UBYTE module_info_length = 0;
    ULONG local_bits_processed = *p_bits_processed;
    STATUS status = DSM_MODULE_NOT_FOUND;

    /*Search through all module desc loops for matching module*/
    while((module_count != 0) && (status == DSM_MODULE_NOT_FOUND))
    {
        module_id = ULRetrieveShortFromSection(section, &local_bits_processed);
        module_size = ULRetrieveLongFromSection(section, &local_bits_processed);
        module_version = ULRetrieveByteFromSection(section, &local_bits_processed);
        module_info_length = ULRetrieveByteFromSection(section, &local_bits_processed);

        /* If this is the module desc loop we are looking for */
        if(module_id == target_mod)
        {
            /* Extract matching module info */
            module_timeout = ULRetrieveLongFromSection(section, &local_bits_processed);

            local_bits_processed += BITS_BLOCK_TIMEOUT
                                 +  BITS_MIN_BLOCK_TIMEOUT;

            tap_count = ULRetrieveByteFromSection(section, &local_bits_processed);

            /*Search all tap loops for correct 'use' field*/
            while(tap_count != 0)
            {
                local_bits_processed += BITS_TAP_ID;

                tap_use = ULRetrieveShortFromSection(section, &local_bits_processed);

                /*If correct tap loop found, process this tap*/
                if (tap_use == BIOP_OBJECT_USE)
                {
                   /*Module acquisition params found successfully*/
                    *p_assoc_tag = ULRetrieveShortFromSection(section, &local_bits_processed);
                    *p_timeout = module_timeout;
                    *p_size = module_size;
                    *p_version = module_version;

                    status = OK;
                    break;
                }
                else /*Skip over the rest of the tap*/
                {
                    DSMError(DSM_RECOVERABLE_ERROR|SIENQ_TAP_USE_NOT_BIOP_OBJECT_USE);

                    local_bits_processed += BITS_ASSOCIATION_TAG
                                   + BITS_SELECTOR_LENGTH;
                }
                tap_count--;
            }
        }
        else
        {
            /* skip over unmatched module info bytes */
            local_bits_processed += module_info_length * BITS_IN_BYTE;
        }
        module_count--;
    }

    *p_bits_processed = local_bits_processed;

    return status;
}

#ifdef CORE_DSMCC_OPEN_FILTER
/*******************************************************************************
 *
 *  Function Name : SIENQSkipObjContents
 *  Description   : To skip the specified object
 *
 *  Parameters    : DSMCC_OBJECT_REF *p_target_obj_ref, DSM_PARSE_MOD_INFO *p_dsm_parse_mod_info,
                    USHORT nq_timeout
 *
 *  Changes       : DSM_PARSE_MOD_INFO *p_dsm_parse_mod_info
 *  Returns       : STATUS
 *
 ******************************************************************************/\

STATUS SIENQSkipObjContents(DSMCC_OBJECT_REF *p_target_obj_ref,
                            DSM_PARSE_MOD_INFO *p_dsm_parse_mod_info,
                            USHORT nq_timeout)
{
    UBYTE *section;
    DB_ACCESS_CONTROL access;
    STATUS status = DSM_FAILED_TO_ACCESS_DATA;

    if(InitDsmccAccess(&access,
                       &section,
                       p_target_obj_ref->mod_data.es_pid,
                       DOWNLOAD_DATA_BLOCK_MSG,
                       p_target_obj_ref->ior.object_location.module_id,
                       nq_timeout) == OK)
    {
        status = SkipSectionData(&access,
                                 &section,
                                 p_target_obj_ref,
                                 p_dsm_parse_mod_info);
    }

    CloseTable(&access);

    return(status);
}

/****************************************************************************
 *
 *  Function Name : SIENQGetNextObjInfoFromMod
 *  Description   : Attempt to get the next objext from section memory
 *
 *  Input Params  : target_obj_ref
 *                  p_dsm_parse_mod_info
 *                  nq_timeout
 *
 *  Output Params : p_dsm_parse_mod_info
 *  Changes       :
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS SIENQGetNextObjInfoFromMod(DSMCC_OBJECT_REF *p_target_obj_ref,
                                  DSM_PARSE_MOD_INFO *p_dsm_parse_mod_info,
                                  USHORT nq_timeout)
{
    DB_ACCESS_CONTROL access;
    UBYTE *section;
    DSMCC_SEC_HDR dsm_sec_hdr;
    ULONG bits_processed = 0;
    STATUS status = DSM_FAILED_TO_ACCESS_DATA;
    UBYTE *p_next_section = NULL;

    if(InitDsmccAccess(&access,
                       &section,
                       p_target_obj_ref->mod_data.es_pid,
                       DOWNLOAD_DATA_BLOCK_MSG,
                       p_target_obj_ref->ior.object_location.module_id,
                       nq_timeout) == OK)
    {
        if (LocateDsmccSection(&access, p_dsm_parse_mod_info->block_number, &p_next_section) == OK)
        {
            bits_processed = p_dsm_parse_mod_info->bits_processed;
            
            status = LocateObjectInModule(&access,
                                          &p_next_section,
                                          &bits_processed,
                                          &dsm_sec_hdr,
                                          p_target_obj_ref);
        }
    }

    CloseTable(&access);

    return(status);
}


/****************************************************************************
 *
 *  Function Name : SIENQReadObjContents
 *  Description   : Attempt to read object from section memory
 *
 *  Input Params  : target_obj_ref
 *                  num_bytes
 *                  nq_timeout
 *
 *  Output Params : buffer
 *  Changes       :
 *  Returns       : OK,
 *                  DSM_FAILED_TO_ACCESS_DATA,
 *                  DSM_OBJECT_EXHAUSTED
 *
 ******************************************************************************/
STATUS SIENQReadObjContents(DSMCC_OBJECT_REF *p_target_obj_ref,
                            UBYTE *buffer,
                            ULONG buffer_size,
                            DSM_PARSE_MOD_INFO *p_dsm_parse_mod_info,
                            USHORT nq_timeout)
{
    UBYTE *section;
    DB_ACCESS_CONTROL access;
    STATUS status = DSM_FAILED_TO_ACCESS_DATA;

    if(InitDsmccAccess(&access,
                       &section,
                       p_target_obj_ref->mod_data.es_pid,
                       DOWNLOAD_DATA_BLOCK_MSG,
                       p_target_obj_ref->ior.object_location.module_id,
                       nq_timeout) == OK)
    {
        status = ReadSectionData(&access,
                                 &section,
                                 p_target_obj_ref,
                                 p_dsm_parse_mod_info,
                                 buffer,
                                 buffer_size);
    }

    CloseTable(&access);

    return(status);
}

#endif /* CORE_DSMCC_OPEN_FILTER */

