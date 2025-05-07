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
*  File Name           : proccds.c
*  Author              : David Cox
*  Originated          :
*
*  Description         : process CDS
*                      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.6  $$Author:   COXD  $$Date:   Sep 30 1997 14:01:42  $
*
******************************************************************************/

#include "type.h"

#include "hditype.h"

#include "apitype.h"

#include "ucos.h"

#include "dldtype.h"
#include "dldstore.h"
#include "dlddca.h"
#include "dlderror.h"
#include "dldflash.h"
#include "dldmpeg.h"

#include "proccds.h"

#undef NDC_FS_OFF

#if !(defined(NDC_FS_OFF)) && !(defined(DLD_MTH))
extern UBYTE CheckSignature(UBYTE *data, UBYTE modulus, USHORT length);
#endif

static ULONG proccds_bytes_programmed = 0;

static BOOLEAN ValidateCdsHeader(CDS_HEADER *ptr_cds_h, CURRENT_SECTION_INFO *current_section_info, SUBTABLE_INFO *subtable_info);
static STATUS ProcessCdsHeader(CDS_HEADER *cds_hdr, CURRENT_SECTION_INFO *current_section_info, SUBTABLE_INFO *subtable_info);
static STATUS ProcessCdsDescriptors(UBYTE *ptr_descrs, USHORT descrs_size, CURRENT_SECTION_INFO *current_section_info);
static STATUS ProcessSoftwareDescriptor(DESC_SOFTWARE *ptr_sw_desc, CURRENT_SECTION_INFO *current_section_info);
static STATUS ProcessCodeDataBytes(UBYTE *code_data_bytes, ULONG length, CURRENT_SECTION_INFO *current_section_info);
static STATUS ProcessFiatShamir(UBYTE *cds_data, UBYTE *fiat_shamir, USHORT length);

/***************************************************************************
 Function Name  : ValidateCdsHeader
 Description    : Check that the CDS header parameters are valid
 Pre            : CDS has been received
 Post           : Return result of validation checks
 Parameters:    : ptr_cds_h contains the CDS header data
                  current_section_info contains current section info
                  subtable_info contains the sub table info
 Global Effects : None
 Returns:       : TRUE if CDS header is valid, FALSE otherwise
 ***************************************************************************/

static BOOLEAN ValidateCdsHeader(CDS_HEADER *ptr_cds_h, 
                                 CURRENT_SECTION_INFO *current_section_info, 
                                 SUBTABLE_INFO *subtable_info)
{
  BOOLEAN cds_header_valid = FALSE;

  if ((ptr_cds_h->table_id == CDS_TABLE_ID) &&
      (ptr_cds_h->section_syntax_indicator == 1) &&
      (ptr_cds_h->section_length <= MAX_CDS_LENGTH-3) &&
      (ptr_cds_h->extended_code_id == subtable_info->extended_code_id) &&
      (ptr_cds_h->cdt_subtable_id == current_section_info->cdt_subtable_id) &&
      (ptr_cds_h->cdt_subtable_id <= subtable_info->last_cdt_subtable_id) &&
      (ptr_cds_h->section_number == current_section_info->section_num) &&
      (ptr_cds_h->section_number <= ptr_cds_h->last_section_number) &&
      ((current_section_info->section_num == 0) ||
       (ptr_cds_h->last_section_number == 
        current_section_info->last_section_number)))
  {
    cds_header_valid = TRUE;
  }

  return (cds_header_valid);
}

/***************************************************************************
 Function Name  : ProcessCdsHeader
 Description    : Process the header of CDS and check that it is valid
 Pre            : CDS has been received
 Post           : CDS header processed and the result returned
 Parameters:    : cds_hdr contains the CDS header data
                  current_section_info contains current section info
                  subtable_info contains the sub table info
 Global Effects : If this download version is consistent with the download 
                    version in start_dld_info store the download_version_id
                    stored in the subtable_info is initialised. 
 Returns:       : CDS_HEADER_VALID if CDS header was processed correctly
                  CDS_HEADER_NOT_VALID if header failed validation checks
                  DLD_NOT_ACQUIRED if the download version is inconsistent
                    with the download version in start_dld_info
 ***************************************************************************/

