/*******************************************************************************************************

    N D S (c) 2010   L t d

  Project:          daVinci CDI
  Component:        daVinci Graphics Library for CDI Builds
  CVS Module        middleware/davinciCDI
  Author            Isha Dave  
  Description       This file has the implementation of Graphics module memory partition  for the cache
********************************************************************************************************/
#ifndef DAVINCIHEAPCACHE_H_INCLUDED
#define DAVINCIHEAPCACHE_H_INCLUDED

extern DAVINCI_MEM_HANDLE daVinciHeapCache_AllocateMoveableBlock(int size, int user);
extern int32_t daVinciHeapCache_ReleaseMoveableBlock(DAVINCI_MEM_HANDLE h);
extern void *daVinciHeapCache_Lock(DAVINCI_MEM_HANDLE h);
extern int32_t daVinciHeapCache_Unlock(DAVINCI_MEM_HANDLE h);
extern void daVinciHeapCache_Init(int  size, void *baseAddress);
extern void daVinciHeapCache_Shutdown(void);
extern int32_t daVinciHeapCache_GetFreeMemory(uint32_t *freeMemory);
extern int32_t daVinciHeapCache_GetTotalMemory(uint32_t *totalMemory);
extern int32_t daVinciHeapCache_GetUnfragMemory(uint32_t *unfragMemory);
#endif

