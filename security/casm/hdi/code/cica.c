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
*  Project Name        :  FTA SPACE TV
*  Task/Module Name    :  Common Interface ca
*  File Name           :  CiCa.c
*  Author              :  Didier Convenant
*  Originated          :  03  March 2004
*
*  Description         :  Manage the common interface conditional access.
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*
*     - v1.0        Initial version.
*
*  $Revision:   1.2  $$Author:   prakashk  $$Date:   Apr 02 2007 19:15:56  $
*
******************************************************************************/


/*****************************************************************************/
/* include files                                                             */
/*****************************************************************************/

#include <time.h>
#include <string.h>
#ifdef CI_DEBUG
#include <stdio.h>
#endif

#ifdef    CI_SUPPORT
#include "type.h"
#include "ucos.h"
#include "apitype.h"
#include "ca_core.h"
#include "apicagen.h"
#include "_n3t008.h"
#include "hdicicam.h"
#include "apicaci.h"
#include "can3app.h"
#include "ci_ca.h"
#include "ci_mmi.h"
#include "cinvram.h"
#include "caoshndl.h"
#include "coredbg.h"
#include "sub_mon.h"
#include "apixdbg.h"

/*****************************************************************************/
/* #defines                                                                  */
/*****************************************************************************/
#define NUMBER_MAX_OF_PIDS      (4)
#define CI_NO_PID               (0xFFFF)
#define X_CONNECTION_NULL       (0)
/*****************************************************************************/
/* typedefs - emunerations                                                   */
/*****************************************************************************/
typedef struct pmt_ci_info
{
    /* Array containing the ES pid in the pmt */
    USHORT    pid[NUMBER_MAX_OF_PIDS];
    USHORT    number_of_pid;
    BOOLEAN nds_ca_system_id;
    BOOLEAN cam_ca_system_id;
} PMT_CI_INFO;
/*****************************************************************************/
/* typedefs - structs / unions etc                                           */
/*****************************************************************************/

/*****************************************************************************/
/* data definitions                                                          */
/*****************************************************************************/

/* Define the global state of the CAM conditional access resource */
CAM_CA_STATE Cam_Ca_State;

/* List of ca system id supported by the CAM(s) */
CAM_CA_SYSTEM_ID_LIST Cam_Ca_System_Id_List;

/* List of the ES pid in the pmt */
PMT_CI_INFO Ci_Pmt_Pid;

/* Used to know it CAM is enabled or not */
static BOOLEAN              cam_enabled_status;
extern CI_SLOT_INFO         ci_slot_status[];

BOOLEAN    IsPidInCamList(USHORT pid);
#ifdef CI_DEBUG
extern void CaOutputDebug(unsigned char *text);
#endif
extern void ProcessClearModeOsd(TAG connection, UBYTE osd_number);

extern NDS_STATUS GetLiveXconnection(TAG *connection);

#ifdef CI_SUPPORT
extern void StartCIService(TAG connection);

#ifdef CI_BCM7325_SUPPORT
extern void SubmonCamUnrouting(void);
#endif

#endif /* CI_SUPPORT */

#if CORE >= 40
typedef enum cam_route_stat
{
    CAM_ROUTED,
    CAM_UNROUTED
} CAM_ROUTE_STATUS;

typedef struct ci_slot_tuner_info
{
    UBYTE                       num_tuner_dev;         /* Number of tuners */
    DEVICE_NO                   tuner_id[MAX_TUNERS]; /* Tuner Ids */
    BOOLEAN                     cam_slot_inserted;     /* Slot status */
} CI_SLOT_TUNER_INFO;

typedef struct ci_slot_tuner_route_info
{
    CAM_ROUTE_STATUS            cam_route_status;
    DEVICE_NO                   tuner_id;
} CI_SLOT_TUNER_ROUTE_INFO;

CI_SLOT_TUNER_INFO f_slot_tuner_info[NB_SLOT];
CI_SLOT_TUNER_ROUTE_INFO f_slot_tuner_route_info[NB_SLOT];
#endif /* CORE >= 40*/


/*****************************************************************************/
/* function prototypes                                                       */
/*****************************************************************************/

/*****************************************************************************/
/* local macros                                                              */
/*****************************************************************************/
#define min(a,b)            (((a) < (b)) ? (a) : (b))

#if CORE >= 40


CAM_CA_STATE GetCamState(void)
{
    return Cam_Ca_State;
}


/*******************************************************************************
 *
 *  Function Name : CamSlotTunerInfoInit
 *  Description     : This function initialises the Slot capabilities and the Routing Information
 *  Parameters      : None
 *  Returns         : None.
 *
 ******************************************************************************/
void CamSlotTunerInfoInit(void)
{
    UBYTE count1,count2;

    for(count1=0; count1<NB_SLOT; count1++)
    {
        /*slot Capabilities info array initialization */
        f_slot_tuner_info[count1].num_tuner_dev = INVALID_NO_OF_TUNERS;

        for(count2=0; count2<MAX_TUNERS; count2++)
        {
            f_slot_tuner_info[count1].tuner_id[count2] = INVALID_TUNER_ID;
        }
        f_slot_tuner_info[count1].cam_slot_inserted = FALSE;

        /* slot-tuner route info initilisation */
        f_slot_tuner_route_info[count1].cam_route_status = CAM_UNROUTED;
        f_slot_tuner_route_info[count1].tuner_id = INVALID_TUNER_ID;
    }

}
#endif /* CORE>=40 */

