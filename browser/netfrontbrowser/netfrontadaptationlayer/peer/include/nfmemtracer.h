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
*  Task/Module Name    :
*  File Name           :  nfmemtracer.h
*  Author              :  kannanm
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

#ifndef _NFMEMTRACER_H_
#define _NFMEMTRACER_H_

/* structure for maintaing the allocation list*/
typedef struct _NFMEMTRACER_INFO
{
    slim_int                    size;
    void                        *alloc_ptr;
    UBYTE                       *file_name;
    USHORT                      line_number;
    struct _NFMEMTRACER_INFO    *next;
}NFMEMTRACER_INFO;

/*******************************************************************************
 * Function:        NFMEMTRACER_Malloc
 *
 * Description:     Memtracer function to allocate a memory
 *
 * Returns:         Returning the allocated pointer
 *
 * Parameters:      slim_int    in_size
 *                  UBYTE       *file_name
 *                  USHORT      line_number
 *
 ******************************************************************************/
void *NFMEMTRACER_Malloc(slim_int in_size, UBYTE* file_name, USHORT line_number);

/*******************************************************************************
 * Function:        NFMEMTRACER_Free
 *
 * Description:     Memtracer function to free a allocated memory
 *
 * Returns:         None
 *
 * Parameters:      void        *ptr
 *                  UBYTE       *file_name
 *                  USHORT      line_number
 *
 ******************************************************************************/
void NFMEMTRACER_Free(void **ptr, UBYTE *file_name, USHORT line_number);

/*******************************************************************************
 * Function:        NFMemtracerInit
 *
 * Description:     Function to start tracing memory leak in NF adaptation layer
 *
 * Returns:         None
 *
 * Parameters:      None
 *
 ******************************************************************************/
void NFMEMTRACER_Init(void);

/*******************************************************************************
 * Function:        NFMEMTRACER_Finalize
 *
 * Description:     Function to finalize the memory tracer
 *
 * Returns:         None
 *
 * Parameters:      None
 *
 ******************************************************************************/
void NFMEMTRACER_Finalize(void);

/*******************************************************************************
 * Function:        NFMEMTRACER_DisplayResult
 *
 * Description:     Function to get number of memory leaks found
 *
 * Returns:         Returning the number of memory leak count
 *
 * Parameters:      None
 *
 ******************************************************************************/
USHORT NFMEMTRACER_DisplayResult(void);

#define NFMEM_Malloc(__X__)             NFMEMTRACER_Malloc(__X__, (UBYTE *)__FILE__, __LINE__)
#define NFMEM_Free(__X__)               NFMEMTRACER_Free((void*)&(__X__), (UBYTE *)__FILE__, __LINE__)
#define NFMEM_FreePtr(__X__)            NFMEMTRACER_Free(__X__, (UBYTE*)__FILE__, __LINE__)

#define NetfrontMemory_Malloc(__X__)    NFMEMTRACER_Malloc(__X__, (UBYTE *)__FILE__, __LINE__)
#define NetfrontMemory_Free(__X__)      NFMEMTRACER_Free((void*)&(__X__), (UBYTE *)__FILE__, __LINE__)

#endif /* _NFMEMTRACER_H_ */

