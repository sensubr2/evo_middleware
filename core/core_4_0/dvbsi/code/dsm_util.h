/*****************************************************************************
*  Copyright (c) 2001       : NDS
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :    XTV Core
*  Task/Module Name    :    DVBSI: DSMCC
*  File Name           :    dsm_util.h
*  Author              :    N.Howroyd
*  Originated          :
*
*  Description         :	This file contains SI enquiry utility function prototypes
*                         used by DSMCC to process objects held in section memory.
*
******************************************************************************
*
*  Modification History
*  --------------------
*  $Revision:   1.4  $$Author:   CERQUEIA  $$Date:   Feb 14 2002 11:17:26  $
*
******************************************************************************/

#ifndef DSM_UTIL_INCLUDED
#define DSM_UTIL_INCLUDED

/**************Function protoypes***********/


extern STATUS InitDsmccAccess( DB_ACCESS_CONTROL *access, 
                               UBYTE **section,
                               USHORT es_pid, 
                               UBYTE dsmcc_msg_type, 
                               USHORT identity, 
                               USHORT timeout);

extern void ProcessSectionHeader( UBYTE *p_data, 
                                  ULONG *p_bits_processed,
                                  DSMCC_SEC_HDR *p_dsm_sec_hdr);

extern STATUS ExtractIopIor( UBYTE *p_data,
                             ULONG *p_bits_processed,
                             IOP_IOR *p_obj_ior,
                             UBYTE *p_target_obj_kind);

extern void SkipDsmccMsgHeader ( UBYTE *p_data,
                                 ULONG *p_bits_processed);

extern void SkipDsmccDldDataHeader (UBYTE *p_data,
                                    ULONG *p_bits_processed);

extern void SkipToBlockDataByte( UBYTE *section,
                                 ULONG *p_bits_processed,
                                 DSMCC_SEC_HDR *p_dsm_sec_hdr);

extern void SkipIopIor( UBYTE *p_data,
                        ULONG *p_bits_processed);

extern STATUS ExtractDbdDescriptor(UBYTE *section, 
                                   ULONG *bits_processed, 
                                   UBYTE *obj_name,
                                   UBYTE *p_obj_name_len,
                                   ULONG *p_dsi_trans_id,
                                   UBYTE max_name_len);                        

extern UBYTE  ULRetrieveByteFromSection(UBYTE *inbytes, ULONG *bits_processed);

extern USHORT ULRetrieveShortFromSection(UBYTE *inbytes, ULONG *bits_processed);

extern ULONG  ULRetrieveLongFromSection(UBYTE *inbytes, ULONG *bits_processed);

extern USHORT ULRetrieveShortBitsFromSection(UBYTE *inbytes, ULONG *bits_processed, UBYTE bits_wanted);



#endif /*ifndef DSM_UTIL_INCLUDED*/
