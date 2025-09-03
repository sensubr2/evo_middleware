
/*****************************************************************************
 *  Copyright (c) 2009  : NDS Ltd
 *
 *  P R O P R I E T A R Y    &    C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name            :  MOR
 *  Task/Module Name        :  HDI to CDI Conversion Layer
 *  File Name               :  shim_panorama.c
 *  Author                  :
 *  Originated              :  17/Sept/2011
 *  Description             :  Support for Panorama Feature
 *
 ******************************************************************************
 *  Modification History  (Ref. CVS for Modification History)
 *  ---------------------------------------------------------------------------
 *  $Revision:   1.0  $$Author:   Abhiram Narayana  $$Date:   Sept 17 2011 12:50:00  $
 *******************************************************************************/
 /*
 CQ=>ULive01124747 - SHIM 2.0 changes for PANORAMA 2.68
 CQ=>ULive01265629 - Compilation breaks seen on STBS platform  v2.70
 CQ=>ULive01268110 - Crash observed on Record LED status update v2.74
 CQ=>ULive01274378 Changes in parameter name due to header file modification for Panorama v2.81
 CQ=>ULive01279234 ->provide the availability of HDCP support of the sink device to CORE 2.90
 Changed the return status for HDD STATUS - v2.96_CI_224
 CQ=> ULive01291867 - USB related changes to report the statistics to Panorama agent CI_231,CI_233
 CQ=> ULive01721808-interface for internal storage partition support CI_351
 CQ=> ULive02402985-Changes required to report additional params and fix for param values to be checked in
 */

#include <stdio.h>


#ifdef SHIM_CONFIG_PANORAMA_SUPPORT
#include <stdlib.h>
#include <stdint.h>
#include <string.h>
#include <stdbool.h>
#include "ucos.h"
#include "type.h"
#include "common.h"
#include "hditype.h"
#include "hdivideo.h"
#include "hdiusrio.h"
#include "shim_panorama.h"
#include "device.h"
#include "osw_iface.h"
#include "osw_pnp.h"
#include "hdievent.h"
#include "shim_debug.h"
#include "hdishim_av.h"
#include "hdmi.h"
#include "shim_hdmi.h"
#include "shim_utils.h"
#include "shim_ip_fe.h"

#include "shim_usrio_priv.h"

/*  typedefs, local enumerations */

PanoramaLEDMapping g_pn_tokens[MAX_LED_TOKENS] = {{"STANDBY",STANDBY_LED},
    {"COMMAND",COMMAND_LED},
    {"RECORD",RECORD_LED},
    {"ALARM",ALARM_LED},
    {"ONLINE",ONLINE_LED},
    {"MAIL",MAIL_LED},
    {"PLAY",PLAY_LED}};
/* data definitions local structs / unions etc. */
static bool f_panorama_initialized = FALSE; /*flag to check if panorama initialised or not*/
static bool is_userIO_file_read = FALSE;    /* flag to check if userIO file is read or not*/

DIAG_USB_PARAMS f_diag_usb_params[MAX_USB_NUM_DEV];     /*Initialisation of DIAG USB PARAMS*/
DIAG_LED_PARAMS *f_diag_led_params;                     /*Initialisation of DIAG LED PARAMS*/
static DIAG_HDD_PARAMS f_diag_hdd_params[MAX_HDD_NUM_DEV];     /*Initialisation of DIAG HDD PARAMS*/
static DIAG_HDMI_PARAMS f_diag_hdmi_params[MAX_HDMI_SUPPORTED]; /*Initialisation of DIAG HDMI PARAMS*/
COREDIAG_API_REQ_H f_shim_diag_id; /* To Store the handle got back for reference when Register Handler  is called */
static int f_num_max_led_instances = 0;
static int f_num_max_hdd_instances = MAX_HDD_NUM_DEV;
SHIM_LIST_t *shim_usbList=NULL;
OS_EVENT *panorama_sem=NULL;

#define SHIM_CELCIUS_TO_KELVIN_OFFSET 273



/******************************************************************************
 * Function:      SHIMPanoramaInit()
 * Inputs:        None
 * Ouputs:        None
 * Returns:       HDI_STATUS
 *                    OK/NOT_OK
 * Description:  This will initialize the structure and then call CORE_DIAG_RegisterHandler
 *                     to register the shim functions.
 ******************************************************************************/
HDI_STATUS SHIMPanoramaInit(void)
{
    /*call corediag api init here*/
    PANORAMA_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_ENTRY,"SHIM PANORAMA Component Initialising... ");
    HDI_STATUS status = NOT_OK;
    COREDIAG_HANDLER_LIST shim_diag_handler;
    COREDIAG_API_STATUS rVal;

    rVal = COREDIAG_API_Init();
    if(rVal==COREDIAG_API_STATUS_OK)
    {
        PANORAMA_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"COREDIAG_API_INIT is a success ");
    }
    else
    {
        PANORAMA_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"COREDIAG_API_INIT failed ");
        return NOT_OK;
    }

    f_shim_diag_id = 0;
    shim_diag_handler.GetNumberOfReadParametersCB = SHIMPanoramaGetNumParams;
    shim_diag_handler.GetReadParameterListCB = SHIMPanoramaGetParamsList;
    shim_diag_handler.GetNumberofInstancesCB = SHIMPanoramaGetNumInstances;
    shim_diag_handler.GetParameterCB = SHIMPanoramaGetParam;

    shim_diag_handler.GetNumberOfWriteParametersCB=NULL;
    shim_diag_handler.GetWriteParameterListCB = NULL; /*newly added */
    shim_diag_handler.GetNumberOfActionParametersCB=NULL;
    shim_diag_handler.GetActionListCB = NULL;
    shim_diag_handler.SetParameterCB = NULL;
    shim_diag_handler.CreateListCB = NULL;
    shim_diag_handler.DestroyListCB    = NULL;
    shim_diag_handler.RemoteActionCB = NULL;
    shim_diag_handler.GetInstanceRangeCB = NULL;   /* This is yet to be supported by panorama agent "SHIMPanoramaGetInstanceRange" */

    /* Register a Handler and get a handle back for reference */
    PANORAMA_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Registering Callback functions ");

    panorama_sem = OSSemCreate(1);
    if(panorama_sem==NULL)
    {
        PANORAMA_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Semaphore creation failed");
        status =NOT_OK;
    }
    rVal = COREDIAG_API_CLIENT_Register(shim_diag_handler,&f_shim_diag_id);
    if (rVal == COREDIAG_API_STATUS_CLIENT_REGISTER_SUCCESS)
    {
        PANORAMA_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Successfully registered callback functions with PANORAMA component status:%d",rVal);
        status = OK;
    }

    return status;
}

void shim_remove_usb_node_from_list(SHIM_LIST_t **shim_list,OSW_PNP_DEV_INFO *pnp_dev_info)
{

    DIAG_USB_PARAMS *tmp_usb_data;
    SHIM_LIST_t *tmp_usb_list=NULL;
    tmp_usb_list = *shim_list;
    PANORAMA_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_ENTRY,"");
    while(tmp_usb_list!=NULL)
    {
        tmp_usb_data=(DIAG_USB_PARAMS *)tmp_usb_list->data;
        PANORAMA_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Device name to be deleted from the list is %s\nRemoved device name is %s",tmp_usb_data->usb_dev_name,pnp_dev_info->bus.usb.device_name);
        if(strcmp(tmp_usb_data->usb_dev_name,pnp_dev_info->bus.usb.device_name)==0)
        {
            PANORAMA_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"DATA MATCH , DEVICE NODE FOUND TO BE DELETED %s",tmp_usb_data->usb_dev_name);
            free(tmp_usb_data);
            SHIM_Delete_Node_From_List(shim_list,tmp_usb_list);
            break;
        }
        else
        {
            tmp_usb_list = tmp_usb_list->next;
            PANORAMA_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Traversing to next NODE %#x",tmp_usb_list);
        }
    }
    if(tmp_usb_list==NULL)
    {
        PANORAMA_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"DEVICE NOT FOUND");
    }
    PANORAMA_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_EXIT,"");
}

DIAG_USB_PARAMS *shim_add_usb_node_to_list(SHIM_LIST_t **shim_list,OSW_PNP_DEV_INFO *pnp_dev_info)
{
    DIAG_USB_PARAMS *diag_usb_params=NULL;
    DIAG_USB_PARAMS *tmp_usb_data=NULL;
    SHIM_LIST_t *tmp_usb_list=NULL;
    tmp_usb_list = *shim_list;

    PANORAMA_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_ENTRY,"");
    diag_usb_params =  malloc(sizeof(DIAG_USB_PARAMS));
    if(diag_usb_params==NULL)
    {
        PANORAMA_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"MALLOC FAILED");
        return NULL;
    }

    while(tmp_usb_list!=NULL)
    {
        tmp_usb_data=(DIAG_USB_PARAMS *)tmp_usb_list->data;
        if(strcmp(tmp_usb_data->usb_dev_name,pnp_dev_info->bus.usb.device_name)==0)
        {
            /* Avoid duplicate entries */
            PANORAMA_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"NODE AVAILABLE IN LIST: Duplicate entry avoided.");
            return NULL;
        }
        else
        {
            tmp_usb_list = tmp_usb_list->next;
        }
    }

    strncpy(diag_usb_params->usb_dev_name, pnp_dev_info->bus.usb.device_name,(MAX_USB_DEV_NAME-1));
    diag_usb_params->usb_dev_name[MAX_USB_DEV_NAME-1]='\0';
    diag_usb_params->usb_host_device_class = pnp_dev_info->bus.usb.device_class;
    diag_usb_params->usb_host_device_protocol = pnp_dev_info->bus.usb.protocol;
    diag_usb_params->usb_host_device_subclass = pnp_dev_info->bus.usb.sub_class;
    strncpy(diag_usb_params->usb_host_device_manufacturer, (char *) pnp_dev_info->bus.usb.vendor_name,(MAX_USB_HOST_DEV_MANUFACTURER_LEN-1));
    diag_usb_params->usb_host_device_manufacturer[MAX_USB_HOST_DEV_MANUFACTURER_LEN-1]='\0';
    sprintf(diag_usb_params->usb_host_device_productid, "%lu", pnp_dev_info->bus.usb.product_id);
    strncpy(diag_usb_params->usb_host_device_serialnumber,(char *) pnp_dev_info->bus.usb.serial_number,(MAX_USB_HOST_DEV_SERIAL_NUMBER_LEN-1));
    diag_usb_params->usb_host_device_serialnumber[MAX_USB_HOST_DEV_SERIAL_NUMBER_LEN-1]='\0';
    sprintf(diag_usb_params->usb_host_device_vendorid, "%lu", pnp_dev_info->bus.usb.vendor_id);
    diag_usb_params->usb_host_device_capacity =((pnp_dev_info->bus.usb.dev.storage.sectorCount_low * pnp_dev_info->bus.usb.dev.storage.sectorSize) /(1024*1024));

    PANORAMA_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"USB_DEVICE NAME is %s",diag_usb_params->usb_dev_name);
    PANORAMA_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"USB_DEVICE_CAPACITY is %lldMB\n",diag_usb_params->usb_host_device_capacity);
    PANORAMA_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"DEVICE_CLASS is %d",diag_usb_params->usb_host_device_class);
    PANORAMA_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"DEVICE_PROTOCOL is %d",diag_usb_params->usb_host_device_protocol);
    PANORAMA_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"DEVICE_SUB_CLASS is %d\n",diag_usb_params->usb_host_device_subclass);
    PANORAMA_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"USB MANUFACTURER is %s",diag_usb_params->usb_host_device_manufacturer);
    PANORAMA_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"USB_PRODUCTID is %s",diag_usb_params->usb_host_device_productid);
    PANORAMA_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"USB_SERIAL_NUMBER is %s",diag_usb_params->usb_host_device_serialnumber);
    PANORAMA_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"USB_Vendor_Id is %s",diag_usb_params->usb_host_device_vendorid);

    if(SHIM_Add_Node_To_List_At_End(shim_list,diag_usb_params)==NULL)
    {
        PANORAMA_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"FAILED WHILE ADDING DATA");
        return NULL;
    }

    PANORAMA_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_EXIT,"SUCCESSFULLY ADDED DATA; Returning from the function");
    return diag_usb_params;
}

