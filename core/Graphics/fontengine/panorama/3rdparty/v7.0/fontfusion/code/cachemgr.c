/*
	$Header: /home/archive/FontFusion/FontFusion/cachemanager/cachemgr.c,v 1.27 2012/03/01 09:43:25 mgupta Exp $

 * cachemgr.c
 * Font Fusion Copyright (c) 1999-2012 all rights reserved by Bitstream Inc.
 * http://www.bitstream.com/
 * Author:  Mike Dewsnap
 *
 * This software is the property of Bitstream Inc. and it is furnished
 * under a license and may be used and copied only in accordance with the
 * terms of such license and with the inclusion of the above copyright notice.
 * This software or any other copies thereof may not be provided or otherwise
 * made available to any other person or entity except as allowed under license.
 * No title to and no ownership of the software or intellectual property
 * contained herein is hereby transferred. This information in this software
 * is subject to change without notice
 */


#ifndef FF_FFCONFIG_HEADER
#include "config.h"
#else
#include FF_FFCONFIG_HEADER
#endif 

#include FF_CACHEMANAGER_HEADER
#ifdef T2K_SCALER

#ifndef CM_DEBUG
#define CM_DEBUG	0
#endif


#ifndef CALCHASHIDX
#define CALCHASHIDX(req, hashSize) hashidx = ((req->instCode + req->charCode + req->filterTag + (req->fontCode << 4)) % hashSize)
#endif



#ifndef CMPDESC
#define CMPDESC(cur, req, match) match = \
	((cur->charCode == req->charCode) && \
	 (cur->fontCode == req->fontCode) && \
	 (cur->instCode == req->instCode) && \
	 (cur->filterTag == req->filterTag))
#endif



static void *ff_cm_GetMemory(
	void	*cache,
	int32	 length);

static void CmInitializeCache(
	FF_CM_Class	**pCacheContext,
	int32		  len,
	int32		  hashSize,
	int8		 *cacheptr);

static chardata_hdr *CmAllocMem(
	FF_CM_Class	*pCmGlobals,
	int32		 size);

static chardata_hdr *CmFindChar(
	FF_CM_Class		*pCmGlobals,
	char_desc_t		*req);

static chardata_hdr *CmMakeChar(
	T2K		 **theScaler,
	uint32	   char_code,
	int8	   xFracPenDelta,
	int8	   yFracPenDelta,
	uint8	   greyScaleLevel,
	uint16	   cmd,
	fontCode_t font_code,
	uint32	   inst_code,
	int		  *errCode);

static memory_hdr *CmFreeMem(
	FF_CM_Class		*pCmGlobals,
	chardata_hdr	*p);

#ifdef ENABLE_CACHE_COMPRESSION
static void rle( uint8 * inBuffer, uint32 inLength, uint8* outBuffer, int32 * outLength);
static void unrle( uint8 * inBuffer, uint32 inLength, uint8 * outBuffer, int32 * outLength);
#endif 

#ifdef ENABLE_COMMON_DEFGLYPH
static void  *searchDefGlyfList(void *cache, uint16 cmd);
#endif

#ifdef ENABLE_CACHE_COMPACTION
static memory_hdr* shiftingCompaction ( FF_CM_Class *theCache, memory_hdr *genratedFreeSeg, uint32 lenNeeded );
#endif 

static void deleteLruHead(FF_CM_Class *theCache, chardata_hdr *node);
#ifdef ENABLE_SMARTSCALE
static void deleteCurrentChar(void *theCache);
#endif

#if CM_DEBUG
static void CmCheckCache(FF_CM_Class *pCmGlobals);
#endif 

static const int32 metricsOffset = sizeof(chardata_hdr) + sizeof(char_desc_t);
static const int32 bitmapOffset  = sizeof(chardata_hdr) + sizeof(char_desc_t) + sizeof(cacheSpecs_t);







static void CmInitializeCache(
	FF_CM_Class	**pCacheContext,
	int32		  len,
	int32		  hashSize,
	int8		 *cacheptr)
{
FF_CM_Class *pCmGlobals;
chardata_hdr **hashtemp;

	
	

	if (len < (int32)(sizeof(FF_CM_Class) + hashSize * sizeof(*hashtemp) + sizeof(memory_hdr)))
	{
		pCmGlobals = NULL;
	}
	else
	{
	int index;

		
		

		pCmGlobals = (FF_CM_Class *)cacheptr;
		hashtemp = pCmGlobals->hashtable = (chardata_hdr **)((int8*)cacheptr + sizeof(FF_CM_Class));

		
		for (index =  0; index < hashSize; index++)
			*hashtemp++ = NULL;

		pCmGlobals->freelist		= (memory_hdr *)hashtemp;
		pCmGlobals->freelist->len	= (int32)(len - hashSize * sizeof(chardata_hdr *) - sizeof(FF_CM_Class));
		pCmGlobals->cacheSize		= (int32)pCmGlobals->freelist->len;
		pCmGlobals->freelist->next	= pCmGlobals->freelist->prev = NULL;
		pCmGlobals->lruhead			= pCmGlobals->lrutail = NULL;

#ifdef ENABLE_CACHE_COMPRESSION
		pCmGlobals->bitmapLen						= sizeof(cacheSpecs_t);
		pCmGlobals->compressedBufferLength			= 0;
		pCmGlobals->sizeOfGlobalCompressionBuffer	= sizeof(cacheSpecs_t);
#endif

		pCmGlobals->filterTag = 0;
		pCmGlobals->currHashSize = hashSize;
	}

	*pCacheContext = pCmGlobals;

#if CM_DEBUG
	CmCheckCache(pCmGlobals);
#endif 

}









#ifdef PALM

static MemHandle memH;
static Err PalmErr;
#endif

#ifndef ENABLE_CLIENT_ALLOC
FF_CM_Class *FF_CM_New1(int32 sizeofCache, int32 hashSize, int *errCode)
#else
FF_CM_Class *FF_CM_New1(int32 sizeofCache, int32 hashSize, int *errCode, tsi_ClientAllocMethod allocPtr, tsi_ClientDeAllocMethod freePtr, tsi_ClientReAllocMethod reallocPtr, void * clientArgs)
#endif 
{
FF_CM_Class *pCmGlobals = NULL;
tsiMemObject *mem = NULL;
int8 *cacheptr = NULL;

	
	*errCode = 0;

	
	cacheptr = NULL;

	
	mem = NULL;

#if !defined(CACHE_MALLOC) || defined (ENABLE_CACHE_COMPRESSION)
	
#ifndef ENABLE_CLIENT_ALLOC
	mem = tsi_NewCustomSizeMemhandler( errCode, NUM_CACHE_PTRS);
#else
	mem = tsi_NewCustomSizeMemhandler( errCode, NUM_CACHE_PTRS, allocPtr, freePtr, reallocPtr, clientArgs );
#endif 
	CLIENT_ASSERT( *errCode == 0 );
#endif

	if (!*errCode)
	{
		
#ifdef PALM
		memH = MemHandleNew((uint32)sizeofCache);
		if (memH)
			cacheptr = (int8*)MemHandleLock(memH);
#else
#ifndef CACHE_MALLOC
		if ( (*errCode = CLIENT_SETJMP(mem->env)) == 0)
		{
			cacheptr = (int8*)tsi_AllocMem( mem, (size_t)sizeofCache );
		}
#else
		cacheptr = (int8*)CLIENT_MALLOC( (size_t)sizeofCache );
#endif
#endif

		if (cacheptr)
		{
			
			

			CmInitializeCache(&pCmGlobals, sizeofCache, hashSize, cacheptr);

			
			if (pCmGlobals == NULL)
			{
#ifdef PALM
				
				PalmErr = MemHandleFree( memH );
#else
#ifdef CACHE_FREE
				CACHE_FREE( cacheptr );
#else
				tsi_DeAllocMem( mem, cacheptr );
#endif
#if !defined(CACHE_FREE) || defined (ENABLE_CACHE_COMPRESSION)
				tsi_DeleteMemhandler( mem );
#endif
				*errCode = T2K_ERR_MEM_MALLOC_FAILED;
				return (NULL);
#endif
			}

			
			

			pCmGlobals->mem = mem;
			pCmGlobals->BitmapFilter = NULL;
			pCmGlobals->filterParamsPtr = NULL;

#ifdef ENABLE_COMMON_DEFGLYPH
			pCmGlobals->fontinfo.fontCode = 0;
			pCmGlobals->fontinfo.charCode = 0;
			pCmGlobals->fontinfo.instCode = 0;
#endif	

#ifdef ENABLE_CACHE_COMPRESSION
			pCmGlobals->maxbitmapLen			= sizeof(cacheSpecs_t);
			pCmGlobals->imagedata				= (uint8*)tsi_AllocMem(pCmGlobals->mem, pCmGlobals->maxbitmapLen );
			pCmGlobals->compressedBuffer		= (uint8*)tsi_AllocMem(pCmGlobals->mem, sizeof(cacheSpecs_t) );
			pCmGlobals->getCompressionFunc		= (FF_CM_CompressionPtr)rle;
			pCmGlobals->getDecompressionFunc	= (FF_CM_DecompressionPtr)unrle;
#endif	
		}
		else
		{
#if !defined(CACHE_FREE) || defined (ENABLE_CACHE_COMPRESSION)
			tsi_DeleteMemhandler( mem );
#endif
			*errCode = T2K_ERR_MEM_MALLOC_FAILED;
		}
	}

	
	return (pCmGlobals);
}











