/*****************************************************************************
*  Copyright (c) 2008  : NDS
*
*  P R O P R I E T A R Y    &     C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS . without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : XTV Core
*  Task/Module Name    : CDB
*  File Name           : bfs.c
*  Author              : Akash R
*  Creation Date       : 03/July/2009.
*
*  Description         : Block File system implementation. This file has all
*                        the calls regarding the File System(FS). The related
*                        definitions, structures can be found in bfs.h.
*                        This system to work, we need a memory chunk which is
*                        logically divided into sectors. A list of all files
*                        which are using BFS is mainatined globally within this
*                        file. The initialisation of all the relevant structure
*                        is made on the first request call to BFS in BFS_API_Open
*                        as this is the first call for any operation.
*
******************************************************************************/

/* ANSI Standard Includes */
#include "stdio.h"
#include "string.h"

/* General Includes */
#include "type.h"
#include "xtvtypes.h"
#include "ucos.h"

/* API Includes */
#include "apitype.h"
#include "apixdbg.h"
#ifdef ENABLE_XTV_CMM_RUNTIME_MEMORY_SUPPORT
#include "api_cmm.h"
#endif
#include "apiofs.h"

/* Intermodule includes */
#include "coredbg.h"
#ifdef ENABLE_XTV_CMM_RUNTIME_MEMORY_SUPPORT
#include "cmi_cmm.h"
#endif
#include "bfs.h"

#ifdef BFS_USED
#ifdef ENABLE_XTV_CMM_RUNTIME_MEMORY_SUPPORT
typedef struct _SECTOR_CMM_ALLOC_
{
    void* (*Pop)(int _size);
    void (*Push)(void *);
} SECTOR_CMM_ALLOC;

typedef union _SECTOR_MEM_OP_
{
    SECTOR_FREE_LIST_STACK free_sector;
    SECTOR_CMM_ALLOC       sector_dyn_alloc;
}SECTOR_MEM_OP;
#endif
typedef struct tagBfsPartition
{
#ifndef ENABLE_XTV_CMM_RUNTIME_MEMORY_SUPPORT
    SECTOR_FREE_LIST_STACK  free_sector;
#endif
#ifdef ENABLE_XTV_CMM_RUNTIME_MEMORY_SUPPORT
    SECTOR_MEM_OP           mem_op;
#endif
    BOOLEAN                 is_cmm_alloc;
    OS_EVENT                *mutex;
    ULONG                   sector_size;
    ULONG                   number_of_sectors;
    ULONG                   max_no_of_files;
    ULONG                   max_sectors_per_file;
    BFS_STATUS              bfs_status;
    ULONG                   free_memory_available;
    ULONG                   max_memory_allocated;
    ULONG                   max_file_size;
    char                    drive[3];
} BFS_PARTITION;

/* brief Structure Information related to a single file in BFS */

static BFS_PARTITION    f_bfs_partition[BFS_MAX_NO_OF_PARTITIONS];

#if (BFS_MAX_MEMORY_ALLOCATED_PARTITION_A != 0)
#ifndef ENABLE_XTV_CMM_RUNTIME_MEMORY_SUPPORT
static ULONG            f_a_drv_sector[(BFS_MAX_MEMORY_ALLOCATED_PARTITION_A) >> 2];
#endif
static FILE_SECTOR      *f_a_drv_fst[BFS_MAX_NUM_FILES_PARTITION_A * BFS_MAX_NUMBER_OF_SECTORS_PER_FILE_PARTITION_A];
BFS_FILE_INFO           f_partitionA_file_list[BFS_MAX_NUM_FILES_PARTITION_A];
#endif

#if (BFS_MAX_MEMORY_ALLOCATED_PARTITION_B != 0)
static ULONG            f_b_drv_sector[(BFS_MAX_MEMORY_ALLOCATED_PARTITION_B) >> 2];
static FILE_SECTOR      *f_b_drv_fst[BFS_MAX_NUM_FILES_PARTITION_B * BFS_MAX_NUMBER_OF_SECTORS_PER_FILE_PARTITION_B];
BFS_FILE_INFO           f_partitionB_file_list[BFS_MAX_NUM_FILES_PARTITION_B];
#endif

#if (BFS_MAX_MEMORY_ALLOCATED_PARTITION_C != 0)
static ULONG            f_c_drv_sector[(BFS_MAX_MEMORY_ALLOCATED_PARTITION_C) >> 2];
static FILE_SECTOR      *f_c_drv_fst[BFS_MAX_NUM_FILES_PARTITION_C * BFS_MAX_NUMBER_OF_SECTORS_PER_FILE_PARTITION_C];
BFS_FILE_INFO           f_partitionC_file_list[BFS_MAX_NUM_FILES_PARTITION_C];
#endif
/*Partition D is currentky used for ONDB support*/
#if (BFS_MAX_MEMORY_ALLOCATED_PARTITION_D != 0)
static ULONG            f_d_drv_sector[(BFS_MAX_MEMORY_ALLOCATED_PARTITION_D) >> 2];
static FILE_SECTOR      *f_d_drv_fst[BFS_MAX_NUM_FILES_PARTITION_D * BFS_MAX_NUMBER_OF_SECTORS_PER_FILE_PARTITION_D];
BFS_FILE_INFO           f_partitionD_file_list[BFS_MAX_NUM_FILES_PARTITION_D];
#endif

/* PARTITION DIVERSITY - ADDING OF NEW PARTITION should be handled here
   Partition List as of now - Partition A, B ,C*/

static void BFSSectorPush(struct _SECTOR_FREE_LIST_STACK_ *self, void* node);
static void* BFSSectorPop(struct _SECTOR_FREE_LIST_STACK_ *self);
static SECTOR_LINKABLE* GetFreeSector(BFS_PARTITION *bfs_partition_handle);
static void ReleaseSector(BFS_PARTITION *bfs_partition_handle,SECTOR_LINKABLE* sector_to_free);
static STATUS BFSSemPost(OS_EVENT *bfs_sem);
static STATUS BFSSemPend(OS_EVENT *bfs_sem);

#if (BFS_MAX_MEMORY_ALLOCATED_PARTITION_A != 0)
static void BFS_Init_PartitionA(void);
#endif

#if (BFS_MAX_MEMORY_ALLOCATED_PARTITION_B != 0)
static void BFS_Init_PartitionB(void);
#endif

#if (BFS_MAX_MEMORY_ALLOCATED_PARTITION_C != 0)
static void BFS_Init_PartitionC(void);
#endif

#if (BFS_MAX_MEMORY_ALLOCATED_PARTITION_D != 0)
static void BFS_Init_PartitionD(void);
#endif

/*******************************************************************************
 *
 *    Function Name : BFSSemPend
 *    Description   : Refer to the Function Declaration in the header file for
 *                    detailed description.
 *    Parameters    :
 *    Changes       :
 *    Returns       :
 *
 ******************************************************************************/
static STATUS BFSSemPend(OS_EVENT *bfs_sem)
{
    STATUS status = OK;
    UBYTE err;

    OSSemPend(bfs_sem, 0, &err);

    if ( err != OS_NO_ERR )
    {
        BFS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"BFSSemPend", "Returned %d", err));
    }

    status = (STATUS)err;

    return ( status );
}

/*******************************************************************************
 *
 *    Function Name : BFSSemPost
 *    Description   : Refer to the Function Declaration in the header file for
 *                    detailed description.
 *    Parameters    :
 *    Changes       :
 *    Returns       :
 *
 ******************************************************************************/
static STATUS BFSSemPost(OS_EVENT *bfs_sem)
{
    STATUS status = OK;

    status = OSSemPost(bfs_sem);

    if ( status != OS_NO_ERR )
    {
        BFS_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE, "BFSSemPost",
                  "OSSemPost Returned %d", status));
    }
    return ( status );
}

/*******************************************************************************
*
*    Function Name : BFSSectorPush
*    Description   : Refer to the Function Declaration in the header file for
*                    detailed description.
*    Parameters    :
*    Changes       :
*    Returns       :
*
******************************************************************************/
static void BFSSectorPush(struct _SECTOR_FREE_LIST_STACK_ *self, void* node)
{
    (( SECTOR_LINKABLE* )node)->next = self->top;
    self->top = node;
    self->item_count += 1;

}

/*******************************************************************************
*
*    Function Name : BFSSectorPop
*    Description   : Refer to the Function Declaration in the header file for
*                    detailed description.
*    Parameters    :
*    Changes       :
*    Returns       :
*
******************************************************************************/
static void* BFSSectorPop(struct _SECTOR_FREE_LIST_STACK_ *self)
{
    SECTOR_LINKABLE* return_node = NULL;

    if ( self->item_count != 0 )
    {
        return_node = self->top;
        self->top = return_node->next;
        return_node->next = NULL;
        self->item_count -= 1;
    }
    else
    {
        BFS_DBG((CORE_SEVERITY_CAUTION, INS_FILE_LINE, "BFSSectorPop",
                  "***** self->item_count is zero %u *******",
                  self->item_count));
    }

    return ( return_node );
}


/*******************************************************************************
*
*    Function Name : BFS_Init_PartitionA
*    Description   : This function would initializes the partition A
*    Parameters    :
*    Changes       :
*    Returns       :
*
******************************************************************************/
#if (BFS_MAX_MEMORY_ALLOCATED_PARTITION_A != 0)
static void BFS_Init_PartitionA(void)
{
    ULONG indx = 0;
    ULONG temp_offset = 0;

    f_bfs_partition[BFS_PARTITION_A].drive[0] = 'a';
    f_bfs_partition[BFS_PARTITION_A].drive[1] = ':';
    f_bfs_partition[BFS_PARTITION_A].drive[2] = '\0';

    f_bfs_partition[BFS_PARTITION_A].mutex = OSSemCreate(1);

    f_bfs_partition[BFS_PARTITION_A].sector_size            = BFS_SECTOR_SIZE_PARTITION_A;
    f_bfs_partition[BFS_PARTITION_A].number_of_sectors      = BFS_MAX_NUMBER_OF_SECTORS_PARTITION_A;
    f_bfs_partition[BFS_PARTITION_A].max_no_of_files        = BFS_MAX_NUM_FILES_PARTITION_A;
    f_bfs_partition[BFS_PARTITION_A].max_sectors_per_file   = BFS_MAX_NUMBER_OF_SECTORS_PER_FILE_PARTITION_A;
    f_bfs_partition[BFS_PARTITION_A].bfs_status             = BFS_READY;
    f_bfs_partition[BFS_PARTITION_A].max_memory_allocated   = BFS_MAX_MEMORY_ALLOCATED_PARTITION_A;
    f_bfs_partition[BFS_PARTITION_A].max_file_size          = BFS_MAX_FILE_SIZE_PARTITION_A;
#ifndef ENABLE_XTV_CMM_RUNTIME_MEMORY_SUPPORT
    f_bfs_partition[BFS_PARTITION_A].free_sector.Push   = BFSSectorPush;
    f_bfs_partition[BFS_PARTITION_A].free_sector.Pop    = BFSSectorPop;
    f_bfs_partition[BFS_PARTITION_A].free_sector.item_count = 0;
    f_bfs_partition[BFS_PARTITION_A].free_sector.top        = NULL;
    f_bfs_partition[BFS_PARTITION_A].is_cmm_alloc                  = FALSE;
#endif
#ifdef ENABLE_XTV_CMM_RUNTIME_MEMORY_SUPPORT
	f_bfs_partition[BFS_PARTITION_A].mem_op.sector_dyn_alloc.Push = APIPseudoFree;
	f_bfs_partition[BFS_PARTITION_A].mem_op.sector_dyn_alloc.Pop    = APIPseudoMalloc;
	f_bfs_partition[BFS_PARTITION_A].is_cmm_alloc                  = TRUE;
#endif

    temp_offset = 0;

#ifndef ENABLE_XTV_CMM_RUNTIME_MEMORY_SUPPORT
    for (indx = 0; indx < BFS_MAX_NUMBER_OF_SECTORS_PARTITION_A; indx++)
    {
        ReleaseSector(&(f_bfs_partition[BFS_PARTITION_A]),
                        (((SECTOR_LINKABLE *)(&(f_a_drv_sector[temp_offset])))));
        temp_offset += ((BFS_SECTOR_SIZE_PARTITION_A + sizeof(FILE_SECTOR)) >> 2);
    }
#endif

    temp_offset = 0;

    for (indx = 0; indx < BFS_MAX_NUM_FILES_PARTITION_A; indx++)
    {
        f_partitionA_file_list[indx].sectorTable    =
                    &f_a_drv_fst[temp_offset];

        BFS_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE,
        "BFSInit","sectorTable indx : %d temp_offset : %lu sectorTable ; 0x%x",
        indx, temp_offset,f_partitionA_file_list[indx].sectorTable));

        temp_offset += BFS_MAX_NUMBER_OF_SECTORS_PER_FILE_PARTITION_A;
        f_partitionA_file_list[indx].fname[0] = '\0';
        f_partitionA_file_list[indx].offset = 0;
        f_partitionA_file_list[indx].mode   = UNALLOCATED;
        f_partitionA_file_list[indx].partition  = &f_bfs_partition[BFS_PARTITION_A];
    }

    BFS_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE, "BFSInit",
        "BFS_PARTITION_A_NUM_SECTORS:%ld; stack:%ld",
        f_bfs_partition[BFS_PARTITION_A].number_of_sectors,
        f_bfs_partition[BFS_PARTITION_A].free_sector.item_count ));
}
#endif

