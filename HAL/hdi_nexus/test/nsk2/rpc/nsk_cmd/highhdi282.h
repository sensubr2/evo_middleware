/*============================================================================
=  Copyright (c) 1995 - 2005 : NDS Limited
=
=  P R O P R I E T A R Y    &    C O N F I D E N T I A L
=
=  The copyright of this code and related documentation is vested in NDS
=  Limited and may not be used except in accordance with the terms of the
=  license that you have entered into with NDS Limited.
=  Use of this material without an express license from NDS Limited shall be
=  an infringement of copyright and any other intellectual property rights
=  that may be incorporated with this material.  
=  This software is intended for internal use only and is supplied "AS-IS"
=  with no other warranty expressed or implied. 
==============================================================================
=
=  Project Name         :   NSK2 
=  Task/Module Name     :   NSK2 Content Module Drivers
=  File Name            :   highhdi282.h
=  Author               :   Zvika Naparstek
=  Creation Date        :   January 2010
=
=  Description          :   This is the header file for 282 glue
=
============================================================================*/

#if !defined(H_HIGHHDI282)
#define H_HIGHHDI282

#define NSK2HDI_MAX_CMC_TBL                  10
#define NSK2HDI_MAX_GROUPS_NUM               2
#define NSK2HDI_MAX_SOC_CHILD_DEVICE_NUM     4/*OTP, NSK, CMT, MEM2MEM*/
#define NSK2HDI_DEFAULT_NSKM_DEVICE_ID       1
#define NSK2HDI_DEFAULT_INPUT_DATA_LEN       80 /*5 keys * 16*/
#define NSK2HDI_DESCIPTORS_LIST_MAX_LEN      512 /*100*/

typedef struct _NSK2HDI_GROUP_INFO 
{
    NSK2HDI_CHILD_DEVICE group;
    NDS_UBYTE            desc_group[NSK2HDI_DESCIPTORS_LIST_MAX_LEN]; 
	NDS_ULONG            desc_size;
}NSK2HDI_GROUP_INFO;


/*   Encryption scheme values definition   */

#define DES_2KEY_DED                   0x02
#define DES_DED_2KEY_WITH_TWIST        0x03
#define DES_DED_2KEY_WITH_HALF_TWIST   0x04

#define AES_128_WITH_128_CW             0x10                 

/*          NCPU Commands definitions         */
#define VGK_AES_LOAD_ESA_CW             0x60
#define VGK_TDES_LOAD_ESA_CW            0x61
#define VGK_AES_CHALLENGE_RESPONSE      0x62
#define VGK_TDES_CHALLENGE_RESPONSE     0x63
#define AVK_LOAD_ESA_CW                 0x64
#define AVK_LOAD_LOCAL_ESA_CW           0x65
#define SET_ESA_CW                      0x66
#define FORCE_KTE                       0x67
#define GET_RAND                        0x70
#define LOAD_MODULUS                    0x71
#define LOAD_EXPONENT                   0x72
#define MODULAR_EXPONENTIATION          0x73


#define DEFAULT_CONTROL_BLOCK           0x01



#define ALGORITHM_DESC_MAX_LENGTH		  6

#define MAX_CHANNELS                      6
#define MAX_XCONNECTIONS                  6

typedef struct CM_CHANNEL_ {

    NSK2HDI_HANDLE  CmChannelHandle;
    NSK2HDI_HANDLE  CaPIDProxyHandle;
    NDS_USHORT      pid;
    void            *cookie;

} CM_CHANNEL;

typedef struct CONNECTION_INFO_ {
    
    NDS_ULONG       x_connection;
    unsigned char   descrambler_type;
    unsigned char   esa_select;
    unsigned char   esa_subselect;
    NDS_ULONG       esaSelection;
    unsigned char   ExtendedVarId[3];
    NDS_ULONG       CurrentChannelIndex;
    unsigned char   ca_value;
    CM_CHANNEL      cm_channel[MAX_CHANNELS];
    NDS_ULONG       lda_desc_size; 
    NDS_UBYTE       lda_desc[ALGORITHM_DESC_MAX_LENGTH];
    NDS_ULONG       esa_desc_size;
    NDS_UBYTE       esa_desc[ALGORITHM_DESC_MAX_LENGTH];
    NDS_ULONG       lsa_desc_size;
    NDS_UBYTE       lsa_desc[ALGORITHM_DESC_MAX_LENGTH];
} CONNECTION_INFO;


#define HD_MAX_HW_MODULES 10
#define MAX_TSCHANEL 3
/* ***** Defines ***** */
#define HD_OK                                           0
#define HD_INCORRECT_VALUES                             3
#define HD_RESOURCE_FAIL                                4
#define HD_INSUFFICIENT_BUFFER                          5
#define HD_NOT_RELEVANT                                 6
#define HD_SCHEME_NOT_SUPPORTED                         7
#define HD_FUNCTIONALITY_NOT_AVAILABLE_UNTIL_RESTART    8
#define HD_FUNCTIONALITY_PERMANENTLY_NOT_AVAILABLE      9
#define HD_INFO_NOT_AVAILABLE                           10

