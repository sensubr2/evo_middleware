/*****************************************************************************
*  Copyright (c) 2001       : NDS
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : XTV Core
*  Task/Module Name    : DVBSI: PDT processing functions
*  File Name           : pdt_nq.c
*  Author              : Chris Power
*  Originated          : 27/6/01
*
*  Description         :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.13  $$Author:   dharmendrap  $$Date:   Jul 03 2007 15:15:10  $
*
******************************************************************************/
#include <string.h>

/* General includes */
#include "type.h"
#include "xtvtypes.h"
#include "ucos.h"

/* HDI includes */
#include "device.h"
#include "hditype.h"

/* API includes */
#include "apitype.h"
#include "apisienq.h"
#include "apisvm.h"
#include "apiinit.h"
#include "apicagen.h"
#include "apixdbg.h"
#include "api_cmm.h"
#include "apirtc.h"

/* Intermodule includes */
#include "database.h"
#include "xt_t048.h"
#include "sienq.h"
#include "enqutils.h"
#include "si_nq.h"
#include "dvb.h"
#include "coredbg.h"
#include "rtc.h"
#include "core_cfg.h"
#include "ca_core.h"
#include "oob.h"
#include "cal_sienq.h"
#include "mhcmwif.h"
#include "dbmevent.h"
#include "mem_obj.h"

#include "crcommon.h"
#include "cal_common.h"

#include "nwplbsi.h"
#include "crcommon.h"
#include "xconn.h"
#include "coretask.h"

#ifdef ENABLE_USER_PRIVATE_DATA_SUPPORT

/* #define values */
#define NON_STANDARD_SECTION_HEADER_SIZE            3
#define USER_PRIVATE_DATA_INNER_HEADER              12
#define ISO_LANG_CODE_SIZE                          4

/*--------------------------------------------------------
PDT Section format
Field                               size in bits
----------------------------------------------------
TABLE ID                            8
SECTION_SYNTAX_IND                  1
RESERVED                            3
SECTION LENGTH                      12
ISO LANGUAGE CODE                   32
PDT INNER HEADER                    96
PDT PAYLOAD
...
...
CRC                                    32
----------------------------------------------------------*/

/* extern function declarations */
extern BOOLEAN DerefAndValidateHandle(HANDLE AuxData_Handle, XCONNECTION xconnection);
extern void GetAuxDataSubtableHandle(COMPONENT_TYPE comp_type, HANDLE *handle);

/* static function declarations */
static STATUS GetAuxillaryUserData(HANDLE AuxData_Handle, UBYTE *info_buffer,
                                   USHORT *info_buf_len, XCONNECTION xconnection);
static STATUS ExtractAuxdataHeader(UBYTE *section, ULONG *bits_processed,
                                    NON_STADARD_SECTION_HEADER *aux_header);
static STATUS ExtractAuxdataInnerHeader(UBYTE *section, ULONG *bits_processed,
                                       NON_STADARD_SECTION_HEADER *aux_header);


/* Auxillary private data function definitions */

/*******************************************************************************
 *
 *  Function Name : ExtractAuxdataHeader
 *  Description   : Function to retrive the Auxillary private data Header, Non standard header
 *
 *  Parameters    : UBYTE *section
 *                  ULONG *bits_processed
 *                  NON_STADARD_SECTION_HEADER *aux_header
 *  Changes       : The structure aux_header members are modified.
 *
 *  Returns       : ILLEGAL_PARAMETER
 *                  OK
 *
 ******************************************************************************/
static STATUS ExtractAuxdataHeader (UBYTE *section, ULONG *bits_processed, NON_STADARD_SECTION_HEADER *aux_header)
{
    STATUS status = ILLEGAL_PARAMETER;

    CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "ExtractAuxdataHeader: ",
            "section = 0X%x, bits_processed = 0X%x, aux_header = 0X%x",
            section, bits_processed, aux_header));

    if( (section != NULL) && (bits_processed != NULL) && (aux_header != NULL) )
    {
        /* Extract 3 bytes Non standard private section header */
        aux_header->table_id = RetrieveByteFromSection(section, (USHORT*)bits_processed); /* Extract table id */
        bits_processed[0] += (BITS_SECTION_SYNTAX_IND + BITS_RESERVED_3); 
        aux_header->end_of_section = RetrieveThreeNibblesFromSection(section, (USHORT*)bits_processed); /* Extract end of section */
        status = OK;
    }

    return (status);
}

