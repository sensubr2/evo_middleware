/*****************************************************************************
*  Copyright (c) 2001  : NDS
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  DBM-XTV
*  Task/Module Name    :  DB Manager: Filter Control
*  File Name           :  filtctl.c
*  Author              :  Chris Power
*  Originated          :  27/6/01
*
*  Description         :  Filter control. These functions call directly
*                         the HDI functions to request/cancel the section
*                         acquisition.
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.29  $$Author:   dharmendrap  $$Date:   Jul 03 2007 14:54:44  $
*
******************************************************************************/
/* ANSI includes */
#include <assert.h>
#include <string.h>
#include <stdio.h>

/* General includes */
#include "type.h"
#include "xtvtypes.h"
#include "ucos.h"
#ifdef USE_OSAL_INTERFACE_API
#include "osal.h"
#endif

/* HDI includes */
#include "device.h"
#include "hditype.h"
#include "hdisectn.h"
#include "hdievent.h"
#include "hdivideo.h"
#include "hdiaudio.h"
#include "hdimodem.h"
#include "hdifront.h"
#include "hdidemux.h"
#ifdef CDI
#include "hdishim_demux.h"
#endif

/* API includes */
#include "apitype.h"
#include "apidbm.h"
#include "apisvm.h"
#include "apixdbg.h"
#if defined(DSMCC_USED) && defined(CORE_DSMCC_OPEN_FILTER)
#include "apiofs.h"
#endif /* DSMCC_USED && CORE_DSMCC_OPEN_FILTER */

/* Intermodule includes */
#include "coretask.h"
#include "xt_t048.h"
#include "database.h"
#include "ca_core.h"
#include "mhcmwif.h"
#include "xconn.h"
#include "ca_core.h"
#include "mhcmwif.h"
#include "dbmevent.h"
#include "hx_vcr.h"
#include "coredbg.h"
#ifdef EITSC_FAST_LOAD
#include "dbconfig.h"
#include "eitscfl.h"
#endif

/* Intramodule includes */
#include "section.h"
#include "subtable.h"
#include "table.h"
#include "allocwdg.h"
#include "pristack.h"
#include "schduler.h"
#include "allocctl.h"
#include "allocwdg.h"
#include "filtctl.h"
#include "dbman.h"
#include "drv_adapt.h"
#if defined(DSMCC_USED) && defined(CORE_DSMCC_OPEN_FILTER)
#include "dsm_pu_of.h"
#include "dsm_nq_of.h"
#endif /* DSMCC_USED && CORE_DSMCC_OPEN_FILTER */



/* CQ 1153157  */
/* We should not consider NULL as invalid acquistion tag, because it is treated as valid acquistion tag in SHIM 2.0
    Because of this when HDIRequestSectionAcquisitionXt fails we are resetting acq tag as NULL but allocated flag in allocation structure still holds\
    the value TRUE, so while cancelling the section acquistion we will check allocated flag and cancelling the acq tag with 0, which is allocated
    for some other demux which crashed in SHIM PollSectionFilter()
    Solution : WE should treat 0xFFFFFFFF as invalid acq tag and we should not call HDICancelSectionAcquisitionXt() for this tag at any time
*/

#define INVALID_SF_ACQUISTION_TAG           (0xFFFFFFFF)

#define INVALID_DEMUX_GROUP        (0xFFFF)

#define FIRST_FECM_TABLE_ID (0xb0)

static STATUS DeallocateAllResource(XCONNECTION xconnection);
static STATUS AllocateResource(SUB_TABLE *sub_table, SCH_PRIORITY priority);
static STATUS DeallocateResource(SUB_TABLE *sub_table);

static void NewTransportStreamStatus(STATUS ts_status, XCONNECTION xconnection);
static void SectionAcquired(FILTER_ALLOCATION *allocation, USHORT event_qualifier,
                SECTION *section, XCONNECTION xconnection);
static void SectionVersionUnchanged(FILTER_ALLOCATION *allocation, USHORT event_qualifier,
                XCONNECTION xconnection);
static void SectionMemoryUnavailable(FILTER_ALLOCATION *allocation, USHORT event_qualifier,
                XCONNECTION xconnection);
static void AllocationTimeout(FILTER_ALLOCATION *allocation, USHORT event_qualifier);

static void ResetAllocation(FILTER_ALLOCATION *allocation);
static void SetAllocation(FILTER_ALLOCATION *allocation, SUB_TABLE *sub_table,
                SCH_PRIORITY priority,SUB_TABLE_PARAMS *sub_table_params);

static BOOLEAN AllocationMoreRecent(FILTER_ALLOCATION *alloc_1_ptr,
                                    FILTER_ALLOCATION *alloc_2_ptr);

static BOOLEAN AcquisitionConflict(SUB_TABLE_PARAMS *params_1, SUB_TABLE_PARAMS *params_2, USHORT pid_1, USHORT pid_2);

static USHORT GetDemuxGroupNumber(DEVICE_NO demux_no);
static USHORT GetNumberOfFreeFilters(USHORT demux_group_no);
static FILTER_ALLOCATION* FindAndFreeSectionFilter(USHORT demux_group_no, DEVICE_NO search_start_demux_no, ULONG search_count, SCH_PRIORITY priority);

void HandleSectionAcquired(OSMsg *msg,OS_EVENT **qevent, UBYTE *qdest_id, ULONG *qmsg_ev, BOOLEAN *is_handled, BOOLEAN *is_required, STATUS *post_status );
extern BOOLEAN HandleSectionEitsc(HDI_PL_SECTION_ACQUIRED_XT *pld, OS_EVENT **event, UBYTE *dest_id, ULONG *msg_ev);
extern BOOLEAN HandleSectionSdt(HDI_PL_SECTION_ACQUIRED_XT *pld, OS_EVENT **event, UBYTE *dest_id, ULONG *msg_ev);
extern BOOLEAN HandleSectionScte(HDI_PL_SECTION_ACQUIRED_XT *pld, OS_EVENT **event, UBYTE *dest_id, ULONG *msg_ev);
#ifdef ENABLE_EITPF_OTHERS_SUPPORT
extern BOOLEAN HandleSectionEitpfo(HDI_PL_SECTION_ACQUIRED_XT *pld, OS_EVENT **event, UBYTE *dest_id, ULONG *msg_ev);
#endif /* ENABLE_EITPF_OTHERS_SUPPORT */
STATUS IsSectionRequired (void *msg);
extern BOOLEAN SDTIsSectionRequired (HDI_PL_SECTION_ACQUIRED_XT  *pld);
extern BOOLEAN EitscIsSectionRequired(SUB_TABLE *sub_table, UBYTE *sec_data);

#if defined(DSMCC_USED) && defined(CORE_DSMCC_OPEN_FILTER)
extern BOOLEAN HandleSectionDsmcc(HDI_PL_SECTION_ACQUIRED_XT *pld, OS_EVENT **event, UBYTE *dest_id, ULONG *msg_ev);
#endif /* DSMCC_USED && CORE_DSMCC_OPEN_FILTER */

#ifdef ENABLE_ENC_SUPPORT
BOOLEAN HandleSectionMHC(HDI_PL_SECTION_ACQUIRED_XT *pld, 
                           OS_EVENT **event, 
                           UBYTE *dest_id, 
                           ULONG *msg_ev);
                           
#endif

/* Filter methods */
FILTER_METHODS filter_methods =
{
    DeallocateAllResource,
    AllocateResource,
    DeallocateResource,
    NewTransportStreamStatus,
    SectionAcquired,
    SectionVersionUnchanged,
    SectionMemoryUnavailable,
    AllocationTimeout
};

/* Filter control object instantiations */
FILTER_CONTROL filter_control =
{
    &filter_methods,
    0,    /* next_event_qualifier, seed to be used to request sections through HDI */
    0,    /* total_section_filters */
    0,    /* number_of_demuxes */
    {{0, 0}} /* demux group ifo -> total filters & allocated filters */
    /* demux_control[XC_MAX_NUM_DEMUXES] is initialised in InitialiseAllocations */
};


/* Double-sized array with the info of every filter in every demux */
FILTER_ALLOCATION allocations[XC_MAX_NUM_DEMUXES][MAX_NUM_OF_PSI_FILTERS];

/*******************************************************************************
 *
 *  Function Name : DeallocateAllResource
 *  Description   : Deallocate all the filters associated to the xconnection
 *        given as a parameter. We have to go all the way through the array
 *        filter_control.allocation because all the resources for every
 *        demuxes are in the same array.
 *
 *  Parameters    :
 *        XCONNECTION xconnection
 *  Changes       : filter_control
 *  Returns       :
 *        RESOURCE_AVAILABLE: if there are resources available in the demux used by
 *            that xconnection.
 *        RESOURCE_UNAVAILABLE: no resources available in that demux.
 *
 ******************************************************************************/
