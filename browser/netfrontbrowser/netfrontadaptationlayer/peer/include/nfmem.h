/*****************************************************************************
*  Copyright (c) 2000  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  Netfront Browser
*  Task/Module Name    :  Browser Menu
*  File Name           :  nfmem.h
*  Author              :  saravananr
*
*  Description         :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*
*
******************************************************************************/

#ifndef _NETFRONT_MEMORY_H_
#define _NETFRONT_MEMORY_H_


#ifdef SLIM_CONFIG_MEMORY_ALTERNATIVE
#ifdef SLIM_CONFIG_USE_ALT_MEMORY_PEER
#define NF_DLM_HEAP_USED /* Select DLM Memory Manager */
#endif /* SLIM_CONFIG_USE_ALT_MEMORY_PEER */
#endif /* SLIM_CONFIG_MEMORY_ALTERNATIVE */

/* This macro should be defined from nfcfg_project.h file */
#ifdef NETFRONT_MAIN_HEAP_SIZE
    #define NF_MAX_MEMORY_SIZE  (NETFRONT_MAIN_HEAP_SIZE)
#else
    #define NF_MAX_MEMORY_SIZE  (8 * 1024 * 1024)
#endif

#ifdef STB_EXT_PIXMAP

/* This differentiates the type of memory during memory crisis */
typedef enum _NF_MEMORY_CRISIS_TYPE
{
    NF_MEMORY_CRISIS_NONE,
    NF_MEMORY_CRISIS_CONTENT,
    NF_MEMORY_CRISIS_PIXMAP
}NF_MEMORY_CRISIS_TYPE;

#endif

/*****************************************************************************
* Function Name :   NFMEM_Initialize
* Description   :   Initialize api for memory module
*
* Parameters    :   None
*
* Returns       :   STATUS
*****************************************************************************/
STATUS NFMEM_Initialize(void);

/*****************************************************************************
* Function Name :   NFMEM_Finalize
* Description   :   Finalize api for memory module
*
* Parameters    :   None
*
* Returns       :   void
*****************************************************************************/
void NFMEM_Finalize(void);

#ifndef ENABLE_NF_MEMTRACER
/*****************************************************************************
* Function Name :   NFMEM_Malloc
* Description   :   Allocates the Heap Memory for Netfront Application
*
* Parameters    :   slim_int in_size : size of the memory needed
*
* Returns       :   void*
*****************************************************************************/
void* NFMEM_Malloc(slim_int in_size);
#define NetfrontMemory_Malloc NFMEM_Malloc /* Backward Compatible */

/*****************************************************************************
* Function Name :   NFMEM_FreePtr
* Description   :   Frees the Heap Memory which is Netfront Application and
*                   sets the allocated pointer as NULL
*
* Parameters    :   void **in_p : Pointer to the allocated memory pointer
*
* Returns       :   None
*****************************************************************************/
void NFMEM_FreePtr(void **in_ptr);
#define NetfrontMemory_Free(__X__) NFMEM_FreePtr((void *)&(__X__))
#define NFMEM_Free(__X__) NFMEM_FreePtr((void *)&(__X__))
#endif /*!ENABLE_NF_MEMTRACER*/

/*****************************************************************************
* Function Name :   NFMEM_GetFreeMemory
* Description   :   Get Free memory for netfront module
*
* Parameters    :
*
* Returns       :   ULONG - size in bytes
*****************************************************************************/
ULONG NFMEM_GetFreeMemory(void);

/*****************************************************************************
* Function Name :   NFMEM_GetMaxMemory
* Description   :   Get Max memory allocated for netfront module
*
* Parameters    :
*
* Returns       :   ULONG - size in bytes
*****************************************************************************/
ULONG NFMEM_GetMaxMemory(void);

/*****************************************************************************
* Function Name :   NFMEM_GetMemoryBasePtr
* Description   :   Returns the allocated memory base pointer
*
* Parameters    :   None
*
* Returns       :   void* - Pointer to the allocated memory
*****************************************************************************/
void* NFMEM_GetMemoryBasePtr(void);

/*****************************************************************************
* Function Name :   NFMEM_Stats
* Description   :   Get memory related information printed for netfront module
*
* Parameters    :   BOOLEAN is_print - Flag to indicate print or not
*
* Returns       :   void
*****************************************************************************/
void NFMEM_Stats(BOOLEAN is_print);


/*****************************************************************************
* Function Name :   NFTANKMEM_GetSubTankSize
* Description   :   Returns the size of each subtank
*
* Parameters    :
*
* Returns       :   slim_int
*****************************************************************************/
slim_int NFTANKMEM_GetSubTankSize(void);

/*****************************************************************************
* Function Name :   NFTANKMEM_TankMalloc
* Description   :   Allocates the Tank Memory for Netfront Slim Module
*
* Parameters    :   slim_int in_size : size of the memory needed
*
* Returns       :   void*
*****************************************************************************/
void* NFTANKMEM_TankMalloc(slim_int in_size);

