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
*  File Name           :  CiMmiCb.c
*  Author              :  Didier Convenant
*  Originated          :  20 February 2004
*
*  Description         :  Manage the common interface mmi.
*                       :  Implement the callback called by the CI HDI stack.
*                       :  Notifies the application with the MMI messages.
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*
*     - v1.0        Initial version.
*
*  $Revision:   1.1  $$Author:   ramaraom  $$Date:   Jan 10 2007 17:54:18  $
*
******************************************************************************/


/*****************************************************************************/
/* include files                                                             */
/*****************************************************************************/

/* ANSI includes */
#include <time.h>
#include <string.h>

#ifdef    CI_SUPPORT
/* General includes */
#include "type.h"
#include "ucos.h"

/* HDI includes */
#include "hditype.h"
#include "hdicicam.h"

/* API includes */
#include "apitype.h"
#include "apicagen.h"
#include "apicaci.h"

/* Intramodule includes */
#include "ca_core.h"
#include "ci_mmi.h"
#include "_n3t008.h"
#include "ci_ca.h"
#include "caoshndl.h"

/*****************************************************************************/
/* #defines                                                                  */
/*****************************************************************************/
#define DEFAULT_CHARACTER_TABLE             (0x00)
#define DEFAULT_CHARACTER_TABLE_SIZE        (0x01)
#define LENGTH_INDEX                        (0)
#define FIRST_TABLE_INDEX                   (1)
/*****************************************************************************/
/* typedefs - emunerations                                                   */
/*****************************************************************************/

/*****************************************************************************/
/* typedefs - structs / unions etc                                           */
/*****************************************************************************/

/*****************************************************************************/
/* data definitions                                                          */
/*****************************************************************************/

CURRENT_MMI_SCREEN      cam_mmi_screen[NB_MMI_SCREEN];
CI_SLOT_INFO            ci_slot_status[NB_SLOT+1];

/* Semaphore used to manage the mmi data content between core and application */
extern OS_EVENT *dvbci_mmi_sem;
#ifdef CI_DEBUG
extern void CaOutputDebug(unsigned char *text);
#endif
#ifdef CI_SUPPORT
extern void StartCIService(TAG connection);
#endif

extern NDS_STATUS GetLiveXconnection(TAG *connection);

/*****************************************************************************/
/* function prototypes                                                       */
/*****************************************************************************/

/*****************************************************************************/
/* local macros                                                              */
/*****************************************************************************/
#define min(a,b)            (((a) < (b)) ? (a) : (b))
/*******************************************************************************
 *
 *  Function Name : CORECiInsertModule
 *  Description   : This function notifies the core the CAM initialisation
 *                  : went well. The CAM is going to create the transport connection.
 *
 *  Parameters    : USHORT slot_id: CAM logical address (CI slot).
 *  Changes       :
 *  Returns       : None.
 *
 ******************************************************************************/
