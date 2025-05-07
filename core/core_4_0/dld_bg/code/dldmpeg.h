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
*  File Name           : dldmpeg.h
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
*  $Revision:   1.1  $$Author:   COXD  $$Date:   Jul 31 1997 11:55:40  $
*
******************************************************************************/

#ifndef _DLDMPEG_H
#define _DLDMPEG_H

/* PAT Constants */
#define DOWNLOAD_SERVICE_ID     (0xfffe)

/* PMT constants */
#define MAX_PMT_LENGTH                  (1024)
#define PMT_TABLE_ID                    (0x02)
#define CODE_DLD_STREAM_TYPE            (0xe0)
#define CODE_DESCRIPTOR_TAG             (0xe1)
#define EXTENDED_CODE_DESCRIPTOR_TAG    (0xe3)
#define CDT_TIMEOUT_FACTOR              (1)
#define DLD_TIMEOUT_FACTOR              (10)
#define EXTENDED_CDT_TIMEOUT_FACTOR     (20)
#define EXTENDED_DLD_TIMEOUT_FACTOR     (20)

/* CDS constants */
#define MAX_CDS_LENGTH                  (4096)
#define MAX_DLD_VERSION                 (31)
#define CDS_TABLE_ID                    (0xa0)
#define SW_DESCRIPTOR_TAG               (0xe0)
#define EXTENDED_SW_DESCRIPTOR_TAG      (0xe2)
#define FIAT_SHAMIR_LENGTH              (72)

typedef struct            /* pmt header template */
{
        UBYTE   table_id;
        UBYTE   section_syntax_indicator;
        UBYTE   ISO_reserved_1;
        USHORT  section_length;
        USHORT  program_number;
        UBYTE   ISO_reserved_2;
        UBYTE   version_number;
        UBYTE   current_next_indicator;
        UBYTE   section_number;
        UBYTE   last_section_number;
        UBYTE   ISO_reserved_3;
        USHORT  PCR_PID;
        UBYTE   ISO_reserved_4;
        USHORT  program_info_length;
} PMT_HEADER;

typedef struct            /* pmt template 1 */
{
        UBYTE  stream_type;
        UBYTE  reserved_1;
        USHORT elementary_PID;
        UBYTE  reserved_2;
        USHORT ES_info_length;
} PMT_TEMPLATE_1;

typedef struct            /* code descriptor template */
{
        UBYTE  descriptor_tag;
        UBYTE  descriptor_length;
        UBYTE  manufacturer_id;
} CODE_DESCRIPTOR;

typedef struct           /* sub code descriptor template */
{
        UBYTE  model_id;
        UBYTE  hardware_id;
        USHORT extended_code_id;
        UBYTE last_cdt_subtable_id;
        UBYTE cds_timeout;
        UBYTE download_timeout;
        UBYTE reserved;
} SUB_CODE_DESCRIPTOR;

typedef struct           /* CDS Header template */
{
        UBYTE   table_id;
        UBYTE   section_syntax_indicator;
        UBYTE   reserved_1;
        USHORT  section_length;
        USHORT  extended_code_id;
        UBYTE   cdt_subtable_id;
        UBYTE   reserved_2;
        UBYTE   download_version_number;
        UBYTE   current_next_indicator;
        UBYTE   section_number;
        UBYTE   last_section_number;
        USHORT  reserved_3;
        USHORT  descriptor_loop_length;
} CDS_HEADER;

typedef struct           /* descriptor header template */
{
        UBYTE   descriptor_tag;
        UBYTE   descriptor_length;
} DESC_HEADER;

typedef struct       /* Software Descriptor for CDS */
{
        USHORT  software_version_id;
        ULONG   software_size;
        ULONG   software_checksum;
} DESC_SOFTWARE;

extern void GetPmtHeader(UBYTE *pmt_ptr, PMT_HEADER *pmt_hdr, 
                         USHORT *bytes_used);
extern void GetPmtTemplate1(UBYTE *pmt_ptr, PMT_TEMPLATE_1 *pmt_temp_1, 
                            USHORT *bytes_used);
extern void GetCodeDescriptor(UBYTE *ptr_descr, CODE_DESCRIPTOR *desc_code, 
                              USHORT *bytes_used);
extern void GetSubCodeDescriptor(UBYTE *ptr_descr, 
                                 SUB_CODE_DESCRIPTOR *desc_sub_code, 
                                 USHORT *bytes_used);

extern void GetCdsHeader(UBYTE *cds_ptr, CDS_HEADER *cds_hdr, 
                         USHORT *bytes_used);
extern void GetDescHeader(UBYTE *ptr_descr, DESC_HEADER *desc_hdr, 
                          USHORT *bytes_used);
extern void GetSwDescriptor(UBYTE *ptr_descr, DESC_SOFTWARE *desc_sw, 
                            USHORT *bytes_used);

#endif /* #ifndef _DLDMPEG_H */