static STATUS DeallocateAllResource(XCONNECTION xconnection)
{
    int x;
    FILTER_ALLOCATION *alloc_ptr;
    DEVICE_NO demux_no = GetDemuxDeviceNum(xconnection);

    alloc_ptr = filter_control.demux_control[demux_no].allocation;

    for(x = 0; x < filter_control.demux_control[demux_no].section_filters; x++, alloc_ptr++)
    {
        if(alloc_ptr->allocated )
        {
            if ( (*alloc_ptr->sub_table->class->GetXconnection)(alloc_ptr->sub_table) == xconnection)
            {
                (alloc_ptr->sub_table->class->AllocationState)(alloc_ptr->sub_table, ALLOCATION_CANCELLED);
                ResetAllocation(alloc_ptr);
             }
        }
    }

    if(filter_control.demux_control[demux_no].unallocated_count != 0)
    {
        return (RESOURCE_AVAILABLE);
    }
    else
    {
        return (RESOURCE_UNAVAILABLE);
    }
}


/*******************************************************************************
 *
 *  Function Name : DeallocateResource
 *  Description   : Deallocate the filter used by the sub-table given as
 *        parameter.
 *
 *  Parameters  :
 *        SUB_TABLE *sub_table
 *  Changes     : filter_control
 *  Returns     :
 *        RESOURCE_AVAILABLE: if there are resources available in the demux used by
 *            that xconnection.
 *        RESOURCE_UNAVAILABLE: no resources available in that demux.
 *
 ******************************************************************************/
static STATUS DeallocateResource(SUB_TABLE *sub_table)
{
    int x;
    FILTER_ALLOCATION *alloc_ptr;
    DEVICE_NO demux_no = GetDemuxDeviceNum((*sub_table->class->GetXconnection)(sub_table));

    alloc_ptr = filter_control.demux_control[demux_no].allocation;

    for(x = 0; x < filter_control.demux_control[demux_no].section_filters; x++, alloc_ptr++)
    {
        if(alloc_ptr->allocated && (alloc_ptr->sub_table == sub_table))
         {
            (sub_table->class->AllocationState)(sub_table, ALLOCATION_CANCELLED);
             ResetAllocation(alloc_ptr);
             break;
         }
    }

    if(filter_control.demux_control[demux_no].unallocated_count != 0)
    {
     return (RESOURCE_AVAILABLE);
    }
    else
    {
     return (RESOURCE_UNAVAILABLE);
    }
}

/*******************************************************************************
 *
 *  Function Name : GetDemuxGroupNumber
 *  Description   : Get Demux Group Number
 *
 ******************************************************************************/
static USHORT GetDemuxGroupNumber(DEVICE_NO demux_no)
{
    return (filter_control.demux_control[demux_no].demux_group_no);
}

/*******************************************************************************
 *
 *  Function Name : GetNumberOfFreeFilters of the given demux_group_no
 *  Description   : Get Demux Group Number
 *
 ******************************************************************************/
static USHORT GetNumberOfFreeFilters(USHORT demux_group_no)
{
   return( filter_control.demux_group_filter[demux_group_no].dmx_grp_total_section_filters - 
                   filter_control.demux_group_filter[demux_group_no].dmx_grp_allocated_section_filters);
}


/*******************************************************************************
 *
 *  Function Name : AllocateResource
 *  Description   : Allocate a filter to acquiret the subtable given as
 *        parameter.
 *
 *  Parameters  :
 *        SUB_TABLE *sub_table
 *        SCH_PRIORITY priority
 *  Changes     : filter_control
 *  Returns     :
 *        RESOURCE_AVAILABLE: if there are resources available in the demux used by
 *            that xconnection.
 *        RESOURCE_UNAVAILABLE: no resources available in that demux.
 *
 ******************************************************************************/
static STATUS AllocateResource(SUB_TABLE *sub_table, SCH_PRIORITY priority)
{
    int x;
    USHORT demux_group_no         = 0;
    USHORT demux_grp_free_filters = 0;
    SUB_TABLE_PARAMS sub_table_params = {0};
    FILTER_ALLOCATION *alloc_ptr;
    FILTER_ALLOCATION *alloc_slot = NULL;
    BOOLEAN unresolvable_allocation_conflict = FALSE;
    DEVICE_NO demux_no = GetDemuxDeviceNum((*sub_table->class->GetXconnection)(sub_table));
#ifdef ENABLE_DEMUX_SHARING
    ACQUISITION_PARAMETERS acquisition_params;
#endif
    ACQUISITION_PARAMETERS sub_table_acquisition_params;
    USHORT timeout;
    USHORT sub_table_pid = INVALID_PID;

#ifdef ENABLE_DEMUX_SHARING
    (void)memset(&acquisition_params, 0, sizeof(ACQUISITION_PARAMETERS));
#endif /* ENABLE_DEMUX_SHARING */

    (void)memset(&sub_table_acquisition_params, 0, sizeof(ACQUISITION_PARAMETERS));
    
    if (STATUS_SET (sub_table->status, ST_NO_SI_ACQUIRE))
    {
        (*sub_table->class->AllocationState)(sub_table, ALLOCATION_SUSPENDED);
        return (RESOURCE_AVAILABLE);
    }

    (*sub_table->class->SubTableParams)(sub_table, &sub_table_params);
    (*sub_table->class->AcquisitionParams)(sub_table,
                                           &sub_table_acquisition_params,
                                           &timeout);

    alloc_ptr = filter_control.demux_control[demux_no].allocation;

    if(sub_table_acquisition_params.type == ACQUISITION_PARAMS_TYPE_ACQ_PARAMS)
    {
        sub_table_pid = sub_table_acquisition_params.params.acq_params.pid;
    }
#ifdef CDI
    else
    {
        sub_table_pid = sub_table_acquisition_params.params.sec_filt.pid;
    }
#endif

    for(x = 0; x < filter_control.demux_control[demux_no].section_filters; x++, alloc_ptr++)
    {
        if(alloc_ptr->allocated && AcquisitionConflict(&sub_table_params, &alloc_ptr->sub_table_params, sub_table_pid, alloc_ptr->pid))
        {
            alloc_ptr->conflict = TRUE;
            if(alloc_ptr->priority >= priority)
            {
#ifdef ENABLE_DEMUX_SHARING
                 /* CR1273069 - Demux sharing support.
                      Issue faced - when DEMUX was shared for RECORD xconnection,
                      the PMT was not getting requested.
                      Reason : PMT table monitoring for LIVE was happening at SYSTEM Priority and
                      request for PMT for RECORD also is at SYSTEM Priority.
                      When we check for conflict here, the priorities are same and confilt is set to  TRUE and
                      exits from this function without requesting for PMT. As a result, RECORD was not happening.
                      Solution: If there is a conflict and the priorties are equal and previous request (LIVE)
                      is for version monitoring then we set the conflict to TRUE but its resolvable so that we
                      suspend the request (monitoring one) and schedule the request for  PMT of RECORD.
                      */
                if(alloc_ptr->priority == priority)
                {

                    (*alloc_ptr->sub_table->class->AcquisitionParams)(alloc_ptr->sub_table,
                                                                 &acquisition_params,
                                                                 &alloc_ptr->timeout);
                    if ((sub_table_acquisition_params.type == ACQUISITION_PARAMS_TYPE_ACQ_PARAMS) &&
                        (acquisition_params.type == ACQUISITION_PARAMS_TYPE_ACQ_PARAMS) &&
                        ((acquisition_params.params.acq_params.acquisition_mask == ACQUIRE_SUB_TABLE_VERSION_NEGATIVE ||
                        acquisition_params.params.acq_params.acquisition_mask == ACQUIRE_SUB_TABLE_VERSION) &&
                        ((sub_table_acquisition_params.params.acq_params.acquisition_mask == ACQUIRE_SUB_TABLE) ||
                        (sub_table_acquisition_params.params.acq_params.acquisition_mask == ACQUIRE_SECTIONS))))
                    {
                        unresolvable_allocation_conflict = FALSE;
                    }
                    else
                    {
                        unresolvable_allocation_conflict = TRUE;
                        break;
                    }
                }
                else
#endif
                {
                    unresolvable_allocation_conflict = TRUE;
                    break;
                }
            }
        }
        else
        {
            alloc_ptr->conflict = FALSE;
        }
    }

    if(!unresolvable_allocation_conflict)
    {
        alloc_ptr = filter_control.demux_control[demux_no].allocation;
        for(x = 0; x < filter_control.demux_control[demux_no].section_filters; x++, alloc_ptr++)
        {
            if(alloc_ptr->conflict)
            {
                (*alloc_ptr->sub_table->class->AllocationState)(alloc_ptr->sub_table, ALLOCATION_SUSPENDED);
                ResetAllocation(alloc_ptr);
            }
        }
        alloc_ptr = filter_control.demux_control[demux_no].allocation;
        
        /* CQ1485278 Extarct demux group no for the specified demux and thre free filters in that demux group */
        demux_group_no         = GetDemuxGroupNumber(demux_no);
        demux_grp_free_filters = GetNumberOfFreeFilters(demux_group_no);
        
        /* CQ1485278  First loop through all the filters in the specified demux to find out a free slot*/
        for(x = 0; x < filter_control.demux_control[demux_no].section_filters; x++, alloc_ptr++)
        {
            if(!alloc_ptr->allocated)
            {
                /* Free Slot Available */
                alloc_slot = alloc_ptr;
                break;
            }
        }
        /* No Free Slot Available */
        if (alloc_slot == NULL)
        {   
            /*  Maximum number of filters of this demux are already allocated, check whether we can free
                       *  low priority filter in the specified demux.
                       */
            alloc_slot = FindAndFreeSectionFilter(demux_group_no, demux_no, demux_no + 1, priority);
        } 
        else if (demux_grp_free_filters == 0) /* alloc_slot != NULL still we don't have free filters*/
        {
            /* Free slot available but Allocated section filters are >= number of section filters in demux group */
            /* Try to free section filter of low priority across all the demuxes belongs to specified demux group */
            (void)FindAndFreeSectionFilter(demux_group_no, 0, XC_MAX_NUM_DEMUXES, priority);
        }

        /* If we are getting an alloc_slot and have free filters we can grant the allocation request */
        demux_grp_free_filters = GetNumberOfFreeFilters(demux_group_no);
        if ( (alloc_slot != NULL) && (demux_grp_free_filters > 0) )
        {
            (*sub_table->class->AllocationState)(sub_table, ALLOCATION_GRANTED);
            SetAllocation(alloc_slot, sub_table, priority, &sub_table_params);
        }
        else
        {
            (*sub_table->class->AllocationState)(sub_table, ALLOCATION_SUSPENDED);
        }
            
    }
    else
    {
        (*sub_table->class->AllocationState)(sub_table, ALLOCATION_SUSPENDED);
    }

    /* Find the free filters at this stage as we just processed the new allocation request also. 
         * If we are not getting any free filters in the demux group even if unallocated filter count in the demux is not zero 
         * we will treat it as RESOURCE_UNAVAILABLE This will avoid unnecessary loopings for the lower priority pending requests
         */
    demux_grp_free_filters = GetNumberOfFreeFilters(demux_group_no);
    if(filter_control.demux_control[demux_no].unallocated_count != 0 && (demux_grp_free_filters > 0))
    {
        return (RESOURCE_AVAILABLE);
    }
    else
    {
        return (RESOURCE_UNAVAILABLE);
    }
}

