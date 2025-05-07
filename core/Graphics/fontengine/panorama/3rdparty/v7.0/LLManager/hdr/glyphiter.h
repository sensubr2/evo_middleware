/*
 * glyphiter.h
 * $Header: /home/archive/Panorama/layout/LLManager/hdr/glyphiter.h,v 1.17 2009/07/10 12:28:26 ljoshi Exp $
 * Font Fusion Copyright (c) 1989-2004 all rights reserved by Bitstream Inc.
 * http://www.bitstream.com/
 * http://www.typesolutions.com/
 * Author: Lokesh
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


#ifndef __GLYPHITER_HEADER__
#define __GLYPHITER_HEADER__


/* The common FF files */
#ifndef LLM_LLCONFIG_HEADER
#include "LLConfig.h"
#else
#include LLM_LLCONFIG_HEADER
#endif /* LLM_LLCONFIG_HEADER */
#include FF_DTYPES_HEADER
#include FF_T2K_HEADER
#include FF_TT_PRVT_HEADER
#include FF_CACHEMANAGER_HEADER

#include LLM_OTFFEATURE_HEADER
#include LLM_OTFCOMMON_HEADER
#include LLM_OTF_HEADER
#include LLM_OTFCOLOR_HEADER

/* These should work when OTF and LLE are there */
#if defined (ENABLE_LLE) && (defined ENABLE_GLYPH_ITERATOR)

class LLManager;
class LLMCallback;

#ifdef ENABLE_DYNAMIC_COLOR
#define ABSCOLOR_RETURNTYPE LLM_MEM_BUF_TYPE
#else
#define ABSCOLOR_RETURNTYPE uint32
#endif /* ENABLE_DYNAMIC_COLOR */

/**
 * GlyphIter -
 * This class is the simplest and fastest way to get the pixel components
 * and the position of the buffer that the user can render. This solution
 * is basically one of the two alternates to the direct render solution
 * which LLManager provides and the way to access the aesthetic glyphs and
 * JSTF extenders. The format of the color value of the pixels returned by
 * the iterator depends on the RGB platform chosen by the user at COMPILE
 * time. X and Y coordinates returned are relative, and offsets should be
 * added by the user.
 */
class GlyphIter {

public:

	/**
	 * Moves to the next element.
	 *
	 * @return Returns 1 if its actually able to go further i.e. not at the
	 * end, else returns zero.
	 */
	int next();


	/**
	 * Moves the iterator to initial position i.e. Zero.
	 *
	 * @return None
	 */
	void reverse()
	{
		this->xIndex = this->yIndex = 0;
	};
/* @cond */
#ifndef LLM_COLOR_FORMAT_MONO
/* @endcond */
	/**
	 * Returns the color in LLM_MEM_BUF_TYPE, which is chosen at compile time.
	 * Individual components can be obtained by LLM_GET_R, LLM_GET_G, LLM_GET_B macro
	 * methods.
	 *
	 * @return LLM_MEM_BUF_TYPE, the vector having the color components, the
	 * format is very much configurable according to the base platform.
	 *
	 * @see LLM_MEM_BUF_TYPE, LLM_GET_R, LLM_GET_G, LLM_GET_B
	 */
	LLM_MEM_BUF_TYPE getColor();

	 /**
	  * Returns the color in LLM_MEM_BUF_TYPE, which is chosen at compile time.
	  * Individual components can be obtained by LLM_GET_R, LLM_GET_G, LLM_GET_B macro
	  * methods.
	  *
	  * @param oldR - old red component of the pixel.
	  * @param oldG - old green component of the pixel.
	  * @param oldB - old blue component of the pixel.
	  *
	  * @return LLM_MEM_BUF_TYPE/uint32, the vector having the color components, the
	  * format is very much configurable according to the base platform.LLM_MEM_BUF_TYPE
	  * data is returned when the base platform is set at compile time, else uint32 data 
	  * is returned.
	  *
	  * @see LLM_MEM_BUF_TYPE, LLM_GET_R, LLM_GET_G, LLM_GET_B
	  */

	ABSCOLOR_RETURNTYPE getAbsColor(uint8 oldR, uint8 oldG, uint8 oldB);
/* @cond */
#endif /* LLM_COLOR_FORMAT_MONO */
/* @endcond */
	/**
	 * Returns the X coordinate, which is relative from top left corner.
	 * It should be remembered that these positions are returned respective
	 * to the full multiline text.
	 *
	 * @return The X coordinate.
	 */
	uint16 getX();

	/**
	 * Returns the Y coordinate, which is relative from top left corner.
	 * It should be remembered that these positions are returned respective
	 * to the full multiline text.
	 *
	 * @return The Y coordinate.
	 */
	uint16 getY();


private:

	/*
	 * Private Members.
	 */
	int16 xIndex;
	int16 yIndex;


	/**
	 * Relative to which the X coordinate will be returned.
	 */
	int32 origX;

