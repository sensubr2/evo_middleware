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
*  File Name           :  CaEmail.c
*  Author              :  Nicholas Howroyd
*  Originated          :  02 July 2001
*
*  Description         :  Email functionality for NDS Jupiter N3T009 based CA Module
*			           :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*
*	08.01.96 - v1.0		Initial version.
*
*  $Revision:   1.9  $$Author:   DuplockP  $$Date:   Nov 12 2002 10:05:04  $
*
******************************************************************************/

#include <string.h>
#include "type.h"
#include "apicagen.h"
#include "apicaprv.h"
#include "caemail.h"
#include "caerr.h"
#include "caoshndl.h"
#include "cautil.h"
#include "n3t009.h"


static unsigned long f_lock_handle = 0;

#ifdef NEW_EMAIL_CONVEYANCE
static unsigned char f_num_unread = 0;
static unsigned char f_total_num = 0;
#endif /*NEW_EMAIL_CONVEYANCE*/

static void ExtractEmailDetails(UBYTE *payload_ptr, unsigned int bytes_processed);


/*******************************************************************************
 *
 *  Function Name : CaInitEmail
 *  Description   : 
 *
 *  Parameters    : 
 *  Changes       : 
 *  Returns       :
 *    
 ******************************************************************************/
/*void CaInitEmail(void)*/  /*TEMP TEMP TBD*/
void CaInitEmail(void *dummy)
{

#ifdef NEW_EMAIL_CONVEYANCE
  unsigned long lock_handle;

  if(CaApi_LockEmailDB(LOCK_ALL, 0x00000000, &lock_handle) == GCA_OK)
  {
    /*Determine the present Email status*/
    if(CaApi_GetNumEmailMsg(0x00, &f_num_unread, &f_total_num, lock_handle) != GCA_OK)
    {
      CaAssert(CA_EMAIL_JUPITER_GET_NUM_ERROR);        
    }

    CaApi_UnlockEmailDB(lock_handle);
  }
  else
  {
    CaAssert(CA_EMAIL_JUPITER_LOCK_EMAIL_ERROR);
  }
#endif /*NEW_EMAIL_CONVEYANCE*/
  
}

/*******************************************************************************
 *
 *  Function Name : CaEmailLockDB
 *  Description   : 
 *
 *  Parameters    : 
 *  Changes       : 
 *  Returns       :
 *    
 ******************************************************************************/
GCA_STATUS CaEmailLockDB(void)
{
  GCA_STATUS status;

  /*Call to Jupiter to Lock entire E-Mail database. Supply 0 lock_parameter for LOCK_ALL*/
  if((status = CaApi_LockEmailDB(LOCK_ALL, 0x00000000, &f_lock_handle)) != GCA_OK)
  {
    CaAssert(CA_EMAIL_JUPITER_LOCK_EMAIL_ERROR);
    status = ConvertStatusJupiterToCore(status);
  }

  return (status);
}

/*******************************************************************************
 *
 *  Function Name : CaEmailUnlockDB
 *  Description   : 
 *
 *  Parameters    : 
 *  Changes       : 
 *  Returns       :
 *    
 ******************************************************************************/
GCA_STATUS CaEmailUnlockDB(void)
{
  GCA_STATUS status;

  /*Call to Jupiter to UnLock entire E-Mail database*/
  if((status = CaApi_UnlockEmailDB(f_lock_handle)) != GCA_OK)
  {
    CaAssert(CA_EMAIL_JUPITER_UNLOCK_EMAIL_ERROR);
    status = ConvertStatusJupiterToCore(status);
  }

  return (status);
}

/*******************************************************************************
 *
 *  Function Name : CaEmailGetNumMsgs
 *  Description   : 
 *
 *  Parameters    : 
 *  Changes       : 
 *  Returns       :
 *    
 ******************************************************************************/
GCA_STATUS CaEmailGetNumMsgs(UBYTE *num_unread_email, UBYTE *total_num_email)
{
  UBYTE unread_emails[2] = {0};
  UBYTE total_emails[2] = {0}; 
    
  GCA_STATUS status;

  /*Call Jupiter to get the total number of emails and number of unread emails*/
  if((status = CaApi_GetNumEmailMsg(0x00, unread_emails, total_emails, f_lock_handle)) == GCA_OK)
  {
    *num_unread_email = unread_emails[1]; /* l.s.b */
    *total_num_email = total_emails[1]; /* l.s.b */
  }
  else
  {
    CaAssert(CA_EMAIL_JUPITER_GET_NUM_ERROR);
    status = ConvertStatusJupiterToCore(status);
  }

  return (status);
}