/*******************************************************************************
 *
 *  Function Name : FindAndFreeSectionFilter
 *  Description      : Find a low priority section filter to free
 *
 *  Parameters  :
 *        UBYTE demux_group_no - Demux group which we are searching to free the filter
 *        UBYTE search_start_demux_no -Demux where to start the search to free filter
 *        UBYTE search_count - No: of demuxes to be searched to free the filter.
 *  Returns     :
 *        FILTER_ALLOCATION* -Filter Alloc Ptr where we find the free filter
 *
 ******************************************************************************/
static FILTER_ALLOCATION* FindAndFreeSectionFilter(USHORT demux_group_no, DEVICE_NO search_start_demux_no, ULONG search_count, SCH_PRIORITY priority)
{
    UBYTE x;
    FILTER_ALLOCATION *alloc_ptr  = NULL;
    FILTER_ALLOCATION *alloc_slot = NULL;
    ULONG demux_idx               = 0;

    for (demux_idx = search_start_demux_no; demux_idx < search_count; demux_idx++)
    {
        /* Check whether Demux belongs to same demux group */
        if (demux_group_no == filter_control.demux_control[demux_idx].demux_group_no)
        {
            alloc_ptr = filter_control.demux_control[demux_idx].allocation;
                    
            for(x = 0; x < filter_control.demux_control[demux_idx].section_filters; x++, alloc_ptr++)
            {
                
                if((alloc_ptr->allocated) && (alloc_ptr->priority < priority))
                {
                    if(alloc_slot != NULL)
                    {
                        if(alloc_slot->priority > alloc_ptr->priority)
                        {
                            alloc_slot = alloc_ptr;
                        }
                        else if((alloc_slot->priority == alloc_ptr->priority) &&
                                AllocationMoreRecent(alloc_ptr, alloc_slot))
                        {
                            alloc_slot = alloc_ptr;
                        }
                    }
                    else
                    {
                        alloc_slot = alloc_ptr;
                    }
                }
            }
        }
    }
    
    if (alloc_slot != NULL)
    {
        if(alloc_slot->allocated)
        {
            (*alloc_slot->sub_table->class->AllocationState)(alloc_slot->sub_table, ALLOCATION_SUSPENDED);
            ResetAllocation(alloc_slot);
        }
    }
    
    return (alloc_slot);
}

/*******************************************************************************
 *
 *  Function Name : AcquisitionConflict
 *  Description   : Check if the two tables given have the same acquisition
 *                  parameters.
 *
 *  Parameters  :
 *        SUB_TABLE_PARAMS *params_1
 *        SUB_TABLE_PARAMS *params_2
 *        USHORT pid_1
 *        USHORT pid_2
 *  Changes     : None.
 *  Returns     :
 *        TRUE
 *        FALSE
 *
 ******************************************************************************/
static BOOLEAN AcquisitionConflict(SUB_TABLE_PARAMS *params_1, SUB_TABLE_PARAMS *params_2, USHORT pid_1, USHORT pid_2)
{
   /*
     * CQ 01726879
     * If both MHSI and EPG Ads are enabled,
     * Scheduling for Application Container for MHSI and EPG Ads can have same subtable params, but
     * pid will be different.
     */

    if(pid_1 == pid_2)
    {
        if (params_1->table_id == params_2->table_id)
        {
            if(params_1->sub_table_id_mask == params_2->sub_table_id_mask)
            {
    /*CQ 897288*/
    /*Since fallthrough intentional in the switch , we can supress PCLint with -e616*/

    /*lint -e616 -e825*/
                switch(params_1->sub_table_id_mask)
                {
                    case EXTENSIONS_123:
                        if (params_1->table_id_extension_3 != params_2->table_id_extension_3)
                        {
                            break;
                        }
                    case EXTENSIONS_12:
                        if (params_1->table_id_extension_2 != params_2->table_id_extension_2)
                        {
                            break;
                        }
                    case EXTENSIONS_1:
                        if (params_1->table_id_extension_1 != params_2->table_id_extension_1)
                        {
                            break;
                        }
                    case EXTENSIONS_NONE:
                        return (TRUE);
                    default:
                        break;
                }
    /*lint +e616 +e825*/
            }
        }
    }
    return (FALSE);
}


/*******************************************************************************
 *
 *  Function Name : AllocationMoreRecent
 *  Description   : Check which of the two given allocations has been done
 *                  before.
 *
 *  Parameters  :
 *        FILTER_ALLOCATION *alloc_1_ptr
 *        FILTER_ALLOCATION *alloc_2_ptr
 *  Changes     : None.
 *  Returns     :
 *        TRUE
 *        FALSE
 *
 ******************************************************************************/
static BOOLEAN AllocationMoreRecent(FILTER_ALLOCATION *alloc_1_ptr, FILTER_ALLOCATION *alloc_2_ptr)
{
      if((alloc_1_ptr->acquisition_event_qualifier < alloc_2_ptr->acquisition_event_qualifier) &&
          ((alloc_2_ptr->acquisition_event_qualifier - alloc_1_ptr->acquisition_event_qualifier) > 0x8000))
      {
          return (TRUE);
      }

    if((alloc_1_ptr->acquisition_event_qualifier > alloc_2_ptr->acquisition_event_qualifier) &&
        ((alloc_1_ptr->acquisition_event_qualifier - alloc_2_ptr->acquisition_event_qualifier) < 0x8000))
      {
          return (TRUE);
      }

    return (FALSE);
}


/*******************************************************************************
 *
 *  Function Name : SetAllocation
 *  Description   : Request to the drivers the acquisition of a subtable.
 *
 *  Parameters  :
 *        FILTER_ALLOCATION *allocation,
 *        SUB_TABLE *sub_table,
 *        SCH_PRIORITY priority,
 *        SUB_TABLE_PARAMS *sub_table_params
 *  Changes     : filter_control
 *  Returns     : None.
 *
 ******************************************************************************/