void FF_CM_Delete(FF_CM_Class *theCache, int *errCode)
{
#if !defined(CACHE_FREE) || defined (ENABLE_CACHE_COMPRESSION)
tsiMemObject *tempmem = theCache->mem;
#endif

	*errCode = 0;

#ifdef PALM
	MemHandleFree(memH);
	return;
#endif

#ifdef ENABLE_CACHE_COMPRESSION
	
	tsi_DeAllocMem(theCache->mem,theCache->imagedata);
	tsi_DeAllocMem(theCache->mem,theCache->compressedBuffer);
#endif

#ifndef CACHE_FREE
	
	tsi_DeAllocMem(tempmem, (void *)theCache);
#else
	CACHE_FREE( (void *)theCache );
#endif

#if !defined(CACHE_FREE) || defined (ENABLE_CACHE_COMPRESSION)
	
	tsi_DeleteMemhandler(tempmem);
#endif

}




void FF_CM_SetFilter(
			FF_CM_Class *theCache,				
			uint32 theFilterTag,					
			FF_T2K_FilterFuncPtr BitmapFilter,	
			void *filterParamsPtr)				
{
	theCache->BitmapFilter = BitmapFilter;
	theCache->filterParamsPtr = filterParamsPtr;
	theCache->filterTag = theFilterTag;
}








void FF_CM_RenderGlyph(
		FF_CM_Class	 *theCache,
		fontCode_t	  font_code,
		T2K			**theScaler,
		uint32	      char_code,
		int8		  xFracPenDelta,
		int8		  yFracPenDelta,
		uint8		  greyScaleLevel,
		uint16		  cmd,
		int			 *errCode)
{
T2K *tScaler;


chardata_hdr *tempReturnChar;


char_desc_t	request, *prequest;
uint32 inst_code;
cacheSpecs_t *cacheSpecs = NULL;
uint8 deleteFoundNode = 0;
#ifdef ENABLE_COMMON_DEFGLYPH
int32 len = 0;
#endif 

	
	tScaler = *theScaler;

#ifdef ENABLE_T2KPATH
	if((tScaler->path) && (cmd & T2K_SKIP_SCAN_BM) )
	{
		return;
	}
#endif

	
	
	
	inst_code  = (uint32)((((xFracPenDelta & 0x3F) << 14) |
						   ((yFracPenDelta & 0x3F) <<  8) |
#ifdef ENABLE_FRACTIONAL_SIZE
						   ((tScaler->xPixelsPerEm16Dot16 & 0xFC00) << 10) |
						   ((tScaler->yPixelsPerEm16Dot16 & 0xFC00) << 16) |
#endif 
						   0));
	
	
	request.filterTag   = theCache->filterTag;
	request.fontCode	= font_code;
	request.charCode	= (uint16)char_code;
	request.instCode	= inst_code;
	prequest			= &request;

	tempReturnChar		= CmFindChar(theCache, prequest);

	if(tempReturnChar != NULL)
	{

#ifdef ENABLE_COMMON_DEFGLYPH
		len = tempReturnChar->len;
#endif 

		if( (((cmd & T2K_SKIP_SCAN_BM) && !(tempReturnChar->maskBits & NOBITMAP)) ||
			(!(cmd & T2K_SKIP_SCAN_BM) && (tempReturnChar->maskBits & NOBITMAP))) )
		{
			
			
			
			deleteLruHead(theCache, tempReturnChar);
			deleteFoundNode = 1;
		}
	}

#ifdef ENABLE_COMMON_DEFGLYPH
	theCache->fontinfo = request;

	if((tempReturnChar != NULL) && (len == metricsOffset))
	{
		request.charCode = 0;
		request.instCode |= T2K_CODE_IS_GINDEX;
		tempReturnChar = CmFindChar(theCache, prequest);

		if( (tempReturnChar != NULL) &&
			(!(cmd & T2K_SKIP_SCAN_BM) && (tempReturnChar->maskBits & NOBITMAP)) )
		{
			
			
			
			deleteLruHead(theCache, tempReturnChar);
			deleteFoundNode = 1;
		}

	}
#endif 
	if(deleteFoundNode == 1)
	{
		tempReturnChar = NULL;
	}

	if (tempReturnChar != NULL)
	{
		
		
		
		
		
		

#if CM_DEBUG
		printf("Char found in the Cache!!\n");
#endif

		
		if (cmd & T2K_RETURN_OUTLINES)
		{
			
			T2K_RenderGlyph( tScaler, char_code, 0, 0, greyScaleLevel, (int16)(cmd ^ T2K_SCAN_CONVERT), errCode );
		}
		else
			*errCode = 0;

#ifdef ENABLE_CACHE_COMPRESSION

		if(tempReturnChar->maskBits & COMPRESSION)
		{
			
			{
				int32 uncompress_data_len;

				theCache->getDecompressionFunc((uint8*)((uint8*)tempReturnChar + metricsOffset)
												,(tempReturnChar->compressBitmaplen)
												,theCache->imagedata, &uncompress_data_len);
			}	

			cacheSpecs = (cacheSpecs_t*)theCache->imagedata;

			if ( !(cmd & T2K_SKIP_SCAN_BM) )
			{
				if ((cacheSpecs->height == 0) && (cacheSpecs->width == 0))
				{
					tScaler->baseARGB = NULL;
					tScaler->baseAddr = NULL;
				}
				else if (tempReturnChar->maskBits & COLORBITMAP)
				{
					tScaler->baseARGB = (uint32*)(theCache->imagedata + sizeof(cacheSpecs_t));
					tScaler->baseAddr = NULL;
				}
				else
				{
					tScaler->baseAddr = (uint8*)theCache->imagedata + sizeof(cacheSpecs_t);
					tScaler->baseARGB = NULL;
				}
			}
			else
			{
				tScaler->baseARGB = NULL;
				tScaler->baseAddr = NULL;
			}
		}
		else
#endif 
		{
			cacheSpecs = (cacheSpecs_t*)((int8*)tempReturnChar + metricsOffset);

			if (!(cmd & T2K_SKIP_SCAN_BM))
			{
				
				if ( tScaler->baseAddr != NULL && tScaler->internal_baseAddr ) {
					tsi_FastDeAllocN( tScaler->mem, tScaler->baseAddr, T2K_FB_SC_BITMAP );
				}

				if ((cacheSpecs->height == 0) && (cacheSpecs->width == 0))
				{
					tScaler->baseARGB = NULL;
					tScaler->baseAddr = NULL;
				}
				else if ( tempReturnChar->maskBits & COLORBITMAP )
				{
					tScaler->baseARGB = (uint32 *)((uint8*)tempReturnChar + bitmapOffset);
					tScaler->baseAddr = NULL;
				}
				else
				{
					tScaler->baseAddr = (uint8 *)tempReturnChar + bitmapOffset;
					tScaler->baseARGB = NULL;
				}
			}
			else
			{
				tScaler->baseARGB = NULL;
				tScaler->baseAddr = NULL;
			}
		}

		
		tScaler->internal_baseAddr = false;

		
		

		tScaler->horizontalMetricsAreValid			= cacheSpecs->horizontalMetricsAreValid;
		tScaler->xAdvanceWidth16Dot16				= cacheSpecs->xAdvanceWidth16Dot16;
		tScaler->yAdvanceWidth16Dot16				= cacheSpecs->yAdvanceWidth16Dot16;
		tScaler->xLinearAdvanceWidth16Dot16			= cacheSpecs->xLinearAdvanceWidth16Dot16;
		tScaler->yLinearAdvanceWidth16Dot16			= cacheSpecs->yLinearAdvanceWidth16Dot16;
		tScaler->fTop26Dot6							= cacheSpecs->fTop26Dot6;
		tScaler->fLeft26Dot6						= cacheSpecs->fLeft26Dot6;
		tScaler->verticalMetricsAreValid			= cacheSpecs->verticalMetricsAreValid;
		tScaler->vert_xAdvanceWidth16Dot16			= cacheSpecs->vert_xAdvanceWidth16Dot16;
		tScaler->vert_yAdvanceWidth16Dot16			= cacheSpecs->vert_yAdvanceWidth16Dot16;
		tScaler->vert_xLinearAdvanceWidth16Dot16	= cacheSpecs->vert_xLinearAdvanceWidth16Dot16;
		tScaler->vert_yLinearAdvanceWidth16Dot16	= cacheSpecs->vert_yLinearAdvanceWidth16Dot16;
		tScaler->vert_fTop26Dot6					= cacheSpecs->vert_fTop26Dot6;
		tScaler->vert_fLeft26Dot6					= cacheSpecs->vert_fLeft26Dot6;
		tScaler->width								= cacheSpecs->width;
		tScaler->height								= cacheSpecs->height;
		tScaler->rowBytes							= cacheSpecs->rowBytes;
		tScaler->embeddedBitmapWasUsed				= cacheSpecs->embeddedBitmapWasUsed;
		tScaler->glyphIndex							= cacheSpecs->glyphIndex;
	}
	else
	{
		
		
		
		
		

#if CM_DEBUG
		printf("Have to make the character, then put in cache!\n");
#endif

		
		tScaler->theCache = theCache;
		
		tScaler->GetCacheMemory = (FF_GetCacheMemoryPtr)ff_cm_GetMemory;

#ifdef ENABLE_COMMON_DEFGLYPH
		tScaler->searchDefGlyf = (FF_SearchDefGlyph)searchDefGlyfList;
#endif 

#ifdef ENABLE_SMARTSCALE
		tScaler->deleteCurrentChar = (FF_CmDeleteCurrentChar)deleteCurrentChar;
#endif 
		
		FF_Set_T2K_Core_FilterReference( tScaler, theCache->BitmapFilter, theCache->filterParamsPtr );
		
		tempReturnChar = CmMakeChar(theScaler, char_code,
									xFracPenDelta,
									yFracPenDelta,
									greyScaleLevel,
									cmd,
									font_code,
									inst_code,
									errCode);

		if (*errCode == 0)
		{	
			tScaler = *theScaler;

			
			tScaler->theCache = NULL;
			tScaler->GetCacheMemory = NULL;
#ifdef ENABLE_SMARTSCALE
		tScaler->deleteCurrentChar = NULL;
#endif 

#ifdef ENABLE_COMMON_DEFGLYPH
			tScaler->defGlyfFoundInCache = NULL;
#endif 

			FF_Set_T2K_Core_FilterReference( tScaler, NULL, NULL );
		}
	}
}





