/*****************************************************************************
*  Copyright (c) 2001  : NDS
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :    Core 2.5
*  Task/Module Name    :    DSMCC
*  File Name           :    dsm_biop.h
*  Author              :    N.Howroyd
*  Originated          :
*
*  Description         :    This file contains SI enquiry utility function prototypes
*                         used by DSMCC to process objects held in section memory.
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  --------------------
*  $Revision:   1.3  $$Author:   CERQUEIA  $$Date:   Feb 14 2002 11:17:24  $
*
******************************************************************************/

#ifndef DSM_BIOP_INCLUDED
#define DSM_BIOP_INCLUDED

/*********Function protoypes************/


extern STATUS ProcessBiopMsgHeader(UBYTE *p_data, 
                                   ULONG *p_bits_processed,
                                   ULONG *p_biop_msg_length);

extern STATUS ExtractBiopInfo(UBYTE *p_data,
                              ULONG *p_bits_processed,
                              DSMCC_OBJECT_REF *p_target_obj_ref);

extern STATUS ProcessMatchedIorInDir(UBYTE *p_data,
                                     ULONG *p_bits_processed,
                                     UBYTE *p_target_obj_name,
                                     UBYTE  target_name_length,
                                     IOP_IOR *p_obj_ior);

extern STATUS ExtractRemainingBiopMsg(DB_ACCESS_CONTROL *access,
                                      UBYTE **p_section,
                                      DSMCC_SEC_HDR *p_dsm_sec_hdr,
                                      XSECT_INFO *p_xsinfo);

extern STATUS SkipToNextBiopMsg(DB_ACCESS_CONTROL *access,
                                UBYTE **p_section,
                                ULONG *p_bits_processed,
                                DSMCC_SEC_HDR *p_dsm_sec_hdr,
                                ULONG rem_msg_data_length,
                                ULONG bits_biop_msg_start,
                                USHORT *p_block_number);

extern STATUS ProcessBiopMsgSubHeader(UBYTE *p_data,
                                      ULONG *p_bits_processed,
                                      USHORT current_block_num,
                                      DSMCC_OBJECT_REF *p_target_obj_ref);

extern STATUS LocateObjectInModule(DB_ACCESS_CONTROL *access,
                                   UBYTE **p_section,
                                   ULONG *p_bits_processed,
                                   DSMCC_SEC_HDR *p_dsm_sec_hdr,
                                   DSMCC_OBJECT_REF *p_target_obj_ref);

#ifndef CORE_DSMCC_OPEN_FILTER
extern STATUS ExtractFirstObjData(UBYTE *p_data,
                                  DSMCC_OBJECT_REF *p_target,
                                  ULONG *p_required_data_length,
                                  UBYTE *data_buffer,
                                  DSMCC_SEC_HDR *p_dsm_sec_hdr);

extern STATUS ReadSectionData(DB_ACCESS_CONTROL *p_access,
                              UBYTE **p_section,
                              DSMCC_OBJECT_REF *p_target_obj_ref,
                              UBYTE *buffer,
                              ULONG buffer_size);

extern STATUS ExtractRemainingObjData(UBYTE *p_data,
                                      ULONG *p_bytes_read, 
                                      UBYTE *data_buffer,
                                      ULONG object_size,
                                      DSMCC_SEC_HDR *p_dsm_sec_hdr);
#endif /* !CORE_DSMCC_OPEN_FILTER */

extern STATUS CopyTwoSplitBiopSecsToBuffer(DB_ACCESS_CONTROL *access,
                                           UBYTE **p_section,
                                           DSMCC_SEC_HDR *p_dsm_sec_hdr,
                                           ULONG bits_to_biop_msg_start,
                                           USHORT block_number,
                                           XSECT_INFO *p_xsinfo);

extern STATUS ProcessIncompleteBiopHeader(DB_ACCESS_CONTROL *access,
                                          UBYTE **p_section,
                                          DSMCC_SEC_HDR *p_dsm_sec_hdr,
                                          DSMCC_OBJECT_REF *p_target_obj_ref,
                                          ULONG bits_to_section_end,
                                          ULONG bits_biop_msg_start,
                                          USHORT *p_block_number,
                                          ULONG *p_biop_msg_length,
                                          XSECT_INFO *p_xsinfo);

