/*****************************************************************************
*  Copyright (c) 1996  : DMV - DigiMedia Vision
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in DigiMedia Vision Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :
*  Task/Module Name    : Download
*  File Name           : dldmpeg.c
*  Author              : David Cox
*  Originated          :
*
*  Description         :
*                      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.3  $$Author:   COXD  $$Date:   Jul 31 1997 11:55:38  $
*
******************************************************************************/

#include "type.h"

#include "dldmpeg.h"
#include "dldendn.h"

/***************************************************************************
 Function Name	: GetPmtHeader
 Description	: Extract a PMT header from a block of data
 Pre         	: pmt_ptr is non-NULL and is positioned at the first byte of 
                  the PMT header
 Post           : pmt_hdr contains the PMT header
                  bytes_used is the number of bytes used from the block of data
                  to form the PMT header
 Parameters:    : pmt_ptr points at a block of data, the first byte of which
                  is the begining of the PMT header
                  pmt_hdr contains the extracted PMT header
                  bytes_used is the number of bytes used from the block of data
                  to form the PMT header
 Global Effects : None
 Returns:       : None
 ***************************************************************************/

/*
pmt header (MPEG)
{
        UBYTE   table_id                   : 8;
        USHORT  section_syntax_indicator   : 1;
        USHORT  ISO_reserved_1             : 3;
        USHORT  section_length             : 12;
        USHORT  program_number             : 16;
        UBYTE   ISO_reserved_2             : 2;
        UBYTE   version_number             : 5;
        UBYTE   current_next_indicator     : 1;
        UBYTE   section_number             : 8;
        UBYTE   last_section_number        : 8;
        USHORT  ISO_reserved_3             : 3;
        USHORT  PCR_PID                    : 13;
        USHORT  ISO_reserved_4             : 4;
        USHORT  program_info_length        : 12;
}
*/

void GetPmtHeader(UBYTE *pmt_ptr, PMT_HEADER *pmt_hdr, USHORT *bytes_used)
{
  UBYTE bits_processed = 0;
  UBYTE first_byte;
  USHORT bytes = 0;

  pmt_hdr->table_id = pmt_ptr[bytes++];
  pmt_hdr->section_syntax_indicator = GetValFromByteBits(pmt_ptr[bytes], 
                                                         &bits_processed, 1);

  pmt_hdr->ISO_reserved_1 = GetValFromByteBits(pmt_ptr[bytes], 
                                               &bits_processed, 3);

  first_byte = GetValFromByteBits(pmt_ptr[bytes++], &bits_processed, 4);
  GetUshortFromTwoUbytes(first_byte, 
                         pmt_ptr[bytes++], &pmt_hdr->section_length);
  GetUshortFromTwoUbytes(pmt_ptr[bytes], pmt_ptr[bytes+1], 
                         &pmt_hdr->program_number);
  bytes += 2;

  pmt_hdr->ISO_reserved_2 = GetValFromByteBits(pmt_ptr[bytes], 
                                               &bits_processed, 2);

  pmt_hdr->version_number = GetValFromByteBits(pmt_ptr[bytes], 
                                               &bits_processed, 5);
  pmt_hdr->current_next_indicator = GetValFromByteBits(pmt_ptr[bytes++], 
                                                       &bits_processed, 1);
  pmt_hdr->section_number = pmt_ptr[bytes++];
  pmt_hdr->last_section_number = pmt_ptr[bytes++];

  pmt_hdr->ISO_reserved_3 = GetValFromByteBits(pmt_ptr[bytes], 
                                               &bits_processed, 3);

  first_byte = GetValFromByteBits(pmt_ptr[bytes++], &bits_processed, 5);
  GetUshortFromTwoUbytes(first_byte, pmt_ptr[bytes++], &pmt_hdr->PCR_PID);

  pmt_hdr->ISO_reserved_4 = GetValFromByteBits(pmt_ptr[bytes], 
                                               &bits_processed, 4);

  first_byte = GetValFromByteBits(pmt_ptr[bytes++], &bits_processed, 4);
  GetUshortFromTwoUbytes(first_byte, pmt_ptr[bytes++], 
                         &pmt_hdr->program_info_length);

  *bytes_used = bytes;
}