int16 FF_CM_GlyphInCache(
		FF_CM_Class	 *theCache,
		fontCode_t	  font_code,
		T2K			**theScaler,
		uint32	      char_code,
		int8		  xFracPenDelta,
		int8		  yFracPenDelta,
		uint8		  greyScaleLevel,
		uint16		  cmd,
		int			 *errCode)
{
T2K *tScaler;

chardata_hdr *tempReturnChar;

char_desc_t request, *prequest;
uint32 inst_code;
cacheSpecs_t *cacheSpecs = NULL;
int16 found = false; 
uint8 deleteFoundNode = 0;
#ifdef ENABLE_COMMON_DEFGLYPH
int32 len = 0;
#endif 

	UNUSED(greyScaleLevel);
	UNUSED(cmd);

	*errCode = 0;
	tScaler = *theScaler;
	
	
	
	
	inst_code  = (uint32)(( ((uint32)(xFracPenDelta & 0x3F) << 14) |
							((uint32)(yFracPenDelta & 0x3F) <<  8) |
#ifdef ENABLE_FRACTIONAL_SIZE
						    ((tScaler->xPixelsPerEm16Dot16 & 0xFC00) << 10) |
						    ((tScaler->yPixelsPerEm16Dot16 & 0xFC00) << 16) |
#endif 
							0));
		
	
	request.filterTag   = theCache->filterTag;
	request.fontCode	= font_code;
	request.charCode	= (uint16)char_code;
	request.instCode	= inst_code;
	prequest			= &request;

	tempReturnChar		= CmFindChar(theCache, prequest);

	if(tempReturnChar != NULL)
	{

#ifdef ENABLE_COMMON_DEFGLYPH
		len = tempReturnChar->len;
#endif 

		if( (((cmd & T2K_SKIP_SCAN_BM) && !(tempReturnChar->maskBits & NOBITMAP)) ||
			(!(cmd & T2K_SKIP_SCAN_BM) && (tempReturnChar->maskBits & NOBITMAP))) )
		{
			
			
			
			deleteLruHead(theCache, tempReturnChar);
			deleteFoundNode = 1;
		}
	}

#ifdef ENABLE_COMMON_DEFGLYPH
	theCache->fontinfo = request;

	if((tempReturnChar != NULL) && (len == metricsOffset))
	{
		request.charCode  = 0;
		request.instCode |= T2K_CODE_IS_GINDEX;
		tempReturnChar    = CmFindChar(theCache, prequest);

		if( (tempReturnChar != NULL) &&
			(!(cmd & T2K_SKIP_SCAN_BM) && (tempReturnChar->maskBits & NOBITMAP)) )
		{
			
			
			
			deleteLruHead(theCache, tempReturnChar);
			deleteFoundNode = 1;
		}

	}
#endif 

	if(deleteFoundNode == 1)
	{
		tempReturnChar = NULL;
	}

	if (tempReturnChar != NULL)
	{
		
		found = true;
		
		
		
		
		
		
		

#if CM_DEBUG
		printf("Char found in the Cache!!\n");
#endif

#ifdef ENABLE_CACHE_COMPRESSION

		if(tempReturnChar->maskBits & COMPRESSION)
		{
			
			{
				int32 uncompress_data_len;

				theCache->getDecompressionFunc((uint8*)((uint8*)tempReturnChar + metricsOffset)
												,(tempReturnChar->compressBitmaplen)
												,theCache->imagedata, &uncompress_data_len);
			}	

			cacheSpecs = (cacheSpecs_t*)theCache->imagedata;

			if ( !(cmd & T2K_SKIP_SCAN_BM) ) 
			{
				if ((cacheSpecs->height == 0) && (cacheSpecs->width == 0))
				{
					tScaler->baseARGB = NULL;
					tScaler->baseAddr = NULL;
				}
				else if (tempReturnChar->maskBits & COLORBITMAP)
				{
					tScaler->baseARGB = (uint32*)(theCache->imagedata + sizeof(cacheSpecs_t));
					tScaler->baseAddr = NULL;
				}
				else
				{
					tScaler->baseAddr = (uint8*)theCache->imagedata + sizeof(cacheSpecs_t);
					tScaler->baseARGB = NULL;
				}
			}
			else
			{
				tScaler->baseARGB = NULL;
				tScaler->baseAddr = NULL;
			}
		}
		else
#endif
		{
			cacheSpecs = (cacheSpecs_t*)((int8*)tempReturnChar + metricsOffset);

			if ( !(cmd & T2K_SKIP_SCAN_BM) )
			{
				if ((cacheSpecs->height == 0) && (cacheSpecs->width == 0))
				{
					tScaler->baseARGB = NULL;
					tScaler->baseAddr = NULL;
				}
				else if (tempReturnChar->maskBits & COLORBITMAP)
				{
					tScaler->baseARGB = (uint32 *)((uint8*)tempReturnChar + bitmapOffset);
					tScaler->baseAddr = NULL;
				}
				else
				{
					tScaler->baseAddr = (uint8 *)tempReturnChar + bitmapOffset;
					tScaler->baseARGB = NULL;
				}
			}
			else
			{
				tScaler->baseARGB = NULL;
				tScaler->baseAddr = NULL;
			}
		}

		
		tScaler->internal_baseAddr = false;

		
		

		tScaler->horizontalMetricsAreValid			= cacheSpecs->horizontalMetricsAreValid;
		tScaler->xAdvanceWidth16Dot16				= cacheSpecs->xAdvanceWidth16Dot16;
		tScaler->yAdvanceWidth16Dot16				= cacheSpecs->yAdvanceWidth16Dot16;
		tScaler->xLinearAdvanceWidth16Dot16			= cacheSpecs->xLinearAdvanceWidth16Dot16;
		tScaler->yLinearAdvanceWidth16Dot16			= cacheSpecs->yLinearAdvanceWidth16Dot16;
		tScaler->fTop26Dot6							= cacheSpecs->fTop26Dot6;
		tScaler->fLeft26Dot6						= cacheSpecs->fLeft26Dot6;
		tScaler->verticalMetricsAreValid			= cacheSpecs->verticalMetricsAreValid;
		tScaler->vert_xAdvanceWidth16Dot16			= cacheSpecs->vert_xAdvanceWidth16Dot16;
		tScaler->vert_yAdvanceWidth16Dot16			= cacheSpecs->vert_yAdvanceWidth16Dot16;
		tScaler->vert_xLinearAdvanceWidth16Dot16	= cacheSpecs->vert_xLinearAdvanceWidth16Dot16;
		tScaler->vert_yLinearAdvanceWidth16Dot16	= cacheSpecs->vert_yLinearAdvanceWidth16Dot16;
		tScaler->vert_fTop26Dot6					= cacheSpecs->vert_fTop26Dot6;
		tScaler->vert_fLeft26Dot6					= cacheSpecs->vert_fLeft26Dot6;
		tScaler->width								= cacheSpecs->width;
		tScaler->height								= cacheSpecs->height;
		tScaler->rowBytes							= cacheSpecs->rowBytes;
		tScaler->embeddedBitmapWasUsed				= cacheSpecs->embeddedBitmapWasUsed;
		tScaler->glyphIndex							= cacheSpecs->glyphIndex;
	}

	return found;
}
