/*******************************************************************************
 *
 *  Function Name : ExtractAuxdataHeader
 *  Description   : Function to retrive the Auxillary private data Header, Non standard header
 *                  pecific to the auxillary privated data.
 *
 *  Parameters    : UBYTE *section
 *                  ULONG *bits_processed
 *                  NON_STADARD_SECTION_HEADER *aux_header
 *  Changes       : The structure aux_header members are modified.
 *
 *  Returns       : ILLEGAL_PARAMETER
 *                  OK
 *
 ******************************************************************************/
static STATUS ExtractAuxdataInnerHeader (UBYTE *section, ULONG *bits_processed, NON_STADARD_SECTION_HEADER *aux_header)
{
    STATUS status = ILLEGAL_PARAMETER;

    CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "ExtractAuxdataHeader: ",
            "section = 0X%x, bits_processed = 0X%x, aux_header = 0X%x",
            section, bits_processed, aux_header));

    if( (section != NULL) && (bits_processed != NULL) && (aux_header != NULL) )
    {
        /* Extract 12 bytes PDT outer loop + 4 bytes of ISO language code */
        aux_header->end_of_inner_header = (ISO_LANG_CODE_SIZE + USER_PRIVATE_DATA_INNER_HEADER);
        bits_processed[0] += ((aux_header->end_of_inner_header) * BITS_IN_BYTE);
        status = OK;
    }

    return (status);
}


/*******************************************************************************
 *
 *  Function Name : GetAuxillaryData
 *  Description   : Function to retrive the Auxillary private data ,
 *                  for the specific Component type.
 *
 *  Parameters    : AUX_DATA_COMP_TYPE Comp_Type
 *                  UBYTE *info_buffer, USHORT *info_buf_len
 *                  XCONNECTION xconnection
 *  Changes       : info_buffer is filled with private data.
 *
 *  Returns       : ILLEGAL_PARAMETER
 *                  OK
 *
 ******************************************************************************/
STATUS GetAuxillaryData(AUX_DATA_COMP_TYPE Comp_Type,
                        UBYTE *info_buffer, 
                        USHORT *info_buf_len, 
                        XCONNECTION xconnection)
{
    HANDLE AuxData_Handle = NULL;
    STATUS status = ERROR;

    /* Expected for all the parameter validation done in calling function */
    CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "GetAuxillaryData: ",
        "Comp_Type = 0X%x",Comp_Type));

    switch(Comp_Type)
    {
        /* For Radio channel Audio component is currently supported */
        case AUX_CT_AUDIO:
            /* Get the private data handle */
            GetAuxDataSubtableHandle(CT_PRIVATE_DATA, &AuxData_Handle);

            if(AuxData_Handle != NULL)
            {
                status = GetAuxillaryUserData(AuxData_Handle, 
                                              (UBYTE*)info_buffer, 
                                              info_buf_len, 
                                              xconnection);

                CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"GetAuxillaryData: ",
                        "Data retrieval status = 0X%x", status));

                if(status != OK)
                {
                    *info_buf_len = 0;
                }
            }
        break;
        default:
            /* For other Auxillary component data tables, currently not handled */
            CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "GetAuxillaryData :", 
                            "******* ERROR Should not enter case ********"));

            status = INVALID_PARAMETER;
        break;
    }

    return status;
}

/*******************************************************************************
 *
 *  Function Name : GetAuxillaryData
 *  Description   : Parse the auxillary private data and return the payload.
 *                  The parsing the Auxillary payload data is done in engine ,
 *
 *  Parameters    : AUX_DATA_COMP_TYPE Comp_Type
 *                  UBYTE *info_buffer, USHORT *info_buf_len
 *                  XCONNECTION xconnection
 *  Changes       : info_buffer is filled with private data.
 *
 *  Returns       : ILLEGAL_PARAMETER
 *                  OK
 *
 ******************************************************************************/
