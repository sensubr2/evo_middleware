/*
    Copyright (c) NDS Limited 2006

    P R O P R I E T A R Y  & C O N F I D E N T I A L

    The copyright of this code and related documentation together with
    any other associated intellectual property rights are vested in
    NDS Limited and may not be used except in accordance with the terms
    of the licence that you have entered into with NDS Limited.
    Use of this material without an express licence from NDS Limited
    shall be an infringement of copyright and any other intellectual
    property rights that may be incorporated with this material.
*/

#ifndef CDI_GLUE_API_H
#define CDI_GLUE_API_H
/**
 * @mainpage CDI GLUE API - VideoGuard CDI GLUE API
 *
 * @author Julia Rabinovich
 * @date 13/04/2006
*
 * @file cdi_glue_api.h

 * @brief VideoGuard VideoGuard CDI GLUE API


 * This file contains the definitions and functions of the VideoGuard Conditional CDI GLUE
 * Document: VERN3-API-505 CDI Glue API 
  */

#define CDI_EMM_REQUEST                               0
#define CDI_ECM_REQUEST                               1
#define CDI_TSCHANNEL_ID_REQUEST                      2
#define CDI_DESC_REQUEST                              3
#define CDI_SC_REQUEST                                4 /* OBSOLETE */ 
#define CDI_ECM_CORRUPTOR_REQUEST                     5
#define CDI_REMUX_REQUEST                             6
#define CDI_SECONDARY_SCRAMBLING_CONTROL_REQUEST      7
#define CDI_SECONDARY_SCRAMBLING_CHANNEL_REQUEST      8
#define CDI_SECONDARY_SCRAMBLING_ATTACH_REQUEST       9
#define CDI_ICAM_CONTROL_REQUEST                      10 /* OBSOLETE */
#define CDI_TPID_ID_REQUEST                           12
#define CDI_TPID_TRANSLATE_CMD                        13
#define CDI_EMM_SECTION_TRANSLATE_CMD                 14
#define CDI_TPID_ID_RELEASE                           15
#define CDI_NVRAM_REQUEST                             16
#define CDI_ECM_SECTION_TRANSLATE_CMD                 17
#define CDI_AV_REQUEST                                18
#define CDI_TPID_ID_AND_BANK_REQUEST                  19
#define CDI_DEVICE_IDS_REQUEST                             20 
#define CDI_SECONDARY_SCRAMBLING_MEM2MEM_CHANNEL_REQUEST   21
#define CDI_DEV_AVCHIP_BASE                                22
#define CDI_SECONDARY_SCRAMBLING_MEM2MEM_CHANNEL_RELEASE   23
#define CDI_TS_CHANNEL_REQUEST                             24
#define CDI_LEGACY_NVRAM_REQUEST                           25
#define CDI_GET_SECTION_FILTER_BANK_CAPABILITY             26
#define CDI_TPID_ID_AND_BANK_RELEASE                       27

 

/* pointer to the following structure is passed instead of char * 
with request CDI_TPID_TRANSLATE_CMD */
typedef struct  _CDI_TPID_DEVICE_INFO
{
   unsigned char tpid_id;
   unsigned char *tpid_device_name;
}CDI_TPID_DEVICE_INFO;

/* pointer to the following structure is passed instead of char * 
with request CDI_TPID_ID_AND_BANK_REQUEST */
typedef struct _CDI_TPID_BANK
{
   unsigned char max_num_section_filters;
   unsigned char tpid_id;
   unsigned char bank_id;
}CDI_TPID_BANK;

/* pointer to the following structure is passed with request 
CDI_SECONDARY_SCRAMBLING_MEM2MEM_CHANNEL_REQUEST
*/
typedef struct  _CDI_MEM2MEM_DEVICE_INFO
{
    unsigned char *ss_control_device_name;
    unsigned char *ss_channel_device_name;
    unsigned long  supported_algorithm_mask;   
}CDI_MEM2MEM_DEVICE_INFO;

#define MAX_DEVICE_NAME_LENGTH					128U
#define CDI_INVALID_XCONNECTION					0xFFFFFFFFU	
#define MAX_DEVICE_IDS_NUM                      4U

void CDI_Init(void);
int CDI_TranslateXconnection(unsigned long x_connection, int request_type, char *buffer);
int CDI_GetDiagData(unsigned char *data, unsigned long *data_length);
void CDI_Shut(void);
int CDI_OpenFifo(char *fifo_name, int *read_fd, int *write_fd);


