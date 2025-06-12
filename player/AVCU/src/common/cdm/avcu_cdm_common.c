/*
Copyright (c) NDS Limited 2016

   P R O P R I E T A R Y & C O N F I D E N T I A L

   The copyright of this code and related documentation together with
   any other associated intellectual property rights are vested in
   NDS Limited and may not be used except in accordance with the terms
   of the licence that you have entered into with NDS Limited.
   Use of this material without an express licence from NDS Limited
   shall be an infringement of copyright and any other intellectual
   property rights that may be incorporated with this material.
 */

#include "diag_log.h"

/* AVCU */
#include "avcu_cdm_common.h"

/* AVCU CDM segment ID for DIAG */
extern uint32_t                 gAvcuCdmSegmentId;
#define AVCU_CDM_DIAG_SEG_ID    gAvcuCdmSegmentId

/* Memory returned in pp_buffout to be freed by the caller when status returned is OK */
SYSTEM_STATUS AVCU_CDM_Cvt_Bin2Hex_X(char **pp_buffout, uint8_t* buffin, uint32_t buffin_length, pfnMalloc_T pfnMalloc)
{
    SYSTEM_STATUS               status = AVCU_CDM_API_STATUS_OK;
    uint32_t                    idx = 0U;
    char                        *buffout = NULL;

    DIAG_DECLARE_FUNCTION("AVCU_CDM_Cvt_Bin2Hex");

    if(pp_buffout==NULL)
    {
        AVCU_CDM_DIAG_LOG_ERROR(("pp_buffout cannot be NULL"));
        status = AVCU_CDM_API_STATUS_ERROR;
    }
    else
    {
        if( (buffin_length == 0) || (buffin == NULL) )
        {
            /* Copy "(NULL)" into buffout for null / zero key/kid */

            /* Alloc mem: strlen("(NULL)") is 6, +1 for \0 */
            if(NULL == (buffout = (char *) pfnMalloc(sizeof(char) * 7)) )
            {
                AVCU_CDM_DIAG_LOG_ERROR(("AVCU_CDM_MEM_malloc failed for buffout"));
                status = AVCU_CDM_API_STATUS_ERROR;
            }
            else
            {
                strcpy(buffout, "(NULL)");
            }
        }
        else
        {
            /* Non NULL case */

            /* Alloc mem: 2 bytes per hex char, +1 for '\0' */
            if(NULL == (buffout = (char *) pfnMalloc(sizeof(char) * (buffin_length*2)+1 )))
            {
                AVCU_CDM_DIAG_LOG_ERROR(("AVCU_CDM_MEM_malloc failed for buffout"));
                status = AVCU_CDM_API_STATUS_ERROR;
            }
            else
            {
                for(idx = 0U; idx < (buffin_length - 1); idx++)
                {
                    snprintf(&buffout[2*idx], 3, "%02x", buffin[idx]);
                }
            }
        }
    }

    *pp_buffout = buffout;

    return status;
}