	/**
	 * Relative to which the Y coordinate will be returned.
	 */
	int32 origY;


	/* reference to the manager */
	const LLManager * llManager;

	uint8 flag;
	uint16 width;
	uint16 height;

	/**
	 * The common constructor, rest of the detailed initialization
	 * will be done in the constructor of the particular classes.
	 */
	void GlyphIterCtor(const LLManager * llManager, int32 origX, int32 origY);

	/**
	 * Destructor.
	 */
	void GlyphIterDtor();


	/**
	 * operator new
	 * @param size_t the size of the memory to be allocated
	 * @param tsiMemObject The memory manager handle.
	 * @returns The memory.
	 * The two argument new operator, which will allocate the memory
	 * from the tsiMemObject and not from the native memory.
	 */
	/* void * operator new (size_t, tsiMemObject *); */
	/* void operator delete(void * memory, tsiMemObject *) { }; */

	/**
	 * Unimplemented so that no one creates object thru new or deletes thru delete.
	 */
	void * operator new (size_t);
	void operator delete (void *);

	
#ifdef ENABLE_DYNAMIC_COLOR
	/**
	 * It calculates the new color based on the current format of memory buffer, by 
	 * using the old color and new alpha. It works only when aliasmode is gray
	 *
	 *@param oldR - old red component of the pixel.
	 *@param oldG - old green component of the pixel.
	 *@param oldB - old blue component of the pixel.
	 *@param alpha - the alpha value for calculating the new color.
	 *@returns the new color 
	 */
	uint32 getColorValGray(uint8 oldR, uint8 oldG, uint8 oldB, uint8 alpha);

	/**
	 * It calculates the new color based on the current format of memory buffer, It works 
	 * only when aliasmode is subpixel.
	 *
	 *@param oldR - old red component of the pixel.
	 *@param oldG - old green component of the pixel.
	 *@param oldB - old blue component of the pixel.
	 *@param realBackColor - background color for the active memory buffer type.
	 *@param argb - rgb colors
	 *@returns the new color
	 *
	 */
	uint32 getColorValLcd(uint8 oldR, uint8 oldG, uint8 oldB, LLM_ARGB_BUF_TYPE realBackColor, uint32 argb);

	/**
	 * It calculates the new color based on the current format of memory buffer, by 
	 * using the old color, new alpha and new RGB. It works only when aliasmode is mono or gray
	 * and data is in argb format.
	 *
	 *@param oldR - old red component of the pixel.
	 *@param oldG - old green component of the pixel.
	 *@param oldB - old blue component of the pixel.
	 *@param alpha - the alpha value for calculating the new color.
	 *@param baseARGB - rgb colors
	 *@returns the new color
	 */
	uint32 getColorValARGB(uint8 oldR, uint8 oldG, uint8 oldB, uint32 alpha, uint32 baseARGB);
#endif /* ENABLE_DYNAMIC_COLOR */


	/**
	 * So that only LLManager can create the instance.
	 */
	friend class LLManager;
	friend class LLMCallback;

};/* end class GlyphIter */


#endif /* ENABLE_LLE && ENABLE_GLYPH_ITERATOR */

#endif /* __GLYPHITER_HEADER__ */


/*********************** R E V I S I O N   H I S T O R Y **********************
 *
 *    $Header: /home/archive/Panorama/layout/LLManager/hdr/glyphiter.h,v 1.17 2009/07/10 12:28:26 ljoshi Exp $
 *
 *    $Log: glyphiter.h,v $
 *    Revision 1.17  2009/07/10 12:28:26  ljoshi
 *    Changes in comments for 5.0 release.
 *
 *    Revision 1.16  2007/11/28 14:37:07  ljoshi
 *    Ritesh:Changes done for enabling dynamic color support in iterator mode.Moved the glypiter and glyphobj codes under the macro ENABLE_GLYPH_ITERATOR and ENABLE_GLYPH_OBJ respectively.
 *
 *    Revision 1.15  2007/11/12 04:47:57  himanshu
 *    Making changes to Pano files according to the new Include system in FF.
 *
 *    Revision 1.14  2007/09/13 09:18:14  ljoshi
 *    Adding support to make LLConfig.h file name configurable.
 *
 *    Revision 1.13  2007/09/13 06:40:10  ljoshi
 *    Adding support for configurable header names.
 *
 *    Revision 1.12  2007/09/10 10:28:14  ljoshi
 *    Adding new line to end of file.
 *
 *    Revision 1.11  2007/09/10 09:06:15  ljoshi
 *    Adding new line to end of file.
 *
 *    Revision 1.10  2007/07/04 14:50:44  ljoshi
 *    Ritesh: New color api to have the blended color in case of intersecting glyphs
 *
 *    Revision 1.9  2007/04/18 12:41:47  ljoshi
 *    Comments fixed.
 *
 *    Revision 1.8  2007/02/13 06:41:31  ljoshi
 *    Initial CVS Version
 *
 *
******************************************************************************/

