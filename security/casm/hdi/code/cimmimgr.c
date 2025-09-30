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
*  File Name           :  CiMmiMgr.c
*  Author              :  Didier Convenant
*  Originated          :  20 February 2004
*
*  Description         :  Function used to manage mmi.
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*
*     - v1.0        Initial version.
*
*  $Revision:   1.2  $$Author:   anuk  $$Date:   Jun 08 2007 20:40:48  $
*
******************************************************************************/

/*****************************************************************************/
/* include files                                                             */
/*****************************************************************************/
#include <time.h>
#include <string.h>
#ifdef    CI_SUPPORT
#include "type.h"
#include "ucos.h"
#include "apitype.h"
#include "ca_core.h"
#include "apicagen.h"
#include "_n3t008.h"
#include "hdicicam.h"
#include "apicaci.h"

#include "ci_mmi.h"
#include "ci_ca.h"
#include "caoshndl.h"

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
OS_EVENT *dvbci_mmi_sem;

static USHORT                mmi_tag_counter = MMI_DEFAULT_TAG;
extern CURRENT_MMI_SCREEN    cam_mmi_screen[NB_MMI_SCREEN];
extern CI_SLOT_INFO            ci_slot_status[];

/* List of ca system id supported by the CAM(s) */
extern CAM_CA_SYSTEM_ID_LIST Cam_Ca_System_Id_List;
#ifdef CI_DEBUG
extern void CaOutputDebug(unsigned char *text);
#endif
/*****************************************************************************/
/* function prototypes                                                       */
/*****************************************************************************/
BOOLEAN    TranslateApiHdiResponseType(CI_API_MMI_RESPONSE *api_response,
                                    CI_API_MMI_TYPE        api_type,
                                    CI_MMI_RESPONSE        *hdi_response,
                                    CI_MMI_TYPE            *hdi_type);
/*****************************************************************************/
/* local macros                                                              */
/*****************************************************************************/

/*******************************************************************************
 *
 *  Function Name : MmiInit
 *  Description   : Initialise all the static casm MMI objects.
 *
 *  Parameters    : None.
 *  Changes       :
 *  Returns       : TRUE on success FALSE otherwise.
 *
 ******************************************************************************/
HDI_STATUS MmiInit(void)
{
    HDI_STATUS status=NOT_OK;
    USHORT i;

    /* Create semaphore */
    dvbci_mmi_sem = OSSemCreate(1);

    /* First initialise the slot structures */
    for (i=0;i<NB_SLOT+1;i++)
    {
        status = InitialiseCamCiSlot(i);
        if (status == NOT_OK)
        {
            break;
        }
    }

    if (status == OK)
    {
        /* Initialise all the screens */
        status = InitialiseCamMmiScreens();
    }

    return status;
}

/*******************************************************************************
 *
 *  Function Name : IsCamInsertedAndInitialized
 *  Description   : Check if CAM has been inserted & initialized.
 *
 *  Parameters    : 
 *  Changes       :
 *  Returns       : TRUE if CAM was inserted & initialized,  FALSE otherwise.
 *
 ******************************************************************************/
BOOLEAN IsCamInitialized()
{
    BOOLEAN cam_status = FALSE;
    BOOLEAN cam_enabled = FALSE;
    USHORT indx;
#ifdef CI_DEBUG
    unsigned char text[100];
#endif

    /* Get the global status of the CAM enabling */
    GetCamStatus(&cam_enabled);

    if (cam_enabled == TRUE)
    {
        for (indx=0; indx<NB_SLOT+1; indx++)
        {
            /* Check if there is a CAM inserted in the slot i */
            if (CheckCamInserted(indx)==TRUE)
            {
                if (CheckCamInitialised(indx)==TRUE)
                {
                    /* CAM inserted and initialised we can carry on */
                    cam_status=TRUE;
                    break;
                }
            }
        }
    }
#ifdef CI_DEBUG

    sprintf((char*)text,"\nIsCamInsertedAndInitialized = %d", cam_status);
    CaOutputDebug(text);

    if (cam_enabled == TRUE)
    {
        sprintf((char*)text,"\nIsCamInitialized Cam found @ index  =%d",indx);
        CaOutputDebug(text);
    }
#endif

    return cam_status;
}