/*******************************************************************************
 *
 *  Function Name : CORECiSlotCapabilites
 *  Description     : This function notifies CASM of which tuners can be connected to CI slot
 *  Parameters      : slot_id, num_of_tuner_devices, array_of_tuner_numbers
 *  Returns         : OK, NOT_OK, PARAMETER_ERROR
 *
 ******************************************************************************/
HDI_STATUS CORECiSlotCapabilites(USHORT slot_id,
                                 UBYTE num_of_tuner_devices,
                                 DEVICE_NO* array_of_tuner_numbers)
{
    HDI_STATUS status=NOT_OK;
    UBYTE count;
#ifdef CI_DEBUG
    unsigned char text[100];

    sprintf((char*)text,"\nCORECiSlotCapabilites\n");
    CaOutputDebug(text);
#endif

    if ( ( slot_id >= NB_SLOT ) || (num_of_tuner_devices == 0 ) || ( array_of_tuner_numbers == NULL ) )
    {
        status = PARAMETER_ERROR;
    }
    else
    {
        status = OK;

#if CORE >= 40
        f_slot_tuner_info[slot_id].num_tuner_dev = num_of_tuner_devices;

        for(count=0; count<num_of_tuner_devices; count++)
        {
            f_slot_tuner_info[slot_id].tuner_id[count] = array_of_tuner_numbers[count];
        }
#endif /* CORE>=40 */
    }

    return status;
}

/*******************************************************************************
 *
 *  Function Name : CORECiCaRegister
 *  Description   : This function tells the core the DVB-CI CA support resource
 *                  : is opened by the CAM.
 *  Parameters    : CI_CA_NOTIFY_PMT_FCT ci_ca_notify_pmt_fct:callback function
 *                  : to be called by the core when there is a channel change.
 *  Changes       :
 *  Returns       : OK on success NOT_OK otherwise.
 *
 ******************************************************************************/
HDI_STATUS CORECiCaRegister(void)
{
    HDI_STATUS status=NOT_OK;
    BOOLEAN cam_enabled = FALSE;
#ifdef CI_DEBUG
    unsigned char text[100];

    sprintf((char*)text,"\ncorecicaregister\n");
    CaOutputDebug(text);
#endif

    /* Get the global status of the CAM enabling */
    GetCamStatus(&cam_enabled);
    if (cam_enabled == TRUE)
    {
        if (Cam_Ca_State==CAM_CA_NO_INIT)
        {
            /* Change the state of the CAM conditional access resource */
            Cam_Ca_State=CAM_CA_REGISTERED;
            status=OK;
        }
        else
        {
            /* Strange CAM registered twice without unregistered */
            status=NOT_OK;
        }
    }
    else
    {
        status=NOT_OK;
    }
    return status;
}
/*******************************************************************************
 *
 *  Function Name : CORECiCaLstCaSystemId
 *  Description   : This function gives information about the CA system Ids
 *                  : used by the CAM(s).
 *
 *  Parameters    : USHORT *list:Pointer to the CA system ID list
 *                  : provided by the CAM(s).
 *                  : USHORT nb_ca_system_id: Number of CA system ID in the list
 *  Changes       :
 *  Returns       : OK on success NOT_OK otherwise.
 *
 ******************************************************************************/