#define HD_INVALID_PID                                  0xFFFF
#define HD_INVALID_CONNECTION                           0xFFFFFFFFL
#define HD_INVALID_BUFFER_NUMBER                        2

/*
 *  TBD Esthy - These defines should be moved to another file
 */
typedef enum
{
    DVB_CSA2,
    CPCM_LSA_MDI_CBC,
    SYNAMEDIA_AES,
    DVB_CSA2_CONFORMANCE,
    DVB_CSA3,
    DIRECTV_A3_AES
}HWSEC_REG_3014;



#define HD_DISABLE_TID                                  0x00
#define HD_ENABLE_TID                                   0x01
#define HD_ENABLE_TID_NDC                               0x02

#define HDX_PROP_ECM_FILTERS                            0x01
#define HDX_PROP_EMM_FILTERS                            0x02
#define HDX_PROP_DESCRAMBLERS                           0x03
#define HDX_PROP_DESC_PROPERTIES_INFO                   0x04
#define HDX_PROP_UART_MODULE                            0x05

#define HDX_PROP_ECM_FILTERS_TAG                        0x01
#define HDX_PROP_EMM_FILTERS_TAG                        0x02
#define HDX_PROP_DESCRAMBLERS_TAG                       0x03
#define HDX_PROP_CHIP_TYPE_TAG                          0x04
#define HDX_PROP_HASH_KEY_TAG                           0x05
#define HDX_PROP_CHIP_ID_TAG                            0x06
#define HDX_PROP_KEY_LADDER_DEPTH_TAG                   0x07
#define HDX_PROP_ENABLE_FLAGS_TAG                       0x08
#define HDX_PROP_UART_MODULE_TAG                        0x09