HDI_STATUS CORECiInsertModule (USHORT slot_id)
{

    PL_CA_CAM_STATUS cam_move_app_payload;
    HDI_STATUS status=NOT_OK;
    BOOLEAN cam_enabled=FALSE;
    
#ifdef CI_BCM7325_SUPPORT
    TAG connection;
#endif /* CI_BCM7325_SUPPORT */
    
#ifdef CI_DEBUG
    unsigned char text[100];

    sprintf((char*)text,"\nCORECiInsertModule slot_id %d\n",slot_id);
    CaOutputDebug(text);
#endif
    /* Get the global status of the CAM enabling */
    GetCamStatus(&cam_enabled);

    /* Check if the slot is not out of range */
    if (slot_id < (NB_SLOT+1))
    {
        if (ci_slot_status[slot_id].cam_status == CAM_EXTRACTION)
        {
            if (cam_enabled == TRUE)
            {
                if ( InitialiseCamCiSlot(slot_id) == OK)
                {
                    /* Initialise the parameter related to this slot */
                    ci_slot_status[slot_id].cam_status = CAM_INITIALISING;
                    /* Notify EPG a CAM is inserted */
                    cam_move_app_payload.ci_slot = slot_id;
                    /* CAM just inserted but not inialised yet, we do not know the menu entry string */
                    cam_move_app_payload.enter_menu_string_length = NO_MENU_STRING_LENGTH;
                    cam_move_app_payload.type = CAM_INITIALISING;
                    cam_move_app_payload.enabling = CAM_ENABLE;

                    /* Enable the CAM */
#ifdef CI_DEBUG
                    sprintf((char*)text,"\nCORECiInsertModule call HDICiSetOperatingMode CAM_ENABLED\n");
                    CaOutputDebug(text);
#endif
                    HDICiSetOperatingMode(CAM_ENABLED);

#ifndef CI_BCM7325_SUPPORT /* Not required for NewCo */                    
                    /* We do not konw the CAM ca_system_id yet */
                    cam_move_app_payload.ca_system_id = 0xFFFF;
                    /* Send the event to the application */
                    status =(HDI_STATUS)CaOsEventSendToApp(EV_CA_CAM_STATUS, &cam_move_app_payload, sizeof(PL_CA_CAM_STATUS));
#endif /* CI_BCM7325_SUPPORT */                    
                    /* Even if the function fails there is nothing to be done as the TEAMLOG function has no return value */

#if CORE >= 40
					status = CamSetSlotState(slot_id,TRUE);
#endif /* CORE >= 40 */

#ifdef CI_BCM7325_SUPPORT
                    /* If CAM is removed & inserted, then need to route the CAM */
                    if (!IsSlotRouted(slot_id))
                    {
                        status = GetLiveXconnection(&connection);
                        StartCIService(connection);
                    }                    
#endif
                }
                else
                {
                    /* Error init function failed */
                    status=NOT_OK;
#if CORE >= 40
					status = CamSetSlotState(slot_id,FALSE);
#endif /* CORE >= 40 */
				}
            }
            else
            {
                /* Initialise the slot anyway as this function won't be called again if the CI is enabled */
                if ( InitialiseCamCiSlot(slot_id) == OK)
                {
                    /* Initialise the parameter related to this slot */
                    ci_slot_status[slot_id].cam_status = CAM_INITIALISING;

                    cam_move_app_payload.enter_menu_string_length = NO_MENU_STRING_LENGTH;
                    cam_move_app_payload.type = CAM_INITIALISING;
                    cam_move_app_payload.enabling = CAM_DISABLE;
#ifdef CI_DEBUG
                    sprintf((char*)text,"\nCORECiInsertModule call HDICiSetOperatingMode CAM_DISABLED\n");
                    CaOutputDebug(text);
#endif
                    /* Disable the CAM */
                    status = HDICiSetOperatingMode(CAM_DISABLED);

#if CORE >= 40
					status = CamSetSlotState(slot_id,TRUE);
#endif /* CORE>=40 */

#ifndef CI_BCM7325_SUPPORT /* Not reqd for NewCo */
                    /* We do not konw the CAM ca_system_id yet */
                    cam_move_app_payload.ca_system_id = 0xFFFF;
                    /* Send the event to the application */
                    status =(HDI_STATUS)CaOsEventSendToApp(EV_CA_CAM_STATUS, &cam_move_app_payload, sizeof(PL_CA_CAM_STATUS));
                    /* Even if the function fails there is nothing to be done as the TEAMLOG function has no return value */
#endif                    
                }
                else
                {
                    /* Error init function failed */
                    status=NOT_OK;
                }
            }
        }
        else
        {
            /* A CAM is already inserted or initialised into this slot strange */
            status=NOT_OK;
            /* Initialise the slot anyway */
            InitialiseCamCiSlot(slot_id);
#if CORE >= 40
			status = CamSetSlotState(slot_id,TRUE);
#endif /* CORE>=40 */
		}
    }
    else
    {
        /* Strange notification from the CAM stack */
        status=NOT_OK;
    }

    return status;
}