/* CDI_TranslateXconnection FORMAT:
CDI_EMM_REQUEST      
     output : 
            "/dev/nds/demuxN/icamM/icamemmfilter"
CDI_ECM_REQUEST                               
     output :
            "/dev/nds/demuxN/icamM/icamecmfilter"
CDI_TSCHANNEL_ID_REQUEST                      
    output : 
            Byte 0 - tschannel_id
CDI_DESC_REQUEST                              
    output : 
            "/dev/nds/demuxN/icamM/descrambler" or "/dev/nds/demuxN/descrambler"
CDI_SC_REQUEST                                
    OBSOLETE since version 2.4
    output : 
            "/dev/nds/demuxN/icamM/screader" or "/dev/nds/screaderN" .
    To be removed - not used any more can't be removed now - there is dependency in hdi2cdi_shim component
CDI_ECM_CORRUPTOR_REQUEST                    
    output : 
            "/dev/nds/demuxN/ecmcorruptor"
CDI_REMUX_REQUEST                             
    CHANGED in version 3.0
    output : 
            Byte 1 - remux_id
            Byte 0 - demux_id, 
CDI_SECONDARY_SCRAMBLING_CONTROL_REQUEST      
    output : 
            "/dev/nds/secondaryscramblingN/control
CDI_SECONDARY_SCRAMBLING_CHANNEL_REQUEST      
    output : 
            "/dev/nds/secondaryscramblingN/channelM
CDI_SECONDARY_SCRAMBLING_ATTACH_REQUEST       
    output :
CDI_ICAM_CONTROL_REQUEST                      
      OBSOLETE since version 2.4
      output 
            "/dev/nds/demuxN/icamM/control"
CDI_TPID_ID_REQUEST                           
    output : 
            Byte 0 - tpidfilter_id
CDI_TPID_TRANSLATE_CMD                        
    in/out parameter is a pointer to CDI_TPID_DEVICE_INFO structure. 
    input:
            tpid_id is set to the ID of the tpidfilter allocated using CDI_TPID_ID_REQUEST or CDI_TPID_ID_AND_BANK_REQUEST. 
    output:
            tpid_device_name is set to the device name "/dev/nds/demuxN/tpidfilterM" 
CDI_EMM_SECTION_TRANSLATE_CMD                 
    output:
            "/dev/nds/demuxN/sectionfilter"
CDI_TPID_ID_RELEASE                           
    input : 
            Byte 0 - tpidfilter_id
CDI_NVRAM_REQUEST                             
    input : 
    x_connection - 0 for NVRAM, 1 for FLASH
    output: 
            "/dev/nds/nvramN"
CDI_ECM_SECTION_TRANSLATE_CMD                 
    output:
            "/dev/nds/demuxN/sectionfilter" 
CDI_AV_REQUEST                                
CDI_TPID_ID_AND_BANK_REQUEST 
    ADDED in version 3.0                 
    in/out parameter points to CDI_TPID_BANK structure. 
    input: 
            max_num_section_filters set to the maximum number of section filters that will be opened and attached to the allocated tpid_id. 
    output:
            tpid_id is set to the allocated tpid ID, 
            bank_id is set to the assigned section filter bank ID.
CDI_DEVICE_IDS_REQUEST                        
    ADDED in version 3.01
    output : 
            Byte 0 - demux_id, 
            Byte 1 - icam_id, 
            Byte 2 - tschannel_id, 
            Byte 3 - remux_id . 


CDI_SECONDARY_SCRAMBLING_MEM2MEM_CHANNEL_REQUEST       
    ADDED in version 3.01
   in/out parameter is a pointer to CDI_MEM2MEM_DEVICE_INFO structure. 
    input:
    supported_algorithm_mask is set to the required algorithm types. 
    output:
                ss_control_device_name is set to the device name ""/dev/nds/secondaryscramblingN/control" 
                ss_channel_device_name is set to the device name "/dev/nds/secondaryscramblingN/channelM" 


Available algorithms defined in "secondaryscramblingchannel.h":
SECONDARY_SCRAMBLING_ALGORITHM_AES_ECB  
SECONDARY_SCRAMBLING_ALGORITHM_AES_CBC  
SECONDARY_SCRAMBLING_ALGORITHM_DES_ECB  
SECONDARY_SCRAMBLING_ALGORITHM_DES_CBC    
SECONDARY_SCRAMBLING_ALGORITHM_TRI_DES_ABA_ECB
SECONDARY_SCRAMBLING_ALGORITHM_NSA_1          
SECONDARY_SCRAMBLING_ALGORITHM_NSA_2_MDD      
SECONDARY_SCRAMBLING_ALGORITHM_NSA_2_MDI      
SECONDARY_SCRAMBLING_ALGORITHM_TRI_DES_ABA_CBC  

CDI_SECONDARY_SCRAMBLING_MEM2MEM_CHANNEL_RELEASE     
    ADDED in version 3.01
   in/out parameter is a pointer to CDI_MEM2MEM_DEVICE_INFO structure. 
    input:
           ss_control_device_name is set to the device name ""/dev/nds/secondaryscramblingN/control" 
           ss_channel_device_name is set to the device name "/dev/nds/secondaryscramblingN/channelM"
           the values must be the same as the ones recevied at request time.
*/

#endif /*CDI_GLUE_API_H */