/*******************************************************************************
 *
 *  Function Name : InitialiseCamMmiScreens
 *  Description   : Initialise the screens structure.
 *
 *  Parameters    : None.
 *  Changes       :
 *  Returns       : TRUE on success FALSE otherwise.
 *
 ******************************************************************************/
HDI_STATUS InitialiseCamMmiScreens(void)
{
    HDI_STATUS status=NOT_OK;
    USHORT i;

    for (i=0;i<NB_MMI_SCREEN;i++)
    {
        status = InitialiseCamMmiScreen(i);
        if (status == NOT_OK)
        {
            break;
        }
    }

    return status;
}
/*******************************************************************************
 *
 *  Function Name : InitialiseCamCiSlot
 *  Description   : Initialise the global variable describing the slots states.
 *
 *  Parameters    : USHORT ci_slot.
 *  Changes       :
 *  Returns       : TRUE on success FALSE otherwise.
 *
 ******************************************************************************/
HDI_STATUS InitialiseCamCiSlot(USHORT ci_slot)
{

    HDI_STATUS status=NOT_OK;

    /* Check if the slot is not higher than the core can support */
    if (ci_slot < (NB_SLOT+1))
    {
        ci_slot_status[ci_slot].cam_status = CAM_EXTRACTION;
        ci_slot_status[ci_slot].appli_id = NO_APPLI_ID;                    /* Application identifier to be returned after selection */
        ci_slot_status[ci_slot].application_manufacturer = NO_APPLI_MAN;
        ci_slot_status[ci_slot].manufacturer_code = NO_MAN_CODE;
        ci_slot_status[ci_slot].application_type = NO_APPLI_TYPE;
        ci_slot_status[ci_slot].menu_string_length = NO_MENU_STRING_LENGTH;        /* display menu string length    */
        status=OK;
    }
    else
    {
        /* Error */
        status = NOT_OK;
    }

    return status;
}
/*******************************************************************************
 *
 *  Function Name : CheckCamInserted
 *  Description   : Check if CAM has been inserted.
 *
 *  Parameters    : USHORT ci_slot.
 *  Changes       :
 *  Returns       : TRUE if CAM was inserted FALSE otherwise.
 *
 ******************************************************************************/
BOOLEAN CheckCamInserted(USHORT ci_slot)
{
    BOOLEAN status = FALSE;

    if (ci_slot < (NB_SLOT+1))
    {
        if (ci_slot_status[ci_slot].cam_status == CAM_INSERTION)
        {
            status = TRUE;
        }
    }

    return status;
}

/*******************************************************************************
 *
 *  Function Name : CheckCamInitialised
 *  Description   : Check if CAM has been initialised.
 *
 *  Parameters    : USHORT ci_slot.
 *  Changes       :
 *  Returns       : TRUE if CAM was initialised FALSE otherwise.
 *
 ******************************************************************************/
BOOLEAN CheckCamInitialised(USHORT ci_slot)
{
    BOOLEAN status = FALSE;

    if (ci_slot < (NB_SLOT+1))
    {
        if (ci_slot_status[ci_slot].cam_status == CAM_INSERTION)
        {
            status = TRUE;
        }
    }

    return status;
}
/*******************************************************************************
 *
 *  Function Name : InitialiseCamMmiScreen
 *  Description   : Initialise the global variable describing the current mmi.
 *
 *  Parameters    : USHORT mmi_number.
 *  Changes       :
 *  Returns       : TRUE on success FALSE otherwise.
 *
 ******************************************************************************/
HDI_STATUS InitialiseCamMmiScreen(USHORT mmi_number)
{

    HDI_STATUS status=NOT_OK;

    /* Check if the slot is not higher than the core supports */
    if (mmi_number < NB_MMI_SCREEN)
    {
        cam_mmi_screen[mmi_number].session_opened = FALSE;
        cam_mmi_screen[mmi_number].mmi_id = NO_MMI_ID;
        cam_mmi_screen[mmi_number].mmi_tag = MMI_DEFAULT_TAG;
        cam_mmi_screen[mmi_number].mmi_type = CI_MMI_MENU;
        cam_mmi_screen[mmi_number].mmi_menu_list.nb_choice = MMI_MENU_NO_CHOICE;
        cam_mmi_screen[mmi_number].mmi_enq.len_answ = NO_MENU_STRING_LENGTH;
        cam_mmi_screen[mmi_number].mmi_enq.prompt.len = NO_MENU_STRING_LENGTH;
		cam_mmi_screen[mmi_number].slot_id = INVALID_SLOT_ID;
        status=OK;
    }
    else
    {
        /* Error */
        status = NOT_OK;
    }

    return status;
}

