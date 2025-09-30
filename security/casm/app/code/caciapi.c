/*****************************************************************************
*  Copyright (c) 2003  : NDS - News Digital Systems
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  FTA WORLDSAT CORE
*  Task/Module Name    :  Common Interface host control
*  File Name           :  CaCiApi.c
*  Author              :  Didier Convenant
*  Originated          :  20 February 2004
*
*  Description         :  Manage the common interface mmi.
*                       :  Implement the api functions.
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*
*     - v1.0        Initial version.
*
*  $Revision:   1.0  $$Author:   prakashk  $$Date:   Dec 13 2006 16:46:42  $
*
******************************************************************************/


/*****************************************************************************/
/* include files                                                             */
/*****************************************************************************/

#include <time.h>   
#include <string.h>   

#include "type.h"
#include "ucos.h"
#include "apitype.h"
#include "apicagen.h"
#include "ca_core.h"
#include "hdicicam.h"
#include "apicaci.h"
#include "ci_mmi.h"
#ifdef		CI_SUPPORT
/*****************************************************************************/
/* #defines                                                                  */
/*****************************************************************************/

/*****************************************************************************/
/* typedefs - emunerations                                                   */
/*****************************************************************************/

/*****************************************************************************/
/* typedefs - structs / unions etc                                           */
/*****************************************************************************/

/*****************************************************************************/
/* data definitions                                                          */
/*****************************************************************************/
/* Semaphore used to manage the mmi data conent between core and application */
extern OS_EVENT *dvbci_mmi_sem;
/*****************************************************************************/
/* function prototypes                                                       */
/*****************************************************************************/

/*****************************************************************************/
/* local macros                                                              */
/*****************************************************************************/

/*******************************************************************************
 *
 *  Function Name : APICaCiMenuSelected
 *  Description   : Function used to tell the core if user selected of of the
 *                    two ci entries.
 *  Parameters    : UBYTE ci_slotL: Slot the user selected.
 *  Changes       :
  *  Returns       : OK on success NOT_OK otherwise.
 *    
 ******************************************************************************/

STATUS APICaCiMenuSelected(UBYTE ci_slot)
{
  STATUS api_status = NOT_OK;
  HDI_STATUS status = NOT_OK;

  status = NotifyCamMenuSelected(ci_slot);

  /* Error while trying to notify the CAM */
  if (status==OK)
  {
      api_status = OK;
  }
  else
  {
      api_status = NOT_OK;
  }

  return (api_status);
}
/*******************************************************************************
 *
 *  Function Name : APICaCiUserResponse
 *  Description   : Used to inform the core with the answer/response entered
 *                  : by the user.
 *  Parameters    : UBYTE ci_slot: Slot the user selected.
 *                    CI_API_MMI_TYPE type: Type of mmi (enquiry, list or menu)
 *                    CI_API_MMI_RESPONSE    *response
 *  Changes       :
 *  Returns       : OK on success NOT_OK otherwise.
 *    
 ******************************************************************************/
STATUS APICaCiUserResponse(    UBYTE                mmi_id,
                            CI_API_MMI_TYPE        type,
                            CI_API_MMI_RESPONSE    *response)
{
  STATUS api_status = NOT_OK;
  HDI_STATUS status = NOT_OK;

  status = NotifyCamUserResponse(mmi_id,type,response);

  /* Error while trying to notify the CAM */
  if (status==OK)
  {
      api_status = OK;
  }
  else
  {
      api_status = NOT_OK;
  }

  return (api_status);
}
/*******************************************************************************
 *
 *  Function Name : APICaCiRemoveCamMmi
 *  Description   : Used to inform the core application requests the current
 *                  : CAM MMI to be removed.
 *  Parameters    : UBYTE mmi_id: MMi session identifier.
 *  Changes       :
 *  Returns       : OK on success NOT_OK otherwise.
 *    
 ******************************************************************************/
STATUS APICaCiRemoveCamMmi(UBYTE mmi_id)
{
  STATUS api_status = NOT_OK;
  HDI_STATUS status = NOT_OK;

  status = RemoveCamMmi(mmi_id);

  /* Error while trying to notify the CAM */
  if (status==OK)
  {
      api_status = OK;
  }
  else
  {
      api_status = NOT_OK;
  }

  return (api_status);
}
/*******************************************************************************
 *
 *  Function Name : APICaCiGetMenuMmiContent
 *  Description   : Used to get the payload of an MMI LIST or MENU screen
 *                  :  after the core notifies with EV_CA_CAM_MSG_DISPLAY.
 *  Parameters    : UBYTE mmi_tag: Tag passed by core in the EV_CA_CAM_MSG_DISPLAY
 *                    event payload.
 *                    UBYTE row: Row application request the payload of.
 *                    CI_API_MMI_TEXT *text_item: Text row to be fill by the core.
 *  Changes       :
 *  Returns       : OK on success NOT_OK otherwise.
 *    
 ******************************************************************************/
