/*****************************************************************************
*  Copyright (c) 1995 - 1999  : NDS
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS . without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :    Core 2.5
*  Task/Module Name    :    DSMCC
*  File Name           :    dsm_nq.h
*  Author              :    Nicholas Howroyd and K.Cheung
*  Originated          :
*
*  Description         :      Header for dsm_nq.c
*                      :
*
******************************************************************************
*
*  Modification History
*  --------------------
*  Issue    Author   Date     Time     Comment
*
*  $Revision:   1.8  $$Author:   walkeri  $$Date:   Aug 22 2003 14:05:22  $
*
******************************************************************************/

#ifndef DSM_NQ_INCLUDED
#define DSM_NQ_INCLUDED

/****** Defines ******/

/*TEMP: Defines for i packager only*/
#define I_SERVICE_ID_A1 (2001) /* from 4003 */
#define I_SERVICE_ID_B1 (2004) /* from 4004 */
#define I_SERVICE_ID_C1 (2005) /* from 4005 */
#define I_SERVICE_ID_A2 (1001) /* from 3003 */
#define I_SERVICE_ID_B2 (1004) /* from 3004 */
#define I_SERVICE_ID_C2 (1005) /* from 3005 */

#define I_PID_A         (4669)
#define I_PID_B         (4670)
#define I_PID_C         (4671)

#define DATA_BROADCAST_DESC_TAG_VALUE   (0x64)
#define BITS_DESCRIPTOR_LENGTH          (8)

/*endof TEMP*/

/* General Defines*/
#define MAX_START_OBJECT_NAME_LEN         (255)
     
/* Table types for DSM-CC messages */
#define DOWNLOAD_CONTROL_MSG              (0x003B)
#define DOWNLOAD_SERVER_INITIATE_MSG      (0x003B)
#define DOWNLOAD_INFO_INDICATION_MSG      (0x003B)
#define DOWNLOAD_DATA_BLOCK_MSG           (0x003C)
#define NDS_TRIGGER_MSG                   (0x0054)

/* Biop msg definition */
#define BIOP_MAGIC_VALUE                  (0x42494F50UL)
    
/* Dsmcc section header */
#define BYTES_SECTION_HDR                         (8)
#define DSMCC_SECTION_LENGTH_FIELD_WIDTH  (12)
#define SECTION_VERSION_MASK              (0x3E)

/* Dsmcc section tail */
#define BITS_CRC32                        (32)
 
/* Dsmcc message/download_data header */
#define DSMCC_PROTOCOL_DESCRIMINATOR      (8)
#define DSMCC_DSMCC_TYPE                  (8)
#define DSMCC_MESSAGE_ID                  (16)
#define DSMCC_TRANSACTION_ID              (32)
#define DSMCC_DOWNLOAD_ID                 (32)
#define DSMCC_RESERVED_8                  (8)
#define DSMCC_ADAPTATION_LENGTH           (8)
#define DSMCC_MESSAGE_LENGTH              (16)
#define DSMCC_DOWNLOAD_ID                 (32)

/* Module information */
#define DSMCC_MODULE_ID                   (16)
#define DSMCC_MODULE_VERSION              (8)
#define DSMCC_BLOCK_NUMBER                (16)

/* Biop message/download_data header  */
#define BITS_BIOP_MSG_HDR                (96)
#define BITS_BIOP_VERSION_MAJOR          (8)
#define BITS_BIOP_VERSION_MINOR          (8)
#define BITS_BYTE_ORDER                  (8)
#define BITS_MESSAGE_TYPE                (8)
#define BITS_MESSAGE_SIZE                (32)
  
/* Biop message body */
#define BITS_BIOP_MSG_BODY_LEN            (32)


/* DSI definition */ 
#define BITS_SERVER_ID                    (160)
#define BITS_PRIVATE_DATA_LEN             (16)