static STATUS ProcessCdsHeader(CDS_HEADER *cds_hdr, 
                               CURRENT_SECTION_INFO *current_section_info, 
                               SUBTABLE_INFO *subtable_info)
{
  STATUS status = CDS_HEADER_NOT_VALID;
  START_DLD_INFO *start_dld_info;

  start_dld_info = AccessStartDldInfo();

  if (ValidateCdsHeader(cds_hdr, current_section_info, subtable_info) == TRUE)
  {
    status = CDS_HEADER_VALID;

    if (cds_hdr->section_number == 0)
    {
      current_section_info->last_section_number = cds_hdr->last_section_number;
  
      if (cds_hdr->download_version_number == start_dld_info->dld_version_id)
      {
        subtable_info->download_version_id = start_dld_info->dld_version_id;
      }
      else
      {
        DldError(DLD_RECOVERABLE_ERROR, 
                 DLD_CDS_ERROR, 
                 DLD_INCORRECT_DLD_RECEIVED, 
                 "ProcessCdsHeader"); 
        status = DLD_NOT_ACQUIRED; /* dld version differs to start_dld_info */
      }
    }
  }
  else
  {
    DldError(DLD_RECOVERABLE_ERROR, 
             DLD_CDS_ERROR, 
             DLD_INVALID_HEADER, 
             "ProcessCdsHeader");
    status = CDS_HEADER_NOT_VALID;
  }

  return (status);
}

/***************************************************************************
 Function Name  : ProcessCdsDescriptors
 Description    : Examine set of descriptors to locate (if present)
                    a software descriptor
 Pre            : CDS Header processed successfully
                  Set of descriptors to be processed
 Post           : Software descriptor processed
 Parameters:    : ptr_descrs contains set of descriptors
                  descrs_size contains size of descriptor set
                  current_section_info contains current section info
                  subtable_info contains the sub table info
 Global Effects : None
 Returns:       : SW_DESCRIPTOR_VALID s/w descriptor was correctly processed
                  SW_DESCRIPTOR_NOT_VALID s/w descriptor not processed
                  DLD_NOT_ACQUIRED if s/w version different to start_dld_info
 ***************************************************************************/

static STATUS ProcessCdsDescriptors(UBYTE *ptr_descrs, 
                                    USHORT descrs_size, 
                                    CURRENT_SECTION_INFO *current_section_info)
{
  UBYTE desc_length;
  UBYTE desc_tag;
  USHORT byte_count = 0;
  USHORT bytes_used;
  DESC_HEADER desc_hdr;
  DESC_SOFTWARE sw_desc;
  DESC_SOFTWARE *ptr_sw_desc = NULL;
  STATUS status;

  while (byte_count < descrs_size)
  {
    GetDescHeader(ptr_descrs, &desc_hdr, &bytes_used);

    desc_length = desc_hdr.descriptor_length;
    desc_tag = desc_hdr.descriptor_tag;
    ptr_descrs += bytes_used;

    if (desc_tag == EXTENDED_SW_DESCRIPTOR_TAG)
    {
      ptr_sw_desc = &sw_desc;
      GetSwDescriptor(ptr_descrs, &sw_desc, &bytes_used);
    }

    byte_count += (desc_length + bytes_used);
    ptr_descrs += desc_length;
  }

  status = ProcessSoftwareDescriptor(ptr_sw_desc, current_section_info);

  return (status);
}

