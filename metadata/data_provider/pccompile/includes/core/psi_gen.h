/*****************************************************************************
*  Copyright (c) 2013  :
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in DigiMedia Vision Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  CORE 4.0
*  Task/Module Name    :  SERVICE MONITOR
*  File Name           :  psi_gen.h
*  Author              :  Karthickr
*  Originated          :  09/07/2013
*
*  Description         : Header file for MPEG2 PSI generation
*                      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*
******************************************************************************/
#ifndef PSI_GEN_INCLUDED
#define PSI_GEN_INCLUDED

/* PSI section related flags */
typedef enum tran_psi_section_flags
{
    PSI_SECTION_FLAG_PRIVATE_SECTION_INDICATOR  = 0x00000001,   /* Indicates a private section */
    PSI_SECTION_FLAG_SECTION_SYNTAX_INDICATOR   = 0x00000002,   /* Indicates section syntax required */
    PSI_SECTION_FLAG_CRC_REQUIRED               = 0x00000004,   /* Indicates CRC required for the section */

}PSI_SECTION_FLAGS;

/* Information of the PSI section under construction */
typedef struct psi_section
{
    ULONG       section_flags;          /* ORed value of PSI_SECTION_FLAGS */
    UBYTE       section_number;         /* Section number */
    USHORT      payload_start_offset;   /* Section payload starting location */
    USHORT      payload_length;         /* Payload length of the section */

}PSI_SECTION_INFO;

/* Information of the Subtable ofwhich PSI section under construction */
typedef struct psi_subtable
{
    UBYTE   table_id;                   /* Table ID */
    USHORT  table_id_extn;              /* Table ID extension */
    USHORT  version_number;             /* Version Number */
    BOOLEAN current_next_indicator;     /* Current Next Indicator */
    UBYTE   last_section_number;        /* Last section Number */

}PSI_SUBTABLE_INFO;

/* Information of PAT section under construction */
typedef struct _psi_pat_section_info
{
    PSI_SECTION_INFO    section_info;

}PSI_PAT_SECTION_INFO;

/* PAT program information */
typedef struct _psi_pat_program
{
    USHORT  program_num;            /* Program Number*/
    USHORT  program_map_pid;        /* PMT PID */

}PSI_PAT_PROGRAM;

/* Information of PMT section under construction */
typedef struct _psi_pmt_section_info
{
    PSI_SECTION_INFO    section_info;
    USHORT  program_info_length;    /* Program Info Length */
    USHORT  pcr_pid;                /* PCR PID */

}PSI_PMT_SECTION_INFO;

/* PMT elementary stream information */
typedef struct _psi_pmt_es
{
    UBYTE   stream_type;        /* Elementary Stream Type */
    USHORT  pid;                /* ES PID */

}PSI_PMT_ES;

void PSI_PAT_InitSection(PSI_PAT_SECTION_INFO *pat_section);
STATUS PSI_PAT_AddProgram(PSI_PAT_SECTION_INFO *pat_section, PSI_PAT_PROGRAM *program, UBYTE *section_data);
void PSI_PAT_GenerateSection(PSI_SUBTABLE_INFO *pat, PSI_PAT_SECTION_INFO *pat_section, UBYTE *section_data, USHORT *section_len);
void PSI_PMT_InitSection(PSI_PMT_SECTION_INFO *pmt_section);
STATUS PSI_PMT_AddES(PSI_PMT_SECTION_INFO *pmt_section, PSI_PMT_ES *es, UBYTE *section_data);
void PSI_PMT_GenerateSection(PSI_SUBTABLE_INFO *pmt, PSI_PMT_SECTION_INFO *pmt_section, UBYTE *section_data, USHORT *section_len);

#endif /* !PSI_GEN_INCLUDED */