static void *ff_cm_GetMemory(void *cache, int32 length)
{
#ifdef ENABLE_CACHE_COMPRESSION
	FF_CM_Class *tempCache = (FF_CM_Class *)cache;
	uint8 *tempReturnChar = NULL;

	length += sizeof(cacheSpecs_t);

	if(length > tempCache->maxbitmapLen)
	{
		tempCache->maxbitmapLen = length;
		tempCache->imagedata = (uint8*)tsi_ReAllocMem(tempCache->mem, (uint8*)(tempCache->imagedata),
														tempCache->maxbitmapLen);
	}

	tempReturnChar = tempCache->imagedata ;

	if(tempReturnChar != NULL)
	{
		tempCache->bitmapLen = length;
		return ((void *)((uint8 *)tempReturnChar + sizeof(cacheSpecs_t)));
	}
#else
	chardata_hdr *tempReturnChar;

	
	tempReturnChar = CmAllocMem((FF_CM_Class *)cache , (int32)(length + bitmapOffset));

	if (tempReturnChar != NULL)
	{
		
		

		((FF_CM_Class *)cache)->imagedata = (uint8*)((uint8*)tempReturnChar + bitmapOffset);

		
		return ((void *)((uint8 *)tempReturnChar + bitmapOffset));
	}
#endif 

	
	return NULL;
}









void FF_CM_Flush(FF_CM_Class *cache, int *errCode)
{
chardata_hdr **hashtemp;
int index;

	*errCode = 0;
	if (cache == NULL)
	{
		*errCode = T2K_ERR_NULL_MEM;
		return;
	}

	hashtemp = cache->hashtable = (chardata_hdr **)((uint8*)cache + sizeof(FF_CM_Class));

	for (index =  0; index < (int)cache->currHashSize; index++)
		*hashtemp++ = NULL;

	cache->freelist			= (memory_hdr *)hashtemp;
	cache->freelist->len	= cache->cacheSize;
	cache->freelist->next	= cache->freelist->prev		= NULL;
	cache->lruhead			= cache->lrutail			= NULL;

	

#ifdef ENABLE_COMMON_DEFGLYPH
	cache->fontinfo.fontCode = 0;
	cache->fontinfo.charCode = 0;
	cache->fontinfo.instCode = 0;
#endif 

#if CM_DEBUG
	CmCheckCache(cache);
#endif 

}


#if CM_DEBUG

static void CmCheckCache(FF_CM_Class *pCmGlobals)
{
int32	error = 0;
int32	freeSize;
int32	usageSize1, usageSize2;
int32	charSize = 0;
int		index;

memory_hdr		*pMem;
chardata_hdr	*pChar;

	
	if (pCmGlobals == NULL)
		return;

	
	usageSize1 = 0;
	for (pChar = pCmGlobals->lruhead;
				 pChar != NULL;
				 pChar = pChar->lrunext)
	{
		usageSize1 += pChar->len;
	}

	
	usageSize2 = 0;
	for (pChar = pCmGlobals->lrutail;
				 pChar != NULL;
				 pChar = pChar->lruprev)
	{
		usageSize2 += pChar->len;
	}

	
	charSize = 0;
	for (index =  0; index < (int)pCmGlobals->currHashSize; index++)
	{
		for (pChar = pCmGlobals->hashtable[index];
					 pChar != NULL;
					 pChar = pChar->next)
		{
			charSize += pChar->len;
		}
	}

	
	freeSize = 0;
	for (pMem = pCmGlobals->freelist;
				pMem != NULL;
				pMem = pMem->next)
	{
		freeSize += pMem->len;
	}

	
	if (usageSize1 != usageSize2)
		error |= 1;
	if (charSize != usageSize1)
		error |= 2;
	if (charSize + freeSize != pCmGlobals->cacheSize)
		error |= 4;
	if (error != 0)
		error |= 8;

	if (error)
		printf("CmCheckCache: ***** error = 0x%x\n", (int16)error);

}
#endif	




static chardata_hdr *CmFindChar(FF_CM_Class *pCmGlobals, char_desc_t *prequest)
{
uint32 hashidx = 0;

chardata_hdr	*current;
chardata_hdr	*temp;
char_desc_t		*curreq;

#if CM_DEBUG
	CmCheckCache(pCmGlobals);
#endif 

	CALCHASHIDX(prequest, pCmGlobals->currHashSize);

	for (current =  pCmGlobals->hashtable[hashidx];
		 current != NULL;
		 current = current->next)
	{
	int match;

		curreq = (char_desc_t *)((int8*)current + sizeof(chardata_hdr));
		CMPDESC(curreq, prequest, match);
		if (match)
		{
			
			if (current != pCmGlobals->lruhead)
			{
				
				if (current == pCmGlobals->lrutail)
				{
					pCmGlobals->lrutail = current->lruprev;
				}
				else
				{
					current->lrunext->lruprev = current->lruprev;
				}

				current->lruprev->lrunext = current->lrunext;

				
				temp = pCmGlobals->lruhead;
				current->lrunext = temp;
				temp->lruprev = current;
				pCmGlobals->lruhead = current;
				current->lruprev = NULL;
			}
			break;
		}
	}

#if CM_DEBUG
	CmCheckCache(pCmGlobals);
#endif 

	return current;
}




