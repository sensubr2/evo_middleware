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
*  Task/Module Name    : IRIS-MPL-DATA-SECTION
*  File Name           : iris-mpl-data-section.c
*  Author              : Pravin Chenthilkumar
*  Originated          :
*
*  Description         : Implementation of IRIS-MPL-DATA-SECTION MPL layer.
*
******************************************************************************/

/* ========================================================================= */
/*                                INCLUDE FILES                              */
/* ========================================================================= */
/* standard C library and POSIX includes */
#include <stdio.h>

#include "type.h"
#include "apitype.h"
#include "enqutils.h"       /* For GET_SECTION_LENGTH */
#include "ca_core.h"        /* For HANDLE, CORE_EnableSISubTableBySectFiltParams */

#include "hdishim_demux.h"  /* For DEMUX_SECT_FILTER_CW_IS_CRC_REQUIRED */

/* Additional EVOLUTION dependencies */
#include "fusionsafec.h"    /* For errno_t, EOK, memcpy_s */

/* IRIS MPL interface being implemnted */
#include "iris-mpl-data-section.h"

#include "iris-impl-data-section.h"

#include "iris-impl-common.h"
#include "iris-impl-util-log.h"

/* ========================================================================= */
/*                            TYPEDEFS AND MACROS                            */
/* ========================================================================= */
#define IRIS_IMPL_LOG_ACTIVE_SEGID  g_IRIS_MPL_DATA_logging_id

#define TABLE_ID_AND_SECTION_LENGTH_BYTES   (3)

#define MAX_SECTION_FILTERS                 (2) /* SCTE35 SPLICE and TMS */

/* CORE DBMAN considers value of '0' as infinite timeout */
#define CORE_SECTIONFILT_INFINITE_TIMEOUT   (0u)

typedef struct _IRIS_SECTFILT_ENTRY {
    IRIS_MPL_TAG                    service_tag;
    IRIS_MPL_MPEG_SECTION_HANDLER   fp_section_handler;
    IRIS_MPL_TAG                    user_tag;

    HANDLE                          core_request_handle;
} IRIS_SECTFILT_ENTRY;

/* ========================================================================= */
/*                       GLOBAL AND STATIC VARIABLES                         */
/* ========================================================================= */
static IRIS_SECTFILT_ENTRY f_sectfilt_entries[MAX_SECTION_FILTERS];

/* ========================================================================= */
/*                       LOCAL FUNCTIONS PROTOTYPES                          */
/* ========================================================================= */
static void Iris_mpl_data_processSectionDataClbk(HANDLE pdt_handle);

static void Iris_mpl_data_InitSectionFilterEntries(void);
static IRIS_SECTFILT_ENTRY* Iris_mpl_data_AllocSectionFilterEntry(
                                IRIS_MPL_TAG service_tag,
                                IRIS_MPL_MPEG_SECTION_HANDLER fp_section_handler,
                                IRIS_MPL_TAG user_tag);
static IRIS_SECTFILT_ENTRY* Iris_mpl_data_GetSectionFilterEntryByHandler(
                                IRIS_MPL_TAG service_tag,
                                IRIS_MPL_MPEG_SECTION_HANDLER fp_section_handler,
                                IRIS_MPL_TAG user_tag);
static IRIS_SECTFILT_ENTRY* Iris_mpl_data_GetSectionFilterEntryByCoreHandle(
                                                    HANDLE core_request_handle);
static void Iris_mpl_data_FreeXconIrisInfoEntry(IRIS_SECTFILT_ENTRY* p_entry);

/* ========================================================================= */
/*                         IRIS-SDK MPL API FUNCTIONS                        */
/* ========================================================================= */