/*******************************************************************************
*
*    Function Name : BFS_Init_PartitionB
*    Description   : This function would initializes the partition B
*    Parameters    :
*    Changes       :
*    Returns       :
*
******************************************************************************/
#if (BFS_MAX_MEMORY_ALLOCATED_PARTITION_B != 0)
static void BFS_Init_PartitionB(void)
{

    ULONG indx = 0;
    ULONG temp_offset = 0;

    f_bfs_partition[BFS_PARTITION_B].drive[0] = 'b';
    f_bfs_partition[BFS_PARTITION_B].drive[1] = ':';
    f_bfs_partition[BFS_PARTITION_B].drive[2] = '\0';

    f_bfs_partition[BFS_PARTITION_B].mutex = OSSemCreate(1);

    f_bfs_partition[BFS_PARTITION_B].sector_size            = BFS_SECTOR_SIZE_PARTITION_B;
    f_bfs_partition[BFS_PARTITION_B].number_of_sectors      = BFS_MAX_NUMBER_OF_SECTORS_PARTITION_B;
    f_bfs_partition[BFS_PARTITION_B].max_no_of_files        = BFS_MAX_NUM_FILES_PARTITION_B;
    f_bfs_partition[BFS_PARTITION_B].max_sectors_per_file   = BFS_MAX_NUMBER_OF_SECTORS_PER_FILE_PARTITION_B;
    f_bfs_partition[BFS_PARTITION_B].bfs_status             = BFS_READY;
    f_bfs_partition[BFS_PARTITION_B].max_memory_allocated   = BFS_MAX_MEMORY_ALLOCATED_PARTITION_B;
    f_bfs_partition[BFS_PARTITION_B].max_file_size          = BFS_MAX_FILE_SIZE_PARTITION_B;

#ifndef ENABLE_XTV_CMM_RUNTIME_MEMORY_SUPPORT
    f_bfs_partition[BFS_PARTITION_B].free_sector.Push   = BFSSectorPush;
    f_bfs_partition[BFS_PARTITION_B].free_sector.Pop    = BFSSectorPop;
    f_bfs_partition[BFS_PARTITION_B].free_sector.item_count = 0;
    f_bfs_partition[BFS_PARTITION_B].free_sector.top        = NULL;
#endif
    
#ifdef ENABLE_XTV_CMM_RUNTIME_MEMORY_SUPPORT
    f_bfs_partition[BFS_PARTITION_B].is_cmm_alloc                  = FALSE;
#endif

    temp_offset = 0;

    for (indx = 0; indx < BFS_MAX_NUMBER_OF_SECTORS_PARTITION_B; indx++)
    {
        ReleaseSector(&(f_bfs_partition[BFS_PARTITION_B]), ( (SECTOR_LINKABLE *)(&f_b_drv_sector[temp_offset])));
        temp_offset += ((BFS_SECTOR_SIZE_PARTITION_B + sizeof(FILE_SECTOR)) >> 2);
    }


    temp_offset = 0;

    for (indx = 0; indx < BFS_MAX_NUM_FILES_PARTITION_B; indx++)
    {
        f_partitionB_file_list[indx].sectorTable    =
                    &f_b_drv_fst[temp_offset];
        temp_offset += BFS_MAX_NUMBER_OF_SECTORS_PER_FILE_PARTITION_B;
        f_partitionB_file_list[indx].fname[0] = '\0';
        f_partitionB_file_list[indx].offset = 0;
        f_partitionB_file_list[indx].mode   = UNALLOCATED;
        f_partitionB_file_list[indx].partition  = &f_bfs_partition[BFS_PARTITION_B];
    }

    BFS_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE, "BFSInit",
        "BFS_PARTITION_A_NUM_SECTORS:%ld; stack:%ld",
        f_bfs_partition[BFS_PARTITION_B].number_of_sectors,
        f_bfs_partition[BFS_PARTITION_B].free_sector.item_count ));

}
#endif

/*******************************************************************************
*
*    Function Name : BFS_Init_PartitionC
*    Description   : This function would initializes the partition C
*    Parameters    :
*    Changes       :
*    Returns       :
*
******************************************************************************/
#if (BFS_MAX_MEMORY_ALLOCATED_PARTITION_C != 0)
static void BFS_Init_PartitionC(void)
{
    ULONG indx = 0;
    ULONG temp_offset = 0;

    f_bfs_partition[BFS_PARTITION_C].drive[0] = 'c';
    f_bfs_partition[BFS_PARTITION_C].drive[1] = ':';
    f_bfs_partition[BFS_PARTITION_C].drive[2] = '\0';

    f_bfs_partition[BFS_PARTITION_C].mutex = OSSemCreate(1);

    f_bfs_partition[BFS_PARTITION_C].sector_size            = BFS_SECTOR_SIZE_PARTITION_C;
    f_bfs_partition[BFS_PARTITION_C].number_of_sectors      = BFS_MAX_NUMBER_OF_SECTORS_PARTITION_C;
    f_bfs_partition[BFS_PARTITION_C].max_no_of_files        = BFS_MAX_NUM_FILES_PARTITION_C;
    f_bfs_partition[BFS_PARTITION_C].max_sectors_per_file   = BFS_MAX_NUMBER_OF_SECTORS_PER_FILE_PARTITION_C;
    f_bfs_partition[BFS_PARTITION_C].bfs_status             = BFS_READY;
    f_bfs_partition[BFS_PARTITION_C].max_memory_allocated   = BFS_MAX_MEMORY_ALLOCATED_PARTITION_C;
    f_bfs_partition[BFS_PARTITION_C].max_file_size          = BFS_MAX_FILE_SIZE_PARTITION_C;

#ifndef ENABLE_XTV_CMM_RUNTIME_MEMORY_SUPPORT    
    f_bfs_partition[BFS_PARTITION_C].free_sector.Push   = BFSSectorPush;
    f_bfs_partition[BFS_PARTITION_C].free_sector.Pop    = BFSSectorPop;
    f_bfs_partition[BFS_PARTITION_C].free_sector.item_count = 0;
    f_bfs_partition[BFS_PARTITION_C].free_sector.top        = NULL;
#endif

#ifdef ENABLE_XTV_CMM_RUNTIME_MEMORY_SUPPORT
	f_bfs_partition[BFS_PARTITION_C].is_cmm_alloc                  = FALSE;
#endif
    temp_offset = 0;


    for (indx = 0; indx < BFS_MAX_NUMBER_OF_SECTORS_PARTITION_C; indx++)
    {
        ReleaseSector(&(f_bfs_partition[BFS_PARTITION_C]),
                        ( (SECTOR_LINKABLE *)(&f_c_drv_sector[temp_offset])));
        temp_offset += ((BFS_SECTOR_SIZE_PARTITION_C + sizeof(FILE_SECTOR)) >> 2);
    }

    temp_offset = 0;

    for (indx = 0; indx < BFS_MAX_NUM_FILES_PARTITION_C; indx++)
    {
        f_partitionC_file_list[indx].sectorTable    =
                    &f_c_drv_fst[temp_offset];
        temp_offset += BFS_MAX_NUMBER_OF_SECTORS_PER_FILE_PARTITION_C;
        f_partitionC_file_list[indx].fname[0] = '\0';
        f_partitionC_file_list[indx].offset = 0;
        f_partitionC_file_list[indx].mode   = UNALLOCATED;
        f_partitionC_file_list[indx].partition  = &f_bfs_partition[BFS_PARTITION_C];
    }

    BFS_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE, "BFSInit",
        "BFS_PARTITION_C_NUM_SECTORS:%ld; stack:%ld",
        f_bfs_partition[BFS_PARTITION_C].number_of_sectors,
        f_bfs_partition[BFS_PARTITION_C].free_sector.item_count ));

}
#endif

/*******************************************************************************
*
*    Function Name : BFS_Init_PartitionD
*    Description   : This function would initializes the partition D
*    Parameters    :
*    Changes       :
*    Returns       :
*
******************************************************************************/
#if (BFS_MAX_MEMORY_ALLOCATED_PARTITION_D != 0)
static void BFS_Init_PartitionD(void)
{
    ULONG indx = 0;
    ULONG temp_offset = 0;

    f_bfs_partition[BFS_PARTITION_D].drive[0] = 'd';
    f_bfs_partition[BFS_PARTITION_D].drive[1] = ':';
    f_bfs_partition[BFS_PARTITION_D].drive[2] = '\0';

    f_bfs_partition[BFS_PARTITION_D].mutex = OSSemCreate(1);

    f_bfs_partition[BFS_PARTITION_D].sector_size            = BFS_SECTOR_SIZE_PARTITION_D;
    f_bfs_partition[BFS_PARTITION_D].number_of_sectors      = BFS_MAX_NUMBER_OF_SECTORS_PARTITION_D;
    f_bfs_partition[BFS_PARTITION_D].max_no_of_files        = BFS_MAX_NUM_FILES_PARTITION_D;
    f_bfs_partition[BFS_PARTITION_D].max_sectors_per_file   = BFS_MAX_NUMBER_OF_SECTORS_PER_FILE_PARTITION_D;
    f_bfs_partition[BFS_PARTITION_D].bfs_status             = BFS_READY;
    f_bfs_partition[BFS_PARTITION_D].max_memory_allocated   = BFS_MAX_MEMORY_ALLOCATED_PARTITION_D;
    f_bfs_partition[BFS_PARTITION_D].max_file_size          = BFS_MAX_FILE_SIZE_PARTITION_D;

#ifndef ENABLE_XTV_CMM_RUNTIME_MEMORY_SUPPORT
    f_bfs_partition[BFS_PARTITION_D].free_sector.Push   = BFSSectorPush;
    f_bfs_partition[BFS_PARTITION_D].free_sector.Pop    = BFSSectorPop;
    f_bfs_partition[BFS_PARTITION_D].free_sector.item_count = 0;
    f_bfs_partition[BFS_PARTITION_D].free_sector.top        = NULL;
#endif

#ifdef ENABLE_XTV_CMM_RUNTIME_MEMORY_SUPPORT
	f_bfs_partition[BFS_PARTITION_D].is_cmm_alloc                  = FALSE;

#endif
    temp_offset = 0;

    for (indx = 0; indx < BFS_MAX_NUMBER_OF_SECTORS_PARTITION_D; indx++)
    {
        ReleaseSector(&(f_bfs_partition[BFS_PARTITION_D]),
                        ( (SECTOR_LINKABLE *)(&f_d_drv_sector[temp_offset])));
        temp_offset += ((BFS_SECTOR_SIZE_PARTITION_D + sizeof(FILE_SECTOR)) >> 2);
    }

    temp_offset = 0;

    for (indx = 0; indx < BFS_MAX_NUM_FILES_PARTITION_D; indx++)
    {
        f_partitionD_file_list[indx].sectorTable    =
                    &f_d_drv_fst[temp_offset];
        temp_offset += BFS_MAX_NUMBER_OF_SECTORS_PER_FILE_PARTITION_D;
        f_partitionD_file_list[indx].fname[0] = '\0';
        f_partitionD_file_list[indx].offset = 0;
        f_partitionD_file_list[indx].mode   = UNALLOCATED;
        f_partitionD_file_list[indx].partition  = &f_bfs_partition[BFS_PARTITION_D];
    }

    BFS_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE, "BFSInit",
        "BFS_PARTITION_D_NUM_SECTORS:%ld; stack:%ld",
        f_bfs_partition[BFS_PARTITION_D].number_of_sectors,
        f_bfs_partition[BFS_PARTITION_D].free_sector.item_count ));

}
#endif