HDI_STATUS CORECiCaListCaSystemId (    USHORT *list,
                                    USHORT nb_ca_system_id)
{
    USHORT length_to_be_copied;
    USHORT cam_ca_system_id_length;
    HDI_STATUS status=NOT_OK;
    BOOLEAN cam_enabled = FALSE;
    TAG connection;
#ifdef CI_DEBUG
    unsigned char text[100];
    int i;
    sprintf((char*)text,"\nCORECiCaListCaSystemId\n");
    CaOutputDebug(text);
#endif

#ifdef CI_BCM7325_SUPPORT
    PL_CA_CAM_STATUS cam_move_app_payload;
#endif

    /* Get the global status of the CAM enabling */
    GetCamStatus(&cam_enabled);
    if (cam_enabled == TRUE)
    {
        if ( (Cam_Ca_State==CAM_CA_REGISTERED) || (Cam_Ca_State==CAM_CA_NEED_PMT) )
        {
            /* Change the state of the CAM conditional access resource */
            Cam_Ca_State=CAM_CA_NEED_PMT;

            cam_ca_system_id_length = nb_ca_system_id;
            length_to_be_copied=min(cam_ca_system_id_length,NUMBER_MAX_OF_CA_SYSTEM_ID);
            Cam_Ca_System_Id_List.number_of_ca_system_id=length_to_be_copied;
            memcpy(Cam_Ca_System_Id_List.cam_ca_system_id,list,length_to_be_copied*sizeof(USHORT));
#ifdef CI_DEBUG
            for (i = 0; i < Cam_Ca_System_Id_List.number_of_ca_system_id; i++)
               CASM_CI_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CORECiCaListCaSystemId"," ca_id[%d] - 0x%X",i, Cam_Ca_System_Id_List.cam_ca_system_id[i]));
#endif

#ifdef CI_BCM7325_SUPPORT
            /* Notify EPG a CAM is inserted (Only for NewCo) */
            cam_move_app_payload.ci_slot = 0;
            /* CAM just inserted but not inialised yet, we do not know the menu entry string */
            cam_move_app_payload.enter_menu_string_length = NO_MENU_STRING_LENGTH;
            cam_move_app_payload.type = CAM_INSERTION;
            cam_move_app_payload.enabling = CAM_ENABLE;

            /* We do not konw the CAM ca_system_id yet */
            cam_move_app_payload.ca_system_id = 0xFFFF;
            /* Send the event to the application */
            status =(HDI_STATUS)CaOsEventSendToApp(EV_CA_CAM_STATUS, &cam_move_app_payload, sizeof(PL_CA_CAM_STATUS));
#endif
            status = OK;
            if (CheckCamPermission(Cam_Ca_System_Id_List.cam_ca_system_id,Cam_Ca_System_Id_List.number_of_ca_system_id) == TRUE)
            {
                /* Check if we must display a mot authorised ODS */
                if (Ci_Pmt_Pid.cam_ca_system_id == TRUE)
                {
                    ProcessClearModeOsd(X_CONNECTION_NULL,VIEWING_PERMITTED);
                }
                /* CAM authorised we have try to descramble if tuned */
                if (Ci_Pmt_Pid.number_of_pid !=0)
                {

                    /* Non nds service request the CAM to descramble */
#if CORE >= 40
#ifndef CI_BCM7325_SUPPORT
                    if(!IsSlotRouted(0))
#endif
                    {
                        status = GetLiveXconnection(&connection);
                        if(status == OK)
                        {
                            /* Depending on the aconnection, Get the service information and
                             * do the appropriate Routing for the CI service.
                             */
                            StartCIService(connection);
                        }
                    }
#ifndef CI_BCM7325_SUPPORT
                    else
                    {
                        /* this means CARD was removed */
                        status = HDICiStartDescramble(Ci_Pmt_Pid.pid,(UBYTE)Ci_Pmt_Pid.number_of_pid,0);
                }
#endif /* CI_BCM7325_SUPPORT */

#else /* Core_3_1 part */
#ifdef CI_DEBUG
                    sprintf((char*)text,"\ncall HDICiStartDescramble %d pids:",Ci_Pmt_Pid.number_of_pid);
                    for (i=0;i<Ci_Pmt_Pid.number_of_pid;i++)
                        sprintf((char*)text,"%s, 0x%02x",text,Ci_Pmt_Pid.pid[i]);
                    CaOutputDebug(text);
#endif

                    HDICiStartDescramble(Ci_Pmt_Pid.pid,(UBYTE)Ci_Pmt_Pid.number_of_pid);
#endif
                }
            }
        }
        else
        {
            /* Strange CAM state */
            status=NOT_OK;
        }
    }
    else
    {
        status=NOT_OK;
    }
    return status;
}
/*******************************************************************************
 *
 *  Function Name : CORECiCaUnregister
 *  Description   : This function is used to notify the core the conditionnal
 *                  : access resource is not available anymore.
 *
 *  Parameters    : None.
 *  Changes       :
 *  Returns       : OK on success NOT_OK otherwise.
 *
 ******************************************************************************/
HDI_STATUS CORECiCaUnregister(void)
{
    HDI_STATUS status=NOT_OK;

#ifdef CI_DEBUG
    unsigned char text[100];

    sprintf((char*)text,"\nCORECiCaUnregister\n");
    CaOutputDebug(text);
#endif

    /* Check if we must display a mot authorised ODS */
    if (Ci_Pmt_Pid.cam_ca_system_id == TRUE)
    {
        ProcessClearModeOsd(X_CONNECTION_NULL,VIEWING_PROHIBITED);
    }

    if ( (Cam_Ca_State==CAM_CA_REGISTERED) || (Cam_Ca_State==CAM_CA_NEED_PMT) )
    {
        /* Initialise all the ca CAM variables */
        status = CamCaInit();
    }
    else
    {
        /* Strange CAM state but initialise anyway */
        status = CamCaInit();
    }

    return status;
}

/*******************************************************************************
 *
 *  Function Name : CamCaInit
 *  Description   : Initialise the cam ca structures.
 *
 *  Parameters    : None.
 *  Changes       :
 *  Returns       : OK on success NOT_OK otherwise.
 *
 ******************************************************************************/
HDI_STATUS CamCaInit(void)
{
    HDI_STATUS status=NOT_OK;
    int i;

    /* Initialise the state of the CAM conditional access resource */
    Cam_Ca_State=CAM_CA_NO_INIT;

    /* Initialise the CAM ca system ID list */
    Cam_Ca_System_Id_List.number_of_ca_system_id = 0;

    /* Initialise the CAM ca systeme ID array */
    for (i=0;i<Cam_Ca_System_Id_List.number_of_ca_system_id;i++)
    {
        Cam_Ca_System_Id_List.cam_ca_system_id[i] = NO_CA_SYSTEM_ID;
    }

    status=OK;

    return status;

}

