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
*  File Name           :  CaMsg.c
*  Author              :  Nicholas Howroyd
*  Originated          :  02 July 2001
*
*  Description         :  Message functionality for NDS Jupiter N3T009 based 
*                         CA Module
*                      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*
*    08.01.96 - v1.0        Initial version.
*
*  $Revision:   1.3  $$Author:   DuplockP  $$Date:   Jul 19 2002 11:57:34  $
*
******************************************************************************/

/* Ansi Includes */
#include <string.h>

/* General Includes */
#include "type.h"
#include "ucos.h"

/* API includes */
#include "apicagen.h"
#include "apicaprv.h"
#ifdef ENABLE_VGC_CA_OSD_INFO
#include "vgc_api.h"
#endif
/* Intermodule Includes */
#include "_n3t008.h"
#include "n3t009.h"
#include "ca_core.h"
#include "caerr.h"
#include "caoshndl.h"
#include "can3app.h"
#include "camsg.h"
#include "cautil.h"

/*extern void* GetXConnection(void);*//*TBD*/


static void ExtractDisplayMsgParams(UBYTE *payload_ptr, unsigned int bytes_processed);
static void ExtractExtendedDisplayMsgParams(UBYTE *payload_ptr, unsigned int bytes_processed,ULONG desc_len);
static GCA_STATUS StoreOsdMsg(ULONG msg_handle, UBYTE *msg_text, ULONG msg_length);
static GCA_STATUS DeleteOsdMsg(ULONG msg_handle);
static GCA_STATUS LockOsdMsg(ULONG msg_handle, UBYTE **msg_text, ULONG *msg_length);
static GCA_STATUS UnlockOsdMsg(ULONG msg_handle);
static GCA_STATUS FindUnusedOsdSlot(int *indx);
static GCA_STATUS FindOsdSlot(ULONG msg_handle, int *indx);

static OSD_MESSAGE f_osd_slot[CA_MAX_OSD_SLOTS];

#ifdef DISPLAY_CLEAR_MODE_OSD
struct osd_msg_state current_osd_msg;
#endif

/*******************************************************************************
 *
 *  Function Name : CaInitMessage
 *  Description   : 
 *
 *  Parameters    : 
 *  Changes       : 
 *  Returns       :
 *    
 ******************************************************************************/
void CaInitMessage(void)
{
  memset(&f_osd_slot[0], 0x00, sizeof(f_osd_slot));
}

/*******************************************************************************
 *
 *  Function Name : CaMessageGetText
 *  Description   : 
 *
 *  Parameters    : 
 *  Changes       : 
 *  Returns       :
 *    
 ******************************************************************************/
GCA_STATUS CaMessageGetText(ULONG msg_handle, CA_DATA *msg_data)
{
  GCA_STATUS status;
  UBYTE *msg_store;
  ULONG msg_length;

  if((status = LockOsdMsg(msg_handle, &msg_store, &msg_length)) == GCA_OK)
  {
#ifdef SAFEC_LIB_SUPPORT
    memset_s(msg_data->buffer, msg_data->buffer_length, 0 ,msg_data->buffer_length);
#else
    memset(msg_data->buffer, 0 ,msg_data->buffer_length);
#endif

    if(msg_data->buffer_length > msg_length)
    {
#ifdef SAFEC_LIB_SUPPORT
      memcpy_s(&msg_data->buffer[0], msg_data->buffer_length, msg_store, msg_length);
#else
      memcpy(&msg_data->buffer[0], msg_store, msg_length);
#endif

      msg_data->data_length = msg_length;
      /*Delete the message from dynamic memory*/
      DeleteOsdMsg(msg_handle);
    }
    else if(msg_data->buffer_length <= msg_length)
    {
#ifdef SAFEC_LIB_SUPPORT
      memcpy_s(&msg_data->buffer[0], msg_data->buffer_length, msg_store, (msg_data->buffer_length-1));
#else
      memcpy(&msg_data->buffer[0], msg_store, (msg_data->buffer_length-1));
#endif

      msg_data->data_length = msg_data->buffer_length-1;

      /*Delete the message from dynamic memory*/
      DeleteOsdMsg(msg_handle);
    }
    else
    {
      CaAssert(CA_MSG_BUFFER_ERROR);
      UnlockOsdMsg(msg_handle);
      msg_data->data_length = 0;
      status = GCA_UNSPECIFIED;
    }
  }
  
  return (status);
}

