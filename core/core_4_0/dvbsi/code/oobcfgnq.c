/*****************************************************************************
*  Copyright (c) 2002  : NDS Ltd
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published, adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :    NDS Core
*  Task/Module Name    :    Database Manager
*  File Name           :    oobcfgnq.c
*  Author              :    Chris Power
*  Originated          :    02-10-02
*
*  Description         :    This file contains DVB-SI style inquiry functions
*                      :    to operate on Out-Of-Band configuration sections.
*
*
******************************************************************************
*
*  Modification History
*  --------------------
*  Issue    Author   Date     Time     Comment
*
*  $Revision:   1.1  $$Author:   dharmendrap  $$Date:   Jul 04 2007 14:44:54  $
*
******************************************************************************/

/*Ansi includes*/
#include <string.h>

/* General includes */
#include "type.h"
#include "xtvtypes.h"

/* API includes */
#include "apitype.h"
#include "apisienq.h"
#include "apixdbg.h"

/* Intermodule includes */
#include "xt_t048.h"
#include "enqutils.h"
#include "database.h"
#include "sienq.h"
#include "si_nq.h"
#include "ucos.h"
#include "oobfilt.h"
#include "oob_nq.h"
#include "oobsisvr.h"
#include "cmi_cmm.h"
#include "ca_core.h"
#include "coredbg.h"

#define LOWER_13_BIT_MASK               (0x1FFF)
#define _12_BIT_LENGTH_MASK             (0x0FFF)

#define GLOBAL_REGION_ID                (0)

#define OFFSET_TO_SECTION_LENGTH        (1)     /* bytes */
#define OFFSET_TO_NONCE_FIELD           (8)     /* bytes */

#define OOB_CFG_NONCE_LENGTH            (40)    /* bits */
#define OOB_CFG_HMAC_LENGTH             (128)   /* bits */
#define OOB_CFG_CRC32_LENGTH            (32)    /* bits */

#define OOB_CFG_EMM_INSTANCE_LENGTH     (6)     /* bytes */

#define NDS_SERVER_NAME_DESCRIPTOR      (0xc4)
#define NDS_CA_DOCSIS_GROUP_DESCRIPTOR  (0xc5)
#define NDS_SI_DOCSIS_GROUP_DESCRIPTOR  (0xc6)
#define NDS_CA_DSG_GROUP_DESCRIPTOR     (0xc8)
#define NDS_CA_DAVIC_GROUP_DESCRIPTOR   (0xc9)
#define NDS_SI_DSG_GROUP_DESCRIPTOR     (0xca)
#define NDS_SI_DAVIC_GROUP_DESCRIPTOR   (0xcb)

extern BOOLEAN CheckHMACHash(UBYTE *data,
                             USHORT length,
                             UBYTE *test_digest,
                             UBYTE *p_key,
                             UBYTE key_length);

extern int OobEmmInit(unsigned short num_of_entries, unsigned char *oob_emm_configuration);

static MEMORY_TAG f_key_tag = NULL;
static UBYTE f_key_length;

/********************************************/
/* API functions                            */
/********************************************/
/*******************************************************************************
 *
 *  Function Name : APISetOobSiHmacKey
 *  Description   : This function is used to set the secret string used for
 *                : the HMAC digest of OOB-SI configuration sections.  This
 *                : fucntion must be called before the application starts
 *
 *  Parameters    : UBYTE *key  - NULL terminated key string
 *
 *  Changes       :
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS APISetOobSiHmacKey(UBYTE *key, UBYTE key_length)
{
    STATUS status = ERROR;
    UBYTE *p_key;

    API_DVBSI_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "APISetOobSiHmacKey", "Called by task :%03lu", CORE_GET_TASK_ID));

    if((key != NULL) && (key_length > 0))
    {
        if(f_key_tag)
        {
            CMIMemoryRelease(&f_key_tag);
            f_key_tag = NULL;
        }

        if(CMIMemoryRequest(&f_key_tag, 0, key_length) == OK)
        {
            if(CMIMemoryLock(f_key_tag, (void**)&p_key) == OK)
            {
                f_key_length = key_length;

                memcpy(p_key, key, key_length);

                status = OK;

                CMIMemoryUnlock(f_key_tag);
            }
            else
            {
                CMIMemoryRelease(&f_key_tag);
            }
        }
    }

    API_DVBSI_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "APISetOobSiHmacKey", "Called by task :%03lu Status = 0x%X", CORE_GET_TASK_ID, status));

    return(status);
}

/********************************************/
/* Configuration Section Parsing Functions. */
/********************************************/
/*******************************************************************************
 *
 *  Function Name : OOB_CFG_GetNonceFieldData
 *  Description   : This function will retrieve a 12 bit length field from a
 *                : data stream
 *
 *  Parameters    : UBYTE *p_section  - pointer to section data
 *                : NDS_TIME *time  - nonce field data time to return as NDS_TIME
 *
 *  Changes       :
 *  Returns       : void
 *
 ******************************************************************************/