/***************************************************************************
 Function Name	: GetPmtTemplate
 Description	: Extract a section of the PMT which contains the stream_type, 
                  elementary_PID, ES_info_length etc from a block of data
 Pre         	: pmt_ptr is non-NULL and is positioned at the first byte of the 
                  PMT section to be extracted.
 Post           : pmt_temp_1 contains the PMT section extracted
                  bytes_used is the number of bytes used from the block of data
                  to form the PMT section
 Parameters:    : pmt_ptr points at a block of data, the first byte of which
                  is the begining of the PMT section to be extracted
                  pmt_temp_1 contains the extracted section
                  bytes_used is the number of bytes used from the block of data
                  to form the PMT section                  
 Global Effects : None
 Returns:       : None
 ***************************************************************************/

/*
pmt template 1 (MPEG)
{
        UBYTE  stream_type                 : 8;
        USHORT reserved_1                  : 3;
        USHORT elementary_PID              : 13;
        USHORT reserved_2                  : 4;
        USHORT ES_info_length              : 12;
}
*/

void GetPmtTemplate1(UBYTE *pmt_ptr, PMT_TEMPLATE_1 *pmt_temp_1, 
                     USHORT *bytes_used)
{
  UBYTE bits_processed = 0;
  UBYTE first_byte;
  USHORT bytes = 0;

  pmt_temp_1->stream_type = pmt_ptr[bytes++];

  pmt_temp_1->reserved_1 = GetValFromByteBits(pmt_ptr[bytes], 
                                              &bits_processed, 3);

  first_byte = GetValFromByteBits(pmt_ptr[bytes++], &bits_processed, 5);
  GetUshortFromTwoUbytes(first_byte, pmt_ptr[bytes++], 
                         &pmt_temp_1->elementary_PID);

  pmt_temp_1->reserved_2 = GetValFromByteBits(pmt_ptr[bytes], 
                                              &bits_processed, 4);

  first_byte = GetValFromByteBits(pmt_ptr[bytes++], &bits_processed, 4);
  GetUshortFromTwoUbytes(first_byte, pmt_ptr[bytes++], 
                         &pmt_temp_1->ES_info_length);

  *bytes_used = bytes;
}

/***************************************************************************
 Function Name	: GetCodeDescriptor
 Description	: Extract a PMT code descriptor from a block of data
 Pre         	: ptr_descr is non-NULL and is positioned at the first byte of 
                  the code descriptor
 Post           : desc_code contains the code descriptor extracted
                  bytes_used is the number of bytes used from the block of data
                  to form the code descriptor
 Parameters:    : ptr_descr points at a block of data, the first byte of which
                  is the begining of the code descriptor to be extracted
                  desc_code contains the extracted code descriptor
                  bytes_used is the number of bytes used from the block of data
                  to form the code descriptor                  
 Global Effects : None
 Returns:       : None
 ***************************************************************************/

/*
code descriptor (MPEG)
{
        UBYTE  descriptor_tag              : 8;
        UBYTE  descriptor_length           : 8;
        UBYTE  manufacturer_id             : 8;
}
*/

void GetCodeDescriptor(UBYTE *ptr_descr, CODE_DESCRIPTOR *desc_code, 
                       USHORT *bytes_used)
{
  USHORT bytes = 0;

  desc_code->descriptor_tag = ptr_descr[bytes++];
  desc_code->descriptor_length = ptr_descr[bytes++];
  desc_code->manufacturer_id = ptr_descr[bytes++];

  *bytes_used = bytes;
}

/***************************************************************************
 Function Name	: GetSubCodeDescriptor
 Description	: Extract a PMT sub code descriptor from a block of data
 Pre         	: ptr_descr is non-NULL and is positioned at the first byte of 
                  the sub-code descriptor
 Post           : desc_sub_code contains the sub-code descriptor extracted
                  bytes_used is the number of bytes used from the block of data
                  to form the sub-code descriptor
 Parameters:    : ptr_descr points at a block of data, the first byte of which
                  is the begining of the sub-code descriptor to be extracted
                  desc_sub_code contains the extracted sub-code descriptor
                  bytes_used is the number of bytes used from the block of data
                  to form the sub-code descriptor                  
 Global Effects : None
 Returns:       : None
 ***************************************************************************/