static chardata_hdr *CmMakeChar(
		T2K		 **theScaler,
		uint32     char_code,
		int8	   xFracPenDelta,
		int8	   yFracPenDelta,
		uint8	   greyScaleLevel,
		uint16	   cmd,
		fontCode_t font_code,
		uint32	   inst_code,
		int		  *errCode)
{
uint32 hashidx;
char_desc_t *curreq = NULL;
chardata_hdr *tempHdrPtr;

#ifdef ENABLE_COMMON_DEFGLYPH
char_desc_t *temp1 = NULL ;
chardata_hdr *bigNode = NULL;
chardata_hdr *smallNode = NULL;
char_desc_t tempVar;
cacheSpecs_t *tempCacheSpecs;
uint8 flag = 0;
#endif 

#if defined(ENABLE_COMMON_DEFGLYPH) || defined(ENABLE_CACHE_COMPRESSION)
chardata_hdr *tempreturnChar;
#endif 

#ifndef ENABLE_CACHE_COMPRESSION
cacheSpecs_t *currentCharCacheSpecs;
#endif

	
T2K *tScaler = *theScaler;

	
FF_CM_Class *tempCache = (FF_CM_Class *)tScaler->theCache;
void *theFM = tScaler->theFM;

#if CM_DEBUG
	CmCheckCache(tempCache);
#endif 

#ifndef ENABLE_CACHE_COMPRESSION
	tempCache->imagedata = NULL;
#endif 

	
	if (theFM != NULL)
		tScaler->FMRenderGlyph(theFM, font_code, (void **)theScaler,
								char_code, xFracPenDelta, yFracPenDelta,
								greyScaleLevel, cmd, errCode );
	else
	{
#ifdef ENABLE_T2KPATH
		if(tScaler->path != NULL)
		{
			T2K_RenderPath(tScaler, greyScaleLevel, cmd, errCode);
		}
		else
#endif

		{
			T2K_RenderGlyph( tScaler, char_code, xFracPenDelta,yFracPenDelta,
			greyScaleLevel, cmd, errCode );
		}
	}

	if (*errCode)
		return NULL;	

#ifndef ENABLE_CACHE_COMPRESSION
	if ( cmd & T2K_SKIP_SCAN_BM )
	{
	
		if ( tScaler->baseAddr == NULL && tScaler->baseARGB == NULL
#ifdef ENABLE_COMMON_DEFGLYPH
			 && (tScaler->defGlyfFoundInCache == NULL)
#endif 
			)
		{
		
			tempCache->imagedata = (uint8*)ff_cm_GetMemory(tempCache, 0);
			if (tempCache->imagedata == NULL)
				return NULL;
		}
		else if ( tScaler->baseAddr != NULL || tScaler->baseARGB != NULL )
		{
			
			tScaler->baseAddr = NULL;
			tScaler->baseARGB = NULL;
		}

#ifdef ENABLE_COMMON_DEFGLYPH
		if((tScaler->defGlyfFoundInCache == NULL) ||
			(bitmapOffset == ((chardata_hdr*)tScaler->defGlyfFoundInCache)->len))
#endif 
		{
			tempCache->current_char->maskBits |= NOBITMAP;
		}

	} else
	
	
	if ((tScaler->width == 0) && (tScaler->height == 0)
#ifdef ENABLE_COMMON_DEFGLYPH
			 && (tScaler->defGlyfFoundInCache == NULL)
#endif 
			 )
	{
		tempCache->imagedata = (uint8*)ff_cm_GetMemory(tempCache, 0);	
	}

#ifdef	ENABLE_COMMON_DEFGLYPH
	if(tScaler->defGlyfFoundInCache ==NULL && tempCache->imagedata == NULL)
#else
	if (tempCache->imagedata == NULL)
#endif 
		return NULL;
#else
	if ((tScaler->internal_baseAddr == 1) || (tScaler->internal_baseARGB == 1))
	{	
		return NULL;
	}

	if ((tScaler->width == 0) && (tScaler->height == 0))
	{
		tempCache->bitmapLen = sizeof( cacheSpecs_t );
	}

#ifdef ENABLE_COMMON_DEFGLYPH
	if(tScaler->defGlyfFoundInCache == NULL)
#endif 
	{
		
		
		cacheSpecs_t *cacheSpecs;

		
		if(tempCache->bitmapLen > tempCache->sizeOfGlobalCompressionBuffer)
		{
			tempCache->compressedBuffer = (uint8*)tsi_ReAllocMem(tempCache->mem, tempCache->compressedBuffer,
																	2*(tempCache->bitmapLen));
			tempCache->sizeOfGlobalCompressionBuffer = tempCache->bitmapLen;
		}

		cacheSpecs = (cacheSpecs_t*)tempCache->imagedata;

		cacheSpecs->horizontalMetricsAreValid		= (int16)tScaler->horizontalMetricsAreValid;
		cacheSpecs->xAdvanceWidth16Dot16			= tScaler->xAdvanceWidth16Dot16;
		cacheSpecs->yAdvanceWidth16Dot16			= tScaler->yAdvanceWidth16Dot16;
		cacheSpecs->xLinearAdvanceWidth16Dot16		= tScaler->xLinearAdvanceWidth16Dot16;
		cacheSpecs->yLinearAdvanceWidth16Dot16		= tScaler->yLinearAdvanceWidth16Dot16;
		cacheSpecs->fTop26Dot6						= tScaler->fTop26Dot6;
		cacheSpecs->fLeft26Dot6						= tScaler->fLeft26Dot6;
		cacheSpecs->verticalMetricsAreValid			= (int16)tScaler->verticalMetricsAreValid;
		cacheSpecs->vert_xAdvanceWidth16Dot16		= tScaler->vert_xAdvanceWidth16Dot16;
		cacheSpecs->vert_yAdvanceWidth16Dot16		= tScaler->vert_yAdvanceWidth16Dot16;
		cacheSpecs->vert_xLinearAdvanceWidth16Dot16	= tScaler->vert_xLinearAdvanceWidth16Dot16;
		cacheSpecs->vert_yLinearAdvanceWidth16Dot16	= tScaler->vert_yLinearAdvanceWidth16Dot16;
		cacheSpecs->vert_fTop26Dot6					= tScaler->vert_fTop26Dot6;
		cacheSpecs->vert_fLeft26Dot6				= tScaler->vert_fLeft26Dot6;
		cacheSpecs->width							= tScaler->width;
		cacheSpecs->height							= tScaler->height;
		cacheSpecs->rowBytes						= tScaler->rowBytes;
		cacheSpecs->embeddedBitmapWasUsed			= (int16)tScaler->embeddedBitmapWasUsed;
		cacheSpecs->glyphIndex						= tScaler->glyphIndex;


		tempCache->getCompressionFunc(	tempCache->imagedata, tempCache->bitmapLen ,
										tempCache->compressedBuffer, &(tempCache->compressedBufferLength));

		if((tempCache->bitmapLen) > (tempCache->compressedBufferLength))
		{
			tempreturnChar = CmAllocMem((FF_CM_Class *)tempCache ,
								(int32)(tempCache->compressedBufferLength + metricsOffset ));

			if(tempreturnChar == NULL)
				return NULL;

			tempreturnChar->compressBitmaplen = tempCache->compressedBufferLength;

			if((cmd & T2K_SKIP_SCAN_BM))
			{
				tempreturnChar->maskBits |= NOBITMAP;
				tScaler->baseARGB = NULL;
				tScaler->baseAddr = NULL;

			}

			if(tScaler->baseARGB != NULL)
			{
				tempreturnChar->maskBits |= COLORBITMAP;
			}

			tempreturnChar->maskBits |= COMPRESSION; 

			CLIENT_MEMCPY((uint8*)((uint8*)tempreturnChar + metricsOffset),
							tempCache->compressedBuffer,
							tempCache->compressedBufferLength);
		}
		else
		{
			tempreturnChar = CmAllocMem((FF_CM_Class *)tempCache ,
								(int32)(metricsOffset + tempCache->bitmapLen));

			if(tempreturnChar == NULL)
				return NULL;

			if((cmd & T2K_SKIP_SCAN_BM))
			{
				tempreturnChar->maskBits |= NOBITMAP;
				tScaler->baseARGB = NULL;
				tScaler->baseAddr = NULL;
			}

			if ( tScaler->baseARGB != NULL )
			{
				tempreturnChar->maskBits |= COLORBITMAP;
			}

			CLIENT_MEMCPY((uint8*)((uint8*)tempreturnChar + metricsOffset),
								tempCache->imagedata,
								tempCache->bitmapLen);
		}

		tempCache->compressedBufferLength = 0;

	}	

#endif 

#ifdef ENABLE_COMMON_DEFGLYPH
	if(tScaler->glyphIndex == 0 && !(cmd & T2K_CODE_IS_GINDEX))
	{
		if(tScaler->defGlyfFoundInCache != NULL)
		{	
			tempCache->current_char = (chardata_hdr *)tScaler->defGlyfFoundInCache;

#ifdef ENABLE_CACHE_COMPRESSION
			if(tempCache->current_char->maskBits & COMPRESSION)
			{
				
				int32 uncompress_data_len;

				tempCache->getDecompressionFunc((uint8*)((uint8*)tempCache->current_char + metricsOffset)
														,(tempCache->current_char->compressBitmaplen)
														,tempCache->imagedata, &uncompress_data_len);
				

				tempCacheSpecs = (cacheSpecs_t*)tempCache->imagedata;

				if ( !(cmd & T2K_SKIP_SCAN_BM) )
				{
					if ((tempCacheSpecs->height == 0) && (tempCacheSpecs->width == 0))
					{
						tScaler->baseARGB = NULL;
						tScaler->baseAddr = NULL;
					}
					else if (tempCache->current_char->maskBits & COLORBITMAP)
					{
						tScaler->baseARGB = (uint32*)(tempCache->imagedata + sizeof(cacheSpecs_t));
						tScaler->baseAddr = NULL;
					}
					else
					{
						tScaler->baseAddr =  (uint8*)(tempCache->imagedata + sizeof(cacheSpecs_t));
						tScaler->baseARGB = NULL;
					}
				}
			} else
#endif 
			{
				tempCacheSpecs = (cacheSpecs_t*)((uint8*)tScaler->defGlyfFoundInCache + metricsOffset);
				if ( !(cmd & T2K_SKIP_SCAN_BM) )
				{
					if ((tempCacheSpecs->height == 0) && (tempCacheSpecs->width == 0))
					{
						tScaler->baseARGB = NULL;
						tScaler->baseAddr = NULL;
					}
					else if(((chardata_hdr*)tScaler->defGlyfFoundInCache)->maskBits & COLORBITMAP)
					{
						tScaler->baseARGB = (uint32*)((uint8*)tempCache->current_char + bitmapOffset);
						tScaler->baseAddr = NULL;
					}
					else
					{
						tScaler->baseAddr = (uint8*)((uint8*)tempCache->current_char + bitmapOffset);
						tScaler->baseARGB = NULL;
					}
				}
			}

			
			tScaler->internal_baseAddr = false;

			
			

			tScaler->horizontalMetricsAreValid			= tempCacheSpecs->horizontalMetricsAreValid;
			tScaler->xAdvanceWidth16Dot16				= tempCacheSpecs->xAdvanceWidth16Dot16;
			tScaler->yAdvanceWidth16Dot16				= tempCacheSpecs->yAdvanceWidth16Dot16;
			tScaler->xLinearAdvanceWidth16Dot16			= tempCacheSpecs->xLinearAdvanceWidth16Dot16;
			tScaler->yLinearAdvanceWidth16Dot16			= tempCacheSpecs->yLinearAdvanceWidth16Dot16;
			tScaler->fTop26Dot6							= tempCacheSpecs->fTop26Dot6;
			tScaler->fLeft26Dot6						= tempCacheSpecs->fLeft26Dot6;
			tScaler->verticalMetricsAreValid			= tempCacheSpecs->verticalMetricsAreValid;
			tScaler->vert_xAdvanceWidth16Dot16			= tempCacheSpecs->vert_xAdvanceWidth16Dot16;
			tScaler->vert_yAdvanceWidth16Dot16			= tempCacheSpecs->vert_yAdvanceWidth16Dot16;
			tScaler->vert_xLinearAdvanceWidth16Dot16	= tempCacheSpecs->vert_xLinearAdvanceWidth16Dot16;
			tScaler->vert_yLinearAdvanceWidth16Dot16	= tempCacheSpecs->vert_yLinearAdvanceWidth16Dot16;
			tScaler->vert_fTop26Dot6					= tempCacheSpecs->vert_fTop26Dot6;
			tScaler->vert_fLeft26Dot6					= tempCacheSpecs->vert_fLeft26Dot6;
			tScaler->width								= tempCacheSpecs->width;
			tScaler->height								= tempCacheSpecs->height;
			tScaler->rowBytes							= tempCacheSpecs->rowBytes;
			tScaler->embeddedBitmapWasUsed				= tempCacheSpecs->embeddedBitmapWasUsed;
			tScaler->glyphIndex							= tempCacheSpecs->glyphIndex;

		} else {
			
			tempCache->current_char->maskBits |= DEFGLYPHNODE;

			if(tScaler->baseARGB != NULL)
			{
				tempCache->current_char->maskBits |= COLORBITMAP;
			}
			temp1 = (char_desc_t*)((uint8*)tempCache->current_char + sizeof(chardata_hdr));
			temp1->charCode = 0;
			temp1->instCode = inst_code | T2K_CODE_IS_GINDEX;
			temp1->fontCode = font_code;
		}

		bigNode = tempCache->current_char;

		if(tScaler->defGlyfFoundInCache == NULL)
		{
			
			CALCHASHIDX(temp1, tempCache->currHashSize);

			tempHdrPtr = tempCache->hashtable[hashidx];
			tempCache->hashtable[hashidx] = tempCache->current_char;
			tempCache->current_char->next = tempHdrPtr;
			tempCache->current_char->prev = NULL;

			if (tempHdrPtr != NULL)
				tempHdrPtr->prev = tempCache->current_char;
		}

		
		if(tempCache->lruhead == NULL && tempCache->lrutail == NULL)
		{
			tempCache->current_char->lrunext = NULL;
			tempCache->current_char->lruprev = NULL;
			tempCache->lruhead = tempCache->current_char;
			tempCache->lrutail  = tempCache->current_char;
		}
		else
		{
			tempHdrPtr = tempCache->lruhead;

			if(tempCache->current_char != tempHdrPtr)
			{
				
				if (tempHdrPtr != NULL)
					tempHdrPtr->lruprev = tempCache->current_char;

				tempCache->lruhead = tempCache->current_char;
				tempCache->current_char->lrunext = tempHdrPtr;
				tempCache->current_char->lruprev = NULL;

				if (tempCache->lrutail == NULL)
					tempCache->lrutail = tempCache->current_char;
			}
		}

		
		tempVar.charCode = (uint16)char_code;
		tempVar.fontCode = font_code;
		tempVar.instCode = inst_code;

		if(CmFindChar(tempCache, &tempVar) == NULL)
		{
			tempreturnChar = CmAllocMem(tempCache, metricsOffset);

			if(tempreturnChar != NULL && (bigNode == tempCache->lruhead))
			{
				chardata_hdr *nextToHead;
				nextToHead = tempCache->lruhead->lrunext;

				tempCache->lruhead->lrunext = tempreturnChar;
				tempreturnChar->lruprev = tempCache->lruhead;
				tempreturnChar->lrunext = nextToHead;

				if(nextToHead != NULL)
					nextToHead->lruprev = tempreturnChar;

				if(tempCache->lruhead == tempCache->lrutail)
					tempCache->lrutail = tempreturnChar;

				smallNode = tempreturnChar;

				if ((cmd & T2K_SKIP_SCAN_BM) && (bigNode->len == bitmapOffset))
				{
				
					tempreturnChar->maskBits |= NOBITMAP;
				}
				tempreturnChar->maskBits |= DEFGLYPHNODE;

			}
			else
			{
				
				CmFreeMem(tempCache, tempreturnChar);

				return NULL;
			}
		}
		else
		{
			
			
			flag = 1;
			tempHdrPtr = tempCache->lruhead->lrunext;

			if(tempHdrPtr->lrunext != NULL)
				tempHdrPtr->lrunext->lruprev = tempCache->lruhead;

			tempCache->lruhead->lrunext = tempHdrPtr->lrunext;

			tempHdrPtr->lrunext = tempCache->lruhead;
			tempCache->lruhead->lruprev = tempHdrPtr;

			tempCache->lruhead = tempHdrPtr;
			tempHdrPtr->lruprev = NULL;

			if(tempHdrPtr == tempCache->lrutail)
				tempCache->lrutail = tempHdrPtr->lrunext;
		}
	}

	if(flag == 0)
#endif 
	{
		
		
		curreq = (char_desc_t *)((int8*)tempCache->current_char + sizeof(chardata_hdr));

		curreq->charCode = (uint16)char_code;
		curreq->fontCode = font_code;
		curreq->instCode = inst_code;
		curreq->filterTag = tempCache->filterTag;
	}

#if defined(ENABLE_CACHE_COMPRESSION) && defined(ENABLE_COMMON_DEFGLYPH)
	if(tScaler->glyphIndex == 0 && !(cmd & T2K_CODE_IS_GINDEX))
	{
		tempCache->current_char = bigNode;
	}
	else
	{
		bigNode = tempCache->current_char;
	}
#endif 

	
	
#ifndef ENABLE_CACHE_COMPRESSION
#ifdef ENABLE_COMMON_DEFGLYPH
	if(tScaler->glyphIndex == 0 && !(cmd & T2K_CODE_IS_GINDEX))
		curreq = (char_desc_t *)((int8*)bigNode + sizeof(chardata_hdr));

	if(bigNode != NULL || tScaler->glyphIndex != 0 || (cmd & T2K_CODE_IS_GINDEX))
#endif 
	{
		currentCharCacheSpecs = (cacheSpecs_t *)((int8*)curreq + sizeof(char_desc_t));

		currentCharCacheSpecs->horizontalMetricsAreValid		= (int16)tScaler->horizontalMetricsAreValid;
		currentCharCacheSpecs->xAdvanceWidth16Dot16				= tScaler->xAdvanceWidth16Dot16;
		currentCharCacheSpecs->yAdvanceWidth16Dot16				= tScaler->yAdvanceWidth16Dot16;
		currentCharCacheSpecs->xLinearAdvanceWidth16Dot16		= tScaler->xLinearAdvanceWidth16Dot16;
		currentCharCacheSpecs->yLinearAdvanceWidth16Dot16		= tScaler->yLinearAdvanceWidth16Dot16;
		currentCharCacheSpecs->fTop26Dot6						= tScaler->fTop26Dot6;
		currentCharCacheSpecs->fLeft26Dot6						= tScaler->fLeft26Dot6;
		currentCharCacheSpecs->verticalMetricsAreValid			= (int16)tScaler->verticalMetricsAreValid;
		currentCharCacheSpecs->vert_xAdvanceWidth16Dot16		= tScaler->vert_xAdvanceWidth16Dot16;
		currentCharCacheSpecs->vert_yAdvanceWidth16Dot16		= tScaler->vert_yAdvanceWidth16Dot16;
		currentCharCacheSpecs->vert_xLinearAdvanceWidth16Dot16	= tScaler->vert_xLinearAdvanceWidth16Dot16;
		currentCharCacheSpecs->vert_yLinearAdvanceWidth16Dot16	= tScaler->vert_yLinearAdvanceWidth16Dot16;
		currentCharCacheSpecs->vert_fTop26Dot6					= tScaler->vert_fTop26Dot6;
		currentCharCacheSpecs->vert_fLeft26Dot6					= tScaler->vert_fLeft26Dot6;
		currentCharCacheSpecs->width							= tScaler->width;
		currentCharCacheSpecs->height							= tScaler->height;
		currentCharCacheSpecs->rowBytes							= tScaler->rowBytes;
		currentCharCacheSpecs->embeddedBitmapWasUsed			= (int16)tScaler->embeddedBitmapWasUsed;
		currentCharCacheSpecs->glyphIndex						= tScaler->glyphIndex;

		if(!(cmd & T2K_SKIP_SCAN_BM))
		{
			if( tScaler->baseARGB != NULL )
				((chardata_hdr*)((uint8*)curreq - sizeof(chardata_hdr)))->maskBits |= COLORBITMAP;
		}
	}
#endif 

#ifdef ENABLE_COMMON_DEFGLYPH
	if(tScaler->glyphIndex == 0 && !(cmd & T2K_CODE_IS_GINDEX))
	{
		if(smallNode != NULL)
			tempCache->current_char = smallNode;

		curreq = (char_desc_t *)((int8*)tempCache->current_char + sizeof(chardata_hdr));
	}

	if(flag == 0)
#endif 
	{
		
		CALCHASHIDX(curreq, tempCache->currHashSize);

		tempHdrPtr = tempCache->hashtable[hashidx];
		tempCache->hashtable[hashidx] = tempCache->current_char;
		tempCache->current_char->next = tempHdrPtr;
		tempCache->current_char->prev = NULL;

		if (tempHdrPtr != NULL)
			tempHdrPtr->prev = tempCache->current_char;
	}

	
#ifdef ENABLE_COMMON_DEFGLYPH
	if(tScaler->glyphIndex != 0 || (cmd & T2K_CODE_IS_GINDEX))
#endif 
	{
		tempHdrPtr = tempCache->lruhead;

		if (tempHdrPtr != NULL)
			tempHdrPtr->lruprev = tempCache->current_char;

		tempCache->lruhead = tempCache->current_char;
		tempCache->current_char->lrunext = tempHdrPtr;
		tempCache->current_char->lruprev = NULL;

		if (tempCache->lrutail == NULL)
			tempCache->lrutail = tempCache->current_char;
	}

#if CM_DEBUG
	CmCheckCache(tempCache);
#endif 

#ifdef ENABLE_COMMON_DEFGLYPH
	if(tScaler->glyphIndex == 0 && !(cmd & T2K_CODE_IS_GINDEX))
		return bigNode;
	else
#endif 
		return tempCache->current_char;
}