/***************************************************************************
 Function Name  : ProcessSoftwareDescriptor
 Description    : Process the software descriptor of the CDS
 Pre            : CDS header has been successfully processed
 Post           : Updated or validated software descriptor.
                  Result of processing the software descriptor is returned
 Parameters:    : ptr_desc_sw contains the software descriptor data
                  current_section_info contains current section info
 Global Effects : if current_section_info.section_num == 0 and 
                     current_section_info.cdt_subtable_id == 0 and the software 
                    version is consistent with start_dld_info store the 
                    software_descriptor is stored.
                  if the software descriptor is invalid one of the following
                    errors is reported:
                      DLD_SW_DESC_NOT_FOUND 
                        if CDS(0) and s/w descr was not found
                      DLD_SW_DESC_INCONSISTENT 
                        if CDS(n) s/w descr != CDS(0) s/w descr
                      DLD_SW_DESC_SIZE_INVALID 
                        if size of code to be downloaded exceeds the 
                          capacity of the inactive flash chip or is equal 
                          to zero
 Returns:       : SW_DESCRIPTOR_VALID if s/w descriptor correctly processed
                  SW_DESCRIPTOR_NOT_VALID if s/w descriptor incorrect
                  DLD_NOT_ACQUIRED if s/w version inconsistent with the s/w
                    version stored in start_dld_info
 ***************************************************************************/

static STATUS ProcessSoftwareDescriptor(DESC_SOFTWARE *ptr_sw_desc, 
                                        CURRENT_SECTION_INFO *current_section_info)
{
  STATUS status = SW_DESCRIPTOR_NOT_VALID;
  SOFTWARE_DESCRIPTOR *sw_descriptor;
  START_DLD_INFO *start_dld_info;
  ULONG write_area_size;

  sw_descriptor = AccessSwDesc();
  start_dld_info = AccessStartDldInfo();

  GetFlashWriteAreaSize(&write_area_size);
  if ((current_section_info->section_num == 0) &&
      (current_section_info->cdt_subtable_id == 0))
  {
    if (ptr_sw_desc != NULL)
    {
      if ((ptr_sw_desc->software_size <= 
            (write_area_size - FLASH_HEADER_LENGTH)) &&
          (ptr_sw_desc->software_size != 0))
      {
        if (ptr_sw_desc->software_version_id == start_dld_info->software_version_number)
        {
                                                        /* store s/w descr */
          sw_descriptor->version_id = ptr_sw_desc->software_version_id; 
          sw_descriptor->size = ptr_sw_desc->software_size;
          sw_descriptor->crc = ptr_sw_desc->software_checksum;
          status = SW_DESCRIPTOR_VALID;
        }
        else
        {
          DldError(DLD_RECOVERABLE_ERROR, 
                   DLD_CDS_ERROR, 
                   DLD_INCORRECT_DLD_RECEIVED, 
                   "ProcessSoftwareDescriptor");
          status = DLD_NOT_ACQUIRED; /* sw version differs to start_dld_info */
        }
      }
      else
      {
        DldError(DLD_RECOVERABLE_ERROR, 
                 DLD_CDS_ERROR, 
                 DLD_SOFTWARE_SIZE_INVALID, 
                 "ProcessSoftwareDescriptor");
      }
    }
    else
    {
      DldError(DLD_RECOVERABLE_ERROR, 
               DLD_CDS_ERROR, 
               DLD_DESC_NOT_FOUND, 
               "ProcessSoftwareDescriptor");
    }
  }
  else
  {
    if (ptr_sw_desc != NULL)
    {
      if ((ptr_sw_desc->software_version_id == sw_descriptor->version_id) &&
          (ptr_sw_desc->software_size == sw_descriptor->size) &&
          (ptr_sw_desc->software_checksum == sw_descriptor->crc))
      {
        status = SW_DESCRIPTOR_VALID;
      }
      else
      {
        DldError(DLD_RECOVERABLE_ERROR, 
                 DLD_CDS_ERROR, 
                 DLD_SW_DESC_INCONSISTENT, 
                 "ProcessSoftwareDescriptor");
      }
    }
    else
    {
      status = SW_DESCRIPTOR_VALID; /* sw descr unnecessary CDS(n) where n>0 */
    }
  }

  return (status);
}

