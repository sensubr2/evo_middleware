/*****************************************************************************
*  Copyright (c) 2001  : NDS Limited
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :
*  Task/Module Name    : HDI/CORE
*  File Name           : hdisys.h
*  Author              :
*  Originated          :
*
*  Description         :
*                      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.6  $$Author:   jhlee  $$Date:   Mar 04 2009 07:53:14  $
*
******************************************************************************/

#ifndef _HDISYS_H
#define _HDISYS_H

/*low power stand by support bit mask definitions*/
#define SHUTDOWN_MODE_SUPPORTED         0x00000001
#define PASSIVE_STANDBY_MODE_SUPPORTED  0x00000002

/* These definitions are used by HDIGetSTBProperty */
#define STB_PROPERTY_MANUFACTURER_NAME           1
#define STB_PROPERTY_MANUFACTURER_ID             2
#define STB_PROPERTY_MODEL_NAME                  3
#define STB_PROPERTY_MODEL_TYPE                  4
#define STB_PROPERTY_MODEL_VER                   5
#define STB_PROPERTY_HW_TYPE                     6
#define STB_PROPERTY_STB_ID                      7
#define STB_PROPERTY_FUSION_OS_PROFILE           8
#define STB_PROPERTY_FUSION_OS_PROFILE_VER       9
#define STB_PROPERTY_FUSION_OS_SW_VER            10
#define STB_PROPERTY_COUNTRY                     11
#define STB_PROPERTY_RTE_SW_VER                  12
#define STB_PROPERTY_OPERATOR_SN                 13
#define STB_PROPERTY_NDS_PERSONALISATION_DATA    14
#define STB_PROPERTY_BSL2_MODEL_TYPE             15
#define STB_PROPERTY_BSL2_SW_VER                 16
#define STB_PROPERTY_BSL2_CONFIG_MODEL_TYPE      17
#define STB_PROPERTY_BSL2_CONFIG_SW_VER          18
#define STB_PROPERTY_BSL3_MODEL_TYPE             19
#define STB_PROPERTY_BSL3_SW_VER                 20
#define STB_PROPERTY_SECONDARY_RTE_MODEL_TYPE    21
#define STB_PROPERTY_SECONDARY_RTE_SW_VER        22
typedef enum
{
    HDI_GET_TEMPERATURE,
    HDI_SET_TEMPERATURE,
    HDI_GET_CONFIGURATION,
    HDI_GET_TEMPERATURE_THRESHOLD,
    HDI_ENABLE_AVC_DIAG,
    HDI_DISABLE_AVC_DIAG
} HDI_ACTION;

typedef enum
{
    HDI_HDD,
    HDI_CPU,
    HDI_RF_FRONT,
    HDI_TEST_POINT,
    HDI_DECODER
} HDI_DEVICE_TYPE;

typedef enum hdi_device_name
{
    HDI_DEVICE_HDMI,
    HDI_DEVICE_TEXT_DISPLAY,
    HDI_DEVICE_POWER,
    HDI_DEVICE_IP_FRONT_END,
    HDI_DEVICE_MEMORY_FRONT_END
} HDI_DEVICE_NAME;

typedef struct
{
    ULONG hdmi_3d_Structure;  /* Supported bitfields shall be or-ed,
                                enum HDI_HDMI_3D_STRUCTURE (hdivideo.h) shall be 
                                used as bitfields */
    ULONG hdmi_3D_ext_data;   /* Supported bitfields shall be or-ed,
                               enum HDI_HDMI_3D_EXT_DATA(hdivideo.h) shall be 
                               used as bitfields */
    ULONG hdmi_vic;           /* Supported bitfields(hdivideo.h) shall be or-ed,
                               enum HDI_HDMI_VIC shall be 
                               used as bitfields */
} HDI_HDMI_VSI_CAPS;

typedef struct hdmi_info_v1    /* This structure is now deprecated and replaced by HDMI_INFO_V2.*/
{
    USHORT hdmi_version_major; /* Major version in number */
    USHORT hdmi_version_minor; /* Minor version in number */
    UBYTE  hdmi_version_revision; /* Revision in alphabet a,b,c,.. */
    UBYTE  reserved1;
    USHORT hdcp_version_major; /* Major version in number */
    USHORT hdcp_version_minor; /* Minor version in number */
    UBYTE  hdcp_version_revision; /* Revision in alphabet a,b,c,.. */
    UBYTE  reserved2;
} HDMI_INFO_V1;

