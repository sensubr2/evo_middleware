/* *************************************************************************************
*  Copyright (c) 2011  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Task/Module Name    :  Davinci
*  File Name           :  davincidebug.h
*  Description         :  Interface to define macros for logging
*  Author              :  
*  Originated          :
*
***************************************************************************************
*
*  Last Modification
*  -------------------------------------------------------
*  $Revision:   $$Author:     $$Date:     $
*
***************************************************************************************/
#ifndef DAVINCI_MEMTRACTER_H_INCLUDED
#define DAVINCI_MEMTRACTER_H_INCLUDED

typedef struct MEMALLOC_INFO_
{
    unsigned int                    size;
    void                            *Address;
    char                            *fileName;
    int                             lineNumber;
    struct MEMALLOC_INFO_ *next;
	int                              user;
}MEMALLOC_INFO;

extern MEMALLOC_INFO *g_ppstHead ;
extern MEMALLOC_INFO *g_cpstHead ;

/* Generic heap interface */
extern void *memtracer_allocate( int size, int user, char* fileName, int lineNumber);
extern void *memtracer_reallocate( void *base, int newsize , char* fileName, int lineNumber);
extern DAVINCI_MEM_HANDLE memtracer_allocateMoveableBlock( int size, int user, char* fileName, int lineNumber );
extern STATUS memtracer_releaseMoveableBlock( DAVINCI_MEM_HANDLE h, char* fileName, int lineNumber);
extern void memtracer_free( void *p, char* fileName, int lineNumber);
extern void * memtracer_lock(DAVINCI_MEM_HANDLE h);


/* API's used by Animagik for Malloc and Free */

extern STATUS memtracer_AddToList(MEMALLOC_INFO **ppstHead, int size, long **mem, char* fileName, int lineNumber, int user);
extern STATUS memtracer_RemoveFromList(MEMALLOC_INFO **ppstHead, long **mem, char* fileName, int lineNumber);
extern USHORT memtracer_DisplayList(void);
extern void memtracer_DeleteList(void);
extern USHORT memtracer_DisplayCMMList(void);
extern void memtracer_DeleteCMMList(void);
extern void memtracer_stats(UBYTE logSeverity);
extern void memtracercmm_stats(UBYTE logSeverity);
extern long memtracer_getTotalSize(long size);

#define daVinciHEAP_allocate( __size__, __user__)                     memtracer_allocate(__size__, __user__, __FILE__, __LINE__)
#define daVinciHEAP_reallocate(__size__, __user__)                    memtracer_reallocate(__size__, __user__, __FILE__, __LINE__)
#define daVinciHEAP_allocateMoveableBlock(__size__, __user__)         memtracer_allocateMoveableBlock(__size__, __user__, __FILE__, __LINE__)
#define daVinciHEAP_releaseMoveableBlock(bmHandle)                 memtracer_releaseMoveableBlock(bmHandle, __FILE__, __LINE__)
#define daVinciHEAP_free(ptr)                                 memtracer_free(ptr, __FILE__, __LINE__)
#define daVinciHEAP_lock(bmHandle)                                 memtracer_lock(bmHandle)


#endif