typedef struct _NSK2HDI_FTABLE
{
    NDS_ULONG   version;
    /* SoC device functions*/
    NSK2HDI_CaSoCGroupDevice_Open                                   *SoC_Open; /*!< @brief TBD*/
    NSK2HDI_CaSoCGroupDevice_Close                                  *SoC_Close;/*!< @brief TBD*/
    NSK2HDI_CaSoCGroupDevice_EnumerateChildren                      *SoC_EnumerateChildren;/*!< @brief TBD*/
    NSK2HDI_CaSoCGroupDevice_RegisterEnumerationChangeCB            *SoC_RegisterEnumerationChangeCB;/*!< @brief TBD*/
    /* end of SoC device functions*/
    
    /* CMChannel device functions*/
    NSK2HDI_CmChannelDevice_Open                                    *CmC_Open;/*!< @brief TBD*/
    NSK2HDI_CmChannelDevice_Close                                   *CmC_Close;/*!< @brief TBD*/
    NSK2HDI_CmChannelDevice_Configure                               *CmC_Configure;/*!< @brief TBD*/
    NSK2HDI_CmChannelDevice_WriteTransportKey                       *CmC_WriteTransportKey;/*!< @brief TBD*/
    NSK2HDI_CmChannelDevice_InvalidateKeys                          *CmC_InvalidateKeys;/*!< @brief TBD*/
    NSK2HDI_CmChannelDevice_GetCookie                               *CmC_GetCookie;/*!< @brief TBD*/
    /* end of CMChannel device functions*/
    
    /* CMTable device functions*/
    NSK2HDI_CmChannelTableDevice_Open                               *CmT_Open;/*!< @brief TBD*/
    NSK2HDI_CmChannelTableDevice_Close                              *CmT_Close;/*!< @brief TBD*/
	NSK2HDI_CmChannelGroupDevice_Open                               *CmT_GroupDeviceOpen;/*!< @brief TBD*/
	NSK2HDI_CmChannelGroupDevice_Close                              *CmT_GroupDeviceClose;/*!< @brief TBD*/
	NSK2HDI_CmChannelGroupDevice_GetProperties                      *CmT_GroupDeviceGetProperties;/*!< @brief TBD*/
    NSK2HDI_CmChannelTableDevice_EnumerateChildren                  *CmT_EnumerateChildren;/*!< @brief TBD*/
    /* end of CMTable device functions*/
    
    /* CAProxy device functions*/
    NSK2HDI_CaPIDProxy_Open                                         *CaPP_Open;/*!< @brief TBD*/
    NSK2HDI_CaPIDProxy_Close                                        *CaPP_Close;/*!< @brief TBD*/
    NSK2HDI_CaPIDProxy_SetPrimaryStreamPID                          *CaPP_SetPrimaryStreamPID;/*!< @brief TBD*/
	NSK2HDI_CaPIDProxy_SetPrimaryStreamCmChannel                    *CaPP_SetPrimaryStreamCmChannel;/*!< @brief TBD*/
    NSK2HDI_CaPIDProxy_RemovePrimaryStreamCmChannel                 *CaPP_RemovePrimaryStreamCmChannel;/*!< @brief TBD*/
    NSK2HDI_CaPIDProxy_SetSecondaryStream                           *CaPP_SetSecondaryStream;/*!< @brief TBD*/
    NSK2HDI_CaPIDProxy_RemoveSecondaryStream                        *CaPP_RemoveSecondaryStream;/*!< @brief TBD*/
    /* end of CAProxy device functions*/
    
    /* NSK device functions*/
    NSK2HDI_NskDevice_Open                                          *Nsk_Open;/*!< @brief TBD*/
    NSK2HDI_NskDevice_Close                                         *Nsk_Close;/*!< @brief TBD*/
    NSK2HDI_NskDevice_Read8                                         *Nsk_Read8;/*!< @brief TBD*/
    NSK2HDI_NskDevice_Write8                                        *Nsk_Write8;/*!< @brief TBD*/
    NSK2HDI_NskDevice_Read32                                        *Nsk_Read32;/*!< @brief TBD*/
    NSK2HDI_NskDevice_Write32                                       *Nsk_Write32;/*!< @brief TBD*/
    NSK2HDI_NskDevice_ExecuteCmd                                    *Nsk_ExecuteCmd;/*!< @brief TBD*/
    NSK2HDI_NskDevice_RegisterEventCB                               *Nsk_RegisterEventCB;/*!< @brief TBD*/
    NSK2HDI_NskDevice_AcknowledgeKte                                *Nsk_AcknowledgeKte;/*!< @brief TBD*/
    NSK2HDI_NskDevice_BasicInitializationComplete                   *Nsk_BasicInitializationComplete;/*!< @brief TBD*/
    /* end of NSK device functions*/
    
    /* M2M Table device functions*/
    NSK2HDI_M2MTableDevice_Open                                     *M2m_TableDevice_Open;/*!< @brief TBD*/
    NSK2HDI_M2MTableDevice_Close                                    *M2m_TableDevice_Close;/*!< @brief TBD*/
    NSK2HDI_M2MTableDevice_EnumerateChildren                        *M2m_TableDevice_EnumerateChildren;/*!< @brief TBD*/
    /* end of M2M Table device functions*/
    
    /* M2M Channel Group device functions*/
    NSK2HDI_M2MChannelGroupDevice_Open                              *M2m_ChannelGroupDevice_Open;/*!< @brief TBD*/
    NSK2HDI_M2MChannelGroupDevice_Close                             *M2m_ChannelGroupDevice_Close;/*!< @brief TBD*/
    NSK2HDI_M2MChannelGroupDevice_GetProperties                     *M2m_ChannelGroupDevice_GetProperties;/*!< @brief TBD*/
    /* end of M2M Channel Group device functions*/
    
    /* M2M Channel device functions*/
    NSK2HDI_M2MChannelDevice_Open                                   *M2m_ChannelDevice_Open;/*!< @brief TBD*/
    NSK2HDI_M2MChannelDevice_Close                                  *M2m_ChannelDevice_Close;/*!< @brief TBD*/
    NSK2HDI_M2MChannelDevice_Configure                              *M2m_ChannelDevice_Configure;/*!< @brief TBD*/
    NSK2HDI_M2MChannelDevice_WriteM2MKey                            *M2m_ChannelDevice_WriteM2MKey;/*!< @brief TBD*/
    NSK2HDI_M2MChannelDevice_NSKWriteM2MKey                         *M2m_ChannelDevice_NSKWriteM2MKey;/*!< @brief TBD*/
    NSK2HDI_M2MChannelDevice_GetCookie                              *M2m_ChannelDevice_GetCookie;/*!< @brief TBD*/
    /* end of M2M Group device functions*/

    /* DMA device functions*/
    NSK2HDI_DMADevice_Open                                          *Dma_Device_Open;/*!< @brief TBD*/
    NSK2HDI_DMADevice_Close                                         *Dma_Device_Close;/*!< @brief TBD*/
    NSK2HDI_DMADevice_GetProperties                                 *Dma_Device_GetProperties;/*!< @brief TBD*/
    NSK2HDI_DMADevice_WriteData                                     *Dma_Device_WriteData;/*!< @brief TBD*/
    /* end of DMA device functions*/

    /* OTP device functions*/
    NSK2HDI_OtpDevice_Open                                          *Otp_Open;/*!< @brief TBD*/
    NSK2HDI_OtpDevice_Close                                         *Otp_Close;/*!< @brief TBD*/
    NSK2HDI_OtpDevice_GetProperties                                 *Otp_GetProperties;/*!< @brief TBD*/
    /* end of OTP device functions*/
    
}NSK2HDI_FTABLE;


void NSK2HDI_GetVtable(NSK2HDI_FTABLE * nskm_vtable);


#endif