/***************************************************************************
 Function Name  : ProcessFiatShamir
 Description    : Check the fiat shamir signature for the CDS section
 Pre            : CDS has been received
 Post           : Fiat Shamir for the CDS Section has been checked
 Parameters     : cds_data is the start of the cds section
                  fiat_shamir is the start of the fiat shamir signature
                  length is the length of the cds section up to but not 
                    including the fiat shamir signature
 Global Effects : None
 Returns        : FIAT_SHAMIR_VALID if the fiat shamir for the CDS was valid
                  FIAT_SHAMIR_NOT_VALID otherwise
 ***************************************************************************/

static STATUS ProcessFiatShamir(UBYTE *cds_data, 
                                UBYTE *fiat_shamir, 
                                USHORT length)
{
  STATUS status;
  UBYTE fs_status;
  UBYTE modulus = *(fiat_shamir+FIAT_SHAMIR_LENGTH);

#if !(defined(NDC_FS_OFF)) && !(defined(DLD_MTH))
  fs_status = CheckSignature(cds_data, modulus, length);
#else
  fs_status = CHECK_SIGNATURE_VALID;
#endif

  if (fs_status == CHECK_SIGNATURE_VALID)
  {
    status = FIAT_SHAMIR_VALID;
  }
  else
  {
    DldError(DLD_RECOVERABLE_ERROR, 
             DLD_CDS_ERROR, 
             DLD_INVALID_SIGNATURE, 
             "ProcessFiatShamir");
    status = FIAT_SHAMIR_NOT_VALID;
  }

  return (status);
}

/***************************************************************************
 Function Name  : ProcessCodeDataBytes
 Description    : Program the contents of the code data bytes section of
                    the CDS into the inactive flash chip from the first
                    unused location onwards
 Pre            : CDS header has been successfully processed
 Post           : contents of CDS code data byte section programmed into the
                    inactive flash chip
 Parameters     : code_data_bytes are the bytes to be programmed into flash
                  length is the number of bytes to be programmed
                  current_section_info contains current section info
                  subtable_info contains the sub table info
 Global Effects : code data bytes programmed into inactive flash chip
                  proccds_bytes_programmed updated, 
                    stores number of bytes programmed
                  1st section programmed from 1st byte after inactive flash hdr
                    subsequent sections programmed from this byte plus
                    proccds_bytes_programmed onwards.
 Returns        : CDB_PROGRAMMED code data bytes were successfully programmed
                  CDB_PROGRAMMING_FAILURE otherwise
 ***************************************************************************/

static STATUS ProcessCodeDataBytes(UBYTE *code_data_bytes, 
                                   ULONG length, 
                                   CURRENT_SECTION_INFO *current_section_info)
{
  STATUS status = OK;
  DTC *ptr_dtc;
  ULONG authorisation;
  UBYTE *inactive_header_addr;

  ptr_dtc = AccessDtc();
  R_FlashAuthorise(&authorisation);

  if ((current_section_info->section_num == 0) &&
      (current_section_info->cdt_subtable_id == 0))
  {
    proccds_bytes_programmed = 0;
    status = R_EraseInactiveFlash(authorisation);
    SetDcaValidInactiveFlash(FALSE);
                                /* set dtc values to invalid after erasure */
    ptr_dtc->flash_ver.inactive_dld = INVALID_DLD_VERSION; 
    ptr_dtc->flash_ver.inactive_sw = INVALID_SW_VERSION;    
  }

  if (status == OK)
  {
    if (length != 0)
    {
      GetFlashWriteAreaAddr(&inactive_header_addr);                        
      status = R_ProgramFlash((UBYTE *)((ULONG)inactive_header_addr +
                                         FLASH_HEADER_LENGTH +
                                         proccds_bytes_programmed), 
                               code_data_bytes, 
                               length,
                               authorisation);
      proccds_bytes_programmed += length;

      if (status == OK)
      {
        status = CDB_PROGRAMMED;
      }
    }
    else
    {
      DldError(DLD_RECOVERABLE_ERROR, 
               DLD_CDS_ERROR, 
               DLD_CDB_SECTION_NOT_FOUND, 
               "ProcessCodeDataBytes");
      status = CDB_PROGRAMMED;
    }
  }

  if (status != CDB_PROGRAMMED)
  {
    DldError(DLD_UNRECOVERABLE_ERROR, 
             DLD_GENERAL_ERROR, 
             DLD_PROGRAM_FLASH_FAILURE, 
             "ProcessCodeDataBytes");
    status = CDB_PROGRAMMING_FAILURE;
  }
   
  return (status);
}

