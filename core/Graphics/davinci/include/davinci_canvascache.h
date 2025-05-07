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
*  Task/Module Name    :  Davinci Canvas Cache
*  File Name           :  canvascache.h
*  Description         :  Davinci Internal Functions related to Canvas Cache 
*  Author              :  
*  Originated          :  
*
***************************************************************************************/

#ifndef CANVASCACHE_H_INCLUDED
#define CANVASCACHE_H_INCLUDED



int32_t DavinciCanvasCache_purgeUnused(uint32_t requestedFreeSize);
int32_t DavinciCanvasCache_purgeCanvasCache(DavinciCacheImageList *cacheImageList);
int32_t  DavinciCanvasCache_addCanvas(DavinciCacheImageData *cacheImageData);
int32_t DavinciCanvasCache_dropCanvasReference(DavinciCanvas *canvas);
int32_t DavinciCanvasCache_getCanvasReference(DavinciCacheImageData *cacheImageData);
uint32_t DavinciCanvasCache_getTotalSize(uint32_t cachePartitionID);
void DavinciCanvasCache_initPartition(void);
void DavinciCanvasCache_purgeAllCanvasCachePartition(void);
#endif /* CANVASCACHE_H_INCLUDED */