static void SetAllocation(FILTER_ALLOCATION *allocation,
              SUB_TABLE *sub_table,
              SCH_PRIORITY priority,
              SUB_TABLE_PARAMS *sub_table_params)
{
    ACQUISITION_PARAMETERS acq_params;
    HDI_STATUS status = NOT_OK;
    USHORT demux_group_no = 0;
    XCONNECTION xconnection = (*sub_table->class->GetXconnection)(sub_table);
    STATUS ts_status = 0;
    /* ULive01494568 */
    (void)GetXconnectionTSStreamingStatus (xconnection, &ts_status);

    (void)memset(&acq_params, 0x00,sizeof(ACQUISITION_PARAMETERS));

    allocation->priority = priority;
    allocation->sub_table = sub_table;
    allocation->sub_table_params = *sub_table_params;
    allocation->allocated = TRUE;
    allocation->device_no = GetDemuxDeviceNum(xconnection);

    (*sub_table->class->AcquisitionParams)(sub_table, &acq_params, &allocation->timeout);

    if (acq_params.type == ACQUISITION_PARAMS_TYPE_ACQ_PARAMS)
    {
        allocation->pid = acq_params.params.acq_params.pid;
    }
#ifdef CDI
    else
    {
        allocation->pid = acq_params.params.sec_filt.pid;
    }
#endif

    if (acq_params.type == ACQUISITION_PARAMS_TYPE_ACQ_PARAMS
        && acq_params.params.acq_params.acquisition_mask == ACQUIRE_SUB_TABLE_VERSION_NEGATIVE)
    {
        if (filter_control.demux_control[allocation->device_no].negative_filtering_supported != TRUE)
        {
                acq_params.params.acq_params.acquisition_mask = ACQUIRE_SUB_TABLE_VERSION;
        }
        else
        {
            /* For Negative Filtering */
            allocation->timeout = AWD_INFINITE_TIMEOUT;

            NEG_FILT_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE, "SetAllocation",
                "Timer set with timeout AWD_INFINITE_TIMEOUT for DeviceNo:%d PID:%d type:%d acquisition_mask:%d ",
                             allocation->device_no, acq_params.params.acq_params.pid,
                         ((TABLE*)(sub_table->parent))->type,
                             acq_params.params.acq_params.acquisition_mask));
        }
    }

    /* The follow through in the switch statement below is intentional.*/
/*CQ 897288*/
/*Since fallthrough intentional in the switch , we can supress PCLint with -e616*/

/*lint -e616*/
    /* ULive01494568 */
    switch (ts_status)
    {
        case TS_ACTIVE:
            allocation->timeout_event_qualifier = filter_control.next_event_qualifier++;
            (*allocation_watchdog.SetTimeout)(allocation->timeout, allocation->timeout_event_qualifier,
                        allocation, &allocation->timeout_tag);


        case TS_INACTIVE:
#ifdef EITSC_FAST_LOAD_SECTION_DEBUG
            if(((sub_table_params->table_id >= TID_EIT_SC_DAYS_0_3_ACTUAL) &&
                (sub_table_params->table_id <= TID_EIT_SC_DAYS_0_3_OTHER)) ||
                ((sub_table_params->table_id >= TID_EIT_SC_DAYS_4_7_ACTUAL) &&
                (sub_table_params->table_id <= TID_EIT_SC_DAYS_4_7_OTHER)))
            {
                if (sec_acq_index < DBG_LIST_SIZE)
                {
                    sec_acq_time[sec_acq_index].action = 0;
                    sec_acq_time[sec_acq_index].acquisition_time = OSTimeGet();
                    sec_acq_time[sec_acq_index].table_id = sub_table_params->table_id;
                    sec_acq_time[sec_acq_index].svcId = sub_table->table_id_extension_1;
                    sec_acq_time[sec_acq_index].ts_id= sub_table->table_id_extension_2;
                    sec_acq_time[sec_acq_index].network_id = sub_table->table_id_extension_3;
                    sec_acq_time[sec_acq_index].sec_count_day_0_3= 0;
                    sec_acq_time[sec_acq_index].sec_count_day_4_7= 0;
                    sec_acq_index++;
                }
            }
#endif
            allocation->acquisition_event_qualifier = filter_control.next_event_qualifier++;
            if (sub_table_params->table_id == FIRST_FECM_TABLE_ID)
            {
                PSI_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"SetAllocation",
                    "First FECM Request is in xconn %u",xconnection));
            }

            if (acq_params.type == ACQUISITION_PARAMS_TYPE_ACQ_PARAMS)
            {
                status = RequestSectionAcquisition(allocation->device_no,
                                                                        xconnection,
                                                                        sub_table_params,
                                                                        &acq_params.params.acq_params,
                                                                        allocation->acquisition_event_qualifier,
                                                                        allocation,
                                                                        &allocation->acquisition_tag);
            }
#ifdef CDI
            else
            {
                status = HDISHIM_RequestSectionAcquisitionXt(allocation->device_no,
                                                                                    xconnection,
                                                                                    &acq_params.params.sec_filt,
                                                                                    allocation->acquisition_event_qualifier,
                                                                                    allocation,
                                                                                    &allocation->acquisition_tag);
            }
#endif /* #ifdef CDI */

            if (status != OK)
            {
                     /* CQ469032: [DBS]Tag is filled with filter details allocated for the section acquisition.
                                            At rare times, when the HDI call fails, tag is not allocated and it contains the previous
                                            tag value; which may lead to issues like audio glitches. So, if HDI call fails, tag is nullified. */

                     /* CQ 1153157  */
                     /* We should not consider NULL as invalid acquistion tag, because it is treated as valid acquistion tag in SHIM 2.0
                          Because of this when HDIRequestSectionAcquisitionXt fails we are resetting acq tag as NULL but allocated flag in allocation structure still holds\
                              the value TRUE, so while cancelling the section acquistion we will check allocated flag and cancelling the acq tag with 0, which is allocated
                          for some other demux which crashed in SHIM PollSectionFilter()
                          Solution : WE should treat 0xFFFFFFFF as invalid acq tag and we should not call HDICancelSectionAcquisitionXt() for this tag at any time */

                     allocation->acquisition_tag = (void *)INVALID_SF_ACQUISTION_TAG;

                    PSI_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"SetAllocation", "T-err: x=%d T%d S=%d",
                        (*sub_table->class->GetXconnection)(sub_table) ,allocation->sub_table->parent->type,status));

                    if (sub_table_params->table_id == FIRST_FECM_TABLE_ID)
                    {
                        PSI_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"SetAllocation",
                            "First FECM Request is in xconn %u, Filter request failed",xconnection));
                    }
            }

            break;
        default:
            break;
    }
/*lint +e616*/

    filter_control.demux_control[allocation->device_no].unallocated_count--;
    /* Get Demux Group Number */
    demux_group_no = GetDemuxGroupNumber(allocation->device_no);
    /* Update allocated section filter count */
    filter_control.demux_group_filter[demux_group_no].dmx_grp_allocated_section_filters++;

}

/*******************************************************************************
 *
 *  Function Name : ResetAllocation
 *  Description   : Cancel the acquisition of a subtable (to drivers).
 *
 *  Parameters  : FILTER_ALLOCATION *allocation
 *  Changes     : filter_control
 *  Returns     : None.
 *
 ******************************************************************************/
static void ResetAllocation(FILTER_ALLOCATION *allocation)
{
    HDI_STATUS status;
    USHORT demux_group_no = 0;
    /* ULive01494568 */
    XCONNECTION xconnection = (*allocation->sub_table->class->GetXconnection)(allocation->sub_table);
    STATUS ts_status = 0;

    (void)GetXconnectionTSStreamingStatus (xconnection, &ts_status);

    allocation->sub_table = NULL;
    allocation->allocated = FALSE;
    allocation->pid = INVALID_PID;

    /* The follow through in the switch statement below is intentional.*/
/*CQ 897288*/
/*Since fallthrough intentional in the switch , we can supress PCLint with -e616*/

/*lint -e616*/
    /* ULive01494568 */
    switch (ts_status)
    {
        case TS_ACTIVE:
            (*allocation_watchdog.ResetTimeout)(allocation->timeout_tag);
            allocation->timeout_event_qualifier = filter_control.next_event_qualifier++;

        case TS_INACTIVE:

            /* CQ 1153157  */
            /* We should not consider NULL as invalid acquistion tag, because it is treated as valid acquistion tag in SHIM 2.0
            Because of this when HDIRequestSectionAcquisitionXt fails we are resetting acq tag as NULL but allocated flag in allocation structure still holds\
            the value TRUE, so while cancelling the section acquistion we will check allocated flag and cancelling the acq tag with 0, which is allocated
            for some other demux which crashed in SHIM PollSectionFilter()
            Solution : WE should treat 0xFFFFFFFF as invalid acq tag and we should not call HDICancelSectionAcquisitionXt() for this tag at any time */

            if(allocation->acquisition_tag != (void *)INVALID_SF_ACQUISTION_TAG)
            {
                if((status = HDICancelSectionAcquisitionXt(allocation->device_no, allocation->acquisition_tag)) != OK)
                {
                    PSI_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ResetAllocation", "C-err: D=%d S=%d", allocation->device_no , status));
                }
                /* CQ469032: [DBS]Tag pertaining to particular filter needs to be nullified on cancelling the section
                            acquisition request.  Here the tag is nullified as a safety check. */
                allocation->acquisition_tag = (void *)INVALID_SF_ACQUISTION_TAG;
            }

            allocation->acquisition_event_qualifier = filter_control.next_event_qualifier++;

            break;

        default:
            break;
    }
/*lint +e616*/

    filter_control.demux_control[allocation->device_no].unallocated_count++;
    /* Get Demux Group Number */
    demux_group_no = GetDemuxGroupNumber(allocation->device_no);
    /* Update allocated section filter count */
    filter_control.demux_group_filter[demux_group_no].dmx_grp_allocated_section_filters--;

}


