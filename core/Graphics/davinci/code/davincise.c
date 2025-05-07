/* ***************************************************************************

      Q U I C K S I L V E R   ( c ) 2 0 0 4   N D S   L t d

  Project:			daVinci CDI
  Component:		daVinci Graphics Library for CDI Builds
  CVS Module		middleware/davinciCDI

  $Id: daVinciSE.c,v 1.1 2004/06/14 14:00:50 steve Exp $

*************************************************************************** */

#include "type.h"
#include "davinciapi.h"
#include "davincise.h"

/** We know the dest is valid, and we know that source is entirely within 
	it's canvas */

/* TODO: Sometimes we know from the clipping checks that we can't possibly 
		 intersect area - we could just RETURN on those */

/* ************************************************************************* */

int32_t spriteEngineBlit_NoTransform(	DavinciCanvas *dest, 
										int32_t x1, int32_t y1, 
										int32_t x2, int32_t y2, 
										DavinciCanvas *source, 
										int32_t sx, int32_t sy, 
										int32_t sw, int32_t sh, 
										int32_t noTransparentPixels )
{
	int32_t rc;
	int32_t copymode = ( noTransparentPixels == 0 ) ? WRITEIMAGELINEMODE_COPY_NON_TRANSP : WRITEIMAGELINEMODE_COPY;

	if ( x1 < dest->boundsX )
	{
		sw-= (dest->boundsX-x1);
		sx+= (dest->boundsX-x1);
		x1 = dest->boundsX;
	}

	if ( y1 < dest->boundsY )
	{
		sh-= (dest->boundsY-y1);
		sy+= (dest->boundsY-y1);
		y1 = dest->boundsY;
	}

	if ( x2 >= dest->boundsX2 )
	{
		sw -= ( x2 - dest->boundsX2 );
	}

	if ( y2 >= dest->boundsY2 )
	{
		sh -= ( y2 - dest->boundsY2 );
	}

	if ( ( sw > 0 ) && ( sh > 0 ) )
	{
		rc = daVinci2D_LockCanvas( source );
		if ( rc == ERR_DAVINCI_OK )
		{
			rc = daVinci2D_LockCanvas( dest );
			if ( rc == ERR_DAVINCI_OK )
			{
				while ( sh > 0 )
				{
					uint8_t	*sourceData;
					source->driver->pfGetPointer( source, 
												  (uint32_t)sx, (uint32_t)sy, 
												  (void *)&sourceData, 
												  dest );
					dest->driver->pfWriteImageLine( dest, x1, y1, sw, sourceData, 
													copymode, 0 );	
					source->driver->pfReleasePointer( source );
					sh--;
					sy+=1;
					y1+=1;
				}

				daVinci2D_UnlockCanvas( dest );
			}
			daVinci2D_UnlockCanvas( source );
		}
	} else {
		rc = ERR_DAVINCI_OK;
	}
	return rc;
}

/* ************************************************************************* */

int32_t spriteEngineBlit_Rot90Transform(	DavinciCanvas *dest, 
											int32_t x1, int32_t y1, 
											int32_t x2, int32_t y2, 
											DavinciCanvas *source, 
											int32_t sx, int32_t sy, 
											int32_t sw, int32_t sh )
{
	int32_t rc;

	if ( x1 > dest->boundsX2 )		
	{
		sy += ( x1 - dest->boundsX2 );
		sh -= ( x1 - dest->boundsX2 );
		x1 = dest->boundsX2;
	}

	if ( x2 < dest->boundsX )		
	{
		sh-= (dest->boundsX - x2 );
		x2 = dest->boundsX;
	}

	if ( y1 < dest->boundsY )		
	{
		sx += (dest->boundsY - y1 );
		sw -= (dest->boundsY - y1 );
		y1 = dest->boundsY;
	}

	if ( y2 > dest->boundsY2 )		
	{
		sw -= ( y2 - dest->boundsY2 );
		y2 = dest->boundsY2;
	}

	if ( ( sw > 0 ) && ( sh > 0 ) )
	{
		rc = daVinci2D_LockCanvas( source );
		if ( rc == ERR_DAVINCI_OK )
		{
			rc = daVinci2D_LockCanvas( dest );
			if ( rc == ERR_DAVINCI_OK )
			{
				while ( sh > 0 )
				{
					uint8_t	*sourceData;
					rc = source->driver->pfGetPointer(	source, 
														(uint32_t)sx, (uint32_t)sy, 
														(void *)&sourceData, 
														dest );
					rc = dest->driver->pfWriteImageLineVertical(	dest, 
																	x1, y1, sw, 
																	sourceData, 
																	WRITEIMAGELINEMODE_COPY_NON_TRANSP, 0 );
					source->driver->pfReleasePointer( source );
					sh--;
					sy+=1;
					x1-=1;
				}

				daVinci2D_UnlockCanvas( dest );
			}
			daVinci2D_UnlockCanvas( source );
		}
	} else {
		rc = ERR_DAVINCI_OK;
	}
	return rc;
}

