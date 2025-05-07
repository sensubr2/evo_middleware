/************************************************************************
*Copyright (c) 2010    : NDS
*
* P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
* The copyright of this code and related documentation together with
* any other associated intellectual property rights are vested in
* NDS Limited and may not be used except in accordance with the terms
* of the license that you have entered into with NDS Limited.
* Use of this material without an express license from NDS Limited
* shall be an infringement of copyright and any other intellectual
* property rights that may be incorporated with this material.
*************************************************************************
*
*  Project Name        : Core
*  Task/Module Name    : core_genie
*  File Name           : core_genie.h
*  Author              : Basawaraj P
*  Originated          : 06/05/2014
*
*  Description         : Header file of MW functions for Genie test support
*
**************************************************************************/
#ifndef _CORE_GENIE_H_
#define _CORE_GENIE_H_

#include <stdint.h>

/*------------------ genie config --------------- */
typedef enum
{
    SET_NW_MEDIA_CARRIER    /* added to simulate ethernet removed usecase */
}GENIE_CONFIG_PARAM;


typedef struct _genie_config_params_
{
    BOOLEAN     set_nw_media_carrier; /* added to simulate ethernet removed usecase */

}GENIE_CONFIG_PARAMS;
/*-----------------------------------------*/


/* structures and enums are one to one mapping to SHIM  - start */
/*------------------ Remote --------------- */
typedef enum
{
    CORE_IR_KEY,
    CORE_FP_KEY
}CORE_SHIM_KEY_TYPE;

typedef struct _core_shim_user_io_key_
{
    uint32_t            key_value;      /* 32-bit raw CDI Key */
    CORE_SHIM_KEY_TYPE  key_type;       /* Either IR (or) FP */
}CORE_SHIM_USER_IO_KEY;
/*-----------------------------------------*/


/*------------------ RF ------------------- */
typedef enum
{
    CORE_FRONT_END_UNLOCKED,
    CORE_FRONT_END_LOCKED,
    CORE_FRONT_END_NOT_CONNECTED,
    CORE_FRONT_END_CONNECTED
}CORE_SHIM_TUNER_EVENTS;

typedef struct _core_shim_rf_front_end_
{
    DEVICE_NO               device_no;      /* Tuner Device index */
    uint32_t                mode;           /* Tuner Mode (DVBS/DVBS2/DVBT) */
    CORE_SHIM_TUNER_EVENTS  event;          /* Tuner events */
    void                    *payload;       /* Payload data pass to core */
    USHORT                  payload_size;   /* size of the payload */
}CORE_SHIM_RF_FRONT_END;
/*-----------------------------------------*/


/*------------------ HDMI -----------------*/
typedef enum
{
    CORE_HDMI_HOTUNPLUGGED,
    CORE_HDMI_HOTPLUGGED
}CORE_SHIM_HDMI_DEV_EVENTS;


typedef struct _core_shim_hdmi_dev_output_
{
    CORE_SHIM_HDMI_DEV_EVENTS   event;  /* HDMI events */
}CORE_SHIM_HDMI_DEV_OUTPUT;
/*-----------------------------------------*/


/*-------------- USB/SATA/RGMII -----------*/
typedef enum
{
    CORE_PNP_DEV_HOTPLUGGED,
    CORE_PNP_DEV_HOTUNPLUGGED
}CORE_SHIM_PNP_DEV_EVENT;

typedef struct _core_shim_pnp_device_
{
    UBYTE                   device_no;
    CORE_SHIM_PNP_DEV_EVENT event;      /* PNP Device events */
}CORE_SHIM_PNP_DEVICE;
/*-----------------------------------------*/


/*------------------DeviceInfo-------------*/
typedef enum
{
    CORE_USER_INPUT_DEVICE,     /* IR/FP*/  
    CORE_RF_FRONT_END,          /* Tuner */
    CORE_HDMI_DEV_OUTPUT,       /* HDMI */
    CORE_PNP_DEVICE             /* USB/SATA/RGMII */
}CORE_SHIM_DEVICE_TYPE;

typedef struct _core_shim_device_info_
{
    CORE_SHIM_DEVICE_TYPE           device_type;        
    union
    {
        CORE_SHIM_USER_IO_KEY       user_io_key;
        CORE_SHIM_RF_FRONT_END      rf_front_end;
        CORE_SHIM_HDMI_DEV_OUTPUT   hdmi;
        CORE_SHIM_PNP_DEVICE        pnp_device;
    } type;
}CORE_SHIM_DEVICE_INFO;
/*-----------------------------------------*/

/* structures and enums are one to one mapping to SHIM  - end */

void GenieBootupConfigInit(void);
void GenieRFFrontEndInit (void);

BOOLEAN SimulateGetEthernetConnectionState(void);

STATUS APISetGenieConfigParam(GENIE_CONFIG_PARAM param, TAG config_data);
LONG APIGenieSetDeviceInfo(CORE_SHIM_DEVICE_INFO * device_info);
STATUS APIGenieBlockUnblockExternalKeys(BOOLEAN external_key_flag);
LONG APIGenieResetDeviceInfo(CORE_SHIM_DEVICE_INFO * device_info);
STATUS APIGenieSaveCurrentTime(void );





#endif /* _CORE_GENIE_H_ */

