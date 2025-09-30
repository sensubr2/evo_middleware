/*****************************************************************************
*  Copyright (c) 2001  : NDS - News Digital Systems
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  CORE
*  Task/Module Name    :  CA Generic Interface
*  File Name           :  Caapiex.c
*  Author              :  Chris Power
*  Originated          :  23 Dec 2011
*
*  Description         :  API C file for NDS Jupiter N3T009 based CA Module
*                      :
*
******************************************************************************/

/* General includes */
#include <stdio.h>
#include <string.h>
#include "type.h"

/* API includes */
#include "apicagen.h"
#include "apicaprv.h"

/* Intermodule includes */
#include "ucos.h"

/* Intramodule includes */
#include "n3t009.h"
#include "syntypes.h"
#include "caemail.h"
#include "caerr.h"
#include "cautil.h"

/******************************************************************************/
/***********************       E-MAIL      ************************************/
/******************************************************************************/



/*******************************************************************************
 *
 *  Function Name : APICaEmailLockDB
 *  Description   :
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
GCA_STATUS APICaEmailLockDB(void)
{
  GCA_STATUS status;

  status = CaEmailLockDB();

#ifdef CA_DEBUG
  CaInfo("GCA: Info: APICaEmailLockDB()->0x%X", status);
#endif

  return (status);
}

/*******************************************************************************
 *
 *  Function Name : APICaEmailUnlockDB
 *  Description   :
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
GCA_STATUS APICaEmailUnlockDB(void)
{
  GCA_STATUS status;

  status = CaEmailUnlockDB();

#ifdef CA_DEBUG
  CaInfo("GCA: Info: APICaEmailUnlockDB()->0x%X", status);
#endif

  return (status);
}

/*******************************************************************************
 *
 *  Function Name : APICaEmailGetNumMsgs
 *  Description   :
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
GCA_STATUS APICaEmailGetNumMsgs(UBYTE *num_unread_email, UBYTE *total_num_email)
{
  GCA_STATUS status;

  status = CaEmailGetNumMsgs(num_unread_email, total_num_email);

#ifdef CA_DEBUG
  CaInfo("GCA: Info: APICaEmailGetNumMsgs()->0x%X unread = %u, total = %u",
          status,
          *num_unread_email,
          *total_num_email);
#endif

  return (status);
}

/*******************************************************************************
 *
 *  Function Name : APICaEmailGetProperties
 *  Description   :
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
GCA_STATUS APICaEmailGetProperties(UBYTE message_index, CA_EMAIL_RECORD *email_record)
{
  GCA_STATUS status;

  status = CaEmailGetProperties(message_index, email_record);

#ifdef CA_DEBUG
  CaInfo("GCA: Info: APICaEmailGetProperties()->0x%X index = %u, id = %u",
          status,
          message_index,
          email_record->email_id);
#endif

  return (status);
}


/*******************************************************************************
 *
 *  Function Name : APICaEmailGetText
 *  Description   :
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
GCA_STATUS APICaEmailGetText(USHORT email_id, ULONG text_offset, ULONG text_length, UBYTE *email_text)
{
  GCA_STATUS status;

  status = CaEmailGetText(email_id, text_offset, text_length, email_text);

#ifdef CA_DEBUG
  CaInfo("GCA: Info: APICaEmailGetText()->0x%X id = %u",
          status,
          email_id);
#endif

  return (status);
}


/*******************************************************************************
 *
 *  Function Name : APICaEmailDelete
 *  Description   :
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
GCA_STATUS APICaEmailDelete(USHORT email_id)
{
  GCA_STATUS status;

  status = CaEmailDelete(email_id);

#ifdef CA_DEBUG
  CaInfo("GCA: Info: APICaEmailDelete()->0x%X id = %u",
          status,
          email_id);
#endif

  return (status);
}

/*******************************************************************************
 *
 *  Function Name : APICaEmailMarkAsRead
 *  Description   :
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
GCA_STATUS APICaEmailMarkAsRead(USHORT email_id)
{
  GCA_STATUS status;

  status = CaEmailMarkAsRead(email_id);

#ifdef CA_DEBUG
  CaInfo("GCA: Info: APICaEmailMarkAsRead()->0x%X id = %u",
          status,
          email_id);
#endif

  return (status);
}

/*******************************************************************************
 *
 *  Function Name : APICaGetCaApiVersion
 *  Description   : Sets the data pointed to by ca_version to be set to the
 *                : verifier version.  MSB = Version, LSB = revision
 *  Parameters    : ca_version - Pointer to USHORT
 *  Changes       : Data pointed to by ca_version
 *  Returns       : GCA_OK if successful
 *                : GCA_INVALID_PARAMETERS if NULL pointer passed in.
 *
 ******************************************************************************/
GCA_STATUS APICaGetCaApiVersion(USHORT *ca_version)
{
    GCA_STATUS status = GCA_OK;
    if (ca_version)
        status = (GCA_STATUS)CaApi_GetCaApiVersion(ca_version);
    else
        status = GCA_INVALID_PARAMETERS;
    return status;
}

/********************************************************************************
 *
 *  Function Name : APICaDoCaCallBack
 *  Description   : Called by the Application to enable the verifier to trigger a
 *                  callback.
 *
 *  Parameters    : callback_type       Indicates what type of callback to perform
 *                  data_length         Length of the data to be sent in callback
 *                  *data               Pointer to the data to be passed to the SMS during the session
 *
 *  Returns       : GCA_STATUS
 *                  GCA_OK                          On success
 *                  GCA_CALLBACK_NOT_ENABLED        If callback is not enabled
 *                  GCA_CALLBACK_MODULE_BUSY        If callback module is busy
 *                  GCA_ACTION_FAILED               If action is failed
 *
 *******************************************************************************/
GCA_STATUS APICaDoCaCallBack (UBYTE callback_type, LONG data_length, void *data)
{
    GCA_STATUS status;
    static ULONG request_tag = 0;

    status = CaApi_DoCallback(request_tag++, callback_type, data_length, data);
    status = ConvertStatusJupiterToCore(status);

    return status;
}