/* IOP_IOR definitions */
#define BITS_TYPE_ID_LENGTH               (32)
#define BITS_NUM_TAGGED_PROFILES          (32)
#define TAG_BIOP                          (0x49534f06UL)    /* profile tag for BIOP msg */
#define BITS_PROFILE_DATA_BYTE_ORDER      (8)
#define BITS_PROFILE_ID_TAG               (32)
#define BITS_NUM_TAGGED_COMPONENTS        (8)
#define TAG_OBJECTLOCATION                (0x49534f50UL) /* component tag for ObjectLocation */
#define BITS_CAROUSEL_ID                  (32)
#define BITS_VERSION_MAJOR                (8)
#define BITS_VERSION_MINOR                (8)
#define BITS_PROFILE_DATA_LENGTH          (32)
#define BITS_SELECTOR_LENGTH              (8)
#define BITS_OBJ_INFO_LENGTH              (16)
#define TAG_CONNBINDER                    (0x49534f40UL)    /* component tag for ConnBinder */
#define BITS_TAP_ID                       (16)
#define MESSAGE                           (0x0001)      /* selector type */

/* DII definitions */
#define BITS_DOWNLOAD_ID                  (32)
#define BITS_BLOCK_SIZE                   (16)
#define BITS_WINDOW_SIZE                  (8)
#define BITS_ACK_PERIOD                   (8)
#define BITS_CODE_DOWNLOAD_WINDOW         (32)
#define BITS_CODE_DOWNLOAD_SCENARIO       (32)
#define BITS_COMPAT_DESCRIPTOR_LENGTH     (16)
#define BITS_MODULE_SIZE                  (32)
#define BITS_MODULE_VERSION               (8)
#define BITS_MODULE_TIMEOUT               (32)
#define BITS_BLOCK_TIMEOUT                (32)
#define BITS_MIN_BLOCK_TIMEOUT            (32)
#define BITS_TAP_COUNT                    (8)
#define BITS_ASSOCIATION_TAG              (16)

/* DDB definitions */
#define BITS_MODULE_ID                    (16)
#define BITS_MODULE_VERSION               (8)
#define BITS_BLOCK_NUM                    (16)
#define BITS_MSG_LENGTH                   (16)      

#define BITS_NAME_COMPONENT_COUNT         (8)
#define BITS_BINDING_TYPE                 (8)
#define BITS_OBJ_INFO_LENGTH              (16)
#define BITS_SERVICE_CONTEXT_LENGTH       (16)
#define BITS_MESG_BODY_LENGTH             (32)
#define BITS_TYPE_DESCRIPTOR_TAG          (8)
#define BITS_BINDING_COUNT_LENGTH         (8)


/*Info_T offset values in Stream event object  */
#define BITS_DURATION_ASECONDS            (32)
#define BITS_DURATION_AMICROSECONDS       (16)
#define BITS_AUDIO                        (8)
#define BITS_VIDEO                        (8)
#define BITS_DATA                         (8)
   
/* NPTEndpointDescriptor offset values */
#define BITS_NPT_DESCRIPTOR_TAG           (8)
#define BITS_NPT_DESCRIPTOR_LENGTH        (8)
#define BITS_NPT_RESERVED_1               (16)
#define BITS_NPT_RESERVED_2               (32)

/* ContentDescriptor offset values */
#define BITS_CONT_DESCRIPTOR_TAG          (8)
#define BITS_CONT_DESCRIPTOR_LENGTH       (8)
#define BITS_CONT_USER_NIBBLE             (4)
 
/* ConnBinder - Tap_use values */
#define BIOP_DEL_PARA_USE                 (0x16)
#define BIOP_OBJECT_USE                   (0x17)


/* Internal status definition */
#define BIOP_MSG_INCOMPLETE               (0x0010)
#define OBJ_NOT_MATCHED                   (0x0011)
#define DATA_INCOMPLETE                   (0x0012)
#define DATA_CORRUPTED                    (0x0013)
#define FORCED_TO_END_PROCESSING          (0x0014)
#define NEW_SECTION_REQUIRED              (0x0015)
                    