/*******************************************************************************
 *
 *  Function Name : CORECiExtractModule
 *  Description   : This function notifies the core a CAM was extracted.
 *
 *  Parameters    : USHORT slot_id: CAM logical address (CI slot).
 *  Changes       :
 *  Returns       : None.
 *
 ******************************************************************************/
HDI_STATUS CORECiExtractModule (USHORT slot_id)
{
    PL_CA_CAM_STATUS cam_move_app_payload;
    HDI_STATUS status=NOT_OK;
    BOOLEAN cam_enabled = FALSE;
	TAG connection;
#ifdef CI_DEBUG
    unsigned char text[100];

    sprintf((char*)text,"\nCORECiExtractModule slot_id %d\n",slot_id);
    CaOutputDebug(text);
#endif

    /* Get the global status of the CAM enabling */
    GetCamStatus(&cam_enabled);

    if (slot_id < (NB_SLOT+1))
    {
        if ( (ci_slot_status[slot_id].cam_status == CAM_INSERTION) ||
            (ci_slot_status[slot_id].cam_status == CAM_INITIALISING) )
        {

            if ( InitialiseCamCiSlot(slot_id) == OK)
            {
                /* Notify EPG a CAM is extracted */
                cam_move_app_payload.ci_slot = slot_id;
                /* CAM just inserted but not inialised yet, we do not know the menu entry string */
                cam_move_app_payload.enter_menu_string_length = NO_MENU_STRING_LENGTH;
                cam_move_app_payload.type = CAM_EXTRACTION;
                cam_move_app_payload.enabling = CAM_ENABLE;
                if (cam_enabled == TRUE)
                {
#ifdef CI_DEBUG
                    sprintf((char*)text,"\nExtractModule: call HDICiSetOperatingMode CAM_ENABLED\n");
                    CaOutputDebug(text);
#endif
                    /* Enable the CAM */
                    status = HDICiSetOperatingMode(CAM_ENABLED);
					
#if CORE >= 40
					if(IsSlotRouted(slot_id))
					{

					status = GetLiveXconnection(&connection);
					status = CamUnRouting(connection);
					}
#endif /* CORE>=40 */

                    /* We do not konw the CAM ca_system_id yet */
                    cam_move_app_payload.ca_system_id = 0xFFFF;
                    /* Send the event to the application */
                    CaOsEventSendToApp(EV_CA_CAM_STATUS, &cam_move_app_payload, sizeof(PL_CA_CAM_STATUS));
                }
#if CORE >= 40
				status = CamSetSlotState(slot_id,FALSE);
#endif /* CORE>=40 */
            }
            else
            {
                /* Error init function failed */
                status=NOT_OK;
            }
        }
        else
        {
            /* A CAM is not inserted or initialised into this slot it might be the first call after init */
            status=OK;
            /* Initialise the slot anyway */
            InitialiseCamCiSlot(slot_id);
        }
    }
    else
    {
        /* Strange notification from the CAM stack */
        status=NOT_OK;
    }

    /* Initialise everything, for two slots this function shall not be called as it initialises MMI screen as well */
    InitialiseCamMmiScreens();

    /* Initialise CA */
    CamCaInit();

    return status;
}
/*******************************************************************************
 *
 *  Function Name : CORECiMmiListAppli
 *  Description   : Used to notify the core about an application list update.
 *
 *  Parameters    : APPLI_INFO    *list_appli: Pointer to the
 *                  : application list.
 *  Changes       :
 *  Returns       : TRUE on success FALSE otherwise.
 *
 ******************************************************************************/
