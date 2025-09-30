/*****************************************************************************
*  Copyright (c) 2001  : NDS - News Digital Systems
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in DigiMedia Vision Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :
*  Task/Module Name    : CASM/Core diags
*  File Name           : ca_diags.c
*  Author              : R Barnes
*  Originated          : 24/06/03
*
*  Description         : The source in this file is used by Core to get
*                      : diagnostic information from the CA wrapper.
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.4  $$Author:   Karthickr  $$Date:   Apr 20 2007 17:56:16  $
*
******************************************************************************/

/* General Includes */
#include "type.h"
#include "ucos.h"

/* API includes */
#include "apicagen.h"

/* Intermodule Includes */
#include "_n3t008.h"
#include "ca_core.h"
#include "ca_diags.h"
#include "n3t009.h"

#define DIAG_NOT_SET    0x0
#define INVALID_CASID   0x0   /* According to TR 101 162 this cas_id is 'reserved' */
#define INVALID_STATE   0xFF

/* 
    Structure to hold attributes which may be requested, but are not stored elsewhere in CASM 
    In the future things may be added or removed from here as required.
*/
typedef struct ca_attribute_data
{
    /* CA */
    ULONG card_id;
    USHORT si_filtering;
    UBYTE card_status;
        
    /* Reportback time and status */
    struct tm last_reportback_time;
    USHORT last_reportback_stat;
} CA_ATTRIBUTE_DATA;

static CA_ATTRIBUTE_DATA casm_attributes = {DIAG_NOT_SET, INVALID_STATE, DIAG_NOT_SET, {0, 0, 0, 0, 0, 0, 0, 0, -1}, INVALID_STATE};

extern USHORT GetCASystemId(void);


/******************************************************************************
 *
 *  Function Name : SetLastReportBackStatus
 *  Description   : Called by the ReturnPath _Connect, _Send, _Receive and
 *                  _Disconnect functions to register their return states during
 *                    callbacks.
 *
 *
 *  Arguments In  : rp_op_type - the return path operation which made the call.
 *                  rp_op_status - the status from the return path operation.
 *  Modifies      : casm_attributes.last_reportback_stat.
 *  Returns       : Nothing.
 *
 ******************************************************************************/

void SetLastReportBackStatus(RETURNPATH_OP_TYPE rp_op_type, CBS_STATUS rp_op_status)
{
	casm_attributes.last_reportback_stat =   CORE_GetReportBackDiagStatus(
													casm_attributes.last_reportback_stat,
													rp_op_type,
													rp_op_status);
}




/*******************************************************************************
 *
 *  Function Name : CA_GetAttribute
 *  Description   : Allows Core to retrieve a number of CA diagnostics
 *
 *  Parameters    : attribute_type - Enum containing code for diagnostic
 *  Changes       : attribute - Union to hold diagnostic data, only valid if 
 *  Returns       : NULL - Data not available, or parameter error
 *                : !NULL - Pointer to original attribute argument, being a union
 *                : it is castable to the desired type.
 *    
 ******************************************************************************/