static chardata_hdr *CmAllocMem(FF_CM_Class *pCmGlobals, int32 len)
{
memory_hdr *curseg;
chardata_hdr *temp;
uint32 hashidx;

#if CM_DEBUG
	CmCheckCache(pCmGlobals);
#endif 

	
	SIZEALIGN(len);

	
	for (curseg   = pCmGlobals->freelist;
		 curseg != NULL;
		 curseg = curseg->next)
	{
		if (curseg->len == len)
		{
			goto L2;
		}
		if (curseg->len > (len + (int32)sizeof(memory_hdr)))
		{
			goto L1;
		}
	}

#if CM_DEBUG
	printf("CACHE::: Have to free up some characters!!\n");
#endif

	
	while (pCmGlobals->lrutail != NULL)
	{
		temp = pCmGlobals->lrutail;

		
		if (temp->prev == NULL)
		{
			CALCHASHIDX(((char_desc_t *)((uint8*)temp + sizeof(chardata_hdr))), pCmGlobals->currHashSize) ;
			pCmGlobals->hashtable[hashidx] = temp->next;
		}
		else
		{
			temp->prev->next = temp->next;
		}

		if (temp->next != NULL)
		{
			temp->next->prev = temp->prev;
		}

		
		pCmGlobals->lrutail = temp->lruprev;
		if (temp->lruprev == NULL)
		{
			pCmGlobals->lruhead = NULL;
		}
		else
		{
			pCmGlobals->lrutail->lrunext = NULL;
		}

		
		curseg = CmFreeMem(pCmGlobals, temp);

#ifdef ENABLE_CACHE_COMPACTION
		if ( curseg->len < len )
		{
			curseg = shiftingCompaction ( pCmGlobals, curseg, (len + (int32)sizeof(memory_hdr)) );
		}

		if ( curseg != NULL )
#endif 
		{
			if ( curseg->len == len )
			{
				goto L2;
			}
			else if ( (curseg->len >  (len + (int32)sizeof(memory_hdr))) )
			{
				goto L1;
			}
		}

	}

	return NULL;

L1:	
	temp = (chardata_hdr *)((int8*)curseg + curseg->len - len);
	temp->len = len;
	curseg->len -= len;

	pCmGlobals->current_char = temp;
	temp->maskBits = 0;
	return temp;

L2: 
	if ( curseg->prev != NULL )
	{
		curseg->prev->next = curseg->next;
	}

	if ( curseg->next != NULL )
	{
		curseg->next->prev = curseg->prev;
	}

	pCmGlobals->current_char = (chardata_hdr*)curseg;

	if( pCmGlobals->current_char == (chardata_hdr*)pCmGlobals->freelist)
	{
		pCmGlobals->freelist = pCmGlobals->freelist->next;
		if ( curseg->next != NULL )
		{
			curseg->next->prev = NULL;
		}
	}

	((chardata_hdr*)curseg)->maskBits = 0;
	return (chardata_hdr*)curseg;
}