extern STATUS ProcessCompleteBiopHeader(DB_ACCESS_CONTROL *access,
                                        UBYTE **p_section,
                                        DSMCC_SEC_HDR *p_dsm_sec_hdr,
                                        DSMCC_OBJECT_REF *p_target_obj_ref,
                                        ULONG *p_bits_processed,
                                        ULONG bits_to_section_end,
                                        ULONG bits_biop_msg_start,
                                        USHORT *p_block_number,
                                        ULONG *p_biop_msg_length,
                                        XSECT_INFO *p_xsinfo);


extern void AdjustObjDataLocationForSplitBiop(DSMCC_OBJECT_REF *p_target_obj_ref, 
                                              XSECT_INFO *p_x_section_info,
                                              ULONG bits_biop_msg_start,
                                              ULONG bits_to_section_end);

extern STATUS GetObjectNameAndKindList(UBYTE *p_data,
                                       ULONG *p_bits_processed,
                                       USHORT *no_of_objects,
                                       OBJECT_REQUEST *object_request,                           
                                       UBYTE *current_index,
                                       USHORT max_no_of_objects,
                                       UBYTE *p_obj_name,
                                       UBYTE *p_obj_kind,
                                       UBYTE file_list_from_srg);

extern STATUS GetNoOfNamedObjects(UBYTE *p_data,
                                  ULONG *p_bits_processed,
                                  USHORT *no_of_objects,
                                  OBJECT_REQUEST *object_request,
                                  UBYTE file_list_from_srg);

#ifdef CORE_DSMCC_OPEN_FILTER
extern STATUS SkipSectionData(DB_ACCESS_CONTROL *p_access,
                              UBYTE **p_section,
                              DSMCC_OBJECT_REF *p_target_obj_ref,
                              DSM_PARSE_MOD_INFO *p_dsm_parse_mod_info);

extern STATUS ReadSectionData(DB_ACCESS_CONTROL *p_access,
                              UBYTE **p_section,
                              DSMCC_OBJECT_REF *p_target_obj_ref,
                              DSM_PARSE_MOD_INFO *p_dsm_parse_mod_info,
                              UBYTE *buffer,
                              ULONG buffer_size);

extern STATUS ExtractFirstObjData(UBYTE *p_data,
                                  DSMCC_OBJECT_REF *p_target,
                                  ULONG *p_bytes_read,
                                  UBYTE *data_buffer,
                                  DSMCC_SEC_HDR *p_dsm_sec_hdr,
                                  DSM_PARSE_MOD_INFO *p_dsm_parse_mod_info);

extern STATUS ExtractRemainingObjData(UBYTE *p_data,
                                      ULONG *p_bytes_read,
                                      UBYTE *data_buffer,
                                      ULONG object_size,
                                      DSMCC_SEC_HDR *p_dsm_sec_hdr,
                                      DSM_PARSE_MOD_INFO *p_dsm_parse_mod_info);

extern STATUS SkipFirstObjData(UBYTE *p_data,
                               DSMCC_OBJECT_REF *p_target,
                               ULONG *p_bytes_skip,
                               DSMCC_SEC_HDR *p_dsm_sec_hdr,
                               DSM_PARSE_MOD_INFO *p_dsm_parse_mod_info);
                                
extern STATUS SkipRemainingObjData(UBYTE *p_data,
                                   ULONG *p_bytes_skipped,
                                   ULONG object_size,
                                   DSMCC_SEC_HDR *p_dsm_sec_hdr,
                                   DSM_PARSE_MOD_INFO *p_dsm_parse_mod_info);

extern STATUS ProcessIorInDir(UBYTE *p_data,
                             ULONG *p_bits_processed,
                             IOP_IOR *p_obj_ior);

#endif /* CORE_DSMCC_OPEN_FILTER */
#endif /*#ifndef DSM_BIOP_INCLUDED*/