void *CA_GetAttribute(CA_ATTRIBUTE_TYPE attribute_type, CA_ATTRIBUTE *attribute)
{
    void* return_stat = NULL;
    USHORT cas_id;
    
    if (attribute != NULL)
    {
        /* Retrieve whatever diagnostic is required. */
        switch (attribute_type)
        {
            case CA_CA_SYSTEM_ID:
            {
                cas_id = GetCASystemId();
                if (cas_id != INVALID_CASID)
                {
                    attribute->ca_system_id = cas_id;
                    return_stat = attribute;
                }
                break;
            }
            case CA_SMART_CARD_STATUS:
            {
                if (casm_attributes.card_status != INVALID_STATE)
                {
                    attribute->ca_smart_card_status = casm_attributes.card_status;
                    return_stat = attribute;
                }
                break;
            }
            case CA_SMART_CARD_ID:
            {
                if (casm_attributes.card_id != DIAG_NOT_SET)
                {
                    attribute->ca_smart_card_id = casm_attributes.card_id;
                    return_stat = attribute;
                }
                break;
            }
            case CA_SMART_CARD_ID_WITH_CHECK:
            {
                if (casm_attributes.card_id != DIAG_NOT_SET)
                {
                    attribute->ca_smart_card_id_with_check = GetCheckedCardId(casm_attributes.card_id);
                    return_stat = attribute;
                }
                break;
            }
            case CA_LAST_CALLBACK:
            {
                if (casm_attributes.last_reportback_stat != INVALID_STATE)
                {                
                    attribute->ca_last_callback = casm_attributes.last_reportback_time;
                    return_stat = attribute;
                }
                break;
            }
            case CA_LAST_CALLBACK_STATUS:
            {
                if (casm_attributes.last_reportback_stat != INVALID_STATE)
                {
                    attribute->ca_last_callback_status = casm_attributes.last_reportback_stat;
                    return_stat = attribute;
                }
                break;
            }
            case CA_SI_FILTERING:
            {
                if (casm_attributes.si_filtering != DIAG_NOT_SET)
                {
                    attribute->ca_si_filtering = casm_attributes.si_filtering;
                    return_stat = attribute;
                }
                break;
            }
            case CA_API_VERSION:
            {
                CaApi_GetCaApiVersion(&attribute->ca_api_version);
                return_stat = attribute;
                break;
            }
            case CA_RECEIVER_ID:
            {
	        attribute->ca_receiver_id_info.ca_receiver_id = GetReceiverID();
                attribute->ca_receiver_id_info.ca_receiver_id_check_digit = CalculateCheckDigit(attribute->ca_receiver_id_info.ca_receiver_id);
                return_stat = attribute;
                break;
            }

            /* Add other diagnostic types here as required */
            default:
            {
                break;
            }
        }
    }
   
    return return_stat;
}


/******************************************************************************
 *
 *  Function Name : SetCaDiagnosticAttribute
 *  Description   : Called to set a CA diagnostic attribute
 *
 *  Arguments In  : attr_type - defined in ca_diags.h, the type of attr to set
 *                : attr_data - pointer to data to set which will be interpreted 
 *                : according to attr_type
 *  Modifies      : casm_attributes
 *  Returns       : void
 *    
 ******************************************************************************/
void SetCaDiagnosticAttribute(DIAGNOSTIC_ATTRIBUTE attr_type, TAG attr_data)
{
    switch (attr_type)
    {
        case DIAG_SMART_CARD_ID:
        {
            if (attr_data != NULL)
            {
                casm_attributes.card_id = *((ULONG*)attr_data);
            }
            break;
        }
        case DIAG_SMART_CARD_STATUS:
        {
            if (attr_data != NULL)
            {
                casm_attributes.card_status = *((UBYTE*)attr_data);
            }
            break;
        }
        case DIAG_LAST_CALLBACK:
        {
            CORE_GetLocalTime(&casm_attributes.last_reportback_time);
            break;
        }
        case DIAG_SI_FILTERING:
        {
            if (attr_data != NULL)
            {
                casm_attributes.si_filtering = *((USHORT*)attr_data);
            }
            break;
        }
        default:
        {
            break;
        }
    }
}


/******************************************************************************
 *
 *  Function Name : GetCheckedCardId
 *  Description   : Called to get the 'checked' version of the card ID
 *
 *  Arguments In  : card_id - The non 'checked' version
 *  Modifies      : nothing
 *  Returns       : A Card ID with the check digit prefixed.
 *    
 ******************************************************************************/
ULONG GetCheckedCardId(ULONG card_id)
{
    ULONG card_id_check;
    UBYTE check;
    
    check = CalculateCheckDigit(card_id);
    card_id_check = card_id * 10;
    card_id_check += check;

    return card_id_check;
}

/*******************************************************************************
 *
 *  Function Name : CalculateCheckDigit
 *  Description   : Calculates a check digit required for card_id
 *  Parameters    : Card id
 *  Changes       : Nothing
 *  Returns       : A UBYTE check digit
 *    
 ******************************************************************************/
UBYTE CalculateCheckDigit(ULONG card_id)
{
  int i;
  ULONG digit;
  ULONG odd_sum = 0;
  ULONG even_sum = 0;
  ULONG num = card_id;
  UBYTE ckdig;

  for (i = 1; i < 12; i++) 
  {
    digit = num % 10;
    num = num / 10L;

    if ((i % 2) == 1) 
    {
      digit *= 2;
      if (digit >= 10) 
      {
        digit -= 9;
      }
      odd_sum += digit;
    }
    else 
    {
      even_sum += digit;
    }
  }

  ckdig = (10 - ((even_sum + odd_sum) % 10)) % 10;
  
  return (ckdig);
}