DIAG_USB_PARAMS *search_usb_dev_info_by_instance(int usb_instance)
{
    int node_index= 0;
    DIAG_USB_PARAMS *temp=NULL;

    SHIM_LIST_t *node = shim_usbList;

    PANORAMA_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_ENTRY,"USB INSTANCE TO SEARCH IS %d",usb_instance);
    do
    {
        for(node_index=1;((node_index <= usb_instance)&&(node!=NULL));node_index++)
        {
            PANORAMA_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"NODE INDEX IS INCREMENTED TO %d",node_index);
            if(node_index==usb_instance)
            {
                temp = (DIAG_USB_PARAMS *)node->data;
                break;
            }
            node = node->next;
        }
    }while(0);
    if((temp==NULL))
    {
        PANORAMA_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"USB DATA NOT FOUND");

    }
    PANORAMA_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_EXIT,"");
    return temp;
}

void shim_print_usb_data(SHIM_LIST_t **Listnode_to_print)
{
    DIAG_USB_PARAMS *node_to_print=NULL;
    SHIM_LIST_t *tmp_list=NULL;

    PANORAMA_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_ENTRY," ");

    if(Listnode_to_print==NULL)
    {
        PANORAMA_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"NO DATA TO PRINT ");
    }
    else
    {
        tmp_list = *Listnode_to_print;
        while(tmp_list!=NULL)
        {
            node_to_print = (DIAG_USB_PARAMS *)tmp_list->data;
            PANORAMA_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"USB_DEVICE NAME is %s",node_to_print->usb_dev_name);
            PANORAMA_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"USB_DEVICE_CAPACITY is %lluMB",node_to_print->usb_host_device_capacity);
            PANORAMA_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"DEVICE_CLASS is %u",node_to_print->usb_host_device_class);
            PANORAMA_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"DEVICE_PROTOCOL is %u",node_to_print->usb_host_device_protocol);
            PANORAMA_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"DEVICE_SUB_CLASS is %u",node_to_print->usb_host_device_subclass);
            PANORAMA_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"USB MANUFACTURER is %s",node_to_print->usb_host_device_manufacturer);
            PANORAMA_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"USB_PRODUCTID is %s",node_to_print->usb_host_device_productid);
            PANORAMA_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"USB_SERIAL_NUMBER is %s",node_to_print->usb_host_device_serialnumber);
            PANORAMA_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"USB_VENDOR_ID is %s",node_to_print->usb_host_device_vendorid);
            tmp_list = tmp_list->next;
        }
    }
    PANORAMA_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_EXIT," ");
}

/******************************************************************************
 * Function:      SHIMPanoramaUpdateParam()
 * Inputs:        param    : COREDIAG_API_PARAM
 *                instance : integer value indicating the instance
 *                new_value: void value sent by the PANORAMAUPDATE callers.
 * Ouputs:        None
 * Returns:       int
 * Description:   The function is used by other shim
 *                     modules  to update the parameter when changed
 ******************************************************************************/
HDI_STATUS SHIMPanoramaUpdateParam(COREDIAG_API_PARAM param, int instance , void *new_value)
{
    HDI_STATUS ret_val = OK;
    COREDIAG_API_STATUS status = COREDIAG_API_STATUS_OK;
     bool notify = FALSE;
    COREDIAG_PARAM_IVECTOR_t iVec;
    COREDIAG_API_ABSTRACT_DATA_STORAGE pNewVal;
    OSW_PNP_DEV_INFO *pnp_dev_info = NULL;
    int pInstance=0;
    UBYTE err=OS_NO_ERR;

    PANORAMA_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_ENTRY,"Updating param - %d, instance = %d ", param, instance);
    if(!((param==PAN_PARAM_U_HDD_i_READ_ERROR_COUNT)||(param==PAN_PARAM_I_HDD_i_TEMPERATURE)||(param==PAN_PARAM_S_HDD_i_SERIAL_NUM)
            ||(param==PAN_PARAM_S_HDD_i_MANUFACTURER)||(param==PAN_PARAM_S_HDD_i_MANUFACTURER)||(param==PAN_PARAM_U_HDD_i_REALLOCATED_SECTOR_COUNT)))
    {
        OSSemPend(panorama_sem,OS_NO_TIMEOUT,&err);
        if(err!=OS_NO_ERR)
        {
            PANORAMA_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Failed to acqurie semaphore");
            return NOT_OK;
        }
    }
    switch(param)
    {
        case PAN_PARAM_S_HDMI_STATUS:       /*22U*/

            f_diag_hdmi_params[instance].hdmi_status = *((bool*)new_value);
            if(f_diag_hdmi_params[instance].hdmi_status == false)
            {
                PANORAMA_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"HDMI is not connected");
            }
            else
            {
                PANORAMA_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"HDMI is connected");
            }
            break;

        case PAN_PARAM_B_HDMI_IS_SUPPORTED:     /*27U*/
            {
                pInstance = instance+1;
                iVec[0]= pInstance;
                DIAG_HDMI_PARAMS pn_cur_value[MAX_HDMI_SUPPORTED];
                DIAG_HDMI_PARAMS pn_new_hdmi_value[MAX_HDMI_SUPPORTED];
                pn_cur_value[instance].hdmi_supported = f_diag_hdmi_params[instance].hdmi_supported;
                if( f_diag_hdmi_params[instance].hdmi_status== true)
                {
                    if(*((int *)new_value)==HDMI_PROTOCOL_HDMI)
                    {
                        f_diag_hdmi_params[instance].hdmi_supported = true;
                        PANORAMA_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"HDMI is supported");
                    }
                    else
                    {
                        f_diag_hdmi_params[instance].hdmi_supported = false;
                        PANORAMA_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"HDMI is not supported");
                        ret_val=OK;
                    }
                }
                else
                {
                    PANORAMA_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"HDMI is not connected");
                    ret_val = OK;
                    OSSemPost(panorama_sem);
                    return ret_val;
                }
                pn_new_hdmi_value[instance].hdmi_supported = f_diag_hdmi_params[instance].hdmi_supported;
                pNewVal.boolean = pn_cur_value[instance].hdmi_supported;
                status= COREDIAG_API_PARAM_Changed(PAN_PARAM_B_HDMI_IS_SUPPORTED,iVec, &pNewVal);
                if(status == COREDIAG_API_STATUS_NOT_OK)
                {
                    PANORAMA_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"PARAM change notification failed");
                }
            }
        break;


        case PAN_PARAM_U_USB_HOST_i_DEV_i_CAPACITY:    /*  114U  */
        case PAN_PARAM_S_USB_HOST_i_DEV_i_DEV_CLASS:   /*  115U  */
        case PAN_PARAM_S_USB_HOST_i_DEV_i_DEV_PROTOCOL:    /*  116U  */
        case PAN_PARAM_S_USB_HOST_i_DEV_i_DEV_SUBCLASS:    /*  117U  */
        case PAN_PARAM_S_USB_HOST_i_DEV_i_MANUFACTURER:    /*  118U  */
        case PAN_PARAM_S_USB_HOST_i_DEV_i_PRODUCT_ID:      /*  119U  */
        case PAN_PARAM_S_USB_HOST_i_DEV_i_SERIAL_NUMBER:   /*  120U  */
        case PAN_PARAM_S_USB_HOST_i_DEV_i_VENDOR_ID:       /*  121U  */
#ifdef SHIM_USB_HOTPLUG_MSD_SUPPORT
        if(instance==0)/*Instance is used as a flag to check if its HOTPLUG or HOTUNPLUG only  w.r.t USB*/
        {
            PANORAMA_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"USB MSD HOTUNPLUG ,,  Instance is %d",instance);
            pnp_dev_info = (OSW_PNP_DEV_INFO *)new_value;

            shim_print_usb_data(&shim_usbList);
            shim_remove_usb_node_from_list(&shim_usbList, pnp_dev_info);
            if(shim_usbList!=NULL)
            {
                PANORAMA_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"NODE REMOVED. NOW THE LIST CONTAINS");
                shim_print_usb_data(&shim_usbList);
            }
        }
        else if(instance==1)/*Instance is used as a flag to check if its HOTPLUG or HOTUNPLUG only  w.r.t USB*/
        {
            DIAG_USB_PARAMS *tmp_node=NULL;
            pnp_dev_info = (OSW_PNP_DEV_INFO *)new_value;
            tmp_node=shim_add_usb_node_to_list(&shim_usbList,pnp_dev_info);
            if(tmp_node ==NULL)
            {
                PANORAMA_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"ADDING TO LIST FAILED");
            }
            shim_print_usb_data( &shim_usbList);
        }
        else
        {
            PANORAMA_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Invalid instance passed %d",instance);
        }