/*******************************************************************************
 *
 *  Function Name : FindMmiNumberAvailable
 *  Description   : Find a mmi screen available.
 *
 *  Parameters    : None.
 *  Changes       :
 *  Returns       : mmi_number in case of success NO_MMI_ID otherwise.
 *
 ******************************************************************************/
USHORT FindMmiNumberAvailable(void)
{
    USHORT mmi_number = NO_MMI_ID;

    /* Scan all the static mmi screens until we find one available or we scanned
    all of them */
    for (mmi_number = 0;mmi_number<NB_MMI_SCREEN;mmi_number++)
    {
        if (cam_mmi_screen[mmi_number].mmi_id == NO_MMI_ID)
        {
            break;
        }
    }

    if (mmi_number == NB_MMI_SCREEN)
    {
        mmi_number=NO_MMI_ID;
    }

    return mmi_number;
}

/*******************************************************************************
 *
 *  Function Name : FindMmiScreen
 *  Description   : Return a mmi_number matching the mmi_tag.
 *
 *  Parameters    : USHORT mmi_tag.
 *  Changes       :
 *  Returns       : mmi_number.
 *
 ******************************************************************************/
USHORT FindMmiScreen(UBYTE mmi_tag)
{
    USHORT mmi_number = NO_MMI_ID;

    /* Scan all the static mmi screens until we find one available or we scanned
    all of them */
    for (mmi_number = 0;mmi_number<NB_MMI_SCREEN;mmi_number++)
    {
        if (cam_mmi_screen[mmi_number].mmi_tag == mmi_tag)
        {
            break;
        }
    }

    return mmi_number;
}

/*******************************************************************************
 *
 *  Function Name : GetMmiRowContent
 *  Description   : Fill the text output paramter matching the mmi_tag and row.
 *
 *  Parameters    : UBYTE mmi_tag:
 *                  : UBYTE row:
 *                  : CI_API_MMI_TEXT *text_item:
 *  Changes       :
 *  Returns       : TRUE on success FALSE otherwise.
 *
 ******************************************************************************/
BYTE GetMmiRowContent(UBYTE            mmi_tag,
                      UBYTE            row,
                      CI_API_MMI_TEXT *text_item)
{
    BYTE status=FALSE;
    USHORT mmi_number = NO_MMI_ID;
    CAM_MMI_MENU_LIST *mmi_menu_list_found;


    /* First find the screen matching the mmi_tag */
    mmi_number = FindMmiScreen(mmi_tag);
    if (mmi_number != NO_MMI_ID)
    {
        /* Check if the mmi screen is a menu or a list */
        if ((cam_mmi_screen[mmi_number].mmi_type == CI_MMI_LIST) || (cam_mmi_screen[mmi_number].mmi_type == CI_MMI_MENU))
        {
            mmi_menu_list_found = &(cam_mmi_screen[mmi_number].mmi_menu_list);
            /* Check if the row number is not out of range */
            if ( row < (cam_mmi_screen[mmi_number].mmi_menu_list.nb_choice + NB_OF_HEADER_ROWS))
            {
                /* Everything ok we can fill the buffer */
                text_item->len = mmi_menu_list_found->item[row].len;
                memcpy(text_item->text,mmi_menu_list_found->item[row].text,mmi_menu_list_found->item[row].len);
                status = TRUE;
            }
            else
            {
                /* row out of range error */
                status=FALSE;
            }
        }
        else
        {
            /* Type of mmi does not match error */
            status=FALSE;
        }
    }
    else
    {
        /* No mmi screen matching this mmi_tag error */
        status=FALSE;
    }

    return status;

}

/*******************************************************************************
 *
 *  Function Name : GetMmiEnqContent
 *  Description   : Fill the enquiry output paramter matching the mmi_tag.
 *
 *  Parameters    : UBYTE mmi_tag:
 *                  : UBYTE row:
 *                  : CI_MMI_TEXT *text_item:
 *  Changes       :
 *  Returns       : TRUE on success FALSE otherwise.
 *
 ******************************************************************************/