/*******************************************************************************
 *
 *  Function Name : NewTransportStreamStatus
 *  Description   : Update section filters when TS status change.
 *
 *  Parameters  : STATUS ts_status, XCONNECTION xconnection
 *  Changes     : filter_control
 *  Returns     : None.
 *
 ******************************************************************************/
static void NewTransportStreamStatus(STATUS ts_status, XCONNECTION xconnection)
{
    int x;
    FILTER_ALLOCATION *alloc_ptr;
    ACQUISITION_PARAMETERS acq_params;
    DEVICE_NO demux_num = GetDemuxDeviceNum(xconnection);
    /*CQ 897288*/
    HDI_STATUS status = NOT_OK;
    /* ULive01494568 */
    STATUS prev_ts_status = 0;

    (void)memset(&acq_params, 0x00, sizeof(ACQUISITION_PARAMETERS));

    (void)GetXconnectionTSStreamingStatus (xconnection, &prev_ts_status);

    if (prev_ts_status != ts_status)
    {
        alloc_ptr = filter_control.demux_control[demux_num].allocation;
        if(ts_status == TS_ACTIVE)     /* going to ts active */
        {
            for(x = 0; x < filter_control.demux_control[demux_num].section_filters; x++, alloc_ptr++)
            {
                if(alloc_ptr->allocated)
                {
                    /* ULive01494565 */
#ifdef ENABLE_DEMUX_SHARING
                    if ((*alloc_ptr->sub_table->class->GetXconnection)(alloc_ptr->sub_table) == xconnection)                
#endif /* ENABLE_DEMUX_SHARING */
                    {
                        (*alloc_ptr->sub_table->class->SubTableParams)(alloc_ptr->sub_table, &alloc_ptr->sub_table_params);
                        (*alloc_ptr->sub_table->class->AcquisitionParams)(alloc_ptr->sub_table,
                                                                &acq_params,
                                                                &alloc_ptr->timeout);

                        if (acq_params.type == ACQUISITION_PARAMS_TYPE_ACQ_PARAMS
                            && acq_params.params.acq_params.acquisition_mask == ACQUIRE_SUB_TABLE_VERSION_NEGATIVE)
                        {
                            if (filter_control.demux_control[demux_num].negative_filtering_supported != TRUE)
                            {
                                acq_params.params.acq_params.acquisition_mask = ACQUIRE_SUB_TABLE_VERSION;
                            }
                            else
                            {
                                /* For Negative Filtering */
                                alloc_ptr->timeout = AWD_INFINITE_TIMEOUT;
    
                                NEG_FILT_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE, "NewTransportStreamStatus",
                                                            "Timer set with timeout AWD_INFINITE_TIMEOUT for DeviceNo:%d PID:%d type:%d acquisition_mask:%d",
                                                            demux_num, acq_params.params.acq_params.pid,
                                                            ((TABLE*)(alloc_ptr->sub_table->parent))->type,
                                                            acq_params.params.acq_params.acquisition_mask));
    
                            }
                        }

                        /* The follow through in the switch statement below is intentional.*/
                        /*CQ 897288*/
                        /*Since fallthrough intentional in the switch , we can supress PCLint with -e616*/

/*lint -e616*/
                        /* ULive01494568 */
                        switch (prev_ts_status)
                        {
                            case TS_TUNING:   /* from ts tuning */
                                alloc_ptr->acquisition_event_qualifier = filter_control.next_event_qualifier++;
        
#ifdef EITSC_FAST_LOAD
                                if (alloc_ptr->sub_table != NULL)
                                {
                                    if(((alloc_ptr->sub_table_params.table_id >= TID_EIT_SC_DAYS_0_3_ACTUAL) &&
                                        (alloc_ptr->sub_table_params.table_id <= TID_EIT_SC_DAYS_0_3_OTHER)) ||
                                        ((alloc_ptr->sub_table_params.table_id >= TID_EIT_SC_DAYS_4_7_ACTUAL) &&
                                        (alloc_ptr->sub_table_params.table_id <= TID_EIT_SC_DAYS_4_7_OTHER)))
                                    {
        
#ifdef EITSC_FAST_LOAD_SECTION_DEBUG
                                        if (sec_acq_index < DBG_LIST_SIZE)
                                        {
                                            sec_acq_time[sec_acq_index].action = 4;
                                            sec_acq_time[sec_acq_index].acquisition_time = OSTimeGet();
                                            sec_acq_time[sec_acq_index].table_id = alloc_ptr->sub_table_params.table_id;
                                            sec_acq_time[sec_acq_index].svcId = alloc_ptr->sub_table->table_id_extension_1;
                                            sec_acq_time[sec_acq_index].ts_id= alloc_ptr->sub_table->table_id_extension_2;
                                            sec_acq_time[sec_acq_index].network_id = alloc_ptr->sub_table->table_id_extension_3;
                                            sec_acq_time[sec_acq_index].sec_count_day_0_3 = 0;
                                            sec_acq_time[sec_acq_index].sec_count_day_4_7 = 0;
                                            sec_acq_index++;
                                        }
#endif      
        
                                        EIT_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"Filtctl TS_ACTIVE NewTransportStreamStatus", "xconn=%d Table_Type%d TID=0x%x SID=%d device_no=%d",
                                            (*alloc_ptr->sub_table->class->GetXconnection)(alloc_ptr->sub_table) ,
                                            alloc_ptr->sub_table->parent->type,
                                            alloc_ptr->sub_table_params.table_id,
                                            alloc_ptr->sub_table_params.table_id_extension_1,alloc_ptr->device_no));
        
        
                                    }
                                }
        
#endif      
                                if (alloc_ptr->sub_table_params.table_id == FIRST_FECM_TABLE_ID)
                                {
                                    PSI_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"NewTransportStreamStatus",
                                        "First FECM Request is in xconn %u", xconnection));
                                }

        
                                if (acq_params.type == ACQUISITION_PARAMS_TYPE_ACQ_PARAMS)
                                {
                                    status = RequestSectionAcquisition(alloc_ptr->device_no,
                                                                                            xconnection,
                                                                                            &alloc_ptr->sub_table_params,
                                                                                            &acq_params.params.acq_params,
                                                                                            alloc_ptr->acquisition_event_qualifier,
                                                                                            alloc_ptr,
                                                                                            &alloc_ptr->acquisition_tag);
                                }
#ifdef CDI      
                                else
                                {
                                    status = HDISHIM_RequestSectionAcquisitionXt(alloc_ptr->device_no,
                                                                xconnection,
                                                                &acq_params.params.sec_filt,
                                                                alloc_ptr->acquisition_event_qualifier,
                                                                alloc_ptr,
                                                                &alloc_ptr->acquisition_tag);
                                }
#endif /* #ifdef CDI */
        
                                if (status != OK)
                                {
                                    /* CQ469032: [DBS]Tag is filled with filter details allocated for the section acquisition.
                                                                At rare times, when the HDI call fails, tag is not allocated and it contains the previous
                                                                tag value; which may lead to issues like audio glitches. So, if HDI call fails, tag is nullified. */
        
                                    /* CQ 1153157  */
                                    /* We should not consider NULL as invalid acquistion tag, because it is treated as valid acquistion tag in SHIM 2.0
                                        Because of this when HDIRequestSectionAcquisitionXt fails we are resetting acq tag as NULL but allocated flag in allocation structure still holds\
                                        the value TRUE, so while cancelling the section acquistion we will check allocated flag and cancelling the acq tag with 0, which is allocated
                                        for some other demux which crashed in SHIM PollSectionFilter()
                                        Solution : WE should treat 0xFFFFFFFF as invalid acq tag and we should not call HDICancelSectionAcquisitionXt() for this tag at any time */
        
                                    alloc_ptr->acquisition_tag = (void *)INVALID_SF_ACQUISTION_TAG;
        
                                    PSI_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"NewTransportStreamStatus", "ACTIVE T-err: x=%d T%d S=%d",
                                        (*alloc_ptr->sub_table->class->GetXconnection)(alloc_ptr->sub_table) ,
                                        alloc_ptr->sub_table->parent->type,
                                        status));
                                    if (alloc_ptr->sub_table_params.table_id == FIRST_FECM_TABLE_ID)
                                    {
                                        PSI_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"NewTransportStreamStatus",
                                            "First FECM Request is in xconn %u , Filter request failed", xconnection));
                                    }
                                }
        
        
                            case TS_INACTIVE:   /* from ts inactive */
                                alloc_ptr->timeout_event_qualifier = filter_control.next_event_qualifier++;
                                (*allocation_watchdog.SetTimeout)(alloc_ptr->timeout,
                                                        alloc_ptr->timeout_event_qualifier,
                                                        alloc_ptr,
                                                        &alloc_ptr->timeout_tag);
                                break;
        
                            default:
                                    break;
                        }
