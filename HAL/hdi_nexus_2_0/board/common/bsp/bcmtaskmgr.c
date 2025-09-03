/***************************************************************************
 *     Copyright (c) 2004-2011, Broadcom Corporation
 *     All Rights Reserved
 *     Confidential Property of Broadcom Corporation
 *
 *  THIS SOFTWARE MAY ONLY BE USED SUBJECT TO AN EXECUTED SOFTWARE LICENSE
 *  AGREEMENT  BETWEEN THE USER AND BROADCOM.  YOU HAVE NO RIGHT TO USE OR
 *  EXPLOIT THIS MATERIAL EXCEPT SUBJECT TO THE TERMS OF SUCH AN AGREEMENT.
 *
 * $brcm_Workfile: bcmtaskmgr.c $
 * $brcm_Revision: NDS_HDI4_M3_Int/ksk_97358_NDS_HDI4_M3.1/1 $
 * $brcm_Date: 11/1/11 1:36p $
 *
 * Revision History:
 *
 * $brcm_Log: /HDI/Hdi_4/board/common/bsp/bcmtaskmgr.c $
 *
 * NDS_HDI4_M3_Int/ksk_97358_NDS_HDI4_M3.1/1   11/1/11 1:36p ksk
 * CSP469267: HDI driver need to reserve 73,49,13 for AVS threads.
 *
 * cnovak_NDS_HDI4_M3/3   8/18/09 2:36p cnovak
 * CSP251097: Enable the two remaining uCOS task bands for the HDI
 * drivers, called HighNormal and LowNormal.
 *
 * cnovak_NDS_HDI4_M3/2   7/13/09 1:34p cnovak
 * CSP242745: Update reserved task levels to match Nexus changes to
 * priority mapping (nexus_base_os.c).
 *
 ***************************************************************************/


#include "bstd.h"
#include "bdbg.h"
#include "berr.h"
#include "bcmtaskpriority.h"



typedef struct tTaskBand
{
    eTaskPriorityBand    band;
    unsigned int         startTaskId;
    unsigned int         endTaskId;
} tTaskBand;

static tTaskBand taskBand[] =
{
    {eTaskPriorityBand_Highest,     8,  23},
    {eTaskPriorityBand_High,       32,  39},
    {eTaskPriorityBand_HighNormal, 48,  55},
    {eTaskPriorityBand_Normal,     72,  87},
    {eTaskPriorityBand_LowNormal, 112, 127},
    {eTaskPriorityBand_Low,       176, 191},
    {eTaskPriorityBand_Lowest,    232, 239}
};

#define cNumTaskBands     (sizeof(taskBand) / sizeof(tTaskBand))

static void BCMTaskMgr_P_ReservePriority(unsigned int startTaskId, unsigned int endTaskId);
static bool BCMTaskMgr_P_GetUnusedPriority
    (
    unsigned int    uTaskIDStart,
    unsigned int    uTaskIDEnd,
    unsigned int    *puPriority
        );

static bool bTaskPriorityUsedList[BCMTaskMgr_MAX_TASKS];


/****************************************************************************
    Search for an unsed task priority >=uTaskIDStart and <= uTaskIDEnd
****************************************************************************/

void BCMTaskMgr_Init()
{
    unsigned int    Count;

    /* mark all tasks as unused */
    for (Count = 0; Count < BCMTaskMgr_MAX_TASKS; Count++)
    {
        bTaskPriorityUsedList[Count] = false;
    }

    /* Mark off the NDS reserved tasks */
    BCMTaskMgr_P_ReservePriority(0,   7);
    BCMTaskMgr_P_ReservePriority(56,  71);
    BCMTaskMgr_P_ReservePriority(88,  95);
    BCMTaskMgr_P_ReservePriority(128, 175);
    BCMTaskMgr_P_ReservePriority(192, 215);
    BCMTaskMgr_P_ReservePriority(224, 231);
    BCMTaskMgr_P_ReservePriority(248, 255);

    BCMTaskMgr_P_ReservePriority(24,  31);
    BCMTaskMgr_P_ReservePriority(40,  47);
    BCMTaskMgr_P_ReservePriority(96,  111);
    BCMTaskMgr_P_ReservePriority(216, 223);
    BCMTaskMgr_P_ReservePriority(240, 247);

    /* Mark of NEXUS reserved priorities */
    BCMTaskMgr_P_ReservePriority(8,  8);    /* Used for the ISR dispatcher thread */
    BCMTaskMgr_P_ReservePriority(12, 12);   /* NEXUS_ModulePriority_eHigh */
    BCMTaskMgr_P_ReservePriority(32, 32);   /* NEXUS_ModulePriority_eDefault */
    BCMTaskMgr_P_ReservePriority(48, 48);   /* NEXUS_ModulePriority_eLow */
    BCMTaskMgr_P_ReservePriority(72, 72);   /* NEXUS_ModulePriority_eIdle */
    BCMTaskMgr_P_ReservePriority(13, 13);     /* NEXUS_ModulePriority_eHighActiveStandby */
    BCMTaskMgr_P_ReservePriority(49, 49);     /* NEXUS_ModulePriority_eLowActiveStandby */
    BCMTaskMgr_P_ReservePriority(73, 73);     /* NEXUS_ModulePriority_eIdleActiveStandby */
}

/****************************************************************************
    Search for an unsed task priority >=uTaskIDStart and <= uTaskIDEnd
****************************************************************************/

static void BCMTaskMgr_P_ReservePriority(unsigned int startTaskId, unsigned int endTaskId)
{
    unsigned int    Count;

    for (Count = startTaskId; Count <= endTaskId; Count++)
    {
        bTaskPriorityUsedList[Count] = true;
    }
}


/****************************************************************************
    Search for an unsed task priority >=uTaskIDStart and <= uTaskIDEnd
****************************************************************************/

static bool BCMTaskMgr_P_GetUnusedPriority
    (
    unsigned int    uTaskIDStart,
    unsigned int    uTaskIDEnd,
    unsigned int    *puPriority
    )
{
    bool        FoundIt;
    unsigned    int Count;

    FoundIt = false;
    *puPriority = 0xffffffff;
    for (Count = uTaskIDStart; (!FoundIt) && (Count <= uTaskIDEnd); Count++)
    {
        if (bTaskPriorityUsedList[Count] == false)
        {
            *puPriority = Count;
            FoundIt = true;
        }
    }
    return FoundIt;
}

/****************************************************************************
    Search for an unsed task priority >=uTaskIDStart and <= uTaskIDEnd
****************************************************************************/

bool BCMTaskMgr_GetTaskPriority(eTaskPriorityBand taskPriorityband, unsigned int * uPriority)
{
    bool    FoundIt;
    unsigned int Count;

    FoundIt = false;

    for (Count = 0; (!FoundIt) && (Count < cNumTaskBands); Count++)
    {
        if(taskBand[Count].band == taskPriorityband)
        {
            FoundIt = BCMTaskMgr_P_GetUnusedPriority(taskBand[Count].startTaskId,
                taskBand[Count].endTaskId, uPriority);
            if (FoundIt)
                BCMTaskMgr_P_ReservePriority(*uPriority, *uPriority);
        }
    }
    return FoundIt;
}