BYTE GetMmiEnqContent(UBYTE                mmi_tag,
                      CI_API_MMI_ENQ    *enq)
{
    BYTE status=FALSE;
    USHORT mmi_number = NO_MMI_ID;
    CI_MMI_ENQ *enq_list_found;

    /* First find the screen matching the mmi_tag */
    mmi_number = FindMmiScreen(mmi_tag);
    if (mmi_number != NO_MMI_ID)
    {
        /* Check if the mmi screen is an enquiry */
        if (cam_mmi_screen[mmi_number].mmi_type == CI_MMI_ENQUIRY)
        {
            enq_list_found = &(cam_mmi_screen[mmi_number].mmi_enq);
            /* Copy the enquiry found to the output parameter */
            enq->blind = enq_list_found->blind;
            enq->len_answ = enq_list_found->len_answ;
            /* Copy the prompt text content */
            enq->prompt.len = enq_list_found->prompt.len;
            memcpy(enq->prompt.text,enq_list_found->prompt.text,enq->prompt.len);
            status = TRUE;
        }
        else
        {
            /* Type of MMI do not match error */
            status = FALSE;
        }
    }
    else
    {
        /* No mmi screen matching this mmi_tag error */
        status = FALSE;
    }
    return status;
}
/*******************************************************************************
 *
 *  Function Name : FindMmiNumber
 *  Description   : Find a mmi screen available.
 *
 *  Parameters    : UBYTE mmiId.
 *  Changes       :
 *  Returns       : mmi_number in case of success NO_MMI_ID otherwise.
 *
 ******************************************************************************/
USHORT FindMmiNumber(UBYTE mmiId)
{
    USHORT mmi_number = NO_MMI_NUMBER;

    /* Scan the static mmi screens until we find one matching with mmiId */
    for (mmi_number=0;mmi_number<NB_MMI_SCREEN;mmi_number++)
    {
        if (cam_mmi_screen[mmi_number].mmi_id == mmiId)
        {
            break;
        }
    }

    return mmi_number;
}

/*******************************************************************************
 *
 *  Function Name : GetNewMmiTag
 *  Description   : Return a new mmi tag to be used in conjunction with the
 *                    application. Is it a cyclic counter from 1 to 0xFFFF.
 *
 *  Parameters    : None.
 *  Changes       :
 *  Returns       : New tag number.
 *
 ******************************************************************************/
USHORT GetNewMmiTag(void)
{
    if (mmi_tag_counter == LAST_VALUE_OF_MMI_TAG)
    {
        mmi_tag_counter = FIRST_VALUE_OF_MMI_TAG;
    }
    else
    {
        mmi_tag_counter++;
    }

    return mmi_tag_counter;
}
/*******************************************************************************
 *
 *  Function Name : RemoveCamMmi
 *  Description   : Notify the core the application removed mmi screen.
 *
 *  Parameters    : UBYTE mmi_id.
 *  Changes       :
 *  Returns       : OK on success NOT_OK otherwise.
 *
 ******************************************************************************/
HDI_STATUS RemoveCamMmi(UBYTE mmi_id)
{
    HDI_STATUS status=NOT_OK;
    USHORT mmi_number = NO_MMI_NUMBER;
#ifdef CI_DEBUG
    unsigned char text[100];
#endif
    /* First check if session is opened and if there is a mmi currently displayed */
    mmi_number = FindMmiNumber(mmi_id);
    if (mmi_number != NO_MMI_NUMBER)
    {
#ifdef CI_DEBUG
        sprintf((char*)text,"\ncall HDICiNotifyMmiClosed\n");
        CaOutputDebug(text);
#endif
        /* No return value to be tested ! */
        #if CORE >= 40
        status=HDICiNotifyMmiClosed(mmi_id,cam_mmi_screen[mmi_number].slot_id);
        #else
        status=HDICiNotifyMmiClosed(mmi_id);
        #endif
    }
    else
    {
        /* No mmi screens matching the mmi_id error */
        status=NOT_OK;
    }

    return status;
}
/*******************************************************************************
 *
 *  Function Name : RemoveCamMmi
 *  Description   : Notify the core the application removed mmi screen.
 *
 *  Parameters    : UBYTE mmi_id.
 *  Changes       :
 *  Returns       : TRUE on success FALSE otherwise.
 *
 ******************************************************************************/
