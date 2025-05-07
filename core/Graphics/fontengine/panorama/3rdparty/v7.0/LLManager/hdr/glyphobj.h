/*
 * glyphobj.h
 * $Header: /home/archive/Panorama/layout/LLManager/hdr/glyphobj.h,v 1.21 2011/07/26 09:34:30 himanshu Exp $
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

#ifndef __GLYPHOBJ_HEADER__
#define __GLYPHOBJ_HEADER__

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
#include LLM_LLMANAGER_HEADER

/* These should work when OTF and LLE are there */
#if defined (ENABLE_LLE) && defined (ENABLE_GLYPH_OBJ)

class LLManager;
class LLMCallback;

/**
 * GlyphObj -
 * This class is one of the two alternates for the direct rendering
 * technique of the LLManager. An instance of this class can be
 * obtained from the LLMCallback class instance passed as an argument
 * to the user-defined callback. The buffer that can be obtained from
 * the instance of this class is in the form raw format, inherited from the
 * font fusion. The way it has to be used depends upon the caller. More information
 * about the format can be known from the Font Fusion reference guide.
 *
 */
class GlyphObj
{

public:
	/**
	 * Returns the buffer in raw format, the usage depends upon the modes selected.
	 * The buffer format is directly inherited from the Font Fusion.
	 * @return uint8 * array containing the processed glyph.
	 *
	 */
	inline const uint8 * getBuffer() const
	{
			return this->buffer;

	}/* end method getBuffer */

	/**
	 * This method returns the rowbytes in case of the mono color format
	 * May be needed to decide the number of bytes per row.
	 *
	 * @return Number of bytes per row.
	 */
	inline uint16 getRowBytes()
	{
		return this->rowBytes;

	}/* end method getRowBytes */


	/**
	 * Returns the width of the buffer.
	 *
	 * @return The width of the current Glyph.
	 */
	inline uint16 getWidth() const
	{
		return this->width;

	}/* end method getWidth */

	/**
	 * Returns the advance width of the buffer.
	 *
	 * @return The advance width of the current Glyph.
	 */
	inline uint16 getAdvanceWidth() const
	{
		return this->advanceWidth;

	}/* end method getWidth */

	/**
	 * Returns the height of the buffer.
	 *
	 * @return The height of the current glyph.
	 */
	inline uint16 getHeight() const
	{
		return this->height;

	}/* end method getWidth */

	/**
	 * Returns the penX, the X coordinate from where the bitmap
	 * should be pasted.
	 *
	 * @return The pen X coordinate from where the bitmap should be rendered.
	 */
	inline int32 getPenX()
	{

		return this->penX;

	}/* end method getPenX */

	/**
	 * Returns the penY, the Y coordinate from where the bitmap
	 * should be pasted.
	 *
	 * @return The pen Y coordinate from where the bitmap should be rendered.
	 */
	inline int32 getPenY()
	{

		return this->penY;

	}/* end method getPenY */

	/**
     * Returns true if the GlyphObj instance contains glyphs else lines.
     *
     * @return true if contains glyphs
     */
    inline int32 isGlyph()
	{
		return !this->flag;
	}/* end method isGlyph */

	/**
     * Returns the style of current line.
     *
     * @return type of current line
     */
	inline LLMLineType getLineType()
	{
		return (LLMLineType)(this->flag);
	}/* end method typeOfLine */

	/**
	 * Returns the fLeft of the Glyph.
	 *
	 * @return The fLeft of the current glyph.
	 */
    inline int16 getXOffset()
	{
		return this->fLeft;
	}/* end method getXOffset */

	/**
	 * Returns the fTop of the Glyph.
	 *
	 * @return The fTop of the current glyph.
	 */
    inline uint16 getYOffset()
	{
		return this->fTop;
	}/* end method getYOffset */

private:

	/**
	 * Relative to which the X coordinate will be returned.
	 */
	int32 penX;

	/**
	 * Relative to which the Y coordinate will be returned.
	 */
	int32 penY;

	/**
	 * The buffer.
	 */
	uint8 * buffer;

	/**
	 * The bitmap width.
	 */
	uint16 width;

	/**
	 * The advance width.
	 */
	uint16 advanceWidth;

	/**
	 * The bitmap height.
	 */
	uint16 height;

	/**
	 * Rowbytes per scanline of the bitmap.
	 */
	uint16 rowBytes;

	/* Reference to the llmanager: Do we need it !! */
	const LLManager *llManager;

	/* If true then this call is for draw line and not for draw bitmap */
	uint8 flag;

	/**
	 * fLeft of Glyph.
	 */
	int16 fLeft;

	/**
	 * fTop of Glyph.
	 */
	uint16 fTop;

	/**
	 * The common constructor, rest of the detailed initialization
	 * will be done in the constructor of the particular classes.
	 */
	void GlyphObjCtor(const LLManager * llManager, int32 penX, int32 penY);

	/**
	 * Virtual destructor.
	 */
	void GlyphObjDtor();

	/**
	 * Unimplemented so that no one creates object through new or deletes through delete.
	 */
	void * operator new (size_t);
	void operator delete (void *);

	/**
	 * So that only LLManager can create the instance.
	 */
	friend class LLManager;
	friend class LLMCallback;

}; /* end class GlyphObj */

#endif /* ENABLE_LLE && ENABLE_GLYPH_OBJ*/

#endif /* __GLYPHOBJ_HEADER__ */

/*********************** R E V I S I O N   H I S T O R Y **********************
 *
 *    $Header: /home/archive/Panorama/layout/LLManager/hdr/glyphobj.h,v 1.21 2011/07/26 09:34:30 himanshu Exp $
 *
 *    $Log: glyphobj.h,v $
 *    Revision 1.21  2011/07/26 09:34:30  himanshu
 *    Changing API name type.
 *
 *    Revision 1.20  2011/07/26 09:23:01  himanshu
 *    Adding API to get fLeft and fTop in GlyphObj Class.
 *
 *    Revision 1.19  2009/07/10 12:31:50  ljoshi
 *    Changes in comments for 5.0 release.
 *
 *    Revision 1.18  2008/05/09 02:15:46  ljoshi
 *    Removing shift operator and sending LineType enum directly.
 *
 *    Revision 1.17  2007/11/28 14:37:07  ljoshi
 *    Ritesh:Changes done for enabling dynamic color support in iterator mode.Moved the glypiter and glyphobj codes under the macro ENABLE_GLYPH_ITERATOR and ENABLE_GLYPH_OBJ respectively.
 *
 *    Revision 1.16  2007/11/12 04:47:57  himanshu
 *    Making changes to Pano files according to the new Include system in FF.
 *
 *    Revision 1.15  2007/09/13 09:18:14  ljoshi
 *    Adding support to make LLConfig.h file name configurable.
 *
 *    Revision 1.14  2007/09/13 06:40:10  ljoshi
 *    Adding support for configurable header names.
 *
 *    Revision 1.13  2007/09/10 10:08:23  ljoshi
 *    Adding new line to end of file.
 *
 *    Revision 1.12  2007/07/19 04:36:00  ljoshi
 *    Lokesh/Himanshu: Adding support for dotted line
 *
 *    Revision 1.11  2007/06/29 10:08:58  ljoshi
 *    Returning the correct flag for line rendering
 *
 *    Revision 1.10  2007/06/19 13:34:03  jaydeep
 *    Jaydeep : added API getLineType to support coloring of underline, overline and strikethru.
 *
 *    Revision 1.9  2007/02/13 06:41:31  ljoshi
 *    Initial CVS Version
 *
 *
******************************************************************************/