/*******************************************************************************
*
*    Function Name : BFSInit
*    Description   : Refer to the Function Declaration in the header file for
*                    detailed description.
*    Parameters    :
*    Changes       :
*    Returns       :
*
******************************************************************************/
void BFSInit(void)
{
    ULONG partition_indx = 0;

    BFS_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE, "BFSInit","START "));

    for(partition_indx = 0;partition_indx < BFS_MAX_NO_OF_PARTITIONS;partition_indx++)
    {
        switch(partition_indx)
        {
            case BFS_PARTITION_A:
            {
#if (BFS_MAX_MEMORY_ALLOCATED_PARTITION_A != 0)
                BFS_Init_PartitionA();
#endif
                break;
            }/* end case */

            case BFS_PARTITION_B:
            {
#if (BFS_MAX_MEMORY_ALLOCATED_PARTITION_B != 0)
                BFS_Init_PartitionB();
#endif
                break;
            }
            case BFS_PARTITION_C:
            {
#if (BFS_MAX_MEMORY_ALLOCATED_PARTITION_C != 0)
                BFS_Init_PartitionC();
#endif
                break;
            }
            case BFS_PARTITION_D:
            {
#if (BFS_MAX_MEMORY_ALLOCATED_PARTITION_D != 0)
                BFS_Init_PartitionD();
#endif
                break;
            }
            /* PARTITION DIVERSITY - ADDING OF NEW PARTITION should be handled here
               Partition List as of now - Partition A, B ,C, D */
            default:
                break;
        }
    }

    BFS_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE, "BFSInit","END "));
}

/*******************************************************************************
*
*    Function Name : GetFreeSector
*    Description   : Refer to the Function Declaration in the header file for
*                    detailed description.
*    Parameters    :
*    Changes       :
*    Returns       :
*
******************************************************************************/
static SECTOR_LINKABLE* GetFreeSector(BFS_PARTITION *bfs_partition_handle)
{
    SECTOR_LINKABLE *node = NULL;

    if(NULL != bfs_partition_handle)
    {
        BFS_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE, "GetFreeSector",
            "Entry: bfs_partition_handle:0x%x", bfs_partition_handle ));

#ifndef ENABLE_XTV_CMM_RUNTIME_MEMORY_SUPPORT
        node = (bfs_partition_handle->free_sector.Pop)(&(bfs_partition_handle->free_sector));
#endif
#ifdef ENABLE_XTV_CMM_RUNTIME_MEMORY_SUPPORT
  		if(bfs_partition_handle->is_cmm_alloc == TRUE)
        {
            node = bfs_partition_handle->mem_op.sector_dyn_alloc.Pop(bfs_partition_handle->sector_size);
        }
        else
        {
            node = (bfs_partition_handle->mem_op.free_sector.Pop)(&(bfs_partition_handle->mem_op.free_sector));
        }
#endif

        if ( node == NULL )
        {
            BFS_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE, "GetFreeSector",
                      "No more sectors available" ));

            SET_BFS_STATUS ( bfs_partition_handle->bfs_status, BFS_NO_MEMORY_AVAILABLE );
        }
        else
        {
            bfs_partition_handle->free_memory_available -= bfs_partition_handle->sector_size;

            BFS_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE, "GetFreeSector",
            "exit: sector size : %lu free_memory_available : %lu",
            bfs_partition_handle->sector_size, bfs_partition_handle->free_memory_available ));
        }
    }
    else
    {
        BFS_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE, "GetFreeSector",
        "SUSPICIOUS!!! bfs_partition_handle is NULL"));
    }

    return node;
}



/*******************************************************************************
*
*    Function Name : ReleaseSector
*    Description   : Refer to the Function Declaration in the header file for
*                    detailed description.
*    Parameters    :
*    Changes       :
*    Returns       :
*
******************************************************************************/
static void ReleaseSector(BFS_PARTITION *bfs_partition_handle,SECTOR_LINKABLE* sector_to_free)
{
    if ( (NULL != bfs_partition_handle) && (NULL != sector_to_free) )
    {
        BFS_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE, "ReleaseSector",
        "Entry: bfs_partition_handle:0x%x; sector_to_free:0x%x", bfs_partition_handle, sector_to_free ));

#ifndef ENABLE_XTV_CMM_RUNTIME_MEMORY_SUPPORT
        (bfs_partition_handle->free_sector.Push)(
            &(bfs_partition_handle->free_sector),sector_to_free);
#endif

#ifdef ENABLE_XTV_CMM_RUNTIME_MEMORY_SUPPORT
 		if(bfs_partition_handle->is_cmm_alloc == TRUE)
        {
            (bfs_partition_handle->mem_op.sector_dyn_alloc.Push)(sector_to_free);
        }
        else
        {
            (bfs_partition_handle->mem_op.free_sector.Push)(&(bfs_partition_handle->mem_op.free_sector),sector_to_free);
        }
#endif
        bfs_partition_handle->free_memory_available += bfs_partition_handle->sector_size;

        BFS_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE, "ReleaseSector",
        "free sector : 0x%x exit: sector size : %lu free_memory_available : %lu",bfs_partition_handle->free_sector,
        bfs_partition_handle->sector_size, bfs_partition_handle->free_memory_available ));
    }
    else
    {
        BFS_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE, "ReleaseSector",
        "SUSPICIOUS!!! bfs_partition_handle sector_to_free pointers are NULL"));
    }
}

/*******************************************************************************
*
*    Function Name : BFS_API_Open
*    Description   : Refer to the Function Declaration in the header file for
*                    detailed description.
*    Parameters    :
*    Changes       :
*    Returns       :
*
******************************************************************************/
BFS_FILE* BFS_API_Open(const char *fname, BFS_FILE_MODE_SUPPORTED requested_mode)
{
    int indx;
    int temp_index = 0;
    int first_free_index = BFS_VALUE_INVALID;
    int file_found_index = BFS_VALUE_INVALID;
    BFS_FILE_INFO *temp = NULL;
    UBYTE partition_index = 0;
    BFS_PARTITION_TYPE bfs_partition_type = BFS_PARTITION_INVALID;
    BFS_PARTITION* bfs_partition = NULL;
    BFS_FILE_INFO* bfs_file_partition = NULL;

    BFS_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE, "BFS_API_Open",
              "Entry: fname:%s; requested_mode:%d", fname, requested_mode ));


    if((NULL != fname) && (strlen(fname) < BFS_MAX_FILE_NAME_LEN))
    {
        bfs_partition_type = BFS_Identify_Partition(fname);

        switch (bfs_partition_type)
        {
            case BFS_PARTITION_A:
#if (BFS_MAX_MEMORY_ALLOCATED_PARTITION_A != 0)
                bfs_partition = &f_bfs_partition[BFS_PARTITION_A];
                bfs_file_partition = f_partitionA_file_list;
                partition_index = (UBYTE)BFS_PARTITION_A;
#endif
                break;
            case BFS_PARTITION_B:
#if (BFS_MAX_MEMORY_ALLOCATED_PARTITION_B != 0)
                bfs_partition = &f_bfs_partition[BFS_PARTITION_B];
                bfs_file_partition = f_partitionB_file_list;
                partition_index = (UBYTE)BFS_PARTITION_B;
#endif
                break;
            case BFS_PARTITION_C:
#if (BFS_MAX_MEMORY_ALLOCATED_PARTITION_C != 0)
                bfs_partition = &f_bfs_partition[BFS_PARTITION_C];
                bfs_file_partition = f_partitionC_file_list;
                partition_index = (UBYTE)BFS_PARTITION_C;
#endif
                break;
            case BFS_PARTITION_D:
#if (BFS_MAX_MEMORY_ALLOCATED_PARTITION_D!= 0)
                bfs_partition = &f_bfs_partition[BFS_PARTITION_D];
                bfs_file_partition = f_partitionD_file_list;
                partition_index = (UBYTE)BFS_PARTITION_D;
#endif
                break;
            /* PARTITION DIVERSITY - ADDING OF NEW PARTITION should be handled here
               Partition List as of now - Partition A, B ,C, D*/

            default:
                break;

        }

        if((NULL != bfs_partition) && (NULL != bfs_file_partition))
        {
            BFSSemPend (bfs_partition->mutex);

            /*
             * 1. Linear search the list for the given fname.
             * 2. Remeber the first indx which is unallocated. This will be used
                  a. If the filename is not in our list and
                  b. the request is to create the file.
             * 3. If the file with the given name is found, remember indx and break.
             */

            for (indx = 0; indx < (bfs_partition->max_no_of_files) ; indx++)
            {
                if(bfs_file_partition[indx].mode != UNALLOCATED)
                {
                    if( strcmp( fname, bfs_file_partition[indx].fname ) == 0 )
                    {
                        file_found_index = indx;
                        break;
                    }
                }

                else if ( first_free_index == BFS_VALUE_INVALID )
                {
                    first_free_index = indx;
                }
            }

            if ( file_found_index != BFS_VALUE_INVALID )
            { /* We have found the file with the given name. */
                if ( bfs_file_partition[indx].mode == CLOSED )
                {
                    temp         = &(bfs_file_partition[indx]);
                    temp->offset = 0;

                    /*
                    requested_mode should be one of the following
                            READONLY,
                            WRITEONLY,
                            READWRITE_WRITE_FROM_EOF,
                            READWRITE_WRITE_FROM_BEGINNING,
                            READ_WRITE_ONLY
                    */
                    if(( requested_mode > CLOSED ) &&
                       ( requested_mode < BFS_FILE_MODE_SUPPORTED_END))
                    {
                        temp->mode = requested_mode;
                    }

                    switch ( requested_mode )
                    {
                        case READONLY:
                        case READ_WRITE_ONLY:
                            break;

                        case READWRITE_WRITE_FROM_EOF:
                            temp->offset = temp->size;
                            SET_BFS_STATUS ( bfs_partition->bfs_status, BFS_FILE_OP_SUCCESS );
                            break;

                        case WRITEONLY:
                        case READWRITE_WRITE_FROM_BEGINNING:
                            for ( temp_index = 0; \
                                  temp_index < bfs_partition->max_sectors_per_file; \
                                  temp_index++)
                            {
                                if ( (temp->sectorTable)[temp_index] != NULL )
                                {
                                    /* Release all sectors allocated to this file */
                                  ReleaseSector(((BFS_PARTITION*)(temp->partition)) , ((SECTOR_LINKABLE *)((temp->sectorTable[temp_index]))));

                                }
                                /* TODO */
                                (temp->sectorTable)[temp_index] = NULL;
                            }

                            temp->created_time = OSTimeGet();
                            temp->size = 0; /* Truncate the file in this mode */
                            SET_BFS_STATUS ( bfs_partition->bfs_status, BFS_FILE_OP_SUCCESS );
                            break;

                        default:
                            SET_BFS_STATUS ( bfs_partition->bfs_status, BFS_ILLEGAL_PARAMETERS );
                            temp = NULL;
                            break;
                    }
                }
                else
                {
                    SET_BFS_STATUS ( bfs_partition->bfs_status, BFS_MULTIPLE_OPENS_NOT_SUPPORTED );
                }
            }
            else if ( ( first_free_index != BFS_VALUE_INVALID ) &&
                      ( ( requested_mode == WRITEONLY ) ||
                        ( requested_mode == READWRITE_WRITE_FROM_EOF ) ||
                        ( requested_mode == READWRITE_WRITE_FROM_BEGINNING ) ) )
            { /* We have not found the file name in our list and the request is for creation. */

                temp               = &(bfs_file_partition[first_free_index]);

                temp->offset       = 0;
                temp->size         = 0;
                strcpy(temp->fname,fname);
                temp->created_time = OSTimeGet();
                temp->mode = requested_mode;
                temp->partition = (BFS_PARTITION*)(&f_bfs_partition[partition_index]);

                for (temp_index = 0; temp_index < ((BFS_PARTITION*)(temp->partition))->max_sectors_per_file; temp_index++)
                {
                    temp->sectorTable[temp_index] = NULL;
                }

                SET_BFS_STATUS ( bfs_partition->bfs_status, BFS_FILE_OP_SUCCESS );

                BFS_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE, "BFS_API_Open",
                      "first_free_index : 0x%x; bfs status :%d", first_free_index, bfs_partition->bfs_status ));

            }
            else
            {
                if ( file_found_index == BFS_VALUE_INVALID )
                {
                    if ( first_free_index == BFS_VALUE_INVALID )
                    {
                        SET_BFS_STATUS ( bfs_partition->bfs_status, BFS_MAX_FILES_SUPPORTED_ALREADY );
                    }

                    else
                    {
                        SET_BFS_STATUS ( bfs_partition->bfs_status, BFS_ILLEGAL_FILE_OP_MODE );
                    }
                }
            }


            BFS_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE, "BFS_API_Open",
                  "Exit: temp:0x%x; bfs status :%d", temp, bfs_partition->bfs_status ));

            BFSSemPost(bfs_partition->mutex);
        }
        else
        {
            BFS_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE, "BFS_API_Open",
                  "SUSPICIOUS!!! Partition or/and File Pointers are NULL"));
        }
    }
    else
    {
        BFS_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE, "BFS_API_Open",
              "SUSPICIOUS!!! either fname is NULL or filename lengthe is longer than %d"
                                            ,BFS_MAX_FILE_NAME_LEN));
    }

    return ( (BFS_FILE *)temp );

}