#endif /* SHIM_USB_HOTPLUG_MSD_SUPPORT */
        break;

        #if 0
        case COREDIAG_API_PARAM_U_PANEL_NUM_LEDS:                  /*  147U  */
              /* same as f_num_max_led_instances as updated in SHIMPanoramaTotalDiagInstance  */

            break;
        #endif

        case PAN_PARAM_S_PANEL_LED_i_NAME:                /*  66U  */

            if((instance >= 0) && ( instance < f_num_max_led_instances))
            {
                char led_name[256];
                pInstance = instance+1;
                iVec[0]= pInstance;
                char pn_cur_value[MAX_LED_NAME_LEN];
                strcpy(pn_cur_value,f_diag_led_params[instance].name);

                switch (*((LED_TYPE *)new_value))
                {
                    case COMMAND_LED:
                        if(strcmp(f_diag_led_params[instance].name,"Command LED") != 0)
                        {
                            strcpy(f_diag_led_params[instance].name,"Command LED");
                            notify = TRUE;
                        }
                        break;
                    case STANDBY_LED:
                        if(strcmp(f_diag_led_params[instance].name,"Standby LED") != 0)
                        {
                            strcpy(f_diag_led_params[instance].name,"Standby LED");
                            notify = TRUE;
                        }
                        break;
                    case MAIL_LED:
                        if(strcmp(f_diag_led_params[instance].name,"Mail LED") != 0)
                        {
                            strcpy(f_diag_led_params[instance].name,"Mail LED");
                            notify = TRUE;
                        }

                        break;
                    case ALARM_LED:
                        if(strcmp(f_diag_led_params[instance].name,"Alarm LED") != 0)
                        {
                            strcpy(f_diag_led_params[instance].name,"Alarm LED");
                            notify = TRUE;
                        }

                        break;
                    case RECORD_LED:
                        if(strcmp(f_diag_led_params[instance].name,"Record LED") != 0)
                        {
                            strcpy(f_diag_led_params[instance].name,"Record LED");
                            notify = TRUE;
                        }

                        break;
                    case PLAY_LED:
                        if(strcmp(f_diag_led_params[instance].name,"Play LED") != 0)
                        {
                            strcpy(f_diag_led_params[instance].name,"Play LED");
                            notify = TRUE;
                        }
                        break;
                    case ONLINE_LED:
                        if(strcmp(f_diag_led_params[instance].name,"Online LED") != 0)
                        {
                            strcpy(f_diag_led_params[instance].name,"Online LED");
                            notify = TRUE;
                        }
                        break;
                    case FASTFORWARD_LED:
                        if(strcmp(f_diag_led_params[instance].name,"Fastforward LED") != 0)
                        {
                            strcpy(f_diag_led_params[instance].name,"Fastforward LED");
                            notify = TRUE;
                        }
                        break;
                    case REWIND_LED:
                        if(strcmp(f_diag_led_params[instance].name,"Rewind LED") != 0)
                        {
                            strcpy(f_diag_led_params[instance].name,"Rewind LED");
                            notify = TRUE;
                        }
                        break;
                    case PRIVATE_LED_0:
                        if(strcmp(f_diag_led_params[instance].name,"Private LED 0") != 0)
                        {
                            strcpy(f_diag_led_params[instance].name,"Private LED 0");
                            notify = TRUE;
                        }
                        break;
                    case PRIVATE_LED_1:
                        if(strcmp(f_diag_led_params[instance].name,"Private LED 1") != 0)
                        {
                            strcpy(f_diag_led_params[instance].name,"Private LED 1");
                            notify = TRUE;
                        }
                        break;
                    case PRIVATE_LED_2:
                        if(strcmp(f_diag_led_params[instance].name,"Private LED 2") != 0)
                        {
                            strcpy(f_diag_led_params[instance].name,"Private LED 2");
                            notify = TRUE;
                        }

                        break;
                    case PRIVATE_LED_3:
                        if(strcmp(f_diag_led_params[instance].name,"Private LED 3") != 0)
                        {
                            strcpy(f_diag_led_params[instance].name,"Private LED 3");
                            notify = TRUE;
                        }

                        break;
                    case PRIVATE_LED_4:
                        if(strcmp(f_diag_led_params[instance].name,"Private LED 4") != 0)
                        {
                            strcpy(f_diag_led_params[instance].name,"Private LED 4");
                            notify = TRUE;
                        }

                        break;
                    case PRIVATE_LED_5:
                        if(strcmp(f_diag_led_params[instance].name,"Private LED 5") != 0)
                        {
                            strcpy(f_diag_led_params[instance].name,"Private LED 5");
                            notify = TRUE;
                        }
                        break;
                    case PRIVATE_LED_6:
                        if(strcmp(f_diag_led_params[instance].name,"Private LED 6") != 0)
                        {
                            strcpy(f_diag_led_params[instance].name,"Private LED 6");
                            notify = TRUE;
                        }
                        break;
                    case PRIVATE_LED_7:
                        if(strcmp(f_diag_led_params[instance].name,"Private LED 7") != 0)
                        {
                            strcpy(f_diag_led_params[instance].name,"Private LED 7");
                            notify = TRUE;
                        }
                        break;
                    case PRIVATE_LED_8:
                        if(strcmp(f_diag_led_params[instance].name,"Private LED 8") != 0)
                        {
                            strcpy(f_diag_led_params[instance].name,"Private LED 8");
                            notify = TRUE;
                        }
                        break;
                    case PRIVATE_LED_9:
                        if(strcmp(f_diag_led_params[instance].name,"Private LED 9") != 0)
                        {
                            strcpy(f_diag_led_params[instance].name,"Private LED 9");
                            notify = TRUE;
                        }
                        break;
                    case PRIVATE_LED_10:
                        if(strcmp(f_diag_led_params[instance].name,"Private LED 10") != 0)
                        {
                            strcpy(f_diag_led_params[instance].name,"Private LED 10");
                            notify = TRUE;
                        }
                        break;
                    case PRIVATE_LED_11:
                        if(strcmp(f_diag_led_params[instance].name,"Private LED 11") != 0)
                        {
                            strcpy(f_diag_led_params[instance].name,"Private LED 11");
                            notify = TRUE;
                        }
                        break;

                    default:
                        PANORAMA_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"LED_TYPE NOT FOUND");
                        ret_val = NOT_OK;
                        break;
                }
                strcpy(led_name,f_diag_led_params[instance].name);
                pNewVal.string=led_name;
                status=COREDIAG_API_PARAM_Changed(PAN_PARAM_S_PANEL_LED_i_NAME,iVec, &pNewVal);
                if(status==COREDIAG_API_STATUS_NOT_OK)
                {
                    PANORAMA_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"PARAM change notification failed ");
                }
                if(notify)
                {
                    f_diag_led_params[instance ].pn_hdi_led = (*((LED_TYPE *)new_value));
                }
                PANORAMA_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH," LED[%d] TYPE - %s , HDI LED Value = %d", (instance ), f_diag_led_params[instance].name,f_diag_led_params[instance ].pn_hdi_led);
            }
             else
            {
                PANORAMA_DBG(ALL_FEATURES,SHIM_LOG_ERROR," Invalid LED instance passed ");
                ret_val =  NOT_OK;
            }

            break;

            case PAN_PARAM_U_LED_NUMBER_OF_ENTRIES:
            pInstance = instance+1;
            iVec[0]= pInstance;
            pNewVal.uint32=f_num_max_led_instances;
            break;

        case PAN_PARAM_S_PANEL_LED_i_STATE:               /*  67U  */

            if((instance >= 0) && ( instance <  PRIVATE_LED_11))     /* PRIVATE_LED_11 is same as max leds supported */
            {
                char led_state[256];
                char pn_current_value[MAX_LED_NAME_LEN];

                int pan_Index;
                  /*This shall be done only once. The first time this gets called */

                pInstance = instance+1;

                if(is_userIO_file_read == FALSE)
                {
                    FILE *fp;
                    char buf[USR_IO_FILE_LINE_LEN];
                    /* Open the userIO.cfg file in read mode. */
                    fp = fopen(USER_IO_FILE_NAME,"r");

                    if (!fp)
                    {
                        PANORAMA_DBG(ALL_FEATURES,LOG_ERROR,"Failed to open the userIO.cfg file. errno = %d ",errno);
                        ret_val = NOT_OK;
                        break;
                    }

                    PANORAMA_DBG(ALL_FEATURES,LOG_DEBUG_MSG,"userIO.cfg file opened successfully ");

                    /* Read through the file till we reach end of the file, one line at a time. */
                    while (fgets(buf,USR_IO_FILE_LINE_LEN,fp))
                    {

                        /* Check if the line is a comment. If it is a comment simply return */
                        if((*buf == '/') || (*buf == '#'))
                        {
                            USERIO_DBG(FEATURE_USERIO_REST_ALL,LOG_DEBUG_MSG,"Line is a comment, do nothing.  ");
                            continue;
                        }

                        /* Check if the line is an empty line */
                        if((*buf == '\n') || (*buf == ' '))
                        {
                            USERIO_DBG(FEATURE_USERIO_REST_ALL,LOG_DEBUG_MSG,"ParseBufferForPattern: Line is a dummy value, do nothing.  ");
                            continue;
                        }

                        if (strstr(buf,"PANORAMA_") != NULL)
                        {
                            char *str;
                            int pan_len;
                            char pattern[] = "PANORAMA_";
                            int patternLength = strlen(pattern);
                            char source_led_name[10];
                            int count, tempIndex=0;
                            bool led_found = FALSE;
                            str = buf;

                            for (pan_len=patternLength;str[pan_len] != ':';pan_len++)
                            {
                                source_led_name[tempIndex++] = str[pan_len];
                            }

                            source_led_name[tempIndex++] = '\0';

                            for (pan_Index = 0; pan_Index < MAX_LED_TOKENS ; pan_Index++)
                            {
                                if (strcmp(source_led_name,g_pn_tokens[pan_Index].ledName) == 0)
                                {
                                    led_found = TRUE;
                                    break;
                                }
                            }
                            if(led_found)
                            {
                                for(count = 0; count < f_num_max_led_instances; count++)
                                {
                                    if(f_diag_led_params[count].pn_hdi_led == g_pn_tokens[pan_Index].led_hdi_val)
                                    {
                                        for (tempIndex = 0; str[++pan_len] != ':';tempIndex++)
                                        {
                                             f_diag_led_params[count].oncolor[tempIndex] = str[pan_len];
                                        }

                                        f_diag_led_params[count].oncolor[tempIndex++] = '\0';
                                        ++pan_len;

                                        for (tempIndex = 0; str[pan_len] != '\n' && str[pan_len] != ' ';tempIndex++)
                                        {
                                             f_diag_led_params[count].offcolor[tempIndex] = str[pan_len++];
                                        }

                                        f_diag_led_params[count].offcolor[tempIndex++] = '\0';

                                        PANORAMA_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH," LED TYPE - %s , LED On Color = %s, LED Off Color = %s ",
                                        f_diag_led_params[count].name, f_diag_led_params[count].oncolor,f_diag_led_params[count].offcolor);

                                        break;
                                    }
                                }
                            }
                            else
                            {
                                PANORAMA_DBG(ALL_FEATURES,SHIM_LOG_ERROR," Invalid LED Color Mapping in userIO.cfg. ");
                            }
                        }
                        is_userIO_file_read = TRUE;
                    }
                    fclose(fp);
                    fp = NULL;
                }
                PANORAMA_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH," Updating file read and coming out  ");
                for(pan_Index = 0; pan_Index < f_num_max_led_instances; pan_Index++)
                {
                    strcpy(pn_current_value,f_diag_led_params[pan_Index].state);
                    if(f_diag_led_params[pan_Index].pn_hdi_led == instance)
                    {
                        if(*((bool *)new_value))
                        {
                            strcpy(f_diag_led_params[pan_Index].state,f_diag_led_params[pan_Index].oncolor);
                            strcpy( led_state,f_diag_led_params[pan_Index].state);
                            break;
                        }
                        else
                        {
                            strcpy(f_diag_led_params[pan_Index].state,f_diag_led_params[pan_Index].offcolor);
                            strcpy( led_state,f_diag_led_params[pan_Index].state);
                            break;
                        }
                        PANORAMA_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH," LED TYPE - %s , LED STATE = %s ", f_diag_led_params[pan_Index].name, f_diag_led_params[pan_Index].state);
                        break;
                    }
                }

                PANORAMA_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Led number is %d current value is %s ",pan_Index,pn_current_value);

                pNewVal.string=led_state;
                iVec[0]= pan_Index+1;
                status=COREDIAG_API_PARAM_Changed(PAN_PARAM_S_PANEL_LED_i_STATE,iVec, &pNewVal);
                if(status==COREDIAG_API_STATUS_NOT_OK)
                {
                    PANORAMA_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"PARAM change notification failed ");
                }
            }
            else
            {
                PANORAMA_DBG(ALL_FEATURES,SHIM_LOG_ERROR," Invalid LED instance passed ");
                ret_val=NOT_OK;
            }

            break;


        case PAN_PARAM_U_HDD_i_READ_ERROR_COUNT:    /*31U*/
        case PAN_PARAM_I_HDD_i_TEMPERATURE:         /*37U*/
        case PAN_PARAM_S_HDD_i_SERIAL_NUM:          /*38U*/
        case PAN_PARAM_S_HDD_i_MANUFACTURER:        /*33U*/
        case PAN_PARAM_S_HDD_i_MODEL_NUM:           /*34U*/
        case PAN_PARAM_U_HDD_i_REALLOCATED_SECTOR_COUNT:   /*41U*/