/*******************************************************************************
 *
 *  Function Name : CamChangeChannel
 *  Description   : Notify a CAM with channel change if needed.
 *
 *  Parameters    : UBYTE *Pmt :Pmt payload.
 *                  : USHORT PmtLength : BE CAREFUL the pmt to be sent to the
 *                  : CAM stack shall not contain the CRC. The length has to
 *                  : be updated.
 *  Changes       :
 *  Returns       : OK on success NOT_OK otherwise.
 *
 ******************************************************************************/
NDS_STATUS CamChangeChannel(UBYTE *pmt,USHORT pmt_length)
{
    NDS_STATUS status=NOT_OK;
    USHORT notify_pmt_length;
#ifdef CI_DEBUG
    int i;
    unsigned char text[100];
#endif

#ifdef CI_BCM7325_SUPPORT
    PL_CA_CAM_STATUS cam_move_app_payload;
#endif /* CI_BCM7325_SUPPORT */

    notify_pmt_length = pmt_length + PMT_HEADER_LENGTH - CRC_LENGTH;

#ifndef CI_BCM7325_SUPPORT
    /* Now check if there is an NDS ca id in the service */
    if (Ci_Pmt_Pid.nds_ca_system_id == TRUE)
    {
#ifdef CI_DEBUG
        sprintf((char*)text,"\nCamChangeChannel: call HDICiStopDescramble\n");
        CaOutputDebug(text);
#endif
        /* NDS service stop descrambling */
#if CORE >= 40
        HDICiStopDescramble(0);
#else
        HDICiStopDescramble();
#endif
    }
    else
#else
    if (IsSlotRouted(0))
#endif /* CI_BCM7325_SUPPORT */
    {
#ifdef CI_DEBUG
    sprintf((char*)text,"\ncall HDICiNotifyCamPmt length :%d\n",notify_pmt_length);
    CaOutputDebug(text);
#endif

    /* Notify the CAM stack with the pmt */
#if CORE >= 40
    HDICiNotifyCamPmt(pmt,notify_pmt_length,0);
#else
    HDICiNotifyCamPmt(pmt,notify_pmt_length);
#endif
    /* We do not care if the ca system ids of the PMT do not match the CAMs ones
        as the CAM(s) will act in consequence */
        if (Cam_Ca_State==CAM_CA_NEED_PMT)
        {
#ifdef CI_DEBUG
            sprintf((char*)text,"\ncall HDICiStartDescramble %d pids:",Ci_Pmt_Pid.number_of_pid);
            for (i=0;i<Ci_Pmt_Pid.number_of_pid;i++)
                sprintf((char*)text,"%s, 0x%02x",text,Ci_Pmt_Pid.pid[i]);
            CaOutputDebug(text);
#endif
            /* Non nds service request the CAM to descramble */
#if CORE >= 40
            HDICiStartDescramble(Ci_Pmt_Pid.pid,(UBYTE)Ci_Pmt_Pid.number_of_pid,0);
#else
            HDICiStartDescramble(Ci_Pmt_Pid.pid,(UBYTE)Ci_Pmt_Pid.number_of_pid);
#endif

#ifdef CI_BCM7325_SUPPORT
            /* Notify EPG a CAM is inserted (Only for NewCo) */
            cam_move_app_payload.ci_slot = 0;
            /* CAM just inserted but not inialised yet, we do not know the menu entry string */
            cam_move_app_payload.enter_menu_string_length = NO_MENU_STRING_LENGTH;
            cam_move_app_payload.type = CAM_INSERTION;
            cam_move_app_payload.enabling = CAM_ENABLE;
            CASM_CI_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CamChangeChannel", "sending CAM_INSERTION to EPG"));
            /* We do not konw the CAM ca_system_id yet */
            cam_move_app_payload.ca_system_id = 0xFFFF;
            /* Send the event to the application */
            status =(HDI_STATUS)CaOsEventSendToApp(EV_CA_CAM_STATUS, &cam_move_app_payload, sizeof(PL_CA_CAM_STATUS));
#endif
            status=OK;
        }
        else
        {
            status = NOT_OK;
        }
    }

    return status;
}

/*******************************************************************************
 *
 *  Function Name : CamInit
 *  Description   : Initialise core cam.
 *
 *  Parameters    : None.
 *  Changes       :
 *  Returns       : OK on success NOT_OK otherwise.
 *
 ******************************************************************************/
HDI_STATUS CamInit(void)
{
    HDI_STATUS status=NOT_OK;
#ifdef CI_DEBUG
    unsigned char text[100];
#endif
    /* First initialise the cam mmi */
    status=MmiInit();
    if (status==OK)
    {
        /* Initialise the cam ca */
        status=CamCaInit();

#if CORE >= 40
        CamSlotTunerInfoInit();
#endif /* CORE>=40 */

#ifdef CI_DEBUG
                sprintf((char*)text,"\ncall HDICiInit\n");
                CaOutputDebug(text);
#endif
                /* Initialise the CAM stack */
                status = HDICiInit();
    }
    else
    {
        /* Init failed */
        status=NOT_OK;
    }


    return status;

}