static memory_hdr *CmFreeMem(FF_CM_Class *pCmGlobals, chardata_hdr *p)
{
memory_hdr *curseg;
memory_hdr *freemem, *prev, *next;

	
	freemem = (memory_hdr *)p;
	for (prev = NULL, next = pCmGlobals->freelist;
		 next != NULL;
		 prev = next, next = next->next)
	{
		if (freemem < next)
		{
			break;
		}
	}

	
	if ((prev != NULL) && ((memory_hdr *)((int8*)prev + prev->len) == freemem))
	{
		if ((next != NULL) && ((memory_hdr *)((int8*)freemem + freemem->len) == next))
		{
			
			prev->len += freemem->len + next->len;
			prev->next = next->next;
			if (next->next != NULL)
				next->next->prev = prev;
		}
		else
		{
			
			prev->len += freemem->len;
		}
		curseg = prev;
	}
	else
	{
		if (prev == NULL)
		{
			pCmGlobals->freelist = freemem;
		}
		else
		{
			prev->next = freemem;
		}

		if ((next != NULL) && ((memory_hdr *)((int8*)freemem + freemem->len) == next))
		{
			
			freemem->len += next->len;
			freemem->prev = next->prev;
			freemem->next = next->next;
			if (next->next != NULL)
				next->next->prev = freemem;
		}
		else
		{
			
			freemem->prev = prev;
			freemem->next = next;
			if (next != NULL)
				next->prev = freemem;
		}
		curseg = freemem;
	}

#if CM_DEBUG
	CmCheckCache(pCmGlobals);
#endif 

	return curseg;
}



#ifdef ENABLE_CACHE_COMPRESSION
static void rle( uint8* inBuffer, uint32 inLength, uint8* outBuffer, int32* outLength)
{
register int last = 0;
register uint8 c;
register uint8 count;
uint8 * origOutBuffer = outBuffer;
uint8 * maxBuffer = (inBuffer + inLength - 1);

	while ( inBuffer <= maxBuffer )
	{
		c = *inBuffer++;

		*outBuffer++ = c;

		if ( c == last )
		{
			count = 0;

			while ( (count < 255) && (inBuffer <= maxBuffer) )
			{

				c = *inBuffer++;

				if ( c == last )
				{
					count++;
				}
				else
				{
					break;
				} 
			}

			*outBuffer++ = count;

			if ( count != 255 && c >= 0 )
			{
				*outBuffer++ = c;
			} 
		}

		last = c;
	}

	*outLength = (int32)(outBuffer - origOutBuffer );

}

static void unrle( uint8* inBuffer, uint32 inLength, uint8* outBuffer, int32* outLength)
{

register int last = 0;
register uint8 c;
register uint8 count;
uint8 * origOutBuffer = outBuffer;
uint8 * maxBuffer = (inBuffer + inLength - 1);

	while ( inBuffer < maxBuffer )
	{
		c = *inBuffer++;

		*outBuffer++ = c;

		if ( c == last )
		{
			count = *inBuffer++;

			while ( count-- > 0 )
			{
				*outBuffer++ = c;
			} 

		} 

		last = c;
	}

	if(*inBuffer != last)
		*outBuffer++ = *inBuffer;

	*outLength = (int32)(outBuffer - origOutBuffer);

}

void FF_CM_SetCompDecomp(FF_CM_Class *theCache,FF_CM_CompressionPtr compression ,
						 FF_CM_DecompressionPtr decompression)
{
	theCache->getCompressionFunc	= compression;
	theCache->getDecompressionFunc	= decompression;
}
#endif 

static void deleteLruHead(FF_CM_Class *theCache, chardata_hdr *node)
{
	int hashidx;

	if (node->prev == NULL)
	{
		CALCHASHIDX(((char_desc_t *)((uint8*)node + sizeof(chardata_hdr))), theCache->currHashSize);
		theCache->hashtable[hashidx] = node->next;
	}
	else
	{
		node->prev->next = node->next;
	}

	if (node->next != NULL)
	{
		node->next->prev = node->prev;
	}

	
	theCache->lruhead = node->lrunext;
	if (node->lrunext == NULL)
	{
		theCache->lrutail = NULL;
	}
	else
	{
		theCache->lruhead->lruprev = NULL;
	}

	CmFreeMem(theCache, node);

}