/* Section definitions */
#define MAX_BUFFERED_SECTIONS             (2)
#define MAX_SECTION_LENGTH                (4066) 
#define MAX_BLOCK_SIZE                    (4*1024) 


/******* Data structure definitions *********/

/* this structure is for holding necessary info related to a biop message that 
   split between two sections */
typedef struct xsect_info 
{
    UBYTE buff[MAX_SECTION_LENGTH*MAX_BUFFERED_SECTIONS]; /* buffer for holding the split biop message */
    USHORT bytes_of_biop_in_first_sec;                    /* bytes of split BIOP copied from first section */
    USHORT bytes_to_biop_cntd_in_second_sec;              /* byte position of where split BIOP is continued in second section */
    USHORT occupied_buffsize;                             /* number of bytes occupied in the buffer */

}XSECT_INFO;

/* dsmcc section header structure definition */
typedef struct dsmcc_sec_hdr
{
    USHORT section_end;         /* end of section in bits */
    UBYTE section_num;          /* section number */
    UBYTE last_section_num;     /* last section number */
    UBYTE version;              /* version of this section*/

}DSMCC_SEC_HDR;

/* dsmcc section header structure definition */
typedef struct dsm_parse_module_info
{
    ULONG bits_processed;
    USHORT block_number;    /* block no of the currently parsing module */
}DSM_PARSE_MOD_INFO;


/******** Function Protoypes ************/

extern STATUS SIENQGetSrgAcqParamsFromDsi(USHORT es_pid, 
                                          USHORT table_id_ext, 
                                          IOP_IOR *p_srg_ior, 
                                          USHORT nq_timeout);

extern STATUS SIENQGetStartupParamsFromPmt( USHORT service_id, 
                                            USHORT p_es_pid, 
                                            ULONG *p_trans_id, 
                                            ULONG *p_timeout);

extern STATUS SIENQGetObjCarouselDetails(SERVICE_REF *p_serv_ref,
                                         ULONG *p_dsi_trans_id,
                                         UBYTE *obj_name,
                                         UBYTE *p_obj_name_len,
                                         UBYTE max_name_len);

extern STATUS SIENQGetPidFromPmt( USHORT service_id,
                                  USHORT assoc_tag,
                                  USHORT *p_pid);

extern STATUS SIENQGetModuleAcqParamsFromDii( USHORT es_pid,
                                              USHORT dii_tid_ext,
                                              USHORT target_mod,
                                              USHORT *p_assoc_tag,
                                              USHORT *p_block_size,
                                              ULONG *p_timeout,
                                              ULONG *p_size,
                                              UBYTE *p_version,
                                              USHORT nq_timeout);

extern STATUS SIENQSkipObjContents(DSMCC_OBJECT_REF *p_target_obj_ref,
                                   DSM_PARSE_MOD_INFO *p_dsm_parse_mod_info,
                                   USHORT nq_timeout);

extern STATUS SIENQGetModuleVersionNoFromDii( USHORT es_pid,
                                              USHORT dii_tid_ext, 
                                              USHORT target_mod,
                                              UBYTE *p_version,
                                              USHORT nq_timeout);

extern STATUS SIENQGetModuleVersionNoFromModule(  USHORT es_pid,
                                                  USHORT mod_id,
                                                  UBYTE *p_version,
                                                  USHORT nq_timeout);

extern STATUS SIENQGetNamedObjsIorFromSrg(UBYTE *p_data, 
                                          UBYTE *object_name, 
                                          UBYTE object_name_len, 
                                          IOP_IOR *p_obj_ior);

extern STATUS SIENQGetObjInfoFromMod(DSMCC_OBJECT_REF *p_target_obj_ref,
                                     USHORT nq_timeout);