HDI_STATUS NotifyCamMenuSelected(UBYTE ci_slot)
{
    HDI_STATUS status=NOT_OK;
#ifdef CI_DEBUG
    unsigned char text[100];
#endif
    /* First check if CAM is inserted and initialised in this slot */
    if (CheckCamInserted(ci_slot)==TRUE)
    {
        /* CAM inserted check if it initialised */
        if (CheckCamInitialised(ci_slot)==TRUE)
        {
#ifdef CI_DEBUG
            sprintf((char*)text,"\ncall HDICiNotifySelect\n");
            CaOutputDebug(text);
#endif
			#if CORE >= 40
			status=HDICiNotifySelect(ci_slot_status[ci_slot].appli_id,ci_slot);
			#else
            status=HDICiNotifySelect(ci_slot_status[ci_slot].appli_id);
            #endif
        }
        else
        {
            /* CAM not initialised */
            status=NOT_OK;
        }
    }
    else
    {
        /* CAM not inserted */
        status=NOT_OK;
    }
    return status;
}

/*******************************************************************************
 *
 *  Function Name : NotifyCamUserResponse
 *  Description   : Notify the CAM with the user response.
 *
 *  Parameters    : UBYTE mmi_id:mmi session identifier.
 *                  :    CI_API_MMI_TYPE type:    Type of mmi (LIST,MENU or ENQUIRY.
 *                  :    CI_API_MMI_RESPONSE *response: Pointer onto th user response.
 *  Changes       :
 *  Returns       : TRUE on success FALSE otherwise.
 *
 ******************************************************************************/
HDI_STATUS NotifyCamUserResponse(UBYTE                mmi_id,
                                CI_API_MMI_TYPE        type,
                                CI_API_MMI_RESPONSE *response)
{
    HDI_STATUS status=NOT_OK;
    USHORT mmi_number = NO_MMI_NUMBER;
    CI_MMI_TYPE        hdi_type = 0;
    CI_MMI_RESPONSE hdi_response;
#ifdef CI_DEBUG
    unsigned char text[100];
#endif
    TranslateApiHdiResponseType(response,type,&hdi_response,&hdi_type);

    /* First check if there is a mmi screen matching the mmi_id */
    mmi_number = FindMmiNumber(mmi_id);
    if (mmi_number != NO_MMI_NUMBER)
    {
        /* Check if the type of mmi matches the type of the mmi currently displayed */
        if (cam_mmi_screen[mmi_number].mmi_type==type)
        {
#ifdef CI_DEBUG
            sprintf((char*)text,"\ncall HDICiNotifyUserResponse\n");
            CaOutputDebug(text);
#endif
			#if CORE >= 40
			status=HDICiNotifyUserResponse(mmi_id,hdi_type,&hdi_response,cam_mmi_screen[mmi_number].slot_id);
			#else
            status=HDICiNotifyUserResponse(mmi_id,hdi_type,&hdi_response);
            #endif
        }
        else
        {
            /* Mmi types do not match error */
            status=NOT_OK;
        }
    }
    else
    {
        /* No mmi_number matching the mmi_id */
        status=NOT_OK;
    }


    return status;
}

/*******************************************************************************
 *
 *  Function Name : GetCamSlotStatus
 *  Description   : Fill the enquiry output paramter matching the mmi_tag.
 *
 *  Parameters    : UBYTE mmi_tag:
 *                  : UBYTE row:
 *                  : CI_MMI_TEXT *text_item:
 *  Changes       :
 *  Returns       : TRUE on success FALSE otherwise.
 *
 ******************************************************************************/
BOOLEAN GetCamSlotStatus(UBYTE ci_slot,
                  CAM_STATUS *cam_status,
                  CAM_ENABLING *cam_enabling)
{
    BOOLEAN status=FALSE;
    BOOLEAN cam_enabled;

    /* Get the global status of the CAM enabling */
    GetCamStatus(&cam_enabled);

    if (cam_enabled == TRUE)
    {
        *cam_enabling = CAM_ENABLE;
    }
    else
    {
        *cam_enabling = CAM_DISABLE;
    }
    *cam_status = ci_slot_status[ci_slot].cam_status;
    status=TRUE;

    return status;
}