/*****************************************************************************
* Function Name :   NFTANKMEM_TankFree
* Description   :   Frees the Tank Memory which is used by Netfront Slim Module
*
* Parameters    :   void* in_p : Pointer to the memory to be freed
*
* Returns       :   void*
*****************************************************************************/
void NFTANKMEM_TankFree(void *in_p);

/*****************************************************************************
* Function Name :   NFTANKMEM_TankRealloc
* Description   :   Realloc the Tank Memory which is used by Netfront Slim Module
*
* Parameters    :   void* in_p : Pointer to the memory to be realloced
*               :   slim_int in_size: New size of the memory needed after
*               :       reallocation
*
* Returns       :   void*
*****************************************************************************/
void *NFTANKMEM_TankRealloc(void *in_p, slim_int in_size);

/*****************************************************************************
* Function Name :   NFALTMEM_GetMemStats
* Description   :   Alternate Memory Manger Stats
*
* Parameters    :   ULONG* total: Free memory available
*               :   ULONG* longest: Largest Free Block
*
* Returns       :   void
*****************************************************************************/
void NFALTMEM_GetMemStats(ULONG* total, ULONG* longest);

/*****************************************************************************
* Function Name :   NFALTMEM_Configure
* Description   :   Configures alternate memory model
*
* Parameters    :   void* ptr: Memory Pointer to be configured
*               :   ULONG size: Size of the memory allocated
*
* Returns       :   STATUS
*****************************************************************************/
STATUS NFALTMEM_Configure(void* ptr, ULONG size);

/*****************************************************************************
* Function Name :   NFALTMEM_Destroy
* Description   :   Destroys the alternate memory model
*
* Parameters    :   None
*
* Returns       :   void
*****************************************************************************/
void NFALTMEM_Destroy(void);

/*****************************************************************************
* Function Name :   NFALTPIXMAP_Initialize
* Description   :   Initialises the Alternate Pixmap memory model
*
* Parameters    :   None
*
* Returns       :   void
*****************************************************************************/
STATUS NFALTPIXMAP_Initialize(void);

/*****************************************************************************
* Function Name :   NFALTPIXMAP_Finalize
* Description   :   Finalizes the Alternate Pixmap memory model
*
* Parameters    :   None
*
* Returns       :   void
*****************************************************************************/
STATUS NFALTPIXMAP_Finalize(void);

/*****************************************************************************
* Function Name :   NFALTPIXMAP_SetCurrentlyRequiredMemory
* Description   :   sets the required memory for images
*
* Parameters    :   LONG: size in bytes
*
* Returns       :   void
*****************************************************************************/
void NFALTPIXMAP_SetCurrentlyRequiredMemory(LONG bytes);

/*****************************************************************************
* Function Name :   NFALTPIXMAP_SetCurrentlyRequiredMemory
* Description   :   Returns the required memory for images
*
* Parameters    :   void
*
* Returns       :   LONG
*****************************************************************************/
LONG NFALTPIXMAP_GetCurrentlyRequiredMemory(void);

/*****************************************************************************
* Function Name :   NFALTPIXMAP_GetTotalAllocatedMemory
* Description   :   Returns the Total Allocated memory from partition.
*
* Parameters    :   void
*
* Returns       :  LONG: size in bytes
*****************************************************************************/
LONG NFALTPIXMAP_GetTotalAllocatedMemory(void);

/*****************************************************************************
* Function Name :   NFALTPIXMAP_GetTotalUsedMemory
* Description   :   Returns the Total used memory from the partition.
*
* Parameters    :   void
*
* Returns       :  LONG: size in bytes
*****************************************************************************/
LONG NFALTPIXMAP_GetTotalUsedMemory(void);

/*****************************************************************************
* Function Name :   NFALTPIXMAP_GetTotalFreeMemory
* Description   :   Returns the Total Free memory available from the partition.
*
* Parameters    :   void
*
* Returns       :  LONG: size in bytes
*****************************************************************************/
LONG NFALTPIXMAP_GetTotalFreeMemory(void);

/*****************************************************************************
* Function Name :   NFALTPIXMAP_GetLargestFreeMemory
* Description   :   Returns the Largest Free memory Block available from the partition.
*
* Parameters    :   void
*
* Returns       :   LONG: size in bytes
*****************************************************************************/
LONG NFALTPIXMAP_GetLargestFreeMemory(void);

/*****************************************************************************
* Function Name :   NFALTCRISIS_PixmapMemoryCrisisHandler
* Description   :   Handler for Pixmap memory crisis
*
* Parameters    :   LONG - in_size in bytes
*
* Returns       :   slim_bool: slim_true  - If memory crisis recovery is successful
                               slim_false - If memory crisis recovery is not successful
*****************************************************************************/
slim_bool NFALTCRISIS_PixmapMemoryCrisisHandler(LONG in_size);

/*****************************************************************************
* Function Name :   NFMEM_IsMemoryPoolCreated
* Description   :   Returns whether the requested memory pool is created or not
*
* Parameters    :   None
*
* Returns       :   BOOLEAN
*****************************************************************************/
BOOLEAN NFMEM_IsMemoryPoolCreated(void);

#endif /* _NETFRONT_MEMORY_H_ */