/*******************************************************************************
 *
 *  Function Name : CaMessageCancel
 *  Description   : 
 *
 *  Parameters    : 
 *  Changes       : 
 *  Returns       :
 *    
 ******************************************************************************/
GCA_STATUS CaMessageCancel(ULONG message_handle)
{
  GCA_STATUS status;

  status = CaApi_CancelMessage(message_handle);
  status = ConvertStatusJupiterToCore(status);

  /*Delete any dynamic memory that was used to store this msg*/
  DeleteOsdMsg(message_handle);
    
  return (status);
}


/*******************************************************************************
 *
 *  Function Name : CaMsgHandleDisplayMsg
 *  Description   : Handle the CA_EV_DISPLAY_MSG from Jupiter
 *
 *  Parameters    : 
 *  Changes       : 
 *  Returns       :
 *    
 ******************************************************************************/
void CaMsgHandleDisplayMsg(ULONG payload_length, UBYTE *payload_ptr)
{
  unsigned int bytes_processed = 0;
  UBYTE desc_tag;
  ULONG desc_len;

  do
  {
    /*Extract the descriptor header (this increments bytes_processed)*/
    ExtractExtendedDescHeader(payload_ptr, &bytes_processed, &desc_tag, &desc_len);

    if(desc_tag == OSD_MSG_DESCRIPTOR_TAG)
    {
        if(desc_len <= CA_MSG_STD_TEXT_MAX_SIZE)
            ExtractDisplayMsgParams(payload_ptr, bytes_processed);
        else
            ExtractExtendedDisplayMsgParams(payload_ptr,bytes_processed,desc_len);
    }
    /*Point to start of next desc*/
    bytes_processed += desc_len;
  }
  while(bytes_processed < payload_length);
}

/*******************************************************************************
 *
 *  Function Name : ExtractDisplayMsgParams
 *  Description   : 
 *  Parameters    : 
 *  Changes       : 
 *  Returns       :
 *    
 ******************************************************************************/
static void ExtractDisplayMsgParams(UBYTE *payload_ptr, unsigned int bytes_processed)
{
  PL_CA_OSD_MSG app_payload;
  GCA_STATUS status = NOT_OK;

  /*Get the message number (1 byte long)*/
  app_payload.msg_number = payload_ptr[bytes_processed];
  bytes_processed ++;

  /*Skip the message language (1 byte long)*/
  bytes_processed ++;

  /*Get the msg handle (4 bytes long)*/
  app_payload.msg_handle = GetULongFromBigEndienDesc(&payload_ptr[bytes_processed]);
  bytes_processed += 4;

  /*Get the text length (1 byte long)*/
  app_payload.msg_text_length = payload_ptr[bytes_processed];
  bytes_processed ++;

  /*app_payload.extra_info = GetXConnection();*/ /*TBD*/
  app_payload.extra_info = CA_XCONNECTION_INVALID;

  /*If the message is with this event*/
  if((app_payload.msg_number == CA_OSD_TEXT_PRESENT) ||
    (app_payload.msg_number == CA_MSG_SCROLLING_TEXT_OSD))
  {
    status = StoreOsdMsg(app_payload.msg_handle, &payload_ptr[bytes_processed], (ULONG)app_payload.msg_text_length);
  }
  else 
  {
    status = GCA_OK;
    app_payload.msg_text_length = 0;
    app_payload.msg_handle = 0;
  }

  if(status == GCA_OK)
  {
    /*Send the APP the ca api version event*/
    CaOsEventSendToApp(EV_CA_MSG_DISPLAY, &app_payload, sizeof(PL_CA_OSD_MSG));
    
#ifdef DISPLAY_CLEAR_MODE_OSD
    current_osd_msg.number = app_payload.msg_number;
    if (app_payload.msg_number == CLEAR_OSD_AREA) /* clear message OSD */
    {
        if (current_osd_msg.clear_mode_status)
        {
            /* replace clear OSD area msg number to CA OSD 8 */
            app_payload.msg_number = CLEAR_MODE_OSD_NUM;
            CaOsEventSendToApp(EV_CA_MSG_DISPLAY, &app_payload, sizeof(PL_CA_OSD_MSG));
        }
    }
#endif

#ifdef CA_DEBUG
    CaInfo("GCA: Info: EV_CA_MSG_DISPLAY handle = 0x%X number = 0x%X",  app_payload.msg_handle, app_payload.msg_number);  
#endif
  }
}