/*******************************************************************************
*
*    Function Name : BFS_API_Close
*    Description   : Refer to the Function Declaration in the header file for
*                    detailed description.
*    Parameters    :
*    Changes       :
*    Returns       :
*
******************************************************************************/
int BFS_API_Close(BFS_FILE *bfs_file_pointer)
{
    int return_value = BFS_VALUE_INVALID;
    BFS_FILE_INFO *file_pointer = (BFS_FILE_INFO *)bfs_file_pointer;

    if ( (file_pointer != NULL) && (NULL != ((BFS_PARTITION*)(file_pointer->partition)) ))
    {
        BFSSemPend(((BFS_PARTITION*)(file_pointer->partition))->mutex);

        SET_BFS_STATUS ( ((BFS_PARTITION*)(file_pointer->partition))->bfs_status ,
                                                    BFS_ILLEGAL_FILE_OP_MODE );

        if ( file_pointer->mode != UNALLOCATED)
        {
            BFS_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE, "BFS_API_Close",
            "Entry: fname:%s; curr_mode:%d", file_pointer->fname, file_pointer->mode ));

            file_pointer->mode = CLOSED;  /* Set mode of file to CLOSED */
            file_pointer->offset = 0;     /* Reset the offset */
            return_value = OK;
            SET_BFS_STATUS (((BFS_PARTITION*)(file_pointer->partition))->bfs_status ,
                                                        BFS_FILE_OP_SUCCESS );
        }

        BFS_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE,
        "BFS_API_Close","Exit: return_value:%d; f_last_err_status:%d",
        return_value, ((BFS_PARTITION*)(file_pointer->partition))->bfs_status ));

        BFSSemPost(((BFS_PARTITION*)(file_pointer->partition))->mutex);

    }
    else
    {
        BFS_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE,
        "BFS_API_Close","SUSPICIOUS!!!  file_pointer is NULL : return_value:%d",return_value ));
    }

    return ( return_value );
}


/*******************************************************************************
*
*    Function Name : BFS_API_Flush
*    Description   : Refer to the Function Declaration in the header file for
*                    detailed description.
*    Parameters    :
*    Changes       :
*    Returns       :
*
******************************************************************************/
int BFS_API_Flush(const BFS_FILE *bfs_file_pointer)
{
    int return_value = BFS_VALUE_INVALID;
    BFS_FILE_INFO *file_pointer = (BFS_FILE_INFO *)bfs_file_pointer;

   if ( (file_pointer != NULL) && (NULL != ((BFS_PARTITION*)(file_pointer->partition))) )
    {
        BFSSemPend(((BFS_PARTITION*)(file_pointer->partition))->mutex);

        SET_BFS_STATUS(((BFS_PARTITION*)(file_pointer->partition))->bfs_status ,
                                                    BFS_ILLEGAL_FILE_OP_MODE );

        if ( ( file_pointer->mode != UNALLOCATED ) &&
             ( file_pointer->mode != CLOSED ) )
        {
            return_value = OK;
            SET_BFS_STATUS (((BFS_PARTITION*)(file_pointer->partition))->bfs_status ,
                                                    BFS_FILE_OP_SUCCESS );
        }
        BFSSemPost(((BFS_PARTITION*)(file_pointer->partition))->mutex);

    }
    else
    {
        BFS_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE,
        "BFS_API_Flush","SUSPICIOUS!!!  file_pointer is NULL : return_value:%d",return_value ));
    }

    return ( return_value );
}


/*******************************************************************************
*
*    Function Name : BFS_API_Write
*    Description   : Refer to the Function Declaration in the header file for
*                    detailed description.
*    Parameters    :
*    Changes       :
*    Returns       :
*
******************************************************************************/
int BFS_API_Write(UBYTE *buf,int size, BFS_FILE *bfs_file_pointer)
{
    int        indx;
    int        return_value = 0;
    int        bytes_to_write = 0;
    USHORT     tmp_indx;
    int        present_cycle_bytes_to_write = 0;
    int        bytes_already_written = 0;
    UBYTE      *data_ptr = NULL;
    USHORT     sector_to_access = 0;
    BFS_FILE_INFO *file_pointer = (BFS_FILE_INFO *)bfs_file_pointer;

    if ((NULL != buf) &&
        (NULL != file_pointer) &&
        (NULL != ((BFS_PARTITION*)(file_pointer->partition))))
    {
        BFS_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE, "BFS_API_Write",
                  "Entry: fname:%s; bytes_to_write:%d",
                  file_pointer->fname, size ));

        BFSSemPend (((BFS_PARTITION*)(file_pointer->partition))->mutex);


        /* Calculate which sector you got to access */
        sector_to_access = ( file_pointer->offset / (((BFS_PARTITION*)(file_pointer->partition))->sector_size));

        if (( file_pointer->mode != UNALLOCATED ) &&
             ( file_pointer->mode != CLOSED ) )
        {
            if (( file_pointer->mode == READONLY ) ||
                ( sector_to_access >= ((BFS_PARTITION*)(file_pointer->partition))->max_sectors_per_file) ||
                (( bytes_to_write = size ) == 0 ))
            {
                return_value = 0;
                SET_BFS_STATUS ( ((BFS_PARTITION*)(file_pointer->partition))->bfs_status,
                                                            BFS_ILLEGAL_FILE_OP_MODE );
            }
            else
            {
                return_value = BFS_VALUE_INVALID;
            }

            /* See if we have seeked far away and trying to write
             * if so, got to fill the gap(if any) first.
             */

            BFS_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE, "BFS_API_Write",
                      "file_pointer : 0x%x sector_to_access : %u size : %lu",file_pointer,
                      sector_to_access, size ));


            for ( indx = sector_to_access; \
                  ( (indx >= 0 ) && ( return_value == BFS_VALUE_INVALID ) );\
                  indx-- )
            {
                if(file_pointer->sectorTable[indx] == NULL)
                {
                    file_pointer->sectorTable[indx] = (FILE_SECTOR *)GetFreeSector(((BFS_PARTITION*)(file_pointer->partition)));

                    if ( file_pointer->sectorTable[indx] == NULL )
                    { /* so release all the sectors allocated in this loop */

                        for ( tmp_indx = ( indx + 1 ); \
                              tmp_indx <= sector_to_access; \
                              tmp_indx++)
                        {
                            if(file_pointer->sectorTable[tmp_indx] != NULL)
                            {
                                ReleaseSector(((BFS_PARTITION*)(file_pointer->partition)), ((SECTOR_LINKABLE *)(file_pointer->sectorTable[tmp_indx])));
                                /* reset the corresponding index in the sectorTable to NULL */
                                file_pointer->sectorTable[tmp_indx] = NULL;
                            }
                        }
                        return_value = 0;
                    }
                }
                else
                {
                    SET_BFS_STATUS ( ((BFS_PARTITION*)(file_pointer->partition))->bfs_status,
                                     BFS_NO_MEMORY_AVAILABLE );
                    break;
                }
            }

            while ( ( bytes_already_written < bytes_to_write ) &&
                    ( return_value == BFS_VALUE_INVALID ) &&
                    ( file_pointer->size < ((BFS_PARTITION*)(file_pointer->partition))->max_file_size) )
            {
                sector_to_access = ( file_pointer->offset / (((BFS_PARTITION*)(file_pointer->partition))->sector_size) );

                if( file_pointer->sectorTable[sector_to_access] == NULL )
                {
                    file_pointer->sectorTable[sector_to_access] = (FILE_SECTOR *)GetFreeSector(((BFS_PARTITION*)(file_pointer->partition)));

                    if ( file_pointer->sectorTable[sector_to_access] == NULL )
                    {
                        SET_BFS_STATUS ( ((BFS_PARTITION*)(file_pointer->partition))->bfs_status,
                                         BFS_NO_MEMORY_AVAILABLE );
                        break;
                    }
                }

                if ( ( bytes_to_write - bytes_already_written ) < \
                    ( (((BFS_PARTITION*)(file_pointer->partition))->sector_size) -
                       BYTES_IN_SECTOR( (file_pointer->offset), (((BFS_PARTITION*)(file_pointer->partition))->sector_size)) ) )
                {
                    present_cycle_bytes_to_write = ( bytes_to_write - bytes_already_written );
                }
                else
                {
                    present_cycle_bytes_to_write = \
                        ((((BFS_PARTITION*)(file_pointer->partition))->sector_size) -
                            BYTES_IN_SECTOR((file_pointer->offset), (((BFS_PARTITION*)(file_pointer->partition))->sector_size)));
                }

                data_ptr = (UBYTE *)file_pointer->sectorTable[sector_to_access];

                data_ptr = data_ptr + sizeof(FILE_SECTOR) + BYTES_IN_SECTOR(file_pointer->offset, ((BFS_PARTITION*)(file_pointer->partition))->sector_size);

                memcpy(data_ptr, &(buf[bytes_already_written]),
                       present_cycle_bytes_to_write);

                file_pointer->offset += present_cycle_bytes_to_write;

                if ( file_pointer->offset > file_pointer->size )
                {
                    file_pointer->size = file_pointer->offset;
                }

                SET_BFS_STATUS ( ((BFS_PARTITION*)(file_pointer->partition))->bfs_status,
                                BFS_FILE_OP_SUCCESS );

                bytes_already_written += present_cycle_bytes_to_write;

            }

            return_value = bytes_already_written;
        }
        else
        {
            SET_BFS_STATUS (((BFS_PARTITION*)(file_pointer->partition))->bfs_status,
                           BFS_ILLEGAL_FILE_OP_MODE);
        }

        BFS_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE, "BFS_API_Write",
                      "Exit: bytes_written:%d; f_last_err_status:%d",
            return_value, ((BFS_PARTITION*)(file_pointer->partition))->bfs_status ));

        BFSSemPost (((BFS_PARTITION*)(file_pointer->partition))->mutex);

    }
    else
    {
        BFS_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE,
        "BFS_API_Write","SUSPICIOUS!!! file_pointer and partition pointers are NULL : return_value:%d",return_value ));
    }

    return ( return_value );
}

