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
*  Task/Module Name    : DVBSI: PAT processing
*  File Name           : PAT_NQ.c
*  Author              : Chris Power
*  Originated          : 27/6/01
*
*  Description         : PAT processing functions.
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.6  $$Author:   dharmendrap  $$Date:   Jul 03 2007 15:15:10  $
*
******************************************************************************/

/* ANSI includes */
#include <string.h>

/* General includes */
#include "type.h"
#include "xtvtypes.h"

/* API includes */
#include "apitype.h"
#include "apisienq.h"
#include "apiinit.h"

/* Intermodule includes */
#include "enqutils.h"
#include "database.h"
#include "dvb.h"
#include "xt_t048.h"
#include "sienq.h"
#include "si_nq.h"
#include "core_cfg.h"

static STATUS ProcessServicePmt(UBYTE *section,  USHORT service_id, USHORT *pid);
static STATUS ExtractPatHeader(UBYTE *section, USHORT *bits_processed, PAT_HEADER *pathead);
/*******************************************************************************
 *
 *  Function Name : ExtractPatHeader
 *  Description   :
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
static STATUS ExtractPatHeader(UBYTE *section, USHORT *bits_processed, PAT_HEADER *pathead)
{

    bits_processed[0] += (BITS_TABLE_ID + BITS_SECTION_SYNTAX_IND + BITS_RESERVED_3);
    pathead->end_of_section = RetrieveThreeNibblesFromSection(section, bits_processed);
    pathead->transport_stream_id =  RetrieveShortFromSection(section, bits_processed);
    bits_processed[0] += (BITS_RESERVED_2 + BITS_VERSION_NUMBER + BITS_CURRENT_NEXT + BITS_SECTION_NUMBER + BITS_LAST_SECTION_NUM);
    pathead->end_of_section = ((pathead->end_of_section  - LEN_CRC + LEN_SEC_START) * BITS_IN_BYTE);
    return (OK);
}


/*******************************************************************************
 *
 *  Function Name : ExtractServicePmtPID
 *  Description   :
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
STATUS ExtractServicePmtPID(USHORT service_id, USHORT *pid, XCONNECTION xconnection)
{
    STATUS status = PID_NOT_PRESENT;
    UBYTE *section;
    DB_ACCESS_CONTROL access;

    status = InitTableAccess(&access, &section, PAT, UNUSED_EXTENSION, xconnection);
    if (status == OK)
    {
        do
        {
            status = ProcessServicePmt(section, service_id, pid);
            if (status == OK)
            {
                break;
            }
            status = LocateNextSection(&access, &section);
        } while (status == OK);
        CloseTable(&access);
    }
    return (status);
}



/*******************************************************************************
 *
 *  Function Name : ProcessServicePmt
 *  Description   :
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
static STATUS ProcessServicePmt(UBYTE *section, USHORT service_id, USHORT *pid)
{
    STATUS status = PID_NOT_PRESENT;
    USHORT bits_processed = 0;
    PAT_HEADER pathead;
    USHORT service_id_from_section = 0;

    ExtractPatHeader(section, &bits_processed, &pathead);

    while (bits_processed < pathead.end_of_section)
    {
        service_id_from_section = RetrieveShortFromSection(section, &bits_processed);

      /* 1. In VOD2, OIG does not associate any service reference with a VOD asset,
           and the content is a SPTS, which doesn't require any filtering parameters.
           So, this default event reference values are used by middleware to take the
           first service in the PAT for a VOD stream.
         2. NIT special case: As per the dvb spec, the network_PID value when present,
           shall be found in PAT under the reserved program_number 0x0000. Hence we
           need to consider this condition as well for VOD.
        */
        if ((service_id == service_id_from_section) 
            || ((IP_VOD_DEFAULT_SERVICE_ID == service_id) && (service_id_from_section != 0x0000)))
        {
            bits_processed += BITS_RESERVED_3;
            pid[0] = RetrieveShortBitsFromSection(section, &bits_processed, BITS_PID);
            status = OK;
            break;
        }

        bits_processed += (BITS_RESERVED_3 + BITS_PID);
    }


    return (status);
}

/*CQ 894170*/
/*******************************************************************************
 *
 *  Function Name : CheckTSIDMismatch
 *  Description   : Checks if the TSID in pat matches  with the service TSID. In case, it doesnot,
 *                      notify the application of the TSID mismatch.
 *  Parameters    : IN  xconnection, service reference
 *  Changes       : NONE
 *  Returns       : TRUE: if mismatch found , FALSE otherwise
 *
 ******************************************************************************/
BOOLEAN CheckTSIDMismatch(XCONNECTION xconnection, SERVICE_REF *service_ref)
{    
    BOOLEAN mismatch = FALSE;
    
#ifdef MFN_SCAN

    USHORT third_party_network_id;
    ULONG tsid_in_pat = 0;
    
    /* Get TS ID from PAT Header */
    if(OK == GetTsIdFromXconnection(xconnection, &tsid_in_pat))
    {
        /* If TS ID in pat header is not matching for the requested TS ID,
        notify to App from here */
        if(tsid_in_pat != service_ref->transport_stream_id)
        {  
            /*CQ 875881: Option in the Technical Problem pop up to initiate MFN Scan is not displayed on PAT TS ID mismatch*/
            /*If Engine has not registered for third party network id, we do not need to check network id*/
            if(((OK == GetThirdPartyNetworkID(&third_party_network_id)) 
                && (third_party_network_id != service_ref->original_network_id))
                ||(NOT_OK == GetThirdPartyNetworkID(&third_party_network_id)))
            /*This is done only for MFN home network channels and not for
            third party channels */
            {
                /*Dont schedule the PMT further and show some other channel :(*/
                NotifyMismatchedTS(xconnection);
                mismatch = TRUE;
            }
        }
    }
#endif
 
    return mismatch;
}


/*******************************************************************************
 *
 *  Function Name : GetTsIdFromXconnection
 *  Description   : obtain the ts id of a stream of a particaular xconnection
 *
 *  Parameters    : IN  xconnection
                    IN/OUT *ts_id
 *  Changes       : ts_id
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS GetTsIdFromXconnection(XCONNECTION xconnection,ULONG *ts_id)
{

    STATUS status = NOT_OK;
    UBYTE *section = NULL;
    PAT_HEADER pathead = {0};
    USHORT bits_processed = 0;
    DB_ACCESS_CONTROL access = {0};


    if((status = InitTableAccess(&access,
                                         &section,
                                         PAT,
                                         UNUSED_EXTENSION,
                                         xconnection)) == OK)
    {
        ExtractPatHeader(section, &bits_processed, &pathead);

         /*Now get the TS Id from this pathead.*/
        *ts_id = pathead.transport_stream_id;

        /* Called as InitTableAccess is successful */
        CloseTable(&access);
        status = OK;

    }

    return status;
}