#ifndef PANORAMA_LEGACY_PLATFORM_SUPPORT
            PANORAMA_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"  ATA_PASS_THROUGH HDD Details Passed ");
            DIAG_HDD_PARAMS pn_current_value[MAX_HDD_NUM_DEV];
            pInstance = instance+1;
            iVec[0]= pInstance;
            if((instance >= 0) && (instance < f_num_max_hdd_instances))
            {
                if(new_value !=NULL)
                {

                    pnp_dev_info = (OSW_PNP_DEV_INFO *)new_value;
                    PANORAMA_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"SATA HDD COLDPLUG");
                    strncpy((char *)f_diag_hdd_params[instance].hdd_device_name,(char *)pnp_dev_info->bus.sata_info.device_name, MAX_HDD_DEV_NAME_LEN);
                    f_diag_hdd_params[instance].hdd_device_name[MAX_HDD_DEV_NAME_LEN-1] = '\0';
                    strcpy((char *)f_diag_hdd_params[instance].hdd_model_num ,(char *) pnp_dev_info->bus.sata_info.model_number);
                    strcpy((char *)f_diag_hdd_params[instance].hdd_serial_num,(char *) pnp_dev_info->bus.sata_info.serial_number);
                    strcpy((char *)f_diag_hdd_params[instance].hdd_manufacturer,(char *)pnp_dev_info->bus.sata_info.manufacturer);

                    PANORAMA_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH," NEW VALUE in HDD is %s",f_diag_hdd_params[instance].hdd_device_name);
                    PANORAMA_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH," NEW VALUE in HDD is %s",f_diag_hdd_params[instance].hdd_model_num);
                    PANORAMA_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH," NEW VALUE in HDD is %s",f_diag_hdd_params[instance].hdd_serial_num);
                    PANORAMA_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH," NEW VALUE in HDD is %s",f_diag_hdd_params[instance].hdd_manufacturer);

                    if(f_panorama_initialized!=false)
                    {
                        strcpy(pn_current_value[instance].hdd_device_name,f_diag_hdd_params[instance].hdd_device_name);
                        strcpy(pn_current_value[instance].hdd_model_num,f_diag_hdd_params[instance].hdd_model_num);
                        strcpy(pn_current_value[instance].hdd_serial_num,f_diag_hdd_params[instance].hdd_serial_num);
                        strcpy(pn_current_value[instance].hdd_manufacturer,f_diag_hdd_params[instance].hdd_manufacturer);

                        strcpy(pNewVal.string,pn_current_value[instance].hdd_model_num);
                        status=COREDIAG_API_PARAM_Changed(PAN_PARAM_S_HDD_i_MODEL_NUM,iVec, &pNewVal);
                        if(status==COREDIAG_API_STATUS_NOT_OK)
                        {
                            PANORAMA_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"PARAM change notification failed ");
                        }

                        strcpy(pNewVal.string,pn_current_value[instance].hdd_serial_num);
                        status=COREDIAG_API_PARAM_Changed(PAN_PARAM_S_HDD_i_SERIAL_NUM,iVec, &pNewVal);
                        if(status==COREDIAG_API_STATUS_NOT_OK)
                        {
                            PANORAMA_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"PARAM change notification failed ");
                        }

                        strcpy(pNewVal.string,pn_current_value[instance].hdd_manufacturer);
                        status=COREDIAG_API_PARAM_Changed(PAN_PARAM_S_HDD_i_MANUFACTURER,iVec, &pNewVal);
                        if(status==COREDIAG_API_STATUS_NOT_OK)
                        {
                            PANORAMA_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"PARAM change notification failed ");
                        }
                    }

                }
                else
                {
                    PANORAMA_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"  New Value passed is NULL  ");
                }
            }
            else
            {
                PANORAMA_DBG(ALL_FEATURES,SHIM_LOG_ERROR," Invalid HDD instance passed ");
                ret_val=NOT_OK;
            }
#endif /* PANORAMA_LEGACY_PLATFORM_SUPPORT */
            break;


        default:
            PANORAMA_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH," PARAM NOT FOUND  ");
            ret_val=NOT_OK;
            break;
        }

    if(!((param==PAN_PARAM_U_HDD_i_READ_ERROR_COUNT)||(param==PAN_PARAM_I_HDD_i_TEMPERATURE)||(param==PAN_PARAM_S_HDD_i_SERIAL_NUM)
            ||(param==PAN_PARAM_S_HDD_i_MANUFACTURER)||(param==PAN_PARAM_S_HDD_i_MANUFACTURER)||(param==PAN_PARAM_U_HDD_i_REALLOCATED_SECTOR_COUNT)))
    {
        OSSemPost(panorama_sem);
    }
    PANORAMA_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_EXIT,"ret_val = %d ", ret_val);
    return ret_val;
}

/******************************************************************************
 * Function:      SHIMPanoramaTotalDiagInstance()
 * Inputs:        type  :   Panorama Diag Type -> HDMI, SCART, USB, LED
 *                 num  :   Number of instances supported/Max devices supported. [1,2,3 etc ]
 * Ouputs:        None
 * Returns:       HDI_STATUS
 *                    OK/NOT_OK/PARAMETER_ERROR/FEATURE_NOT_SUPPORTED
 * Description:  This function assigns the total number of parameters called by component
 ******************************************************************************/
HDI_STATUS  SHIMPanoramaTotalDiagInstance(PANORAMA_DIAGTYPE type,int num)
{

    HDI_STATUS status = OK;
    int instance=0;

    PANORAMA_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_ENTRY,"Diag type - %d, total instances = %d ", type, num);

    /* Parameters checking  */
    if(num == 0)
    {
       PANORAMA_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Number of instances is zero ");
       return COREDIAG_API_STATUS_NOT_OK;
    }
    switch(type)
    {
        case PANORAMA_USB_DIAG:
#if 0
            f_num_max_usb_instances = num;
            for(instance=0;instance < num ;instance++)
            {
                f_diag_usb_params[instance].deviceno=0xff;
              //  strcpy(f_diag_usb_params[instance].usb_host_status,"Inactive");

               // PANORAMA_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"USB STATUS is %s",f_diag_usb_params[instance].usb_host_status );

                f_diag_usb_params[instance].usb_host_device_capacity=0;

                f_diag_usb_params[instance].usb_host_device_class = 0;
                f_diag_usb_params[instance].usb_host_device_protocol = 0;
                f_diag_usb_params[instance].usb_host_device_subclass = 0;

                strcpy(f_diag_usb_params[instance].usb_host_device_manufacturer, "");


                strcpy(f_diag_usb_params[instance].usb_host_device_productid, "");
                PANORAMA_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"USB_PRODUCTID is %s",f_diag_usb_params[instance].usb_host_device_productid);

                strcpy(f_diag_usb_params[instance].usb_host_serialnumber, "");
                PANORAMA_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"USB_SERIAL_NUMBER is %s",f_diag_usb_params[instance].usb_host_serialnumber);

                strcpy(f_diag_usb_params[instance].usb_host_vendorid, "");
                PANORAMA_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"USB_VENDORID is %s",f_diag_usb_params[instance].usb_host_vendorid);
            }