/*******************************************************************************
 *
 *  Function Name : CheckCamPermission
 *  Description   : Check if the CAM inserted is authorised
 *
 *  Parameters    : USHORT *list: List of CAM system IDs.
 *                  : USHORT nb_ca_system_id: Number of systems IDs in the list.
 *  Changes       :
 *  Returns       : TRUE if CAM is authorised, FALSE if not.
 *
 ******************************************************************************/
BOOLEAN CheckCamPermission(USHORT *list,
                        USHORT nb_ca_system_id)
{
    BOOLEAN status=TRUE;
    PL_CA_CAM_STATUS cam_move_app_payload;
    int i,j;
#ifdef CI_DEBUG
    unsigned char text[100];
#endif
    /* For this project the NDS CAM shall be rejected */

    for (i=0;i<nb_ca_system_id;i++)
    {
        if ( CheckNdsCaId(list[i]) == TRUE)
        {
            /* We found an NDS ca system ID not authorised */
            status = FALSE;
#ifdef CI_DEBUG
            sprintf((char*)text,"\nCheckCamPermission call HDICiSetOperatingMode CAM_DISABLED\n");
            CaOutputDebug(text);
#endif
            /* Disable the CAM */

            HDICiSetOperatingMode(CAM_DISABLED);
            /* Notify application CAM is disabled */
            for (j=0;j<NB_SLOT;j++)
            {
                /* Disable all slots even if there is a non NDS cam on another slot */
                cam_move_app_payload.ca_system_id = list[i];
                cam_move_app_payload.enabling = CAM_DISABLE;
                cam_move_app_payload.type = CAM_INSERTION;
                cam_move_app_payload.ci_slot=(USHORT)j;
                if (CaOsEventSendToApp(EV_CA_CAM_STATUS, &cam_move_app_payload, sizeof(PL_CA_CAM_STATUS)) == OK)
                {
                    /* CAM not authorised */
                    status= FALSE;
                }
            } /* for (j=0;j<NB_SLOT;j++) */

            /* We found a NDS ca system ID no need to check further */
            break;
        }
    }/* for (i=0;i<nb_ca_system_id;i++) */

    return status;
}

/*******************************************************************************
 *
 *  Function Name : CheckCamCaId
 *  Description   : Check if parameter is a ca system ID.given by the CAM
 *
 *  Parameters    : USHORT ca_system_id: CAId to be checked.
 *  Changes       :
 *  Returns       : TRUE if the system ID is a CAM one, FALSE otherwise.
 *
 ******************************************************************************/
BOOLEAN CheckCamCaId(USHORT ca_system_id)
{
    BYTE status=FALSE;
    int i;

    for (i=0;i<Cam_Ca_System_Id_List.number_of_ca_system_id;i++)
    {
        if (Cam_Ca_System_Id_List.cam_ca_system_id[i] == ca_system_id)
        {
            status=TRUE;
            break;
        }
    }

    return status;
}

/*******************************************************************************
 *
 *  Function Name : TranslateApiHdiResponseType
 *  Description   : Translate from CI_API_MMI_RESPONSE to CI_MMI_RESPONSE type.
 *  Parameters    : api_responsed: API response type.
 *                    hdi_response: HDI response type.
 *  Changes       :
 *  Returns       : TRUE on SUCCESS, FALSE otherwise.
 *
 ******************************************************************************/
BOOLEAN    TranslateApiHdiResponseType(CI_API_MMI_RESPONSE *api_response,
                                    CI_API_MMI_TYPE        api_type,
                                    CI_MMI_RESPONSE        *hdi_response,
                                    CI_MMI_TYPE            *hdi_type)
{
    BYTE status=TRUE;

    switch (api_type)
    {
    case CI_API_MMI_ENQUIRY:
        *hdi_type=CI_MMI_ENQUIRY;
        hdi_response->answ_enq.answ = api_response->answ_enq.answ;
        hdi_response->answ_enq.response.len = api_response->answ_enq.response.len;
        memcpy(hdi_response->answ_enq.response.text,api_response->answ_enq.response.text,CAM_MMI_ROW_MAX_LENGTH);
        break;
    case CI_API_MMI_LIST:
        *hdi_type=CI_MMI_LIST;
        hdi_response->choice = api_response->choice;
        break;
    case CI_API_MMI_MENU:
        *hdi_type=CI_MMI_MENU;
        hdi_response->choice = api_response->choice;
        break;
    default:
        status = FALSE;
        break;
    }

    return status;
}
#endif    /*CI_SUPPORT*/