void OOB_CFG_GetNonceFieldData(UBYTE *p_section, NDS_TIME *nonce_time)
{
    USHORT bits_processed = OFFSET_TO_NONCE_FIELD * BITS_IN_BYTE;

    nonce_time->mjd = RetrieveShortFromSection(p_section, &bits_processed);
    nonce_time->mutc = BcdTimeToBinary(RetrieveThreeBytesFromSection(p_section, &bits_processed));
}


/*******************************************************************************
 *
 *  Function Name : OOB_CFG_ProcessRegionDescriptors
 *  Description   : This function will run through a region loop parsing
 *                : descriptors and acting on them.
 *
 *  Parameters    : UBYTE *p_section            - pointer to section data
 *                : USHORT *p_bits_processed    - bits processed thus far
 *                : USHORT loop_length          - the length of this region loop.
 *
 *  Changes       :
 *  Returns       : void
 *
 ******************************************************************************/
STATUS OOB_CFG_ProcessRegionDescriptors(UBYTE *p_section, USHORT *p_descriptors)
{
    DESCRIPTOR_HEAD desc;
    STATUS status = OK;
    USHORT bits_processed = OFFSET_TO_SECTION_LENGTH * BITS_IN_BYTE;
    USHORT section_length;
    BOOLEAN server_desc_found = FALSE;
    BOOLEAN ca_desc_found = FALSE;
    BOOLEAN si_desc_found = FALSE;


    section_length = RetrieveShortFromSection(p_section, &bits_processed) & _12_BIT_LENGTH_MASK;
    section_length *= BITS_IN_BYTE;

    /* determine the outer loop length of the section */
    section_length -= (OOB_CFG_HMAC_LENGTH + OOB_CFG_CRC32_LENGTH);

    bits_processed += BITS_IN_SHORT +       /* region id */
                      BITS_IN_BYTE +        /* reserved + version number + current next indicator */
                      BITS_IN_BYTE +        /* section number */
                      BITS_IN_BYTE +        /* last section number */
                      OOB_CFG_NONCE_LENGTH; /* nonce field length */

    while(bits_processed < (OFFSET_TO_SECTION_LENGTH * BITS_IN_BYTE) + section_length)
    {
        ExtractDescriptorHeader(p_section, &bits_processed, &desc);

        switch(desc.tag)
        {
            case NDS_SERVER_NAME_DESCRIPTOR:
            {
                /* extract this descriptor ? */
                if (*p_descriptors & OIG_DESC_MASK)
                {
                    UBYTE protocol;
                    UBYTE timeout;
                    UBYTE retries;

                    if((*oob_server.class->Access)(&oob_server, OOB_SI_DBM_TIMEOUT) == OK)
                    {
                        protocol = RetrieveByteFromSection(p_section, &bits_processed);
                        timeout = RetrieveByteFromSection(p_section, &bits_processed);
                        retries = RetrieveByteFromSection(p_section, &bits_processed);
                        (*oob_server.class->SetServer)(&oob_server, protocol, timeout, retries, &p_section[bits_processed >> BITS_TO_BYTES], (desc.length - 3));
                        (*oob_server.class->Release)(&oob_server);
                    }
                    else
                    {
                        status = ERROR;
                    }

                    server_desc_found = TRUE;
                 }

                bits_processed = desc.end_of_descriptor;
            }
            break;
            case NDS_CA_DOCSIS_GROUP_DESCRIPTOR:
            {
                if (*p_descriptors & CA_IP_DESC_MASK)
                {
                    /* call the verifier interface to configure the OOB EMM task */
                    USHORT cas_id;
                    USHORT emm_bits_processed;
                    USHORT i;
                    UBYTE emm_loop_length;
                    CA_ATTRIBUTE ca_attr;
                    
                    while(bits_processed < desc.end_of_descriptor)
                    {
                        cas_id = RetrieveShortFromSection(p_section, &bits_processed);

                        emm_loop_length = RetrieveByteFromSection(p_section, &bits_processed);

                        if (CA_GetAttribute(CA_CA_SYSTEM_ID, &ca_attr) != NULL)
                        {
                            if(cas_id == ca_attr.ca_system_id)
                            {
                                if((*oob_cfg_ctrl.class->Access)(&oob_cfg_ctrl, 0) != FALSE)
                                {
                                    oob_cfg_ctrl.num_oob_emms = emm_loop_length / OOB_CFG_EMM_INSTANCE_LENGTH;

                                    /* inform the Verifier */
                                    (void)OobEmmInit(oob_cfg_ctrl.num_oob_emms,
                                                     &p_section[bits_processed >> BITS_TO_BYTES]);

                                    /* store the config for access via diagnostics */
                                    if (oob_cfg_ctrl.num_oob_emms > MAX_NUM_EMMS)
                                    {
                                        oob_cfg_ctrl.num_oob_emms = MAX_NUM_EMMS;
                                    }

                                    emm_bits_processed = bits_processed;
                                    
                                    for (i = 0; i < oob_cfg_ctrl.num_oob_emms; i++)
                                    {
                                        oob_cfg_ctrl.oob_emms_config[i].group = RetrieveLongFromSection(p_section, &emm_bits_processed);
                                        oob_cfg_ctrl.oob_emms_config[i].port  = RetrieveShortFromSection(p_section, &emm_bits_processed);
                                    }

                                    (*oob_cfg_ctrl.class->Release)(&oob_cfg_ctrl);
                                }
                                
                            }
                        }
                        bits_processed += (emm_loop_length * BITS_IN_BYTE);
                    }

                    ca_desc_found = TRUE;
                    
                }
                bits_processed = desc.end_of_descriptor;
            }
            break;
            case NDS_SI_DOCSIS_GROUP_DESCRIPTOR:
            {
                if (*p_descriptors & SI_IP_DESC_MASK)
                {                
                    USHORT pid;
                    UBYTE table_id;
                    ULONG group = RetrieveLongFromSection(p_section, &bits_processed);
                    USHORT port = RetrieveShortFromSection(p_section, &bits_processed);

                    while(bits_processed < desc.end_of_descriptor)
                    {
                        pid = RetrieveShortFromSection(p_section, &bits_processed);
                        pid &= LOWER_13_BIT_MASK;
                        table_id = RetrieveByteFromSection(p_section, &bits_processed);

                        (void)(*oob_cfg_ctrl.class->AddOOBTableDescription)(&oob_cfg_ctrl, table_id, pid, group, port);
                    }

                    si_desc_found = TRUE;
                    
                }
                bits_processed = desc.end_of_descriptor;
                    
            }
            break;
            
            default:
                bits_processed = desc.end_of_descriptor;
            break;
        }
    }

    /* update descriptor bits based on what was found */
    if (server_desc_found == TRUE)
    {   
        /* clear bit to indicate we've got the OIGs */
         *p_descriptors &= ~OIG_DESC_MASK;
    }

    if (ca_desc_found == TRUE)
    {
        /* clear bit to indicate we've got the OOB EMM config */
        *p_descriptors &= ~CA_IP_DESC_MASK;
    }

    if (si_desc_found == TRUE)
    {
        /* clear bit to indicate we've got the OOB SI config */
        *p_descriptors &= ~SI_IP_DESC_MASK;
    }                   

    return(status);
}