/*******************************************************************************
*
*    Function Name : BFS_API_Read
*    Description   : Refer to the Function Declaration in the header file for
*                    detailed description.
*    Parameters    :
*    Changes       :
*    Returns       :
*
******************************************************************************/
int BFS_API_Read(UBYTE* buf, int size, BFS_FILE *bfs_file_pointer)
{
    int bytes_to_read = 0;
    int bytes_already_read = 0;
    int return_value = BFS_VALUE_INVALID;
    int present_cycle_bytes_to_read = 0;
    UBYTE *data_ptr = NULL;
    USHORT sector_to_access = 0;
    BFS_FILE_INFO *file_pointer = (BFS_FILE_INFO *)bfs_file_pointer;

    if ( (NULL != file_pointer) && (NULL != ((BFS_PARTITION*)(file_pointer->partition))) && (NULL != buf) )
    {
        BFSSemPend (((BFS_PARTITION*)(file_pointer->partition))->mutex);

        if ( ( file_pointer->mode != UNALLOCATED ) && ( file_pointer->mode != CLOSED ) )
        { /* The file must be present and should not be closed */
            BFS_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE, "BFS_API_Read",
                      "Entry: size_to_read:%d; filename:%s",
                      size, file_pointer->fname ));

            if (( file_pointer->mode == WRITEONLY ) ||    /* The file must be in ReadOnly or ReadWrite. */
                (( bytes_to_read = size ) == 0))
            {
                return_value = 0;
                SET_BFS_STATUS (((BFS_PARTITION*)(file_pointer->partition))->bfs_status,
                                BFS_ILLEGAL_FILE_OP_MODE );
            }


            if( file_pointer->offset >= file_pointer->size )  /* We should not already be at the EoF. */
            {
                return_value = 0;
                SET_BFS_STATUS (((BFS_PARTITION*)(file_pointer->partition))->bfs_status,
                                BFS_EOF_REACHED );
            }

            if ( ( file_pointer->offset + bytes_to_read ) >= file_pointer->size ) /* No of bytes to read must be within EoF. */
            {  /* If request is more than available, give only as much is available. */
                bytes_to_read = file_pointer->size - file_pointer->offset;
            }

            if ( return_value == BFS_VALUE_INVALID ) /* This means that all the params and conditions are satisfied. */
            {
                sector_to_access = ( file_pointer->offset / (((BFS_PARTITION*)(file_pointer->partition))->sector_size) );

                while ( ( bytes_already_read < bytes_to_read ) &&
                        ( file_pointer->sectorTable[sector_to_access] != NULL ) )
                {
                    data_ptr = (UBYTE *)file_pointer->sectorTable[sector_to_access];
                    data_ptr = data_ptr + sizeof(FILE_SECTOR) + BYTES_IN_SECTOR( file_pointer->offset,((BFS_PARTITION*)(file_pointer->partition))->sector_size);


                    /* Calculate how many bytes to read in this cycle */
                    if ( ( bytes_to_read - bytes_already_read ) < ( (((BFS_PARTITION*)(file_pointer->partition))->sector_size) \
                        - (BYTES_IN_SECTOR( (file_pointer->offset) ,(((BFS_PARTITION*)(file_pointer->partition))->sector_size) )) ) )
                    {
                        present_cycle_bytes_to_read = (bytes_to_read - bytes_already_read);
                    }
                    else
                    {
                        present_cycle_bytes_to_read = ( (((BFS_PARTITION*)(file_pointer->partition))->sector_size) \
                            - (BYTES_IN_SECTOR( (file_pointer->offset), (((BFS_PARTITION*)(file_pointer->partition))->sector_size)) ) );
                    }

                    /* Read/copy data into buff given */
                    memcpy(((UBYTE*)&(buf[bytes_already_read])), data_ptr, present_cycle_bytes_to_read);

                    file_pointer->offset += present_cycle_bytes_to_read;

                    bytes_already_read += present_cycle_bytes_to_read;

                    sector_to_access = ( file_pointer->offset / (((BFS_PARTITION*)(file_pointer->partition))->sector_size) );
                }

                SET_BFS_STATUS ( ((BFS_PARTITION*)(file_pointer->partition))->bfs_status,
                                BFS_FILE_OP_SUCCESS );

                return_value = bytes_already_read;
            }
        }
        else
        {
            SET_BFS_STATUS ( ((BFS_PARTITION*)(file_pointer->partition))->bfs_status,
                           BFS_ILLEGAL_FILE_OP_MODE );

        }

        BFS_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE, "BFS_API_Read",
              "Exit: bytes_read:%d; f_last_err_status:%d",
            return_value, ((BFS_PARTITION*)(file_pointer->partition))->bfs_status ));

        BFSSemPost (((BFS_PARTITION*)(file_pointer->partition))->mutex);

    }
    else
    {
        BFS_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE,
        "BFS_API_Read","SUSPICIOUS!!!  file_pointer is NULL : return_value:%d",return_value ));
    }

    return return_value;
}


/*******************************************************************************
*
*    Function Name : BFS_API_Seek
*    Description   : Refer to the Function Declaration in the header file for
*                    detailed description.
*    Parameters    :
*    Changes       :
*    Returns       :
*
******************************************************************************/
int BFS_API_Seek( BFS_FILE *bfs_file_pointer, ULONG offset, SEEK_TYPE origin)
{
    int resultant_offset = BFS_VALUE_INVALID;
    BFS_FILE_INFO *file_pointer = (BFS_FILE_INFO *)bfs_file_pointer;

    if ( (NULL != file_pointer) && (NULL != ((BFS_PARTITION*)(file_pointer->partition))))
    {
        BFSSemPend (((BFS_PARTITION*)(file_pointer->partition))->mutex);

        SET_BFS_STATUS(((BFS_PARTITION*)(file_pointer->partition))->bfs_status,
                        BFS_ILLEGAL_FILE_OP_MODE);

        if ( ( file_pointer->mode != UNALLOCATED) && ( file_pointer->mode != CLOSED ) )
        {
            if ( origin == SEEK_FROM_FILE_BEGIN )
            {
                resultant_offset = offset;
            }
            else if ( origin == SEEK_FROM_CURR_OFFSET )
            {
                resultant_offset = file_pointer->offset + offset;
            }
            else if ( origin == SEEK_FROM_FILE_END )
            {
                resultant_offset = file_pointer->size + offset;
            }
        }

        if ( resultant_offset != BFS_VALUE_INVALID )
        {
            file_pointer->offset = resultant_offset; /* Update the offset */
            resultant_offset = OK;

            SET_BFS_STATUS(((BFS_PARTITION*)(file_pointer->partition))->bfs_status,
                        BFS_FILE_OP_SUCCESS );
        }

        BFS_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE, "BFS_API_Seek",
            "Exit: resultant_offset:%d; f_last_err_status:%d",
            resultant_offset, (((BFS_PARTITION*)((BFS_FILE_INFO *)file_pointer)->partition))->bfs_status ));

            BFSSemPost (((BFS_PARTITION*)(file_pointer->partition))->mutex);

    }
    else
    {
        BFS_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE, "BFS_API_Seek",
            "SUSPICIOUS!!! file_pointer is NULL : resultant_offset:%d ",resultant_offset));
    }

    return ( resultant_offset );
}


/*******************************************************************************
*
*    Function Name : BFS_API_Tell
*    Description   : Refer to the Function Declaration in the header file for
*                    detailed description.
*    Parameters    :
*    Changes       :
*    Returns       :
*
******************************************************************************/
int BFS_API_Tell(BFS_FILE *bfs_file_pointer)
{
    BFS_FILE_INFO *file_pointer = (BFS_FILE_INFO *)bfs_file_pointer;
    int return_value = BFS_VALUE_INVALID;

    if ( (NULL !=file_pointer) && (NULL != ((BFS_PARTITION*)(file_pointer->partition)) ))
    {
        BFSSemPend (((BFS_PARTITION*)(file_pointer->partition))->mutex);

        SET_BFS_STATUS (((BFS_PARTITION*)(file_pointer->partition))->bfs_status,
                        BFS_ILLEGAL_FILE_OP_MODE );

        if ( ( file_pointer->mode != UNALLOCATED ) &&
             ( file_pointer->mode != CLOSED ) )
        {
            return_value = file_pointer->offset;
            SET_BFS_STATUS (((BFS_PARTITION*)(file_pointer->partition))->bfs_status,
                            BFS_FILE_OP_SUCCESS );
        }
        BFS_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE, "BFS_API_Tell",
        "bytes_read:%d; f_last_err_status:%d",
            return_value, ((BFS_PARTITION*)(file_pointer->partition))->bfs_status ));

            BFSSemPost (((BFS_PARTITION*)(file_pointer->partition))->mutex);
    }
    else
    {
        BFS_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE, "BFS_API_Tell",
            "SUSPICIOUS!!! file pointer is NULL"));
    }

    return ( return_value );
}