/*******************************************************************************
 *
 *  Function Name : EnableCam
 *  Description   : Used to inform the CASM that CAM is enabled
 *
 *  Parameters    : BOOLEAN cam_enabling: TRUE CAM is enabled FALSE CAM
 *                    is disabled.
 *  Changes       :
 *  Returns       : NDS_STATUS.
 *
 ******************************************************************************/
NDS_STATUS EnableCam(BOOLEAN cam_enabling)
{
    NDS_STATUS status=NOT_OK;
    PL_CA_CAM_STATUS cam_move_app_payload;
    CA_ATTRIBUTE ca_attr;
    BOOLEAN smart_card_ready=FALSE;
    BOOLEAN cam_enabled;
    UBYTE osd_number = VIEWING_PROHIBITED;

#ifdef CI_BCM7325_SUPPORT
    TAG connection;
#endif /* CI_BCM7325_SUPPORT */

    int i;
#ifdef CI_DEBUG
    unsigned char text[100];
#endif
    status = OK;

    if(CORE_IsCardRequiredForCAM())
    {
        /* Now get the smart card status */
        if (CA_GetAttribute(CA_SMART_CARD_STATUS, &ca_attr) != NULL)
        {
            if (ca_attr.ca_smart_card_status == CA_CARD_READY)
            {
                /* A valid smart card is inserted */
                smart_card_ready=TRUE;
            }
            else
            {
                /* No smart card or invalid one is inserted */
                smart_card_ready=FALSE;
            }
        }
        else
        {
            /* Smart Card is not ready */
            smart_card_ready=FALSE;
        }
    }
    else
    {
        /* A valid smart card is inserted */
        smart_card_ready=TRUE;
    }


    for (i=0;i<NB_SLOT;i++)
    {
        cam_move_app_payload.enter_menu_string_length = NO_MENU_STRING_LENGTH;
        cam_move_app_payload.type = CAM_INITIALISING;

        CASM_CI_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "EnableCam","cam_enabling - %d, smart_card_ready - %d", cam_enabling, smart_card_ready));

        if ( (cam_enabling == TRUE) && (smart_card_ready == TRUE) )
        {
            cam_move_app_payload.enabling = CAM_ENABLE;
            cam_enabled=TRUE;
            /* Update the global cam status variable */
            SetCamStatus(cam_enabled);
        }
        else
        {
 #if defined (ENABLE_USBCAM_SUPPORT)
            /*Incase of USB CAM unplug if the CAM is enabled in NVRAM then notify EPG that CAM is enabled else CAM is disabled*/
            if(CheckCamEnablingStatus() == TRUE)
            {
                 cam_move_app_payload.enabling = CAM_ENABLE;
            }
            else
#endif
           {
                 cam_move_app_payload.enabling = CAM_DISABLE;
           }
            /* Update the global cam status variable */
            cam_enabled=FALSE;
            SetCamStatus(cam_enabled);
        }
        cam_move_app_payload.type = CAM_EXTRACTION;
        cam_move_app_payload.ci_slot = (USHORT)i;

        /* We do not konw the CAM ca_system_id yet */
        cam_move_app_payload.ca_system_id = 0xFFFF;
        /* Send the event to the application */
        status = (NDS_STATUS)CaOsEventSendToApp(EV_CA_CAM_STATUS, &cam_move_app_payload, sizeof(PL_CA_CAM_STATUS));

        /* If a CAM is already inserted notify the application as the COREInsertModule won't be called again */
        if ( (ci_slot_status[i].cam_status == CAM_INITIALISING) && (cam_enabled == TRUE) )
        {
#ifndef CI_BCM7325_SUPPORT /* Not Reqd for NewCo */
            /* Notify EPG a CAM is inserted */
            cam_move_app_payload.ci_slot = (USHORT)i;
            /* CAM just inserted but not inialised yet, we do not know the menu entry string */
            cam_move_app_payload.enter_menu_string_length = NO_MENU_STRING_LENGTH;
            cam_move_app_payload.type = CAM_INITIALISING;
            cam_move_app_payload.enabling = CAM_ENABLE;
            /* We do not konw the CAM ca_system_id yet */
            cam_move_app_payload.ca_system_id = 0xFFFF;
            /* Send the event to the application */
            status = (NDS_STATUS)CaOsEventSendToApp(EV_CA_CAM_STATUS, &cam_move_app_payload, sizeof(PL_CA_CAM_STATUS));
#endif
        }
        /* If a CAM is still inserted when it's disabled reset the stat to CAM_INITIALISING */
        if ( ( (ci_slot_status[i].cam_status == CAM_INSERTION) || (ci_slot_status[i].cam_status == CAM_INITIALISING) )
            && (cam_enabled == FALSE) )
        {
            ci_slot_status[i].cam_status = CAM_INITIALISING;
        }
    }
        /* Now we can tell the HDI drivers the new CI status */
    if (cam_enabled == TRUE)
    {
#ifdef CI_DEBUG
        sprintf((char*)text,"\ncall HDICiSetOperatingMode CAM_ENABLED\n");
        CaOutputDebug(text);
#endif
        /* Enable the CAM */
        HDICiSetOperatingMode(CAM_ENABLED);
#ifdef CI_BCM7325_SUPPORT
        /* Since the PMT will not be updated to CAM for BCM7325,
         * forcefully checking for the PMT thro StartCIService
         * If the PMT is for other CA, then Routes the CAM.
         */

        status = GetLiveXconnection(&connection);
        if (status == OK)
        {
            StartCIService(connection);
        }
#endif
       /* Check if we must display a mot authorised ODS */
        if (Ci_Pmt_Pid.cam_ca_system_id == TRUE)
        {
            ProcessClearModeOsd(X_CONNECTION_NULL,VIEWING_PERMITTED);
        }

    }
    else
    {
#ifdef CI_DEBUG
        sprintf((char*)text,"\ncall HDICiSetOperatingMode CAM_DISABLE");
        CaOutputDebug(text);
#endif
        /* Disable the CAM */
        HDICiSetOperatingMode(CAM_DISABLED);

        /* Reset ca structure */
        CamCaInit();
        /* Check if we must display a not authorised ODS */
#if defined (ENABLE_USBCAM_SUPPORT)
        /* CAM is disabled on USB CAM unplugged. The USB unplugged notification handles the 
        user messagging. so no need to generate Not Authorised OSD */
        osd_number = VIEWING_PERMITTED;
#endif
        if (Ci_Pmt_Pid.cam_ca_system_id == TRUE)
        {
            ProcessClearModeOsd(X_CONNECTION_NULL,osd_number);
        }
    }

    return status;
}
/*******************************************************************************
 *
 *  Function Name : AddPidForCam
 *  Description   : Add an ES pid to the list.
 *
 *  Parameters    : USHORT pid :Pid to be added to the list.
 *  Changes       :
 *  Returns       : TRUE on success FALSE otherwise
 *
 ******************************************************************************/
