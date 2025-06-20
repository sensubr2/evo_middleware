/******************************************************************************
*           Copyright (c) 2006       : NDS - News Digital Systems             *
*                                                                             *
*            P R O P R I E T A R Y       C O N F I D E N T I A L              *
*******************************************************************************
* The copyright of this document is vested in News Digital Systems Ltd.       *
* without whose prior written permission its contents must not be published,  *
* adapted or reproduced in any form or disclosed or issued to any third party.*
*******************************************************************************
*                                                                             *
*  Project Name        :  Girgit Manager                                      *
*  Task/Module Name    :  Girgit Utility                                      *
*  File Name           :  MemTracer.c                                         *
*  Author              :  Gokulakrishnan R                                    *
*  Originated          :                                                      *
*                                                                             *
*  Description         :                                                      *
*                      :                                                      *
*                                                                             *
*******************************************************************************
*                                                                             *
*  Last Modification  (Ref. PVCS for Modification History)                    *
*  -------------------------------------------------------                    *
*                                                                             *
******************************************************************************/

#ifndef _MEMTRACER_H_
#define _MEMTRACER_H_

/*============================Structure START=========================================*/
typedef struct MEMTRACER_MEMALLOC_INFO_
{
    unsigned int                    size;
    void                            *Address;
    char                            *FileName;
    int                             LineNumber;
    struct MEMTRACER_MEMALLOC_INFO_ *next;
}MEMTRACER_MEMALLOC_INFO;
/*============================Structure END==========================================*/

/*======================FUNCTION PROTOTYPE START=====================================*/
void *MEMTRACER_Malloc(size_t size, char* file_name, int line_number);
void *MEMTRACER_Realloc(void *old_addr, size_t new_size, char* file_name, int line_number);
void MEMTRACER_Free(void *addr, char* file_name, int line_number);


/**************************************************************************************
 * Function:        ENGAPIMemtracerInit                            
 *                                                                  
 * Description:     Function to start tracing Memory leak in Engine
 *                                                                  
 * Returns:                                                         
 *                                                                   
 * Parameters:      
 *                  
 **************************************************************************************/
void ENGAPIMemtracerInit(void);



/**************************************************************************************
 * Function:        ENGAPIMemtracerGetResult                            
 *                                                                  
 * Description:     Function to get Memory leak value 
 *                                                                  
 * Returns:          The number of memory leak                                               
 *                                                                   
 * Parameters:      
 *                  
 **************************************************************************************/
USHORT ENGAPIMemtracerGetResult(void);


/*=======================FUNCTION PROTOTYPE END======================================*/

/*================================DEFINE START=======================================*/
#define APIMalloc(__X__)            MEMTRACER_Malloc(__X__, __FILE__, __LINE__)
#define APIRealloc(__X__, __Y__)    MEMTRACER_Realloc(__X__, __Y__, __FILE__, __LINE__)
#define APIFree(__X__)              MEMTRACER_Free(__X__, __FILE__, __LINE__)
/*=================================DEFINE END=======================================*/
#endif /* _MEMTRACER_H_ */