#endif
            break;

        case PANORAMA_LED_DIAG:
            f_num_max_led_instances = num;
            f_diag_led_params = malloc(sizeof(DIAG_LED_PARAMS)* (num));
            if(f_diag_led_params != NULL)
            {
                memset(f_diag_led_params,0,(sizeof(DIAG_LED_PARAMS))*(num));
                for(instance=0; instance < num; instance++)
                {
                    strcpy(f_diag_led_params[instance].state,"OFF");
                    strcpy(f_diag_led_params[instance].offcolor,"OFF");
                    strcpy(f_diag_led_params[instance].oncolor,"ON");
                }
            }
            else
            {
                PANORAMA_DBG(ALL_FEATURES,SHIM_LOG_ERROR," LED malloc failed ");
                status = OK;
            }
            break;

        case PANORAMA_HDD_DIAG:
            f_num_max_hdd_instances = num;
            break;

        default:
            PANORAMA_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"  DIAG TYPE NOT FOUND ");
        break;
    }

    PANORAMA_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_EXIT,"status = %d ", status);


    return status;

}


/******************************************************************************
 * Function:      SHIMPanoramaGetParam()
 * Inputs:        param      :   COREDIAG_API_PARAM
 *                reqH       :   COREDIAG_API_REQ_H
 *                  iVec       :   COREDIAG_PARAM_IVECTOR_t
 * Ouputs:        pValue     :   Output value to be filled asked by the Panorama Agent
 * Returns:       COREDIAG_API_STATUS
 *                    OK/NOT_OK/INVALID_PARAMETER/PARAM_NOT_FOUND
 * Description:  This function returns the parameter to the Panorama Agent
 ******************************************************************************/
COREDIAG_API_STATUS SHIMPanoramaGetParam(COREDIAG_API_REQ_H reqH,COREDIAG_API_PARAM param,const COREDIAG_PARAM_IVECTOR_t iVec,COREDIAG_API_ABSTRACT_DATA_STORAGE *pVal)
{

    int instance = 0;
    int pInstance =0 ; /* For Panorama the instance is 1. But we access the array from zero hence we take pInstance*/
    COREDIAG_API_STATUS status = COREDIAG_API_STATUS_NOT_OK;
    UBYTE err=OS_NO_ERR;
    int usb_instance =iVec[1];

    DIAG_USB_PARAMS *usb_device_info =NULL;
    PANORAMA_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_ENTRY,"");
     /*For these parameters no updation will happen. Everytime GetParam is called for the same,
    we get the diagnostics from Helpers. Hence Semaphore pend or post is not necessary*/


    if(param !=PAN_PARAM_B_HDMI_IS_SUPPORTED)
    {
        if(iVec[0]<1)
        {
            PANORAMA_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"iVec[0]=%d is not as expected from Agent hence returning ",iVec[0]);
            return COREDIAG_API_STATUS_NOT_OK;
        }
        instance=iVec[0];
        pInstance = instance-1;
    }

        OSSemPend(panorama_sem,OS_NO_TIMEOUT,&err);
        if(err!=OS_NO_ERR)
        {
            PANORAMA_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Failed to acqurie semaphore");
            return COREDIAG_API_STATUS_NOT_OK;
        }

    PANORAMA_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"iVec[0]=%d  iVec[1]=%d  ",iVec[0],iVec[1]);

    switch(param)
    {
        case PAN_PARAM_B_HDMI_IS_SUPPORTED:
        {
            if( f_diag_hdmi_params[pInstance].hdmi_status== true)
            {
                pVal->boolean= f_diag_hdmi_params[pInstance].hdmi_supported;
                PANORAMA_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"HDMI[%d] HDMI support status is updated ");
            }
            else
            {
                pVal->boolean = false;
                PANORAMA_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"HDMI is not connected");
                PANORAMA_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"HDMI[%d] HDMI support status is updated ");
            }
                status = COREDIAG_API_STATUS_OK;
        }
        break;

        case PAN_PARAM_U_USB_HOST_i_DEVICE_NUMBER_OF_ENTRIES:
#ifdef SHIM_USB_HOTPLUG_MSD_SUPPORT
            if(shim_usbList!=NULL)
            {
                pVal->uint32=SHIM_Find_Number_Of_Nodes_In_List(&shim_usbList);
            }
            else
            {
                pVal->uint32=0;
            }
#else   /* SHIM_USB_HOTPLUG_MSD_SUPPORT */
                pVal->uint32=0;
#endif /* SHIM_USB_HOTPLUG_MSD_SUPPORT */
            status = COREDIAG_API_STATUS_OK;
            PANORAMA_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH," PAN_PARAM_U_USB_HOST_i_DEVICE_NUMBER_OF_ENTRIES : [%d]", pVal->uint32);
            break;

        case PAN_PARAM_S_USB_HOST_i_STATUS:
#ifdef SHIM_USB_HOTPLUG_MSD_SUPPORT
            if(shim_usbList!=NULL)
            {
                strcpy(pVal->string,"Active");
            }
            else
            {
                strcpy(pVal->string,"Inactive");
            }
#else   /* SHIM_USB_HOTPLUG_MSD_SUPPORT */
            strcpy(pVal->string,"Not Available");
#endif /* SHIM_USB_HOTPLUG_MSD_SUPPORT */
	     PANORAMA_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH," PAN_PARAM_S_USB_HOST_i_STATUS : [%s]", pVal->string);
            status = COREDIAG_API_STATUS_OK;
            break;

        case PAN_PARAM_U_USB_HOST_i_DEV_i_CAPACITY:
#ifdef SHIM_USB_HOTPLUG_MSD_SUPPORT
            if((usb_instance >= 0))
            {
                usb_device_info = search_usb_dev_info_by_instance(iVec[1]);
                if (usb_device_info == NULL)
                {
                    PANORAMA_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"search_usb_dev_info_by_instance Failed ");
                }
                else
                {
                    pVal->uint32 = usb_device_info->usb_host_device_capacity;
                    PANORAMA_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH," USB[%d] USB Host Device Capacity is %lluMB   Posted capacity is %d", (usb_instance), usb_device_info->usb_host_device_capacity,pVal->uint32);
                    status = COREDIAG_API_STATUS_OK;
                }
            }
            else
            {
                PANORAMA_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"  Invalid instance passed ");
            }
#else   /* SHIM_USB_HOTPLUG_MSD_SUPPORT */
            pVal->uint32 = 0;
            status = COREDIAG_API_STATUS_OK;
#endif /* SHIM_USB_HOTPLUG_MSD_SUPPORT */
            break;

        case PAN_PARAM_S_USB_HOST_i_DEV_i_DEV_CLASS:
#ifdef SHIM_USB_HOTPLUG_MSD_SUPPORT
            if((usb_instance >= 0))
            {
                usb_device_info = search_usb_dev_info_by_instance(iVec[1]);

                if (usb_device_info == NULL)
                {
                    PANORAMA_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"search_usb_dev_info_by_instance Failed ");
                }
                else
                {
                    sprintf(pVal->hexbinary,"%x",usb_device_info->usb_host_device_class);
                    PANORAMA_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH," USB[%d] USB Host Device Class is %d  Posted Dev_class is %s ", (usb_instance), usb_device_info->usb_host_device_class,pVal->hexbinary);
                    status = COREDIAG_API_STATUS_OK;
                }
            }
            else
            {
                PANORAMA_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"  Invalid instance passed ");
            }
#else   /* SHIM_USB_HOTPLUG_MSD_SUPPORT */
            sprintf(pVal->hexbinary,"0x0000");
            status = COREDIAG_API_STATUS_OK;
#endif /* SHIM_USB_HOTPLUG_MSD_SUPPORT */
            break;

        case PAN_PARAM_S_USB_HOST_i_DEV_i_DEV_PROTOCOL:
#ifdef SHIM_USB_HOTPLUG_MSD_SUPPORT
              if((usb_instance >= 0))
            {

                usb_device_info = search_usb_dev_info_by_instance(iVec[1]);

                if (usb_device_info == NULL)
                {
                    PANORAMA_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"search_usb_dev_info_by_instance Failed ");
                }
                else
                {
                    sprintf(pVal->hexbinary,"%x",usb_device_info->usb_host_device_protocol);
                    PANORAMA_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH," USB[%d] USB Host Device Protocol is %d Posted Dev_Protocol is %s", (usb_instance), usb_device_info->usb_host_device_protocol,pVal->hexbinary);
                    status = COREDIAG_API_STATUS_OK;
                }
            }
            else
            {
                PANORAMA_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"  Invalid instance passed ");
            }
#else   /* SHIM_USB_HOTPLUG_MSD_SUPPORT */
            sprintf(pVal->hexbinary,"0x0000");
            status = COREDIAG_API_STATUS_OK;
#endif /* SHIM_USB_HOTPLUG_MSD_SUPPORT */
            break;

        case PAN_PARAM_S_USB_HOST_i_DEV_i_DEV_SUBCLASS:
#ifdef SHIM_USB_HOTPLUG_MSD_SUPPORT
             if((usb_instance >= 0))
            {
                usb_device_info = search_usb_dev_info_by_instance(iVec[1]);

                if (usb_device_info == NULL)
                {
                    PANORAMA_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"search_usb_dev_info_by_instance Failed ");
                }
                else
                {
                    sprintf(pVal->hexbinary,"%x", usb_device_info->usb_host_device_subclass);
                    PANORAMA_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH," USB[%d] USB Host Device Subclass is %d Posted Dev_Subclass is %s", (usb_instance), usb_device_info->usb_host_device_subclass,pVal->hexbinary);
                    status = COREDIAG_API_STATUS_OK;
                }
            }
            else
            {
                 PANORAMA_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"  Invalid instance passed ");
            }