/*
sub code descriptor (MPEG)
{
        UBYTE  model_id                    : 8;
        UBYTE  hardware_id                 : 8;
        USHORT extended_code_id            : 12;
        USHORT last_cdt_subtable_id        : 4;
        USHORT cds_timeout                 : 6;
        USHORT download_timeout            : 6;
        USHORT reserved                    : 4;
}
*/

void GetSubCodeDescriptor(UBYTE *ptr_descr, SUB_CODE_DESCRIPTOR *desc_sub_code,
                          USHORT *bytes_used)
{
  UBYTE bits_processed = 0;
  UBYTE first_byte;
  UBYTE second_byte;
  USHORT bytes = 0;

  desc_sub_code->model_id = ptr_descr[bytes++];
  desc_sub_code->hardware_id = ptr_descr[bytes++];

  first_byte = ptr_descr[bytes++];
  second_byte = GetValFromByteBits(ptr_descr[bytes], &bits_processed, 4);
  desc_sub_code->extended_code_id = (((USHORT)first_byte << 4) | 
                                     (USHORT)second_byte);
  desc_sub_code->last_cdt_subtable_id = 
    GetValFromByteBits(ptr_descr[bytes++], &bits_processed, 4);

  desc_sub_code->cds_timeout = 
    GetValFromByteBits(ptr_descr[bytes], &bits_processed, 6);

  first_byte = GetValFromByteBits(ptr_descr[bytes++], &bits_processed, 2);
  second_byte = GetValFromByteBits(ptr_descr[bytes], &bits_processed, 4);
  desc_sub_code->download_timeout = (UBYTE)(first_byte << 4 | second_byte);

  desc_sub_code->reserved = 
    GetValFromByteBits(ptr_descr[bytes++], &bits_processed, 4);

  *bytes_used = bytes;
}

/***************************************************************************
 Function Name	: GetCdsHeader
 Description	: Extract a CDS header from a block of data 
 Pre         	: cds_ptr is non-NULL and is positioned at the first byte of the 
                  CDS header to be extracted.
 Post           : cds_hdr contains the CDS header extracted
                  bytes_used is the number of bytes used from the block of data
                  to form the CDS header
 Parameters:    : cds_ptr points at a block of data, the first byte of which
                  is the begining of the CDS header to be extracted
                  cds_hdr contains the extracted CDS header
                  bytes_used is the number of bytes used from the block of data
                  to form the CDS header                  
 Global Effects : None
 Returns:       : None
 ***************************************************************************/

/*
CDS Header (MPEG, NDS private data)
{
        UBYTE   table_id                        : 8;
        USHORT  section_syntax_indicator        : 1;
        USHORT  reserved_1                      : 3;
        USHORT  section_length                  : 12;
        USHORT  extended_code_id                : 12;
        USHORT  cdt_subtable_id                 : 4;
        UBYTE   reserved_2                      : 2;
        UBYTE   download_version_number         : 5;
        UBYTE   current_next_indicator          : 1;
        UBYTE   section_number                  : 8;
        UBYTE   last_section_number             : 8;
        USHORT  reserved_3                      : 4;
        USHORT  descriptor_loop_length          : 12;
}
*/

