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
*  Task/Module Name    :  SYSTEM
*  File Name           :  psi_gen.c
*  Author              :  Karthickr
*  Originated          :  09/07/2013
*
*  Description         :  PSI generation for transcoding
*                      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*
******************************************************************************/

/* General includes */
#include "type.h"
#include "apitype.h"

/* API includes */
#include "apixdbg.h"

/* Intermodule includes*/
#include "coredbg.h"
#include "psi_gen.h"
#include "crc.h"

/* PSI General defines */
#define PSI_SECTION_HEADER_LENGTH   (8)
#define PSI_SECTION_PAYLOAD_MAX_LENGTH  (1012)
#define PSI_SECTION_WITHOUT_SYNTAX_HEADER_LENGTH    (3)


/* PAT Related defines */
#define PSI_PAT_PROGRAM_LENGTH  (4)

/* PMT related defines */
#define PSI_PMT_ES_LENGTH       (5)
#define PSI_PMT_PCR_PID_OFFSET  (8)
#define PSI_PMT_PROGRAM_INFO_OFFSET (10)


static UBYTE PsiGetHeaderLength(PSI_SECTION_INFO *section);
static void PsiGenerateSection(PSI_SUBTABLE_INFO *self, PSI_SECTION_INFO *section, UBYTE *section_data, USHORT *section_len);

/*******************************************************************************
 *
 *  Function Name : PsiGetHeaderLength
 *  Description   : calculates the section header length based on the section flags.
 *
 *  Parameters    :
 *                  PSI_SECTION_INFO *: section information.
 *  Changes       : None.
 *  Returns       : Section header length in number of bytes
 *
 ******************************************************************************/
static UBYTE PsiGetHeaderLength(PSI_SECTION_INFO *section)
{
    UBYTE   section_header_len = 0;

    if ((section->section_flags & ((ULONG)PSI_SECTION_FLAG_SECTION_SYNTAX_INDICATOR)) == 0)
    {
        /* Section Syntax not required */
        section_header_len = PSI_SECTION_WITHOUT_SYNTAX_HEADER_LENGTH;
    }
    else
    {
        /* Section Syntax required */
        section_header_len = PSI_SECTION_HEADER_LENGTH;
    }

    return section_header_len;
}

/*******************************************************************************
 *
 *  Function Name : PsiGenerateSection
 *  Description   : generates PSI section based on the section info
 *
 *  Parameters    : PSI_SUBTABLE_INFO *self	  : subtable information
 *                  PSI_SECTION_INFO *section : section information.
 *					UBYTE *section_data : buffer to store the section data
 *					USHORT * section_len : section length
 *  Changes       : section_data, section_len.
 *  Returns       : None
 *
 ******************************************************************************/
static void PsiGenerateSection(PSI_SUBTABLE_INFO *self, PSI_SECTION_INFO *section, UBYTE *section_data, USHORT *section_len)
{
    ULONG   section_crc;

    *section_len = section->payload_length;

    if (section->section_flags & ((ULONG)PSI_SECTION_FLAG_CRC_REQUIRED))
    {
        *section_len += 4;
    }

    if (section->section_flags & ((ULONG)PSI_SECTION_FLAG_SECTION_SYNTAX_INDICATOR))
    {
        *section_len += 5;
    }

    section_data[0] = self->table_id;
    section_data[1] = ((section->section_flags & ((ULONG)PSI_SECTION_FLAG_SECTION_SYNTAX_INDICATOR)) ? 0x80 : 0x00)
                        | ((section->section_flags & ((ULONG)PSI_SECTION_FLAG_PRIVATE_SECTION_INDICATOR)) ? 0x40 : 0x00)
                        | 0x30
                        | ((*section_len >> 8) & 0x0F);

    section_data[2] = (*section_len & 0xFF);

    *section_len += 3;

    if (section->section_flags & ((ULONG)PSI_SECTION_FLAG_SECTION_SYNTAX_INDICATOR))
    {
        section_data[3] = ((self->table_id_extn >> 8) & 0xFF);
        section_data[4] = (self->table_id_extn & 0xFF);
        section_data[5] = (0xC0
                            | ((self->version_number & 0x1F) << 1)
                            | ((self->current_next_indicator == TRUE) ? 0x01 : 0x00));

        section_data[6] = section->section_number;
        section_data[7] = self->last_section_number;
    }

    if (section->section_flags & ((ULONG)PSI_SECTION_FLAG_CRC_REQUIRED))
    {
        CalculateCrc(
                section_data,
                (section->payload_start_offset + section->payload_length),
                &section_crc);

        StoreCrc(
                section_data,
                (section->payload_start_offset + section->payload_length),
                section_crc);
    }
}