#if CORE >= 40
HDI_STATUS CORECiMmiListAppli(CI_MSG_INFO_APPLI_CHANGE	*list_appli, USHORT slot_id)
#else
HDI_STATUS CORECiMmiListAppli(CI_MSG_INFO_APPLI_CHANGE    *list_appli)
#endif
{
    HDI_STATUS status=NOT_OK;
    USHORT ci_slot;
    USHORT i;
    USHORT length_to_be_copied;
    PL_CA_CAM_STATUS cam_move_app_payload;
    BOOLEAN cam_enabled=FALSE;
#ifdef CI_DEBUG
    unsigned char text[100];

    sprintf((char*)text,"\nCORECiMmiListAppli\n");
    CaOutputDebug(text);
#endif

    /* Get the global status of the CAM enabling */
    GetCamStatus(&cam_enabled);

    if (cam_enabled == TRUE)
    {
        for (i=0;i<list_appli->nb_appli;i++)
        {
            /* First check if we've been told a CAM is inserted */
            ci_slot = list_appli->appli[i]->slot_id;
            if (ci_slot_status[ci_slot].cam_status == CAM_INITIALISING)
            {

                /* Update the current mmi global structure */
                ci_slot_status[ci_slot].appli_id = list_appli->appli[i]->appli_id;
                ci_slot_status[ci_slot].application_manufacturer = list_appli->appli[i]->application_manufacturer;
                ci_slot_status[ci_slot].manufacturer_code = list_appli->appli[i]->manufacturer_code;
                ci_slot_status[ci_slot].application_type = list_appli->appli[i]->application_type;
                /* Copy the entry menu string */
                length_to_be_copied = min(list_appli->appli[i]->menu_string_length,CAM_API_MMI_ROW_MAX_LENGTH);
                ci_slot_status[ci_slot].menu_string_length = length_to_be_copied;

#if CORE >= 40
                memcpy(ci_slot_status[ci_slot].text_char,list_appli->appli[i]->menu_string,length_to_be_copied);
#else
                memcpy(ci_slot_status[ci_slot].text_char,list_appli->appli[i]->text_char,length_to_be_copied);
#endif
                /* Every thing is going well we can say the CAM is initalised */
                ci_slot_status[ci_slot].cam_status = CAM_INSERTION;
                /* Now we notify the application */
                cam_move_app_payload.ci_slot = ci_slot;
                /* CAM just inserted and initalised, we know the menu entry string now */
                cam_move_app_payload.enter_menu_string_length = ci_slot_status[ci_slot].menu_string_length;
                cam_move_app_payload.enter_menu_string=ci_slot_status[ci_slot].text_char;
                cam_move_app_payload.type = CAM_INSERTION;
                cam_move_app_payload.enabling = CAM_ENABLE;

                /* Enable the CAM */
/* #ifdef CI_DEBUG
                sprintf((char*)text,"\ncall HDICiSetOperatingMode CAM_ENABLED\n");
                CaOutputDebug(text);
#endif
                HDICiSetOperatingMode(CAM_ENABLED);*/

                /* We do not konw the CAM ca_system_id yet */
                    cam_move_app_payload.ca_system_id = 0xFFFF;
                /* Send the event to the application */
                status =(HDI_STATUS)CaOsEventSendToApp(EV_CA_CAM_STATUS, &cam_move_app_payload, sizeof(PL_CA_CAM_STATUS));
            }
            else
            {
                /* Error */
                status=NOT_OK;
            }
        }
    }
    return status;
}
/*******************************************************************************
 *
 *  Function Name : CORECiMmiOpen
 *  Description   : Informs the core that the CAM opened an MMI session.
 *
 *  Parameters    : UBYTE mmi_id: MMi session identifier.
 *                  : CI_MMI_NOTIFY_CLOSE_FCT ci_mmi_notify_close_fct :Callback
 *                  : function to becalled when the core informs the CAM that EPG
 *                  : removed the current MMI screen.
 *  Changes       :
 *  Returns       : TRUE on success FALSE otherwise.
 *
 ******************************************************************************/