#ifdef ENABLE_COMMON_DEFGLYPH
static void *searchDefGlyfList(void *cache, uint16 cmd)
{
	FF_CM_Class *theCache = (FF_CM_Class*)cache;
	char_desc_t *prequest = &(theCache->fontinfo);
	chardata_hdr *tempReturnChar = NULL;

	prequest->charCode = 0;
	prequest->instCode |= T2K_CODE_IS_GINDEX;

	tempReturnChar = CmFindChar(theCache, prequest);

	if( (tempReturnChar != NULL) &&
		(!(cmd & T2K_SKIP_SCAN_BM) && (tempReturnChar->maskBits & NOBITMAP)) )
	{

		
		
		
		deleteLruHead(theCache, tempReturnChar);
		tempReturnChar = NULL;
#if CM_DEBUG
	CmCheckCache(theCache);
#endif 
	}

	return tempReturnChar;

}
#endif 

#ifdef ENABLE_CACHE_RESIZE
FF_CM_Class *FF_CM_SetCacheSize(FF_CM_Class* theOldCache, int32 newCacheSize, int32 hashSize, int* errCode)
{
FF_CM_Class *theNewCache;
chardata_hdr *newNode, *headNode;
chardata_hdr *temp;
uint32 hashidx;

	
#ifndef ENABLE_CLIENT_ALLOC
	theNewCache = FF_CM_New1(newCacheSize, hashSize, errCode);
#else
	theNewCache = FF_CM_New1(newCacheSize, hashSize, errCode, theOldCache->mem->allocPtr, theOldCache->mem->freePtr, theOldCache->mem->reallocPtr, theOldCache->mem->clientArgs);
#endif 

	
	if(theNewCache)
	{
		headNode = theOldCache->lruhead;

		

		while(headNode != NULL && theNewCache->freelist->len >= (int32)(metricsOffset + sizeof(memory_hdr)))
		{
			if(theNewCache->freelist->len >= (int32)(headNode->len + sizeof(memory_hdr)))
			{

				

				
				newNode = (chardata_hdr *)((int8*)theNewCache->freelist + theNewCache->freelist->len - headNode->len);
				newNode->len = headNode->len;
				theNewCache->freelist->len -= headNode->len;

				
				CLIENT_MEMCPY(	(uint8*)((uint8*)newNode + sizeof(chardata_hdr)),
						(uint8*)((uint8*)headNode + sizeof(chardata_hdr)),
						(headNode->len - sizeof(chardata_hdr)));

				newNode->len = headNode->len;
				newNode->maskBits = headNode->maskBits;

#ifdef ENABLE_CACHE_COMPRESSION
				newNode->compressBitmaplen	= headNode->compressBitmaplen;
#endif 

				CALCHASHIDX(((char_desc_t *)((uint8*)(headNode) + sizeof(chardata_hdr))), theNewCache->currHashSize);

				
				if(theNewCache->hashtable[hashidx] == NULL)
				{
					theNewCache->hashtable[hashidx] = newNode;
					newNode->prev = NULL;
				}
				else
				{
					temp = theNewCache->hashtable[hashidx];

					while(temp->next != NULL)
					{
						temp = temp->next;
					}

					temp->next = newNode;
					newNode->prev = temp;
				}
				newNode->next = NULL;

				if((theNewCache->lruhead == NULL) && (theNewCache->lrutail == NULL))
				{
					theNewCache->lruhead = newNode;
					newNode->lruprev = NULL;
				}
				else
				{
					temp = theNewCache->lrutail;
					newNode->lruprev = temp;
					temp->lrunext = newNode;
				}
				theNewCache->lrutail = newNode;
				newNode->lrunext = NULL;
			}

			
			headNode = headNode->lrunext;
		}

#if CM_DEBUG
		CmCheckCache(theNewCache);
#endif 

		FF_CM_Delete(theOldCache, errCode);
	}

	return theNewCache;
}
#endif 

#ifdef ENABLE_CACHE_COMPACTION

#ifdef ENABLE_RATIONAL_MIN
uint32 modifiedMin( memory_hdr *temp )
{
	uint32 min;

	min = ( temp->next->len > temp->len ? temp->len:temp->next->len ) ;

	if ( min == (uint32)temp->len )
		min = ((temp->next->len * 3 )+(temp->len))>>2;
	else
		min = ((temp->len * 3 )+(temp->next->len))>>2;

		return min;
}
#endif 


static memory_hdr* shiftingCompaction ( FF_CM_Class *theCache, memory_hdr *genratedFreeSeg, uint32 lenNeeded )
{
	memory_hdr *temp, *seg2, *p, *n;
	uint32 totSegLen;
	chardata_hdr *startAddr = NULL;
	char_desc_t *curreq;
	uint32 lenToCopy;
	register uint32 i;
	uint32 *dest, *src;
	uint32 hashidx;

	memory_hdr *requiredSeg = NULL;
	uint32 requiredSeglen	= 0;

	for ( temp = theCache->freelist; (temp != NULL && temp->next != NULL ); )
	{
#ifdef ENABLE_FACTOR
		if ( (10 * (temp->len + temp->next->len)) >= (int32)( ((uint8*)temp->next - (uint8*)temp)) )
#endif 

#ifdef ENABLE_RATIONAL_MIN
			if ( (10 * modifiedMin(temp)) >= (uint32)( ((uint8*)temp->next - (uint8*)temp)) )
#endif 
			{
#if CM_DEBUG
	CmCheckCache(theCache);
#endif 
				
				seg2 = temp->next;
				totSegLen = 0;

				
				if( seg2->prev != NULL )
				{
					seg2->prev->next = seg2->next;
				}
				if (seg2->next != NULL )
				{
					seg2->next->prev = seg2->prev;
				}

				totSegLen = seg2->len;  

				
				p = temp->prev;
				n = temp->next;
				totSegLen += temp->len;

				
				

				startAddr = (chardata_hdr*)((uint8*)temp + temp->len);
				while ( startAddr < (chardata_hdr*)seg2 )
				{

					
					if ( startAddr->lrunext != NULL )
					{
						startAddr->lrunext->lruprev = (chardata_hdr*)temp;
					}
					if ( startAddr->lruprev != NULL )
					{
						startAddr->lruprev->lrunext = (chardata_hdr*)temp;
					}

					
					if ( startAddr->next != NULL )
					{
						startAddr->next->prev = (chardata_hdr*)temp;
					}

					if ( startAddr->prev != NULL )
					{
						startAddr->prev->next = (chardata_hdr*)temp;
					}
					else
					{
						
						curreq = (char_desc_t*)((uint8*)startAddr + sizeof (chardata_hdr));
						CALCHASHIDX( curreq, theCache->currHashSize );
						theCache->hashtable[hashidx] = (chardata_hdr*)temp;
					}

					if ( startAddr == theCache->lrutail )
					{
						theCache->lrutail = (chardata_hdr*)temp;
					}
					if ( startAddr == theCache->lruhead )
					{
						theCache->lruhead = (chardata_hdr*)temp;
					}

					
					lenToCopy = startAddr->len;
					dest = (uint32*)temp;
					src  = (uint32*)startAddr;

					
					
					if ( temp == theCache->freelist )
					{
						theCache->freelist = (memory_hdr*)((uint8*)temp + lenToCopy);
					}
					temp = (memory_hdr*)((uint8*)temp + lenToCopy);

					startAddr = (chardata_hdr*)((uint8*)startAddr + lenToCopy);

					lenToCopy >>= 2; 

					for (i = 0; i < lenToCopy; i++ )
					{
						dest[i] = src[i];
					}
				}

				
				
				temp->len = totSegLen;
				temp->prev = p;
				temp->next = n;

				if ( p != NULL )
				{
					p->next = temp;
				}

				if ( n != NULL )
				{
					n->prev = temp;
				}

				if ( (requiredSeg == NULL) || (requiredSeglen < (uint32)temp->len) )
				{
					requiredSeg		= temp;
					requiredSeglen	= temp->len;
				}
		}
		else
		{
			if ( (requiredSeg == NULL) || (requiredSeglen < (uint32)temp->len) )
			{
				requiredSeg		= temp;
				requiredSeglen	= temp->len;
			}

			temp = temp->next;
		}
#if CM_DEBUG
	CmCheckCache(theCache);
#endif 
	}


	if ( requiredSeg != NULL )
	{
		if( requiredSeglen >= lenNeeded )
		{
			return requiredSeg;
		}
		else
		{
			return NULL;
		}
	}
	else
	{
		return genratedFreeSeg;
	}
}
#endif  

#ifdef ENABLE_SMARTSCALE
static void deleteCurrentChar(void *theCache)
{
#ifndef ENABLE_CACHE_COMPRESSION
	FF_CM_Class * cache = theCache;
	CmFreeMem(cache, (cache->current_char));
#else
	UNUSED(theCache);
#endif
}
#endif
#endif 