/*============================================================================*/
IRIS_MPL_STATUS IRIS_MPL_DATA_RegisterMpegSectionHandler(
                        IRIS_MPL_TAG                         service_tag,
                        IRIS_MPL_MPEG_SECTION_FILTER_PARAMS* p_filter_params,
                        IRIS_MPL_MPEG_SECTION_HANDLER        fp_section_handler,
                        IRIS_MPL_TAG                         user_tag)
{
    IRIS_MPL_STATUS mpl_stat = IRIS_MPL_STATUS_OK;
    IRIS_SECTFILT_ENTRY* p_entry = NULL;

    if (E_IRIS_MPEG_SECTION_FILTER_TYPE_USER_DEFINED != p_filter_params->filter_type)
    {
        IRIS_LOG_ERROR(("Only FILTER_TYPE_USER_DEFINED supported !"));
        return IRIS_MPL_STATUS_NOT_IMPLEMENTED;
    }

    p_entry = Iris_mpl_data_AllocSectionFilterEntry(service_tag,
                                            fp_section_handler,
                                            user_tag);
    if (p_entry)
    {
        SECTION_FILTER_REQ_PARAMS sect_filt_params = {0};
        TAG xconnection = (TAG) service_tag;
        USHORT table_id = p_filter_params->u.user_defined_filter.value[0];
        errno_t safec_ret = EOK;

        sect_filt_params.control = DEMUX_SECT_FILTER_CW_IS_CRC_REQUIRED;

        /* If INFINITE timeout requested, map to CORE INFINITE timeout */
        if (IRIS_MPL_DATA_INFINITE_TIMEOUT == p_filter_params->timeout_ms)
        {
            sect_filt_params.timeout = CORE_SECTIONFILT_INFINITE_TIMEOUT;
        }
        else
        {
            sect_filt_params.timeout = p_filter_params->timeout_ms;
        }

        safec_ret = memcpy_s(sect_filt_params.value,
                            sizeof(sect_filt_params.value),
                            p_filter_params->u.user_defined_filter.value,
                            sizeof(p_filter_params->u.user_defined_filter.value));
        IRIS_LOG_ASSERT_EQUAL(safec_ret, EOK);

        safec_ret = memcpy_s(sect_filt_params.mask,
                            sizeof(sect_filt_params.mask),
                            p_filter_params->u.user_defined_filter.mask,
                            sizeof(p_filter_params->u.user_defined_filter.mask));
        IRIS_LOG_ASSERT_EQUAL(safec_ret, EOK);

        safec_ret = memcpy_s(sect_filt_params.mode,
                            sizeof(sect_filt_params.mode),
                            p_filter_params->u.user_defined_filter.mode,
                            sizeof(p_filter_params->u.user_defined_filter.mode));
        IRIS_LOG_ASSERT_EQUAL(safec_ret, EOK);

        p_entry->core_request_handle = CORE_EnableSISubTableBySectFiltParams(
                                            (ULONG) xconnection,
                                            p_filter_params->u.user_defined_filter.tspid,
                                            table_id,
                                            &sect_filt_params,
                                            Iris_mpl_data_processSectionDataClbk);
        if (NULL == p_entry->core_request_handle)
        {
            IRIS_LOG_ERROR(("CORE_EnableSISubTableBySectFiltParams() FAILED"));
        }
        else
        {
            IRIS_LOG_MIL(("SECTFILT entry %p with core_request_handle %p for (%p, %p, %p)",
                            p_entry, p_entry->core_request_handle,
                            service_tag, fp_section_handler, user_tag));
        }
    }
    else
    {
        IRIS_LOG_WARN(("SECTFILT entry not found for (%p, %p, %p)",
                        service_tag, fp_section_handler, user_tag));
        mpl_stat = IRIS_MPL_STATUS_FAILURE;
    }

    return mpl_stat;
}

/*============================================================================*/
IRIS_MPL_STATUS IRIS_MPL_DATA_UnRegisterMpegSectionHandler(
                            IRIS_MPL_TAG                  service_tag,
                            IRIS_MPL_MPEG_SECTION_HANDLER fp_section_handler,
                            IRIS_MPL_TAG                  user_tag)
{
    IRIS_MPL_STATUS mpl_stat = IRIS_MPL_STATUS_OK;
    IRIS_SECTFILT_ENTRY* p_entry = Iris_mpl_data_GetSectionFilterEntryByHandler(
                                                            service_tag,
                                                            fp_section_handler,
                                                            user_tag);

    IRIS_LOG_MIL(("SECTFILT entry %p for (%p, %p, %p)",
                    p_entry, service_tag, fp_section_handler, user_tag));

    if (p_entry)
    {
        CORE_DisableSISubTable(p_entry->core_request_handle);

        Iris_mpl_data_FreeXconIrisInfoEntry(p_entry);
    }
    else
    {
        IRIS_LOG_WARN(("SECTFILT entry not found for (%p, %p, %p)",
                        service_tag, fp_section_handler, user_tag));
        mpl_stat = IRIS_MPL_STATUS_NOT_AVAILABLE;
    }

    return mpl_stat;
}

/* ========================================================================= */
/*                         MODULE INTERFACE FUNCTIONS                        */
/* ========================================================================= */

/*============================================================================*/
IRIS_IMPL_STATUS IRIS_MPL_DATA_SECTION_Init(void)
{
    IRIS_IMPL_STATUS ret_stat = IRIS_IMPL_STATUS_OK;

    Iris_mpl_data_InitSectionFilterEntries();

    return ret_stat;
}

/*============================================================================*/
IRIS_IMPL_STATUS IRIS_MPL_DATA_SECTION_Term(void)
{
    IRIS_IMPL_STATUS ret_stat = IRIS_IMPL_STATUS_OK;
    int slot = 0;

    /* Term() should only be called after all filters unregistered. If not, FATAL */
    for (slot = 0; slot < ARRAY_SIZE(f_sectfilt_entries); slot++)
    {
        if (f_sectfilt_entries[slot].fp_section_handler)
        {
            IRIS_LOG_FATAL(("ServiceTag %p, Handler %p, UserTag %p, CoreHandle %p: "
                            "Term() before UNREGISTER not supported !!!",
                            f_sectfilt_entries[slot].service_tag,
                            f_sectfilt_entries[slot].fp_section_handler,
                            f_sectfilt_entries[slot].user_tag,
                            f_sectfilt_entries[slot].core_request_handle));
            ret_stat = IRIS_IMPL_STATUS_FAILED;
        }
    }

    return ret_stat;
}


