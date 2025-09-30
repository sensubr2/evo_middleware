/*****************************************************************************
*  Copyright (c) 2023  : SYNAMEDIA
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in SYNAMEDIA Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : IRIS-IMPL
*  Task/Module Name    : test
*  File Name           : core-dbman-mock.c
*  Author              :
*  Originated          :
*
*  Description         : Mock Implementation of CORE DBMAN
*
******************************************************************************/

/* ========================================================================= */
/*                                INCLUDE FILES                              */
/* ========================================================================= */
/* standard C library and POSIX includes */
#include <stdio.h>

/* HDI includes */
#include "type.h"                   /* For 'TAG' */

/* API includes */
#include "apitype.h"


#include "enqutils.h"       /* For GET_SECTION_LENGTH */
#include "ca_core.h"        /* For HANDLE, CORE_EnableSISubTableBySectFiltParams */

#include "core-dbman-mock.h"

#include "iris-impl-test-log.h"

/* ========================================================================= */
/*                            TYPEDEFS AND MACROS                            */
/* ========================================================================= */

/* ========================================================================= */
/*                       GLOBAL AND STATIC VARIABLES                         */
/* ========================================================================= */
static uintptr_t f_request_counter = 0;

static PROCESS_SECTION_DATA f_processSectionsdataClbk = NULL;
static HANDLE f_request_handle = (HANDLE) &f_processSectionsdataClbk;

static uint8_t* f_p_section_buffer = NULL;
static uint32_t f_section_length = 0u;

/* ========================================================================= */
/*                       LOCAL FUNCTIONS PROTOTYPES                          */
/* ========================================================================= */


/* ========================================================================= */
/*                   IRIS-IMPL GLOBAL API FUNCTIONS                          */
/* ========================================================================= */

/*============================================================================*/
HANDLE CORE_EnableSISubTableBySectFiltParams(
                                ULONG xconn,
                                USHORT PID,
                                USHORT tableID,
                                SECTION_FILTER_REQ_PARAMS *sect_filt_params,
                                PROCESS_SECTION_DATA processSectionsdataClbk)
{
    f_processSectionsdataClbk = processSectionsdataClbk;

    return f_request_handle;
}

typedef void (*CORE_SI_SUBTABLE_CB) (HANDLE handle);

static CORE_SI_SUBTABLE_CB f_core_subtable_cb = NULL;

/*============================================================================*/
HANDLE CORE_EnableSISubTable(TAG connection,
                             USHORT PID,
                            const SUB_TABLE_ID *sub_table_id,
                            void (*FnSTAvailable)(HANDLE handle))
{
    f_core_subtable_cb = FnSTAvailable;

    f_request_counter++;
    f_request_handle = (HANDLE) (f_request_counter << 8);

    return f_request_handle;
}

/*============================================================================*/
void CORE_DisableSISubTable(HANDLE handle)
{
    /* We deliberately do not reset f_processSectionsdataClbk to be able to
     * test edge cases where callback happens just after Disable */
}

/*============================================================================*/
UBYTE *CORE_LockSISubTable(HANDLE subtable_tag)
{
    return f_p_section_buffer;
}

/*============================================================================*/
void CORE_UnlockSISubTable(HANDLE subtable_tag)
{

}

/*============================================================================*/
USHORT CORE_FreeSubtableSections(HANDLE hSectionRequest)
{
    return OK;
}

/*============================================================================*/
HANDLE CORE_GetNormalizedRequestHandle(HANDLE hSectionRequest)
{
    return hSectionRequest;
}

/* ========================================================================= */
/*                         MOCK CONTROL FUNCTIONS                            */
/* ========================================================================= */

/*============================================================================*/
void CORE_DBMAN_MOCK_NotifySection(uint8_t* p_section_buffer,
                                uint32_t section_length)
{
    f_p_section_buffer = p_section_buffer;
    f_section_length = section_length;

    f_processSectionsdataClbk(f_request_handle);
}

/*============================================================================*/
void CORE_DBMAN_MOCK_NotifySectionUpdate(unsigned long section_update_status)
{
    HANDLE update_handle = (HANDLE) ((uintptr_t)f_request_handle | section_update_status);
    f_core_subtable_cb(update_handle);
}

void CORE_DBMAN_MOCK_SetSectionBuffer(uint8_t* p_section_buffer)
{
    f_p_section_buffer = p_section_buffer;
}

/* ========================================================================= */
/*                            LOCAL FUNCTIONS                                */
/* ========================================================================= */