void GetCdsHeader(UBYTE *cds_ptr, CDS_HEADER *cds_hdr, USHORT *bytes_used)
{
  UBYTE bits_processed = 0;
  UBYTE first_byte;
  UBYTE second_byte;
  USHORT bytes = 0;

  cds_hdr->table_id = cds_ptr[bytes++];
  cds_hdr->section_syntax_indicator = GetValFromByteBits(cds_ptr[bytes], 
                                                         &bits_processed, 1);

  cds_hdr->reserved_1 = GetValFromByteBits(cds_ptr[bytes], &bits_processed, 3);

  first_byte = GetValFromByteBits(cds_ptr[bytes++], &bits_processed, 4);
  GetUshortFromTwoUbytes(first_byte, cds_ptr[bytes++], 
                         &cds_hdr->section_length);

  first_byte = cds_ptr[bytes++];
  second_byte = GetValFromByteBits(cds_ptr[bytes], &bits_processed, 4);
  cds_hdr->extended_code_id = (((USHORT)first_byte << 4) | (USHORT)second_byte);

  cds_hdr->cdt_subtable_id = 
    GetValFromByteBits(cds_ptr[bytes++], &bits_processed, 4);

  cds_hdr->reserved_2 = GetValFromByteBits(cds_ptr[bytes], &bits_processed, 2);

  cds_hdr->download_version_number = GetValFromByteBits(cds_ptr[bytes], 
                                                        &bits_processed, 5);
  cds_hdr->current_next_indicator = GetValFromByteBits(cds_ptr[bytes++], 
                                                       &bits_processed, 1);
  cds_hdr->section_number = cds_ptr[bytes++];
  cds_hdr->last_section_number = cds_ptr[bytes++];

  cds_hdr->reserved_3 = GetValFromByteBits(cds_ptr[bytes], &bits_processed, 4);

  first_byte = GetValFromByteBits(cds_ptr[bytes++], &bits_processed, 4);
  GetUshortFromTwoUbytes(first_byte, cds_ptr[bytes++], 
                         &cds_hdr->descriptor_loop_length);

  *bytes_used = bytes;
}

/***************************************************************************
 Function Name	: GetDescHeader
 Description	: Extract a descriptor header
 Pre         	: ptr_descr is non-NULL and is positioned at the first byte of 
                  the descriptor header
 Post           : desc_hdr contains the descriptor header extracted
                  bytes_used is the number of bytes used from the block of data
                  to form the descriptor header
 Parameters:    : ptr_descr points at a block of data, the first byte of which
                  is the begining of the descriptor header to be extracted
                  desc_hdr contains the extracted descriptor header
                  bytes_used is the number of bytes used from the block of data
                  to form the descriptor header                  
 Global Effects : None
 Returns:       : None
 ***************************************************************************/

/*
descriptor header (MPEG)
{
        UBYTE   descriptor_tag;
        UBYTE   descriptor_length;
}
*/

void GetDescHeader(UBYTE *ptr_descr, DESC_HEADER *desc_hdr, USHORT *bytes_used)
{
  USHORT bytes = 0;

  desc_hdr->descriptor_tag = ptr_descr[bytes++];
  desc_hdr->descriptor_length = ptr_descr[bytes++];

  *bytes_used = bytes;
}

/***************************************************************************
 Function Name	: GetSwDescriptor
 Description	: Extract a CDS software descriptor
 Pre         	: ptr_descr is non-NULL and is positioned at the first byte of 
                  the software descriptor after the descriptor header
 Post           : sw_desc contains the software descriptor extracted
                  bytes_used is the number of bytes used from the block of data
                  to form the software descriptor
 Parameters:    : ptr_descr points at a block of data, the first byte of which
                  is the begining of the software descriptor to be extracted
                  desc_code contains the extracted software descriptor
                  bytes_used is the number of bytes used from the block of data
                  to form the software descriptor                  
 Global Effects : None
 Returns:       : None
 ***************************************************************************/

/* 
Software Descriptor for CDS (MPEG, NDS private data)
{
        USHORT  software_version_id;
        ULONG   software_size;
        ULONG   software_checksum;
}
*/

void GetSwDescriptor(UBYTE *ptr_descr, DESC_SOFTWARE *sw_desc, 
                     USHORT *bytes_used)
{
  USHORT bytes = 0;

  GetUshortFromTwoUbytes(ptr_descr[bytes], ptr_descr[bytes+1], 
                         &sw_desc->software_version_id);
  bytes += 2;

  GetUlongFromFourUbytes(ptr_descr[bytes], ptr_descr[bytes+1], 
                       ptr_descr[bytes+2], ptr_descr[bytes+3], 
                       &sw_desc->software_size);
  bytes += 4;

  GetUlongFromFourUbytes(ptr_descr[bytes], ptr_descr[bytes+1], 
                       ptr_descr[bytes+2], ptr_descr[bytes+3], 
                       &sw_desc->software_checksum);
  bytes += 4;

  *bytes_used = bytes;
}