STATUS APICaCiGetMenuMmiContent(UBYTE            mmi_tag,
                                UBYTE            row,
                                CI_API_MMI_TEXT    *text_item)
{
  STATUS api_status = NOT_OK;
  BYTE status = FALSE;
  USHORT mmi_number = NO_MMI_NUMBER;
  UBYTE err;


  /* Take the semaphore to be sure the mmi content won't be modified */
  OSSemPend(dvbci_mmi_sem, OS_NO_TIMEOUT, &err);


  /* First check the consistency of the tag */
  mmi_number = FindMmiScreen(mmi_tag);

  /* We found the mmi screen */
  if (mmi_number != NO_MMI_NUMBER)
  {
      /* Lets fill the text_item requested by the application */
      status = GetMmiRowContent(mmi_tag, row,text_item);
  }
  
  /* Check if this went well */
  if (status == TRUE)
  {
      api_status = OK;
  }
  else
  {
      /* Either bad mmi_tag from the application or row out of range */
      api_status = NOT_OK;
  }

  /* Release semaphore */
  OSSemPost(dvbci_mmi_sem);

  return (api_status);
}
/*******************************************************************************
 *
 *  Function Name : APICaCiGetEnqMmiContent
 *  Description   : Used to get the payload of an enquiry MMI screen after
 *                  : the core notifies with EV_CA_CAM_MSG_DISPLAY.
 *  Parameters    : UBYTE mmi_tag: Tag passed by core in the EV_CA_CAM_MSG_DISPLAY
 *                    event payload.
 *                    CI_MMI_ENQ    *enq: Enquiry description to be fill by the core.
 *  Changes       :
 *  Returns       : OK on success NOT_OK otherwise.
 *    
 ******************************************************************************/
STATUS APICaCiGetEnqMmiContent(    UBYTE            mmi_tag,
                                CI_API_MMI_ENQ    *enq)
{
  STATUS api_status = NOT_OK;
  BYTE status = FALSE;
  USHORT mmi_number = NO_MMI_NUMBER;


  /* First check the consistency of the tag */
  mmi_number = FindMmiScreen(mmi_tag);

  /* We found the mmi screen */
  if (mmi_number != NO_MMI_NUMBER)
  {
      /* Lets fill the text_item requested by the application */
      status = GetMmiEnqContent(mmi_tag, enq);
  }
  
  /* Check if this went well */
  if (status == TRUE)
  {
      api_status = OK;
  }
  else
  {
      /* Either bad mmi_tag from the application or row out of range */
      api_status = NOT_OK;
  }

  return (api_status);
}
/*******************************************************************************
 *
 *  Function Name : APICaCiGetCamStatus
 *  Description   : Used to get the status of the CAM slot.
 *  Parameters    : CAM_STATUS cam_status: Tells if the CAM is inserted,
                    initialising or extracted.
 *                    CAM_ENABLING cam_enabling
 *  Changes       :
 *  Returns       : OK on success NOT_OK otherwise.
 *    
 ******************************************************************************/
STATUS APICaCiGetCamStatus( UBYTE ci_slot,
                            CAM_STATUS *cam_status,
                            CAM_ENABLING *cam_enabling)
{
  STATUS api_status = NOT_OK;

  /* Error while trying to notify the CAM */
  if (GetCamSlotStatus(ci_slot,cam_status,cam_enabling)==TRUE)
  {
      api_status = OK;
  }
  else
  {
      api_status = NOT_OK;
  }
  return (api_status);
}
#else
STATUS APICaCiMenuSelected(UBYTE ci_slot)
{
  return NOT_OK;
}

STATUS APICaCiUserResponse(    UBYTE                mmi_id,
                            CI_API_MMI_TYPE        type,
                            CI_API_MMI_RESPONSE    *response)
{
  return NOT_OK;
}

STATUS APICaCiRemoveCamMmi(UBYTE mmi_id)
{
  return NOT_OK;
}

STATUS APICaCiGetMenuMmiContent(UBYTE            mmi_tag,
                                UBYTE            row,
                                CI_API_MMI_TEXT    *text_item)
{
  return NOT_OK;
}

STATUS APICaCiGetEnqMmiContent(    UBYTE            mmi_tag,
                                CI_API_MMI_ENQ    *enq)
{
  return NOT_OK;
}

STATUS APICaCiGetCamStatus( UBYTE ci_slot,
                            CAM_STATUS *cam_status,
                            CAM_ENABLING *cam_enabling)
{
  return NOT_OK;
}

#endif	/*CI_SUPPORT*/