/*lint +e616*/                  
                    }
                }
            }

            /* ULive01494568 */
            (void)SetXconnectiontTSStreamingStatus (xconnection, ts_status);
        }

        else if(ts_status == TS_TUNING)  /* going to ts tuning */
        {
            for(x = 0; x < filter_control.demux_control[demux_num].section_filters; x++, alloc_ptr++)
            {
                if(alloc_ptr->allocated)   /* params may change due to change of ts */
                {
                    /* ULive01494565 */
#ifdef ENABLE_DEMUX_SHARING
                    if ((*alloc_ptr->sub_table->class->GetXconnection)(alloc_ptr->sub_table) == xconnection)  
#endif /* ENABLE_DEMUX_SHARING */
                    {
                        (*alloc_ptr->sub_table->class->SubTableParams)(alloc_ptr->sub_table, &alloc_ptr->sub_table_params);

                        /* The follow through in the switch statement below is intentional.*/
                        /*CQ 897288*/
                        /*Since fallthrough intentional in the switch , we can supress PCLint with -e616*/

/*lint -e616*/
                        /* ULive01494568 */
                        switch (prev_ts_status)
                        {
                            case TS_ACTIVE:   /* from ts active */
                                (*allocation_watchdog.ResetTimeout)(alloc_ptr->timeout_tag);
                                alloc_ptr->timeout_event_qualifier = filter_control.next_event_qualifier++;
    
                            case TS_INACTIVE:   /* from ts inactive */
    
                                /* CQ 1153157  */
                                /* We should not consider NULL as invalid acquistion tag, because it is treated as valid acquistion tag in SHIM 2.0
                                Because of this when HDIRequestSectionAcquisitionXt fails we are resetting acq tag as NULL but allocated flag in allocation structure still holds\
                                the value TRUE, so while cancelling the section acquistion we will check allocated flag and cancelling the acq tag with 0, which is allocated
                                for some other demux which crashed in SHIM PollSectionFilter()
                                Solution : WE should treat 0xFFFFFFFF as invalid acq tag and we should not call HDICancelSectionAcquisitionXt() for this tag at any time */
    
                                if(alloc_ptr->acquisition_tag != (void *)INVALID_SF_ACQUISTION_TAG)
                                {
                                    if((status = HDICancelSectionAcquisitionXt(alloc_ptr->device_no,
                                                            alloc_ptr->acquisition_tag)) != OK)
                                    {
                                        PSI_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"NewTransportStreamStatus", "C-err: D=%d S=%d",alloc_ptr->device_no, status));
                                    }
                                    /* CQ469032: [DBS]Tag pertaining to particular filter needs to be nullified on cancelling the section
                                                            acquisition request.  Here the tag is nullified as a safety check. */
                                    alloc_ptr->acquisition_tag = (void *)INVALID_SF_ACQUISTION_TAG;
                                }
    
                                alloc_ptr->acquisition_event_qualifier = filter_control.next_event_qualifier++;
                                break;
    
                            default:
                                break;
                        }
/*lint +e616*/
                    }
                }
            }

            /* ULive01494568 */
            (void)SetXconnectiontTSStreamingStatus (xconnection, ts_status);
        }

        else if(ts_status == TS_INACTIVE)  /* going to ts inactive */
        {
            for(x = 0; x < filter_control.demux_control[demux_num].section_filters; x++, alloc_ptr++)
            {
                if(alloc_ptr->allocated)
                {
                    /* ULive01494565 */
#ifdef ENABLE_DEMUX_SHARING
                    if ((*alloc_ptr->sub_table->class->GetXconnection)(alloc_ptr->sub_table) == xconnection)  
#endif /* ENABLE_DEMUX_SHARING */
                    {
                        (*alloc_ptr->sub_table->class->SubTableParams)(alloc_ptr->sub_table, &alloc_ptr->sub_table_params);
                        (*alloc_ptr->sub_table->class->AcquisitionParams)(alloc_ptr->sub_table,
                                                                            &acq_params,
                                        &alloc_ptr->timeout);
                        /* ULive01494568 */
                        switch (prev_ts_status)
                        {
                            case TS_TUNING:   /* lost ts active event */
                                alloc_ptr->acquisition_event_qualifier = filter_control.next_event_qualifier++;
#ifdef EITSC_FAST_LOAD_DEBUG
                                if (alloc_ptr->sub_table != NULL)
                                {
                                    if(((alloc_ptr->sub_table_params.table_id >= TID_EIT_SC_DAYS_0_3_ACTUAL) &&
                                        (alloc_ptr->sub_table_params.table_id <= TID_EIT_SC_DAYS_0_3_OTHER)) ||
                                        ((alloc_ptr->sub_table_params.table_id >= TID_EIT_SC_DAYS_4_7_ACTUAL) &&
                                        (alloc_ptr->sub_table_params.table_id <= TID_EIT_SC_DAYS_4_7_OTHER)))
                                    {
                                        EIT_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"NewTransportStreamStatus", "x=%d T%d TID=0x%x SID=%d Filter=%d",
                                            (*alloc_ptr->sub_table->class->GetXconnection)(alloc_ptr->sub_table) ,
                                            alloc_ptr->sub_table->parent->type,
                                            alloc_ptr->sub_table_params.table_id,
                                            alloc_ptr->sub_table_params.table_id_extension_1,alloc_ptr->device_no));
                                    }
                                }
    
#endif  
                                if (alloc_ptr->sub_table_params.table_id == FIRST_FECM_TABLE_ID)
                                {
                                    PSI_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"NewTransportStreamStatus",
                                        "First FECM Request is in xconn %u", xconnection));
                                }

                                if (acq_params.type == ACQUISITION_PARAMS_TYPE_ACQ_PARAMS)
                                {
                                    status = RequestSectionAcquisition(alloc_ptr->device_no,
                                                                                            xconnection,
                                                                                            &alloc_ptr->sub_table_params,
                                                                                            &acq_params.params.acq_params,
                                                                                            alloc_ptr->acquisition_event_qualifier,
                                                                                            alloc_ptr,
                                                                                            &alloc_ptr->acquisition_tag);
                                }
#ifdef CDI  
                                else
                                {
                                    status = HDISHIM_RequestSectionAcquisitionXt(alloc_ptr->device_no,
                                                                                                        xconnection,
                                                                                                        &acq_params.params.sec_filt,
                                                                                                        alloc_ptr->acquisition_event_qualifier,
                                                                                                        alloc_ptr,
                                                                                                        &alloc_ptr->acquisition_tag);
                                }
#endif /* #ifdef CDI     */
                                if (status != OK)
                                {
                                    /* CQ469032: [DBS]Tag is filled with filter details allocated for the section acquisition.
                                                                At rare times, when the HDI call fails, tag is not allocated and it contains the previous
                                                                tag value; which may lead to issues like audio glitches. So, if HDI call fails, tag is nullified. */
    
                                    /* CQ 1153157  */
                                    /* We should not consider NULL as invalid acquistion tag, because it is treated as valid acquistion tag in SHIM 2.0
                                    Because of this when HDIRequestSectionAcquisitionXt fails we are resetting acq tag as NULL but allocated flag in allocation structure still holds\
                                    the value TRUE, so while cancelling the section acquistion we will check allocated flag and cancelling the acq tag with 0, which is allocated
                                    for some other demux which crashed in SHIM PollSectionFilter()
                                    Solution : WE should treat 0xFFFFFFFF as invalid acq tag and we should not call HDICancelSectionAcquisitionXt() for this tag at any time */
    
    
                                    alloc_ptr->acquisition_tag = (void *)INVALID_SF_ACQUISTION_TAG;
                                    PSI_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"NewTransportStreamStatus", "T-err: x=%d T%d S=%d",
                                    (*alloc_ptr->sub_table->class->GetXconnection)(alloc_ptr->sub_table) ,
                                    alloc_ptr->sub_table->parent->type,
                                    status));

                                    if (alloc_ptr->sub_table_params.table_id == FIRST_FECM_TABLE_ID)
                                    {
                                        PSI_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"NewTransportStreamStatus",
                                            "First FECM Request is in xconn %u, Filter request failed", xconnection));
                                    }
                                }
    
                                break;
    
                            case TS_ACTIVE:   /* from ts active */
                                    (*allocation_watchdog.ResetTimeout)(alloc_ptr->timeout_tag);
                                    alloc_ptr->timeout_event_qualifier = filter_control.next_event_qualifier++;
                                break;
    
                            default:
                                break;
                        }
                    }
                }
            }

            /* ULive01494568 */
            (void)SetXconnectiontTSStreamingStatus (xconnection, ts_status);
        }
    }
}