BOOLEAN AddPidForCam(USHORT pid)
{
    BOOLEAN status=FALSE;

    /* Check if we do not reach the limit */
    if (Ci_Pmt_Pid.number_of_pid<NUMBER_MAX_OF_PIDS)
    {
        /* First check if this pid is already in the list */
        if (IsPidInCamList(pid) == FALSE)
        {
            Ci_Pmt_Pid.pid[Ci_Pmt_Pid.number_of_pid]=pid;
            Ci_Pmt_Pid.number_of_pid++;
            status=TRUE;
        }
        else
        {
            /* The pid is already in the list */
            status=FALSE;
        }
    }
    else
    {
        status=FALSE;
    }

    return status;
}
/*******************************************************************************
 *
 *  Function Name : ResetPidForCam
 *  Description   : Reset the list.
 *
 *  Parameters    : None.
 *  Changes       :
 *  Returns       : TRUE on success FALSE otherwise
 *
 ******************************************************************************/
BOOLEAN    ResetPidForCam(void)
{
    BOOLEAN status=FALSE;
    int i;

    /* Initialise the pid array */
    for (i=0;i<NUMBER_MAX_OF_PIDS;i++)
    {
        Ci_Pmt_Pid.pid[i]=CI_NO_PID;
    }
    Ci_Pmt_Pid.number_of_pid = 0;
    Ci_Pmt_Pid.nds_ca_system_id = FALSE;
    Ci_Pmt_Pid.cam_ca_system_id = FALSE;

    status=TRUE;

    return status;
}
/*******************************************************************************
 *
 *  Function Name : IsPidInCamList
 *  Description   : Checks if a specific pid is in the list.
 *
 *  Parameters    : USHORT pid :Pid to be added to the list.
 *  Changes       :
 *  Returns       : TRUE if pid is present FALSE otherwise
 *
 ******************************************************************************/
BOOLEAN    IsPidInCamList(USHORT pid)
{
    BOOLEAN status=FALSE;
    int i;

    for (i=0;i<NUMBER_MAX_OF_PIDS;i++)
    {
        if (Ci_Pmt_Pid.pid[i]==pid)
        {
            status=TRUE;
            break;
        }
    }

    return status;
}
/*******************************************************************************
 *
 *  Function Name : SetNdsCaForCam
 *  Description   : Set the pid list with an nds ca id.
 *
 *  Parameters    : None.
 *  Changes       :
 *  Returns       : TRUE on success FALSE otherwise
 *
 ******************************************************************************/
BOOLEAN SetNdsCaForCam(void)
{
    BOOLEAN status=FALSE;

    Ci_Pmt_Pid.nds_ca_system_id=TRUE;
    status=TRUE;

    return status;
}
/*******************************************************************************
 *
 *  Function Name : SetCamCaForCam
 *  Description   : Set the pid list with an cam ca id.
 *
 *  Parameters    : None.
 *  Changes       :
 *  Returns       : TRUE on success FALSE otherwise
 *
 ******************************************************************************/