#else   /* SHIM_USB_HOTPLUG_MSD_SUPPORT */
            sprintf(pVal->hexbinary,"0x0000");
            status = COREDIAG_API_STATUS_OK;
#endif /* SHIM_USB_HOTPLUG_MSD_SUPPORT */
            break;

        case PAN_PARAM_S_USB_HOST_i_DEV_i_MANUFACTURER:
#ifdef SHIM_USB_HOTPLUG_MSD_SUPPORT
             if((usb_instance >= 0))
            {
                usb_device_info = search_usb_dev_info_by_instance(iVec[1]);

                if (usb_device_info == NULL)
                {
                    PANORAMA_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"search_usb_dev_info_by_instance Failed ");
                }
                else
                {
                    strcpy(pVal->string,usb_device_info->usb_host_device_manufacturer);
                    PANORAMA_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH," USB[%d] USB Host Device Manufacturer is %s Posted dev_manufacturer is %s", (usb_instance), usb_device_info->usb_host_device_manufacturer,pVal->string);
                    status = COREDIAG_API_STATUS_OK;
                }
            }
            else
            {
                PANORAMA_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"	Invalid instance passed ");
            }
#else   /* SHIM_USB_HOTPLUG_MSD_SUPPORT */
            strcpy(pVal->string,"Not Available");
            status = COREDIAG_API_STATUS_OK;
#endif /* SHIM_USB_HOTPLUG_MSD_SUPPORT */
            break;

        case PAN_PARAM_S_USB_HOST_i_DEV_i_PRODUCT_ID:
#ifdef SHIM_USB_HOTPLUG_MSD_SUPPORT
             if((usb_instance >= 0))
            {
                usb_device_info = search_usb_dev_info_by_instance(iVec[1]);
                if (usb_device_info == NULL)
                {
                    PANORAMA_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"search_usb_dev_info_by_instance Failed ");
                }
                else
                {
                    strcpy(pVal->string,usb_device_info->usb_host_device_productid);
                    PANORAMA_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH," USB[%d] USB Host Device Product Id is %s Posted product_id is %s", (usb_instance), usb_device_info->usb_host_device_productid);
                    status = COREDIAG_API_STATUS_OK;
                }
            }
            else
            {
                PANORAMA_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"	Invalid instance passed ");
            }
#else   /* SHIM_USB_HOTPLUG_MSD_SUPPORT */
            strcpy(pVal->string,"Not Available");
            status = COREDIAG_API_STATUS_OK;
#endif /* SHIM_USB_HOTPLUG_MSD_SUPPORT */
            break;

        case PAN_PARAM_S_USB_HOST_i_DEV_i_SERIAL_NUMBER:
#ifdef SHIM_USB_HOTPLUG_MSD_SUPPORT
         if((usb_instance >= 0))
            {
                usb_device_info = search_usb_dev_info_by_instance(iVec[1]);
                if (usb_device_info == NULL)
                {
                    PANORAMA_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"search_usb_dev_info_by_instance Failed ");
                }
                else
                {
                    strcpy(pVal->string,usb_device_info->usb_host_device_serialnumber);
                    PANORAMA_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH," USB[%d] USB Host Device Serial Number is %s Posted Serial number is %s", (usb_instance), usb_device_info->usb_host_device_serialnumber,pVal->string);
                    status = COREDIAG_API_STATUS_OK;
                }
            }
            else
            {
                PANORAMA_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"	Invalid instance passed ");
            }
#else   /* SHIM_USB_HOTPLUG_MSD_SUPPORT */
            strcpy(pVal->string,"Not Available");
            status = COREDIAG_API_STATUS_OK;
#endif /* SHIM_USB_HOTPLUG_MSD_SUPPORT */
            break;

        case PAN_PARAM_S_USB_HOST_i_DEV_i_VENDOR_ID:
#ifdef SHIM_USB_HOTPLUG_MSD_SUPPORT
            if((usb_instance >= 0))
            {
                usb_device_info = search_usb_dev_info_by_instance(iVec[1]);
                if (usb_device_info == NULL)
                {
                    PANORAMA_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"search_usb_dev_info_by_instance Failed ");
                }
                else
                {
                    strcpy(pVal->string,usb_device_info->usb_host_device_vendorid);
                    PANORAMA_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH," USB[%d] USB Host Device Vendor Id is %s Posted VendorId is %s ", (usb_instance), usb_device_info->usb_host_device_vendorid,pVal->string);
                    status = COREDIAG_API_STATUS_OK;
                }
            }
            else
            {
                PANORAMA_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"	Invalid instance passed ");
            }
#else   /* SHIM_USB_HOTPLUG_MSD_SUPPORT */
            strcpy(pVal->string,"Not Available");
            status = COREDIAG_API_STATUS_OK;
#endif /* SHIM_USB_HOTPLUG_MSD_SUPPORT */
            break;
#if 0
        case COREDIAG_API_PARAM_U_PANEL_NUM_LEDS:                  /*  97U  */
            /* same as f_num_max_led_instances as updated in SHIMPanoramaTotalDiagInstance  */
            pVal->uint32= f_num_max_led_instances;
            PANORAMA_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH," Num_Leds = %u ", f_num_max_led_instances);
            status = COREDIAG_API_STATUS_OK;
            break;
#endif
        case PAN_PARAM_S_PANEL_LED_i_NAME:
            if((pInstance >= 0) && ( pInstance < f_num_max_led_instances))
            {
                strcpy(pVal->string,f_diag_led_params[pInstance].name);
                PANORAMA_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH," LED[%d] TYPE - %s ", (pInstance ), f_diag_led_params[instance].name);
                status = COREDIAG_API_STATUS_OK;
            }
            else
            {
                PANORAMA_DBG(ALL_FEATURES,SHIM_LOG_ERROR," Invalid LED instance passed ");
            }

            break;

        case PAN_PARAM_U_LED_NUMBER_OF_ENTRIES:
            pVal->uint32=f_num_max_led_instances;
            PANORAMA_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"PAN_PARAM_U_LED_NUMBER_OF_ENTRIES, pVal->uint32: %d", pVal->uint32);
            status = COREDIAG_API_STATUS_OK;

            break;

        case PAN_PARAM_S_PANEL_LED_i_STATE:
            if((pInstance >= 0) && ( pInstance <  f_num_max_led_instances))     /* PRIVATE_LED_11 is same as max leds supported */
            {
                strcpy(pVal->string,f_diag_led_params[pInstance].state);
                PANORAMA_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH," LED TYPE - %s , LED STATE = %s ", f_diag_led_params[pInstance].name, f_diag_led_params[pInstance].state);
                status = COREDIAG_API_STATUS_OK;
            }
            else
            {
                  PANORAMA_DBG(ALL_FEATURES,SHIM_LOG_ERROR," Invalid LED instance passed ");
            }

            break;
#ifdef SHIM_CONFIG_PANORAMA_HDD_SUPPORT
/* ADDING HDD READ ERROR COUNT */
        case PAN_PARAM_U_HDD_i_READ_ERROR_COUNT:
#ifdef PANORAMA_LEGACY_PLATFORM_SUPPORT
  	 pVal->uint32=0;
        status = COREDIAG_API_STATUS_OK;
#else   /* PANORAMA_LEGACY_PLATFORM_SUPPORT */
            if((pInstance >=0) && (pInstance < f_num_max_hdd_instances))
            {
                uint32_t val;
                val=SHIMGetSmartInfo(f_diag_hdd_params[pInstance].hdd_device_name,COREDIAG_API_PARAM_U_HDD_i_READ_ERROR_COUNT);
                pVal->uint32 = val;
                PANORAMA_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Value of READ ERROR COUNT is %lu",val);
                status = COREDIAG_API_STATUS_OK;
            }
            else
            {
                PANORAMA_DBG(ALL_FEATURES,SHIM_LOG_ERROR," Invalid HDD instance passed ");
            }
#endif   /* PANORAMA_LEGACY_PLATFORM_SUPPORT */
            break;

        case PAN_PARAM_U_HDD_i_REALLOCATED_SECTOR_COUNT:
#ifdef PANORAMA_LEGACY_PLATFORM_SUPPORT
  	 pVal->uint32=0;
        status = COREDIAG_API_STATUS_OK;
#else   /* PANORAMA_LEGACY_PLATFORM_SUPPORT */
            if((pInstance >= 0) && (pInstance <f_num_max_hdd_instances))
            {
                uint32_t size;
                size=SHIMGetSmartInfo(f_diag_hdd_params[pInstance].hdd_device_name,COREDIAG_API_PARAM_U_HDD_i_REALLOCATED_SECTOR_COUNT);
                pVal->uint32=size;
                PANORAMA_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Value of REALLOCATED ERROR COUNT is %lu",size);
                status = COREDIAG_API_STATUS_OK;
            }
            else
            {
                PANORAMA_DBG(ALL_FEATURES,SHIM_LOG_ERROR," Invalid HDD instance passed ");
            }
#endif	/* PANORAMA_LEGACY_PLATFORM_SUPPORT */

            break;

        case PAN_PARAM_I_HDD_i_TEMPERATURE:
#ifdef PANORAMA_LEGACY_PLATFORM_SUPPORT
  	 pVal->uint32=0;
        status = COREDIAG_API_STATUS_OK;
#else   /* PANORAMA_LEGACY_PLATFORM_SUPPORT */
            if((pInstance >= 0)&& (pInstance <f_num_max_hdd_instances))
            {
                uint32_t temp;
                temp=SHIMGetSmartInfo(f_diag_hdd_params[pInstance].hdd_device_name,COREDIAG_API_PARAM_I_HDD_i_TEMPERATURE);
                pVal->uint32 = (temp-SHIM_CELCIUS_TO_KELVIN_OFFSET);
                PANORAMA_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Value of HDD_TEMPERATURE is %lu\n",temp);
                status = COREDIAG_API_STATUS_OK;
            }
            else
            {
                PANORAMA_DBG(ALL_FEATURES,SHIM_LOG_ERROR," Invalid HDD instance passed ");
            }
#endif	/* PANORAMA_LEGACY_PLATFORM_SUPPORT */
            break;

        case PAN_PARAM_S_HDD_i_MODEL_NUM:
#ifdef PANORAMA_LEGACY_PLATFORM_SUPPORT
            strcpy(pVal->string ,"Not Available");
            status = COREDIAG_API_STATUS_OK;
#else   /* PANORAMA_LEGACY_PLATFORM_SUPPORT */
            if((pInstance >= 0)&&(pInstance <f_num_max_hdd_instances))
            {
                strcpy(pVal->string,f_diag_hdd_params[pInstance].hdd_model_num);
                PANORAMA_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"HDD MODEL NUMBER is %s",f_diag_hdd_params[pInstance].hdd_model_num);
                status = COREDIAG_API_STATUS_OK;
            }
            else
            {
                PANORAMA_DBG(ALL_FEATURES,SHIM_LOG_ERROR," Invalid HDD instance passed ");
            }
#endif	/* PANORAMA_LEGACY_PLATFORM_SUPPORT */
            break;

        case PAN_PARAM_S_HDD_i_SERIAL_NUM:
#ifdef PANORAMA_LEGACY_PLATFORM_SUPPORT
            strcpy(pVal->string ,"Not Available");
            status = COREDIAG_API_STATUS_OK;
#else   /* PANORAMA_LEGACY_PLATFORM_SUPPORT */

            if((pInstance >= 0)&&(pInstance <f_num_max_hdd_instances))
            {
                strcpy(pVal->string,f_diag_hdd_params[pInstance].hdd_serial_num);
                PANORAMA_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"HDD SERIAL NUMBER is %s",f_diag_hdd_params[pInstance].hdd_serial_num);
                status = COREDIAG_API_STATUS_OK;
            }
            else
            {
                PANORAMA_DBG(ALL_FEATURES,SHIM_LOG_ERROR," Invalid HDD instance passed ");
            }
#endif	/* PANORAMA_LEGACY_PLATFORM_SUPPORT */
            break;

        case PAN_PARAM_S_HDD_i_MANUFACTURER:
#ifdef PANORAMA_LEGACY_PLATFORM_SUPPORT
            strcpy(pVal->hexbinary,"0x0000");
            status = COREDIAG_API_STATUS_OK;
#else   /* PANORAMA_LEGACY_PLATFORM_SUPPORT */
            if((pInstance >= 0)&&(pInstance <f_num_max_hdd_instances))
            {
                strcpy(pVal->hexbinary,f_diag_hdd_params[pInstance].hdd_manufacturer);
                PANORAMA_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"MANUFACTURER  is %s",f_diag_hdd_params[pInstance].hdd_manufacturer);
                status = COREDIAG_API_STATUS_OK;
            }
            else
            {
                PANORAMA_DBG(ALL_FEATURES,SHIM_LOG_ERROR," Invalid HDD instance passed ");
            }
#endif	/* PANORAMA_LEGACY_PLATFORM_SUPPORT */
            break;

        case PAN_PARAM_S_HDD_i_STATUS :
#ifdef PANORAMA_LEGACY_PLATFORM_SUPPORT
            strcpy(pVal->string ,"Not Available");
            status = COREDIAG_API_STATUS_OK;
#else   /* PANORAMA_LEGACY_PLATFORM_SUPPORT */
            if((pInstance >= 0)&&(pInstance <f_num_max_hdd_instances))
            {
                int ret_val=0;
                uint32_t pow_State;
                ret_val= SHIMGetHddPowerState(&pow_State,instance,f_diag_hdd_params[pInstance].hdd_device_name);
                if(ret_val == OK)
                {
                    PANORAMA_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Power state got back successfully %x",pow_State);
                    if(pow_State == 1)
                    {
                        strcpy(pVal->string ,"NORMAL");
                        PANORAMA_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Power state is NORMAL");
                        status = COREDIAG_API_STATUS_OK;

                    }
                    else if(pow_State == 2)
                    {
                        strcpy(pVal->string ,"IDLE");
                        PANORAMA_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Power state is IDLE");
                        status = COREDIAG_API_STATUS_OK;

                    }
                    else if(pow_State == 4)
                    {
                        strcpy(pVal->string ,"STANDBY");
                        PANORAMA_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Power state is STANDBBY");
                        status = COREDIAG_API_STATUS_OK;

                    }
                    else if(pow_State == 8)
                    {
                        strcpy(pVal->string ,"SLEEP");
                        PANORAMA_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Power state is SLEEP");
                        status = COREDIAG_API_STATUS_OK;

                    }
                    else
                    {
                        PANORAMA_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"STATUS NOT FOUND");
                    }

                }
                else
                {
                    PANORAMA_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Error while getting power state");
                }
            }
            else
            {
                PANORAMA_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Invalid instance passed");
            }
#endif	/* PANORAMA_LEGACY_PLATFORM_SUPPORT */
            break;

#endif    /* SHIM_CONFIG_PANORAMA_HDD_SUPPORT */


        case PAN_PARAM_U_LAN_NUMBER_OF_ENTRIES:
            pVal->uint32=GetNumberOfActiveEthernetConnections();
            PANORAMA_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Param: PAN_PARAM_U_LAN_NUMBER_OF_ENTRIES, Number of active Ethernet connections: %d",pVal->uint32);
            status = COREDIAG_API_STATUS_OK;
            break;

        case PAN_PARAM_U_USB_HOST_NUMBER_OF_ENTRIES:
#ifdef SHIM_USB_HOTPLUG_MSD_SUPPORT
  	     pVal->uint32=SHIM_Find_Number_Of_Nodes_In_List(&shim_usbList);
#else   /* SHIM_USB_HOTPLUG_MSD_SUPPORT */
            pVal->uint32=0;
#endif /* SHIM_USB_HOTPLUG_MSD_SUPPORT */
            status = COREDIAG_API_STATUS_OK;

            break;

        default:
            PANORAMA_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"PARAM NOT FOUND");
            status=COREDIAG_API_STATUS_PARAM_NOT_AVAILABLE;
        break;

    }
    /*For these parameters no updation will happen. Everytime GetParam is called for the same,
    we get the diagnostics from Helpers. Hence Semaphore pend or post is not necessary*/

        OSSemPost(panorama_sem);
        return status;

}



/******************************************************************************
 * Function:      SHIMPanoramNumInstances()
 * Inputs:        param     :  COREDIAG_API_PARAM Parameter
 * Ouputs:        pInstances:  integer value to be updated
 * Returns:       HDI_STATUS
 *                    OK/NOT_OK/PARAMETER_ERROR/FEATURE_NOT_SUPPORTED
 * Description:  This function tells the Panorama Agent the number of instances for each type i.e USB,HDD...
 ******************************************************************************/

COREDIAG_API_STATUS SHIMPanoramaGetNumInstances (COREDIAG_API_PARAM param,int dimension,int *pInstances)
{
    /*int dev_count=0;*/
    COREDIAG_API_STATUS status = COREDIAG_API_STATUS_OK;
    UBYTE err=OS_NO_ERR;
    int retVal=0;
    do
    {

       PANORAMA_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_ENTRY,"param - %d", param );
        OSSemPend(panorama_sem,OS_NO_TIMEOUT,&err);
        if(err!=OS_NO_ERR)
        {
            PANORAMA_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Failed to acqurie semaphore");
            return COREDIAG_API_STATUS_NOT_OK;
        }

       /* Parameters checking  */
        if(pInstances == NULL)
        {
           PANORAMA_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"pInstances = %p ", pInstances);
           status = COREDIAG_API_STATUS_NOT_OK;
           break;
        }

        switch(param)
        {

            case PAN_PARAM_B_HDMI_IS_SUPPORTED:
            *pInstances = 0;
            break;

            case PAN_PARAM_S_USB_HOST_i_STATUS:
                   *pInstances =1; /*The host is considered to be only one. Hence the value passed is 1*/
            break;
            case PAN_PARAM_U_USB_HOST_i_DEV_i_CAPACITY:
            case PAN_PARAM_S_USB_HOST_i_DEV_i_DEV_CLASS:
            case PAN_PARAM_S_USB_HOST_i_DEV_i_DEV_PROTOCOL:
            case PAN_PARAM_S_USB_HOST_i_DEV_i_DEV_SUBCLASS:
            case PAN_PARAM_S_USB_HOST_i_DEV_i_MANUFACTURER:
            case PAN_PARAM_S_USB_HOST_i_DEV_i_PRODUCT_ID:
            case PAN_PARAM_S_USB_HOST_i_DEV_i_SERIAL_NUMBER:
            case PAN_PARAM_S_USB_HOST_i_DEV_i_VENDOR_ID:
            case  PAN_PARAM_U_USB_HOST_i_DEVICE_NUMBER_OF_ENTRIES:
               if(dimension==0)
               {
                *pInstances =1;
               }
               if(dimension==1)
               {
                  retVal=SHIM_Find_Number_Of_Nodes_In_List(&shim_usbList);
                  PANORAMA_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Number of devices in the list is %d",retVal);
                  *pInstances=retVal;
               }
            break;

            case  PAN_PARAM_U_USB_HOST_NUMBER_OF_ENTRIES:
                *pInstances =1;
            break;

          /*  case COREDIAG_API_PARAM_U_PANEL_NUM_LEDS:                   */
            case PAN_PARAM_S_PANEL_LED_i_NAME:
            case PAN_PARAM_S_PANEL_LED_i_STATE:
            case PAN_PARAM_U_LED_NUMBER_OF_ENTRIES:
            *pInstances = f_num_max_led_instances;
            break;

            case PAN_PARAM_U_HDD_i_READ_ERROR_COUNT:
            case PAN_PARAM_I_HDD_i_TEMPERATURE:
            case PAN_PARAM_S_HDD_i_SERIAL_NUM:
            case PAN_PARAM_S_HDD_i_MANUFACTURER:
            case PAN_PARAM_S_HDD_i_MODEL_NUM:
            case PAN_PARAM_U_HDD_i_REALLOCATED_SECTOR_COUNT:
            case PAN_PARAM_S_HDD_i_STATUS:
            *pInstances = f_num_max_hdd_instances;

            break;

            case PAN_PARAM_U_LAN_NUMBER_OF_ENTRIES:
            *pInstances =0;
            break;

            default:
            PANORAMA_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_EXIT,"\nNO CASE FOUND\n ");
            status=COREDIAG_API_STATUS_PARAM_NOT_AVAILABLE;
            break;
        }
    }while(0);

    PANORAMA_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_EXIT,"Status = %d ", status);

    OSSemPost(panorama_sem);
    return status;
}