#if CORE >= 40
HDI_STATUS CORECiMmiOpen(UBYTE mmi_id, USHORT slot_id)
#else
HDI_STATUS CORECiMmiOpen(UBYTE mmi_id)
#endif
{
    HDI_STATUS status=NOT_OK;
    USHORT mmi_number;
    BOOLEAN cam_enabled = FALSE;
#ifdef CI_DEBUG
    unsigned char text[100];

    sprintf((char*)text,"\nCORECiMmiOpen mmi_id:%d\n",mmi_id);
    CaOutputDebug(text);
#endif
    /* Get the global status of the CAM enabling */
    GetCamStatus(&cam_enabled);

    /* First check if CAM is enabled */
    if (cam_enabled == TRUE)
    {
        /* Find an available slot in the static mmi screens */
        mmi_number = FindMmiNumberAvailable();

        if (mmi_number != NO_MMI_ID)
        {
            /*  Initialise the mmi screen */
            InitialiseCamMmiScreen(mmi_number);
            /* Update the global structure */
            cam_mmi_screen[mmi_number].mmi_id = mmi_id;
            cam_mmi_screen[mmi_number].session_opened = TRUE;
#if CORE >= 40
			cam_mmi_screen[mmi_number].slot_id = slot_id;
#endif
            status = OK;
        }
        else
        {
            /* Too many mmi sessions opened without any close error ! */
            status=NOT_OK;
        }
    }
    return status;

}

/*******************************************************************************
 *
 *  Function Name : CORECiMmiClose
 *  Description   : When the CAM requests the current MMI be removed the
 *                  : HDI drivers will call this function.
 *
 *  Parameters    : UBYTE mmi_id: MMi session identifier.
 *  Changes       :
 *  Returns       : TRUE on success FALSE otherwise.
 *
 ******************************************************************************/
#if CORE >= 40
HDI_STATUS CORECiMmiClose(UBYTE mmi_id, USHORT slot_id)
#else
HDI_STATUS CORECiMmiClose(UBYTE mmi_id)
#endif
{
    HDI_STATUS status=NOT_OK;
    USHORT mmi_number;
    PL_CA_CAM_MSG_DISPLAY msg_display_app_payload;
    BOOLEAN cam_enabled = FALSE;
#ifdef CI_DEBUG
    unsigned char text[100];

    sprintf((char*)text,"\nCORECiMmiClose mmi_id:%d\n",mmi_id);
    CaOutputDebug(text);
#endif

    /* Get the global status of the CAM enabling */
    GetCamStatus(&cam_enabled);

    /* First check if CAM is enabled */
    if (cam_enabled == TRUE)
    {
        /* First find if a mmi screen matches the mmiID */
        mmi_number = FindMmiNumber(mmi_id);

        if (mmi_number != NO_MMI_ID)
        {
            /* ok we found one normal behaviour */

            /* Fill the structure to notify the application */
            msg_display_app_payload.mmi_tag = cam_mmi_screen[mmi_number].mmi_tag;
            msg_display_app_payload.mmi_id = mmi_id;
            msg_display_app_payload.msg_type = CI_API_MMI_REMOVE;

            /* Send the event to the application */
            status =(HDI_STATUS)CaOsEventSendToApp(EV_CA_CAM_MSG_DISPLAY, &msg_display_app_payload, sizeof(PL_CA_CAM_MSG_DISPLAY));

            /*  Initialise the mmi screen */
            status = InitialiseCamMmiScreen(mmi_number);
        }
        else
        {
            /* Strange TEAMLOG stack tries to close an MMI which is not opened */
            status=NOT_OK;
        }
    }
    return status;
}
/*******************************************************************************
 *
 *  Function Name : CORECiMmiCmd
 *  Description   : The HDI drivers will call this function every
 *                  : time a CAM sends any of the enquiry, menu or list objects.
 *
 *  Parameters    : UBYTE mmi_id: MMI session identifier.
 *                  : CI_MMI_MENU_LIST type: Type of display(CI_MMI_ENQUIRY,CI_MMI_MENU,
 *                  : CI_MMI_LIST)
 *                  : MMI_DATA *mmi_data: Data pointer structured
 *                  : by type (enquiry, menu, etc).
 *  Changes       :
 *  Returns       : TRUE on success FALSE otherwise.
 *
 ******************************************************************************/