/*******************************************************************************
*
*    Function Name : BFS_API_Delete
*    Description   : Refer to the Function Declaration in the header file for
*                    detailed description.
*    Parameters    :
*    Changes       :
*    Returns       :
*
******************************************************************************/
int BFS_API_Delete(char *fname)
{
    int file_index = BFS_VALUE_INVALID;
    int temp_index = BFS_VALUE_INVALID;
    int return_value = BFS_VALUE_INVALID;
    BFS_FILE_INFO *temp = NULL;
    BFS_PARTITION_TYPE bfs_partition_type = BFS_PARTITION_INVALID;
    BFS_PARTITION* bfs_partition = NULL;
    BFS_FILE_INFO* bfs_file_partition = NULL;

    if ( fname != NULL )
    {
        BFS_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE, "BFS_API_Delete", "Entry: fname:%s", fname ));

        bfs_partition_type = BFS_Identify_Partition(fname);

        switch (bfs_partition_type)
        {
            case BFS_PARTITION_A:
#if (BFS_MAX_MEMORY_ALLOCATED_PARTITION_A != 0)
                bfs_partition = &f_bfs_partition[BFS_PARTITION_A];
                bfs_file_partition = f_partitionA_file_list;
#endif
                break;
            case BFS_PARTITION_B:
#if (BFS_MAX_MEMORY_ALLOCATED_PARTITION_B != 0)
                bfs_partition = &f_bfs_partition[BFS_PARTITION_B];
                bfs_file_partition = f_partitionB_file_list;
#endif
                break;
            case BFS_PARTITION_C:
#if (BFS_MAX_MEMORY_ALLOCATED_PARTITION_C != 0)
                bfs_partition = &f_bfs_partition[BFS_PARTITION_C];
                bfs_file_partition = f_partitionC_file_list;
#endif
                break;
            case BFS_PARTITION_D:
#if (BFS_MAX_MEMORY_ALLOCATED_PARTITION_D != 0)
                bfs_partition = &f_bfs_partition[BFS_PARTITION_D];
                bfs_file_partition = f_partitionD_file_list;
#endif
                break;
            /* PARTITION DIVERSITY - ADDING OF NEW PARTITION should be handled here
               Partition List as of now - Partition A,B,C,D */

            default:
                break;
        }

        if((NULL != bfs_partition) && (NULL != bfs_file_partition))
        {
            BFSSemPend(bfs_partition->mutex);

            SET_BFS_STATUS (bfs_partition->bfs_status, BFS_ILLEGAL_FILE_OP_MODE );

            for (file_index = 0; file_index < (bfs_partition->max_no_of_files) ; file_index++)
            {
                if ( bfs_file_partition[file_index].mode != UNALLOCATED )
                {
                    if(strcmp(fname,bfs_file_partition[file_index].fname) == 0 )
                    {
                        break;
                    }
                }
            }

            if ( file_index < (bfs_partition->max_no_of_files) )
            {
                if ( bfs_file_partition[file_index].mode == CLOSED )
                {
                    temp           = &(bfs_file_partition[file_index]);

                    for ( temp_index = 0; temp_index < (bfs_partition->max_sectors_per_file); temp_index++)
                    { /* Release all sectors allocated to this file */
                        if ( temp->sectorTable[temp_index] != NULL )
                        {
                            ReleaseSector(((BFS_PARTITION*)(temp->partition)), ((SECTOR_LINKABLE *)(temp->sectorTable[temp_index])));
                            temp->sectorTable[temp_index] = NULL;
                        }
                    }

                    temp->fname[0] =  '\0';
                    temp->mode     = UNALLOCATED;
                    temp->offset   = 0;
                    temp->size     = 0;

                    return_value = OK;
                    SET_BFS_STATUS (bfs_partition->bfs_status, BFS_FILE_OP_SUCCESS );
                }
            }
            else
            {
                SET_BFS_STATUS (bfs_partition->bfs_status, BFS_ILLEGAL_PARAMETERS );
            }

            BFS_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE, "BFS_API_Delete",
              "return_value:%d; f_last_err_status:%d", return_value,
              bfs_partition->bfs_status ));

            BFSSemPost(bfs_partition->mutex);

        }
        else
        {
            BFS_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE, "BFS_API_Delete",
                  "SUSPICIOUS!!! Partition or/and File Pointers are NULL"));
        }

    }
    return ( return_value );
}

/*******************************************************************************
*
*    Function Name : BFS_API_Feof
*    Description   : Refer to the Function Declaration in the header file for
*                    detailed description.
*    Parameters    :
*    Changes       :
*    Returns       :
*
******************************************************************************/
int BFS_API_Feof(BFS_FILE *bfs_file_pointer)
{
    int return_value = BFS_VALUE_INVALID;
    BFS_FILE_INFO *file_pointer = (BFS_FILE_INFO *)bfs_file_pointer;

    if ( (NULL != file_pointer) && (NULL != ((BFS_PARTITION*)(file_pointer->partition))))
    {
        BFSSemPend (((BFS_PARTITION*)(file_pointer->partition))->mutex);

        if ( file_pointer->offset >= file_pointer->size )
        {
            return_value = BFS_VALUE_INVALID;
        }
        else
        {
            return_value = OK;
        }

        SET_BFS_STATUS (((BFS_PARTITION*)(file_pointer->partition))->bfs_status,BFS_FILE_OP_SUCCESS);

        BFSSemPost (((BFS_PARTITION*)(file_pointer->partition))->mutex);

    }
    else
    {
        BFS_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE, "BFS_API_Feof",
              "SUSPICIOUS!!! Partition or/and File Pointers are NULL"));
    }

    return ( return_value );
}


/*******************************************************************************
*
*    Function Name : BFS_API_Rename
*    Description   : Refer to the Function Declaration in the header file for
*                    detailed description.
*    Parameters    :
*                  :
*    Changes       :
*    Returns       :
*
******************************************************************************/
int BFS_API_Rename ( const char * oldname, const char * newname )
{
    int indx;
    int index_of_file_to_rename = BFS_VALUE_INVALID;
    int return_value = BFS_VALUE_INVALID;
    int index_of_same_name_file = BFS_VALUE_INVALID;
    BFS_PARTITION_TYPE bfs_partition_type = BFS_PARTITION_INVALID;
    BFS_PARTITION* bfs_partition = NULL;
    BFS_FILE_INFO* bfs_file_partition = NULL;

    if ( ( oldname != NULL ) &&
         ( newname != NULL ) )
    {
        bfs_partition_type = BFS_Identify_Partition(oldname);

        switch (bfs_partition_type)
        {
            case BFS_PARTITION_A:
#if (BFS_MAX_MEMORY_ALLOCATED_PARTITION_A != 0)
                bfs_partition = &f_bfs_partition[BFS_PARTITION_A];
                bfs_file_partition = f_partitionA_file_list;
#endif
                break;
            case BFS_PARTITION_B:
#if (BFS_MAX_MEMORY_ALLOCATED_PARTITION_B != 0)
                bfs_partition = &f_bfs_partition[BFS_PARTITION_B];
                bfs_file_partition = f_partitionB_file_list;
#endif
                break;
            case BFS_PARTITION_C:
#if (BFS_MAX_MEMORY_ALLOCATED_PARTITION_C != 0)
                bfs_partition = &f_bfs_partition[BFS_PARTITION_C];
                bfs_file_partition = f_partitionC_file_list;
#endif
                break;
            case BFS_PARTITION_D:
#if (BFS_MAX_MEMORY_ALLOCATED_PARTITION_D != 0)
                bfs_partition = &f_bfs_partition[BFS_PARTITION_D];
                bfs_file_partition = f_partitionD_file_list;
#endif
                break;
            /* PARTITION DIVERSITY - ADDING OF NEW PARTITION should be handled here
               Partition List as of now - Partition A, B ,C, D*/

            default:
                break;
        }

        if((NULL != bfs_partition) && (NULL != bfs_file_partition))
        {
            BFSSemPend (bfs_partition->mutex);

            SET_BFS_STATUS ( bfs_partition->bfs_status, BFS_ILLEGAL_FILE_OP_MODE );

            for(indx = 0 ; indx < (bfs_partition->max_no_of_files); indx++)
            {
                if( strcmp( bfs_file_partition[indx].fname, oldname) == 0 )
                {
                    index_of_file_to_rename = indx;
                    BFS_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE, "BFS_API_Rename",
                              "File with given name found" ));
                    break;
                }
            }

            /* We should not allow two files with same name to be present within BFS
             * Hence if the new name to be assigned matches with any of the existing
             * files, we should not allow the renaming of the file. Hence the below
             * for() loop.
             */
            for(indx = 0 ; indx < (bfs_partition->max_no_of_files); indx++)
            {
                if( strcmp( bfs_file_partition[indx].fname, newname) == 0 )
                {
                    index_of_same_name_file = indx;
                    BFS_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE, "BFS_API_Rename",
                              "File with given new name already exists!!" ));
                    break;
                }
            }

            if ((index_of_file_to_rename != BFS_VALUE_INVALID) &&
                ( index_of_file_to_rename < (bfs_partition->max_no_of_files) ) &&
                 ( bfs_file_partition[index_of_file_to_rename].mode == CLOSED ) &&
                 ( index_of_same_name_file == BFS_VALUE_INVALID ) )
            {
                strcpy(bfs_file_partition[index_of_file_to_rename].fname , newname);
                return_value = OK;
                SET_BFS_STATUS ( bfs_partition->bfs_status, BFS_FILE_OP_SUCCESS );
            }

            BFS_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE, "BFS_API_Rename",
                  "return_value:%d; f_last_err_status:%d", return_value,
                  bfs_partition->bfs_status ));

            BFSSemPost (bfs_partition->mutex);
        }
        else
        {
            BFS_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE, "BFS_API_Rename",
                  "SUSPICIOUS!!! Partition or/and File Pointers are NULL"));
        }
    }

    return ( return_value );
}


/*******************************************************************************
*
*    Function Name : BFS_API_Rewind
*    Description   : Refer to the Function Declaration in the header file for
*                    detailed description.
*    Parameters    :
*    Changes       :
*    Returns       :
*
******************************************************************************/
int BFS_API_Rewind(BFS_FILE *file_pointer)
{
    int return_value = BFS_VALUE_INVALID;

    if( ((BFS_FILE_INFO *)file_pointer) != NULL )
    {
        return_value = BFS_API_Seek( file_pointer, 0, SEEK_FROM_FILE_BEGIN );

        SET_BFS_STATUS (((BFS_PARTITION*)((BFS_FILE_INFO *)file_pointer)->partition)->bfs_status,
                        BFS_FILE_OP_SUCCESS );

    }
    else
    {
        BFS_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE, "BFS_API_Feof",
              "SUSPICIOUS!!! file_pointer is NULL"));
    }

    return ( return_value );
}


/*******************************************************************************
*
*    Function Name : BFS_API_Format
*    Description   : Refer to the Function Declaration in the header file for
*                    detailed description.
*    Parameters    :
*    Changes       :
*    Returns       :
*
******************************************************************************/
void BFS_API_Format(BFS_PARTITION_TYPE bfs_partition_type)
{
    int i;
    BFS_PARTITION* bfs_partition = NULL;
    BFS_FILE_INFO* bfs_file_partition = NULL;

    switch (bfs_partition_type)
    {
        case BFS_PARTITION_A:
#if (BFS_MAX_MEMORY_ALLOCATED_PARTITION_A != 0)
            bfs_partition = &f_bfs_partition[BFS_PARTITION_A];
            bfs_file_partition = f_partitionA_file_list;
#endif
            break;

        case BFS_PARTITION_B:
#if (BFS_MAX_MEMORY_ALLOCATED_PARTITION_B != 0)
            bfs_partition = &f_bfs_partition[BFS_PARTITION_B];
            bfs_file_partition = f_partitionB_file_list;
#endif
            break;
        case BFS_PARTITION_C:
#if (BFS_MAX_MEMORY_ALLOCATED_PARTITION_C != 0)
            bfs_partition = &f_bfs_partition[BFS_PARTITION_C];
            bfs_file_partition = f_partitionC_file_list;
#endif
            break;
        case BFS_PARTITION_D:
#if (BFS_MAX_MEMORY_ALLOCATED_PARTITION_D != 0)
            bfs_partition = &f_bfs_partition[BFS_PARTITION_D];
            bfs_file_partition = f_partitionD_file_list;
#endif
            break;

        /* PARTITION DIVERSITY - ADDING OF NEW PARTITION should be handled here
           Partition List as of now - Partition A, B,C */

        default:
            break;
    }

    if((NULL != bfs_partition) && (NULL != bfs_file_partition))
    {
        BFSSemPend (bfs_partition->mutex);

        for (i = 0; i < bfs_partition->max_no_of_files; i++)
        {
            if ( bfs_file_partition[i].mode != UNALLOCATED )
            {
                BFSSemPost (bfs_partition->mutex);

                BFS_API_Delete(bfs_file_partition[i].fname);

                BFSSemPend (bfs_partition->mutex);
            }
            SET_BFS_STATUS ( bfs_partition->bfs_status, BFS_FILE_OP_SUCCESS );
        }

        BFSSemPost (bfs_partition->mutex);
    }
    else
    {
        BFS_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE, "BFS_API_Format",
              "SUSPICIOUS!!! Partition or/and File Pointers are NULL"));
    }
}