/*******************************************************************************
 *
 *  Function Name : SectionAcquired
 *  Description   : Check if arrived table was the last one requested and
 *                  notifies the proper table. Otherwise
 *                  it will be discarded without processing.
 *
 *  Parameters  : FILTER_ALLOCATION *allocation, USHORT event_qualifier,
 *                SECTION *section, XCONNECTION xconnection
 *  Changes     : table acquired structure
 *  Returns     : None.
 *
 ******************************************************************************/
static void SectionAcquired(FILTER_ALLOCATION *allocation, USHORT event_qualifier, SECTION *section, XCONNECTION xconnection)
{
    if((allocation->acquisition_event_qualifier == event_qualifier) && (section != NULL))
    {
        if(allocation->sub_table != NULL)
        {
#ifdef CORE_PSI_DBG
            UBYTE table_id = ((UBYTE *)section)[12];
            if (allocation->sub_table_params.table_id != table_id)
            {
                            PSI_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"SectionAcquired", "Table id incorrect %d", allocation->sub_table->parent->type));
            }
#endif
            (*allocation->sub_table->class->SectionAcquired)(allocation->sub_table, TRUE, section, xconnection);
        }
    }
    else
    {
        (void) FreeSectionBuffer(section);
    }
}


/*******************************************************************************
 *
 *  Function Name : SectionVersionUnchanged
 *  Description   : Notifies the proper table. Watchdog time out will be cleared.
 *
 *  Parameters  : FILTER_ALLOCATION *allocation,
 *                USHORT event_qualifier, XCONNECTION xconnection
 *  Changes     : table, WDT...
 *  Returns     : None.
 *
 ******************************************************************************/
static void SectionVersionUnchanged(FILTER_ALLOCATION *allocation, USHORT event_qualifier, XCONNECTION xconnection)
{
    if(allocation->acquisition_event_qualifier == event_qualifier)
    {
        if(allocation->sub_table != NULL)
        {
            (*allocation->sub_table->class->SectionAcquired)(allocation->sub_table, FALSE, NULL, xconnection);
        }
    }
}


/*******************************************************************************
 *
 *  Function Name : SectionMemoryUnavailable
 *  Description   : Notifies the table about the arrival but given a NULL
 *                  pointer because memory is unavailable.
 *
 *  Parameters  : FILTER_ALLOCATION *allocation,
 *                USHORT event_qualifier, XCONNECTION xconnection
 *  Changes     : table
 *  Returns     : None
 *
 ******************************************************************************/
static void SectionMemoryUnavailable(FILTER_ALLOCATION *allocation, USHORT event_qualifier, XCONNECTION xconnection)
{
    if(allocation->acquisition_event_qualifier == event_qualifier)
    {
        if(allocation->sub_table != NULL)
        {
            (*allocation->sub_table->class->SectionAcquired)(allocation->sub_table, TRUE, NULL, xconnection);
        }
    }
}


/*******************************************************************************
 *
 *  Function Name : AllocationTimeout
 *  Description   : Notifies the proper table that the time-out has expired.
 *
 *  Parameters  : FILTER_ALLOCATION *allocation, USHORT event_qualifier
 *  Changes     : table
 *  Returns     : None.
 *
 ******************************************************************************/
static void AllocationTimeout(FILTER_ALLOCATION *allocation, USHORT event_qualifier)
{
    if(allocation->timeout_event_qualifier == event_qualifier)
    {
        if(allocation->sub_table != NULL)
        {
                      PSI_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"AllocationTimeout", "Table %d S-%d Timeout",
                allocation->sub_table->parent->type,
                allocation->sub_table_params.table_id_extension_1));
            (*allocation->sub_table->class->AllocationState)(allocation->sub_table, ALLOCATION_TIMEOUT);
        }
    }
}
/* CQ1757134 Temporary FD for nSR framework for LiveStreaming development */

/*******************************************************************************
 *
 *  Function Name : DBMAN_SetDemuxCapabilities
 *  Description   : Function called from resource manager in Service Monitor
 *        to give to the DBM the information about the demultiplexers available
 *        in the STB.
 *
 *  Parameters  :
 *        DEVICE_NO total_no_demuxes
 *        DEVICE_NO demux_no
 *        USHORT demux_group_no
 *        ULONG  section_filter_in_demux_group -Total filters in the specfied demux group
 *        UBYTE section_filters_available
 *        BOOLEAN hardware_crc
 *  Changes     : filter_control
 *  Returns     : HDI_STATUS
 *
 ******************************************************************************/
HDI_STATUS DBMAN_SetDemuxCapabilities(  DEVICE_NO total_no_demuxes,
                                            DEVICE_NO demux_no,
                                            USHORT     demux_group_no,
                                            USHORT     section_filters_in_demux_group,
                                            UBYTE section_filters_available,
                                            BOOLEAN hardware_crc,
                                            BOOLEAN negative_filtering_supported)
{

    if((total_no_demuxes <= XC_MAX_NUM_DEMUXES) && 
       (demux_no < XC_MAX_NUM_DEMUXES) && 
       (demux_group_no < XC_MAX_NUM_DEMUX_GROUPS) )
    {
        filter_control.demux_control[demux_no].hw_crc_available = hardware_crc;
        filter_control.demux_control[demux_no].demux_group_no   = demux_group_no;
        filter_control.demux_group_filter[demux_group_no].dmx_grp_total_section_filters = section_filters_in_demux_group;
        filter_control.demux_control[demux_no].negative_filtering_supported = negative_filtering_supported;

        filter_control.number_of_demuxes = total_no_demuxes;

        if(section_filters_available > MAX_NUM_OF_PSI_FILTERS)
        {
           filter_control.demux_control[demux_no].unallocated_count = MAX_NUM_OF_PSI_FILTERS;
           filter_control.demux_control[demux_no].section_filters = MAX_NUM_OF_PSI_FILTERS;
        }
        else
        {
            filter_control.demux_control[demux_no].unallocated_count = section_filters_available;
            filter_control.demux_control[demux_no].section_filters = section_filters_available;
        }
    }
    else
    {
#ifdef _DEBUG
       /*Check for number of demux/demux group request*/
       assert((total_no_demuxes > XC_MAX_NUM_DEMUXES) || 
              (demux_no >= XC_MAX_NUM_DEMUXES) || 
              (demux_group_no >= XC_MAX_NUM_DEMUX_GROUPS));

#endif /*(_DEBUG)*/
     }

    return (OK);
}

/*******************************************************************************
 *
 *  Function Name : InitialiseAllocations
 *  Description   : This function initialises the filter allocation array
 *
 *  Parameters    : None
 *  Changes       : filter_control
 *  Returns       : void
 *
 ******************************************************************************/
void InitialiseAllocations(void)
{
    USHORT i,j;

    /* Initialise the filter status's */
    for(i=0;i<XC_MAX_NUM_DEMUXES;i++)
    {
        filter_control.demux_control[i].allocation = allocations[i];

        /* These were already initialised from the drivers through the Service Monitor
        before the task was running (HDIInit):
        filter_control.demux_control[i].unallocated_count
        filter_control.demux_control[i].hw_crc_available
        filter_control.demux_control[i].section_filters
        */

        for(j=0;j<MAX_NUM_OF_PSI_FILTERS;j++)
        {
            allocations[i][j].timeout = 0;
            allocations[i][j].acquisition_event_qualifier = 0;
            allocations[i][j].timeout_event_qualifier = 0;
            allocations[i][j].pid = INVALID_PID;
            allocations[i][j].allocated = FALSE;
            allocations[i][j].conflict = FALSE;
            allocations[i][j].priority = NORMAL_PRIORITY;
            allocations[i][j].sub_table = NULL;
            allocations[i][j].sub_table_params.table_id = 0;
            allocations[i][j].sub_table_params.table_id_extension_1 = 0;
            allocations[i][j].sub_table_params.table_id_extension_2 = 0;
            allocations[i][j].sub_table_params.table_id_extension_3 = 0;
            allocations[i][j].sub_table_params.sub_table_id_mask = EXTENSIONS_NONE;

            /* CQ 1153157  */
            /* We should not consider NULL as invalid acquistion tag, because it is treated as valid acquistion tag in SHIM 2.0
               Because of this when HDIRequestSectionAcquisitionXt fails we are resetting acq tag as NULL but allocated flag in allocation structure still holds\
               the value TRUE, so while cancelling the section acquistion we will check allocated flag and cancelling the acq tag with 0, which is allocated
               for some other demux which crashed in SHIM PollSectionFilter()
               Solution : WE should treat 0xFFFFFFFF as invalid acq tag and we should not call HDICancelSectionAcquisitionXt() for this tag at any time */

            allocations[i][j].acquisition_tag = (void *)INVALID_SF_ACQUISTION_TAG;
            allocations[i][j].timeout_tag = NULL;
            allocations[i][j].device_no = XCONNECTION_INVALID;
        }
    }

    /* Calculate total number of section-filters. We can use here the
    number of filters of every demux because they were already initialised
    from the drivers before the SVM task is started (HDIInit)*/
    for(i=0;i<filter_control.number_of_demuxes;i++)
    {
        filter_control.total_section_filters += filter_control.demux_control[i].section_filters;
    }

    /* Initialise Demux Group No: */
    for (i = filter_control.number_of_demuxes; i < XC_MAX_NUM_DEMUXES; i++)
    {
        filter_control.demux_control[i].demux_group_no = INVALID_DEMUX_GROUP;
    }
}