/*******************************************************************************
 *
 *  Function Name : OOB_CFG_CheckHmacHash
 *  Description   : This function will check the HMAC hash field of the
 *                : configuration section.
 *
 *  Parameters    : UBYTE *p_section  - pointer to section data
 *
 *  Changes       :
 *  Returns       : BOOLEAN
 *
 ******************************************************************************/
BOOLEAN OOB_CFG_CheckHmacHash(UBYTE *p_section)
{
    USHORT bits_processed = (OFFSET_TO_SECTION_LENGTH * BITS_IN_BYTE);
    USHORT section_length;
    BOOLEAN status = FALSE;
    UBYTE *p_key;

    section_length = (RetrieveShortFromSection(p_section, &bits_processed) & _12_BIT_LENGTH_MASK);
    section_length *= BITS_IN_BYTE;

    bits_processed += (section_length - (OOB_CFG_CRC32_LENGTH + OOB_CFG_HMAC_LENGTH));

    if((f_key_tag != NULL) && 
       (CMIMemoryLock(f_key_tag, (void**)&p_key) == OK))
    {
            status = CheckHMACHash(p_section,
                                   (bits_processed >> BITS_TO_BYTES),
                                   &p_section[bits_processed >> BITS_TO_BYTES],
                                   p_key,
                                   f_key_length);

            CMIMemoryUnlock(f_key_tag);
    }

    return(status);
}

/********************************************/
/* On demand schedule interface API         */
/********************************************/

