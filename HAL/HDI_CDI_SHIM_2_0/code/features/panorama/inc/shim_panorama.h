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
 *  Project Name             :  MOR
 *  Task/Module Name    :  HDI to CDI Conversion Layer
 *  File Name                  :  shim_panorama.h
 *  Author                      :  
 *  Originated                 :  17/Sept/2011
 *
 *  Description                :  Support for Panorama Feature 
 *
 ******************************************************************************
 *  Modification History  (Ref. CVS for Modification History)
 *  ---------------------------------------------------------------------------
 *  $Revision:   1.0  $$Author:   Abhiram Narayana  $$Date:   Sept 17 2011 12:55:00  $
 *******************************************************************************/
 /*
 CQ=>ULive01124747- SHIM 2.0 changes for PANORAMA
 CQ=>ULive01268110 - Crash observed on Record LED status update v2.74
 CQ=>ULive01274378 Changes in parameter name due to header file modification for Panorama v2.81
 CQ=>ULive01279234 ->provide the availability of HDCP support of the sink device to CORE v2.90
 */


 
#ifndef SHIM_PANORAMA_PRIV_H
#define SHIM_PANORAMA_PRIV_H

#include "corediag_params_api.h" 
#include "corediag_client.h"  
#include "hdiusrio.h"
#include "pan_params.h"
#include "osw_pnp.h"

#include "shim_utils.h"
#ifdef SHIM_CONFIG_PANORAMA_SUPPORT
/* #defines i.e constants, not macros */
/* defining the number of USB params supported */
#define PANORAMA_USB_PARAMS_SUPPORTED 14
/* defining the number of LED params supported */
#define PANORAMA_LED_PARAMS_SUPPORTED 4
/* defining the number of HDD params supported */
#define PANORAMA_HDD_PARAMS_SUPPORTED 7
/* defining the number of HDMI params supported */
#define PANORAMA_HDMI_PARAMS_SUPPORTED 1
/* defining the number of LAN params supported */
#define PANORAMA_LAN_PARAMS_SUPPORTED 2

#define MAX_LED_NAME_LEN 20      /*maximum size of LED NAME*/
#define MAX_LED_STATE_LEN 10      /*maximum size of LED STATE .. This should match with LED COLER Size*/
#define MAX_LED_TOKENS 10        /*maximum size of LED TOKENS*/
#define MAX_LED_COLOR_LEN 10     /*maximum size of LED COLOR*/
#define PANORAMA_LED_STR_LEN 20  /*STR LEN*/

/*for hdd params */
#define MAX_HDD_SERIAL_NUM_LEN 32         /*maximum size of HDD SERIAL NUM*/
#define MAX_HDD_MODEL_NUM_LEN 256          /*maximum size of HDD MODEL NUM*/
#define MAX_HDD_DEV_NAME_LEN 32           /*maximum size of HDD DEVICE NAME*/  
#define MAX_HDD_NUM_DEV 1             /*number of HDD DEVICES*/  
#define MAX_HDD_MANUFACTURER_NAME 256  /*maximum size of MANUFACTURER NAME*/

/*for usb params*/
#define MAX_USB_DEV_NAME 32                        /*maximum size of USB DEVICE NAME*/
#define MAX_USB_HOST_STATUS_LEN 32              /*maximum size of USB STATUS */
#define MAX_USB_HOST_DEV_MANUFACTURER_LEN 256    /*maximum size of USB MANUFACTURER */
#define MAX_USB_HOST_DEV_PRODUCT_ID_LEN 32      /*maximum size of USB DEVICE PRODUCT ID */
#define MAX_USB_HOST_DEV_SERIAL_NUMBER_LEN 32   /*maximum size of USB SERIAL NUMBER */
#define MAX_USB_HOST_DEV_VENDOR_ID_LEN 32       /*maximum size of USB VENDORID */
#define MAX_USB_NUM_DEV 3                   /*maximum number of USB DEVICES */


/*for hdmi params*/
#define MAX_HDMI_SUPPORTED 1        /*maximum number of HDMI PARAMS SUPPORTED */

/*
enum 
{
COMMAND_LED = 0,
STANDBY_LED = 1,
MAIL_LED = 2,
ALARM_LED = 3,
RECORD_LED = 4,
PLAY_LED = 5,
ONLINE_LED = 6,
FASTFORWARD_LED = 7,
REWIND_LED = 8,
PRIVATE_LED_0 = 9,
PRIVATE_LED_1 = 10,
PRIVATE_LED_2 = 11,
PRIVATE_LED_3 = 12,
PRIVATE_LED_4 = 13,
PRIVATE_LED_5 = 14,
PRIVATE_LED_6 = 15,
PRIVATE_LED_7 = 16,
PRIVATE_LED_8 = 17,
PRIVATE_LED_9 = 18,
PRIVATE_LED_10 = 19,
PRIVATE_LED_11 = 20
};
*/

