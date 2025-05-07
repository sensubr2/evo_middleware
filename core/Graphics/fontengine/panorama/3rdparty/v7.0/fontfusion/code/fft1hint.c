/*
	$Header: /home/archive/FontFusion/FontFusion/core/fft1hint.c,v 1.13 2012/01/19 21:11:59 sflynn Exp $

 * fft1hint.c
 * Font Fusion Copyright (c) 1999-2012 all rights reserved by Bitstream Inc.
 * http://www.bitstream.com/
 * http://www.typesolutions.com/
 * Author: Mike Dewsnap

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

#include FF_SYSHEAD_HEADER

#ifdef ENABLE_NATIVE_T1_HINTS

#include FF_DTYPES_HEADER
#include FF_TSIMEM_HEADER
#include FF_UTIL_HEADER
#include FF_T2KSTRM_HEADER
#include FF_TRUETYPE_HEADER
#include FF_FFT1HINT_HEADER
#include FF_UTIL_HEADER



#define CONCURRENT_EDGE_STROKE_HINT_COUNTING



static void SetupStemWeights( FFT1HintClass *t, F16Dot16 scale, int32 *snapVals,
						int32 numSnapVals, int32 StdW , stemSnap_t *pSnapZones, int32 *numSnapZones);

static void SetInterpolation( FFT1HintClass *t);

static void DoVStrokes( FFT1HintClass *t, int32 firstIndex, int32 lastIndex, int16 *xOrus,
				F26Dot6 *xPix, int iParent);

static void DoHStrokes( FFT1HintClass *t, int32 firstIndex, int32 lastIndex, int16 *yOrus,
				F26Dot6 *yPix, int iParent);


static void SetupInput( FFT1HintClass *t );

static void DoExtraStrokes( FFT1HintClass *t,
				int16 *num_x, int16 *num_y,
				int16 *xOrus, F26Dot6 *xPix,
				int16 *yOrus, F26Dot6 *yPix,
				int16 *extraXStoke, int16 *extraYStroke,
				int16 *numExtraX, int16 *numExtraY);

static void DoExtraEdges(FFT1HintClass *t,
					int16 *num_x, int16 *num_y,
					int16 *xOrus, F26Dot6 *xPix,
					int16 *yOrus, F26Dot6 *yPix,
					int16	*extraXEdgeDelta,
					int16	*extraYEdgeDelta,
					int16	*extraXEdgeIndex,
					int16	*extraYEdgeIndex,
					int16	*extraXEdgeThresh,
					int16	*extraYEdgeThresh,
					int16 *numExtraX, int16 *numExtraY);


static void mpi_AllocMemPool( FFT1HintMempool_t* pool,int size);

static void  mpi_ReAllocMemPool(FFT1HintMempool_t* pool,int size);

static void mpi_DeallocMemPool(FFT1HintMempool_t* pool);

static uint32 mpi_AllocMem( FFT1HintMempool_t* pool,  int size  );

static uint32 mpi_ReAllocMem(FFT1HintMempool_t* pool, uint32 allocPtr, int newSize);



static void FlipContourDirection(GlyphClass *glyph, int16 group_flag)
{
int16	ctr, j;
int16	*oox = 0;
int16	*ooy = 0;
F26Dot6	*x = 0;
F26Dot6	*y = 0;


	if (group_flag == 0)
	{
		oox = glyph->oox;
		ooy = glyph->ooy;
	}
	else
	{
		x = glyph->x;
		y = glyph->y;
	}

	for ( ctr = 0; ctr < glyph->contourCount; ctr++ ) {
		int16	flips, start, end;

		start	= glyph->sp[ctr];
		end		= glyph->ep[ctr];

		flips = (int16)((end - start)/2);
		start++;
		if (group_flag == 0)
		{
			for ( j = 0; j < flips; j++ ) {
				int16	tempX, tempY;

				int16   indexA = (int16)(start + j);
				int16   indexB = (int16)(end   - j);

				tempX	= oox[indexA];
				tempY	= ooy[indexA];

				oox[indexA]	= oox[indexB];
				ooy[indexA]	= ooy[indexB];

				oox[indexB]	= tempX;
				ooy[indexB]	= tempY;
			}
		}
		else
		{
			for ( j = 0; j < flips; j++ ) {
				F26Dot6	tempX, tempY;

				int16   indexA = (int16)(start + j);
				int16   indexB = (int16)(end   - j);

				tempX	= x[indexA];
				tempY	= y[indexA];

				x[indexA]	= x[indexB];
				y[indexA]	= y[indexB];

				x[indexB]	= tempX;
				y[indexB]	= tempY;
			}
		}
	}
}




FFT1HintClass *New_FFT1HintClass( tsiMemObject *mem, int16 units_per_em )
{
	int i;
	FFT1HintClass *t = (FFT1HintClass *) tsi_AllocMem( mem, sizeof( FFT1HintClass ) );

	t->mem				= mem;				
	t->upem				= units_per_em;		
	t->xPixelsPerEm		= -1;
	t->yPixelsPerEm		= -1;
	t->xScale			= -1;				
	t->yScale			= -1;				
	t->numBlueValues	= -1;				
	t->BlueFuzz			= -1;
	t->BlueShift		= -1;
	t->BlueShiftPix		= 0;
	t->StdHW			= -1;				
	t->StdVW			= -1;				
	t->numSnapV			= 0;				
	t->numSnapH			= 0;				
	t->numSnapVZones	= 0;				
	t->numSnapHZones	= 0;				

	t->numHintSets		= 0;				
	t->onepix			= 1 << 6;			
	t->pixrnd			= 1 << 5;			
	t->pixfix			= 0xFFFFFFC0;		
	t->xpos				= 0;				
	t->ypos				= 0;
	t->num_tcb			= 0;
	t->suppressOvershoots	= 1;				

	t->numextraXStroke	= 0;
	t->numextraYStroke	= 0;
	t->numextraXEdge	= 0;
	t->numextraYEdge	= 0;

	t->xgcount_ptr = (int16 *)tsi_AllocMem( t->mem, WIDTH_CHUNK * sizeof( int16 ) );
	t->xgcount_ml = WIDTH_CHUNK;
	t->num_xgcount = 0;
	CLIENT_MEMSET((void *)t->xgcount_ptr, 0, WIDTH_CHUNK * sizeof(int16));

	t->ygcount_ptr = (int16 *)tsi_AllocMem( t->mem, WIDTH_CHUNK * sizeof( int16 ) );
	t->ygcount_ml = WIDTH_CHUNK;
	t->num_ygcount = 0;
	CLIENT_MEMSET((void *)t->ygcount_ptr, 0, WIDTH_CHUNK * sizeof(int16));

	t->xOrus_ptr = (int16 *)tsi_AllocMem( t->mem, WIDTH_CHUNK * sizeof( int16 ) );
	t->xOrus_num_ml = WIDTH_CHUNK;
	t->numxOrus = 0;

	t->yOrus_ptr = (int16 *)tsi_AllocMem( t->mem, WIDTH_CHUNK * sizeof( int16 ) );
	t->yOrus_num_ml = WIDTH_CHUNK;
	t->numyOrus = 0;

	t->xbgcount_ptr = (int16 *)tsi_AllocMem( t->mem, WIDTH_CHUNK * sizeof( int16 ) );
	t->xbgcount_ml = WIDTH_CHUNK;
	t->numxbgcount = 0;
	CLIENT_MEMSET((void *)t->xbgcount_ptr, 0, WIDTH_CHUNK * sizeof(int16));

	t->ybgcount_ptr = (int16 *)tsi_AllocMem( t->mem, WIDTH_CHUNK * sizeof( int16 ) );
	t->ybgcount_ml = WIDTH_CHUNK;
	t->numybgcount = 0;
	CLIENT_MEMSET((void *)t->ybgcount_ptr, 0, WIDTH_CHUNK * sizeof(int16));

	t->extraXStrokeOrus_ptr = (int16 *)tsi_AllocMem( t->mem, WIDTH_CHUNK * sizeof( int16 ) );
	t->extraXStrokeOrus_ml = WIDTH_CHUNK;
	t->numextraXStroke = 0;

	t->extraYStrokeOrus_ptr = (int16 *)tsi_AllocMem( t->mem, WIDTH_CHUNK * sizeof( int16 ) );
	t->extraYStrokeOrus_ml = WIDTH_CHUNK;
	t->numextraYStroke = 0;

	t->extraXStrokeGlyphCount_ptr = (int16 *)tsi_AllocMem( t->mem, WIDTH_CHUNK * sizeof( int16 ) );
	t->extraXStrokeGlyphCount_ml = WIDTH_CHUNK;
	t->numextraXStrokeGlyphCount = 0;

	t->extraYStrokeGlyphCount_ptr = (int16 *)tsi_AllocMem( t->mem, WIDTH_CHUNK * sizeof( int16 ) );
	t->extraYStrokeGlyphCount_ml = WIDTH_CHUNK;
	t->numextraYStrokeGlyphCount = 0;

	t->extraEdgeX_ml = WIDTH_CHUNK;
	t->extraEdgeY_ml = WIDTH_CHUNK;
	t->extraXEdgeThresh_ptr = (int16 *)tsi_AllocMem( t->mem, WIDTH_CHUNK * sizeof( int16 ) );
	t->extraYEdgeThresh_ptr = (int16 *)tsi_AllocMem( t->mem, WIDTH_CHUNK * sizeof( int16 ) );
	t->extraXEdgeDelta_ptr  = (int16 *)tsi_AllocMem( t->mem, WIDTH_CHUNK * sizeof( int16 ) );
	t->extraYEdgeDelta_ptr = (int16 *)tsi_AllocMem( t->mem, WIDTH_CHUNK * sizeof( int16 ) );
	t->extraXEdgeIndex_ptr = (int16 *)tsi_AllocMem( t->mem, WIDTH_CHUNK * sizeof( int16 ) );
	t->extraYEdgeIndex_ptr = (int16 *)tsi_AllocMem( t->mem, WIDTH_CHUNK * sizeof( int16 ) );
	t->extraXEdgeGlyphCount_ptr = (int16 *)tsi_AllocMem( t->mem, WIDTH_CHUNK * sizeof( int16 ) );
	t->extraYEdgeGlyphCount_ptr = (int16 *)tsi_AllocMem( t->mem, WIDTH_CHUNK * sizeof( int16 ) );
	for(i=0 ; i<5 ; i++)
	{
		t->pool[i] = (FFT1HintMempool_t *)tsi_AllocMem( t->mem, sizeof( FFT1HintMempool_t ) );
		t->pool[i]->currentPtr = 0 ;
		t->pool[i]->prevPtr = 0;
		t->pool[i]->totalBytes =0;
		t->pool[i]->mem =t->mem;
	}

	return t; 
}


void SetupInput( FFT1HintClass *t)
{
	int i,index, k;
	int16 val;
	int j,jj, swap;
#ifdef CONCURRENT_EDGE_STROKE_HINT_COUNTING
	int p,q,m,n;
#endif
	F26Dot6 temp_p;
	int16   temp_hint;
	int count;
	int had_hints;
	FFT1HintMempool_t *pool[5];
	for(j=0 ; j<5 ; j++)
	{
		pool[j] = t->pool[j];

	}
	
	t->hintmarkers_x_ptr = (int16 *)tsi_AllocMem( t->mem, DEPTH_CHUNK * sizeof( int16 ) );
	t->hintmarkers_x_ml = DEPTH_CHUNK;
	t->num_hintmarkers_x = 0;
	CLIENT_MEMSET((void *)t->hintmarkers_x_ptr, 0, DEPTH_CHUNK * sizeof(int16));

	t->num_x_hint_sets_ml = DEPTH_CHUNK;

	t->x_hints = (hints_t *)tsi_AllocMem( t->mem, DEPTH_CHUNK * sizeof( hints_t ) );
	t->x_strokes = (extraStroke_t *)tsi_AllocMem( t->mem, DEPTH_CHUNK * sizeof( extraStroke_t ) );
	t->x_edges = (extraEdge_t *)tsi_AllocMem( t->mem, DEPTH_CHUNK * sizeof( extraEdge_t ) );

	t->nxIntOrus_ptr = (int16 *)tsi_AllocMem( t->mem, DEPTH_CHUNK * sizeof( int16 ) );
	t->xInt_num_ml = DEPTH_CHUNK;
	t->numxIntOrus = 0;

	
	t->hintmarkers_y_ptr = (int16 *)tsi_AllocMem( t->mem, DEPTH_CHUNK * sizeof( int16 ) );
	t->hintmarkers_y_ml = DEPTH_CHUNK;
	t->num_hintmarkers_y = 0;
	CLIENT_MEMSET((void *)t->hintmarkers_y_ptr, 0, DEPTH_CHUNK * sizeof( int16 ));

	t->num_y_hint_sets_ml = DEPTH_CHUNK;

	t->y_hints = (hints_t *)tsi_AllocMem( t->mem, DEPTH_CHUNK * sizeof( hints_t ) );
	t->y_strokes = (extraStroke_t *)tsi_AllocMem( t->mem, DEPTH_CHUNK * sizeof( extraStroke_t) );
	t->y_edges = (extraEdge_t *)tsi_AllocMem( t->mem, DEPTH_CHUNK * sizeof( extraEdge_t ) );

	t->nyIntOrus_ptr = (int16 *)tsi_AllocMem( t->mem, DEPTH_CHUNK * sizeof( int16 ) );
	t->yInt_num_ml = DEPTH_CHUNK;
	t->numyIntOrus = 0;

	
	for (count = 0; count < DEPTH_CHUNK; count++)
	{
		t->x_hints[count].offsetHintArray = 0;
		t->x_hints[count].num_hints = 0;
		t->x_hints[count].num_hints_ml = WIDTH_CHUNK;

		t->y_hints[count].offsetHintArray = 0;
		t->y_hints[count].num_hints = 0;
		t->y_hints[count].num_hints_ml = WIDTH_CHUNK;

		t->x_strokes[count].hint_array = NULL;
		t->x_strokes[count].num_hints = 0;

		t->y_strokes[count].hint_array = NULL;
		t->y_strokes[count].num_hints = 0;

		t->x_edges[count].EdgeThresh = NULL;
		t->x_edges[count].EdgeDelta = NULL;
		t->x_edges[count].EdgeIndex = NULL;
		t->x_edges[count].numEdges = 0;

		t->y_edges[count].EdgeThresh = NULL;
		t->y_edges[count].EdgeDelta = NULL;
		t->y_edges[count].EdgeIndex = NULL;
		t->y_edges[count].numEdges = 0;
	}


	
	j=0;
	i=0;
	k=0;
	jj =0;
	index = 0;
	val = 0;

	

	t->x_hints[0].num_hints = 0;
	t->x_hints[0].num_hints_ml = WIDTH_CHUNK;
	t->x_hints[0].offsetHintArray = mpi_AllocMem( pool[POOL_HINTARRAY], sizeof(int16)*WIDTH_CHUNK );
	t->x_hints[0].offsetHintPix = mpi_AllocMem( pool[POOL_HINTPIX], WIDTH_CHUNK * sizeof( F26Dot6) );
	t->x_hints[0].offsetOffsetPtr = mpi_AllocMem( pool[POOL_OFFSETPTR], WIDTH_CHUNK * sizeof( F26Dot6) );
	t->x_hints[0].offsetIntOrus = mpi_AllocMem( pool[POOL_INTORUS], WIDTH_CHUNK * sizeof( int16 ) );
	t->x_hints[0].offsetMultPtr = mpi_AllocMem( pool[POOL_MULTPTR], WIDTH_CHUNK * sizeof( F26Dot6) );

#ifdef CONCURRENT_EDGE_STROKE_HINT_COUNTING
	
	p=0;
	q=0;

	
	m=0;
	n=0;
#endif
	
	while (i < t->numxOrus
#ifdef CONCURRENT_EDGE_STROKE_HINT_COUNTING
		|| q < t->numextraXStroke ||n < t->numextraXEdge
#endif
		)
	{
		had_hints = 0;
		while ((val == t->xgcount_ptr[jj]) && (val != -999) && (j < t->numxOrus))
		{

			((int16*)((int8*)(pool[POOL_HINTARRAY]->memPool) + t->x_hints[index].offsetHintArray))[t->x_hints[index].num_hints] = t->xOrus_ptr[j];
			t->x_hints[index].num_hints++;

			if ((t->x_hints[index].num_hints) >= t->x_hints[index].num_hints_ml)
			{
				t->x_hints[index].num_hints_ml = (int16)(t->x_hints[index].num_hints_ml + WIDTH_CHUNK);
				t->x_hints[index].offsetHintArray = mpi_ReAllocMem( pool[POOL_HINTARRAY], t->x_hints[index].offsetHintArray , (t->x_hints[index].num_hints_ml) * sizeof(int16)  );
				t->x_hints[index].offsetHintPix =   mpi_ReAllocMem( pool[POOL_HINTPIX], t->x_hints[index].offsetHintPix , (t->x_hints[index].num_hints_ml) * sizeof(F26Dot6) );
				t->x_hints[index].offsetOffsetPtr = mpi_ReAllocMem( pool[POOL_OFFSETPTR], t->x_hints[index].offsetOffsetPtr , (t->x_hints[index].num_hints_ml) * sizeof(F26Dot6) );
				t->x_hints[index].offsetMultPtr =   mpi_ReAllocMem( pool[POOL_MULTPTR], t->x_hints[index].offsetMultPtr , (t->x_hints[index].num_hints_ml) * sizeof(F26Dot6) );
				t->x_hints[index].offsetIntOrus =	   mpi_ReAllocMem( pool[POOL_INTORUS], t->x_hints[index].offsetIntOrus , (t->x_hints[index].num_hints_ml) * sizeof(int16) );				
			}

			j++;
			jj++;
			t->hintmarkers_x_ptr[index] = val;
		}
#ifdef CONCURRENT_EDGE_STROKE_HINT_COUNTING
		
		
		t->x_strokes[index].hint_array = (int16 *)tsi_AllocMem( t->mem, WIDTH_CHUNK * sizeof( int16 ) );
		t->x_strokes[index].num_hints = 0;
		t->x_strokes[index].num_hints_ml = WIDTH_CHUNK;

		while ((val == t->extraXStrokeGlyphCount_ptr[p]) && (p < t->numextraXStroke))
		{
			t->x_strokes[index].hint_array[t->x_strokes[index].num_hints] = t->extraXStrokeOrus_ptr[p];
			t->x_strokes[index].num_hints++;

			if ((t->x_strokes[index].num_hints) >= t->x_strokes[index].num_hints_ml)
				{
					t->x_strokes[index].num_hints_ml = (int16)(t->x_strokes[index].num_hints_ml + WIDTH_CHUNK);
					t->x_strokes[index].hint_array = (int16 *)tsi_ReAllocMem( t->mem, t->x_strokes[index].hint_array , (t->x_strokes[index].num_hints_ml) * sizeof(int16) );
				}
			p++;
		}
		if (t->x_strokes[index].num_hints == 0)
		{
			tsi_DeAllocMem( t->mem, t->x_strokes[index].hint_array );
		}

		q = p;

		
		t->x_edges[index].EdgeThresh = (int16 *)tsi_AllocMem( t->mem, WIDTH_CHUNK * sizeof( int16 ) );
		t->x_edges[index].EdgeDelta = (int16 *)tsi_AllocMem( t->mem, WIDTH_CHUNK * sizeof( int16 ) );
		t->x_edges[index].EdgeIndex = (int16 *)tsi_AllocMem( t->mem, WIDTH_CHUNK * sizeof( int16 ) );
		t->x_edges[index].numEdges = 0;
		t->x_edges[index].numEdges_ml = WIDTH_CHUNK;
	
		while ((val == t->extraXEdgeGlyphCount_ptr[m]) && (m < t->numextraXEdge))
		{
			t->x_edges[index].EdgeThresh[t->x_edges[index].numEdges ] = t->extraXEdgeThresh_ptr[m];
			t->x_edges[index].EdgeDelta[t->x_edges[index].numEdges ] = t->extraXEdgeDelta_ptr[m];
			t->x_edges[index].EdgeIndex[t->x_edges[index].numEdges ] = t->extraXEdgeIndex_ptr[m];
			t->x_edges[index].numEdges++;

			if ((t->x_edges[index].numEdges) >= t->x_edges[index].numEdges_ml)
			{
				t->x_edges[index].numEdges_ml = (int16)(t->x_edges[index].numEdges_ml + WIDTH_CHUNK);
				t->x_edges[index].EdgeThresh = (int16 *)tsi_ReAllocMem( t->mem, t->x_edges[index].EdgeThresh , (t->x_edges[index].numEdges_ml) * sizeof(int16) );
				t->x_edges[index].EdgeDelta = (int16 *)tsi_ReAllocMem( t->mem, t->x_edges[index].EdgeDelta , (t->x_edges[index].numEdges_ml) * sizeof(int16) );
				t->x_edges[index].EdgeIndex = (int16 *)tsi_ReAllocMem( t->mem, t->x_edges[index].EdgeIndex , (t->x_edges[index].numEdges_ml) * sizeof(int16) );
			}

			m++;
		}

		if (t->x_edges[index].numEdges == 0)
		{
			tsi_DeAllocMem( t->mem, t->x_edges[index].EdgeThresh );
			tsi_DeAllocMem( t->mem, t->x_edges[index].EdgeDelta );
			tsi_DeAllocMem( t->mem, t->x_edges[index].EdgeIndex );
		}

		n = m;
		
		if ((t->x_hints[index].num_hints + t->x_edges[index].numEdges + t->x_strokes[index].num_hints ) >= t->x_hints[index].num_hints_ml)
		{
			t->x_hints[index].num_hints_ml = (int16)(t->x_hints[index].num_hints + t->x_edges[index].numEdges + t->x_strokes[index].num_hints);
			t->x_hints[index].offsetHintArray = mpi_ReAllocMem( pool[POOL_HINTARRAY], t->x_hints[index].offsetHintArray , (t->x_hints[index].num_hints_ml) * sizeof(int16)  );
			t->x_hints[index].offsetHintPix =   mpi_ReAllocMem( pool[POOL_HINTPIX], t->x_hints[index].offsetHintPix , (t->x_hints[index].num_hints_ml) * sizeof(F26Dot6) );
			t->x_hints[index].offsetOffsetPtr = mpi_ReAllocMem( pool[POOL_OFFSETPTR], t->x_hints[index].offsetOffsetPtr , (t->x_hints[index].num_hints_ml) * sizeof(F26Dot6) );
			t->x_hints[index].offsetMultPtr =   mpi_ReAllocMem( pool[POOL_MULTPTR], t->x_hints[index].offsetMultPtr , (t->x_hints[index].num_hints_ml) * sizeof(F26Dot6) );
			t->x_hints[index].offsetIntOrus =	   mpi_ReAllocMem( pool[POOL_INTORUS], t->x_hints[index].offsetIntOrus , (t->x_hints[index].num_hints_ml) * sizeof(int16) );				
		}
#endif

		t->num_hintmarkers_x++;

		if (t->xgcount_ptr[jj] == -999)
		{
			i = j;
			if (t->x_hints[index].num_hints > 0)
			{
				had_hints = 1;
				index++;
			}

			if ((t->num_hintmarkers_x) >= t->hintmarkers_x_ml)
			{
				
				t->hintmarkers_x_ml = (int16)(t->hintmarkers_x_ml + DEPTH_CHUNK);
				t->hintmarkers_x_ptr = (int16 *)tsi_ReAllocMem( t->mem, t->hintmarkers_x_ptr , (t->hintmarkers_x_ml) * sizeof(int16) );

				
				t->hintmarkers_y_ml = (int16)(t->hintmarkers_y_ml + DEPTH_CHUNK);
				t->hintmarkers_y_ptr = (int16 *)tsi_ReAllocMem( t->mem, t->hintmarkers_y_ptr , (t->hintmarkers_x_ml) * sizeof(int16) );
			}

			t->hintmarkers_x_ptr[index] = t->xbgcount_ptr[k++];
			jj++;
			val = t->xgcount_ptr[jj];

			
			if ((index) >= t->num_x_hint_sets_ml)
			{
			int extCount, startIndex = t->num_x_hint_sets_ml;

				
				t->num_x_hint_sets_ml = (int16)(t->num_x_hint_sets_ml + DEPTH_CHUNK);
				t->x_hints = (hints_t *)tsi_ReAllocMem( t->mem, t->x_hints , (t->num_x_hint_sets_ml) * sizeof(hints_t) );
				t->x_strokes = (extraStroke_t *)tsi_ReAllocMem( t->mem, t->x_strokes , (t->num_x_hint_sets_ml) * sizeof(extraStroke_t) );
				t->x_edges = (extraEdge_t *)tsi_ReAllocMem( t->mem, t->x_edges , (t->num_x_hint_sets_ml) * sizeof(extraEdge_t) );

				
				t->num_y_hint_sets_ml = (int16)(t->num_x_hint_sets_ml + DEPTH_CHUNK);
				t->y_hints = (hints_t *)tsi_ReAllocMem( t->mem, t->y_hints , (t->num_y_hint_sets_ml) * sizeof(hints_t) );
				t->y_strokes = (extraStroke_t *)tsi_ReAllocMem( t->mem, t->y_strokes , (t->num_y_hint_sets_ml) * sizeof(extraStroke_t) );
				t->y_edges = (extraEdge_t *)tsi_ReAllocMem( t->mem, t->y_edges , (t->num_y_hint_sets_ml) * sizeof(extraEdge_t) );

				
				for (extCount = startIndex; extCount < t->num_x_hint_sets_ml; extCount++)
				{
					t->x_hints[extCount].offsetHintArray = 0;
					t->x_hints[extCount].num_hints = 0;
					t->x_hints[extCount].num_hints_ml = WIDTH_CHUNK;
			
					t->y_hints[extCount].offsetHintArray = 0;
					t->y_hints[extCount].num_hints = 0;
					t->y_hints[extCount].num_hints_ml = WIDTH_CHUNK;
			
					t->x_strokes[extCount].hint_array = NULL;
					t->x_strokes[extCount].num_hints = 0;
			
					t->y_strokes[extCount].hint_array = NULL;
					t->y_strokes[extCount].num_hints = 0;
			
					t->x_edges[extCount].EdgeThresh = NULL;
					t->x_edges[extCount].EdgeDelta = NULL;
					t->x_edges[extCount].EdgeIndex = NULL;
					t->x_edges[extCount].numEdges = 0;
			
					t->y_edges[extCount].EdgeThresh = NULL;
					t->y_edges[extCount].EdgeDelta = NULL;
					t->y_edges[extCount].EdgeIndex = NULL;
					t->y_edges[extCount].numEdges = 0;
				}
			}

			if ((index) >= t->xInt_num_ml )
			{
				
				t->xInt_num_ml = (int16)(t->xInt_num_ml + DEPTH_CHUNK);
				t->nxIntOrus_ptr = (int16 *)tsi_ReAllocMem( t->mem, t->nxIntOrus_ptr , (t->xInt_num_ml) * sizeof(int16) );

				
				t->yInt_num_ml = (int16)(t->yInt_num_ml + DEPTH_CHUNK);
				t->nyIntOrus_ptr = (int16 *)tsi_ReAllocMem( t->mem, t->nyIntOrus_ptr , (t->yInt_num_ml) * sizeof(int16) );
			}

			if (had_hints)
			{
				t->x_hints[index].num_hints = 0;
				t->x_hints[index].num_hints_ml = WIDTH_CHUNK;
				t->x_hints[index].offsetHintArray = mpi_AllocMem( pool[POOL_HINTARRAY], sizeof(int16)*WIDTH_CHUNK );
				t->x_hints[index].offsetHintPix = mpi_AllocMem( pool[POOL_HINTPIX], WIDTH_CHUNK * sizeof( F26Dot6) );

				t->x_hints[index].offsetOffsetPtr = mpi_AllocMem( pool[POOL_OFFSETPTR], WIDTH_CHUNK * sizeof( F26Dot6) );
				t->x_hints[index].offsetIntOrus = mpi_AllocMem( pool[POOL_INTORUS], WIDTH_CHUNK * sizeof( int16 ) );
				t->x_hints[index].offsetMultPtr = mpi_AllocMem( pool[POOL_MULTPTR], WIDTH_CHUNK * sizeof( F26Dot6) );
			}

			index++;
			t->num_hintmarkers_x++;

			if ((t->num_hintmarkers_x) >= t->hintmarkers_x_ml)
			{
				
				t->hintmarkers_x_ml = (int16)(t->hintmarkers_x_ml + DEPTH_CHUNK);
				t->hintmarkers_x_ptr = (int16 *)tsi_ReAllocMem( t->mem, t->hintmarkers_x_ptr , (t->hintmarkers_x_ml) * sizeof(int16) );

				
				t->hintmarkers_y_ml = (int16)(t->hintmarkers_y_ml + DEPTH_CHUNK);
				t->hintmarkers_y_ptr = (int16 *)tsi_ReAllocMem( t->mem, t->hintmarkers_y_ptr , (t->hintmarkers_y_ml) * sizeof(int16) );
			}

			
			if ((index) >= t->num_x_hint_sets_ml)
			{
			int extCount, startIndex = t->num_x_hint_sets_ml;

				
				t->num_x_hint_sets_ml = (int16)(t->num_x_hint_sets_ml + DEPTH_CHUNK);
				t->x_hints = (hints_t *)tsi_ReAllocMem( t->mem, t->x_hints , (t->num_x_hint_sets_ml) * sizeof(hints_t) );
				t->x_strokes = (extraStroke_t *)tsi_ReAllocMem( t->mem, t->x_strokes , (t->num_x_hint_sets_ml) * sizeof(extraStroke_t) );
				t->x_edges = (extraEdge_t *)tsi_ReAllocMem( t->mem, t->x_edges , (t->num_x_hint_sets_ml) * sizeof(extraEdge_t) );

				
				t->num_y_hint_sets_ml = (int16)(t->num_y_hint_sets_ml + DEPTH_CHUNK);
				t->y_hints = (hints_t *)tsi_ReAllocMem( t->mem, t->y_hints , (t->num_y_hint_sets_ml) * sizeof(hints_t) );
				t->y_strokes = (extraStroke_t *)tsi_ReAllocMem( t->mem, t->y_strokes , (t->num_y_hint_sets_ml) * sizeof(extraStroke_t) );
				t->y_edges = (extraEdge_t *)tsi_ReAllocMem( t->mem, t->y_edges , (t->num_y_hint_sets_ml) * sizeof(extraEdge_t) );

				
				for (extCount = startIndex; extCount < t->num_x_hint_sets_ml; extCount++)
				{
					t->x_hints[extCount].offsetHintArray = 0;
					t->x_hints[extCount].num_hints = 0;
					t->x_hints[extCount].num_hints_ml = WIDTH_CHUNK;
			
					t->y_hints[extCount].offsetHintArray = 0;
					t->y_hints[extCount].num_hints = 0;
					t->y_hints[extCount].num_hints_ml = WIDTH_CHUNK;
			
					t->x_strokes[extCount].hint_array = NULL;
					t->x_strokes[extCount].num_hints = 0;
			
					t->y_strokes[extCount].hint_array = NULL;
					t->y_strokes[extCount].num_hints = 0;
			
					t->x_edges[extCount].EdgeThresh = NULL;
					t->x_edges[extCount].EdgeDelta = NULL;
					t->x_edges[extCount].EdgeIndex = NULL;
					t->x_edges[extCount].numEdges = 0;
			
					t->y_edges[extCount].EdgeThresh = NULL;
					t->y_edges[extCount].EdgeDelta = NULL;
					t->y_edges[extCount].EdgeIndex = NULL;
					t->y_edges[extCount].numEdges = 0;
				}
			}

			if ((index) >= t->xInt_num_ml )
			{
				
				t->xInt_num_ml = (int16)(t->xInt_num_ml + DEPTH_CHUNK);
				t->nxIntOrus_ptr = (int16 *)tsi_ReAllocMem( t->mem, t->nxIntOrus_ptr , (t->xInt_num_ml) * sizeof(int16) );

				
				t->yInt_num_ml = (int16)(t->yInt_num_ml + DEPTH_CHUNK);
				t->nyIntOrus_ptr = (int16 *)tsi_ReAllocMem( t->mem, t->nyIntOrus_ptr , (t->yInt_num_ml) * sizeof(int16) );				
			}

			
			t->x_hints[index].num_hints = 0;
			t->x_hints[index].num_hints_ml = WIDTH_CHUNK;
			t->x_hints[index].offsetHintArray = mpi_AllocMem( pool[POOL_HINTARRAY], sizeof(int16)*WIDTH_CHUNK );
			t->x_hints[index].offsetHintPix = mpi_AllocMem( pool[POOL_HINTPIX], WIDTH_CHUNK * sizeof( F26Dot6) );

			t->x_hints[index].offsetOffsetPtr = mpi_AllocMem( pool[POOL_OFFSETPTR], WIDTH_CHUNK * sizeof( F26Dot6) );
			t->x_hints[index].offsetIntOrus = mpi_AllocMem( pool[POOL_INTORUS], WIDTH_CHUNK * sizeof( int16 ) );
			t->x_hints[index].offsetMultPtr = mpi_AllocMem( pool[POOL_MULTPTR], WIDTH_CHUNK * sizeof( F26Dot6) );			
		}
		else
		{
			i = j;
			val = t->xgcount_ptr[jj];
			index++;

			if ((t->num_hintmarkers_x) >= t->hintmarkers_x_ml)
			{
				
				t->hintmarkers_x_ml = (int16)(t->hintmarkers_x_ml + DEPTH_CHUNK);
				t->hintmarkers_x_ptr = (int16 *)tsi_ReAllocMem( t->mem, t->hintmarkers_x_ptr , (t->hintmarkers_x_ml) * sizeof(int16) );

				
				t->hintmarkers_y_ml = (int16)(t->hintmarkers_y_ml + DEPTH_CHUNK);
				t->hintmarkers_y_ptr = (int16 *)tsi_ReAllocMem( t->mem, t->hintmarkers_y_ptr , (t->hintmarkers_y_ml) * sizeof(int16) );
			}

			
			if ((index) >= t->num_x_hint_sets_ml)
			{
			int extCount, startIndex = t->num_x_hint_sets_ml;

				
				t->num_x_hint_sets_ml = (int16)(t->num_x_hint_sets_ml + DEPTH_CHUNK);
				t->x_hints = (hints_t *)tsi_ReAllocMem( t->mem, t->x_hints , (t->num_x_hint_sets_ml) * sizeof(hints_t) );
				t->x_strokes = (extraStroke_t *)tsi_ReAllocMem( t->mem, t->x_strokes , (t->num_x_hint_sets_ml) * sizeof(extraStroke_t) );
				t->x_edges = (extraEdge_t *)tsi_ReAllocMem( t->mem, t->x_edges , (t->num_x_hint_sets_ml) * sizeof(extraEdge_t) );

				
				t->num_y_hint_sets_ml = (int16)(t->num_y_hint_sets_ml + DEPTH_CHUNK);
				t->y_hints = (hints_t *)tsi_ReAllocMem( t->mem, t->y_hints , (t->num_y_hint_sets_ml) * sizeof(hints_t) );
				t->y_strokes = (extraStroke_t *)tsi_ReAllocMem( t->mem, t->y_strokes , (t->num_y_hint_sets_ml) * sizeof(extraStroke_t) );
				t->y_edges = (extraEdge_t *)tsi_ReAllocMem( t->mem, t->y_edges , (t->num_y_hint_sets_ml) * sizeof(extraEdge_t) );

				
				for (extCount = startIndex; extCount < t->num_x_hint_sets_ml; extCount++)
				{
					t->x_hints[extCount].offsetHintArray = 0;
					t->x_hints[extCount].num_hints = 0;
					t->x_hints[extCount].num_hints_ml = WIDTH_CHUNK;
			
					t->y_hints[extCount].offsetHintArray = 0;
					t->y_hints[extCount].num_hints = 0;
					t->y_hints[extCount].num_hints_ml = WIDTH_CHUNK;
			
					t->x_strokes[extCount].hint_array = NULL;
					t->x_strokes[extCount].num_hints = 0;
			
					t->y_strokes[extCount].hint_array = NULL;
					t->y_strokes[extCount].num_hints = 0;
			
					t->x_edges[extCount].EdgeThresh = NULL;
					t->x_edges[extCount].EdgeDelta = NULL;
					t->x_edges[extCount].EdgeIndex = NULL;
					t->x_edges[extCount].numEdges = 0;
			
					t->y_edges[extCount].EdgeThresh = NULL;
					t->y_edges[extCount].EdgeDelta = NULL;
					t->y_edges[extCount].EdgeIndex = NULL;
					t->y_edges[extCount].numEdges = 0;
				}
			}

			if ((index) >= t->xInt_num_ml )
			{
				
				t->xInt_num_ml = (int16)(t->xInt_num_ml + DEPTH_CHUNK);
				t->nxIntOrus_ptr = (int16 *)tsi_ReAllocMem( t->mem, t->nxIntOrus_ptr , (t->xInt_num_ml) * sizeof(int16) );

				
				t->yInt_num_ml = (int16)(t->yInt_num_ml + DEPTH_CHUNK);
				t->nyIntOrus_ptr = (int16 *)tsi_ReAllocMem( t->mem, t->nyIntOrus_ptr , (t->yInt_num_ml) * sizeof(int16) );
			}

			t->x_hints[index].offsetHintArray = mpi_AllocMem( pool[POOL_HINTARRAY], sizeof(int16)*WIDTH_CHUNK );
			t->x_hints[index].offsetHintPix = mpi_AllocMem( pool[POOL_HINTPIX], WIDTH_CHUNK * sizeof( F26Dot6) );
			t->x_hints[index].offsetOffsetPtr = mpi_AllocMem( pool[POOL_OFFSETPTR], WIDTH_CHUNK * sizeof( F26Dot6) );
			t->x_hints[index].offsetIntOrus = mpi_AllocMem( pool[POOL_INTORUS], WIDTH_CHUNK * sizeof( int16 ) );
			t->x_hints[index].offsetMultPtr = mpi_AllocMem( pool[POOL_MULTPTR], WIDTH_CHUNK * sizeof( F26Dot6) );
		}
	}
	t->numHintSets = (int16)index;
	t->x_hints[index].offsetHintArray = 0;

#ifdef CONCURRENT_EDGE_STROKE_HINT_COUNTING
	tsi_DeAllocMem( t->mem, t->x_strokes[index].hint_array );
	tsi_DeAllocMem( t->mem, t->x_edges[index].EdgeThresh );
	tsi_DeAllocMem( t->mem, t->x_edges[index].EdgeDelta );
	tsi_DeAllocMem( t->mem, t->x_edges[index].EdgeIndex );
#endif

	if (t->numHintSets == 1)
	{
		t->hintmarkers_x_ptr[0] = -999;
		t->numHintSets = 1;
	}

	



	
	j=0;
	i=0;
	k=0;
	jj =0;
	index = 0;
	val = 0;

	
	t->y_hints[0].num_hints = 0;
	t->y_hints[0].num_hints_ml = WIDTH_CHUNK;
	t->y_hints[0].offsetHintArray = mpi_AllocMem( pool[POOL_HINTARRAY], sizeof(int16)*WIDTH_CHUNK );
	t->y_hints[0].offsetHintPix = mpi_AllocMem( pool[POOL_HINTPIX], WIDTH_CHUNK * sizeof( F26Dot6) );

	t->y_hints[0].offsetOffsetPtr = mpi_AllocMem( pool[POOL_OFFSETPTR], WIDTH_CHUNK * sizeof( F26Dot6) );
	t->y_hints[0].offsetIntOrus = mpi_AllocMem( pool[POOL_INTORUS], WIDTH_CHUNK * sizeof( int16 ) );
	t->y_hints[0].offsetMultPtr = mpi_AllocMem( pool[POOL_MULTPTR], WIDTH_CHUNK * sizeof( F26Dot6) );

#ifdef CONCURRENT_EDGE_STROKE_HINT_COUNTING
	
	p=0;
	q=0;
	
	m=0;
	n=0;
#endif

	while (i < t->numyOrus
#ifdef CONCURRENT_EDGE_STROKE_HINT_COUNTING
		|| q < t->numextraYStroke ||n < t->numextraYEdge
#endif
		)
	{
		had_hints = 0;
		while ((val == t->ygcount_ptr[jj]) && (val != -999) && (j < t->numyOrus))
		{
			((int16*)((int8*)pool[POOL_HINTARRAY]->memPool + t->y_hints[index].offsetHintArray))[t->y_hints[index].num_hints] = t->yOrus_ptr[j];
			t->y_hints[index].num_hints++;
		
			if ((t->y_hints[index].num_hints) >= t->y_hints[index].num_hints_ml)
			{
				t->y_hints[index].num_hints_ml = (int16)(t->y_hints[index].num_hints_ml + WIDTH_CHUNK);
				t->y_hints[index].offsetHintArray = mpi_ReAllocMem(pool[POOL_HINTARRAY], t->y_hints[index].offsetHintArray , (t->y_hints[index].num_hints_ml) * sizeof(int16) );
				t->y_hints[index].offsetHintPix =   mpi_ReAllocMem(pool[POOL_HINTPIX], t->y_hints[index].offsetHintPix , (t->y_hints[index].num_hints_ml) * sizeof(F26Dot6) );
				t->y_hints[index].offsetOffsetPtr = mpi_ReAllocMem(pool[POOL_OFFSETPTR], t->y_hints[index].offsetOffsetPtr , (t->y_hints[index].num_hints_ml) * sizeof(F26Dot6) );
				t->y_hints[index].offsetMultPtr =   mpi_ReAllocMem(pool[POOL_MULTPTR], t->y_hints[index].offsetMultPtr , (t->y_hints[index].num_hints_ml) * sizeof(F26Dot6) );
				t->y_hints[index].offsetIntOrus =	   mpi_ReAllocMem(pool[POOL_INTORUS], t->y_hints[index].offsetIntOrus , (t->y_hints[index].num_hints_ml) * sizeof(int16) );
			}

			j++;
			jj++;
			t->hintmarkers_y_ptr[index] = val;
		}
#ifdef CONCURRENT_EDGE_STROKE_HINT_COUNTING
		
		
		t->y_strokes[index].hint_array = (int16 *)tsi_AllocMem( t->mem, WIDTH_CHUNK * sizeof( int16 ) );
		t->y_strokes[index].num_hints = 0;
		t->y_strokes[index].num_hints_ml = WIDTH_CHUNK;

		while ((val == t->extraYStrokeGlyphCount_ptr[p]) && (p < t->numextraYStroke))
		{
			t->y_strokes[index].hint_array[t->y_strokes[index].num_hints] = t->extraYStrokeOrus_ptr[p];
			t->y_strokes[index].num_hints++;

			if ((t->y_strokes[index].num_hints) >= t->y_strokes[index].num_hints_ml)
				{
					t->y_strokes[index].num_hints_ml = (int16)(t->y_strokes[index].num_hints_ml + WIDTH_CHUNK);
					t->y_strokes[index].hint_array = (int16 *)tsi_ReAllocMem( t->mem, t->y_strokes[index].hint_array , (t->y_strokes[index].num_hints_ml) * sizeof(int16) );
				}
			p++;
		}
		if (t->y_strokes[index].num_hints == 0)
		{
			tsi_DeAllocMem( t->mem, t->y_strokes[index].hint_array );
		}

		q = p;

		
		t->y_edges[index].EdgeThresh = (int16 *)tsi_AllocMem( t->mem, WIDTH_CHUNK * sizeof( int16 ) );
		t->y_edges[index].EdgeDelta = (int16 *)tsi_AllocMem( t->mem, WIDTH_CHUNK * sizeof( int16 ) );
		t->y_edges[index].EdgeIndex = (int16 *)tsi_AllocMem( t->mem, WIDTH_CHUNK * sizeof( int16 ) );
		t->y_edges[index].numEdges = 0;
		t->y_edges[index].numEdges_ml = WIDTH_CHUNK;

		while ((val == t->extraYEdgeGlyphCount_ptr[m]) && (m < t->numextraYEdge))
		{
			t->y_edges[index].EdgeThresh[t->y_edges[index].numEdges ] = t->extraYEdgeThresh_ptr[m];
			t->y_edges[index].EdgeDelta[t->y_edges[index].numEdges ] = t->extraYEdgeDelta_ptr[m];
			t->y_edges[index].EdgeIndex[t->y_edges[index].numEdges ] = t->extraYEdgeIndex_ptr[m];
			t->y_edges[index].numEdges++;

			if ((t->y_edges[index].numEdges) >= t->y_edges[index].numEdges_ml)
			{
				t->y_edges[index].numEdges_ml = (int16)(t->y_edges[index].numEdges_ml + WIDTH_CHUNK);
				t->y_edges[index].EdgeThresh = (int16 *)tsi_ReAllocMem( t->mem, t->y_edges[index].EdgeThresh , (t->y_edges[index].numEdges_ml) * sizeof(int16) );
				t->y_edges[index].EdgeDelta = (int16 *)tsi_ReAllocMem( t->mem, t->y_edges[index].EdgeDelta , (t->y_edges[index].numEdges_ml) * sizeof(int16) );
				t->y_edges[index].EdgeIndex = (int16 *)tsi_ReAllocMem( t->mem, t->y_edges[index].EdgeIndex , (t->y_edges[index].numEdges_ml) * sizeof(int16) );
			}

			m++;
		}

		if (t->y_edges[index].numEdges == 0)
		{
			tsi_DeAllocMem( t->mem, t->y_edges[index].EdgeThresh );
			tsi_DeAllocMem( t->mem, t->y_edges[index].EdgeDelta );
			tsi_DeAllocMem( t->mem, t->y_edges[index].EdgeIndex );
		}

		n = m;
		
		if ((t->y_hints[index].num_hints + t->y_edges[index].numEdges + t->y_strokes[index].num_hints ) >= t->y_hints[index].num_hints_ml)
		{
			t->y_hints[index].num_hints_ml = (int16)(t->y_hints[index].num_hints + t->y_edges[index].numEdges + t->y_strokes[index].num_hints);
			t->y_hints[index].offsetHintArray = mpi_ReAllocMem(pool[POOL_HINTARRAY], t->y_hints[index].offsetHintArray , (t->y_hints[index].num_hints_ml) * sizeof(int16) );
			t->y_hints[index].offsetHintPix =   mpi_ReAllocMem(pool[POOL_HINTPIX], t->y_hints[index].offsetHintPix , (t->y_hints[index].num_hints_ml) * sizeof(F26Dot6) );
			t->y_hints[index].offsetOffsetPtr = mpi_ReAllocMem(pool[POOL_OFFSETPTR], t->y_hints[index].offsetOffsetPtr , (t->y_hints[index].num_hints_ml) * sizeof(F26Dot6) );
			t->y_hints[index].offsetMultPtr =   mpi_ReAllocMem(pool[POOL_MULTPTR], t->y_hints[index].offsetMultPtr , (t->y_hints[index].num_hints_ml) * sizeof(F26Dot6) );
			t->y_hints[index].offsetIntOrus =	   mpi_ReAllocMem(pool[POOL_INTORUS], t->y_hints[index].offsetIntOrus , (t->y_hints[index].num_hints_ml) * sizeof(int16) );
		}
#endif
		t->num_hintmarkers_y++;

		if (t->ygcount_ptr[jj] == -999)
		{
			i = j;
			if (t->y_hints[index].num_hints > 0)
			{
				had_hints = 1;
				index++;
			}

			if ((t->num_hintmarkers_y) >= t->hintmarkers_y_ml)
			{
				
				t->hintmarkers_y_ml = (int16)(t->hintmarkers_y_ml + DEPTH_CHUNK);
				t->hintmarkers_y_ptr = (int16 *)tsi_ReAllocMem( t->mem, t->hintmarkers_y_ptr , (t->hintmarkers_y_ml) * sizeof(int16) );

				
				t->hintmarkers_x_ml = (int16)(t->hintmarkers_x_ml + DEPTH_CHUNK);
				t->hintmarkers_x_ptr = (int16 *)tsi_ReAllocMem( t->mem, t->hintmarkers_x_ptr , (t->hintmarkers_x_ml) * sizeof(int16) );
			}

			t->hintmarkers_y_ptr[index] = t->ybgcount_ptr[k++];
			jj++;
			val = t->ygcount_ptr[jj];

			
			if ((index) >= t->num_y_hint_sets_ml)
			{
			int extCount, startIndex = t->num_y_hint_sets_ml;

				
				t->num_y_hint_sets_ml = (int16)(t->num_y_hint_sets_ml + DEPTH_CHUNK);
				t->y_hints = (hints_t *)tsi_ReAllocMem( t->mem, t->y_hints , (t->num_y_hint_sets_ml) * sizeof(hints_t) );
				t->y_strokes = (extraStroke_t *)tsi_ReAllocMem( t->mem, t->y_strokes , (t->num_y_hint_sets_ml) * sizeof(extraStroke_t) );
				t->y_edges = (extraEdge_t *)tsi_ReAllocMem( t->mem, t->y_edges , (t->num_y_hint_sets_ml) * sizeof(extraEdge_t) );

				
				t->num_x_hint_sets_ml = (int16)(t->num_x_hint_sets_ml + DEPTH_CHUNK);
				t->x_hints = (hints_t *)tsi_ReAllocMem( t->mem, t->x_hints , (t->num_x_hint_sets_ml) * sizeof(hints_t) );
				t->x_strokes = (extraStroke_t *)tsi_ReAllocMem( t->mem, t->x_strokes , (t->num_x_hint_sets_ml) * sizeof(extraStroke_t) );
				t->x_edges = (extraEdge_t *)tsi_ReAllocMem( t->mem, t->x_edges , (t->num_x_hint_sets_ml) * sizeof(extraEdge_t) );

				
				for (extCount = startIndex; extCount < t->num_y_hint_sets_ml; extCount++)
				{
					t->x_hints[extCount].offsetHintArray = 0;
					t->x_hints[extCount].num_hints = 0;
					t->x_hints[extCount].num_hints_ml = WIDTH_CHUNK;
			
					t->y_hints[extCount].offsetHintArray = 0;
					t->y_hints[extCount].num_hints = 0;
					t->y_hints[extCount].num_hints_ml = WIDTH_CHUNK;
			
					t->x_strokes[extCount].hint_array = NULL;
					t->x_strokes[extCount].num_hints = 0;
			
					t->y_strokes[extCount].hint_array = NULL;
					t->y_strokes[extCount].num_hints = 0;
			
					t->x_edges[extCount].EdgeThresh = NULL;
					t->x_edges[extCount].EdgeDelta = NULL;
					t->x_edges[extCount].EdgeIndex = NULL;
					t->x_edges[extCount].numEdges = 0;
			
					t->y_edges[extCount].EdgeThresh = NULL;
					t->y_edges[extCount].EdgeDelta = NULL;
					t->y_edges[extCount].EdgeIndex = NULL;
					t->y_edges[extCount].numEdges = 0;
				}
			}

			if ((index) >= t->yInt_num_ml )
			{
				
				t->yInt_num_ml = (int16)(t->yInt_num_ml + DEPTH_CHUNK);
				t->nyIntOrus_ptr = (int16 *)tsi_ReAllocMem( t->mem, t->nyIntOrus_ptr , (t->yInt_num_ml) * sizeof(int16) );

				
				t->xInt_num_ml = (int16)(t->xInt_num_ml + DEPTH_CHUNK);
				t->nxIntOrus_ptr = (int16 *)tsi_ReAllocMem( t->mem, t->nxIntOrus_ptr , (t->xInt_num_ml) * sizeof(int16) );
			}

			if (had_hints)
			{
				t->y_hints[index].num_hints = 0;
				t->y_hints[index].num_hints_ml = WIDTH_CHUNK;
				t->y_hints[index].offsetHintArray = mpi_AllocMem( pool[POOL_HINTARRAY], sizeof(int16)*WIDTH_CHUNK );
				t->y_hints[index].offsetHintPix = mpi_AllocMem( pool[POOL_HINTPIX], WIDTH_CHUNK * sizeof( F26Dot6) );
				t->y_hints[index].offsetOffsetPtr = mpi_AllocMem( pool[POOL_OFFSETPTR], WIDTH_CHUNK * sizeof( F26Dot6) );
				t->y_hints[index].offsetIntOrus = mpi_AllocMem( pool[POOL_INTORUS], WIDTH_CHUNK * sizeof( int16 ) );
				t->y_hints[index].offsetMultPtr = mpi_AllocMem( pool[POOL_MULTPTR], WIDTH_CHUNK * sizeof( F26Dot6) );
			}

			index++;
			t->num_hintmarkers_y++;

			if ((t->num_hintmarkers_y) >= t->hintmarkers_y_ml)
			{
				
				t->hintmarkers_y_ml = (int16)(t->hintmarkers_y_ml + DEPTH_CHUNK);
				t->hintmarkers_y_ptr = (int16 *)tsi_ReAllocMem( t->mem, t->hintmarkers_y_ptr , (t->hintmarkers_y_ml) * sizeof(int16) );

				
				t->hintmarkers_x_ml = (int16)(t->hintmarkers_x_ml + DEPTH_CHUNK);
				t->hintmarkers_x_ptr = (int16 *)tsi_ReAllocMem( t->mem, t->hintmarkers_x_ptr , (t->hintmarkers_x_ml) * sizeof(int16) );
			}

			
			if ((index) >= t->num_y_hint_sets_ml)
			{
			int extCount, startIndex = t->num_y_hint_sets_ml;

				
				t->num_y_hint_sets_ml = (int16)(t->num_y_hint_sets_ml + DEPTH_CHUNK);
				t->y_hints = (hints_t *)tsi_ReAllocMem( t->mem, t->y_hints , (t->num_y_hint_sets_ml) * sizeof(hints_t) );
				t->y_strokes = (extraStroke_t *)tsi_ReAllocMem( t->mem, t->y_strokes , (t->num_y_hint_sets_ml) * sizeof(extraStroke_t) );
				t->y_edges = (extraEdge_t *)tsi_ReAllocMem( t->mem, t->y_edges , (t->num_y_hint_sets_ml) * sizeof(extraEdge_t) );

				
				t->num_x_hint_sets_ml = (int16)(t->num_x_hint_sets_ml + DEPTH_CHUNK);
				t->x_hints = (hints_t *)tsi_ReAllocMem( t->mem, t->x_hints , (t->num_x_hint_sets_ml) * sizeof(hints_t) );
				t->x_strokes = (extraStroke_t *)tsi_ReAllocMem( t->mem, t->x_strokes , (t->num_x_hint_sets_ml) * sizeof(extraStroke_t) );
				t->x_edges = (extraEdge_t *)tsi_ReAllocMem( t->mem, t->x_edges , (t->num_x_hint_sets_ml) * sizeof(extraEdge_t) );

				
				for (extCount = startIndex; extCount < t->num_y_hint_sets_ml; extCount++)
				{
					t->x_hints[extCount].offsetHintArray = 0;
					t->x_hints[extCount].num_hints = 0;
					t->x_hints[extCount].num_hints_ml = WIDTH_CHUNK;
			
					t->y_hints[extCount].offsetHintArray = 0;
					t->y_hints[extCount].num_hints = 0;
					t->y_hints[extCount].num_hints_ml = WIDTH_CHUNK;
			
					t->x_strokes[extCount].hint_array = NULL;
					t->x_strokes[extCount].num_hints = 0;
			
					t->y_strokes[extCount].hint_array = NULL;
					t->y_strokes[extCount].num_hints = 0;
			
					t->x_edges[extCount].EdgeThresh = NULL;
					t->x_edges[extCount].EdgeDelta = NULL;
					t->x_edges[extCount].EdgeIndex = NULL;
					t->x_edges[extCount].numEdges = 0;
			
					t->y_edges[extCount].EdgeThresh = NULL;
					t->y_edges[extCount].EdgeDelta = NULL;
					t->y_edges[extCount].EdgeIndex = NULL;
					t->y_edges[extCount].numEdges = 0;
				}
			}

			if ((index) >= t->yInt_num_ml )
			{
				
				t->yInt_num_ml = (int16)(t->yInt_num_ml + DEPTH_CHUNK);
				t->nyIntOrus_ptr = (int16 *)tsi_ReAllocMem( t->mem, t->nyIntOrus_ptr , (t->yInt_num_ml) * sizeof(int16) );

				
				t->xInt_num_ml = (int16)(t->xInt_num_ml + DEPTH_CHUNK);
				t->nxIntOrus_ptr = (int16 *)tsi_ReAllocMem( t->mem, t->nxIntOrus_ptr , (t->xInt_num_ml) * sizeof(int16) );
			}

			t->y_hints[index].num_hints = 0;
			t->y_hints[index].num_hints_ml = WIDTH_CHUNK;
			t->y_hints[index].offsetHintArray = mpi_AllocMem( pool[POOL_HINTARRAY], sizeof(int16)*WIDTH_CHUNK );
			t->y_hints[index].offsetHintPix = mpi_AllocMem( pool[POOL_HINTPIX], WIDTH_CHUNK * sizeof( F26Dot6) );
			t->y_hints[index].offsetOffsetPtr = mpi_AllocMem( pool[POOL_OFFSETPTR],WIDTH_CHUNK * sizeof( F26Dot6) );
			t->y_hints[index].offsetIntOrus = mpi_AllocMem( pool[POOL_INTORUS], WIDTH_CHUNK * sizeof( int16 ) );
			t->y_hints[index].offsetMultPtr = mpi_AllocMem( pool[POOL_MULTPTR], WIDTH_CHUNK * sizeof( F26Dot6) );
		}
		else
		{
			i = j;
			val = t->ygcount_ptr[jj];
			index++;

			if ((t->num_hintmarkers_y) >= t->hintmarkers_y_ml)
			{
				
				t->hintmarkers_y_ml = (int16)(t->hintmarkers_y_ml + DEPTH_CHUNK);
				t->hintmarkers_y_ptr = (int16 *)tsi_ReAllocMem( t->mem, t->hintmarkers_y_ptr , (t->hintmarkers_y_ml) * sizeof(int16) );

				
				t->hintmarkers_x_ml = (int16)(t->hintmarkers_x_ml + DEPTH_CHUNK);
				t->hintmarkers_x_ptr = (int16 *)tsi_ReAllocMem( t->mem, t->hintmarkers_x_ptr , (t->hintmarkers_y_ml) * sizeof(int16) );
			}

			
			if ((index) >= t->num_y_hint_sets_ml)
			{
			int extCount, startIndex = t->num_y_hint_sets_ml;

				
				t->num_y_hint_sets_ml = (int16)(t->num_y_hint_sets_ml + DEPTH_CHUNK);
				t->y_hints = (hints_t *)tsi_ReAllocMem( t->mem, t->y_hints , (t->num_y_hint_sets_ml) * sizeof(hints_t) );
				t->y_strokes = (extraStroke_t *)tsi_ReAllocMem( t->mem, t->y_strokes , (t->num_y_hint_sets_ml) * sizeof(extraStroke_t) );
				t->y_edges = (extraEdge_t *)tsi_ReAllocMem( t->mem, t->y_edges , (t->num_y_hint_sets_ml) * sizeof(extraEdge_t) );

				
				t->num_x_hint_sets_ml = (int16)(t->num_x_hint_sets_ml + DEPTH_CHUNK);
				t->x_hints = (hints_t *)tsi_ReAllocMem( t->mem, t->x_hints , (t->num_x_hint_sets_ml) * sizeof(hints_t) );
				t->x_strokes = (extraStroke_t *)tsi_ReAllocMem( t->mem, t->x_strokes , (t->num_x_hint_sets_ml) * sizeof(extraStroke_t) );
				t->x_edges = (extraEdge_t *)tsi_ReAllocMem( t->mem, t->x_edges , (t->num_x_hint_sets_ml) * sizeof(extraEdge_t) );

				
				for (extCount = startIndex; extCount < t->num_y_hint_sets_ml; extCount++)
				{
					t->x_hints[extCount].offsetHintArray = 0;
					t->x_hints[extCount].num_hints = 0;
					t->x_hints[extCount].num_hints_ml = WIDTH_CHUNK;
			
					t->y_hints[extCount].offsetHintArray = 0;
					t->y_hints[extCount].num_hints = 0;
					t->y_hints[extCount].num_hints_ml = WIDTH_CHUNK;
			
					t->x_strokes[extCount].hint_array = NULL;
					t->x_strokes[extCount].num_hints = 0;
			
					t->y_strokes[extCount].hint_array = NULL;
					t->y_strokes[extCount].num_hints = 0;
			
					t->x_edges[extCount].EdgeThresh = NULL;
					t->x_edges[extCount].EdgeDelta = NULL;
					t->x_edges[extCount].EdgeIndex = NULL;
					t->x_edges[extCount].numEdges = 0;
			
					t->y_edges[extCount].EdgeThresh = NULL;
					t->y_edges[extCount].EdgeDelta = NULL;
					t->y_edges[extCount].EdgeIndex = NULL;
					t->y_edges[extCount].numEdges = 0;
				}
			}

			if ((index) >= t->yInt_num_ml )
			{
				
				t->yInt_num_ml = (int16)(t->yInt_num_ml + DEPTH_CHUNK);
				t->nyIntOrus_ptr = (int16 *)tsi_ReAllocMem( t->mem, t->nyIntOrus_ptr , (t->yInt_num_ml) * sizeof(int16) );

				
				t->xInt_num_ml = (int16)(t->xInt_num_ml + DEPTH_CHUNK);
				t->nxIntOrus_ptr = (int16 *)tsi_ReAllocMem( t->mem, t->nxIntOrus_ptr , (t->xInt_num_ml) * sizeof(int16) );
			}

			t->y_hints[index].offsetHintArray = mpi_AllocMem( pool[POOL_HINTARRAY], sizeof( int16 )*WIDTH_CHUNK  );
			t->y_hints[index].offsetHintPix = mpi_AllocMem( pool[POOL_HINTPIX], WIDTH_CHUNK * sizeof( F26Dot6) );
			t->y_hints[index].offsetOffsetPtr = mpi_AllocMem( pool[POOL_OFFSETPTR], WIDTH_CHUNK * sizeof( F26Dot6) );
			t->y_hints[index].offsetIntOrus = mpi_AllocMem( pool[POOL_INTORUS], WIDTH_CHUNK * sizeof( int16 ) );
			t->y_hints[index].offsetMultPtr =  mpi_AllocMem( pool[POOL_MULTPTR], WIDTH_CHUNK * sizeof( F26Dot6) );
		}
	}

	if (index > t->numHintSets)
		t->numHintSets = (int16)index;
	
	t->y_hints[index].offsetHintArray = 0;
#ifdef CONCURRENT_EDGE_STROKE_HINT_COUNTING
	tsi_DeAllocMem( t->mem, t->y_strokes[index].hint_array );
	tsi_DeAllocMem( t->mem, t->y_edges[index].EdgeThresh );
	tsi_DeAllocMem( t->mem, t->y_edges[index].EdgeDelta );
	tsi_DeAllocMem( t->mem, t->y_edges[index].EdgeIndex );
#endif

	if (t->numHintSets == 1)
	{
		t->hintmarkers_y_ptr[0] = -999;
		t->numHintSets = 1;
	}

	for (count = 1; count < t->numHintSets; count++)
	{
		if (t->x_hints[count].offsetHintArray == 0)
		{
			t->x_hints[count].offsetHintArray = mpi_AllocMem( pool[POOL_HINTARRAY], WIDTH_CHUNK * sizeof( int16 ) );
			t->x_hints[count].offsetHintPix = mpi_AllocMem( pool[POOL_HINTPIX], WIDTH_CHUNK * sizeof( F26Dot6) );
			t->x_hints[count].offsetOffsetPtr = mpi_AllocMem( pool[POOL_OFFSETPTR], WIDTH_CHUNK * sizeof( F26Dot6) );
			t->x_hints[count].offsetIntOrus = mpi_AllocMem( pool[POOL_INTORUS], WIDTH_CHUNK * sizeof( int16 ) );
			t->x_hints[count].offsetMultPtr =  mpi_AllocMem( pool[POOL_MULTPTR], WIDTH_CHUNK * sizeof( F26Dot6) );
		}

		if (t->y_hints[count].offsetHintArray == 0)
		{
			t->y_hints[count].offsetHintArray = mpi_AllocMem( pool[POOL_HINTARRAY], WIDTH_CHUNK * sizeof( int16 ) );
			t->y_hints[count].offsetHintPix = mpi_AllocMem( pool[POOL_HINTPIX], WIDTH_CHUNK * sizeof( F26Dot6) );
			t->y_hints[count].offsetOffsetPtr = mpi_AllocMem( pool[POOL_OFFSETPTR], WIDTH_CHUNK * sizeof( F26Dot6) );
			t->y_hints[count].offsetIntOrus = mpi_AllocMem( pool[POOL_INTORUS], WIDTH_CHUNK * sizeof( int16 ) );
			t->y_hints[count].offsetMultPtr =  mpi_AllocMem( pool[POOL_MULTPTR], WIDTH_CHUNK * sizeof( F26Dot6) );
		}
	}

	
#ifndef CONCURRENT_EDGE_STROKE_HINT_COUNTING

	
	j=0;
	i=0;
	index = 0;
	val = 0;

	t->x_strokes[0].hint_array = (int16 *)tsi_AllocMem( t->mem, WIDTH_CHUNK * sizeof( int16 ) );
	t->x_strokes[0].num_hints = 0;
	t->x_strokes[0].num_hints_ml = WIDTH_CHUNK;

	while (i < t->numextraXStroke)
	{
		while ((val == t->extraXStrokeGlyphCount_ptr[j]) && (j < t->numextraXStroke))
		{
			t->x_strokes[index].hint_array[t->x_strokes[index].num_hints] = t->extraXStrokeOrus_ptr[j];
			t->x_strokes[index].num_hints++;

			if ((t->x_strokes[index].num_hints) >= t->x_strokes[index].num_hints_ml)
				{
					t->x_strokes[index].num_hints_ml = (int16)(t->x_strokes[index].num_hints_ml + WIDTH_CHUNK);
					t->x_strokes[index].hint_array = (int16 *)tsi_ReAllocMem( t->mem, t->x_strokes[index].hint_array , (t->x_strokes[index].num_hints_ml) * sizeof(int16) );
				}
			j++;
		}
		if (t->x_strokes[index].num_hints == 0)
		{
			tsi_DeAllocMem( t->mem, t->x_strokes[index].hint_array );
		}

		i = j;
		index++;
		val = t->hintmarkers_x_ptr[index];

		t->x_strokes[index].hint_array = (int16 *)tsi_AllocMem( t->mem, WIDTH_CHUNK * sizeof( int16 ) );
		t->x_strokes[index].num_hints = 0;
		t->x_strokes[index].num_hints_ml = WIDTH_CHUNK;
	}

	tsi_DeAllocMem( t->mem, t->x_strokes[index].hint_array );

	


	
	j=0;
	i=0;
	index = 0;
	val = 0;

	t->y_strokes[0].hint_array = (int16 *)tsi_AllocMem( t->mem, WIDTH_CHUNK * sizeof( int16 ) );
	t->y_strokes[0].num_hints = 0;
	t->y_strokes[0].num_hints_ml = WIDTH_CHUNK;

	while (i < t->numextraYStroke)
	{
		while ((val == t->extraYStrokeGlyphCount_ptr[j]) && (j < t->numextraYStroke))
		{
			t->y_strokes[index].hint_array[t->y_strokes[index].num_hints] = t->extraYStrokeOrus_ptr[j];
			t->y_strokes[index].num_hints++;
			if ((t->y_strokes[index].num_hints) >= t->y_strokes[index].num_hints_ml)
				{
					t->y_strokes[index].num_hints_ml = (int16)(t->y_strokes[index].num_hints_ml + WIDTH_CHUNK);
					t->y_strokes[index].hint_array = (int16 *)tsi_ReAllocMem( t->mem, t->y_strokes[index].hint_array , (t->y_strokes[index].num_hints_ml) * sizeof(int16) );
				}
			j++;
		}

		if (t->y_strokes[index].num_hints == 0)
		{
			tsi_DeAllocMem( t->mem, t->y_strokes[index].hint_array );
		}

		i = j;
		index++;
		val = t->hintmarkers_y_ptr[index];

		t->y_strokes[index].hint_array = (int16 *)tsi_AllocMem( t->mem, WIDTH_CHUNK * sizeof( int16 ) );
		t->y_strokes[index].num_hints = 0;
		t->y_strokes[index].num_hints_ml = WIDTH_CHUNK;
	}

	tsi_DeAllocMem( t->mem, t->y_strokes[index].hint_array );

	


	
	j=0;
	i=0;
	index = 0;
	val = 0;

	t->x_edges[0].EdgeThresh = (int16 *)tsi_AllocMem( t->mem, WIDTH_CHUNK * sizeof( int16 ) );
	t->x_edges[0].EdgeDelta = (int16 *)tsi_AllocMem( t->mem, WIDTH_CHUNK * sizeof( int16 ) );
	t->x_edges[0].EdgeIndex = (int16 *)tsi_AllocMem( t->mem, WIDTH_CHUNK * sizeof( int16 ) );
	t->x_edges[0].numEdges = 0;
	t->x_edges[0].numEdges_ml = WIDTH_CHUNK;

	while (i < t->numextraXEdge)
	{
		while ((val == t->extraXEdgeGlyphCount_ptr[j]) && (j < t->numextraXEdge))
		{
			t->x_edges[index].EdgeThresh[t->x_edges[index].numEdges ] = t->extraXEdgeThresh_ptr[j];
			t->x_edges[index].EdgeDelta[t->x_edges[index].numEdges ] = t->extraXEdgeDelta_ptr[j];
			t->x_edges[index].EdgeIndex[t->x_edges[index].numEdges ] = t->extraXEdgeIndex_ptr[j];
			t->x_edges[index].numEdges++;

			if ((t->x_edges[index].numEdges) >= t->x_edges[index].numEdges_ml)
			{
				t->x_edges[index].numEdges_ml = (int16)(t->x_edges[index].numEdges_ml + WIDTH_CHUNK);
				t->x_edges[index].EdgeThresh = (int16 *)tsi_ReAllocMem( t->mem, t->x_edges[index].EdgeThresh , (t->x_edges[index].numEdges_ml) * sizeof(int16) );
				t->x_edges[index].EdgeDelta = (int16 *)tsi_ReAllocMem( t->mem, t->x_edges[index].EdgeDelta , (t->x_edges[index].numEdges_ml) * sizeof(int16) );
				t->x_edges[index].EdgeIndex = (int16 *)tsi_ReAllocMem( t->mem, t->x_edges[index].EdgeIndex , (t->x_edges[index].numEdges_ml) * sizeof(int16) );
			}

			j++;
		}

		if (t->x_edges[index].numEdges == 0)
		{
			tsi_DeAllocMem( t->mem, t->x_edges[index].EdgeThresh );
			tsi_DeAllocMem( t->mem, t->x_edges[index].EdgeDelta );
			tsi_DeAllocMem( t->mem, t->x_edges[index].EdgeIndex );
		}

		i = j;
		index++;
		val = t->hintmarkers_x_ptr[index];

		t->x_edges[index].EdgeThresh = (int16 *)tsi_AllocMem( t->mem, WIDTH_CHUNK * sizeof( int16 ) );
		t->x_edges[index].EdgeDelta = (int16 *)tsi_AllocMem( t->mem, WIDTH_CHUNK * sizeof( int16 ) );
		t->x_edges[index].EdgeIndex = (int16 *)tsi_AllocMem( t->mem, WIDTH_CHUNK * sizeof( int16 ) );
		t->x_edges[index].numEdges = 0;
		t->x_edges[index].numEdges_ml = WIDTH_CHUNK;
	}

	tsi_DeAllocMem( t->mem, t->x_edges[index].EdgeThresh );
	tsi_DeAllocMem( t->mem, t->x_edges[index].EdgeDelta );
	tsi_DeAllocMem( t->mem, t->x_edges[index].EdgeIndex );

	


	

	j=0;
	i=0;
	index = 0;
	val = 0;

	t->y_edges[0].EdgeThresh = (int16 *)tsi_AllocMem( t->mem, WIDTH_CHUNK * sizeof( int16 ) );
	t->y_edges[0].EdgeDelta = (int16 *)tsi_AllocMem( t->mem, WIDTH_CHUNK * sizeof( int16 ) );
	t->y_edges[0].EdgeIndex = (int16 *)tsi_AllocMem( t->mem, WIDTH_CHUNK * sizeof( int16 ) );
	t->y_edges[0].numEdges = 0;
	t->y_edges[0].numEdges_ml = WIDTH_CHUNK;

	while (i < t->numextraYEdge)
	{
		while ((val == t->extraYEdgeGlyphCount_ptr[j]) && (j < t->numextraYEdge))
		{
			t->y_edges[index].EdgeThresh[t->y_edges[index].numEdges ] = t->extraYEdgeThresh_ptr[j];
			t->y_edges[index].EdgeDelta[t->y_edges[index].numEdges ] = t->extraYEdgeDelta_ptr[j];
			t->y_edges[index].EdgeIndex[t->y_edges[index].numEdges ] = t->extraYEdgeIndex_ptr[j];
			t->y_edges[index].numEdges++;

			if ((t->y_edges[index].numEdges) >= t->y_edges[index].numEdges_ml)
			{
				t->y_edges[index].numEdges_ml = (int16)(t->y_edges[index].numEdges_ml + WIDTH_CHUNK);
				t->y_edges[index].EdgeThresh = (int16 *)tsi_ReAllocMem( t->mem, t->y_edges[index].EdgeThresh , (t->y_edges[index].numEdges_ml) * sizeof(int16) );
				t->y_edges[index].EdgeDelta = (int16 *)tsi_ReAllocMem( t->mem, t->y_edges[index].EdgeDelta , (t->y_edges[index].numEdges_ml) * sizeof(int16) );
				t->y_edges[index].EdgeIndex = (int16 *)tsi_ReAllocMem( t->mem, t->y_edges[index].EdgeIndex , (t->y_edges[index].numEdges_ml) * sizeof(int16) );
			}

			j++;
		}

		if (t->y_edges[index].numEdges == 0)
		{
			tsi_DeAllocMem( t->mem, t->y_edges[index].EdgeThresh );
			tsi_DeAllocMem( t->mem, t->y_edges[index].EdgeDelta );
			tsi_DeAllocMem( t->mem, t->y_edges[index].EdgeIndex );
		}
		i = j;
		index++;
		val = t->hintmarkers_y_ptr[index];

		t->y_edges[index].EdgeThresh = (int16 *)tsi_AllocMem( t->mem, WIDTH_CHUNK * sizeof( int16 ) );
		t->y_edges[index].EdgeDelta = (int16 *)tsi_AllocMem( t->mem, WIDTH_CHUNK * sizeof( int16 ) );
		t->y_edges[index].EdgeIndex = (int16 *)tsi_AllocMem( t->mem, WIDTH_CHUNK * sizeof( int16 ) );
		t->y_edges[index].numEdges = 0;
		t->y_edges[index].numEdges_ml = WIDTH_CHUNK;
	}

	tsi_DeAllocMem( t->mem, t->y_edges[index].EdgeThresh );
	tsi_DeAllocMem( t->mem, t->y_edges[index].EdgeDelta );
	tsi_DeAllocMem( t->mem, t->y_edges[index].EdgeIndex );
#endif
	

	for (i=0; i < t->numHintSets; i++)
	{
		if (t->x_hints[i].num_hints > 0)
		{
			int16 * hintArray;
			F26Dot6 * hintPix;
			for ( swap = true; swap; )
			{	

				swap = false;
				
				hintArray = (int16 *)((int8*)(pool[POOL_HINTARRAY]->memPool) + t->x_hints[i].offsetHintArray  );
				hintPix = (F26Dot6 *)((int8*)(pool[POOL_HINTPIX]->memPool) + t->x_hints[i].offsetHintPix  );
				for ( j = (t->x_hints[i].num_hints -4); j >= 0; j=(j-2))
				{
					
					if ((int32)(hintArray[j]) > (int32)(hintArray[j+2]) )
					{
						swap = true;
						temp_hint = hintArray[j];
						hintArray[j] = hintArray[j+2];
						hintArray[j+2]  = temp_hint;

						temp_p = hintPix[j];
						hintPix[j] = hintPix[j+2];
						hintPix[j+2] = temp_p;

						temp_hint =hintArray[j+1];
						hintArray[j+1] = hintArray[j+3];
						hintArray[j+3]  = temp_hint;

						temp_p = hintPix[j+1];
						hintPix[j+1] = hintPix[j+3];
						hintPix[j+3] = temp_p;
					}
				}
			}
		}

		if (t->y_hints[i].num_hints > 0)
		{
			int16 * hintArray;
			F26Dot6 * hintPix;
			for ( swap = true; swap; )
			{	
				swap = false;
				hintArray = (int16 *)((int8*)(pool[POOL_HINTARRAY]->memPool) + t->y_hints[i].offsetHintArray  );
				hintPix = (F26Dot6 *)((int8*)(pool[POOL_HINTPIX]->memPool) + t->y_hints[i].offsetHintPix  );
				for ( j = (t->y_hints[i].num_hints -4); j >= 0; j=(j-2))
				{
					if ((int32)(hintArray[j]) > (int32)(hintArray[j+2]) )
					{
						swap = true;
						temp_hint = hintArray[j];
						hintArray[j] = hintArray[j+2];
						hintArray[j+2]  = temp_hint;

						temp_p = hintPix[j];
						hintPix[j] = hintPix[j+2];
						hintPix[j+2] = temp_p;

						temp_hint = hintArray[j+1];
						hintArray[j+1] = hintArray[j+3];
						hintArray[j+3]  = temp_hint;

						temp_p = hintPix[j+1];
						hintPix[j+1] = hintPix[j+3];
						hintPix[j+3] = temp_p;
					}
				}
			}
		}
	}

	for (i=0; i < t->numHintSets; i++)
	{
		DoVStrokes( t, 0, t->x_hints[i].num_hints, ((int16 *)(((int8*)(pool[POOL_HINTARRAY]->memPool) + t->x_hints[i].offsetHintArray))),
					((F26Dot6 *)(((int8*)(pool[POOL_HINTPIX]->memPool) + t->x_hints[i].offsetHintPix))), -1);

		DoHStrokes( t, 0, t->y_hints[i].num_hints, ((int16 *)(((int8*)(pool[POOL_HINTARRAY]->memPool) + t->y_hints[i].offsetHintArray))),
					((F26Dot6 *)(((int8*)(pool[POOL_HINTPIX]->memPool) + t->y_hints[i].offsetHintPix))), -1);

		if ((t->x_strokes[i].num_hints > 0) || (t->y_strokes[i].num_hints > 0))
		{
			
#ifndef CONCURRENT_EDGE_STROKE_HINT_COUNTING
			if ((t->x_strokes[i].num_hints + t->x_hints[i].num_hints) >= t->x_hints[i].num_hints_ml)
			{
				t->x_hints[i].num_hints_ml = (int16)(t->x_hints[i].num_hints_ml + WIDTH_CHUNK);
				t->x_hints[i].offsetHintArray = mpi_ReAllocMem(pool[POOL_HINTARRAY],t->x_hints[i].offsetHintArray,sizeof(int16)*t->x_hints[i].num_hints_ml);
				t->x_hints[i].offsetHintPix =   mpi_ReAllocMem(pool[POOL_HINTPIX], t->x_hints[i].offsetHintPix , (t->x_hints[i].num_hints_ml) * sizeof(F26Dot6) );
				t->x_hints[i].offsetOffsetPtr = mpi_ReAllocMem(pool[POOL_OFFSETPTR], t->x_hints[i].offsetOffsetPtr , (t->x_hints[i].num_hints_ml) * sizeof(F26Dot6) );
				t->x_hints[i].offsetMultPtr =   mpi_ReAllocMem(pool[POOL_MULTPTR], t->x_hints[i].offsetMultPtr , (t->x_hints[i].num_hints_ml) * sizeof(F26Dot6) );
				t->x_hints[i].offsetIntOrus =    mpi_ReAllocMem(pool[POOL_INTORUS],t->x_hints[i].offsetIntOrus , (t->x_hints[i].num_hints_ml) * sizeof(int16) );
			}

			if ((t->y_strokes[i].num_hints + t->y_hints[i].num_hints) >= t->y_hints[i].num_hints_ml)
			{
				t->y_hints[i].num_hints_ml = (int16)(t->y_hints[i].num_hints_ml + WIDTH_CHUNK);
				t->y_hints[i].offsetHintArray = mpi_ReAllocMem(pool[POOL_HINTARRAY],t->y_hints[i].offsetHintArray,sizeof(int16)*t->y_hints[i].num_hints_ml);
				t->y_hints[i].offsetHintPix =   mpi_ReAllocMem(pool[POOL_HINTPIX],t->y_hints[i].offsetHintPix , (t->y_hints[i].num_hints_ml) * sizeof(F26Dot6) );
				t->y_hints[i].offsetOffsetPtr = mpi_ReAllocMem(pool[POOL_OFFSETPTR], t->y_hints[i].offsetOffsetPtr , (t->y_hints[i].num_hints_ml) * sizeof(F26Dot6) );
				t->y_hints[i].offsetMultPtr =   mpi_ReAllocMem(pool[POOL_MULTPTR], t->y_hints[i].offsetMultPtr , (t->y_hints[i].num_hints_ml) * sizeof(F26Dot6) );
				t->y_hints[i].offsetIntOrus =    mpi_ReAllocMem(pool[POOL_INTORUS],t->y_hints[i].offsetIntOrus , (t->y_hints[i].num_hints_ml) * sizeof(int16) );
			}
#endif
			
			DoExtraStrokes(t, &(t->x_hints[i].num_hints),
							&(t->y_hints[i].num_hints),
							(int16 *)(((int8*)(pool[POOL_HINTARRAY]->memPool) + t->x_hints[i].offsetHintArray)),
							(F26Dot6 *)(((int8*)(pool[POOL_HINTPIX]->memPool) + t->x_hints[i].offsetHintPix)),
							(int16 *)(((int8*)(pool[POOL_HINTARRAY]->memPool) + t->y_hints[i].offsetHintArray)),
							(F26Dot6 *)(((int8*)(pool[POOL_HINTPIX]->memPool) + t->y_hints[i].offsetHintPix)),
							&(t->x_strokes[i].hint_array[0]),
							&(t->y_strokes[i].hint_array[0]),
							&(t->x_strokes[i].num_hints),
							&(t->y_strokes[i].num_hints ));
		}

		if ((t->x_edges[i].numEdges > 0) || (t->y_edges[i].numEdges > 0))
		{
			
#ifndef CONCURRENT_EDGE_STROKE_HINT_COUNTING
			if ((t->x_edges[i].numEdges + t->x_hints[i].num_hints) >= t->x_hints[i].num_hints_ml)
			{
				t->x_hints[i].num_hints_ml = (int16)(t->x_hints[i].num_hints_ml + WIDTH_CHUNK);
				t->x_hints[i].offsetHintArray = mpi_ReAllocMem(pool[POOL_HINTARRAY],t->x_hints[i].offsetHintArray,sizeof(int16) * t->x_hints[i].num_hints_ml);
				t->x_hints[i].offsetHintPix =   mpi_ReAllocMem(pool[POOL_HINTPIX], t->x_hints[i].offsetHintPix , (t->x_hints[i].num_hints_ml) * sizeof(F26Dot6) );
				t->x_hints[i].offsetOffsetPtr = mpi_ReAllocMem(pool[POOL_OFFSETPTR], t->x_hints[i].offsetOffsetPtr , (t->x_hints[i].num_hints_ml) * sizeof(F26Dot6) );
				t->x_hints[i].offsetMultPtr =   mpi_ReAllocMem(pool[POOL_MULTPTR],t->x_hints[i].offsetMultPtr , (t->x_hints[i].num_hints_ml) * sizeof(F26Dot6) );
				t->x_hints[i].offsetIntOrus =    mpi_ReAllocMem(pool[POOL_INTORUS], t->x_hints[i].offsetIntOrus , (t->x_hints[i].num_hints_ml) * sizeof(int16) );
			}

			if ((t->y_edges[i].numEdges + t->y_hints[i].num_hints) >= t->y_hints[i].num_hints_ml)
			{
				t->y_hints[i].num_hints_ml = (int16)(t->y_hints[i].num_hints_ml + WIDTH_CHUNK);
				t->y_hints[i].offsetHintArray = mpi_ReAllocMem(pool[POOL_HINTARRAY],t->y_hints[i].offsetHintArray,sizeof(int16)*t->y_hints[i].num_hints_ml);
				t->y_hints[i].offsetHintPix =   mpi_ReAllocMem(pool[POOL_HINTPIX], t->y_hints[i].offsetHintPix , (t->y_hints[i].num_hints_ml) * sizeof(F26Dot6) );
				t->y_hints[i].offsetOffsetPtr = mpi_ReAllocMem(pool[POOL_OFFSETPTR], t->y_hints[i].offsetOffsetPtr , (t->y_hints[i].num_hints_ml) * sizeof(F26Dot6) );
				t->y_hints[i].offsetMultPtr =   mpi_ReAllocMem(pool[POOL_MULTPTR], t->y_hints[i].offsetMultPtr , (t->y_hints[i].num_hints_ml) * sizeof(F26Dot6) );
				t->y_hints[i].offsetIntOrus =    mpi_ReAllocMem(pool[POOL_INTORUS], t->y_hints[i].offsetIntOrus , (t->y_hints[i].num_hints_ml) * sizeof(int16) );
			}

#endif
			DoExtraEdges(t, &(t->x_hints[i].num_hints),
							&(t->y_hints[i].num_hints),
							(int16 *)(((int8*)(pool[POOL_HINTARRAY]->memPool) + t->x_hints[i].offsetHintArray)),
							(F26Dot6 *)(((int8*)(pool[POOL_HINTPIX]->memPool) + t->x_hints[i].offsetHintPix)),
							(int16 *)(((int8*)(pool[POOL_HINTARRAY]->memPool) + t->y_hints[i].offsetHintArray)),
							(F26Dot6 *)(((int8*)(pool[POOL_HINTPIX]->memPool) + t->y_hints[i].offsetHintPix)),
							&(t->x_edges[i].EdgeDelta[0]),
							&(t->y_edges[i].EdgeDelta[0]),
							&(t->x_edges[i].EdgeIndex[0]),
							&(t->y_edges[i].EdgeIndex[0]),
							&(t->x_edges[i].EdgeThresh[0]),
							&(t->y_edges[i].EdgeThresh[0]),
							&(t->x_edges[i].numEdges),
							&(t->y_edges[i].numEdges));
		}
	}

	SetInterpolation( t);

}




void SetupGlobalHints( FFT1HintClass *t, int32 numBlues, int32 BlueFuzz, F16Dot16 BlueScale, int32 BlueShift, int32 *BlueArray,
						int32 StdVW, int32 StdHW, int32 *StemVArray, int32 *StemHArray,
						int32 numVArray, int32 numHArray)
{
	int i,j, ii, jj, swap;
	int nBlueValues, nBlueZones;
	int16 refOrus, minOrus, maxOrus;
	blueZone_t temp;

	
	nBlueValues = t->numBlueValues = numBlues;
	t->BlueFuzz = BlueFuzz;
	t->BlueScale = BlueScale;
	t->BlueShift = BlueShift;

	t->BlueShiftPix = util_FixMul( t->BlueShift, t->yScale );

	for (i=0; i < numBlues; i++)
	{
		t->bluevalues[i] = BlueArray[i];
	}

	nBlueZones = (nBlueValues >> 1);

	for (ii=0, jj=0; ii < nBlueValues; ii +=2, jj += 1)
	{
		refOrus = (int16)((ii == 0) ? 0: t->bluevalues[ii]);

		t->pBlueZones[jj].refPix = util_FixMul( refOrus, t->yScale );
		minOrus = (int16)(t->bluevalues[ii] - t->BlueFuzz);

		t->pBlueZones[jj].minPix = util_FixMul( minOrus, t->yScale );
		maxOrus = (int16)(t->bluevalues[ii + 1] + t->BlueFuzz);

		t->pBlueZones[jj].maxPix = util_FixMul( maxOrus, t->yScale );
	}

	for ( swap = true; swap; )
	{	
		swap = false;
		for ( j = (nBlueZones - 2); j >= 0; j--)
		{
			if ( (int32)(t->pBlueZones[j].minPix) >
				 (int32)(t->pBlueZones[j+1].minPix) )
			{
				swap = true;
				temp = t->pBlueZones[j];
				t->pBlueZones[j] = t->pBlueZones[j+1];
				t->pBlueZones[j+1]  = temp;
			}
		}
	}

	if (t->num_tcb > 0)
	{
		
		if (nBlueZones > 0)
		{
			F26Dot6 thresh, minPix, maxPix, limitPix;

			thresh = 0x10;

			minPix = t->pBlueZones[0].refPix - thresh;

			if (t->pBlueZones[0].minPix > minPix)
				t->pBlueZones[0].minPix = minPix;

			for (jj = 1; jj < nBlueZones; jj++)
			{
				limitPix = (t->pBlueZones[jj - 1].maxPix + t->pBlueZones[jj].minPix ) >> 1;
				maxPix = t->pBlueZones[jj - 1].refPix + thresh;
				if (maxPix > limitPix)
					maxPix = limitPix;

				if (t->pBlueZones[jj - 1].maxPix < maxPix)
					t->pBlueZones[jj - 1].maxPix = maxPix;

				minPix = t->pBlueZones[jj].refPix - thresh;
				if (minPix < limitPix)
					minPix = limitPix;

				if (t->pBlueZones[jj].minPix > minPix)
					t->pBlueZones[jj].minPix = minPix;
			}

			maxPix = t->pBlueZones[nBlueZones - 1].refPix + thresh;
			if (t->pBlueZones[nBlueZones - 1].maxPix < maxPix)
				t->pBlueZones[nBlueZones - 1].maxPix  = maxPix;
		}
	}

	for ( swap = true; swap; )
	{	
		swap = false;
		for ( j = (nBlueZones - 2); j >= 0; j--)
		{
			if ( (int32)(t->pBlueZones[j].minPix) >
				 (int32)(t->pBlueZones[j+1].minPix) )
			{
				swap = true;
				temp = t->pBlueZones[j];
				t->pBlueZones[j] = t->pBlueZones[j+1];
				t->pBlueZones[j+1]  = temp;
			}
		}
	}

	if (t->num_tcb > 0)
		t->suppressOvershoots = (t->yPixelsPerEm < t->BlueScale );
	else
		t->suppressOvershoots = (t->yPixelsPerEm < util_FixMul(t->BlueScale,t->upem) );

	

	if (numVArray > 0)
	{
		for (i = 0; i < numVArray; i++)
		{
			t->snapVWVals[i] = StemVArray[i];
		}
		t->numSnapV = numVArray;
	}
	else
		t->numSnapV = 0;

	if (numHArray > 0)
	{
		for (i = 0; i < numHArray; i++)
		{
			t->snapHWVals[i] = StemHArray[i];
		}
		t->numSnapH = numHArray;
	}
	else
		t->numSnapH = 0;

	t->StdHW = StdHW;
	t->StdVW = StdVW;

	SetupStemWeights(t, t->xScale , t->snapVWVals , t->numSnapV,
						t->StdVW  , t->pSnapV, &(t->numSnapVZones));

	SetupStemWeights( t, t->yScale , t->snapHWVals, t->numSnapH,
						 t->StdHW  ,t->pSnapH, &(t->numSnapHZones));

	SetupInput( t );
}


void SetupStemWeights( FFT1HintClass *t, F16Dot16 scale, int32 *snapVals,
						int32 numSnapVals, int32 StdW ,stemSnap_t *pSnapZones,
						int32 *numSnapZones)
{

	F26Dot6 thresh, thresh1, thresh2;
	int ii, jj;
	F26Dot6 refPix, refPixRnd, minPix, maxPix;

	
	thresh = 0x10;

	for (ii=0; ii < numSnapVals; ii++)
	{
		refPix = util_FixMul( snapVals[ii], scale );
		minPix = (refPix - thresh);
		maxPix = (refPix + thresh);

		
		if ((ii > 0) && (pSnapZones[ii - 1].maxPix > minPix))
		{
			if (pSnapZones[ii - 1].maxPix > refPix)
				pSnapZones[ii - 1].maxPix = refPix;
			if (minPix < pSnapZones[ii - 1].refPix)
				minPix = pSnapZones[ii - 1].refPix;

			minPix = pSnapZones[ii - 1].maxPix =
				((pSnapZones[ii - 1].maxPix + minPix)) >> 1;
		}

		
		pSnapZones[ii].maxPix = maxPix;
		pSnapZones[ii].minPix = minPix;
		pSnapZones[ii].refPix = refPix;

	}

	
	if (StdW <= 0)
	{
		*numSnapZones = numSnapVals;
		return;
	}

	

	refPix = util_FixMul( StdW, scale);

	refPixRnd = (refPix < t->onepix) ?
				t->onepix :
				(refPix + t->pixrnd) & t->pixfix;

	thresh1 = refPix - 0x17 - 0x00;
	thresh2 = refPixRnd - 0x2E - 0x00;

	minPix = (thresh1 > thresh2) ? thresh1 : thresh2;

	if (minPix > refPix)
		minPix = refPix;

	thresh1 = refPix + 0x26 + 0x20;
	thresh2 = refPixRnd + 0x38 + 0x20;

	maxPix = (thresh1 < thresh2) ? thresh1 : thresh2;

	if (maxPix < refPix)
		maxPix = refPix;

	
	jj = 0;
	for (ii=0; ii < numSnapVals; ii++)
	{
		if ((pSnapZones[ii].refPix >= minPix) &&
			(pSnapZones[ii].refPix <= maxPix))
		{
			
			if (pSnapZones[ii].minPix < minPix)
				minPix = pSnapZones[ii].minPix;
			if (pSnapZones[ii].maxPix > maxPix)
				maxPix = pSnapZones[ii].maxPix;
		}
		else
			pSnapZones[jj++] = pSnapZones[ii];
	}

	numSnapVals = (int32)jj;

	
	for (ii = (numSnapVals - 1); (ii >= 0) && (pSnapZones[ii].refPix > refPix); ii--)
	{
			pSnapZones[ii + 1] = pSnapZones[ii];
	}

	
	if ((ii >= 0) && (minPix < pSnapZones[ii].maxPix))
		minPix = pSnapZones[ii].maxPix;
	ii++;
	if ((ii < numSnapVals) && (maxPix > pSnapZones[ii].minPix))
		maxPix = pSnapZones[ii].maxPix;

	
	pSnapZones[ii].minPix = minPix;
	pSnapZones[ii].maxPix = maxPix;
	pSnapZones[ii].refPix = refPix;

	*numSnapZones = (int32)(numSnapVals + 1);
}


void SetInterpolation( FFT1HintClass *t)
{
F16Dot16 scale;
F26Dot6  pos;

int16 nBasicOrus;
int16 nOrus;

int16 *pOrus;
F26Dot6 *pPix;
int16 *pIntOrus;
F16Dot16 *pIntMult;
F26Dot6 *pIntOffset;

int dimension;
int16 nIntOrus;
int ii, jj, kk, count;
uint8 extended;
int16 deltaOrus;
int16 orus;
F26Dot6 pix;
FFT1HintMempool_t *pool[5];
for(ii=0 ; ii<5 ;ii++)
{
	pool[ii] = t->pool[ii];

}

	
	scale = t->xScale;
	pos = t->xpos;

	for (count = 0; count < t->numHintSets; count++)
	{
		nBasicOrus	= (int16)(t->x_hints[count].num_hints - t->x_strokes[count].num_hints - t->x_edges[count].numEdges);
		nOrus		= t->x_hints[count].num_hints;
		pOrus		= (int16 *)(((int8*)(pool[POOL_HINTARRAY]->memPool) + t->x_hints[count].offsetHintArray));
		pPix		= (F26Dot6 *)(((int8*)(pool[POOL_HINTPIX]->memPool) + t->x_hints[count].offsetHintPix));
		pIntOrus	= (int16 *)(((int8*)(pool[POOL_INTORUS]->memPool) + t->x_hints[count].offsetIntOrus));
		pIntMult	= (F16Dot16 *)(((int8*)(pool[POOL_MULTPTR]->memPool) + t->x_hints[count].offsetMultPtr));
		pIntOffset	= (F26Dot6 *)(((int8*)(pool[POOL_OFFSETPTR]->memPool) + t->x_hints[count].offsetOffsetPtr));

		for (dimension = 0;;)		
		{
#ifdef DEBUG_PRINT_HINTS
			printf("\n%c  tables\n", (dimension == 0) ? 'X': 'Y');
			printf("   ORUS      PIX     POINTS\n");

			for (ii = 0; ii < nOrus; ii++)
			{
				printf("%6d   %9.3f    %6d\n", pOrus[ii], (double)pPix[ii], count);
			}
#endif
			if (nOrus == 0)
			{
				pIntMult[0] = scale;
				pIntOffset[0] = pos;
				nIntOrus = 0;
			}
			else
			{
				

				
				extended = (uint8)(nOrus > nBasicOrus);
				if (extended)
				{
					for (ii = 0; ii < nBasicOrus; ii++)
					{
						pIntOrus[ii] = (int16)ii;
					}
					for (ii = nBasicOrus; ii < nOrus; ii++)
					{
						orus = pOrus[ii];
						for (jj = ii; jj > 0; jj--)
						{
							if (orus >= pOrus[pIntOrus[jj - 1]])
							{
								break;
							}
							pIntOrus[jj] = pIntOrus[jj - 1];
						}
						pIntOrus[jj] = (int16)ii;
					}
				}

				
				if (extended)
				{
					kk = pIntOrus[0];
					orus = pIntOrus[0] = pOrus[kk];
					pix = pPix[kk];
				}
				else
				{
					orus = pIntOrus[0] = pOrus[0];
					pix = pPix[0];
				}
				pIntMult[0] = scale;
				pIntOffset[0] = (pix - util_FixMul(orus, scale )); 

				

				for (ii = jj = 1; ii < nOrus; ii++)
				{
					kk = extended ? pIntOrus[ii] : ii;
					deltaOrus = (int16)(pOrus[kk] - orus);
					if (deltaOrus > 0)
					{
						orus = pIntOrus[jj] = pOrus[kk];
						pIntMult[jj] = util_FixDiv((pPix[kk] - pix), deltaOrus);
						pix = pPix[kk];
						pIntOffset[jj] = (pix - util_FixMul(orus, pIntMult[jj])); 
						if ((pIntMult[jj] == pIntMult[jj - 1]) &&
							(pIntOffset[jj] == pIntOffset[jj - 1]))
						{
							pIntOrus[jj - 1] = orus;
						}
						else
						{
							jj++;
						}
					}
				}

				
				pIntMult[jj] = scale;
				pIntOffset[jj] = (pix - util_FixMul(orus, scale));  
				nIntOrus = (int16)(((pIntMult[jj] != pIntMult[jj - 1]) ||
							(pIntOffset[jj] != pIntOffset[jj - 1])) ?
							jj :
							jj - 1);
			}

#ifdef DEBUG_PRINT_HINTS
			printf("\n%c interpolation table\n", (dimension == 0) ? 'X' : 'Y');
			printf("   ORUS     MULT     OFFSET    RESULT    RESULT2\n");

			for (ii = 0; ii < nIntOrus; ii++)
			{
				printf("%6d   %8.4f  %8.4f   %8.4f  %8.4f\n",
					pIntOrus[ii], (double)pIntMult[ii]/65536.0, (double)pIntOffset[ii],
					(double)(util_FixMul(pIntOrus[ii], pIntMult[ii]) +  (double)pIntOffset[ii]),
					(double)(util_FixMul(pIntOrus[ii], pIntMult[ii + 1]) + (double)pIntOffset[ii + 1]));
			}

				printf("        %8.4f  %8.4f\n",
					(double)pIntMult[nIntOrus]/65536.0, (double)pIntOffset[nIntOrus]);
#endif

			if (dimension == 0)
			{
				t->nxIntOrus_ptr[count] = nIntOrus;
				dimension = 1;
				scale = t->yScale;
				pos = t->ypos;

				nBasicOrus	= (int16)(t->y_hints[count].num_hints - t->y_strokes[count].num_hints - t->y_edges[count].numEdges);
				nOrus		= t->y_hints[count].num_hints;
				pOrus		= (int16 *)(((int8*)(pool[POOL_HINTARRAY]->memPool) + t->y_hints[count].offsetHintArray));
				pPix		= (F26Dot6 *)(((int8*)(pool[POOL_HINTPIX]->memPool) + t->y_hints[count].offsetHintPix));
				pIntOrus	= (int16 *)(((int8*)(pool[POOL_INTORUS]->memPool) + t->y_hints[count].offsetIntOrus));
				pIntMult	= (F16Dot16 *)(((int8*)(pool[POOL_MULTPTR]->memPool) + t->y_hints[count].offsetMultPtr));
				pIntOffset	= (F26Dot6 *)(((int8*)(pool[POOL_OFFSETPTR]->memPool) + t->y_hints[count].offsetOffsetPtr));

				continue;
			}
			else
			{
				t->nyIntOrus_ptr[count] = nIntOrus;
				scale = t->xScale;
				break;
			}
		}
	}
}



void DoVStrokes( FFT1HintClass *t, int32 firstIndex, int32 lastIndex, int16 *xOrus,
				F26Dot6 *xPix, int iParent)
{
	int ii,jj;
	int16 leftOrus, rightOrus;
	F26Dot6 widthPix;
	F26Dot6 pix;
	int16 orus;

	for (ii = firstIndex; ii < lastIndex; ii+= 2)
	{
		leftOrus = xOrus[ii];
		rightOrus = xOrus[ii + 1];

		

		widthPix = util_FixMul((rightOrus - leftOrus), t->xScale );

		

		for (jj = 0; jj < t->numSnapVZones; jj++)
		{
			if (widthPix < t->pSnapV[jj].minPix)
			{
				break;
			}
			if (widthPix <= t->pSnapV[jj].maxPix)
			{
				widthPix = t->pSnapV[jj].refPix;
				break;
			}
		}

		
		widthPix = (widthPix < t->onepix) ? t->onepix: (widthPix + t->pixrnd) & t->pixfix;

		

		if (iParent >= 0)
		{
			orus = (int16)((leftOrus + rightOrus - xOrus[iParent] - xOrus[iParent + 1]) >> 1);
			pix = (xPix[iParent] + xPix[iParent + 1] - widthPix) >> 1;
		}
		else
		{
			orus = (int16)((leftOrus + rightOrus + 1) >> 1);
			pix =  (0 - widthPix )  >> 1;
		}

		xPix[ii] = ((util_FixMul(orus, t->xScale) + pix + t->pixrnd)) & t->pixfix;
		xPix[ii + 1] = xPix[ii] + widthPix;
	}
}


void DoHStrokes( FFT1HintClass *t, int32 firstIndex, int32 lastIndex,
				int16 *yOrus, F26Dot6 *yPix, int iParent)
{

int ii, jj, kk, ll;
int nBottomZones, nTopZones;
int alignMode;
int16 bottomOrus, topOrus;
F26Dot6 bottomPix, topPix;
F26Dot6 overshootPix;
F26Dot6 alignBottomPix = 0;
F26Dot6 alignTopPix = 0;
F26Dot6 heightPix;
int16 orus;
F26Dot6 pix;

	if ((t->numBlueValues>>1) <= 0)
	{
		nBottomZones = 0;
		nTopZones = 0;
		jj = kk = 0;
	}
	else
	{
		nBottomZones = 1;
		nTopZones = (t->numBlueValues>>1);
		jj = 0;
		kk = 1;
	}

	for (ii = firstIndex; ii < lastIndex; ii += 2)
	{
		bottomOrus = yOrus[ii];
		topOrus = yOrus[ii + 1];
		alignMode = FLOATING;

		
		if (jj < nBottomZones)	
		{
			

			bottomPix = util_FixMul( bottomOrus , t->yScale );

			
			while ((jj < nBottomZones) &&
				(bottomPix > t->pBlueZones[jj].maxPix))
			{
				jj++;
			}
			if ((jj < nBottomZones) &&
				(bottomPix >= t->pBlueZones[jj].minPix))
			{
				alignMode |= BOTTOM_ALIGNED;
				overshootPix = t->suppressOvershoots ?
					0:
					((t->pBlueZones[jj].refPix - bottomPix + t->pixrnd)) & t->pixfix;
				alignBottomPix =
					(((t->pBlueZones[jj].refPix + t->pixrnd) & t->pixfix) - overshootPix);
			}
		}

		
		if (kk < nTopZones)	
		{
			

			topPix = util_FixMul( topOrus , t->yScale );

			
			while ((kk < nTopZones) &&
				(topPix > t->pBlueZones[kk].maxPix))
			{
				kk++;
			}
			if ((kk < nTopZones) &&
				(topPix >= t->pBlueZones[kk].minPix))
			{
				alignMode |= TOP_ALIGNED;
				if (t->suppressOvershoots)
				{
					overshootPix = 0;
				}
				else
				{
					overshootPix =
						topPix - t->pBlueZones[kk].refPix;

					overshootPix =
						((overshootPix < t->pixrnd) &&
						 (overshootPix >= t->BlueShiftPix)) ?
						 t->onepix :
						 (overshootPix + t->pixrnd) & t->pixfix;
				}

				alignTopPix = (((t->pBlueZones[kk].refPix + t->pixrnd) & t->pixfix)  + overshootPix);
			}
		}

		if (topOrus == bottomOrus) 
		{
			heightPix = 0;
		}
		else
		{
			

			heightPix = util_FixMul( (topOrus - bottomOrus) , t->yScale );

			

			for (ll = 0 ; ll < t->numSnapHZones; ll++)
			{
				if (heightPix  < t->pSnapH[ll].minPix)
				{
					break;
				}
				if (heightPix  <= t->pSnapH[ll].maxPix)
				{
					heightPix = t->pSnapH[ll].refPix;
					break;
				}
			}
			
			heightPix = (heightPix < t->onepix) ?
			t->onepix:
			((heightPix + t->pixrnd) & t->pixfix);
		}

		
		switch (alignMode)
		{
		case FLOATING:
			if (iParent >= 0)
			{
				orus = (int16)((bottomOrus + topOrus - yOrus[iParent] - yOrus[iParent + 1]) >> 1);
				pix = (yPix[iParent] + yPix[iParent + 1] - heightPix) >> 1;
			}
			else
			{
				orus = (int16)((bottomOrus + topOrus + 1) >> 1);
				pix = (0 - heightPix + 1) >> 1;
			}

			yPix[ii] = (((util_FixMul( orus , t->yScale ) + pix) + t->pixrnd) & t->pixfix);
			yPix[ii + 1] = yPix[ii] + heightPix;
			break;

		case BOTTOM_ALIGNED:
			yPix[ii] = alignBottomPix;
			yPix[ii + 1] = (alignBottomPix + heightPix);
			break;

		case TOP_ALIGNED:
			yPix[ii] = (alignTopPix - heightPix);
			yPix[ii + 1] = (alignTopPix);
			break;

		case BOTTOM_ALIGNED + TOP_ALIGNED:
			yPix[ii] = alignBottomPix;
			yPix[ii + 1] = alignTopPix;
			break;
		}
	}
}



void DoExtraStrokes( FFT1HintClass *t,
				int16 *num_x, int16 *num_y,
				int16 *xOrus, F26Dot6 *xPix,
				int16 *yOrus, F26Dot6 *yPix,
				int16 *extraXStroke, int16 *extraYStroke,
				int16 *numExtraX, int16 *numExtraY)
{

	int16 *pOrus;
	F26Dot6 *pPix;
	int16 *pOruCount;
	int16 *pExtraCount;
	int16 *pExtraStroke;
	int dimension;
	int nBasicOrus;
	int kk, jj, ii;

	pOrus = xOrus;
	pPix = xPix;
	pOruCount = num_x;
	pExtraCount = numExtraX;
	pExtraStroke = extraXStroke;

	nBasicOrus = jj = (int)*pOruCount;

	for (dimension = 0;;)
	{
		kk = 0;
		for (ii = 0; ii < *pExtraCount; ii+=2)
		{
			pOrus[jj] = pExtraStroke[ii];
			pOrus[jj + 1] = pExtraStroke[ii + 1];

			while ((kk < nBasicOrus) && (pOrus[jj] > pOrus[kk + 1]))
			{
				kk += 2;
			}

			if (dimension == 0)
				DoVStrokes( t, jj, jj+2, pOrus, pPix,
					((kk < nBasicOrus) && (pOrus[jj + 1] > pOrus[kk])) ? kk : 0);
			else
				DoHStrokes( t, jj, jj+2, pOrus, pPix,
					((kk < nBasicOrus) && (pOrus[jj + 1] > pOrus[kk])) ? kk : 0);

			jj += 2;
		}

		if (dimension == 0)
		{
			*pOruCount = (int16)jj;
			dimension = 1;
			pOrus = yOrus;
			pPix = yPix;
			pOruCount = num_y;
			nBasicOrus = jj = *pOruCount;
			pExtraCount = numExtraY;
			pExtraStroke = extraYStroke;
			continue;
		}
		*pOruCount = (int16)jj;
		break;
	}
}


static void DoExtraEdges(FFT1HintClass *t,
					int16	*num_x, int16 *num_y,
					int16	*xOrus, F26Dot6 *xPix,
					int16	*yOrus, F26Dot6 *yPix,
					int16	*extraXEdgeDelta,
					int16	*extraYEdgeDelta,
					int16	*extraXEdgeIndex,
					int16	*extraYEdgeIndex,
					int16	*extraXEdgeThresh,
					int16	*extraYEdgeThresh,
					int16	*numExtraX,
					int16	*numExtraY)
{
	int16 *pOrus;
	F26Dot6 *pPix;
	int16 *pOruCount;
	int16 *pExtraCount;
	int16 *pExtraThresh;
	int16 *pExtraDelta;
	int16 *pExtraIndex;
	int dimension;
	int jj, ii;
	F26Dot6 deltaPix;
	F26Dot6 threshPix;
	F26Dot6 parentPix;

	pOrus = xOrus;
	pPix = xPix;
	pOruCount = num_x;
	pExtraCount = numExtraX;
	pExtraThresh = extraXEdgeThresh;
	pExtraDelta = extraXEdgeDelta;
	pExtraIndex = extraXEdgeIndex;

	jj = *pOruCount;

	for (dimension = 0;;)
	{
		for (ii = 0; ii < *pExtraCount; ii++)
		{
			pOrus[jj]  =  (int16)(pOrus[pExtraIndex[ii]] + pExtraDelta[ii]);

			if (dimension == 0)
				deltaPix = util_FixMul(pExtraDelta[ii], t->xScale);
			else
				deltaPix = util_FixMul(pExtraDelta[ii], t->yScale);

			threshPix = pExtraThresh[ii] << 2;
			if ((deltaPix < threshPix) && (deltaPix > -threshPix))
			{
				deltaPix = 0;
			}
			else
			{
				deltaPix =
					(deltaPix + t->pixrnd) & t->pixfix;
			}
			parentPix = pPix[pExtraIndex[ii]];
			pPix[jj] = (parentPix + deltaPix);
			jj += 1;
		}

		if (dimension == 0)
		{
			*pOruCount = (int16)jj;
			dimension = 1;
			pOrus = yOrus;
			pPix = yPix;
			pOruCount = num_y;
			pExtraCount = numExtraY;
			pExtraThresh = extraYEdgeThresh;
			pExtraDelta = extraYEdgeDelta;
			pExtraIndex = extraYEdgeIndex;
			jj = *pOruCount;

			continue;
		}
		*pOruCount = (int16)jj;
		break;
	}
}


void SetScale_FFT1HintClass( FFT1HintClass *t, int32 xPixelsPerEm, int32 yPixelsPerEm )
{
	int32 nScale;
	int32 dScale;


	if ( t != NULL  && (t->xPixelsPerEm != xPixelsPerEm || t->yPixelsPerEm != yPixelsPerEm) )
	{
		t->xPixelsPerEm = xPixelsPerEm;
		t->yPixelsPerEm = yPixelsPerEm;

		nScale = xPixelsPerEm << 6;
		dScale = t->upem;

		t->xScale = util_FixDiv( nScale, dScale );
		nScale = yPixelsPerEm << 6;
		t->yScale = util_FixDiv( nScale, dScale );
	}
}


void ApplyHints_FFT1HintClass( FFT1HintClass *t, int16 count, int16 extracount, GlyphClass *glyph )
{
	int i;
	FFT1HintMempool_t *pool[5];
	for(i=0 ; i<5; i++)
	{
		pool[i] = t->pool[i];
	}

	if ( t != NULL)
	{
		int i, jj, hcount = 0;
		int16 n;
		int16 *oldx_gptr;
		F26Dot6	*newx_gptr;
		int16 *oldy_gptr;
		F26Dot6	*newy_gptr;
		int ncount;

#ifdef DEBUG_PRINT_HINTS
		F26Dot6 temp_newy_gptr;
		F26Dot6 temp_newx_gptr;
#endif

		FlipContourDirection( glyph, 0 );

		n = count;

		newx_gptr = glyph->x;
		newy_gptr = glyph->y;

		oldx_gptr = glyph->oox;
		oldy_gptr = glyph->ooy;

#ifdef DEBUG_PRINT_HINTS
		printf("\n");
		printf("INDEX      ORUS     MULT     OFFSET    HINTED    UNHINTED\n");
#endif

		for (i=count; i < (count + extracount); i++)
		{
			newx_gptr[i] = util_FixMul( oldx_gptr[i], t->xScale );
			newy_gptr[i] = util_FixMul( oldy_gptr[i], t->yScale );
		}

		if (t->numHintSets == 0)
		{
			for ( i = 0; i < n; i++ )
			{
				newx_gptr[i] = util_FixMul( oldx_gptr[i], t->xScale );
				newy_gptr[i] = util_FixMul( oldy_gptr[i], t->yScale );
			}
		}
		else
		{
			if (t->hintmarkers_x_ptr[hcount] == -999)
			{
				t->hintmarkers_x_ptr[hcount] = n;
				t->hintmarkers_x_ptr[hcount+1] = n;
			}
			else
				t->hintmarkers_x_ptr[t->numHintSets] = n;

			for ( i = 0; i < n; i++ )
			{
				int16 * intOrus;
				F16Dot16 * multPtr;
				F26Dot6 * offsetPtr;
				intOrus = (int16 *)(((int8*)(pool[POOL_INTORUS]->memPool) + t->x_hints[hcount].offsetIntOrus));
				multPtr = (F16Dot16 *)(((int8*)(pool[POOL_MULTPTR]->memPool) + t->x_hints[hcount].offsetMultPtr));
				offsetPtr = (F26Dot6 * )(((int8*)(pool[POOL_OFFSETPTR]->memPool) + t->x_hints[hcount].offsetOffsetPtr));



#ifdef DEBUG_PRINT_HINTS
				newx_gptr[i] = util_FixMul( oldx_gptr[i], t->xScale );
				newy_gptr[i] = util_FixMul( oldy_gptr[i], t->yScale );
#endif

				if (i < t->hintmarkers_x_ptr[hcount+1])
				{
					if (t->nxIntOrus_ptr[hcount] > 0)
					{
						for (jj = 0; jj < t->nxIntOrus_ptr[hcount]; jj++)
						{
							if (oldx_gptr[i] <= intOrus[jj])
							{
							break;
							}
						}

						if (jj != t->nxIntOrus_ptr[hcount])
						{

#ifdef DEBUG_PRINT_HINTS
							temp_newx_gptr = newx_gptr[i];
#endif

							newx_gptr[i] = util_FixMul(oldx_gptr[i],multPtr[jj]) + offsetPtr[jj];

#ifdef DEBUG_PRINT_HINTS
							printf("X - %ld) %6d   %8.4f  %8.4f   %8.4f  %8.4f\n", i,
								(int)oldx_gptr[i], (double)t->x_hints[hcount].mult_ptr[jj]/65536.0,
								(double)t->x_hints[hcount].offset_ptr[jj],
								(double)(newx_gptr[i]/64.0), (double)temp_newx_gptr/64.0);
#endif

						}
						else
						{

#ifdef DEBUG_PRINT_HINTS
							temp_newx_gptr = newx_gptr[i] ;
#endif

							newx_gptr[i] = util_FixMul(oldx_gptr[i], multPtr[t->nxIntOrus_ptr[hcount]]) + offsetPtr[t->nxIntOrus_ptr[hcount]];

#ifdef DEBUG_PRINT_HINTS
							printf("X - %ld) %6d   %8.4f  %8.4f   %8.4f   %8.4f\n", i,
								(int)oldx_gptr[i], (double)t->x_hints[hcount].mult_ptr[t->nxIntOrus_ptr[hcount]]/65536.0,
								(double)t->x_hints[hcount].offset_ptr[t->nxIntOrus_ptr[hcount]],
								(double)(newx_gptr[i]/64.0),  (double)temp_newx_gptr/64.0);
#endif

						}
					}
					else
					{
						newx_gptr[i] = util_FixMul( oldx_gptr[i], t->xScale );
					}

				}	
				else
				{
					hcount++;
					i--;
				}

			}	

			hcount = 0;

			if (t->hintmarkers_y_ptr[hcount] == -999)
			{
				t->hintmarkers_y_ptr[hcount] = n;
				t->hintmarkers_y_ptr[hcount+1] = n;
			}
			else
				t->hintmarkers_y_ptr[t->numHintSets] = n;

			for ( i = 0; i < n; i++ )
			{
				int16 * intOrus;
				F16Dot16 * multPtr;
				F26Dot6 * offsetPtr;
				intOrus = (int16 *)(((int8*)(pool[POOL_INTORUS]->memPool) + t->y_hints[hcount].offsetIntOrus));
				multPtr = (F16Dot16 *)(((int8*)(pool[POOL_MULTPTR]->memPool) + t->y_hints[hcount].offsetMultPtr));
				offsetPtr = (F26Dot6 * )(((int8*)(pool[POOL_OFFSETPTR]->memPool) + t->y_hints[hcount].offsetOffsetPtr));
				if (i < t->hintmarkers_y_ptr[hcount+1])
				{
					if (t->nyIntOrus_ptr[hcount] > 0)
					{
						for (jj = 0; jj < t->nyIntOrus_ptr[hcount]; jj++)
						{
							if (oldy_gptr[i] <= intOrus[jj])
							{
							break;
							}
						}

						if (jj != t->nyIntOrus_ptr[hcount])
						{

#ifdef DEBUG_PRINT_HINTS
							temp_newy_gptr = newy_gptr[i];
#endif

							newy_gptr[i] = util_FixMul(oldy_gptr[i],multPtr[jj]) + offsetPtr[jj];

#ifdef DEBUG_PRINT_HINTS
							printf("Y - %ld) %6d   %8.4f  %8.4f   %8.4f  %8.4f\n", i,
								(int)oldy_gptr[i], (double)t->y_hints[hcount].mult_ptr[jj]/65536.0,
								(double)t->y_hints[hcount].offset_ptr[jj],
								(double)(newy_gptr[i]/64.0),
								(double)temp_newy_gptr/64.0);
#endif
						}
						else
						{

#ifdef DEBUG_PRINT_HINTS
							temp_newy_gptr = newy_gptr[i] ;
#endif

							newy_gptr[i] = util_FixMul(oldy_gptr[i], multPtr[t->nyIntOrus_ptr[hcount]]) +
								offsetPtr[t->nyIntOrus_ptr[hcount]];

#ifdef DEBUG_PRINT_HINTS
							printf("Y - %ld) %6d   %8.4f  %8.4f   %8.4f   %8.4f\n", i,
								(int)oldy_gptr[i], (double)t->y_hints[hcount].mult_ptr[t->nyIntOrus_ptr[hcount]]/65536.0,
								(double)t->y_hints[hcount].offset_ptr[t->nyIntOrus_ptr[hcount]],
								(double)(newy_gptr[i]/64.0),  (double)temp_newy_gptr/64.0);
#endif

						}
					}
					else
					{
						newy_gptr[i] = util_FixMul( oldy_gptr[i], t->yScale );
					}

				}	
				else
				{
					hcount++;
					i--;
				}

			} 
		}

		t->numSnapV = 0;
		t->numSnapH = 0;
		t->numSnapVZones = 0;
		t->numSnapHZones = 0;
		t->numxOrus = 0;
		t->numyOrus = 0;

		t->numxbgcount = 0;
		t->numybgcount = 0;

		t->num_tcb = 0;
		t->numextraXStroke = 0;
		t->numextraYStroke = 0;
		t->numextraXEdge = 0;
		t->numextraYEdge = 0;


		CLIENT_MEMSET((void *)t->ybgcount_ptr, 0, WIDTH_CHUNK * sizeof(int16));
		CLIENT_MEMSET((void *)t->xbgcount_ptr, 0, WIDTH_CHUNK * sizeof(int16));
		CLIENT_MEMSET((void *)t->ygcount_ptr, 0, WIDTH_CHUNK * sizeof(int16));
		CLIENT_MEMSET((void *)t->xgcount_ptr, 0, WIDTH_CHUNK * sizeof(int16));

		tsi_DeAllocMem( t->mem, t->hintmarkers_x_ptr );
		tsi_DeAllocMem( t->mem, t->hintmarkers_y_ptr );
		tsi_DeAllocMem( t->mem, t->nxIntOrus_ptr );
		tsi_DeAllocMem( t->mem, t->nyIntOrus_ptr );

		for (ncount = 0; ncount < t->numHintSets;  ncount++)
		{
			if (t->x_strokes[ncount].num_hints != 0)
			{
				tsi_DeAllocMem( t->mem, t->x_strokes[ncount].hint_array );
			}

			if (t->y_strokes[ncount].num_hints != 0)
			{
				tsi_DeAllocMem( t->mem, t->y_strokes[ncount].hint_array );
			}

			if (t->x_edges[ncount].numEdges != 0)
			{
				tsi_DeAllocMem( t->mem, t->x_edges[ncount].EdgeThresh );
				tsi_DeAllocMem( t->mem, t->x_edges[ncount].EdgeDelta );
				tsi_DeAllocMem( t->mem, t->x_edges[ncount].EdgeIndex );
			}

			if (t->y_edges[ncount].numEdges != 0)
			{
				tsi_DeAllocMem( t->mem, t->y_edges[ncount].EdgeThresh );
				tsi_DeAllocMem( t->mem, t->y_edges[ncount].EdgeDelta );
				tsi_DeAllocMem( t->mem, t->y_edges[ncount].EdgeIndex );
			}
		}
		for(i=0;i<5;i++)
		{
			mpi_DeallocMemPool(pool[i]);
		}

		t->numHintSets = 0;
		tsi_DeAllocMem( t->mem, t->x_hints);
		tsi_DeAllocMem( t->mem, t->y_hints);

		tsi_DeAllocMem( t->mem, t->x_strokes);
		tsi_DeAllocMem( t->mem, t->y_strokes);

		tsi_DeAllocMem( t->mem, t->x_edges);
		tsi_DeAllocMem( t->mem, t->y_edges);

		FlipContourDirection( glyph, 1 );

	}
}


void FFT1HintClass_releaseMem(FFT1HintClass *t)
{

	t->numSnapV = 0;
	t->numSnapH = 0;
	t->numSnapVZones = 0;
	t->numSnapHZones = 0;
	t->numxOrus = 0;
	t->numyOrus = 0;

	t->numxbgcount = 0;
	t->numybgcount = 0;

	t->num_tcb = 0;
	t->numextraXStroke = 0;
	t->numextraYStroke = 0;
	t->numextraXEdge = 0;
	t->numextraYEdge = 0;

	CLIENT_MEMSET((void *)t->ybgcount_ptr, 0, WIDTH_CHUNK * sizeof(int16));
	CLIENT_MEMSET((void *)t->xbgcount_ptr, 0, WIDTH_CHUNK * sizeof(int16));
	CLIENT_MEMSET((void *)t->ygcount_ptr, 0, WIDTH_CHUNK * sizeof(int16));
	CLIENT_MEMSET((void *)t->xgcount_ptr, 0, WIDTH_CHUNK * sizeof(int16));

	t->numHintSets = 0;
}


void Delete_FFT1HintClass( FFT1HintClass *t )
{

	if ( t != NULL )
	{
		int i;
		tsi_DeAllocMem( t->mem, t->extraXStrokeOrus_ptr );
		tsi_DeAllocMem( t->mem, t->extraYStrokeOrus_ptr  );
		tsi_DeAllocMem( t->mem, t->extraXStrokeGlyphCount_ptr );
		tsi_DeAllocMem( t->mem, t->extraYStrokeGlyphCount_ptr );

		tsi_DeAllocMem( t->mem, t->extraXEdgeThresh_ptr );
		tsi_DeAllocMem( t->mem, t->extraYEdgeThresh_ptr  );
		tsi_DeAllocMem( t->mem, t->extraXEdgeDelta_ptr );
		tsi_DeAllocMem( t->mem, t->extraYEdgeDelta_ptr );

		tsi_DeAllocMem( t->mem, t->extraXEdgeIndex_ptr );
		tsi_DeAllocMem( t->mem, t->extraYEdgeIndex_ptr  );
		tsi_DeAllocMem( t->mem, t->extraXEdgeGlyphCount_ptr );
		tsi_DeAllocMem( t->mem, t->extraYEdgeGlyphCount_ptr);

		tsi_DeAllocMem( t->mem, t->xgcount_ptr );
		tsi_DeAllocMem( t->mem, t->ygcount_ptr );
		tsi_DeAllocMem( t->mem, t->xbgcount_ptr );
		tsi_DeAllocMem( t->mem, t->ybgcount_ptr );
		tsi_DeAllocMem( t->mem, t->xOrus_ptr);
		tsi_DeAllocMem( t->mem, t->yOrus_ptr);
		for(i=0 ; i<5 ; i++)
		{
			 tsi_DeAllocMem( t->mem, t->pool[i]);
		}

		tsi_DeAllocMem( t->mem, t );
	}
}



void mpi_AllocMemPool(FFT1HintMempool_t* pool,int size)
{
	pool->totalBytes = size;
	pool->currentPtr = 0 ;
	pool->prevPtr = 0;
	pool->memPool = (void *)tsi_AllocMem( pool->mem, size  );
		
}
void mpi_ReAllocMemPool(FFT1HintMempool_t* pool,int size)
{
	pool->totalBytes =size;
	pool->memPool = (void*) tsi_ReAllocMem(pool->mem,(void*)(pool->memPool),size);
	
}
void mpi_DeallocMemPool(FFT1HintMempool_t* pool)
{
	pool->currentPtr =0;
	pool->prevPtr = 0;
	pool->totalBytes =0;
	tsi_DeAllocMem(pool->mem,(void*)(pool->memPool));
	pool->memPool =NULL;

}
uint32 mpi_AllocMem( FFT1HintMempool_t* pool,  int size  )
{
	size = ((size + 3) & ~0x03);
	if(pool->currentPtr + size > pool->totalBytes)
	{
		int poolSize;
		if(pool->currentPtr >0)
		{
			poolSize = pool->totalBytes + (pool->totalBytes >> 2) ;
			poolSize = ((poolSize + 3) & ~0x03);
			mpi_ReAllocMemPool(pool,poolSize);
		}
		else
		{
			CLIENT_ASSERT(pool->prevPtr == 0);
			poolSize =2 * size * DEPTH_CHUNK;
			poolSize = ((poolSize + 3) & ~0x03);
			mpi_AllocMemPool(pool,poolSize);
		}

	}
	pool->prevPtr = pool->currentPtr;
	pool->currentPtr += size;
	return pool->prevPtr;
	
	
}
uint32 mpi_ReAllocMem(FFT1HintMempool_t* pool, uint32 allocPtr,int newSize)
{
	UNUSED(allocPtr);

	newSize = ((newSize + 3) & ~0x03);
	if(pool->currentPtr + newSize > pool->totalBytes)
	{
		int poolSize;
		poolSize = pool->totalBytes + (pool->totalBytes >> 2);
		poolSize = ((poolSize + 3) & ~0x03);
		mpi_ReAllocMemPool(pool,poolSize);
	}
	CLIENT_ASSERT(allocPtr == pool->prevPtr );
	pool->currentPtr = pool->prevPtr + newSize;
	return pool->prevPtr;

}

#endif 