typedef struct hdmi_info_v2
{
    USHORT hdmi_version_major; /* Major version in number */
    USHORT hdmi_version_minor; /* Minor version in number */
    UBYTE  hdmi_version_revision; /* Revision in alphabet a,b,c,.. */
    UBYTE  reserved1;
    USHORT hdcp_version_major; /* Major version in number */
    USHORT hdcp_version_minor; /* Minor version in number */
    UBYTE  hdcp_version_revision; /* Revision in alphabet a,b,c,.. */
    UBYTE  reserved2;
    HDI_HDMI_VSI_CAPS hdmi_vsi_caps; /*HDMI VSI capabilities */
} HDMI_INFO_V2;

typedef struct textdisplay_info_v1
{
    ULONG  supported_charset;      /* Bit fields of the supported charset */
    UBYTE  number_of_rows;         /* Number of rows in the device */
    UBYTE  number_of_units_in_row; /* Number of text units which can be displayed in a row */
    USHORT reserved; 
} TEXT_DISPLAY_INFO_V1;

typedef struct _power_device_info_v1
{
    ULONG  low_power_standby_supported; 
    ULONG  wakeup_sources;      
    ULONG  max_alarm_duration; 
}POWER_DEVICE_INFO_V1;

typedef struct hdi_device_capability
{
    ULONG  version;
    union
    {
        HDMI_INFO_V1 hdmi_info_v1; /* obsolete */
        HDMI_INFO_V2 hdmi_info_v2;
        TEXT_DISPLAY_INFO_V1 text_display_info_v1;
        POWER_DEVICE_INFO_V1 power_device_info_v1;
    } device_info;
} HDI_DEVICE_CAPABILITY;

typedef struct
{
    BOOLEAN polarisation;
    BOOLEAN Lnb22KHz;
    BOOLEAN lnb_short;
    BOOLEAN i2c_fault;
} DIAGNOSTIC_RF_FRONT_END;

typedef struct
{
    ULONG temperature;
} HDI_TEMPERATURE_EXCEEDED;

typedef struct hdi_test_point_info
{
    BOOLEAN test_point_request; /* TRUE if a test point reset has been requested */
} HDI_TEST_POINT_INFO;

typedef struct
{
    HDI_DEVICE_TYPE     device_type;
    union {
        DIAGNOSTIC_RF_FRONT_END  *diagnostic_rf_front_end_p;
        HDI_TEMPERATURE_EXCEEDED *temperature_information_p;
        HDI_TEST_POINT_INFO      *test_point_info_p;
    }diagnostic_type;
} DIAGNOSTIC_INFO;

extern HDI_STATUS HDIWatchdogEnable (void);
extern HDI_STATUS HDIWatchdogKick (void);
extern HDI_STATUS HDIResetSTB (void);

extern HDI_STATUS HDIGetFlashDescp (void **flash_descp_p);
extern HDI_STATUS HDIGetFlashDescp2 (void **flash_descp_p);
extern HDI_STATUS HDIGetBCAAddress (void **bca_address_p);

extern HDI_STATUS HDIDiagnosticsControl (HDI_ACTION action,
                                         HDI_DEVICE_TYPE device_type,
                                         DEVICE_NO device_no,
                                         DIAGNOSTIC_INFO *diag_info_p);

/* yklee: USB */
extern HDI_STATUS HDIGetNonCachedRam(void **non_cached_virt_p,
                                     void **non_cached_phys_p,
                                     ULONG non_cached_size);
extern HDI_STATUS HDIFreeNonCachedRam(void *non_cached_virt_p);

extern HDI_STATUS HDIGetSTBProperty (ULONG property,
                                     ULONG max_length,
                                     UBYTE *data,
                                     ULONG *actual_length);

extern HDI_STATUS HDIGetDeviceSoftwareAddress (void** image_address_p);
extern HDI_STATUS HDIUpdateDeviceSoftware (ULONG device_id,
                                           DEVICE_NO device_no,
                                           UBYTE* image_data_p,
                                           ULONG  image_data_size,
                                           ULONG  image_version);

extern HDI_STATUS HDIGetNumberOfDevices (HDI_DEVICE_NAME device_name,
                                         DEVICE_NO *num_devices_p);

extern HDI_STATUS HDIGetDeviceCapability (HDI_DEVICE_NAME device_name,
                                          DEVICE_NO device_no,
                                          HDI_DEVICE_CAPABILITY *capability_p);

extern HDI_STATUS HDISetRTC (NDS_TIME *rtc_p);
extern HDI_STATUS HDIGetRTC (NDS_TIME *rtc_p);

#endif /* #ifndef _HDISYS_H */