/*enum for PANORAMA DIAG TYPE*/
typedef enum panorama_diag_type
{
        PANORAMA_USB_DIAG=0,
        PANORAMA_LED_DIAG,
		PANORAMA_HDD_DIAG
}PANORAMA_DIAGTYPE;

/*structure for LED mapping*/
typedef struct
{
	char ledName[PANORAMA_LED_STR_LEN];
	unsigned long  led_hdi_val;
}PanoramaLEDMapping;

/*structure for COREDIAG_USB params*/
typedef struct diag_usb_params
{
 /*map from sdev info */
	char usb_dev_name[MAX_USB_DEV_NAME];
    unsigned long long int  usb_host_device_capacity; 
    unsigned int usb_host_device_class;
    unsigned int usb_host_device_protocol;
    unsigned int usb_host_device_subclass;
    char usb_host_device_manufacturer[MAX_USB_HOST_DEV_MANUFACTURER_LEN];
    char usb_host_device_productid[MAX_USB_HOST_DEV_PRODUCT_ID_LEN];
    char usb_host_device_serialnumber[MAX_USB_HOST_DEV_SERIAL_NUMBER_LEN];
    char usb_host_device_vendorid[MAX_USB_HOST_DEV_VENDOR_ID_LEN];
    struct diag_usb_params *next;
}DIAG_USB_PARAMS ;

/*structure for COREDIAG_LED params*/
typedef struct diag_led_params
{
    char name[MAX_LED_NAME_LEN];
    char state[MAX_LED_STATE_LEN];
	unsigned int pn_hdi_led;
	char oncolor[MAX_LED_COLOR_LEN];	
	char offcolor[MAX_LED_COLOR_LEN];
}DIAG_LED_PARAMS;

/*structure for COREDIAG_HDD params*/
typedef struct diag_hdd_params
{
     char hdd_device_name[MAX_HDD_DEV_NAME_LEN];
     unsigned int  hdd_read_error_count;
     int  hdd_temperature;
     char hdd_serial_num[MAX_HDD_SERIAL_NUM_LEN];
     char hdd_manufacturer[MAX_HDD_MANUFACTURER_NAME];
     char hdd_model_num[MAX_HDD_MODEL_NUM_LEN];
     unsigned int  hdd_reallocated_sector_count;
        /*unsigned int hdd_status*/
}DIAG_HDD_PARAMS;

/*structure for COREDIAG_HDMI params*/
typedef struct diag_hdmi_params
{
    bool hdmi_status;
    bool hdmi_supported;
}DIAG_HDMI_PARAMS;

/* public functions only */

HDI_STATUS SHIMPanoramaInit(void);
HDI_STATUS SHIMPanoramaUpdateParam(COREDIAG_API_PARAM param, int instance, void *new_value);
HDI_STATUS SHIMPanoramaTotalDiagInstance(PANORAMA_DIAGTYPE type,int num);
COREDIAG_API_STATUS SHIMPanoramaGetNumParams (int *nrOfItems);
COREDIAG_API_STATUS SHIMPanoramaGetParamsList (int *nrOfItems,COREDIAG_API_PARAM *pParameterList);
COREDIAG_API_STATUS SHIMPanoramaGetParam(COREDIAG_API_REQ_H reqH,COREDIAG_API_PARAM param,const COREDIAG_PARAM_IVECTOR_t iVec,COREDIAG_API_ABSTRACT_DATA_STORAGE *pVal);

COREDIAG_API_STATUS SHIMPanoramaGetNumInstances (COREDIAG_API_PARAM param,int dimension,int *pInstances);

COREDIAG_API_STATUS SHIMPanoramaGetInstanceRange (COREDIAG_API_PARAM param, int32_t dimension, uint32_t *pFirstIndex, uint32_t *pNumInstances);
void shim_remove_usb_node_from_list (SHIM_LIST_t **shim_list,OSW_PNP_DEV_INFO *pnp_dev_info);
DIAG_USB_PARAMS *shim_add_usb_node_to_list(SHIM_LIST_t **shim_list,OSW_PNP_DEV_INFO *pnp_dev_info);
DIAG_USB_PARAMS *search_usb_dev_info_by_instance(int usb_instance);

void shim_print_usb_data(SHIM_LIST_t **Listnode_to_print);

#endif


#endif /* SHIM_PANORAMA_PRIV_H */