static void ExtractExtendedDisplayMsgParams(UBYTE *payload_ptr, unsigned int bytes_processed, ULONG desc_len)
{
  PL_CA_OSD_MSG app_payload;
  GCA_STATUS status = NOT_OK;

  /*Get the message number (1 byte long)*/
  app_payload.msg_number = payload_ptr[bytes_processed];
  bytes_processed ++;

  /*Skip the message language (1 byte long)*/
  bytes_processed ++;

  /*Get the msg handle (4 bytes long)*/
  app_payload.msg_handle = GetULongFromBigEndienDesc(&payload_ptr[bytes_processed]);
  bytes_processed += 4;

  /*since the verifier has limitations to send msg_text_length in 1 byte, the msg_text_length \
  is ignored from the payload and it is taken from descriptor length */
  app_payload.msg_text_length = desc_len - CA_MSG_HEADER_LEGNTH;
  bytes_processed ++;

  /*app_payload.extra_info = GetXConnection();*/ /*TBD*/
  app_payload.extra_info = CA_XCONNECTION_INVALID;

  /*If the message is with this event*/
  if((app_payload.msg_number == CA_OSD_TEXT_PRESENT) ||
    (app_payload.msg_number == CA_MSG_SCROLLING_TEXT_OSD))
  {
    status = StoreOsdMsg(app_payload.msg_handle, &payload_ptr[bytes_processed], app_payload.msg_text_length);
  }
  else
  {
    status = GCA_OK;
    app_payload.msg_text_length = 0;
    app_payload.msg_handle = 0;
  }

  if(status == GCA_OK)
  {
    /*Send the APP the ca api version event*/
    CaOsEventSendToApp(EV_CA_EXTENDED_MSG_DISPLAY, &app_payload, sizeof(PL_CA_OSD_MSG));

#ifdef DISPLAY_CLEAR_MODE_OSD

    current_osd_msg.number = app_payload.msg_number;
    if (app_payload.msg_number == CLEAR_OSD_AREA) /* clear message OSD */
    {
        if (current_osd_msg.clear_mode_status)
        {
            /* replace clear OSD area msg number to CA OSD 8 */
            app_payload.msg_number = CLEAR_MODE_OSD_NUM;
            CaOsEventSendToApp(EV_CA_EXTENDED_MSG_DISPLAY, &app_payload, sizeof(PL_CA_OSD_MSG));
        }
    }
#endif

#ifdef CA_DEBUG
    CaInfo("GCA: Info: EV_CA_MSG_DISPLAY handle = 0x%X number = 0x%X",  app_payload.msg_handle, app_payload.msg_number);
#endif
  }
}

#ifdef ENABLE_VGC_CA_OSD_INFO
GCA_STATUS CaOsStoreAndSendVgcOsdMsgToApp(PL_CA_OSD_MSG *payload)
{
    PL_CA_OSD_MSG app_payload;
    GCA_STATUS status = GCA_OK;

    if(payload->msg_number == VGC_API_EXCEPTION_MESSAGE_PRESENT)
    {
        status = StoreOsdMsg(payload->msg_handle, (UBYTE*)payload->extra_info, payload->msg_text_length);
    }
    if(status == GCA_OK)
    {
        app_payload.extra_info = CA_XCONNECTION_INVALID;
        app_payload.msg_handle = payload->msg_handle;
        app_payload.msg_number = payload->msg_number;
        app_payload.msg_text_length = payload->msg_text_length;
        CaOsEventSendToApp(EV_CA_MSG_DISPLAY, &app_payload, sizeof(PL_CA_OSD_MSG));
    }
    return status;
}
#endif
/*******************************************************************************
 *
 *  Function Name : StoreOsdMsg
 *  Description   : 
 *  Parameters    : 
 *  Changes       : 
 *  Returns       :
 *    
 ******************************************************************************/