/* ************************************************************************* */

int32_t spriteEngineBlit_Rot180Transform(	DavinciCanvas *dest, 
											int32_t x1, int32_t y1, 
											int32_t x2, int32_t y2, 
											DavinciCanvas *source, 
											int32_t sx, int32_t sy, 
											int32_t sw, int32_t sh )
{
	int32_t rc;

	if ( x2 < dest->boundsX )
	{
		sw-=( dest->boundsX - x2 );
		x2 = dest->boundsX;
	}

	if ( y2 < dest->boundsY )
	{
		sh-=( dest->boundsY - y2 );
		y2 = dest->boundsY;
	}

	if ( x1 > dest->boundsX2 )
	{
		sx += ( x1 - dest->boundsX2 );
		sw -= ( x1 - dest->boundsX2 );
		x1 = dest->boundsX2;
	}

	if ( y1 > dest->boundsY2 )		
	{
		sy += ( y1 - dest->boundsY2 );
		sh -= ( y1 - dest->boundsY2 );
		y1 = dest->boundsY2;
	}

	if ( ( sw > 0 ) && ( sh > 0 ) )
	{
		rc = daVinci2D_LockCanvas( source );
		if ( rc == ERR_DAVINCI_OK )
		{
			rc = daVinci2D_LockCanvas( dest );
			if ( rc == ERR_DAVINCI_OK )
			{
				while ( sh > 0 )
				{
					uint8_t	*sourceData;
					rc = source->driver->pfGetPointer( 	source, 
														(uint32_t)sx, 
														(uint32_t)sy, 
														(void *)&sourceData, 
														dest );
					rc = dest->driver->pfWriteImageLineReverse( dest, x1, y1, 
																sw, sourceData, 
																WRITEIMAGELINEMODE_COPY_NON_TRANSP, 0 );
					source->driver->pfReleasePointer( source );
					sh--;
					sy+=1;
					y1-=1;
				}

				daVinci2D_UnlockCanvas( dest );
			}
			daVinci2D_UnlockCanvas( source );
		}
	} else {
		rc = ERR_DAVINCI_OK;
	}
	return rc;
}

/* ************************************************************************* */

int32_t spriteEngineBlit_Rot270Transform(	DavinciCanvas *dest, 
											int32_t x1, int32_t y1, 
											int32_t x2, int32_t y2, 
											DavinciCanvas *source, 
											int32_t sx, int32_t sy, 
											int32_t sw, int32_t sh )
{
	int32_t rc;

	if ( x1 < dest->boundsX )
	{
		sh-=( dest->boundsX - x1 );
		sy+=( dest->boundsX - x1 );
		x1 = dest->boundsX;
	}

	if ( y1 > dest->boundsY2 )
	{
		sx += ( y1-dest->boundsY2 );
		sw -= ( y1-dest->boundsY2 );
		y1 = dest->boundsY2;
	}

	if ( x2 > dest->boundsX2 )
	{
		sh -= ( x2 - dest->boundsX2 );
		x2  = dest->boundsX2;
	}

	if ( y2 < dest->boundsY )
	{
		sw-=( dest->boundsY - y2 );
		y2 = dest->boundsY;
	}

	if ( ( sw > 0 ) && ( sh > 0 ) )
	{
		rc = daVinci2D_LockCanvas( source );
		if ( rc == ERR_DAVINCI_OK )
		{
			rc = daVinci2D_LockCanvas( dest );
			if ( rc == ERR_DAVINCI_OK )
			{
				while ( sh > 0 )
				{
					uint8_t	*sourceData;
					rc = source->driver->pfGetPointer( 	source, 
														(uint32_t)sx, (uint32_t)sy, 
														(void *)&sourceData, 
														dest );
					rc = dest->driver->pfWriteImageLineVerticalReverse( dest, 
																x1, y1, sw, 
																sourceData, 
																WRITEIMAGELINEMODE_COPY_NON_TRANSP, 0 );
					source->driver->pfReleasePointer( source );
					sh--;
					sy+=1;
					x1+=1;
				}

				daVinci2D_UnlockCanvas( dest );
			}
			daVinci2D_UnlockCanvas( source );
		}
	} else {
		rc = ERR_DAVINCI_OK;
	}

	return rc;
}

