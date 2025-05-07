/*****************************************************************************
*  Copyright (c) 1998  : NDS - News Digital Systems
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : 
*  Task/Module Name    : Compacting Memory Manager
*  File Name           : cmmtask.c
*  Author              : Nick Howroyd
*  Originated          : 
*
*  Description         :Background memory compaction task
*                      :See Tech Pubs 1134
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.7  $$Author:   lokeshb  $$Date:   Mar 22 2007 18:23:08  $
*
******************************************************************************/

#include "type.h"
#include "ucos.h"
#include "coretask.h"
#include "cmm_int.h"
#include "cmm_part.h"

PARTITION_TAG pTraverse_p_tag = NULL;
PARTITION_TAG start_of_partition_list = NULL;	/* first partition pointer which is used
												to traverse all partition blocks */
void CMMTask(void *pdata)
{
    UBYTE err;
    	
#ifndef NVRAM_MANAGER_SUPPORTED
    /*Initialise the CMM*/
	Initialise();
#endif

	OSSemPend(task_sync_sem, 0, &err);

	/*No further initialistion required*/

    OSSemPost(task_sync_sem);

    for (;;)
    {
		/*Sleep*/
		OSTimeDly(CMM_SLEEP_TICKS); 

		/*Call compact with dummy parameters*/
        BackgroundCompact();

		/* Compact all the created partitions also */
		pTraverse_p_tag = start_of_partition_list;	/* initialize every time */

		while(NULL != pTraverse_p_tag)
		{
			BackgroundCompactInPartition(pTraverse_p_tag);
			pTraverse_p_tag = ((PARTITION_BLOCK *)pTraverse_p_tag)->next_partition;
		}

		/*If CMM_STATS_OUT_USED defined then output statistics*/ 
		#ifdef CMM_STATS_OUT_USED
			OutputStats();
		#endif
	}
}