/*******************************************************************************
 *
 *  Function Name : GetDemuxHwCrcAvailable
 *  Description   : To obtain information about the HW CRC cabability of the demux
 *        used in the xconnection given as parameter.
 *
 *  Parameters  :
 *        XCONNECTION xconnection
 *  Changes     : None.
 *  Returns     : BOOLEAN
 *
 ******************************************************************************/
BOOLEAN GetDemuxHwCrcAvailable(XCONNECTION xconnection)
{
    DEVICE_NO demux_no;

    demux_no = GetDemuxDeviceNum(xconnection);
    return(filter_control.demux_control[demux_no].hw_crc_available);
}

/*******************************************************************************
 *
 *  Function Name : GetSubTableFromRequestTag
 *  Description   : return subtable pointer based on request tag & event qualifier.
 *
 *  Parameters    : TAG request_tag, USHORT event_qualifier
 *
 *  Changes       : None.
 *  Returns       : SUB_TABLE *
 *
 ******************************************************************************/
SUB_TABLE *GetSubTableFromRequestTag(TAG request_tag, USHORT event_qualifier)
{
    FILTER_ALLOCATION   *allocation = (FILTER_ALLOCATION *)request_tag;
    SUB_TABLE           *sub_table = NULL;

    if(allocation->acquisition_event_qualifier == event_qualifier)
    {
        if(allocation->sub_table != NULL)
        {
            sub_table = allocation->sub_table;
        }
    }

    return sub_table;
}

#ifdef TEST_FILTER_USAGE
/*******************************************************************************
 *
 *  Function Name : PrintCommonXconnectionFilterUsage
 *  Description   : To print the current status of the section filters in the
 *                  demug used by common xconnection
 *
 *  Parameters  : None
 *
 *  Changes     : None
 *  Returns     : None
 *
 ******************************************************************************/
void PrintCommonXconnectionFilterUsage()
{
    XCONNECTION xconnection;
    DEVICE_NO demux_no;
    FILTER_ALLOCATION *alloc_ptr;
    USHORT x;

    xconnection = GetCommonXconnectionNumber();
    demux_no = GetDemuxDeviceNum(xconnection);
    alloc_ptr = filter_control.demux_control[demux_no].allocation;
    CoreDebug("PrintCommonXconnectionFilterUsage Start----------------------------------------------------------------------------------");
    for(x = 0; x < filter_control.demux_control[demux_no].section_filters; x++, alloc_ptr++)
    {
        CoreDebug("Xconn: %d Filter [%2d] used by Table ID: %2X TID_Ext {%4X, %4X, %4X} Allocated: %d",
                    xconnection,
                    x,
                    alloc_ptr->sub_table_params.table_id,
                    alloc_ptr->sub_table_params.table_id_extension_1,
                    alloc_ptr->sub_table_params.table_id_extension_2,
                    alloc_ptr->sub_table_params.table_id_extension_3,
                    alloc_ptr->allocated);
    }
    CoreDebug("PrintCommonXconnectionFilterUsage End------------------------------------------------------------------------------------");
}

/*******************************************************************************
 *
 *  Function Name : PrintXconnectionFilterUsage
 *  Description   : To print the current status of the section filters in the
 *                  demug used by given xconnection
 *
 *  Parameters  : xconnection
 *
 *  Changes     : None
 *  Returns     : None
 *
 ******************************************************************************/
void PrintXconnectionFilterUsage(XCONNECTION xconnection)
{
    DEVICE_NO demux_no;
    FILTER_ALLOCATION *alloc_ptr;
    USHORT x;

    demux_no = GetDemuxDeviceNum(xconnection);
    alloc_ptr = filter_control.demux_control[demux_no].allocation;
    CoreDebug("PrintXconnectionFilterUsage Start----------------------------------------------------------------------------------");
    for(x = 0; x < filter_control.demux_control[demux_no].section_filters; x++, alloc_ptr++)
    {
        CoreDebug("Xconn: %d Filter [%2d] used by Table ID: %2X TID_Ext {%4X, %4X, %4X} Allocated: %d",
                    xconnection,
                    x,
                    alloc_ptr->sub_table_params.table_id,
                    alloc_ptr->sub_table_params.table_id_extension_1,
                    alloc_ptr->sub_table_params.table_id_extension_2,
                    alloc_ptr->sub_table_params.table_id_extension_3,
                    alloc_ptr->allocated);
    }
    CoreDebug("PrintXconnectionFilterUsage End------------------------------------------------------------------------------------");
}
#endif /* TEST_FILTER_USAGE */

/*******************************************************************************
 *
 *  Function Name : HandleSectionAcquired
 *  Description   : Checks for Table ID to identify & call section handle of
 *                  corresponding table.
 *
 *  Parameters    : void *msg
 *  Changes       : none
 *  Returns       : BOOLEAN
 *
 ******************************************************************************/
void HandleSectionAcquired(OSMsg *msg,OS_EVENT **qevent, UBYTE *qdest_id, ULONG *qmsg_ev, BOOLEAN *is_handled, BOOLEAN *is_required, STATUS *post_status )
{
#if (defined (EITSC_FAST_LOAD) || defined (EITSC_OPEN_FILTER_MONITORING) || defined (ENABLE_SCTE_SUBTITLES)|| defined (ENABLE_EITPF_OTHERS_SUPPORT) || defined(CORE_DSMCC_OPEN_FILTER) || defined(ENABLE_ENC_SUPPORT))
    SECTION *section = NULL;
    UBYTE   table_id;
    HDI_PL_SECTION_ACQUIRED_XT *pld = msg->msg_pl;
    UBYTE *sec_data;
    OS_EVENT    *event = NULL;
    UBYTE       dest_id = 0;
    ULONG       msg_ev = 0;
    section = (SECTION *)pld->section_buffer_id;
    if(NULL == section)
    {
        return ;
    }

    sec_data = section->class->GetSectionData(section);
    table_id = sec_data[0];

    if (table_id == TID_SDT_OTHER)
    {
        *is_required = HandleSectionSdt(pld, &event, &dest_id, &msg_ev);
    }
#ifndef CORE_DISABLE_DVBSI
    else if ((table_id >= TID_EIT_SC_DAYS_0_3_ACTUAL) && (table_id <= TID_EIT_SC_DAYS_28_31_OTHER))
    {
        *is_required = HandleSectionEitsc(pld, &event, &dest_id, &msg_ev);
    }
#endif
    /* CQ 1477442: MiniGuide feature */
#ifdef ENABLE_EITPF_OTHERS_SUPPORT
    else if ((table_id == TID_EIT_PF_ACTUAL) || (table_id == TID_EIT_PF_OTHER))
    {
        *is_required = HandleSectionEitpfo(pld, &event, &dest_id, &msg_ev);
    }
#endif /* ENABLE_EITPF_OTHERS_SUPPORT */
#ifdef ENABLE_SCTE_SUBTITLES
    else if (table_id == TID_SCTE_SUB)
    {
        *is_required = HandleSectionScte(pld, &event, &dest_id, &msg_ev);
    }
#endif
#if defined(DSMCC_USED) && defined(CORE_DSMCC_OPEN_FILTER)
    else if((table_id == DOWNLOAD_CONTROL_MSG) || (table_id == DOWNLOAD_DATA_BLOCK_MSG))
    {
        *is_required = HandleSectionDsmcc(pld, &event, &dest_id, &msg_ev);
    }
#endif /* DSMCC_USED && CORE_DSMCC_OPEN_FILTER */
#ifdef ENABLE_ENC_SUPPORT
   else if(table_id == TID_MHC)
    {
        *is_handled = HandleSectionMHC(pld, &event, &dest_id, &msg_ev);

        if(TRUE == *is_handled)
        {
            *is_required = FALSE;
            
            *post_status = OS_NO_ERR;

             OSFreeMsgBuffer(msg);
        }
        else
        {
            *is_required = TRUE;
        }
        
    }
#endif
    else
    {
        *is_handled = FALSE;
    }

    *qevent = event;
    *qdest_id = dest_id;
    *qmsg_ev = msg_ev;

#else
    *is_handled = FALSE;

#endif

}