/*******************************************************************************
 *
 *  Function Name : PSI_PAT_InitSection
 *  Description   : Initialises the PAT section information.
 *
 *  Parameters    :
 *                  PSI_PAT_SECTION_INFO *pat_section : pat section information.
 *  Changes       : None.
 *  Returns       : Section header length in number of bytes
 *
 ******************************************************************************/
void PSI_PAT_InitSection(PSI_PAT_SECTION_INFO *pat_section)
{
    PSI_SECTION_INFO *section;

    section = &pat_section->section_info;

    section->section_flags  = (PSI_SECTION_FLAG_SECTION_SYNTAX_INDICATOR | PSI_SECTION_FLAG_CRC_REQUIRED);
    section->payload_start_offset   = PsiGetHeaderLength(section);
    section->payload_length = 0;

}

/*******************************************************************************
 *
 *  Function Name : PSI_PAT_AddProgram
 *  Description   : Adds a program into pat section information.
 *
 *  Parameters    :
 *                  PSI_PAT_SECTION_INFO *pat_section : pat section .
 *					PSI_PAT_PROGRAM *program		  : program to be added
 *					UBYTE *section_data				  : section data buffer
 *  Changes       : section_data, pat_section.
 *  Returns       : None
 *
 ******************************************************************************/
STATUS PSI_PAT_AddProgram(PSI_PAT_SECTION_INFO *pat_section, PSI_PAT_PROGRAM *program, UBYTE *section_data)
{
    STATUS status = NOT_OK;
    USHORT  byte_offset;
    PSI_SECTION_INFO *section;

    section = &pat_section->section_info;

    if (section->payload_length < (PSI_SECTION_PAYLOAD_MAX_LENGTH + PSI_PAT_PROGRAM_LENGTH))
    {
        byte_offset = (section->payload_start_offset + section->payload_length);

        section_data[byte_offset] = (program->program_num >> 8);
        section_data[byte_offset+1] = (program->program_num & 0xFF);

        section_data[byte_offset+2] = ((program->program_map_pid >> 8) | 0xE0);
        section_data[byte_offset+3] = (program->program_map_pid & 0xFF);

        section->payload_length = PSI_PAT_PROGRAM_LENGTH;
        status = OK;
    }

    return status;
}

/*******************************************************************************
 *
 *  Function Name : PSI_PAT_GenerateSection
 *  Description   : Generates Pat Section.
 *
 *  Parameters    :
 *                  PSI_SUBTABLE_INFO *pat				: Pat subtable info
 *					PSI_PAT_SECTION_INFO *pat_section	: Pat section info
 *					UBYTE *section_data					: Section data buffer
 *					USHORT *section_len					: Section Length
 *  Changes       : None.
 *  Returns       : None
 *
 ******************************************************************************/
void PSI_PAT_GenerateSection(PSI_SUBTABLE_INFO *pat, PSI_PAT_SECTION_INFO *pat_section,
							UBYTE *section_data, USHORT *section_len)
{
    PsiGenerateSection(pat, &pat_section->section_info, section_data, section_len);
}

/*******************************************************************************
 *
 *  Function Name : PSI_PMT_InitSection
 *  Description   : Inits PMT Section.
 *
 *  Parameters    :
 *                  PSI_PMT_SECTION_INFO *pmt_section: PMT section information.
 *  Changes       : pmt_section.
 *  Returns       : None
 *
 ******************************************************************************/
void PSI_PMT_InitSection(PSI_PMT_SECTION_INFO *pmt_section)
{
    PSI_SECTION_INFO *section;

    section = &pmt_section->section_info;

    section->section_flags  = (PSI_SECTION_FLAG_SECTION_SYNTAX_INDICATOR | PSI_SECTION_FLAG_CRC_REQUIRED);
    section->payload_start_offset   = PsiGetHeaderLength(section);

    pmt_section->program_info_length = 0;

    section->payload_length = 4; /* 2 bytes for pcr pid and 2 bytes for program info length */
}

/*******************************************************************************
 *
 *  Function Name : PSI_PMT_AddES
 *  Description   : Adds elementary stream data in pmt.
 *
 *  Parameters    :
 *                  PSI_PMT_SECTION_INFO *pmt_section : PMT section information.
 *					PSI_PMT_ES *es					  : ES info
 *					UBYTE *section_data				  : section buffer
 *  Changes       : section_data.
 *  Returns       : None
 *
 ******************************************************************************/