static GCA_STATUS StoreOsdMsg(ULONG msg_handle, UBYTE *msg_text, ULONG msg_length)
{
  GCA_STATUS status;
  void *text_msg_mem_tag;
  UBYTE *msg_store;
  int indx;

  if((status = FindUnusedOsdSlot(&indx)) == GCA_OK)
  {
    if((text_msg_mem_tag = CORE_MAlloc(msg_length)) != NULL)
    {
      if((msg_store = CORE_MLock(text_msg_mem_tag)) != NULL)
      {
        memcpy(msg_store, msg_text, msg_length);
  
        CORE_MUnlock(text_msg_mem_tag);

        /*Store the OSD details locally*/
        f_osd_slot[indx].msg_text_mem_tag = text_msg_mem_tag;
        f_osd_slot[indx].msg_handle = msg_handle;
        f_osd_slot[indx].msg_text_length =msg_length;
        f_osd_slot[indx].state = OSD_SLOT_USED;
      }
      else
      {
        CORE_MFree(text_msg_mem_tag);
        CaAssert(CA_MSG_MEMORY_ERROR);
        status = GCA_UNSPECIFIED;
      }
    }
    else
    {
      CaAssert(CA_MSG_MEMORY_ERROR);
      status = GCA_UNSPECIFIED;
    }
  }
  else
  {
    CaAssert(CA_MSG_SLOT_ERROR);
  }

  return (status);
}

/*******************************************************************************
 *
 *  Function Name : DeleteOsdMsg
 *  Description   : 
 *  Parameters    : 
 *  Changes       : 
 *  Returns       :
 *    
 ******************************************************************************/
static GCA_STATUS DeleteOsdMsg(ULONG msg_handle)
{
  GCA_STATUS status;
  int indx;

  if((status = FindOsdSlot(msg_handle, &indx)) == GCA_OK)
  {
    CORE_MFree(f_osd_slot[indx].msg_text_mem_tag);
    f_osd_slot[indx].state = OSD_SLOT_UNUSED;
  }
  else
  {
    CaAssert(CA_MSG_SLOT_ERROR);
  }

  return (status);
}

/*******************************************************************************
 *
 *  Function Name : LockOsdMsg
 *  Description   : 
 *  Parameters    : 
 *  Changes       : 
 *  Returns       :
 *    
 ******************************************************************************/
static GCA_STATUS LockOsdMsg(ULONG msg_handle, UBYTE **msg_text, ULONG *msg_length)
{
  GCA_STATUS status;
  int indx;

  if((status = FindOsdSlot(msg_handle, &indx)) == GCA_OK)
  {
    if((*msg_text = CORE_MLock(f_osd_slot[indx].msg_text_mem_tag)) != NULL)
    {
      *msg_length = f_osd_slot[indx].msg_text_length;
    }
    else
    {
      CaAssert(CA_MSG_MEMORY_ERROR);
      status = GCA_UNSPECIFIED;
    }
  }
  else
  {
    CaAssert(CA_MSG_SLOT_ERROR);
  }
  return (status);
}

/*******************************************************************************
 *
 *  Function Name : UnlockOsdMsg
 *  Description   : 
 *  Parameters    : 
 *  Changes       : 
 *  Returns       :
 *    
 ******************************************************************************/
static GCA_STATUS UnlockOsdMsg(ULONG msg_handle)
{
  GCA_STATUS status;
  int indx;

  if((status = FindOsdSlot(msg_handle, &indx)) == GCA_OK)
  {
    CORE_MUnlock(f_osd_slot[indx].msg_text_mem_tag);
  }
  else
  {
    CaAssert(CA_MSG_SLOT_ERROR);
  }

  return (status);
}


/*******************************************************************************
 *
 *  Function Name : FindUnusedOsdSlot
 *  Description   : 
 *  Parameters    : 
 *  Changes       : 
 *  Returns       :
 *    
 ******************************************************************************/
static GCA_STATUS FindUnusedOsdSlot(int *indx)
{
  int i;
  GCA_STATUS status = GCA_UNSPECIFIED;
  
  for(i=0; i<CA_MAX_OSD_SLOTS; i++)
  {
    if(f_osd_slot[i].state == OSD_SLOT_UNUSED)
    {
      *indx= i;
      status = GCA_OK;
      break;
    }
  }

  return (status);
}

/*******************************************************************************
 *
 *  Function Name : FindOsdSlot
 *  Description   : 
 *  Parameters    : 
 *  Changes       : 
 *  Returns       :
 *    
 ******************************************************************************/
static GCA_STATUS FindOsdSlot(ULONG msg_handle, int *indx)
{
  int i;
  GCA_STATUS status = GCA_UNKNOWN_HANDLE;
  
  for(i=0; i<CA_MAX_OSD_SLOTS; i++)
  {
    if(f_osd_slot[i].state == OSD_SLOT_USED)
    {
      if(f_osd_slot[i].msg_handle == msg_handle)
      {
        *indx = i;
        status = GCA_OK;
        break;
      }
    }
  }

  return (status);
}