/*******************************************************************************
 *
 *  Function Name : CaEmailGetProperties
 *  Description   : 
 *
 *  Parameters    : 
 *  Changes       : 
 *  Returns       :
 *    
 ******************************************************************************/
GCA_STATUS CaEmailGetProperties(UBYTE message_index, CA_EMAIL_RECORD *email_record)
{
  GCA_STATUS status;
  EMAIL_RECORD_DESCRIPTOR email_record_descriptor;
  char record_size = sizeof(EMAIL_RECORD_DESCRIPTOR);

  /*Get the E-Mail properties*/
  if((status = CaApi_GetEmailProperties ( f_lock_handle, 
                                          (int)message_index, 
                                          &record_size, 
                                          (char*)&email_record_descriptor)) == GCA_OK)
  {
    email_record->email_id = GetUShortFromBigEndienDesc(email_record_descriptor.email_id); /*2 bytes long*/
    email_record->deletion_date = ConvertJupiterDateToSecondsSince1970(email_record_descriptor.deletion_date); /*6 bytes long*/
    email_record->transmission_date = ConvertJupiterDateToSecondsSince1970(email_record_descriptor.transmission_date); /*6 bytes long*/
    email_record->total_text_length = GetULongFromBigEndienDesc(email_record_descriptor.total_text_length); /*4 bytes long*/
    email_record->compression_dictionary = email_record_descriptor.compression_dictionary; /*1 byte long*/
    email_record->customer_params = email_record_descriptor.customer_params[0]; /*1 byte long*/
    email_record->parameters = (ULONG)email_record_descriptor.parameters[0] | (ULONG)email_record_descriptor.parameters[1] << 8;
  }
  else
  {
    CaAssert(CA_EMAIL_JUPITER_GET_EMAIL_ERROR);
    status = ConvertStatusJupiterToCore(status);
  }
  
  return (status);
}

/*******************************************************************************
 *
 *  Function Name : CaEmailGetText
 *  Description   : 
 *
 *  Parameters    : 
 *  Changes       : 
 *  Returns       :
 *    
 ******************************************************************************/
GCA_STATUS CaEmailGetText(USHORT email_id, ULONG text_offset, ULONG text_length, UBYTE *email_text)
{
  GCA_STATUS status;

  /*Jupiter call to get the email text. Pass master_pin of 0, shouldnt be needed*/
  if((status = CaApi_GetEmailText(f_lock_handle, 0x00000000, email_id, text_offset, text_length, email_text)) != GCA_OK)
  {
    CaAssert(CA_EMAIL_JUPITER_GET_EMAIL_TEXT_ERROR);
    status = ConvertStatusJupiterToCore(status);
  }

  return (status);
}


/*******************************************************************************
 *
 *  Function Name : CaEmailDelete
 *  Description   : 
 *
 *  Parameters    : 
 *  Changes       : 
 *  Returns       :
 *    
 ******************************************************************************/
GCA_STATUS CaEmailDelete(USHORT email_id)
{
  GCA_STATUS status;

  if((status = CaApi_DeleteEmail(email_id)) != GCA_OK)
  {
    CaAssert(CA_EMAIL_JUPITER_DELETE_EMAIL_ERROR);
    status = ConvertStatusJupiterToCore(status);
  }

  return (status);
}

/*******************************************************************************
 *
 *  Function Name : CaEmailMarkAsRead
 *  Description   : 
 *
 *  Parameters    : 
 *  Changes       : 
 *  Returns       :
 *    
 ******************************************************************************/
GCA_STATUS CaEmailMarkAsRead(USHORT email_id)
{
  GCA_STATUS status;

  if((status = CaApi_MarkEmailAsRead(email_id)) != GCA_OK)
  {
    CaAssert(CA_EMAIL_JUPITER_MARK_AS_READ_ERROR);
    status = ConvertStatusJupiterToCore(status);
  }

  return (status);
}

/******************************************************************************/
/*                     Event Handling                                         */                                                                            
/******************************************************************************/


