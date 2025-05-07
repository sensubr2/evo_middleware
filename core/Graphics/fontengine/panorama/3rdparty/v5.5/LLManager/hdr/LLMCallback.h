/*
 * LLMCallback.h
 * $Header: /home/archive/Panorama/layout/LLManager/hdr/LLMCallback.h,v 1.14 2009/07/10 12:32:25 ljoshi Exp $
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


#ifndef __LLMCALLBACK_HEADER__
#define __LLMCALLBACK_HEADER__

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
#include LLM_GLYPHITER_HEADER


/* These should work when LLE are there */
#ifdef ENABLE_LLE
#ifdef ENABLE_LP64_SUPPORT
#include "stdint.h"
#endif
/**
 * The callback events for which user can register/unregister the
 * callbacks.
 *
 * @see LLManager::registerCallback
 */
typedef enum
{
	/**
	 * This is an alternate to the direct rendering. Here while rendering
	 * the character, as the LLManager begins to draw the character while
	 * rendering the full multiline text, this callback will be called. If
	 * user doesn't registers itself for this event, the direct rendering
	 * option is assumed.
	 */
	EventRender = 0,

	/**
	 * In case of OTF, for one unicode, multiple aesthetic glyphs can be
	 * there. If user wants to select the glyphs whenever that unicode is
	 * rendered, can register a callback to this event. If no callback is
	 * registered to this event then the first of the aesthetic glyph is
	 * chosen by LLManager.
	 */
	EventMultipleGlyph = 1,

	/**
	 * OTF's JSTF table provides extra extenders that user can choose based
	 * on the current script and language. If user registers a callback for
	 * this event then it can choose the extender else the default extender
	 * (hyphen) or the user defined extender through unicode value will be
	 * used.
	 */
	EventExtender = 2

}LLMCallbackEvent;

class LLManager;
class LLMCallback;
class GlyphObj;

/**
 * To register the method for render callback, method should be of this
 * type.
 *
 * @see LLManager::registerCallback
 */
typedef int (* LLMCallbackMethod)(LLMCallback *);

#ifdef ENABLE_ALTGLYPH_CALLBACK
/**
 * Method type for the Alternate Glyph callback methods.
 * gidArray - The GlyphID array, this is very particular to the font selected. <br>
 * length - The length of the gidArray <br>
 * args - The USer arguments which were given at the time of registering the method.
 */
typedef int (* AltGlyphCallbackMethod)(uint16 *gidArray, uint16 length, void * args);
#endif /* ENABLE_ALTGLYPH_CALLBACK */

/**
 * A comprehensive class for callbacks for several cases. <br>
 * 1. When user wishes to render the pixel self and not with the
 *    help of direct rendering technique of LLManager, in which
 *    the string is rendering directly on the buffer which is shared
 *    between the application and the LLManager. <br>
 * 2. In case of multiple extenders. If user registers a callback
 *    for the event of multiple extenders then the callback will
 *    be called with LLMCallback as an argument. <br>
 * 3. In case of aesthetic glyphs in OTF, in that case user will get
 *    to iterate between all the aesthetic glyphs for the particular
 *    OTF and select any one, which will be taken by the LLManager
 *    and rendered.
 *
 * When the callback is called the pixels can be accessed through
 * two ways. <br>
 * 1. Iterators: An instance of GlyphIter can be obtained from the
 *    callback and through which the position and the color values
 *    can be obtained. <br>
 * 2. Glyphs: An instance of GlyphObj can be obtained from the
 *    callback, which can be used in turn to get the pixels and
 */
class LLMCallback
{

public:

	/**
	 * The user arguments, which user can access and modify
	 * directly. This member is just a place holder for user
	 * argument.
	 */
	void * args;

#ifdef ENABLE_GLYPH_ITERATOR
	/**
	 * Method to return the iterator for the current Unicode. Will create
	 * variations of GlyphIter depending on the current color mode. The iterator
	 * will be deleted by LLManager only.
	 *
	 * @return The GlyphIter object.
	 */
	GlyphIter * getGlyphIter();
#endif /* ENABLE_GLYPH_ITERATOR */

#ifdef ENABLE_GLYPH_OBJ
	/**
	 * Returns the GlyphObject, its not suggested to use iterator and the GlyphObject
	 * from the same callback. Yet there will be no crashes but the memory consumption
	 * will be more.
	 */
	GlyphObj * getGlyphObj();
#endif /* ENABLE_GLYPH_OBJ */

private:

	const LLManager * llManager;

	int32 origX;
	int32 origY;

#ifdef ENABLE_GLYPH_ITERATOR
	GlyphIter * glyphIter;
#endif /* ENABLE_GLYPH_ITERATOR */

#ifdef ENABLE_GLYPH_OBJ
	GlyphObj * glyphObj;
#endif /* ENABLE_GLYPH_OBJ */

	uint8 flag;
	uint16 width;
	uint16 thickness;

	LLMCallbackMethod method;

	/**
	 * Constructor.
	 */
	void LLMCallbackCtor(const LLManager * llManager);

	/**
	 * Destructor
	 */
	void LLMCallbackDtor();

	void call()
	{

		if(this->method != NULL)
		{
			this->method(this);
		}/* end if */

	}/* end method call */

	/**
	 * operator new
	 * @param size_t the size of the memory to be allocated
	 * @param tsiMemObject The memory manager handle.
	 * @returns The memory.
	 * The two argument new operator, which will allocate the memory
	 * from the tsiMemObject and not from the native memory.
	 */
	/* Removing all these overloaded operators */
	/* void * operator new (size_t size, tsiMemObject * memObject); */
	/* void operator delete (void *, tsiMemObject * ) ; */

	/**
	 * This is unimplemented, so that no user should call this. Hanlde to FeatureIter
	 * should be deleted by using deleteFeatureIter method of LangIter instance.
	 */
#ifdef ENABLE_LP64_SUPPORT
	void * operator new (uintptr_t);
#else
	void * operator new (size_t);
#endif
	void operator delete(void * mem);

	friend class LLManager;
	friend class LLMRunIter;

}; /* end class LLMCallback */

#endif /* ENABLE_LLE */

#endif /* __LLMCALLBACK_HEADER__ */


/*********************** R E V I S I O N   H I S T O R Y **********************
 *
 *    $Header: /home/archive/Panorama/layout/LLManager/hdr/LLMCallback.h,v 1.14 2009/07/10 12:32:25 ljoshi Exp $
 *
 *    $Log: LLMCallback.h,v $
 *    Revision 1.14  2009/07/10 12:32:25  ljoshi
 *    Changes in comments for 5.0 release.
 *
 *    Revision 1.13  2007/11/28 14:37:07  ljoshi
 *    Ritesh:Changes done for enabling dynamic color support in iterator mode.Moved the glypiter and glyphobj codes under the macro ENABLE_GLYPH_ITERATOR and ENABLE_GLYPH_OBJ respectively.
 *
 *    Revision 1.12  2007/11/12 04:47:57  himanshu
 *    Making changes to Pano files according to the new Include system in FF.
 *
 *    Revision 1.11  2007/09/13 09:18:14  ljoshi
 *    Adding support to make LLConfig.h file name configurable.
 *
 *    Revision 1.10  2007/09/13 06:40:10  ljoshi
 *    Adding support for configurable header names.
 *
 *    Revision 1.9  2007/09/10 10:21:51  ljoshi
 *    Adding new line to end of file.
 *
 *    Revision 1.8  2007/07/03 15:05:01  ljoshi
 *    Have the definition only when the maco is on.
 *
 *    Revision 1.7  2007/02/13 06:41:31  ljoshi
 *    Initial CVS Version
 *
 *
******************************************************************************/