/* ========================================================================= */
/*                       Local INTERFACE FUNCTIONS                           */
/* ========================================================================= */

/*---------------------------------------------------------------------------*/
static void Iris_mpl_data_processSectionDataClbk(HANDLE pdt_handle)
{
    HANDLE core_handle = CORE_GetNormalizedRequestHandle(pdt_handle);
    IRIS_SECTFILT_ENTRY* p_entry = Iris_mpl_data_GetSectionFilterEntryByCoreHandle(
                                                                core_handle);

    IRIS_LOG_INFO(("SECTFILT entry %p for core_request_handle %p",
                    p_entry, core_handle));

    if (p_entry)
    {
        uint8_t* p_section_buffer = NULL;
        uint32_t section_length = 0u;
        UBYTE* p_section_handle = CORE_LockSISubTable(
                                                p_entry->core_request_handle);

        if (p_section_handle)
        {
            section_length = GET_SECTION_LENGTH(p_section_handle) +
                                        TABLE_ID_AND_SECTION_LENGTH_BYTES;
            p_section_buffer = p_section_handle;

            p_entry->fp_section_handler(p_entry->user_tag, p_section_buffer,
                                        section_length);
        }

        CORE_UnlockSISubTable(p_entry->core_request_handle);

       (void) CORE_FreeSubtableSections(p_entry->core_request_handle);
    }
    else
    {
        IRIS_LOG_WARN(("SECTFILT entry not found for CORE handle %p", core_handle));
    }
}

/*---------------------------------------------------------------------------*/
static void Iris_mpl_data_InitSectionFilterEntries(void)
{
    int slot = 0;

    for (slot = 0; slot < ARRAY_SIZE(f_sectfilt_entries); slot++)
    {
        f_sectfilt_entries[slot].fp_section_handler = NULL;
    }
}

/*---------------------------------------------------------------------------*/
static IRIS_SECTFILT_ENTRY* Iris_mpl_data_AllocSectionFilterEntry(
                                IRIS_MPL_TAG service_tag,
                                IRIS_MPL_MPEG_SECTION_HANDLER fp_section_handler,
                                IRIS_MPL_TAG user_tag)
{
    IRIS_SECTFILT_ENTRY* p_entry = NULL;
    int slot = 0;

    for (slot = 0; slot < ARRAY_SIZE(f_sectfilt_entries); slot++)
    {
        if (NULL == f_sectfilt_entries[slot].fp_section_handler)
        {
            f_sectfilt_entries[slot].service_tag = service_tag;
            f_sectfilt_entries[slot].fp_section_handler = fp_section_handler;
            f_sectfilt_entries[slot].user_tag = user_tag;

            p_entry = &f_sectfilt_entries[slot];

            break;
        }
    }

    if (NULL == p_entry)
    {
        IRIS_LOG_ERROR(("Failed to allocate SECTFILT entry for (%p, %p, %p)",
                        service_tag, fp_section_handler, user_tag));
    }

    return p_entry;
}

/*---------------------------------------------------------------------------*/
static IRIS_SECTFILT_ENTRY* Iris_mpl_data_GetSectionFilterEntryByHandler(
                                IRIS_MPL_TAG service_tag,
                                IRIS_MPL_MPEG_SECTION_HANDLER fp_section_handler,
                                IRIS_MPL_TAG user_tag)
{
    IRIS_SECTFILT_ENTRY* p_entry = NULL;
    int slot = 0;

    for (slot = 0; slot < ARRAY_SIZE(f_sectfilt_entries); slot++)
    {
        if ((service_tag == f_sectfilt_entries[slot].service_tag) &&
            (fp_section_handler == f_sectfilt_entries[slot].fp_section_handler) &&
            (user_tag == f_sectfilt_entries[slot].user_tag))
        {
            p_entry = &f_sectfilt_entries[slot];
            break;
        }
    }

    return p_entry;
}

/*---------------------------------------------------------------------------*/
static IRIS_SECTFILT_ENTRY* Iris_mpl_data_GetSectionFilterEntryByCoreHandle(
                                                    HANDLE core_request_handle)
{
    IRIS_SECTFILT_ENTRY* p_entry = NULL;
    int slot = 0;

    for (slot = 0; slot < ARRAY_SIZE(f_sectfilt_entries); slot++)
    {
        if (f_sectfilt_entries[slot].fp_section_handler)
        {
            if (core_request_handle == f_sectfilt_entries[slot].core_request_handle)
            {
                p_entry = &f_sectfilt_entries[slot];
                break;
            }
        }
    }

    return p_entry;
}

/*---------------------------------------------------------------------------*/
static void Iris_mpl_data_FreeXconIrisInfoEntry(IRIS_SECTFILT_ENTRY* p_entry)
{
    if (p_entry)
    {
        p_entry->fp_section_handler = NULL;
    }
    else
    {
        IRIS_LOG_ERROR(("p_entry param is NULL !!"));
    }
}