/*******************************************************************************
 *
 *  Function Name : CaEmailHandleChangeInStatus
 *  Description   : 
 *
 *  Parameters    : 
 *  Changes       : 
 *  Returns       :
 *    
 ******************************************************************************/
void CaEmailHandleChangeInStatus(ULONG payload_length, UBYTE *payload_ptr)
{
  unsigned int bytes_processed = 0;
  UBYTE desc_tag;
  UBYTE desc_len;
    
  do
  {
    /*Extract the descriptor header (this increments bytes_processed)*/
    ExtractDescHeader(payload_ptr, &bytes_processed, &desc_tag, &desc_len);
    
    if(desc_tag == EMAIL_STATUS_DESCRIPTOR_TAG)
    {
      /*Extract email details and send to APP*/
      ExtractEmailDetails(payload_ptr, bytes_processed); 
    }

    /*Point to start of next desc*/
    bytes_processed += desc_len;
  }
  while(bytes_processed < payload_length);
}


/*******************************************************************************
 *
 *  Function Name : ExtractEmailDetails
 *  Description   : Handle event from Jupiter indicating Email update
 *
 *  Parameters    :  payload_ptr
 *                   bytes_processed
 *  Changes       : 
 *  Returns       :
 *    
 ******************************************************************************/
static void ExtractEmailDetails(UBYTE *payload_ptr, unsigned int bytes_processed)
{
#ifdef NEW_EMAIL_CONVEYANCE
  char record_size = sizeof(EMAIL_RECORD_DESCRIPTOR);
  EMAIL_RECORD_DESCRIPTOR email_record_descriptor;
  PL_CA_EMAIL_NEW_EMAIL new_email_payload;
  unsigned long lock_handle;
#endif /*NEW_EMAIL_CONVEYANCE*/
  PL_CA_EMAIL_STATUS status_payload;
  unsigned char num_unread;
  unsigned char total_num;
  
  /*Extract the number of unread emails (2 bytes long)*/
  num_unread = (unsigned char)GetUShortFromBigEndienDesc(&payload_ptr[bytes_processed]);
  bytes_processed +=2;

  /*Extract the total number of emails (2 bytes long)*/
  total_num = (unsigned char)GetUShortFromBigEndienDesc(&payload_ptr[bytes_processed]);
  bytes_processed +=2;

#ifdef NEW_EMAIL_CONVEYANCE
  /*If we have received another email*/
  if(num_unread > f_num_unread)
  {
    /*Get the Email_ID for this new email*/
    /*NOTE: The new Email will always take position 0
            We only ever get one new email at a time*/
    if(CaApi_LockEmailDB(LOCK_ALL, 0x00000000, &lock_handle) == GCA_OK)
    {
      /*Get the E-Mail ID*/
      if(CaApi_GetEmailProperties( lock_handle, 
                                   0x00, 
                                   &record_size, 
                                   (char*)&email_record_descriptor) == GCA_OK)
      {
        /*Notify the APP of the new email*/
        new_email_payload.email_id = GetUShortFromBigEndienDesc(&email_record_descriptor.email_id[0]);

        CaOsEventSendToApp(EV_CA_EMAIL_NEW_EMAIL, &new_email_payload, sizeof(PL_CA_EMAIL_NEW_EMAIL));

#ifdef CA_DEBUG
        CaInfo("GCA: Info: EV_CA_EMAIL_NEW_EMAIL email_id = %u", new_email_payload.email_id);  
#endif
      }
      else
      {
        CaAssert(CA_EMAIL_JUPITER_GET_EMAIL_ERROR);
      }

      CaApi_UnlockEmailDB(lock_handle);
    }
    else
    {
      CaAssert(CA_EMAIL_JUPITER_LOCK_EMAIL_ERROR);
    }
  }

  f_num_unread = num_unread;
  f_total_num = total_num;

#endif /*NEW_EMAIL_CONVEYANCE*/

  status_payload.num_unread_email = num_unread;
  status_payload.total_num_email = total_num;  

#ifdef CA_DEBUG
        CaInfo("GCA: Info: EV_CA_EMAIL_CHANGE_IN_STATUS unread = %u, total = %u", num_unread, total_num);  
#endif

  CaOsEventSendToApp(EV_CA_EMAIL_CHANGE_IN_STATUS, &status_payload, sizeof(PL_CA_EMAIL_STATUS));
}



