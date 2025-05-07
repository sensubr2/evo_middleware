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
*  File Name           :  filtctl.h
*  Author              :  J L Cunningham
*  Originated          :  03/01/96 15:43:27
*
*  Description         :  Filter Control definition.
*                      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.6  $$Author:   CERQUEIA  $$Date:   Feb 14 2002 11:18:28  $
*
******************************************************************************/

#ifndef FILTCTL_INCLUDED
#define FILTCTL_INCLUDED


/* mininum number of filters to work the scheduler */
#define MIN_NUM_SECTION_FILTERS     (4)

/* transport stream status */
#define TS_TUNING   0
#define TS_ACTIVE   1
#define TS_INACTIVE 2

/* filter control status */
#define RESOURCE_AVAILABLE      0
#define RESOURCE_UNAVAILABLE    1

/* filter allocation class */
typedef struct
{
    USHORT timeout;
    USHORT acquisition_event_qualifier;
    USHORT timeout_event_qualifier;
    USHORT pid;
    BOOLEAN allocated;
    BOOLEAN conflict;
    SCH_PRIORITY priority;
    SUB_TABLE *sub_table;
    SUB_TABLE_PARAMS sub_table_params;
    TAG acquisition_tag;
    TAG timeout_tag;
    DEVICE_NO device_no;
} FILTER_ALLOCATION;

/* filter control class internal methods */
typedef struct
{
    STATUS (*DeallocateAllResource)(XCONNECTION xconnection);
    STATUS (*AllocateResource)(SUB_TABLE *sub_table, SCH_PRIORITY priority);
    STATUS (*DeallocateResource)(SUB_TABLE *sub_table);
    void (*NewTransportStreamStatus)(STATUS ts_status, XCONNECTION xconnection);
    void (*SectionAcquired)(FILTER_ALLOCATION *allocation, USHORT event_qualifier, SECTION *section, XCONNECTION xconnection);
    void (*SectionVersionUnchanged)(FILTER_ALLOCATION *allocation, USHORT event_qualifier, XCONNECTION xconnection);
    void (*SectionMemoryUnavailable)(FILTER_ALLOCATION *allocation, USHORT event_qualifier, XCONNECTION xconnection);
    void (*AllocationTimeout)(FILTER_ALLOCATION *allocation, USHORT event_qualifier);
} FILTER_METHODS;


/* demux filter control */
typedef struct
{
    UBYTE unallocated_count;
    UBYTE section_filters;
    USHORT demux_group_no; /* Demux belongs to which demux group */
    BOOLEAN hw_crc_available;
    FILTER_ALLOCATION *allocation;
    BOOLEAN negative_filtering_supported;
} DEMUX_FILTER_CONTROL;

/* CQ1485278  Demux Group Info */
typedef struct
{
    USHORT dmx_grp_total_section_filters; /* number of section filters in demux group */
    USHORT dmx_grp_allocated_section_filters;    /* number of allocated section filters in demux group */
} DEMUX_GROUP_INFO;

/* filter control class */
typedef struct
{
    FILTER_METHODS * method;
    USHORT next_event_qualifier;
    USHORT total_section_filters;
    DEVICE_NO number_of_demuxes;
    DEMUX_GROUP_INFO  demux_group_filter[XC_MAX_NUM_DEMUX_GROUPS];
    DEMUX_FILTER_CONTROL demux_control[XC_MAX_NUM_DEMUXES];
} FILTER_CONTROL;


extern FILTER_CONTROL filter_control;


void InitialiseAllocations(void);
BOOLEAN GetDemuxHwCrcAvailable(XCONNECTION xconnection);
SUB_TABLE *GetSubTableFromRequestTag(TAG request_tag, USHORT event_qualifier);


#endif