/***************************************************************************
 Function Name  : ProcessCds
 Description    : Process the CDS received
 Pre            : CDS has been received
 Post           : CDS has been processed
 Parameters:    : cds contains the CDS data
                  current_section_info contains current section info
                  subtable_info contains the sub table info
 Global Effects : stores subtable_info, current_section_info and 
                    sw_descriptor are updated
 Returns:       : CDS_PROCESSED if cds processed successfully
                  CDS_NOT_VALID if the cds is incorrect
                  DLD_NOT_ACQUIRED if an incorrect download is in stream
                  CDB_PROGRAMMING_FAILURE if unable to program/erase flash
 ***************************************************************************/

STATUS ProcessCds(UBYTE *cds, 
                  CURRENT_SECTION_INFO *current_section_info, 
                  SUBTABLE_INFO *subtable_info)
{
  CDS_HEADER cds_hdr;
  UBYTE *ptr_eos;
  UBYTE *ptr_fs;
  UBYTE *ptr_data;
  USHORT bytes_used;
  ULONG length;
  STATUS status = CDS_NOT_VALID;

  ptr_data = cds;
  GetCdsHeader(ptr_data, &cds_hdr, &bytes_used);
  ptr_eos = ptr_data + (cds_hdr.section_length + 3 -4);
  ptr_fs = ptr_eos - FIAT_SHAMIR_LENGTH - 1;

  status = ProcessCdsHeader(&cds_hdr, current_section_info, subtable_info);

  if (status == CDS_HEADER_VALID)
  {
    ptr_data += bytes_used;
    status = ProcessCdsDescriptors(ptr_data, 
                                   (USHORT)cds_hdr.descriptor_loop_length, 
                                   current_section_info);

    if (status == SW_DESCRIPTOR_VALID)
    {
      ptr_data += cds_hdr.descriptor_loop_length;
      length = (ULONG)(ptr_fs-ptr_data);

      if (length < MAX_CDS_LENGTH)
      {
        status = ProcessFiatShamir(cds, ptr_fs, (USHORT)(ptr_fs-cds));

        if (status == FIAT_SHAMIR_VALID)
        {
          status = ProcessCodeDataBytes(ptr_data, length, current_section_info);
        }
      }
      else
      {
        DldError(DLD_RECOVERABLE_ERROR, 
                 DLD_CDS_ERROR, 
                 DLD_CDS_INVALID_CDS, 
                 "ProcessCds");
        status = CDS_NOT_VALID; /* FS incomplete or section length wrong */
      }
    }
  }

  switch (status)
  {
    case CDS_HEADER_NOT_VALID:
    case SW_DESCRIPTOR_NOT_VALID:
    case FIAT_SHAMIR_NOT_VALID:
      status = CDS_NOT_VALID;
      break;
    case CDB_PROGRAMMED:
      status = CDS_PROCESSED;
      break;
    default: /* pass status back as is */
      break;
  }      

  return (status);
}

ULONG GetCdsBytesProgrammed(void)
{
  return (proccds_bytes_programmed);
}
