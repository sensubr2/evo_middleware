/*****************************************************************************
*  Copyright (c) 2005  : NDS Ltd
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  HR16
*  Task/Module Name    :  Contiguous memory manager
*  File Name           :  shim_contig_mem.h
*  Author              :  Sean Quinn (based on heap.c by Steve Coul)
*  Originated          :  12/10/2005
*
*
* Description: Contiguous memory handling for the HDI to CDI Translation Layer
*
*
******************************************************************************
*
*  Modification History  (Ref. CVS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.0  $$Author:   ravis  $$Date:   Jul 24 2006 14:13:50  $
******************************************************************************/
/* Removed inclusion of swconfig.h file as it is not needed - v1.59 */
/*CQ=>ULive01283782 - SHIM 2.0 changes to support Power Management Feature - v2.94 */
/* CQ=>ULive01708917 - implement APIs to retrieve start address and fd CI_315 */

#define OPEN open

/*******************************************************************************
 *
 *  Function Name : ContigMemoryInit
 *
 *  Description   : Function to initialise Contiguous Memory
 *
 *  Parameters    : none
 *
 *  Changes       : Grabs a chunk of Contiguous memory for use by
 *                  ContigMalloc() and ContigFree()
 *
 *  Returns       : OK on success, otherwise NOT_OK
 *
 ******************************************************************************/
#ifdef SHIM_OLD_CONTIGMEMORY_INIT /* TO provide backward compatibility */
HDI_STATUS ContigMemoryInit(void);
#else
HDI_STATUS ContigMemoryInit(size_t heap_size);
#endif

/******************************************************************************
 * Function:      SHIMCloseContigMemoryDevice
 * Inputs:        None
 * Ouputs:        None
 * Returns:       HDI_STATUS
 *                    OK/NOT_OK
 * Description:  This function will close the Contig Memory device.
 ******************************************************************************/

HDI_STATUS SHIMCloseContigMemoryDevice(void);

/******************************************************************************
 * Function:      SHIM_getCMDStartAddress
 * Inputs:        None
 * Ouputs:        None
 * Returns:       
 *                    
 * Description:   Function to get the address of the CM device
 ******************************************************************************/
void* SHIM_getCMDStartAddress(void);

/******************************************************************************
 * Function:      SHIM_getContiguousMemoryDeviceFileDes
 * Inputs:        None
 * Ouputs:        None
 * Returns:       int  
 *                    
 * Description:   Funtion to get the FD of the CM device
 ******************************************************************************/
int SHIM_getContiguousMemoryDeviceFileDes(void);


/*******************************************************************************
 *
 *  Function Name : ContigMalloc
 *
 *  Description   : Attempt to allocate 'size' bytes of memory from the heap and
 *                  return a pointer to it.
 *
 *  Parameters    : size - Size in bytes of memory pool to allocate.
 *
 *  Changes       : Free memory list
 *
 *  Returns       : Either a NULL on failiure, or a valid void * pointer to
 *                  new memory object
 *
 ******************************************************************************/
void* ContigMalloc(size_t size);

/*******************************************************************************
 *
 *  Function Name : ContigFree
 *
 *  Description   : Release a previously allocated block of heap memory.
 *
 *  Parameters    : memblock - Pointer to allocated memory block
 *
 *  Changes       : Free memory list.
 *
 *  Returns       : Nothing
 *
 ******************************************************************************/
void ContigFree(void *memblock);

/*******************************************************************************
 *
 *  Function Name : ContigMemsize
 *
 *  Description   : Calculate and return the size of an allocated memory block.
 *
 *  Parameters    : memblock - Pointer to allocated memory block
 *
 *  Changes       : Nothing
 *
 *  Returns       : Size in bytes of allocated memory object.
 *
 ******************************************************************************/
size_t ContigMemsize(void *memblock);

/*******************************************************************************
 *
 *  Function Name : ContigMsync
 *
 *  Description   : msync() the contiguous memory area
 *
 *  Parameters    :
 *
 *  Changes       : Nothing
 *
 *  Returns       : OK on success or NOT_OK on error
 *
 ******************************************************************************/
HDI_STATUS ContigMsync(void);

/*******************************************************************************
 *
 *  End: contig_mem.h
 *
 ******************************************************************************/