static STATUS GetAuxillaryUserData(HANDLE AuxData_Handle, 
                                   UBYTE *info_buffer, 
                                   USHORT *info_buf_len, 
                                   XCONNECTION xconnection)
{
    STATUS status = DB_SECTION_UNAVAILABLE;
    UBYTE *AuxDataSection = NULL;
    ULONG Bits_processed = 0;
    USHORT DataCopied = 0;
    USHORT Data2BCopied = 0;
    USHORT TempSize = 0;
    NON_STADARD_SECTION_HEADER aux_header = {0};

    CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "GetAuxillaryUserData: ",
        "AuxData_Handle = 0X%x", AuxData_Handle));

    if(AuxData_Handle)
    {
        if(DerefAndValidateHandle(AuxData_Handle, xconnection) == TRUE)
        {
            AuxDataSection = CORE_LockSISubTable(AuxData_Handle);

            CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "GetAuxillaryUserData: ",
                    "Auxillary Data Section retrived = 0X%x", AuxDataSection));

            if(AuxDataSection != NULL)
            {
                /* Parsing and formatting of payload Data is done in engine */
                while(AuxDataSection != NULL)
                {
                    /* Extract Non standard section header */
                    status = ExtractAuxdataHeader(AuxDataSection, &Bits_processed, &aux_header);

                    /* Extract inner header of 12 bytes and ISO language code */
                    status = ExtractAuxdataInnerHeader(AuxDataSection, &Bits_processed, &aux_header);

                    /* removing the section header length from the section total length, 
                            to get the actual payload data size to be copied */
                    /* Outer loop size + ISO language code + CRC */
                    TempSize = aux_header.end_of_inner_header + LEN_CRC; 

                    /* Calculating the actual payload data to be copied from 
                    section, removing Outer loop and CRC */
                    Data2BCopied = aux_header.end_of_section - TempSize;

                    /* Check for buffer overflow */
                    if((DataCopied + Data2BCopied) >= *info_buf_len)
                    {
                        Data2BCopied = *info_buf_len - DataCopied;
                    }

                    /* Calculating the start point from where the payload data should be copied from Section start */
                    /* Non standard section header + ISO language code + outer loop of 12 bytes */
                    TempSize = NON_STANDARD_SECTION_HEADER_SIZE + aux_header.end_of_inner_header;

                    /* Copy the actual payload data */
                    memcpy(&info_buffer[DataCopied], &AuxDataSection[TempSize], Data2BCopied);

                    /* Update the pointer to actual data copied */
                    DataCopied = DataCopied + Data2BCopied;

                    /* Check if there is space availabel to copy remaining payload data */
                    if (DataCopied >= *info_buf_len) 
                    {
                            status = OK;
                            break;
                    }

                    /* Get the next section */
                    AuxDataSection = CORE_NextSISubTableSection(AuxData_Handle);

                    CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "GetAuxillaryUserData: ",
                        "Get next section AuxDataSection = 0X%x", AuxDataSection));
                }
            }

            /* Unlock the table */
            CORE_UnlockSISubTable(AuxData_Handle);

            /* Update the Total number of bytes copied */
            *info_buf_len = DataCopied;

            CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "GetAuxillaryUserData: ",
                "Data payload copied = %d", *info_buf_len));
        }
    }
    else
    {
        CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "GetAuxillaryUserData: ",
        "INVALID_PARAMETER"));
        status = INVALID_PARAMETER;
    }

    return status;
}
#endif /* ENABLE_USER_PRIVATE_DATA_SUPPORT */

#ifdef REDUNDANT_APIS
/* PDT is not acquired any more from application, this file will be deleted in
the final release of the XTV-Core. ZZZZZZZZZ. Anxo */

