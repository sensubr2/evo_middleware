 /*****************************************************************************
 *	Copyright (c) 1998	: NDS - News Digital Systems
 *
 *	P R O P R I E T A R Y	 &	  C O N F I D E N T I A L
 *
 *	The copyright of this document is vested in NDS Ltd. without
 *	whose prior written permission its contents must not be published,adapted
 *	or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *	Project Name		: Core
 *	Task/Module Name	: SYSTEM
 *	File Name		: Sempool.c
 *	Author			: Vasundhara Kamat
 *	Description 		: Creation and destroying of the mutually exclusive semaphore.
 *					  While using the destruction semaphore call  the client should release
 *					  the semaphore prior to destroying it.
 ******************************************************************************
 *
 *	Last Modification  (Ref. PVCS for Modification History)
 *	-------------------------------------------------------
 *	$Revision:	 1.0  $$Author:   Vasundharak  $$Date:	 Jul 21 2011 18:25:30  $
 *
 ******************************************************************************/

#include <stdio.h>
#include <string.h>
#include <assert.h>
#include "ucos.h"
#include "apitype.h"
#include "apixdbg.h"
#include "coredbg.h"

#ifdef ENABLE_MR_DVR_SERVER
/*CQ1256712: TODO*/
#define SEM_FREE_LIST_SIZE 25
#else
 /*CQ 953924: [Stress]No output seen on TV and STB timer stuck in front panel  on continous entry/exit on iTV*/
#define SEM_FREE_LIST_SIZE 20
#endif

static OS_EVENT* f_sem_free_list[SEM_FREE_LIST_SIZE];
static USHORT f_free_list_top = 0;
static USHORT f_sem_counter = 0;
static OS_EVENT* f_free_list_sem = NULL;

/* Function Prototypes */
STATUS CreateMutualExclusiveSemaphore(OS_EVENT **sem_info);
STATUS DestroyMutualExclusiveSemaphore(OS_EVENT *sem_info);

 /*CQ 953924: [Stress]No output seen on TV and STB timer stuck in front panel  on continous entry/exit on iTV*/
 /******************************************************************************
  *  Function Name   : CreateMutualExclusiveSemaphore
  *
  *  Description         : Creates a mutually exclusive semaphore,
  *                             If available in the free list then allocates that else creates new one
  *
  *  Arguments       : sem_info - os event pointer
  *
  *  Output              : OK/ NOT_OK status
  *
  ******************************************************************************/
 STATUS CreateMutualExclusiveSemaphore(OS_EVENT **sem_info)
{
    STATUS status = NOT_OK;
    static BOOLEAN free_list_initialised = FALSE;
    UBYTE sem_error = 0;

    if(!free_list_initialised)
    {
        f_free_list_sem = OSSemCreate(1);
        if(NULL != f_free_list_sem)
        {
            free_list_initialised = TRUE;
        }
    }
    if(free_list_initialised == TRUE)
    {
        OSSemPend(f_free_list_sem, 0, &sem_error);
        if((NULL != sem_info) && (f_sem_counter < SEM_FREE_LIST_SIZE))
        {
            *sem_info = 0;

            /* Search first in free list, if not found then create from OS */
            if((f_free_list_top != 0)
                && (f_free_list_top < SEM_FREE_LIST_SIZE))
            {
                f_free_list_top--;
                *sem_info = f_sem_free_list[f_free_list_top];
                f_sem_free_list[f_free_list_top] = 0;
                CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CreateMutualExclusiveSemaphore", " semaphore acquired from free list %p\n ",*sem_info));
            }
            else
            {
                *sem_info = OSSemCreate(1);
                CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CreateMutualExclusiveSemaphore", " semaphore acquired from UCOS %p\n ",*sem_info));
            }
            if(*sem_info != 0)
            {
                f_sem_counter++;
                status = OK;
            }
        }
        else
        {
            CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CreateMutualExclusiveSemaphore", " semaphore creation FAIL\n!!!"));
        }
        OSSemPost(f_free_list_sem);
    }
    return (status);
}

 /*CQ 953924: [Stress]No output seen on TV and STB timer stuck in front panel  on continous entry/exit on iTV*/
 /******************************************************************************
  *  Function Name	 : DestroyMutualExclusiveSemaphore
  *
  *  Description	 :Update the free sem list  with the released semaphore
  *
  *  Arguments	 : sem_info - os event
  *
  *  Output 		 : OK/ NOT_OK status
  *
  ******************************************************************************/
 STATUS DestroyMutualExclusiveSemaphore(OS_EVENT *sem_info)
{
    STATUS status = NOT_OK;
    UBYTE sem_error = 0;

    if(NULL != sem_info)
    {
        OSSemPend(f_free_list_sem, 0, &sem_error);
        if(f_free_list_top < SEM_FREE_LIST_SIZE)
        {
            f_sem_free_list[f_free_list_top] = sem_info;
            f_free_list_top++;
            f_sem_counter--;
            status = OK;
            CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"DestroyMutualExclusiveSemaphore", " released semaphore added to the free list %p\n ",sem_info));
        }
        OSSemPost(f_free_list_sem);
    }
    return (status);
}