BOOLEAN SetCamCaForCam(BOOLEAN cam_enabled)
{
    BOOLEAN status=FALSE;

    Ci_Pmt_Pid.cam_ca_system_id = cam_enabled;
    status=TRUE;

    return status;
}
/*******************************************************************************
 *
 *  Function Name : IsCamCaPresent
 *  Description   : Tells if the one of the CA ID CAM is present in the current
 *                    service..
 *
 *  Parameters    : None.
 *  Changes       :
 *  Returns       : TRUE if present FALSE otherwise
 *
 ******************************************************************************/
BOOLEAN IsCamCaPresent(void)
{
    BOOLEAN status=FALSE;

    status = Ci_Pmt_Pid.cam_ca_system_id;

    return status;
}

/*******************************************************************************
 *
 *  Function Name : SetCamStatus
 *  Description   : Set the global variable informing if the CAM is enabled
 *                  or not.
 *
 *  Parameters    : cam_enabled: CAM status to be set.
 *  Changes       :
 *  Returns       : TRUE on success FALSE otherwise
 *
 ******************************************************************************/
BOOLEAN SetCamStatus(BOOLEAN cam_enabled)
{
    BOOLEAN status=FALSE;

    cam_enabled_status = cam_enabled;
    status = TRUE;

    return status;

}
/*******************************************************************************
 *
 *  Function Name : GetCamStatus
 *  Description   : Get the global variable informing if the CAM is enabled
 *                  or not.
 *
 *  Parameters    : cam_enabled: CAM status to be got.
 *  Changes       :
 *  Returns       : TRUE on success FALSE otherwise
 *
 ******************************************************************************/
BOOLEAN GetCamStatus(BOOLEAN *cam_enabled)
{
    BOOLEAN status=FALSE;

    *cam_enabled = cam_enabled_status;
    status = TRUE;

    return status;

}

/*******************************************************************************
 *
 *  Function Name : ActionCasm_EnableCam
 *  Description   : Enable CAM if not yet enabled
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
void ActionCasm_EnableCam(BOOLEAN * state)
{
    BOOLEAN cam_required_card = *state;
    BOOLEAN cam_enabling_nvram_status = FALSE;

    if(cam_required_card == FALSE)
    {
        /* CQ 765487 Enable CAM by default only if ENABLE_CI_SLOT_BY_DEFAULT_WITHOUT_EMM
           is defined */
#ifdef ENABLE_CI_SLOT_BY_DEFAULT_WITHOUT_EMM
        EnableCam(TRUE);
#else
        /* CQ1117394: Check the EMM cam enabling status in nvram and do the action
           accordingly */
        /* Let's check in NVRAM if the CAM is enabled or not */
        cam_enabling_nvram_status = CheckCamEnablingStatus();

        /* Set the global variable about the CAM status */
        SetCamStatus(cam_enabling_nvram_status);
        EnableCam(cam_enabling_nvram_status);
#endif
    }
}

#if CORE >= 40

NDS_STATUS CamGetSlotState(USHORT slot_id, BOOLEAN *pstate)
{
    STATUS status = NOT_OK;

    if(slot_id < NB_SLOT)
    {
        *pstate = f_slot_tuner_info[slot_id].cam_slot_inserted;
        status = OK;
    }

    return status;
}


/*******************************************************************************
 *
 *  Function Name : CamSetSlotState
 *  Description     : The CAM state is updated when the CAM is inserted/removed
 *  Parameters      : slot_id,state
 *  Returns         : status
 *
 ******************************************************************************/
NDS_STATUS CamSetSlotState(USHORT slot_id, BOOLEAN state)
{
    STATUS status = NOT_OK;

    if(slot_id < NB_SLOT)
    {
        f_slot_tuner_info[slot_id].cam_slot_inserted = state;
        status = OK;
    }

    return status;
}

/*******************************************************************************
 *
 *  Function Name : CamGetFreeSlots
 *  Description     : Gets the CAM Free Slot id's
 *  Parameters      : slot_id - output parameter
 *  Returns         : status
 *
 ******************************************************************************/
NDS_STATUS CamGetFreeSlots(USHORT *num_slots,USHORT *slot_id)
{
    STATUS status = NOT_OK;
    UBYTE count;
    USHORT slotCount=0;

    for(count=0; count<NB_SLOT; count++)
    {
        /* Get the Slot id for the Inserted and Unrouted CAM */
        if((f_slot_tuner_info[count].cam_slot_inserted == TRUE) &&
            (f_slot_tuner_route_info[count].cam_route_status == CAM_UNROUTED))
        {
            slot_id[count] = count;
            slotCount++;
        }
    }
    if(slotCount != 0)
    {
        *num_slots = slotCount;
        status = OK;
    }

    return status;
}

/*******************************************************************************
 *
 *  Function Name : CamRouting
 *  Description     : Attach tuner to a CI slot
 *  Parameters      : Connection
 *  Returns         : status
 *
 ******************************************************************************/