#if CORE >= 40
HDI_STATUS CORECiMmiCmd (UBYTE          mmi_id,
						CI_MMI_TYPE     mmi_type,
						CI_MMI_DATA     *mmi_data,
						USHORT          slot_id)
#else
HDI_STATUS CORECiMmiCmd (UBYTE                        mmi_id,
                        CI_MMI_TYPE                    mmi_type,
                        CI_MMI_DATA                    *mmi_data)
#endif
{
    HDI_STATUS status=NOT_OK;
    USHORT mmi_number;
    USHORT length_to_be_copied;
    USHORT number_of_rows;
    PL_CA_CAM_MSG_DISPLAY msg_display_app_payload;
    USHORT i;
    UBYTE err;
    BOOLEAN cam_enabled = FALSE;
#ifdef CI_DEBUG
    unsigned char text[100];

    sprintf((char*)text,"\nCORECiMmiCmd mmi_id:%d,mmi_type %d\n",mmi_id,mmi_type);
    CaOutputDebug(text);
#endif

    /* Get the global status of the CAM enabling */
    GetCamStatus(&cam_enabled);

    /* First check if CAM is enabled */
    if (cam_enabled == TRUE)
    {
        /* Take the semaphore to be sure the mmi content won't be modified */
        OSSemPend(dvbci_mmi_sem, OS_NO_TIMEOUT, &err);

        /* First check if at least a CAM is inserted and initialised */
        for (i=0;i<NB_SLOT+1;i++)
        {
            /* Check if there is a CAM inserted in the slot i */

            if (CheckCamInserted(i)==TRUE)
            {
                if (CheckCamInitialised(i)==TRUE)
                {
                    status=OK;
                    break;
                }
            }
        }

        /* CAM inserted and initialised we can carry on */
        if (status==OK)
        {
            /* Check if the MMI session is really opened */
            mmi_number = FindMmiNumber(mmi_id);
            /* Ok we can copy the data mow */
            if (mmi_number != NO_MMI_NUMBER)
            {
                switch (mmi_type)
                {
                case CI_MMI_ENQUIRY:
                    /* Get a new tag for this screen */
                    cam_mmi_screen[mmi_number].mmi_tag = GetNewMmiTag();
                    cam_mmi_screen[mmi_number].mmi_type = CI_API_MMI_ENQUIRY;
                    /* Copy the enquiry content */
                    cam_mmi_screen[mmi_number].mmi_enq.len_answ = mmi_data->enq.len_answ;
                    cam_mmi_screen[mmi_number].mmi_enq.blind = mmi_data->enq.blind;
                    length_to_be_copied = min(mmi_data->enq.prompt.len,CAM_API_MMI_ROW_MAX_LENGTH);
                    cam_mmi_screen[mmi_number].mmi_enq.prompt.len = length_to_be_copied;
                    memcpy(cam_mmi_screen[mmi_number].mmi_enq.prompt.text,mmi_data->enq.prompt.text,length_to_be_copied);

                    /* Fill the structure to notify the application */
                    msg_display_app_payload.mmi_tag = cam_mmi_screen[mmi_number].mmi_tag;
                    msg_display_app_payload.mmi_id = mmi_id;
                    msg_display_app_payload.msg_type = CI_API_MMI_ENQUIRY;
                    /* It is neither a menu nor a list, so no nb_choice */
                    msg_display_app_payload.nb_choice = MMI_MENU_NO_CHOICE;

                    /* Send the event to the application */
                    status = (HDI_STATUS)CaOsEventSendToApp(EV_CA_CAM_MSG_DISPLAY, &msg_display_app_payload, sizeof(PL_CA_CAM_MSG_DISPLAY));
                    break;
                case CI_MMI_LIST:
                case CI_MMI_MENU:
                    /* Get a new tag for this screen */
                    cam_mmi_screen[mmi_number].mmi_tag = GetNewMmiTag();
                    cam_mmi_screen[mmi_number].mmi_type = mmi_type;
                    /* Copy the menu/list content */
                    number_of_rows=min(mmi_data->menu_list.nb_choice,NUMBER_MAX_OF_MENU_ROWS);
                    cam_mmi_screen[mmi_number].mmi_menu_list.nb_choice = number_of_rows;
                    for (i=0;i<(number_of_rows+NB_OF_HEADER_ROWS);i++)
                    {
                        length_to_be_copied = min(mmi_data->menu_list.item[i].len,CAM_API_MMI_ROW_MAX_LENGTH);
                        memcpy(cam_mmi_screen[mmi_number].mmi_menu_list.item[i].text,mmi_data->menu_list.item[i].text,length_to_be_copied);
                        cam_mmi_screen[mmi_number].mmi_menu_list.item[i].len=length_to_be_copied;
                    }
                    /* Fill the structure to notify the application */
                    msg_display_app_payload.mmi_tag = cam_mmi_screen[mmi_number].mmi_tag;
                    msg_display_app_payload.mmi_id = mmi_id;
                    msg_display_app_payload.msg_type = mmi_type;
                    /* It is either a menu or a list */
                    msg_display_app_payload.nb_choice = cam_mmi_screen[mmi_number].mmi_menu_list.nb_choice;

                    /* Send the event to the application */
                    status = (HDI_STATUS)CaOsEventSendToApp(EV_CA_CAM_MSG_DISPLAY, &msg_display_app_payload, sizeof(PL_CA_CAM_MSG_DISPLAY));
                    break;
                default:
                    /* Strange case error */
                    status = NOT_OK;
                    break;
                }
            }
            else
            {
                /* No mmi number matching the mmi_id */
                status = NOT_OK;
            }
        }
        else
        {
            /* CAM no initialised error */
            status = NOT_OK;
        }
        /* Release semaphore */
        OSSemPost(dvbci_mmi_sem);
    }
    return status;
}
/*******************************************************************************
 *
 *  Function Name : CORECiMmiTables
 *  Description   : Used to inform the CAM with the ASCII tables used by the STB
 *
 *  Parameters    : UBYTE *list_char_tables: Address of the list containing
 *                  : the tables account and type. The first byte of the list
 *                  : is the number of tables and the following bytes are the
 *                  : different tables of characters.
 *                  : ULONG max_size: Maximum size of allocated memory for the
 *                  : list_char_table pointer.
 *  Changes       :
 *  Returns       : None.
 *  NOTE          : Not called by current HDI drivers.
 ******************************************************************************/
#if CORE >= 40
HDI_STATUS CORECiMmiTables ( UBYTE *list_char_tables,
                             ULONG max_size,
                             USHORT slot_id)
#else
HDI_STATUS CORECiMmiTables (UBYTE *list_char_tables,
                            ULONG max_size)
#endif
{
    HDI_STATUS status=NOT_OK;
#ifdef CI_DEBUG
    unsigned char text[100];

    sprintf((char*)text,"\nCORECiMmiTables nb_tables:%d,first table %d\n",list_char_tables[0],list_char_tables[1]);
    CaOutputDebug(text);
#endif

    if (max_size >= DEFAULT_CHARACTER_TABLE_SIZE)
    {
        /* Fill the output buffer */
        list_char_tables[LENGTH_INDEX] = DEFAULT_CHARACTER_TABLE_SIZE;
        list_char_tables[FIRST_TABLE_INDEX]= DEFAULT_CHARACTER_TABLE;
        status = OK;
    }
    else
    {
        status = NOT_OK;
    }

    return status;
}
#endif    /*CI_SUPPORT*/