static STATUS PrivateDataTableEnquiry(BOOLEAN commence_finish);
static STATUS ExtractPdtHeader(UBYTE *section, USHORT *bits_processed, PDT_HEADER *pdthead);
static STATUS ExtractInnerHeader(UBYTE *section, USHORT *bits_processed, PDT_INNER_HEAD *inner_head);
static STATUS CountOutPDTDesc(UBYTE *section, UBYTE decriptor_tag, USHORT *outer_count);
static STATUS ProcessOuterPDTDesc(UBYTE *section, UBYTE decriptor_tag, USHORT descriptor_number, UBYTE *max_size, UBYTE *descriptor_data, USHORT *outer_count);
static STATUS CountMainPDTloop(UBYTE *section,USHORT *loop_count);
static STATUS ProcessMainPDTDesc(UBYTE *section, USHORT loop_number, INNER_DESC *main_loop, USHORT *loop_count);
static STATUS CountInnerPDTDesc(UBYTE *section, INNER_DESC *inner_descriptor, UBYTE decriptor_tag, USHORT *inner_count);
static STATUS ProcessInnerPDTDesc(UBYTE *section, INNER_DESC *inner_descriptor, UBYTE decriptor_tag, USHORT descriptor_number, UBYTE *max_size, UBYTE *descriptor_data, USHORT *inner_count);
static STATUS MatchInnerDescriptor(INNER_DESC *inner_descriptor, PDT_INNER_HEAD *inner_head);



/*******************************************************************************
 *
 *  Function Name : ExtractPdtHeader
 *  Description   :
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
static STATUS ExtractPdtHeader(UBYTE *section, USHORT *bits_processed, PDT_HEADER *pdthead)
{

    bits_processed[0] += (BITS_TABLE_ID + BITS_SECTION_SYNTAX_IND + BITS_RESERVED_3);
    pdthead->end_of_section = RetrieveThreeNibblesFromSection(section, bits_processed);
    pdthead->tabe_id_extension_1 =  RetrieveShortFromSection(section, bits_processed);
    bits_processed[0] += (BITS_RESERVED_2 + BITS_VERSION_NUMBER + BITS_CURRENT_NEXT + BITS_SECTION_NUMBER + BITS_LAST_SECTION_NUM);
    pdthead->tabe_id_extension_2 =  RetrieveShortFromSection(section, bits_processed);
    pdthead->tabe_id_extension_3 =  RetrieveShortFromSection(section, bits_processed);
    bits_processed[0] += BITS_RESERVED_4;
    pdthead->end_of_outer_loop = RetrieveThreeNibblesFromSection(section, bits_processed);
    pdthead->end_of_section = ((pdthead->end_of_section  - LEN_CRC + LEN_SEC_START) * BITS_IN_BYTE);
    pdthead->end_of_outer_loop = ((pdthead->end_of_outer_loop * BITS_IN_BYTE) + bits_processed[0]);
    return (OK);
}


/*******************************************************************************
 *
 *  Function Name : ExtractInnerHeader
 *  Description   :
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/

static STATUS ExtractInnerHeader(UBYTE *section, USHORT *bits_processed, PDT_INNER_HEAD *inner_head)
{

    inner_head->user_byte_1 = RetrieveByteFromSection(section, bits_processed);
    inner_head->user_byte_2 = RetrieveByteFromSection(section, bits_processed);
    inner_head->user_byte_3 = RetrieveByteFromSection(section, bits_processed);
    inner_head->user_byte_4 = RetrieveByteFromSection(section, bits_processed);
    bits_processed[0] += BITS_RESERVED_4;
    inner_head->descriptor_loop_length = RetrieveThreeNibblesFromSection(section, bits_processed);
    return (OK);
}


/*******************************************************************************
 *
 *  Function Name : APICommencePDTEnquiry
 *  Description   :
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
STATUS APICommencePDTEnquiry(void)
{
    STATUS status;

    API_DVBSI_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "APICommencePDTEnquiry", "Called by task :%03lu", CORE_GET_TASK_ID));

    status = PrivateDataTableEnquiry((BOOLEAN)COMMENCE);
    
    API_DVBSI_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "APICommencePDTEnquiry", "Called by task :%03lu Status = 0x%X", CORE_GET_TASK_ID, status));
        
    return (status);
}



/*******************************************************************************
 *
 *  Function Name : APIFinishPDTEnquiry
 *  Description   :
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
STATUS APIFinishPDTEnquiry(void)
{
    STATUS status;

    API_DVBSI_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "APIFinishPDTEnquiry", "Called by task :%03lu", CORE_GET_TASK_ID));

    status = PrivateDataTableEnquiry((BOOLEAN)FINISH);
    
    API_DVBSI_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "APIFinishPDTEnquiry", "Called by task :%03lu Status = 0x%X", CORE_GET_TASK_ID, status));
    
    return (status);
}


/*******************************************************************************
 *
 *  Function Name : PrivateDataTableEnquiry
 *  Description   :
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
static STATUS PrivateDataTableEnquiry(BOOLEAN commence_finish)
{
    static DB_ACCESS_CONTROL access;
    STATUS status;

    if (commence_finish == COMMENCE)
    {
        /* PDT acquired only in one xconnection. DBM has the number */
        status = OpenTable(&access, PDT, PDT_TIMEOUT, XCONNECTION_INVALID);
    }
    else
    {
        status = CloseTable(&access);
    }
    return (status);
}