/*******************************************************************************
*
*    Function Name : BFS_API_GetLastError
*    Description   : Refer to the Function Declaration in the header file for
*                    detailed description.
*    Parameters    :
*    Changes       :
*    Returns       :
*
******************************************************************************/
void BFS_API_GetLastError(BFS_PARTITION_TYPE bfs_partition_type,BFS_STATUS *status )
{
    BFS_PARTITION* bfs_partition = NULL;

    if ( status != NULL )
    {
        switch (bfs_partition_type)
        {
            case BFS_PARTITION_A:
                bfs_partition = &f_bfs_partition[BFS_PARTITION_A];
                break;

            case BFS_PARTITION_B:
                bfs_partition = &f_bfs_partition[BFS_PARTITION_B];
                break;
            case BFS_PARTITION_C:
                bfs_partition = &f_bfs_partition[BFS_PARTITION_C];
                break;
            case BFS_PARTITION_D:
                bfs_partition = &f_bfs_partition[BFS_PARTITION_D];
                break;

            /* PARTITION DIVERSITY - ADDING OF NEW PARTITION should be handled here
               Partition List as of now - Partition A, B ,C, D*/

            default:
                break;

        }

        if(NULL != bfs_partition)
        {
            BFSSemPend(bfs_partition->mutex);
            *status = bfs_partition->bfs_status;
            BFSSemPost(bfs_partition->mutex);
        }
        else
        {
            BFS_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE, "BFS_API_GetLastError",
                  "SUSPICIOUS!!! Partition Pointer is NULL"));
        }
    }
}

/*******************************************************************************
*
*    Function Name : BFS_API_GetFreeSpaceLeft
*    Description   : Refer to the Function Declaration in the header file for
*                    detailed description.
*    Parameters    :
*    Changes       :
*    Returns       :
*
******************************************************************************/
BFS_STATUS BFS_API_GetFreeSpaceLeft(BFS_PARTITION_TYPE bfs_partition_type, ULONG *free_memory_available)
{
    BFS_PARTITION* bfs_partition = NULL;
    BFS_STATUS ret_status = BFS_ILLEGAL_PARAMETERS;

    switch (bfs_partition_type)
    {
        case BFS_PARTITION_A:
            bfs_partition = &f_bfs_partition[BFS_PARTITION_A];
            break;

        case BFS_PARTITION_B:
            bfs_partition = &f_bfs_partition[BFS_PARTITION_B];
            break;

        case BFS_PARTITION_C:
            bfs_partition = &f_bfs_partition[BFS_PARTITION_C];
            break;
        case BFS_PARTITION_D:
            bfs_partition = &f_bfs_partition[BFS_PARTITION_D];
            break;

        /* PARTITION DIVERSITY - ADDING OF NEW PARTITION should be handled here
           Partition List as of now - Partition A, B,C, D */

        default:
            break;
    }

    if((NULL != bfs_partition) && (NULL != free_memory_available))
    {
        BFSSemPend(bfs_partition->mutex);

        *free_memory_available = bfs_partition->free_memory_available;

        ret_status = BFS_FILE_OP_SUCCESS;

        BFSSemPost(bfs_partition->mutex);
    }
    else
    {
        BFS_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE, "BFS_API_GetFreeSpaceLeft",
              "SUSPICIOUS!!! Partition Pointer is NULL"));
    }

    return ( ret_status );
}

/*******************************************************************************
*
*    Function Name : BFS_API_GetFileSize
*    Description   : Returns file size.
*
*    Parameters    : file name
*    Changes       : NONE
*    Returns       : File size in bytes.
*
******************************************************************************/
int BFS_API_GetFileSize(char *file_name, unsigned int *size_in_bytes)
{
    int indx;
    int err_val = BFS_VALUE_INVALID;
    BFS_PARTITION* bfs_partition = NULL;
    BFS_FILE_INFO* bfs_file_partition = NULL;
    BFS_PARTITION_TYPE bfs_partition_type;

    *size_in_bytes  = 0;

    bfs_partition_type = BFS_Identify_Partition(file_name);

    switch (bfs_partition_type)
    {
        case BFS_PARTITION_A:
#if (BFS_MAX_MEMORY_ALLOCATED_PARTITION_A != 0)
            bfs_partition = &f_bfs_partition[BFS_PARTITION_A];
            bfs_file_partition = f_partitionA_file_list;
#endif
            break;
        case BFS_PARTITION_B:
#if (BFS_MAX_MEMORY_ALLOCATED_PARTITION_B != 0)
            bfs_partition = &f_bfs_partition[BFS_PARTITION_B];
            bfs_file_partition = f_partitionB_file_list;
#endif
            break;
        case BFS_PARTITION_C:
#if (BFS_MAX_MEMORY_ALLOCATED_PARTITION_C != 0)
            bfs_partition = &f_bfs_partition[BFS_PARTITION_C];
            bfs_file_partition = f_partitionC_file_list;
#endif
            break;
        case BFS_PARTITION_D:
#if (BFS_MAX_MEMORY_ALLOCATED_PARTITION_D != 0)
            bfs_partition = &f_bfs_partition[BFS_PARTITION_D];
            bfs_file_partition = f_partitionD_file_list;
#endif
            break;
        /* PARTITION DIVERSITY - ADDING OF NEW PARTITION should be handled here
           Partition List as of now - Partition A, B ,C,D*/

        default:
            break;
    }

    if((NULL != bfs_partition) && (NULL != bfs_file_partition))
    {
        BFSSemPend(bfs_partition->mutex);

        for (indx = 0; indx < bfs_partition->max_no_of_files; indx++)
        {
            if ((bfs_file_partition[indx].mode!= UNALLOCATED)
                && (strcmp(file_name, bfs_file_partition[indx].fname) == 0))
            {
                *size_in_bytes = bfs_file_partition[indx].size;
                err_val = OK;
                break;
            }
        }

        BFSSemPost(bfs_partition->mutex);
    }
    else
    {
        BFS_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE, "BFS_API_GetFileSize",
              "SUSPICIOUS!!! Partition or/and File Pointers are NULL"));
    }

    return err_val;
}

/*******************************************************************************
*
*    Function Name : BFS_API_MemoryStatus
*    Description   : Returns used memory nd free memory size.
*
*    Parameters    : free_mem, used_mem
*    Changes       : NONE
*    Returns       : used and free sizes in byte.
*
******************************************************************************/
void BFS_API_MemoryStatus (BFS_PARTITION_TYPE bfs_partition_type,
                            unsigned int *free_mem, unsigned int *used_mem)
{
    BFS_PARTITION* bfs_partition = NULL;

    if(free_mem && used_mem)
    {
        switch (bfs_partition_type)
        {
#if (BFS_MAX_MEMORY_ALLOCATED_PARTITION_A != 0)
            case BFS_PARTITION_A:
                bfs_partition = &f_bfs_partition[BFS_PARTITION_A];
                break;
#endif

#if (BFS_MAX_MEMORY_ALLOCATED_PARTITION_B != 0)
            case BFS_PARTITION_B:
                bfs_partition = &f_bfs_partition[BFS_PARTITION_B];
                break;
#endif
#if (BFS_MAX_MEMORY_ALLOCATED_PARTITION_C != 0)
            case BFS_PARTITION_C:
                bfs_partition = &f_bfs_partition[BFS_PARTITION_C];
                break;
#endif
#if (BFS_MAX_MEMORY_ALLOCATED_PARTITION_D != 0)
            case BFS_PARTITION_D:
                bfs_partition = &f_bfs_partition[BFS_PARTITION_D];
                break;
#endif

            /* PARTITION DIVERSITY - ADDING OF NEW PARTITION should be handled here
               Partition List as of now - Partition A, B,C, D */

            default:
                break;
        }

        if(NULL != bfs_partition)
        {
            BFSSemPend(bfs_partition->mutex);

            *free_mem   = (bfs_partition->free_memory_available);
            *used_mem   = ((bfs_partition->max_memory_allocated) - \
                                (bfs_partition->free_memory_available));

            BFSSemPost(bfs_partition->mutex);
        }
        else
        {
            BFS_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE, "BFS_API_MemoryStatus",
                  "SUSPICIOUS!!! Partition Pointer is NULL"));
        }
    }
    else
    {
        BFS_DBG((CORE_SEVERITY_FATAL, INS_FILE_LINE, "BFS_API_MemoryStatus",
                 "Input Parameters are Invalid"));
    }
}

/*******************************************************************************
*
*    Function Name : BFS_API_GetMemoryStatistics
*    Description   : Returns used memory, free memory size, sector_size,
*                       bfs_overhead, total_memory.
*
*    Parameters    : free_mem, used_mem, sector_size, bfs_overhead
*    Changes       : NONE
*    Returns       : used size - Size used from memory allotted,
*                    free size - memory left from the total memory,
*                    total_memory - total memory configured for BFS
*                    sector size - minimum block size that the BFS allocates
*                    bfs overhead - overhead added for the total configured
*                       memory in bytes
*                    OK if successful
*                    BFS_VALUE_INVALID if input is ivalid
*
******************************************************************************/
int BFS_API_GetMemoryStatistics(BFS_PARTITION_TYPE partition_type,
                                unsigned int *free_mem,
                                unsigned int *used_mem,
                                unsigned int *total_memory,
                                unsigned int *sector_size,
                                unsigned int *bfs_overhead)
{
    BFS_PARTITION* bfs_partition = NULL;
    int status = BFS_VALUE_INVALID;

    if(free_mem && used_mem && total_memory && sector_size && bfs_overhead)
    {
        switch (partition_type)
        {
#if (BFS_MAX_MEMORY_ALLOCATED_PARTITION_A!= 0)
            case BFS_PARTITION_A:
                bfs_partition = &f_bfs_partition[BFS_PARTITION_A];
                break;
#endif

#if (BFS_MAX_MEMORY_ALLOCATED_PARTITION_B != 0)
            case BFS_PARTITION_B:
                bfs_partition = &f_bfs_partition[BFS_PARTITION_B];
                break;
#endif
#if (BFS_MAX_MEMORY_ALLOCATED_PARTITION_C != 0)
            case BFS_PARTITION_C:
                bfs_partition = &f_bfs_partition[BFS_PARTITION_C];
                break;
#endif
#if (BFS_MAX_MEMORY_ALLOCATED_PARTITION_D != 0)
            case BFS_PARTITION_D:
                bfs_partition = &f_bfs_partition[BFS_PARTITION_D];
                break;
#endif

            /* PARTITION DIVERSITY - ADDING OF NEW PARTITION should be handled here
               Partition List as of now - Partition A, B,C,D */

            default:
                break;
        }

        if(NULL != bfs_partition)
        {
            BFSSemPend(bfs_partition->mutex);

            *free_mem   = (bfs_partition->free_memory_available);
            *used_mem   = ((bfs_partition->max_memory_allocated) - \
                                (bfs_partition->free_memory_available));
            *total_memory = bfs_partition->max_memory_allocated;
            *sector_size  = bfs_partition->sector_size;
            *bfs_overhead = bfs_partition->max_memory_allocated -
                            ((bfs_partition->number_of_sectors) * (bfs_partition->sector_size));

            status = OK;

            BFSSemPost(bfs_partition->mutex);
        }
        else
        {
            BFS_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE, "BFS_API_GetMemoryStatistics",
                  "SUSPICIOUS!!! Partition Pointer is NULL"));
        }
    }
    else
    {
        BFS_DBG((CORE_SEVERITY_FATAL, INS_FILE_LINE, "BFS_API_GetMemoryStatistics",
                 "Input Parameters are Invalid"));
    }

    return (status);
}