NDS_STATUS CamRouting(TAG connection)
{
    DEVICE_NO tuner_no;
    NDS_STATUS status = NOT_OK;
    UBYTE count;
    USHORT num_slots;
    USHORT slot_id[NB_SLOT];

    #ifdef CI_BCM7325_SUPPORT
        PL_CA_CAM_STATUS cam_app_payload;
    #endif /* CI_BCM7325_SUPPORT */

    status = CORE_GetTunerUsed((ULONG)connection, &tuner_no);
    if(status == OK)
    {
        status = CamGetFreeSlots(&num_slots,slot_id);

        if(status == OK)
        {
            while(num_slots != 0)
            {
                for(count=0; count<f_slot_tuner_info[slot_id[num_slots-1]].num_tuner_dev; count++)
                {
                    /* If tuner associated with the xconnection matches with the one specified
                    * in the Capabilities , Route the slot to the tuner
                    */
                    if(f_slot_tuner_info[slot_id[num_slots - 1]].tuner_id[count] == tuner_no)
                    {
#ifdef CI_BCM7325_SUPPORT
                                                status = X_SetStandbyStatus(STANDBY_MODE_FREEZE);
#endif
                        status = HDICiRouteSlot(tuner_no,slot_id[num_slots-1]);

                                                CASM_CI_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CamRouting", "<FREEZE called> HDICiRouteSlot(slot - %d) status - %d", slot_id[num_slots-1], status));


                        if(status == OK)
                        {
                            /* Maintain the Slot-Tuner routing information */
                            f_slot_tuner_route_info[slot_id[num_slots-1]].cam_route_status = CAM_ROUTED;
                            f_slot_tuner_route_info[slot_id[num_slots-1]].tuner_id = tuner_no;
#ifdef CI_BCM7325_SUPPORT /* Should be done only for NewCo. */

                                                        /* Notify EPG a CAM is inserted */
                                                        cam_app_payload.ci_slot = slot_id[num_slots-1];
                                                        /* CAM just inserted but not inialised yet, we do not know the menu entry string */
                                                        cam_app_payload.enter_menu_string_length = NO_MENU_STRING_LENGTH;
                                                        cam_app_payload.type = CAM_INITIALISING;
                                                        cam_app_payload.enabling = CAM_ENABLE;
                                                        /* We do not konw the CAM ca_system_id yet */
                                                        cam_app_payload.ca_system_id = 0xFFFF;

                                                        CASM_CI_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CamRouting", "Sending EV_CA_CAM_STATUS. Type - CAM_INITIALISING, cas_id - 0x%X", cam_app_payload.ca_system_id));

                                                        /* Send the event to the application */
                                                        status = (NDS_STATUS)CaOsEventSendToApp(EV_CA_CAM_STATUS, &cam_app_payload, sizeof(PL_CA_CAM_STATUS));
#endif
                        }
                        break;
                    }
                }
                if(status == OK)
                {
                    break;  /* HDICiRouteSlot() successful for a particular slot */
                }
                else
                {
                    num_slots--;
                }
            }
        }
    }

    return (status);
}

/*******************************************************************************
 *
 *  Function Name : CamUnRouting
 *  Description     : Detach tuner from the CI slot
 *  Parameters      : Connection
 *  Returns         : status
 *
 ******************************************************************************/
NDS_STATUS CamUnRouting(TAG connection)
{
    DEVICE_NO tuner_no;
    NDS_STATUS status = NOT_OK;
    UBYTE count;

    status = CORE_GetTunerUsed((ULONG)connection, &tuner_no);
    if(status == OK)
    {
        /* If tuner associated with the xconnection matches with the one routed
        * earlier, then unroute the same
        */
        for(count=0; count<NB_SLOT; count++)
        {
            if(f_slot_tuner_route_info[count].tuner_id == tuner_no)
            {
                /* CQ875987 - Stop the CAM descrambling before disabling CAM routing as per HDI spec */
                #if CORE >= 40
                    HDICiStopDescramble(0);
                #else
                    HDICiStopDescramble();
                #endif
                status = HDICiUnRouteSlot(count);

                if(status == OK)
                {
                    f_slot_tuner_route_info[count].cam_route_status = CAM_UNROUTED;
                    f_slot_tuner_route_info[count].tuner_id = INVALID_TUNER_ID;

#ifdef CI_BCM7325_SUPPORT
                    status = X_SetStandbyStatus(STANDBY_MODE_UNFREEZE);

                    CASM_CI_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CamUnRouting", "STANDBY_MODE_UNFREEZE status - %d", status));

                    if (GetSlotStateForSubscription() == TRUE)
                    {
                        SubmonCamUnrouting();
                        SetSlotStateForSubscription(FALSE);
                    }
#endif
                }
                break;
            }
        }
    }
    return status;
}



BOOLEAN IsSlotRouted(USHORT slot_id)
{
    BOOLEAN status = FALSE;

    if(f_slot_tuner_route_info[slot_id].cam_route_status == CAM_ROUTED)
    {
        status = TRUE;
    }

    return status;
}

#endif /*  CORE >= 40 */
#endif /* CI_SUPPORT */