/* ************************************************************************* */

int32_t spriteEngineBlit_MirrorTransform(	DavinciCanvas *dest, 
											int32_t x1, int32_t y1, 
											int32_t x2, int32_t y2, 
											DavinciCanvas *source, 
											int32_t sx, int32_t sy, 
											int32_t sw, int32_t sh )
{
	int32_t rc;

	if ( x1 > dest->boundsX2 )
	{
		sx += ( x1 - dest->boundsX2 );
		sw -= ( x1 - dest->boundsX2 );
		x1 = dest->boundsX2;
	}

	if ( y1 < dest->boundsY )
	{
		sy += ( dest->boundsY - y1 );
		sh -= ( dest->boundsY - y1 );
		y1 = dest->boundsY;
	}

	if ( x2 < dest->boundsX )
	{
		sw -= ( dest->boundsX - x2 );
		x2 = dest->boundsX;
	}

	if ( y2 > dest->boundsY2 )
	{
		sh -= ( y2 - dest->boundsY2 );
		y2 = dest->boundsY2;
	}

	if ( ( sw > 0 ) && ( sh > 0 ) )
	{
		rc = daVinci2D_LockCanvas( source );
		if ( rc == ERR_DAVINCI_OK )
		{
			rc = daVinci2D_LockCanvas( dest );
			if ( rc == ERR_DAVINCI_OK )
			{
				while ( sh > 0 )
				{
					uint8_t	*sourceData;
					rc = source->driver->pfGetPointer( source, (uint32_t)sx, 
													   (uint32_t)sy, 
                                                       (void *)&sourceData, 
													   dest );
					rc = dest->driver->pfWriteImageLineReverse( dest, x1, y1, 
																sw, sourceData, 
																WRITEIMAGELINEMODE_COPY_NON_TRANSP, 0 );
					source->driver->pfReleasePointer( source );
					sh--;
					sy+=1;
					y1+=1;
				}

				daVinci2D_UnlockCanvas( dest );
			}
			daVinci2D_UnlockCanvas( source );
		}
	} else {
		rc = ERR_DAVINCI_OK;
	}
	return rc;
}

/* ************************************************************************* */

int32_t spriteEngineBlit_MirrorRot90Transform(	DavinciCanvas *dest, 
												int32_t x1, int32_t y1, 
												int32_t x2, int32_t y2, 
												DavinciCanvas *source, 
												int32_t sx, int32_t sy, 
												int32_t sw, int32_t sh )
{
	int32_t rc;

	if ( x2 < dest->boundsX )
	{
		sh -= ( dest->boundsX - x2 );
		x2 = dest->boundsX;
	}

	if ( y2 < dest->boundsY )
	{
		sw -= ( dest->boundsY - y2 );
		y2 = dest->boundsY;
	}

	if ( x1 > dest->boundsX2 )
	{
		sy += ( x1 - dest->boundsX2 );
		sh -= ( x1 - dest->boundsX2 );
		x1 = dest->boundsX2;
	}

	if ( y1 > dest->boundsY2 )
	{
		sx += ( y1 - dest->boundsY2 );
		sw -= ( y1 - dest->boundsY2 );
		y1 = dest->boundsY2;
	}

	if ( ( sw > 0 ) && ( sh > 0 ) )
	{
		rc = daVinci2D_LockCanvas( source );
		if ( rc == ERR_DAVINCI_OK )
		{
			rc = daVinci2D_LockCanvas( dest );
			if ( rc == ERR_DAVINCI_OK )
			{
				while ( sh > 0 )
				{
					uint8_t	*sourceData;
					rc = source->driver->pfGetPointer( source, (uint32_t)sx, 
													   (uint32_t)sy, 
													   (void *)&sourceData, 
													   dest );
					rc = dest->driver->pfWriteImageLineVerticalReverse( dest, 
																	x1, y1, sw, 
																	sourceData, 
																	WRITEIMAGELINEMODE_COPY_NON_TRANSP, 0 );
					source->driver->pfReleasePointer( source );
					sh--;
					sy+=1;
					x1-=1;
				}

				daVinci2D_UnlockCanvas( dest );
			}
			daVinci2D_UnlockCanvas( source );
		}
	} else {
		rc = ERR_DAVINCI_OK;
	}

	return rc;
}