STATUS PSI_PMT_AddES(PSI_PMT_SECTION_INFO *pmt_section, PSI_PMT_ES *es, UBYTE *section_data)
{
    STATUS status = NOT_OK;
    USHORT  byte_offset;
    PSI_SECTION_INFO *section;

    section = &pmt_section->section_info;

    if (section->payload_length < (PSI_SECTION_PAYLOAD_MAX_LENGTH + PSI_PMT_ES_LENGTH))
    {

        byte_offset = (section->payload_start_offset + section->payload_length);

        section_data[byte_offset] = es->stream_type;
        section_data[byte_offset+1] = ((es->pid>> 8) | 0xE0);
        section_data[byte_offset+2] = (es->pid & 0xFF);
        section_data[byte_offset+3] = 0xE0;
        section_data[byte_offset+4] = 0x00;

        section->payload_length += PSI_PMT_ES_LENGTH;
        status = OK;
    }

    return status;
}

/*******************************************************************************
 *
 *  Function Name : PSI_PMT_GenerateSection
 *  Description   : Generate the PMT section.
 *
 *  Parameters    :
 *					PSI_SUBTABLE_INFO *pmt				: pmt subtable info
 *					PSI_PMT_SECTION_INFO *pmt_section	: pmt section info
 *					UBYTE *section_data					: section buffer
 *					USHORT *section_len					: length of the section
 *  Changes       : section_data.
 *  Returns       : None
 *
 ******************************************************************************/
void PSI_PMT_GenerateSection(PSI_SUBTABLE_INFO *pmt, PSI_PMT_SECTION_INFO *pmt_section, UBYTE *section_data, USHORT *section_len)
{
    section_data[PSI_PMT_PCR_PID_OFFSET]        = ((pmt_section->pcr_pid >> 8) | 0xE0);
    section_data[PSI_PMT_PCR_PID_OFFSET + 1]    = (pmt_section->pcr_pid & 0xFF);

    section_data[PSI_PMT_PROGRAM_INFO_OFFSET] = (pmt_section->program_info_length >> 8) | 0xF0;
    section_data[PSI_PMT_PROGRAM_INFO_OFFSET+ 1] = (pmt_section->program_info_length & 0xFF);

    PsiGenerateSection(pmt, &pmt_section->section_info, section_data, section_len);
}


/*******************************************************************************
 *
 *  Function Name : PSI_PAT_GenerateSptsPat
 *  Description   : Generate the PAT section for SPTS.
 *
 *  Parameters    :
 *                : USHORT transport_stream_id      : [IN]ts id of PAT
 *                : USHORT service_id               : [IN]SPTS service_id
 *                : USHORT serv_pmt_pid             : [IN]SPTS pmt_pid
 *                : UBYTE  *pat                     : [IN]buffer to add PAT section.
 *                : USHORT pat_length               : [IN/OUT]length of the pat section.
 *  Changes       : section_data.
 *  Returns       : None
 *
 ******************************************************************************/
STATUS PSI_PAT_GenerateSptsPat(USHORT transport_stream_id,
                               USHORT service_id,
                               USHORT serv_pmt_pid,
                               UBYTE  *pat,
                               USHORT *pat_length)
{
    STATUS status = NOT_OK;
    PSI_PAT_SECTION_INFO pat_section;
    PSI_PAT_PROGRAM program;
    PSI_SUBTABLE_INFO pat_info;

    pat_info.current_next_indicator  = 1;
    pat_info.last_section_number = 0;
    pat_info.version_number  = 0;
    pat_info.table_id        = 0x00;
    pat_info.table_id_extn   = transport_stream_id;

    program.program_map_pid = serv_pmt_pid;
    program.program_num = service_id;

    XCONN_LEVEL3_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE, "PSI_PAT_GenerateSptsPat",
                      "service_id %d "
                      "transport_stream_id %d "
                      "serv_pmt_pid %d",
                      service_id,
                      transport_stream_id,
                      serv_pmt_pid));

    pat_section.section_info.section_number = 0;

    PSI_PAT_InitSection(&pat_section);

    status = PSI_PAT_AddProgram(&pat_section, &program, pat);
    if (status == OK)
    {
        PSI_PAT_GenerateSection(&pat_info, &pat_section, pat, pat_length);
    }

    XCONN_LEVEL3_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE, "PSI_PAT_GenerateSptsPat",
                      "status %d ", status));
    return status;
}


