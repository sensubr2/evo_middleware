/***************************************************************************
 *     Copyright (c) 2004-2009, Broadcom Corporation
 *     All Rights Reserved
 *     Confidential Property of Broadcom Corporation
 *
 *  THIS SOFTWARE MAY ONLY BE USED SUBJECT TO AN EXECUTED SOFTWARE LICENSE
 *  AGREEMENT  BETWEEN THE USER AND BROADCOM.  YOU HAVE NO RIGHT TO USE OR
 *  EXPLOIT THIS MATERIAL EXCEPT SUBJECT TO THE TERMS OF SUCH AN AGREEMENT.
 *
 * $brcm_Workfile: bcmtaskpriority.h $
 * $brcm_Revision: cnovak_NDS_HDI4_M3/2 $
 * $brcm_Date: 8/18/09 2:36p $
 *
 * Module Description:
 * Define the NDS task priorities used by the driver
 *
 * Revision History:
 *
 * $brcm_Log: /HDI/Hdi_4/board/common/bsp/bcmtaskpriority.h $
 * 
 * cnovak_NDS_HDI4_M3/2   8/18/09 2:36p cnovak
 * CSP251097: Enable the two remaining uCOS task bands for the HDI
 * drivers, called HighNormal and LowNormal.
 * 
 * 
 ***************************************************************************/

#ifndef _BCM_TASK_PRIORITY_
#define _BCM_TASK_PRIORITY_

#include "bstd.h"

#define BCMTaskMgr_MAX_TASKS   256    /* This matches the uCOS 256 task kernel */

typedef enum eTaskPriorityBand
{
    eTaskPriorityBand_Highest,
    eTaskPriorityBand_High,
    eTaskPriorityBand_HighNormal,
    eTaskPriorityBand_Normal,
    eTaskPriorityBand_LowNormal,
    eTaskPriorityBand_Low,
    eTaskPriorityBand_Lowest,
} eTaskPriorityBand;

/****************************************************************************
    Map an enumerated value from above into a real task priority
****************************************************************************/
bool BCMTaskMgr_GetTaskPriority(eTaskPriorityBand taskPriorityband, unsigned * uPriority);
void BCMTaskMgr_Init();

#endif /* _BCM_TASK_PRIORITY_ */