#ifndef CORE_DSMCC_OPEN_FILTER
extern STATUS SIENQReadObjContents(DSMCC_OBJECT_REF *p_target_obj_ref,
                                   UBYTE *buffer,
                                   ULONG buffer_size,
                                   USHORT nq_timeout);
#endif /* !CORE_DSMCC_OPEN_FILTER */

extern STATUS SIENQGetAtvefTriggerTableDetails(USHORT trg_pid,
                                               USHORT table_id_ext,
                                               ULONG *p_trigger_loop_version,
                                               ULONG *p_highest_trigger_id,
                                               USHORT *p_number_of_triggers,
                                               USHORT nq_timeout);

extern STATUS SIENQGetAtvefTriggersFromTriggerTable(USHORT trg_pid,
                                                    USHORT table_id_ext,
                                                    ATVEF_TRIGGER_DATA *p_trigger_data,
                                                    USHORT *p_num_of_triggers_to_get,
                                                    ULONG first_id_to_get,
                                                    USHORT nq_timeout);

extern STATUS SIENQGetAtvefTriggerPayload(USHORT trg_pid, 
                                          USHORT table_id_ext,
                                          ULONG trigger_id, 
                                          UBYTE *ptr,
                                          UBYTE ptr_len,
                                          USHORT nq_timeout);

extern STATUS SIENQGetNamedObjsFromSrg(UBYTE *p_data,
                                       UBYTE *carousel_id_tag,
                                       USHORT *no_of_objects,
                                       OBJECT_REQUEST *object_request,
                                       BOOLEAN count_only_flag,
                                       OBJ_NAME_LIST *obj_name_list,
                                       UBYTE file_list_from_srg);

extern void SIENQGetModBlockNumFromSection(UBYTE *p_section, USHORT *p_mod_block_num);

extern STATUS SIENQGetNextObjInfoFromMod(DSMCC_OBJECT_REF *p_target_obj_ref,
                                         DSM_PARSE_MOD_INFO *p_dsm_parse_mod_info,
                                         USHORT nq_timeout);

extern USHORT ULRetrieveShortFromSection(UBYTE *inbytes, ULONG *bits_processed);

STATUS SIENQGetDiiSection(USHORT es_pid,
                          USHORT dii_tid_ext,
                          UBYTE **section,
                          USHORT nq_timeout);

STATUS SIENQFindModuleFromDii(UBYTE *section,
                              USHORT module_count,
                              USHORT target_mod,
                              ULONG *p_bits_processed,
                              USHORT *p_assoc_tag,
                              ULONG *p_timeout,
                              ULONG *p_size,
                              UBYTE *p_version);

extern void SkipDsmccMsgHeader(UBYTE *p_data,
                               ULONG *p_bits_processed);

extern void ProcessSectionHeader(UBYTE *p_data, 
                                 ULONG *p_bits_processed,
                                 DSMCC_SEC_HDR *p_dsm_sec_hdr);


extern UBYTE  ULRetrieveByteFromSection(UBYTE *inbytes, ULONG *bits_processed);

extern USHORT ULRetrieveShortFromSection(UBYTE *inbytes, ULONG *bits_processed);

extern ULONG  ULRetrieveLongFromSection(UBYTE *inbytes, ULONG *bits_processed);

extern USHORT ULRetrieveShortBitsFromSection(UBYTE *inbytes, ULONG *bits_processed, UBYTE bits_wanted);

#ifdef CORE_DSMCC_OPEN_FILTER
extern STATUS SIENQReadObjContents(DSMCC_OBJECT_REF *p_target_obj_ref,
                                   UBYTE *buffer,
                                   ULONG buffer_size,
                                   DSM_PARSE_MOD_INFO *p_dsm_parse_mod_info,
                                   USHORT nq_timeout);
#endif /* CORE_DSMCC_OPEN_FILTER */

#endif /*DSM_NQ_INCLUDED*/