/*******************************************************************************
*
*    Function Name : BFS_Identify_Partition
*    Description   :
*
*    Parameters    :
*    Changes       :
*    Returns       :
*
******************************************************************************/
BFS_PARTITION_TYPE BFS_Identify_Partition(const char *fname)
{
    BFS_PARTITION_TYPE ret_bfs_type = BFS_PARTITION_INVALID;

    if(fname != NULL)
    {
        /* PARTITION DIVERSITY - ADDING OF NEW PARTITION should be handled here
           Partition List as of now - Partition A, B,C,D */
        /* Partition A is being used by MSI/CDB which requires partition A as default without any
           "a:" Specifier.*/
        if(strncmp((const char *)(&fname[0]),"d:",BFS_PARTITION_NAME_LENGTH) == 0)
        {
            ret_bfs_type = BFS_PARTITION_D;
        }
        else if(strncmp((const char *)(&fname[0]),"c:",BFS_PARTITION_NAME_LENGTH) == 0)
        {
            ret_bfs_type = BFS_PARTITION_C;
        }
        else if(strncmp((const char *)(&fname[0]),"b:",BFS_PARTITION_NAME_LENGTH) == 0)
        {
            ret_bfs_type = BFS_PARTITION_B;
        }
        else
        {
            ret_bfs_type = BFS_PARTITION_A;
        }
    }
    return ret_bfs_type;
}


#if defined(ENABLE_MR_DVR_SERVER) || defined(ENABLE_MR_DVR_CLIENT)
int BFS_API_File_Dump(const char *fname, ULONG *size, UBYTE* buf)
{
    int indx;
    int file_found_index = BFS_VALUE_INVALID;
    int ret = OK;
    ULONG currentOffset = 0;
    ULONG currentmode = UNALLOCATED;
    UBYTE partition_index = 0;
    BFS_PARTITION_TYPE bfs_partition_type = BFS_PARTITION_INVALID;
    BFS_PARTITION* bfs_partition = NULL;
    BFS_FILE_INFO* bfs_file_partition = NULL;

    
    BFS_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE, "BFS_FILE_DUMP",
              "Entry: fname:%s",fname));

                
    if((size != NULL) && (NULL != fname) && (strlen(fname) < BFS_MAX_FILE_NAME_LEN))
    {
            bfs_partition_type = BFS_Identify_Partition(fname);

            
            switch (bfs_partition_type)
            {
                case BFS_PARTITION_A:
#if (BFS_MAX_MEMORY_ALLOCATED_PARTITION_A != 0)
                                bfs_partition = &f_bfs_partition[BFS_PARTITION_A];
                                bfs_file_partition = f_partitionA_file_list;
                                partition_index = (UBYTE)BFS_PARTITION_A;
#endif
                                break;
                case BFS_PARTITION_B:
#if (BFS_MAX_MEMORY_ALLOCATED_PARTITION_B != 0)
                                bfs_partition = &f_bfs_partition[BFS_PARTITION_B];
                                bfs_file_partition = f_partitionB_file_list;
                                partition_index = (UBYTE)BFS_PARTITION_B;
#endif
                                break;

                /* PARTITION DIVERSITY - ADDING OF NEW PARTITION should be handled here
                   Partition List as of now - Partition A, B */

                default:
                                break;

            }
            
            if((NULL != bfs_partition) && (NULL != bfs_file_partition))
            {
                    BFSSemPend (bfs_partition->mutex);

                    /* Search for the file index */
                    for (indx = 0; indx < (bfs_partition->max_no_of_files) ; indx++)
                    {
                        if(bfs_file_partition[indx].mode != UNALLOCATED)
                        {
                            if( strcmp( fname, bfs_file_partition[indx].fname ) == 0 )
                            {
                                file_found_index = indx;
                                currentmode = bfs_file_partition[indx].mode;
                                currentOffset = bfs_file_partition[file_found_index].size;
                                break;
                            }
                        }
                    }

                    BFSSemPost(bfs_partition->mutex);
                    
                    if ( file_found_index != BFS_VALUE_INVALID )
                    { 
                        if(currentmode == CLOSED)
                        {
                            BFS_API_Open(bfs_file_partition[indx].fname,READONLY);
                        }
                        
                        if(currentOffset >0 && currentOffset <= *size)
                        {
                            BFS_API_Seek(&(bfs_file_partition[file_found_index]),0L,SEEK_FROM_FILE_BEGIN);   
                            indx = BFS_API_Read(buf,currentOffset,&(bfs_file_partition[file_found_index]));
                            *size = indx;
                            BFS_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE, "BFS_FILE_DUMP",
                                      "fname:%s read_size:%d rval%d",fname,currentOffset,indx));
                            /* reset back to original state */
                            BFS_API_Seek(&(bfs_file_partition[file_found_index]),currentOffset,SEEK_FROM_FILE_BEGIN);           
                        }
                        else if(currentOffset > 0)
                        { 
                            BFS_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE, "BFS_FILE_DUMP",
                                      "fname:%s size:%d buffer_size%d",fname,indx,*size));
                            *size = indx;
                            ret = BFS_VALUE_INVALID;
                        }
                        else
                        {
                            BFS_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE, "BFS_FILE_DUMP",
                                      "fname:%s size:%d buffer_size%d",fname,indx,*size));
                            *size = indx;
                            ret = OK;
                        }
                        
                        if(currentmode == CLOSED)
                        {
                            BFS_API_Close(&bfs_file_partition[indx]);
                        }
                     }
                    else
                    {
                            BFS_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE, "BFS_FILE_DUMP",
                            "fname:%s not found", fname));
                            ret = BFS_VALUE_INVALID;
                    }
                    }
                else
                {
                                BFS_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE, "BFS_FILE_DUMP",
                                                "fname:%s Invalid Partition", fname));
                                ret = BFS_VALUE_INVALID;
                }
        }
        else
        {
                        BFS_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE, "BFS_FILE_DUMP",
                                                        "Null File name passed", fname));
                        ret = BFS_VALUE_INVALID;
        }

        return ret;
}
#endif



#ifdef BFS_DETAILED_DUMP
/*******************************************************************************
*
*    Function Name : print_sector_details
*    Description   :
*
*    Parameters    :
*    Changes       :
*    Returns       :
*
******************************************************************************/
void print_sector_details(BFS_FILE *bfs_file_pointer)
{
    int indx;
    USHORT number_of_sectors_allocated = 0;
    BFS_FILE_INFO *file_pointer = (BFS_FILE_INFO *)bfs_file_pointer;

    for ( indx = 0; indx < ((BFS_PARTITION*)(file_pointer->partition))->max_sectors_per_file; indx++ )
    {
        if ( file_pointer->sectorTable[indx] != NULL )
        {
            number_of_sectors_allocated++;
            BFS_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE,  "print_sector_index",
                      "indx:%d; sector_addr:0x%x", indx, file_pointer->sectorTable[indx] ));

        }
    }
    BFS_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE,  "print_sector_index",
              "Num of sectors ==> %d", number_of_sectors_allocated ));
}

/*******************************************************************************
*
*    Function Name : print_all_files_details
*    Description   :
*
*    Parameters    :
*    Changes       :
*    Returns       :
*
******************************************************************************/
void print_all_files_details(BOOLEAN print_detailed_sector_data )
{
    USHORT indx = 0;
    USHORT partition_indx = 0;
    BFS_PARTITION* bfs_partition = NULL;
    BFS_FILE_INFO* bfs_file_partition = NULL;

    BFS_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE, "print_all_files_info",
              "\n--------------- DETAILS OF FILES IN BFS-START -------------"));;

    for ( partition_indx = 0; partition_indx < BFS_MAX_NO_OF_PARTITIONS; partition_indx++)
    {
        switch(partition_indx)
        {
            case BFS_PARTITION_A:
            {
                bfs_partition = &f_bfs_partition[BFS_PARTITION_A];
                bfs_file_partition = f_partitionA_file_list;
            }/* end case */

            break;

            case BFS_PARTITION_B:
            {
                bfs_partition = &f_bfs_partition[BFS_PARTITION_B];
                bfs_file_partition = f_partitionB_file_list;
            }/* end case */
            break;
            case BFS_PARTITION_C:
            {
                bfs_partition = &f_bfs_partition[BFS_PARTITION_C];
                bfs_file_partition = f_partitionA_file_list;
            }/* end case */
            break;

            /* PARTITION DIVERSITY - ADDING OF NEW PARTITION should be handled here
               Partition List as of now - Partition A, B,C */

            default:
                break;

        }/* end switch */

        if((NULL != bfs_partition) && (NULL != bfs_file_partition))
        {
            BFSSemPend(bfs_partition->mutex);

            for ( indx = 0; indx < bfs_partition->max_no_of_files; indx++)
            {
                if ( bfs_file_partition[indx].mode != UNALLOCATED )
                {
                    BFS_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE,
                        "BFS_PARTITION %d : print_all_files_info",
                        "Name:%s; offset:%d; size:%d;created_time:%d",
                        partition_indx,
                        bfs_file_partition[indx].fname,
                        bfs_file_partition[indx].offset,
                        bfs_file_partition[indx].size,
                        bfs_file_partition[indx].created_time ));

                            if ( print_detailed_sector_data == TRUE )
                            {
                                print_sector_details(&(bfs_file_partition[indx]));
                            }/* end if */
                        }/* end if */
                    }/* end if */

            BFSSemPost(bfs_partition->mutex);
        }/* end if */
    }/* end for */

    BFS_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE, "print_all_files_info",
              "\n--------------- DETAILS OF FILES IN BFS-END -------------"));
}
#endif /* BFS_DETAILED_DUMP */

#else  /* Feature is not supported/ */

BFS_FILE* BFS_API_Open(const char *fname, BFS_FILE_MODE_SUPPORTED requested_mode)
{
    return ( NULL );
}

int BFS_API_Close(BFS_FILE *file_pointer)
{
    return ( (int)BFS_FEATURE_NOT_SUPPORTED );
}

int BFS_API_Flush(const BFS_FILE *file_pointer)
{
    return ( (int)BFS_FEATURE_NOT_SUPPORTED );
}

int BFS_API_Write(UBYTE *buf,int size, BFS_FILE *file_pointer)
{
    return ( (int)BFS_FEATURE_NOT_SUPPORTED );
}

int BFS_API_Read(UBYTE* buf, int size, BFS_FILE *file_pointer)
{
    return ( (int)BFS_FEATURE_NOT_SUPPORTED );
}

int BFS_API_Seek( BFS_FILE *file_pointer, ULONG offset, SEEK_TYPE origin)
{
    return ( (int)BFS_FEATURE_NOT_SUPPORTED );
}

int BFS_API_Tell(BFS_FILE *file_pointer)
{
    return ( (int)BFS_FEATURE_NOT_SUPPORTED );
}

int BFS_API_Delete(char *fname)
{
    return ( (int)BFS_FEATURE_NOT_SUPPORTED );
}

int BFS_API_Feof(BFS_FILE *file_pointer)
{
    return ( (int)BFS_FEATURE_NOT_SUPPORTED );
}

int BFS_API_Rename ( const char * oldname, const char * newname )
{
    return ( (int)BFS_FEATURE_NOT_SUPPORTED );
}

int BFS_API_Rewind(BFS_FILE *file_pointer)
{
    return ( (int)BFS_FEATURE_NOT_SUPPORTED );
}

void BFS_API_Format(BFS_PARTITION_TYPE bfs_partition_type)
{
}

void BFS_API_GetLastError(BFS_PARTITION_TYPE bfs_partition_type,BFS_STATUS *status )
{
}

BFS_STATUS BFS_API_GetFreeSpaceLeft(BFS_PARTITION_TYPE bfs_partition_type, ULONG *free_memory_available)
{
    return (BFS_FEATURE_NOT_SUPPORTED );
}

#endif /* BFS_USED */