/*******************************************************************************
 *
 *  Function Name : APINumOutPDTDesc
 *  Description   :
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
STATUS APINumOutPDTDesc(UBYTE descriptor_tag, USHORT *outer_count)
{
    DB_ACCESS_CONTROL access;
    UBYTE *section;
    STATUS status;

    outer_count[0] = 0;

    API_DVBSI_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "APINumOutPDTDesc", "Called by task :%03lu", CORE_GET_TASK_ID));

    /* PDT acquired only in one xconn, DBM knows the number */
    status = InitTableAccess(&access, &section, PDT, UNUSED_EXTENSION, XCONNECTION_INVALID);

    if (status == OK)
    {
        do
        {
            status = CountOutPDTDesc(section, descriptor_tag, outer_count);
            if (status != OK)
            {
                break;
            }
            status = LocateNextSection(&access, &section);
        } while (status == OK);
        if (status == DB_SECTION_UNAVAILABLE)
        {
            status = OK;
        }
        CloseTable(&access);
    }

    API_DVBSI_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "APINumOutPDTDesc", "Called by task :%03lu Status = 0x%X", CORE_GET_TASK_ID, status));
    
    return (status);
}


/*******************************************************************************
 *
 *  Function Name : APIOuterPDTDesc
 *  Description   :
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
STATUS APIOuterPDTDesc(UBYTE decriptor_tag, USHORT descriptor_number, UBYTE *max_size, UBYTE *descriptor_data)
{
    DB_ACCESS_CONTROL access;
    UBYTE *section;
    STATUS status;
    USHORT outer_count = 0;

    API_DVBSI_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "APIOuterPDTDesc", "Called by task :%03lu", CORE_GET_TASK_ID));

    status = InitTableAccess(&access, &section, PDT, UNUSED_EXTENSION, XCONNECTION_INVALID);

    if (status == OK)
    {
        do
        {
            status = ProcessOuterPDTDesc(section, decriptor_tag, descriptor_number, max_size, descriptor_data, &outer_count);
            if (status == OK)
            {
                break;
            }
            status = LocateNextSection(&access, &section);
        } while (status == OK);
        CloseTable(&access);
    }

    API_DVBSI_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "APIOuterPDTDesc", "Called by task :%03lu Status = 0x%X", CORE_GET_TASK_ID, status));

    return (status);
}


/*******************************************************************************
 *
 *  Function Name : APINumInnerPDTDesc
 *  Description   :
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
STATUS APINumInnerPDTDesc(INNER_DESC *inner_descriptor, UBYTE decriptor_tag, USHORT *inner_count)
{
    DB_ACCESS_CONTROL access;
    UBYTE *section;
    STATUS status;

    inner_count[0] = 0;

    API_DVBSI_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "APINumInnerPDTDesc", "Called by task :%03lu", CORE_GET_TASK_ID));

    status = InitTableAccess(&access, &section, PDT, UNUSED_EXTENSION, XCONNECTION_INVALID);

    if (status == OK)
    {
        do
        {
            status = CountInnerPDTDesc(section, inner_descriptor, decriptor_tag, inner_count);
            if (status != OK)
            {
                break;
            }
            status = LocateNextSection(&access, &section);
        }while (status == OK);
        if (status == DB_SECTION_UNAVAILABLE)
        {
            status = OK;
        }
        CloseTable(&access);
    }

    API_DVBSI_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "APINumInnerPDTDesc", "Called by task :%03lu Status = 0x%X", CORE_GET_TASK_ID, status));
    
    return (status);
}


/*******************************************************************************
 *
 *  Function Name : APIInnerPDTDesc
 *  Description   :
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
STATUS APIInnerPDTDesc(INNER_DESC *inner_descriptor, UBYTE decriptor_tag, USHORT descriptor_number, UBYTE *max_size, UBYTE *descriptor_data)
{
    DB_ACCESS_CONTROL access;
    UBYTE *section;
    STATUS status;
    USHORT inner_count = 0;

    API_DVBSI_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "APIInnerPDTDesc", "Called by task :%03lu", CORE_GET_TASK_ID));

    status = InitTableAccess(&access, &section, PDT, UNUSED_EXTENSION, XCONNECTION_INVALID);

    if (status == OK)
    {
        do
        {
            status = ProcessInnerPDTDesc(section, inner_descriptor, decriptor_tag, descriptor_number, max_size, descriptor_data, &inner_count);
            if (status == OK)
            {
                break;
            }
            status = LocateNextSection(&access, &section);
        } while (status == OK);
        CloseTable(&access);
    }

    API_DVBSI_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "APIInnerPDTDesc", "Called by task :%03lu Status = 0x%X", CORE_GET_TASK_ID, status));
    
    return (status);
}


/*******************************************************************************
 *
 *  Function Name : APINumMainPDTloop
 *  Description   :
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
STATUS APINumMainPDTloop(USHORT *loop_count)
{
    DB_ACCESS_CONTROL access;
    UBYTE *section;
    STATUS status;

    loop_count[0] = 0;

    API_DVBSI_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "APINumMainPDTloop", "Called by task :%03lu", CORE_GET_TASK_ID));

    status = InitTableAccess(&access, &section, PDT, UNUSED_EXTENSION, XCONNECTION_INVALID);

    if (status == OK)
    {
        do
        {
            status = CountMainPDTloop(section, loop_count);
            if (status != OK)
            {
                break;
            }
            status = LocateNextSection(&access, &section);
        } while (status == OK);
        if (status == DB_SECTION_UNAVAILABLE)
        {
            status = OK;
        }
        CloseTable(&access);
    }

    API_DVBSI_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "APINumMainPDTloop", "Called by task :%03lu Status = 0x%X", CORE_GET_TASK_ID, status));

    return (status);
}


/*******************************************************************************
 *
 *  Function Name : APIMainPDTDesc
 *  Description   :
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
STATUS APIMainPDTDesc(USHORT loop_number, INNER_DESC *main_loop)
{
    DB_ACCESS_CONTROL access;
    UBYTE *section;
    STATUS status;
    USHORT loop_count = 0;

    API_DVBSI_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "APIMainPDTDesc", "Called by task :%03lu", CORE_GET_TASK_ID));

    status = InitTableAccess(&access, &section, PDT, UNUSED_EXTENSION, XCONNECTION_INVALID);

    if (status == OK)
    {
        do
        {
            status = ProcessMainPDTDesc(section, loop_number, main_loop, &loop_count);
            if (status == OK)
            {
                break;
            }
            status = LocateNextSection(&access, &section);
        } while (status == OK);
        CloseTable(&access);
    }

    API_DVBSI_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "APIMainPDTDesc", "Called by task :%03lu Status = 0x%X", CORE_GET_TASK_ID, status));

    return (status);
}




/*******************************************************************************
 *
 *  Function Name : CountOutPDTDesc
 *  Description   :
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
static STATUS CountOutPDTDesc(UBYTE *section, UBYTE descriptor_tag, USHORT *outer_count)
{
    STATUS status;
    USHORT bits_processed = 0;
    PDT_HEADER pdt_head;
    DESCRIPTOR_HEAD desc;

    status = ExtractPdtHeader(section, &bits_processed, &pdt_head);
    if (status == OK)
    {
        while (bits_processed < pdt_head.end_of_outer_loop)
        {
            ExtractDescriptorHeader(section, &bits_processed, &desc);
            if (desc.tag == descriptor_tag)
            {
                outer_count[0] += 1;
            }
            bits_processed = desc.end_of_descriptor;
        }
    }
    return (status);
}



/*******************************************************************************
 *
 *  Function Name : ProcessOuterPDTDesc
 *  Description   :
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
static STATUS ProcessOuterPDTDesc(UBYTE *section, UBYTE descriptor_tag, USHORT descriptor_number, UBYTE *max_size, UBYTE *descriptor_data, USHORT *outer_count)
{
    STATUS status;
    USHORT bits_processed = 0;
    PDT_HEADER pdt_head;
    DESCRIPTOR_HEAD desc;

    status = ExtractPdtHeader(section, &bits_processed, &pdt_head);
    if (status == OK)
    {
        status = NOT_AVAILABLE;
        while (bits_processed < pdt_head.end_of_outer_loop)
        {
            ExtractDescriptorHeader(section, &bits_processed, &desc);
            if (desc.tag == descriptor_tag)
            {
                if (descriptor_number == outer_count[0])
                {
                    if (max_size[0] > desc.length)
                    {
                        max_size[0] = desc.length;
                    }
                    memcpy(descriptor_data, &section[bits_processed >> BITS_TO_BYTES], max_size[0]);
                    status = OK;
                    break;
                }
                outer_count[0] += 1;
            }
            bits_processed = desc.end_of_descriptor;
        }
    }
    return (status);
}



/*******************************************************************************
 *
 *  Function Name : CountMainPDTloop
 *  Description   :
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
static STATUS CountMainPDTloop(UBYTE *section, USHORT *loop_count)
{
    STATUS status;
    USHORT bits_processed = 0;
    PDT_HEADER pdt_head;
    PDT_INNER_HEAD inner_head;

    status = ExtractPdtHeader(section, &bits_processed, &pdt_head);
    if (status == OK)
    {
        bits_processed = pdt_head.end_of_outer_loop;
        while (bits_processed < pdt_head.end_of_section)
        {
            status = ExtractInnerHeader(section, &bits_processed, &inner_head);
            if (status != OK)
            {
                break;
            }
            loop_count[0] += 1;
            bits_processed += (inner_head.descriptor_loop_length * BITS_IN_BYTE);
        }
    }
    return (status);
}




/*******************************************************************************
 *
 *  Function Name : ProcessMainPDTDesc
 *  Description   :
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
static STATUS ProcessMainPDTDesc(UBYTE *section, USHORT loop_number, INNER_DESC *main_loop, USHORT *loop_count)
{
    STATUS status;
    USHORT bits_processed = 0;
    PDT_HEADER pdt_head;
    PDT_INNER_HEAD inner_head;

    status = ExtractPdtHeader(section, &bits_processed, &pdt_head);
    if (status == OK)
    {
        bits_processed = pdt_head.end_of_outer_loop;
        status = NOT_AVAILABLE;
        while (bits_processed < pdt_head.end_of_section)
        {
            if (loop_number == loop_count[0])
            {
                main_loop->user_byte_1 = RetrieveByteFromSection(section, &bits_processed);
                main_loop->user_byte_2 = RetrieveByteFromSection(section, &bits_processed);
                main_loop->user_byte_3 = RetrieveByteFromSection(section, &bits_processed);
                main_loop->user_byte_4 = RetrieveByteFromSection(section, &bits_processed);
                main_loop->user_byte_mask = USER_BYTES_ALL;
                status = OK;
                break;
            }
            ExtractInnerHeader(section, &bits_processed, &inner_head);
            bits_processed += (inner_head.descriptor_loop_length * BITS_IN_BYTE);
            loop_count[0] += 1;
        }
    }
    return (status);
}



/*******************************************************************************
 *
 *  Function Name : CountInnerPDTDesc
 *  Description   :
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
static STATUS CountInnerPDTDesc(UBYTE *section, INNER_DESC *inner_descriptor, UBYTE descriptor_tag, USHORT *inner_count)
{
    STATUS status;
    USHORT bits_processed = 0;
    PDT_HEADER pdt_head;
    PDT_INNER_HEAD inner_head;
    DESCRIPTOR_HEAD desc;

    status = ExtractPdtHeader(section, &bits_processed, &pdt_head);
    if (status == OK)
    {
        bits_processed = pdt_head.end_of_outer_loop;
        while (bits_processed < pdt_head.end_of_section)
        {
            status = ExtractInnerHeader(section, &bits_processed, &inner_head);
            if (status != OK)
            {
                break;
            }
            if (MatchInnerDescriptor(inner_descriptor, &inner_head) == OK)
            {
                inner_head.descriptor_loop_length = ((inner_head.descriptor_loop_length * BITS_IN_BYTE) + bits_processed);
                while (bits_processed < inner_head.descriptor_loop_length)
                {
                    ExtractDescriptorHeader(section, &bits_processed, &desc);
                    if (desc.tag == descriptor_tag)
                    {
                        inner_count[0] += 1;
                    }
                    bits_processed = desc.end_of_descriptor;
                }
            }
            else
            {
                bits_processed += (inner_head.descriptor_loop_length * BITS_IN_BYTE);
            }
        }
    }
    return (status);
}




/*******************************************************************************
 *
 *  Function Name : ProcessInnerPDTDesc
 *  Description   :
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
static STATUS ProcessInnerPDTDesc(UBYTE *section, INNER_DESC *inner_descriptor, UBYTE descriptor_tag, USHORT descriptor_number, UBYTE *max_size, UBYTE *descriptor_data, USHORT *inner_count)
{
    STATUS status;
    USHORT bits_processed = 0;
    PDT_HEADER pdt_head;
    PDT_INNER_HEAD inner_head;
    DESCRIPTOR_HEAD desc;

    status = ExtractPdtHeader(section, &bits_processed, &pdt_head);
    if (status == OK)
    {
        bits_processed = pdt_head.end_of_outer_loop;
        status = NOT_AVAILABLE;
        while ((bits_processed < pdt_head.end_of_section) && (status != OK))
        {
            status = ExtractInnerHeader(section, &bits_processed, &inner_head);
            if (status != OK)
            {
                break;
            }
            status = NOT_AVAILABLE;
            if (MatchInnerDescriptor(inner_descriptor, &inner_head) == OK)
            {
                inner_head.descriptor_loop_length = ((inner_head.descriptor_loop_length * BITS_IN_BYTE) + bits_processed);
                while (bits_processed < inner_head.descriptor_loop_length)
                {
                    ExtractDescriptorHeader(section, &bits_processed, &desc);
                    if (desc.tag == descriptor_tag)
                    {
                        if (descriptor_number == inner_count[0])
                        {
                            if (max_size[0] > desc.length)
                            {
                                max_size[0] = desc.length;
                            }
                            memcpy(descriptor_data, &section[bits_processed >> BITS_TO_BYTES], max_size[0]);
                            status = OK;
                            break;
                        }
                        inner_count[0] += 1;
                    }
                    bits_processed = desc.end_of_descriptor;
                }
            }
            else
            {
                bits_processed += (inner_head.descriptor_loop_length * BITS_IN_BYTE);
            }
        }
    }
    return (status);
}



/*******************************************************************************
 *
 *  Function Name : MatchInnerDescriptor
 *  Description   :
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
static STATUS MatchInnerDescriptor(INNER_DESC *inner_descriptor, PDT_INNER_HEAD *inner_head)
{
    STATUS status = OK;

    /*lint -e616 */
    switch (inner_descriptor->user_byte_mask)
    {
        case USER_BYTES_ALL:
            if (inner_descriptor->user_byte_4 != inner_head->user_byte_4)
            {
                status |= PDT_NOT_MATCHED_4;
            }
        case USER_BYTES_1_2_3:
            if (inner_descriptor->user_byte_3 != inner_head->user_byte_3)
            {
                status |= PDT_NOT_MATCHED_3;
            }
        case USER_BYTES_1_2:
            if (inner_descriptor->user_byte_2 != inner_head->user_byte_2)
            {
                status |= PDT_NOT_MATCHED_2;
            }
        case USER_BYTES_1:
            if (inner_descriptor->user_byte_1 != inner_head->user_byte_1)
            {
                status |= PDT_NOT_MATCHED_1;
            }
        case USER_BYTES_NONE:
            status |= OK;
            break;
        default:
            status = ERROR;
            break;
    }
    /*lint +e616 */
    return (status);
}



#endif /* REDUNDANT_APIS */

/* just to have the file not empty */
char must_be_deleted = 0;