/* ************************************************************************* */

int32_t spriteEngineBlit_MirrorRot180Transform(	DavinciCanvas *dest, 
												int32_t x1, int32_t y1, 
												int32_t x2, int32_t y2, 
												DavinciCanvas *source, 
												int32_t sx, int32_t sy, 
												int32_t sw, int32_t sh )
{
	int32_t rc;

	if ( x1 < dest->boundsX )
	{
		sx += ( dest->boundsX - x1 );
		sw -= ( dest->boundsX - x1 );
		x1 = dest->boundsX;
	}

	if ( x2 > dest->boundsX2 )
	{
		sw -= ( x2 - dest->boundsX2 );
		x2 = dest->boundsX2;
	}

	if ( y2 < dest->boundsY )
	{
		sh -= ( dest->boundsY - y2 );
		y2 = dest->boundsY;
	}

	if ( y1 > dest->boundsY2 )
	{
		sy += ( y1 - dest->boundsY2 );
		sh -= ( y1 - dest->boundsY2 );
		y1 = dest->boundsY2;
	}

	if ( ( sw > 0 ) && ( sh > 0 ) )
	{
		rc = daVinci2D_LockCanvas( source );
		if ( rc == ERR_DAVINCI_OK )
		{
			rc = daVinci2D_LockCanvas( dest );
			if ( rc == ERR_DAVINCI_OK )
			{
				while ( sh > 0 )
				{
					uint8_t	*sourceData;
					rc = source->driver->pfGetPointer(	source, 
														(uint32_t)sx, (uint32_t)sy, 
														(void *)&sourceData, 
														dest );
					rc = dest->driver->pfWriteImageLine( dest, x1, y1, sw, 
														 sourceData, 
														 WRITEIMAGELINEMODE_COPY_NON_TRANSP, 0 );
					source->driver->pfReleasePointer( source );
					sh--;
					sy+=1;
					y1-=1;
				}

				daVinci2D_UnlockCanvas( dest );
			}
			daVinci2D_UnlockCanvas( source );
		}
	} else {
		rc = ERR_DAVINCI_OK;
	}
	return rc;
}

/* ************************************************************************* */

int32_t spriteEngineBlit_MirrorRot270Transform(	DavinciCanvas *dest, 
												int32_t x1, int32_t y1, 
												int32_t x2, int32_t y2, 
												DavinciCanvas *source, 
												int32_t sx, int32_t sy, 
												int32_t sw, int32_t sh )
{
	int32_t rc;

	if ( x1 < dest->boundsX )
	{
		sy += ( dest->boundsX - x1 );
		sh -= ( dest->boundsX - x1 );
		x1 = dest->boundsX;
	}

	if ( y1 < dest->boundsY )
	{
		sx += ( dest->boundsY - y1 );
		sw -= ( dest->boundsY - y1 );
		y1 = dest->boundsY;
	}

	if ( x2 > dest->boundsX2 )
	{
		sh -= ( x2 - dest->boundsX2 );
		x2 = dest->boundsX2;
	}

	if ( y2 > dest->boundsY2 )
	{
		sw -= ( y2 - dest->boundsY2 );
		y2 = dest->boundsY2;
	}

	if ( ( sw > 0 ) && ( sh > 0 ) )
	{
		rc = daVinci2D_LockCanvas( source );
		if ( rc == ERR_DAVINCI_OK )
		{
			rc = daVinci2D_LockCanvas( dest );
			if ( rc == ERR_DAVINCI_OK )
			{
				while ( sh > 0 )
				{
					uint8_t	*sourceData;
					rc = source->driver->pfGetPointer( source, (uint32_t)sx, 
													   (uint32_t)sy, 
													   (void *)&sourceData, 
													   dest );
					rc = dest->driver->pfWriteImageLineVertical( dest, x1, 
																 y1, sw, 
																 sourceData, 
														 		 WRITEIMAGELINEMODE_COPY_NON_TRANSP, 0 );
					source->driver->pfReleasePointer( source );
					sh--;
					sy+=1;
					x1+=1;
				}

				daVinci2D_UnlockCanvas( dest );
			}
			daVinci2D_UnlockCanvas( source );
		}
	} else {
		rc = ERR_DAVINCI_OK;
	}
	return rc;
}