/******************************************************************************
 * Function:      SHIMPanoramaGetNumParams()
 * Inputs:        None
 * Ouputs:        nrOfItems : integer value to be updated
 * Returns:       COREDIAG_API_STATUS
 *                    OK/NOT_OK/
 * Description:  This function returns the total number of params supported by the component
 ******************************************************************************/
COREDIAG_API_STATUS SHIMPanoramaGetNumParams (int *nrOfItems)
{
    COREDIAG_API_STATUS status = COREDIAG_API_STATUS_OK;
    int pn_num_params_supported =0;

     PANORAMA_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_ENTRY,"");
    if(nrOfItems==NULL)
    {
        PANORAMA_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"nrOfItems is NULL ");
        return COREDIAG_API_STATUS_NOT_OK;
    }
    do
    {


#ifdef SHIM_HDMI_SUPPORT
        pn_num_params_supported+=PANORAMA_HDMI_PARAMS_SUPPORTED;
#endif

        pn_num_params_supported+=PANORAMA_USB_PARAMS_SUPPORTED;

#ifdef  USR_IO_FP_LED_SUPPORTED
        pn_num_params_supported+=PANORAMA_LED_PARAMS_SUPPORTED;
#endif /* USR_IO_FP_LED_SUPPORTED  */

/* add no of HDD params */
#ifdef PVR_SUPPORTED

        pn_num_params_supported+=PANORAMA_HDD_PARAMS_SUPPORTED;
#endif

	pn_num_params_supported+=PANORAMA_LAN_PARAMS_SUPPORTED;

        *nrOfItems = pn_num_params_supported;

    }while(0);

    PANORAMA_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_EXIT,"Status = %d, Number Of Params Supported: %d ", status,pn_num_params_supported);
    return status;
}



/******************************************************************************
 * Function:      SHIMPanoramaGetParamsList()
 * Inputs:         param    :  nrOfItems
 * Ouputs:        COREDIAG_API_PARAM : pParameterList
 * Returns:       COREDIAG_API_STATUS
 *                    OK/NOT_OK
 * Description:  This function returns the ParameterList supported by the component
 ******************************************************************************/
COREDIAG_API_STATUS SHIMPanoramaGetParamsList (int *nrOfItems,COREDIAG_API_PARAM *pParameterList)
{
    COREDIAG_API_STATUS status;
    status= COREDIAG_API_STATUS_OK;
    int pindex = 0;

    do
    {
        PANORAMA_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_ENTRY,"");

        /* Parameters checking  */
        if((nrOfItems == NULL) || (pParameterList == NULL))
        {
            PANORAMA_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"nrOfItems = %p , pParameterList = %p", pParameterList);
            status = COREDIAG_API_STATUS_NOT_OK;
            break;
        }

#ifdef SHIM_HDMI_SUPPORT
        pParameterList[pindex++] =PAN_PARAM_B_HDMI_IS_SUPPORTED;
#endif

        pParameterList[pindex++] = PAN_PARAM_S_USB_HOST_i_STATUS;
        pParameterList[pindex++] = PAN_PARAM_U_USB_HOST_i_DEV_i_CAPACITY;
        pParameterList[pindex++] = PAN_PARAM_S_USB_HOST_i_DEV_i_DEV_CLASS;
        pParameterList[pindex++] = PAN_PARAM_S_USB_HOST_i_DEV_i_DEV_PROTOCOL;
        pParameterList[pindex++] = PAN_PARAM_S_USB_HOST_i_DEV_i_DEV_SUBCLASS;
        pParameterList[pindex++] = PAN_PARAM_S_USB_HOST_i_DEV_i_MANUFACTURER;
        pParameterList[pindex++] = PAN_PARAM_S_USB_HOST_i_DEV_i_PRODUCT_ID;
        pParameterList[pindex++] = PAN_PARAM_S_USB_HOST_i_DEV_i_SERIAL_NUMBER;
        pParameterList[pindex++] = PAN_PARAM_S_USB_HOST_i_DEV_i_VENDOR_ID;
        pParameterList[pindex++] = PAN_PARAM_U_USB_HOST_NUMBER_OF_ENTRIES;
        pParameterList[pindex++] = PAN_PARAM_U_USB_HOST_i_DEVICE_NUMBER_OF_ENTRIES;

#ifdef  USR_IO_FP_LED_SUPPORTED
       /* pParameterList[pindex++] = COREDIAG_API_PARAM_U_PANEL_NUM_LEDS;*/
        pParameterList[pindex++] = PAN_PARAM_S_PANEL_LED_i_NAME;
        pParameterList[pindex++] = PAN_PARAM_S_PANEL_LED_i_STATE;
        pParameterList[pindex++] = PAN_PARAM_U_LED_NUMBER_OF_ENTRIES;
#endif /* USR_IO_FP_LED_SUPPORTED  */


/* adding parameterlist for HDD params */
#ifdef SHIM_CONFIG_PANORAMA_HDD_SUPPORT
        pParameterList[pindex++] =  PAN_PARAM_U_HDD_i_READ_ERROR_COUNT;

/*
        // Handled in xdiag by making use of ATA commands.
        pParameterList[pindex++] = PAN_PARAM_I_HDD_i_TEMPERATURE;
*/
        pParameterList[pindex++] = PAN_PARAM_S_HDD_i_SERIAL_NUM;
        pParameterList[pindex++] = PAN_PARAM_S_HDD_i_MANUFACTURER;
        pParameterList[pindex++] = PAN_PARAM_S_HDD_i_MODEL_NUM;
        pParameterList[pindex++] = PAN_PARAM_U_HDD_i_REALLOCATED_SECTOR_COUNT;
        pParameterList[pindex++] = PAN_PARAM_S_HDD_i_STATUS;
#endif

        pParameterList[pindex++] = PAN_PARAM_U_LAN_NUMBER_OF_ENTRIES;

    }while(0);

    PANORAMA_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_EXIT,"Status = %d ", status);
    return COREDIAG_API_STATUS_OK;
}



/******************************************************************************
 * Function:      SHIMPanoramaGetParamsList()
 * Inputs:         param    :  nrOfItems
 * Ouputs:        COREDIAG_API_PARAM : pParameterList
 * Returns:       COREDIAG_API_STATUS
 *                    OK/NOT_OK
 * Description:  This function returns the firstIndex of the parameter supported
 *                  by the component ***FOR FUTURE USE***
 ******************************************************************************/

COREDIAG_API_STATUS SHIMPanoramaGetInstanceRange (COREDIAG_API_PARAM param, int32_t dimension, uint32_t *pFirstIndex, uint32_t *pNumInstances)
{
    UBYTE err=OS_NO_ERR;
    PANORAMA_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_ENTRY,"");

    if(pFirstIndex ==NULL || pNumInstances ==NULL)
    {
        return COREDIAG_API_STATUS_NOT_OK;
    }
    OSSemPend(panorama_sem,OS_NO_TIMEOUT,&err);
    if(err!=OS_NO_ERR)
    {
        PANORAMA_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Failed to acqurie semaphore");
        return COREDIAG_API_STATUS_NOT_OK;
    }


    switch(param)
    {
#ifdef SHIM_HDMI_SUPPORT

        case PAN_PARAM_B_HDMI_IS_SUPPORTED:
            *pNumInstances=PANORAMA_HDMI_PARAMS_SUPPORTED;
            *pFirstIndex = 0;
            break;
#endif

        case PAN_PARAM_S_USB_HOST_i_STATUS:
        case PAN_PARAM_U_USB_HOST_i_DEV_i_CAPACITY:
/*
        case PAN_PARAM_H_USB_HOST_i_DEV_i_DEV_CLASS:
        case PAN_PARAM_H_USB_HOST_i_DEV_i_DEV_PROTOCOL:
        case PAN_PARAM_H_USB_HOST_i_DEV_i_DEV_SUBCLASS:
*/
        case PAN_PARAM_S_USB_HOST_i_DEV_i_MANUFACTURER:

        case PAN_PARAM_S_USB_HOST_i_DEV_i_PRODUCT_ID:
        case PAN_PARAM_S_USB_HOST_i_DEV_i_SERIAL_NUMBER:
        case PAN_PARAM_S_USB_HOST_i_DEV_i_VENDOR_ID:
        case PAN_PARAM_U_USB_HOST_NUMBER_OF_ENTRIES:
        case PAN_PARAM_U_USB_HOST_i_DEVICE_NUMBER_OF_ENTRIES:
            *pNumInstances=PANORAMA_USB_PARAMS_SUPPORTED;
            *pFirstIndex = 0;
            break;

#ifdef  USR_IO_FP_LED_SUPPORTED
       /* case COREDIAG_API_PARAM_U_PANEL_NUM_LEDS:                  */
        case PAN_PARAM_S_PANEL_LED_i_NAME:
        case PAN_PARAM_S_PANEL_LED_i_STATE:
        case PAN_PARAM_U_LED_NUMBER_OF_ENTRIES:
            *pNumInstances=PANORAMA_LED_PARAMS_SUPPORTED;
            *pFirstIndex = 0;
            break;
#endif


#ifdef PVR_SUPPORTED
        case PAN_PARAM_U_HDD_i_READ_ERROR_COUNT:
        case PAN_PARAM_I_HDD_i_TEMPERATURE:
        case PAN_PARAM_S_HDD_i_SERIAL_NUM:
        case PAN_PARAM_S_HDD_i_MANUFACTURER:
        case PAN_PARAM_S_HDD_i_MODEL_NUM:
        case PAN_PARAM_U_HDD_i_REALLOCATED_SECTOR_COUNT:
        case PAN_PARAM_S_HDD_i_STATUS:
            *pFirstIndex = 0;
            *pNumInstances=PANORAMA_HDD_PARAMS_SUPPORTED;
            break;
#endif


        case PAN_PARAM_U_LAN_NUMBER_OF_ENTRIES:
            *pFirstIndex = 0;
            *pNumInstances=PANORAMA_LAN_PARAMS_SUPPORTED;
            break;

    default:
        PANORAMA_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"NO CASE SUPPORTED");
        break;
    }

    OSSemPost(panorama_sem);
    PANORAMA_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_EXIT,"");
    return COREDIAG_API_STATUS_OK;
}



#endif


