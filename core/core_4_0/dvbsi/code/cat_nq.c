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
*  Task/Module Name    : DVBSI: CAT processing
*  File Name           : cat_nq.c
*  Author              : Chris Power
*  Originated          : 27/6/01
*
*  Description         : Functions to process CAT header and descriptors.
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.12  $$Author:   CERQUEIA  $$Date:   Feb 14 2002 11:17:22  $
*
******************************************************************************/

/* General includes */
#include "type.h"    

/* HDI includes */
#include "hditype.h"
#include "hdifront.h"
#include "hdidemux.h"
#include "device.h"

/* API includes */
#include "apitype.h"    
#include "apisvm.h"
#include "apisienq.h"

/* Intermodule includes */
#include "enqutils.h"
#include "database.h"
#include "dvb.h"
#include "ca_core.h"  /* changed from sienq_ca.h bpw */
#include "xt_t048.h"
#include "xconn.h"
#include "sienq.h"
#include "si_nq.h"


static STATUS ProcessCatEmmPid(UBYTE *section, CA *ca_desc);


/*******************************************************************************
 *
 *  Description   : This routine is called by the verifier to get the CA
 *                  descriptor data which appears in the CA MPEG descriptor
 *                  of the CAT.
 *
 *  Parameters    : cas_id
 *                  pointer to ca_descriptor
 *                  structure containing : ca_pid
 *                                          cat_private_data_len 
 *                                          *cat_private_data
 *  Changes       :  pointer to ca_descriptor 
 *                   cat_private_data_len  ( if successful match of descriptor)
 *                   ca_pid
 *  Returns       :  status OK  
 *    
 ******************************************************************************/

/* Anxo. Not used anymore. Now CA-Wrappers do their own processing.

STATUS GetCATDescriptor (USHORT cas_id, CA_DESCRIPTOR *ca_descriptor)
{
    STATUS status;
    DB_ACCESS_CONTROL access;
    UBYTE *section;
    CA ca_desc;

    status = InitTableAccess(&access, &section, CAT, UNUSED_EXTENSION, XCONNECTION_INVALID);
    if (status == OK)
    {
        do
        {
            ca_desc.ca_system_id = cas_id;
            ca_desc.ca_pid = ca_descriptor->ca_pid;
            ca_desc.private_data_bytes = ca_descriptor->cat_private_data;
            ca_desc.private_data_length = ca_descriptor->cat_private_data_len;

            status = ProcessCatEmmPid(section, &ca_desc);

            ca_descriptor->ca_pid = ca_desc.ca_pid;
            ca_descriptor->cat_private_data_len = ca_desc.private_data_length;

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
*/
    
/*******************************************************************************
 *
 *  Function Name : ProcessCatEmmPid
 *  Description   : 
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *    
 ******************************************************************************/
static STATUS ProcessCatEmmPid(UBYTE *section, CA *ca_desc)
{                     
    STATUS status = PID_NOT_PRESENT;
    USHORT bits_processed;
    USHORT end_of_section;
    DESCRIPTOR_HEAD desc;   

    bits_processed = (BITS_TABLE_ID + BITS_SECTION_SYNTAX_IND + BITS_RESERVED_3);  
    end_of_section = RetrieveThreeNibblesFromSection(section, &bits_processed); 
    bits_processed += (BITS_RESERVED_16 + BITS_RESERVED_2 + BITS_VERSION_NUMBER + BITS_CURRENT_NEXT + BITS_SECTION_NUMBER + BITS_LAST_SECTION_NUM);
    end_of_section = ((end_of_section  - LEN_CRC + LEN_SEC_START) * BITS_IN_BYTE);
    while (bits_processed < end_of_section)
    {
        ExtractDescriptorHeader(section,  &bits_processed, &desc);
        if (desc.tag == DT_CA)
        {
            status = ExtractCADescriptor(section, &bits_processed, &desc, ca_desc);
            if (status == OK)
            {
                break;
            }
        }
        bits_processed = desc.end_of_descriptor;
    }
    return (status);
}

