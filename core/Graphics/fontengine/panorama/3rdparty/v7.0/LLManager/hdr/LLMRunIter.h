/*
 * LLMRunIter.h
 * $Header: /home/archive/Panorama/layout/LLManager/hdr/LLMRunIter.h,v 1.66 2011/09/14 05:51:56 mgupta Exp $
 * Font Fusion Copyright (c) 1989-2010 all rights reserved by Bitstream Inc.
 * http://www.bitstream.com/
 * http://www.typesolutions.com/
 * Author: Ritesh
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

#ifndef __LLM_RUNITERATOR_HEADER__
#define __LLM_RUNITERATOR_HEADER__

/* The common FF files */
#ifndef LLM_LLCONFIG_HEADER
#include "LLConfig.h"
#else
#include LLM_LLCONFIG_HEADER
#endif /* LLM_LLCONFIG_HEADER */
#include FF_DTYPES_HEADER
#include FF_T2K_HEADER
#include FF_TT_PRVT_HEADER

#include LLM_LLMANAGERPRVT_HEADER
#include LLM_SHAPING_HEADER
#include LLM_LLMTYPES_HEADER

#ifdef ENABLE_LLE_RUNITER
#define LLM_GET_HAS_EXTENDER(_runNode)			((_runNode)->data.flag1 &  0x04)

class LLManager;

/* #define ENABLE_UNISET_AT_PRIORITY */

#ifdef ENABLE_LLM_UNISET
/**
 * The LLMUnisetProperties structure used to get the properties of the uniset in the
 * current run, pointed by the LLMRunIter.
 */
typedef struct
{

	/**
     * The relative offset from the current run.
	 */
    uint16 unicodeOffset;

	/**
	 * The number of Unicode which comprise the current cluster
	 */
	uint16 numUnicodes;

   /**
	* The number of output Glyphs which comprise the current cluster
	*/
	uint16 numGlyphs;

	/**
	 * The advance width of the current cluster
	 */
	uint16 width;

	/**
	 * The Unicode values of the current cluster, sequenced as per the user input
	 */
	LLMUnicode uniArray[LLM_MAX_UNI_SET];

    /**
	 * The glyph ID values of the current cluster, sequenced as they appear in the
	 * output
	 */
	LLMGid gidArray[LLM_MAX_GID_SET];

}LLMUnisetProperties;

#endif /* ENABLE_LLM_UNISET */

/**
 * Structure for the current uniset of syllable metrics.
 */
typedef struct
{
	/**
	 * The absolute starting x of the cluster
	 */
	uint16 x;

	/**
	 * The total width of the syllable or uniset.
	 */
	uint16 width;

	/**
	 * The total height of the cluster.
	 */
	uint16 height;

	/**
	 * The absolute starting y of the cluster.
	 */
	uint16 y;

}LLMSyllableMetrics;

#ifdef ENABLE_LLM_UNISET
typedef LLMSyllableMetrics LLMUnisetMetrics;
#endif /* ENABLE_LLM_UNISET */

/**
 * The LLMSyllableProperties structure used to get the properties of the uniset in the
 * current run, pointed by the LLMRunIter.
 */
typedef struct
{

	/**
     * The relative offset from the current run.
	 */
    uint16 unicodeOffset;

	/**
	 * The number of Unicode which comprise the current syllable
	 */
	uint16 numUnicodes;

   /**
	* The number of output Glyphs which comprise the current syllable
	*/
	uint16 numGlyphs;

	/**
	 * The advance width of the current syllable
	 */
	uint16 width;

	/**
	 * The Unicode values of the current syllable, sequenced as per the user input
	 */
	LLMUnicode uniArray[LLM_MAX_UNI_SET];

    /**
	 * The glyph ID values of the current syllable, sequenced as they appear in the
	 * output
	 */
	LLMGid gidArray[LLM_MAX_GID_SET];

}LLMSyllableProperties;


/**
 * The line properties structure.
 */
typedef struct
{
	/**
	 * Left x coordinate in pixels.
	 */
	uint16 x;

    /**
	 * Ascent of the line in pixels with respect to the baseLineY coordinate.
	 */
	uint16 y;

	/**
	 * The baseline 'y' coordinate of the line on which the characters are rendered.
	 */
	uint32 baseLineY;

	/**
	 * Total width of the line in pixels.
	 */
	uint16 width;

	/**
	 * Total height of the line in pixels.
	 */
	uint16 height;

	/**
	 * Index of the line relative to the current paragraph.
	 */
	uint16 index;

}LLMLineProperties;

#ifdef ENABLE_EXTRA_RUN_PROPS
/**
 * The extra run properties which may be needed by the advanced editor or UI systems.
 */
typedef struct
{
#ifdef ENABLE_INTERCHAR_SPACING
	/**
	 * The spacing between the characters.
	 */
	InterCharSpaceType interCharSpace;
#endif /* ENABLE_INTERCHAR_SPACING */
	/**
	 * The amount by which the glyph should be shifted in reference to baseY line.
	 */
	int16 deltaY;
#ifdef ENABLE_ANCHOR_RUN
	/**
	 * The amount by which the current run should be shifted.
	 */
	int16 deltaX;
#endif /* ENABLE_ANCHOR_RUN */

#ifdef ENABLE_LINE_COLOR
	/**
	 * The line color set for the different line styles that include
	 * underline, strikethrough, and overline.
	 */
	LLM_MEM_BUF_TYPE lineColorArray[3];
#endif /* ENABLE_LINE_COLOR */

#ifdef ENABLE_COLORBORDERS
	LLM_MEM_BUF_TYPE borderColor;
#endif /* ENABLE_COLORBORDERS */

#ifdef ENABLE_T2K_TV_EFFECTS
	LLM_MEM_BUF_TYPE shadowColor;
#endif /* ENABLE_T2K_TV_EFFECTS */

#ifdef ENABLE_RUN_LEVEL_ALPHA
	uint8 alphaFactor;
#endif /* ENABLE_RUN_LEVEL_ALPHA */
	/* More to come */
} LLMExtraRunProperties;

#endif /* ENABLE_EXTRA_RUN_PROPS */

/**
 * The run properties structure
 */
typedef struct
{
	/**
	 * Left x coordinate
	 */
	uint16 x;

	/**
	 * width of the run in pixels.
	 */
	uint16 width;

	/**
	 * height of the run in pixels.
	 */
	uint16 height;

	/**
	 * ascent of the run from baseline in pixels.
	 */
	int16 ascent;

	/**
	 * the font id of the run.
	 */
	uint16 fontID;

	/**
	 * point size of the run.
	 */
	LLM_FONTSIZE_TYPE size;

	/**
	 * the style vector of the run.
	 */
	uint16 style;

#ifndef LLM_NO_COLOR_LCD_FILTERS
	/**
	 * The foreground color applied to the run.
	 */
	LLM_MEM_BUF_TYPE foreColor;
	/**
	 * The background color applied to the run.
	 */
	LLM_MEM_BUF_TYPE backColor;
#endif /* LLM_NO_COLOR_LCD_FILTERS */

#ifdef LLM_NEED_SCRIPT
	/**
	 * The script ID of the run.
	 */
	uint16 script;
	/**
	 * The language ID of the run.
	 */
    uint16 lang;
#endif /* LLM_NEED_SCRIPT */
	/**
	 * The Unicode index of the point from where the run starts.
	 */
	uint32 startUnicodeIndex;
	/**
	 * The Unicode index of the point where the run ends.
	 */
	uint32 endUniCodeIndex;
#ifdef ENABLE_BIDIR
	/**
	 * A flag that specifies the orientation of the run.
	 */
	uint8 isRtoL;
#endif /* ENABLE_BIDIR */

#ifdef ENABLE_EXTRA_RUN_PROPS
	/**
	 * The LLMExtraRunProperties structure that provides
	 * additional run-specific properties required by advanced editors and embedded systems.
	 */
	LLMExtraRunProperties extraProps;
#endif /* ENABLE_EXTRA_RUN_PROPS */

#ifdef ENABLE_RUN_ANTIALIASED
	/**
	 * The aliasing mode set by the user.
	 */
	uint8 aliasingMode;
#endif /* ENABLE_RUN_ANTIALIASED */

#ifdef ENABLE_CUSTOMRUN
	/**
	 * The image object type set by the user. By default,
	 * the value is set as 0, a value 1 indicates a Floating object type,
	 * and a value 2 indicates a Unicode-mapped object type.
	 */
	uint8 objType;
	/**
	 * The image index set by the user while specifying the Unicode-to-image
	 * mapping or adding a floating object. This index value is returned at
	 * the time of custom callback.
	 */
	uint16 imageIndex;
#endif /* ENABLE_CUSTOMRUN */

#ifdef ENABLE_RUN_LEVEL_OTF
	/**
	 * Keeps the pointer to the structure containing GSUB/GPOS feautures applied on the Run.
	 */
	const RunOTFFeatures* gsubposPtr;
#endif /* ENABLE_RUN_LEVEL_OTF */
}LLMRunProperties;

#ifdef ENABLE_PARAGRAPH_SPECIFIC_PROPERTIES
	/**
	 * Provides the paragraph-specific properties that can be set for the current paragraph/record in focus.
	 */
typedef struct
{
	/**
	 * Alignment of the paragraph.
	 */
	LLMLineAlignment alignment;

	/**
	 * Indent values of the paragraph.
	 */
	uint16 leftIndent;
	uint16 rightIndent;
	uint16 firstLineIndent;

#ifdef ENABLE_LINEGAP
	/**
	 * Linegap values of the paragraph.
	 */
	uint16 lineGap;
	uint16 beforeGap;
	uint16 afterGap;
#endif /* ENABLE_LINEGAP */

#ifdef ENABLE_TABSTOP
	/**
	 * Tabstop values of the paragraph.
	 */
	const LLMTabstop * tabstopArray;
	uint16 tabstopArrayLength;
#endif /* ENABLE_TABSTOP */

}LLMRecordProperties;
#endif /* ENABLE_PARAGRAPH_SPECIFIC_PROPERTIES */

/**
 * Helper iterator class to iterate between the data structures for paragraphs, lines and runs and provides various
 * set of APIs to return the metrics and the properties.
 */
class LLMRunIter
{

private:

	RunListNode *currRun;		/* Points at the current run */
	LineRecListNode *currPara;	/* Points to currentPara to which the current run belongs */
	LineListNode *currLine;		/* Points to currents line to which current run belongs */
	UniListNode *currUnode;		/* Points to the current run */
	int currRunIndex;			/* Index of current run in the whole run list */
	uint16 numRuns;				/* Total number of runs */
	LLManager *ffManager;		/* Points to the manager class */

	const uint8 * uniData;


	void runIterCtor( LLManager *ffManager ); /* Initializes runIterator to default values */
	void updateIterVal( RunListNode *oldRun, RunListNode *newRun );


public:

	/**
	 * Iterator method to move to the next run in the input string.
	 *
	 * @return Returns 1 if there is a next run after the current one and moved to the
	 *         next run in the list. Returns 0 if there are no runs in the list.
     *
	 * @see prev,
	 *      reset
     *
     * @note Please note that a run can cross the line and paragraph boundaries.
	 *         The value of the same can be retrieved by other APIs.
	 */
	int next( );

	/**
	 * Iterator method to move to the previous run in the input string.
	 *
	 * @return Returns 1 if there is a previous run after the current one and moved to the
	 *         previous run in the list. Returns 0 if there are no runs in the list.
     *
	 * @see next,
	 *      reset
     *
     * @note Please note that a run can cross the line and paragraph boundaries.
	 *         The value of the same can be retrieved by other APIs.
	 */
	int prev( );

	/**
	 * Iterator method to move to the next line in the input string.
	 *
	 * @return Returns 1 if there exists a next line after the current line and moves to the
	 *         next line in the list. Returns 0 if there are no lines in the list.
     *
	 * @see prevLine
     *
     * @note Please note that a line can cross the paragraph boundaries;
     *         these values can be retrieved using other iterator methods.
	 *
	 * @note Once this method is called, the record that contains this line
	 * 		 will be set as the current record, current run will be set as
	 * 		 the start run of the current line, and current uNode will be set
	 * 		 to start uNode of current run.
	 */
	int nextLine();

	/**
	 * Iterator method to move to the previous line in the input string.
	 *
	 * @return Returns 1 if there exists a previous line before the current
	 *         line and moves to the previous line in the list. Returns 0 if
	 *         there are no lines in the list.
     *
	 * @see nextLine
     *
     * @note Please note that a line can cross the paragraph boundaries;
     *         these values can be retrieved using other iterator methods.
	 *
	 * @note  Once this method is called, the record that contains this line
	 *        will be set as the current record, current run will be set as
	 *        the start run of the current line, and current uNode will be set
	 *        to start uNode of current run.
	 */
	int prevLine();
	
	/**
	 * Iterator method to move to the next record in the input string.
	 *
	 * @return Returns 1 if there exists a record after the current record
	 * 	     and moves to the next record in the list. Else, returns 0 if
	 * 	     there are no record in the list.
     *
	 * @see prevRecord
     *
	 * @note Once this method is called, the current line will be set as the first
	 * 	     line of the new record, current run will be set as the start run of
	 * 	     the current line, and current uNode will be set to start uNode of current run.
	 */
	int nextRec();

	/**
	 * Iterator method to move to the previous record in the input string.
	 *
	 * @return Returns 1 if there exists a record prior to the current record
	 * 	     and moves to the previous record in the list. Returns 0 if there
	 * 	     are no records in the list.
     *
	 * @see nextRecord
     *
	 * @note Once this method is called, the current line will be set as the first
	 * 	     line of the new record, current run will be set as the start run of
	 * 	     the current line, and current uNode will be set to start uNode of current run.
	 */
	int prevRec();

	/**
	 * Resets the iterator to the first run in the input string. This method should be called if the 
	 * LLManager::layoutString/LLManager::measureString of LLManager is called with new string. 
	 *
	 * @see next,
	 *      prev
	 */
	inline void reset( )
	{
		runIterCtor( this->ffManager );
	}/* end method reset */

#ifdef ENABLE_DYNAMIC_RUNCHANGE

	/**
	 * Deletes the current Unicode.
	 *
	 * @returns 0 when no node is deleted <br>
	 *          1 when node is deleted <br>
	 *			2 when node is deleted and paragraphs are merged
	 *
	 * @see joinLine,
	 *      addUnicode
	 */
	int deleteCurUnicode();

	/**
	 * Inserts the Unicode passed to the string. Position of addition depends on the value
	 * of the flag.
	 *
	 * @param unicode - the character to be added.
	 *
	 * @param flag - decides the position of the Unicode to be added.
	 *		  0 - Unicode to be added after the current Unicode pointed.
	 *        1 - Unicode to be added before the current Unicode pointed.
	 *        2 - Unicode to be replaced with the current Unicode pointed.
	 *
	 * @return none
	 *
	 * @see deleteCurUnicode,
	 *      joinLine
	 */
	void addUnicode(uint16 unicode, int flag = 0);

	/**
	 * Joins the current and the next paragraph. The attributes of the current
	 * run/line/paragraph are updated accordingly.
	 *
	 * @returns 0 or 1 depicting the change status after he call.
	 *
	 * @see deleteCurUnicode,
	 *      addUnicode
	 */
	int joinLine();

	/**
	 * Sets the font point size of the current run.
	 *
	 * @param size - the desired point size.
	 */
	void setSize(LLM_FONTSIZE_TYPE size);


	/**
	 * Sets the font of the current run.
	 *
	 * @param fontID - id of the desired font of the current run.
	 */
	void setFont(int fontID);


	/**
	 * Sets the style size of the current run.
	 *
	 * @param styleVector - the desired style vector of the current run.
	 */
	void setStyleVector(int styleVector);

#ifndef LLM_NO_COLOR_LCD_FILTERS

	/**
	 * Sets the forecolor of the current run.
	 *
	 * @param foreR - The Red Component
     * @param foreG - The Green Component
     * @param foreB - The Blue Component
	 */

	void setForeColor(uint8 foreR, uint8 foreG, uint8 foreB);

	/**
	 * Sets the backcolor of the current run.
	 *
	 * @param backR - The Red Component
     * @param backG - The Green Component
     * @param backB - The Blue Component
	 */

	void setBackColor(uint8 backR, uint8 backG, uint8 backB);

#endif /* LLM_NO_COLOR_LCD_FILTERS */

#ifdef ENABLE_OTF
	int setLanguage(LLMLangName lanName);
#endif /* ENABLE_OTF */
	/**
	 * Sets the properties of the current run.
	 *
	 * @param size - the desired point size.
	 *
         * @param fontID - id of the desired font of the current run.
	 *
	 * @param styleVector - the desired style vector of the current run.
	 *
	 * @param extraProps - refers to the LLMExtraRunProperties structure that lists the
	 * additional run-specific properties that are required by advanced editors or UI
	 * systems.
	 *
	 */
	void setProperty( LLM_FONTSIZE_TYPE size, int fontID, int styleVector
#ifdef ENABLE_EXTRA_RUN_PROPS
					  , LLMExtraRunProperties * extraProps = NULL
#endif /* ENABLE_EXTRA_RUN_PROPS */
					  );

#ifdef ENABLE_PARAGRAPH_SPECIFIC_PROPERTIES
	/**
     * Sets the properties of the current paragraph.
	 *
	 * @param recordProps - parameter pointing to the record property to be set for the paragraph in focus.
	 */
	void setRecordProperty(const LLMRecordProperties * recordProps);

	/**
     * Returns the properties of the current paragraph.
	 *
	 * @param recordProps - Parameter to store the current record property of the paragraph in focus.
	 *
	 * @return 1 if successful else 0
	 */
	int getRecordProperty(LLMRecordProperties * recordProps) const;


	/**
	 * Sets the indents of the current paragraph.
	 *
	 * @param leftIndent - the left indent value.
	 * @param rightIndent - the right indent value.
	 * @param firstLineIndent - the indent of the first line of the record.
	 */
	void setRecordIndents(uint16 leftIndent, uint16 rightIndent, uint16 firstLineIndent = 0xFFFF);


	/**
	 * Returns the indents of the current paragraph.
	 *
	 * @param leftIndent - pointer to unsigned short to store the left indent value.
	 * @param rightIndent - pointer to unsigned short to store the right indent value.
	 * @param firstLineIndent - pointer to unsigned short to store the first line indent value.
	 */
	int getRecordIndents(uint16 *leftIndent, uint16 *rightIndent,uint16 *firstLineIndent) const;

#ifdef ENABLE_TABSTOP
	/**
	 * Sets the tabstops for the current paragraph in focus.
	 *
	 * @param array - The array of LLMTabstop data type. Please note that the array should be sorted
	 *                increasingly in terms of value member of LLMTabstop.
	 * @param length - Length of the array.
	 */
	void setRecordTabstop(const LLMTabstop * array, uint32 length);

	/**
	 * Returns the tabstop property of the current paragraph in focus.
	 *
	 * @param arrayPtr - Parameter to store the current tabstopArray of the paragraph in focus.
	 * @param lengthPtr - Parameter to store the current length of tabstopArray of the paragraph
	 *                    in focus.
	 */
	void getRecordTabstop(LLMTabstop ** arrayPtr, uint32 * lengthPtr) const;
#endif /* ENABLE_TABSTOP */

#endif /* ENABLE_PARAGRAPH_SPECIFIC_PROPERTIES */
#endif /* ENABLE_DYNAMIC_RUNCHANGE */

	/**
	 * This method returns the relative Unicode offset from the current run, based
	 * on the relative X offset from the current Run. The relative offset can always
	 * be created from the starting X/Y coordinate of the current Run.
     *
     * @param xCoord - The relative x coordinate from the current Run
     *
     * @param trailing - This is a flag that indicates where the cursor should be
	 *        placed, before or after the character. This may be needed for the
	 *        end Unicode of a line. trailing stores 0 if the cursor is suggested to
	 *        be before the character, or 1 if it is suggested to be after the
	 *        character.
	 *
	 * @param bestFit	- Checks the offset position with respect to the given x-coordinate.
	 *        By default the value is set as 0.  For bestFit=1, if given x-coordinate is greater than one,
	 *        the method returns the index of the last glyph in the current line, else returns zero.
	 *        The <code>bestFit</code> parameter is used only in case of boundary conditions.
	 *
     * @return The Unicode offset from the start of the current Run. Returns -1 if
	 *        the xCoord is negative or lies beyond the run extent.
	 *
	 * @see getXFromUniIndex
	 */
	int32 getUniIndexFromX( int32 xCoord, uint16 *trailing ,uint8 bestFit = 0);


	/**
	 * This method returns the relative X offset from the start of the run for the
	 * Unicode index passed.
     *
     * @return the x offset of the Unicode from the start of the run. It will
	 *         return -1 if the Unicode index is invalid or beyond the range of the
	 *         current run.
     *
     * @param uniIndex - The relative Unicode offset from the start of the run
	 *
	 * @see getUniIndexFromX
	 */
	int32 getXFromUniIndex( int32 uniIndex );


	/**
	 * Returns the current absolute paragraph index in which the current run resides.
	 *
	 * @return The current absolute paragraph index.
	 */
	int getParaIndex() const
	{
		return (int)this->currPara->data.index;
	}/* end method getParaIndex */

	/**
	 * Returns the current relative line index (from the current paragraph) in which the
	 * current run resides.
	 *
	 * @return The current line index.
	 */
	int getLineIndex() const
	{
			return (int)this->currLine->data.index;
	}/* end method getLineIndex */

	/**
	 * Returns the script of the current run in focus.
	 *
	 * @return The LLMScriptName enum for the current run.
	 *
	 * @see LLMScriptName
	 */
#ifdef LLM_NEED_SCRIPT
	inline LLMScriptName getScriptName( ) const
	{
		return (LLMScriptName)RUN_DATA(this->currRun).script;
	}/* end method getScriptName */
#endif /* LLM_NEED_SCRIPT */

	/**
	 * Returns the current absolute x coordinate of the run in focus.
	 *
	 * @return the x coordinate.
	 *
	 * @see getY
	 */
	inline int getX() const
	{
		return this->currLine->data.x + this->currRun->data.x;
	}/* end method getX */


	/**
	 * Returns the current absolute y coordinate of the run in focus.
	 *
	 * @return the y coordinate.
	 *
	 * @see getX
	 */
	inline int getY() const
	{
		return (int)this->currLine->data.baseY  - (int)this->currRun->data.ascent;
	}/* end method getY */


	/**
	 * Returns the width in pixels of the run in focus.
	 *
	 * @return the width in pixels.
	 *
	 * @see getHeight
	 */
	inline int getWidth() const
	{
		return currRun->data.width;
	}/* end method getWidth */

	/**
	 * Returns the height in pixels of the run in focus.
	 *
	 * @return the height in pixels.
	 *
	 * @see getWidth
	 */
	int getHeight() const
	{
		return (int)this->currRun->data.height;
	}/* end method getHeight */


	/**
	 * Returns the offset of the first Unicode of the run in focus relative to the
	 * current paragraph.
	 *
	 * @return the offset of the first Unicode of the run.
	 *
	 */
	int getStartUniOffset() const
	{
		return (int)( this->currRun->data.uStart->data.index );
	}/* end method getStartUniOffset */

	/**
	 * Returns the number of Unicode characters in the run in focus.
	 *
	 * @return the number of Unicode characters.
	 *
	 * @see getNumGlyphs
	 */
	int getNumChars( ) const
	{
		if(this->currRun->data.gStart != NULL)
		{
			return (int)(this->currRun->data.uEnd->data.index - this->currRun->data.uStart->data.index + 1);
		}/* end else if */

		return 0;

	}/* end method getNumChars */


	/**
	 * Returns the number of glyphs in the run in focus.
	 *
	 * @return the number of glyphs.
	 *
	 * @see getNumChars
	 */
	int getNumGlyphs( ) const;


	/**
	 * Returns the properties of the line on which the current run in focus resides.
	 *
	 * @param lineProp - pointer to LLMLineProperties which stores the current line
	 *        properties.
	 *
	 * @see LLMLineProperties,
	 *      getRunProperties
	 */
	void getLineProperties ( LLMLineProperties *lineProp ) const;


	/**
	 * Returns the properties of the line on which the current run in focus resides.
	 *
	 * @param runProp - pointer to LLMLineProperties which stores the current run
	 *        properties.
	 *
	 * @see LLMLineProperties,
	 *      getRunProperties
	 */
	void getRunProperties ( LLMRunProperties *runProp ) const;


	/**
	 * Renders the current run in focus.
	 */
	void render();

    /* Syllable APIs */
    /**
     * This method can be used to get the mapping and other properties of the next
	 * syllable, and get that in focus for the current run object.
	 *
	 *
     * @return 1 if the next syllable in the current run is available; else it
	 * returns 0.
	 *
	 * @see getPrevSyllable,
	 *      LLMSyllableProperties
	 */
	uint16 getNextSyllable();

	/**
	 * This method can be used to get the mapping and other properties of the
	 * previous syllable, and get that in focus for the current run object.
	 *
	 *
	 * @return 1 if the previous syllable in the current run is available; else it
	 * returns 0.
	 *
	 * @see getNextSyllable,
	 *      LLMSyllableProperties
	 */
	uint16 getPrevSyllable();

	/**
	 * This method can be used to get the mapping and other properties of the current
	 * syllable in focus in the current run object. There is no change from the current
	 * syllable focus.
     *
     * @param props - The LLMSyllableProperties address sent by the user to get the
	 *        current syllable properties
	 *
     * @return 1 if the current syllable if valid; else it returns 0.
	 *
	 * @see getNextSyllable,
	 *      getPrevSyllable,
	 *      LLMSyllableProperties
	 */
	uint16 getCurSyllableProperties ( LLMSyllableProperties *props ); /* ManyToMany */


	/**
	 * Method to return the metrics of the syllable in focus.
	 *
     * @param syllableInfo - The metrics of the current syllable in focus.
	 *
     * @return: 1
     *
	 * @see LLMSyllableMetrics
     */
	uint16 getCurSyllableMetrics( LLMSyllableMetrics *syllableInfo ) const;   /* ManyToMany */

	/**
	 * Changes the syllable in focus to the Nth one.
	 *
	 * @param N - the index of the syllable starting from the current run to which the
	 *        focus needs to be changed.
	 */
	int gotoSyllable( int32 N );

	/**
	 * Method to return the number of syllable in the current run in focus.
	 *
	 * @return The number of syllable in the current run in focus.
	 */
	int getNumSyllable() const;

	/**
	 * Renders the current syllable in focus.
	 */
	void renderCurSyllable( );

	/**
	 * Method to check whether the current node is the first node of the
	 * current run.
	 *
	 * @return -1 if the line is empty; else return 1 if the current node is
	 * the first node of the current run; else return 0.
	 */
	int isFirstNode() const;

	/**
	 * Method to check whether the current node is the last node of the
	 * current run.
	 *
	 * @return -1 if the line is empty; else return 1 if the current node is
	 * the last node of the current run; else return 0.
	 */
	int isLastNode() const;

/* @cond */
#ifndef ENABLE_LLM_UNISET
/* @endcond */
	/**
	 * Method to check whether we are part of first syllable of the current run.
	 *
	 * @return -1 if the line is empty; else return 1 if the current node is the
	 * part of first syllable of the current run; else return 0.
	 */
	int isFirstSyllable() const;

	/**
	 * Method to check whether we are part of last syllable of the current run.
	 *
	 * @return -1 if the line is empty; else return 1 if the current node is the
	 * part of last syllable of the current run; else return 0.
	 */
	int isLastSyllable() const;

/* @cond */
#endif /* ENABLE_LLM_UNISET */
/* @endcond */

	/**
	 * Method to check whether the current run is the first run of the current line.
	 *
	 * @return 1 if the current run is the first run of the current line;
	 * else return 0.
	 */
	int isFirstRun() const;

	/**
	 * Method to check whether the current run is the last run of the current line.
	 *
	 * @return 1 if the current run is the last run of the current line;
	 * else return 0.
	 */
	int isLastRun() const;

	/**
	 * Method to check whether the current line is the first line of the current
	 * record.
	 *
	 * @return true if the current line is the first line of the current record;
	 * else return 0.
	 */
	int isFirstLine() const;

	/**
	 * Method to check whether the current line is the last line of the current
	 * record.
	 *
	 * @return true if the current line is the last line of the current record;
	 * else return 0.
	 */
	int isLastLine() const;

	/**
	 * Method to check whether the current record is the first record of the
	 * whole text.
	 *
	 * @return 1 if the current record is the first record of the whole text; else
	 * return 0.
	 */
	int isFirstRecord() const;

	/**
	 * Method to check whether the current record is the last record of the
	 * whole text.
	 *
	 * @return 1 if the current record is the last record of the whole text; else
	 * return 0.
	 */
	int isLastRecord() const;

#ifdef ENABLE_LLM_UNISET
	/* Uniset APIs */

    /**
     * This method can be used to move to the next Uniset, and get that in focus for the
     * current run object.
	 *
     * @return 1 if the next Uniset in the current run is available; else it
	 * returns 0.
     *
	 *
	 * @see getPrevUniset,
	 *      LLMUnisetProperties
	 */
	uint16 getNextUniset();

	/**
     * This method can be used to move to the previous Uniset, and get that in focus for the
     * current run object.
	 *
	 * @return 1 if the previous Uniset in the current run is available; else it
	 * returns 0.
	 *
	 * @see getNextUniset,
	 *      LLMUnisetProperties
	 */
	uint16 getPrevUniset();

	/**
	 * This method can be used to get the mapping and other properties of the current
	 * Uniset in focus in the current run object. There is no change from the current
	 * Uniset focus.
     *
     * @param uniInfo - The LLMUnisetProperties address sent by the user to get the
	 *        current Uniset properties
	 *
     * @return 1 if the current Uniset if valid; else it returns 0.
	 *
	 * @see getNextUniset,
	 *      getPrevUniset,
	 *      LLMUnisetProperties
	 */
	uint16 getCurUnisetProperties ( LLMUnisetProperties *uniInfo ) const;

	/**
	 * Method to return the metrics of the Uniset in focus.
	 *
     * @param unisetMetrics - The metrics of the current Uniset in focus.
	 *
     * @return: 1
     *
	 * @see LLMUnisetMetrics
     */
	uint16 getCurUnisetMetrics( LLMUnisetMetrics *unisetMetrics ) const;

	/**
	 * Changes the Uniset in focus to the Nth one.
	 *
	 * @param N - the index of the Uniset starting from the current run to which the
	 *        focus needs to be changed.
	 */
	int gotoUniset( int32 N );

	/**
	 * Method to return the number of Uniset in the current run in focus.
	 *
	 * @return The number of Uniset in the current run in focus.
	 */
	int getNumUniset() const;

	/**
	 * Renders the current Uniset in focus.
	 */
	void renderCurrUniset( );

#endif /* ENABLE_LLM_UNISET */

#ifdef ENABLE_DYNAMIC_RUNCHANGE
	/**
	 * Breaks the run into two parts.
	 *
	 * @param isBefore - used to specify whether the run should be break before or after the
	 *                    uninode.
	 * @return 1 if run is actually broken else 0.
	 */
	int breakRun(int isBefore);

	/**
	 * Breaks the current record/paragraph into two parts from the current uniNode given.
	 * Before the breakRec, new line character sequence should be inserted.
	 *
	 */
	void breakRec();
#endif /* ENABLE_DYNAMIC_RUNCHANGE */

	/**
	 * Initializes the current RunIterator according to Unicode index.
	 *
	 * @param unicodeIndex - Need to initialize the RunIter according to this Unicode. Must be a positive value.
	 * @param runNode - Please pass NULL for the same, used for internal computation.
	 * @param uniNode - Please pass NULL for the same, used for internal computation.
	 * @return 0 if Unicode index is out of range.
	 * @return 1 if Unicode index is found and RunIter state has been changed.
	 * @return 2 if desired unicodeIndex is a line break sequence
	 */
	int setRunIterByUnicodeIndex(int32 unicodeIndex, RunListNode ** runNode = NULL, UniListNode ** uniNode = NULL);

#ifdef ENABLE_DYNAMIC_RUNCHANGE
	/**
	 * Adds the String given as input to the current text, at the specified position.
	 * The text is assumed to be encoded in the current input format.
	 *
	 * @param str - String to be added.
	 * @param isBefore - used to specify whether the run should be break before or after the
	 *                    uninode.
	 */
	void addString(uint8 * str, int isBefore);

	/**
	* Deletes the specified text from the start Unicode index to the end Unicode index given as parameter.
	*
	* @param uniStart - start Unicode index.
	* @param uniEnd   - end Unicode index.
	*/
	void deleteString(int uniStart,int uniEnd);

#ifdef ENABLE_EXTRA_RUN_PROPS
#ifdef ENABLE_LINES_STYLES
	/**
	 * The setLineStyle() method sets the line style for underline, strikethrough and overline.
	 *
	 * @param lineType - the LLMLineType enumeration that is required to set the
	 * line type either to underline, strikethrough, or overline.
	 *
	 * @param lineStyle - the LLMLineStyle enumeration that specifies the underline style,
	 * that is single line, double, or dotted.
	 *
	 * @see getLineStyle
	 */
	void setLineStyle(LLMLineType lineType, LLMLineStyle lineStyle);

	/**
	 * The getLineStyle() method retrieves the line style set for a specific line.
	 *
	 * @param lineType - the LLMLineType enumeration that is required to set the
	 * line type either to underline, strikethrough, or overline.
	 *
	 * @return LLMLineStyle enum value
	 *
	 * @see getLineStyle
	 */
	LLMLineStyle getLineStyle(LLMLineType lineType);
#endif /* ENABLE_LINES_STYLES */

#ifdef ENABLE_ANCHOR_RUN
	/**
	 * Method used to anchor the current run, i.e.; to reposition/shift the run by the specified amount.
	 *
	 * @param x - value through with run should be shifted
	 *
	 */
	void anchorRun(int16 x);

	/**
	 * This method updates the lineNodes baseY for the current record, this function should
	 * be used only once after anchorRun method is used to position the run Nodes in the record.
	 *
	 * @see anchorRun
	 */
	void updateRecord();
#endif /* ENABLE_ANCHOR_RUN */
#endif /* ENABLE_EXTRA_RUN_PROPS */

#ifdef ENABLE_FLOATING_OBJECT
	/**
	 * This method inserts a blank run of given height, width at the current position.
	 *
	 * @param  width   -	width of the new run to be inserted.
	 * @param  height -	height of the new run to be inserted.
	 * @param  beforeFlag - Specifies where the run should be placed with respect to the current position.
	 * @param  fltImgIndex - The index of the image or graphic object to be inserted at
	 * 						 the specified position. This index value will be returned at the time of callback.
	 *
	 * @note Height and Width gained can affect the current line properties, such as ascent, height, and width.
	 */
	void insertRun(uint16 width,uint16 height,uint8 beforeFlag,uint16 fltImgIndex);
#endif /* ENABLE_FLOATING_OBJECT */

#ifdef ENABLE_CUSTOMRUN
	/**
	 * This method is used to check if the current run contains floating object image or Unicode mapped object type.
	 *
	 * @return	0	-	If normal run is present.
	 *			1	-	If image is of the Floating object type.
	 *			2	-	If image is of Unicode mapped object type.
	 */
	uint8 getRunType();
#endif /* ENABLE_CUSTOMRUN */

#if (defined ENABLE_EXTRA_RUN_PROPS) && (defined ENABLE_LINE_COLOR)
	/**
	 * Method to set the line color for underline, overline and strikethrough
	 *
	 * @param lineType - the <code>LLMLineType</code> enumeration required to set the line type either
	 *					 to underline, strikethrough, or overline.
	 * @param red      - red color component.
	 * @param green    - green color component.
	 * @param blue     - blue color component.
	 */
	void setLineColor(LLMLineType lineType, uint8 red, uint8 green, uint8 blue);
#endif /* (defined ENABLE_EXTRA_RUN_PROPS) && (defined ENABLE_LINE_COLOR) */

#ifdef ENABLE_RUN_ANTIALIASED
#ifndef LLM_COLOR_FORMAT_MONO
	/**
	 * Method to set the aliasMode for run. Changing the aliasing mode is a processor intensive task
	 * and adds to the performance cost of the rendering engine.
	 *
	 * @param aliasMode - any value from LLMAlias structure.
	 */
	void setAliasingMode(LLMAlias aliasMode);
#endif /* LLM_COLOR_FORMAT_MONO */
#endif /* ENABLE_RUN_ANTIALIASED */

#endif /* ENABLE_DYNAMIC_RUNCHANGE */

	/**
	 * Method helps to jump between words, i.e.; from the current position this method will set the RunIter to
	 * the start or end of the current or next word. While navigating between words, run/line/record can also change.
	 *
	 * @param posFlag - The value the engine calculates to position the cursor after the API is called;
	 *                  the client is responsible to position the cursor at the calculated value.
	 *                  The values,
	 *				  - posFlag = 1, indicate that the caret is positioned after the current glyph.
	 *				  - posFlag = 0, indicate that the caret is positioned before the current glyph.
	 */
	void getNextWord(uint8 * posFlag);

	/**
	 * Method helps to jump between words, i.e.; from the current position this method will set the RunIter to
	 * the start or end of the current or previous word. While navigating between words, run/line/record can also change.
	 *
	 * @param posFlag - The value the engine calculates to position the cursor after the API is called;
	 *                  the client is responsible to position the cursor at the calculated value.
	 *                  The values,
	 *				  - posFlag = 1, indicate that the caret is positioned after the current glyph.
	 *				  - posFlag = 0, indicate that the caret is positioned before the current glyph.
	 */
	void getPrevWord(uint8 * posFlag);

	/**
	 * Method helps to get the word start index and word end index with respect to the current index.
	 *
	 * @param startIndex - Panorama will fill this value with the start index of the Unicode in the current word.
	 * @param endIndex   - Panorama will fill this value with the end index of the Unicode in the current word.
	 * @param checkSpace - This variable controls the inclusion of space in word while calculating word boundary,
	 *                     some editors include space while setting the word boundry.By default its zero (0).
	 */
	void getWordStartEnd(uint32 * startIndex, uint32 * endIndex, uint8 checkSpace = 0);

#ifdef ENABLE_RUN_LEVEL_OTF
	/**
	 * Method simply sets the GSUB/GPOS features as specified by the user for the Run.
	 *
	 * @param gsubFeatures   - Structure containing the script, lang and feature indices selected by the user for GSUB.
	 * @param gposFeatures   - Structure containing the script, lang and feature indices selected by the user for GPOS.
	 */
	void setOTFFeatures(GSUBPOSFeatures * gsubFeatures, GSUBPOSFeatures *gposFeatures);

#endif /* ENABLE_RUN_LEVEL_OTF */

#if (defined ENABLE_EXTRA_RUN_PROPS) && (defined ENABLE_RUN_LEVEL_ALPHA)
	/*
	 * Method helps to set Alpha factor for particular run,  with this alpha variations can be obtained between runs.
	 *
	 * @param alphaFactor - Alpha factor which needs to be set/
	 */
	void setAlphaFactor(uint8 alphaFactor);
#endif /* ENABLE_EXTRA_RUN_PROPS */

private:
	friend class LLManager;

};

/* -----------------------------------------------------------------------------------
 *     *****    DO NOT MAKE ANY CHANGES BEYOND THIS.     *****
 *            All the definitions further are internal.
 * -----------------------------------------------------------------------------------
 */
#ifdef ENABLE_UNISET_AT_PRIORITY
	#ifndef ENABLE_LLM_UNISET
		#error COMPILE ERROR: For enabling ENABLE_UNISET_AT_PRIORITY, enable ENABLE_LLM_UNISET in LLMRunIter.h,
	#endif /* ENABLE_OTF */
#endif /* ENABLE_COMPLEX_SHAPING */

#endif /* ENABLE_LLE_RUNITER */

#endif /* __LLM_RUNITERATOR_HEADER__ */


/*********************** R E V I S I O N   H I S T O R Y **********************
 *
 *    $Header: /home/archive/Panorama/layout/LLManager/hdr/LLMRunIter.h,v 1.66 2011/09/14 05:51:56 mgupta Exp $
 *
 *    $Log: LLMRunIter.h,v $
 *    Revision 1.66  2011/09/14 05:51:56  mgupta
 *    Fixing Compiler warnings observed with -W -Wall options.
 *
 *    Revision 1.65  2011/05/06 10:24:46  ljoshi
 *    Fixes for the warning errors in doxygen
 *
 *    Revision 1.64  2010/12/16 09:04:51  manish
 *    Adding the support for enabling Run data cache.
 *
 *    Revision 1.63  2010/09/09 12:54:53  himanshu
 *    Adding alphaFactor, width factor in transformation and user filter for OEM.
 *
 *    Revision 1.62  2010/09/06 11:28:19  manish
 *    Adding support for Run Level OTF.
 *
 *    Revision 1.61  2010/08/19 11:45:02  asharma
 *    Fixing compile issues and warnings for different macro combinations.
 *
 *    Revision 1.60  2010/06/29 08:18:00  himanshu
 *    Fixing compile issues due to recent changes.
 *
 *    Revision 1.59  2010/03/25 12:02:15  himanshu
 *    Fixing macro related compile issue fix.
 *
 *    Revision 1.58  2010/02/23 12:04:42  himanshu
 *    Compiler warning and error fixes.
 *
 *    Revision 1.57  2009/07/10 12:34:44  ljoshi
 *    Changes in comments for 5.0 release.
 *
 *    Revision 1.56  2008/11/20 08:24:59  himanshu
 *    Adding new Word related API's
 *
 *    Revision 1.55  2008/11/12 08:53:56  ljoshi
 *    Warning fix and changes for fractional font size.
 *
 *    Revision 1.54  2008/11/10 14:32:12  ljoshi
 *    Adding Fractional Size support
 *
 *    Revision 1.53  2008/10/21 10:29:11  ljoshi
 *    Support for interchar space at milli level.
 *
 *    Revision 1.52  2008/10/01 09:05:22  himanshu
 *    Bug Fixing.
 *
 *    Revision 1.51  2008/09/10 07:37:06  himanshu
 *    Bug fixing.
 *
 *    Revision 1.50  2008/08/12 07:17:34  himanshu
 *    Bug fixing.
 *
 *    Revision 1.49  2008/07/23 12:05:06  himanshu
 *    Adding support for run based anti-aliasing, all code is in ENABLE_RUN_ANTIALIASED macro.
 *
 *    Revision 1.48  2008/07/08 11:03:20  himanshu
 *    Adding new API for nextLine,nextRec,prevLine and prevRec.
 *
 *    Revision 1.47  2008/07/08 08:07:00  ljoshi
 *    Updated document comment.
 *
 *    Revision 1.46  2008/07/04 07:10:08  himanshu
 *    Adding support for Line Color for RunIter class.
 *
 *    Revision 1.45  2008/07/03 09:03:13  himanshu
 *    Adding support for Unicode Image Mapping and Floating Objects.
 *
 *    Revision 1.44  2008/05/07 18:06:19  ljoshi
 *    Compile errors fixes.
 *
 *    Revision 1.43  2008/03/04 15:46:08  ljoshi
 *    Adding 32bit Unicode Support
 *
 *    Revision 1.42  2007/11/12 04:47:57  himanshu
 *    Making changes to Pano files according to the new Include system in FF.
 *
 *    Revision 1.41  2007/10/11 08:41:19  himanshu
 *    Adding support for anchor run, code under ENABLE_ANCHOR_RUN macro.
 *
 *    Revision 1.40  2007/09/13 09:18:14  ljoshi
 *    Adding support to make LLConfig.h file name configurable.
 *
 *    Revision 1.39  2007/09/13 06:40:10  ljoshi
 *    Adding support for configurable header names.
 *
 *    Revision 1.38  2007/08/27 11:24:25  ljoshi
 *    Added support for tabstop
 *
 *    Revision 1.37  2007/08/21 15:24:42  ljoshi
 *    Support for -ve interCharSpacing.
 *
 *    Revision 1.36  2007/08/09 14:24:51  ljoshi
 *    Garima: Correcting/Adding the comments.
 *
 *    Revision 1.35  2007/08/07 05:06:27  ljoshi
 *    Himanshu: changes for deleteString
 *
 *    Revision 1.34  2007/08/06 05:27:17  ljoshi
 *    Corrected the comment for y member of LLMLineProperties
 *
 *    Revision 1.33  2007/07/27 14:23:23  himanshu
 *    support for deltaY.
 *
 *    Revision 1.32  2007/07/19 04:36:00  ljoshi
 *    Lokesh/Himanshu: Adding support for dotted line
 *
 *    Revision 1.31  2007/07/18 10:03:52  ljoshi
 *    Adding support for run specific interchar space and correcting render syllable api.
 *
 *    Revision 1.30  2007/07/04 11:18:28  himanshu
 *    adding firstLineIndent to getRecordIndent function.
 *
 *    Revision 1.29  2007/07/04 06:53:47  ljoshi
 *    Adding the support for first line indent.
 *
 *    Revision 1.28  2007/06/29 10:10:23  ljoshi
 *    Himanshu: Changing addString to accept uint8*
 *
 *    Revision 1.27  2007/06/18 06:56:08  ljoshi
 *    Fixing compilation errors with different macro conbinations.
 *
 *    Revision 1.26  2007/06/17 17:51:37  himanshu
 *    Adding support for deleteString
 *
 *    Revision 1.25  2007/06/15 13:01:23  ljoshi
 *    Fixing deleteCurUninode and making read only methods
 *
 *    Revision 1.24  2007/06/13 07:19:17  himanshu
 *    Adding support fro string insertion.
 *
 *    Revision 1.23  2007/06/12 07:12:44  ljoshi
 *    Adding support for paragraph specifi indentation support.
 *
 *    Revision 1.22  2007/06/12 04:47:51  ljoshi
 *    Adding support for paragraph specific properties as indents, line gaps, alignment.
 *
 *    Revision 1.21  2007/06/06 10:07:49  ljoshi
 *    Comments fixes.
 *
 *    Revision 1.20  2007/06/05 15:49:00  himanshu
 *    Adding function to get paragraph properties.
 *
 *    Revision 1.19  2007/06/05 14:50:20  ljoshi
 *    Ritesh: Added Api setRunIterByUnicodeIndex which initialises the runiter according the unicode index of the input string.
 *
 *    Revision 1.18  2007/06/05 07:34:14  ljoshi
 *    Adding support for paragraph specific propeties.
 *
 *    Revision 1.17  2007/06/04 15:20:42  himanshu
 *    added breakRec method for inserting paragraphs
 *
 *    Revision 1.16  2007/05/08 05:28:20  ljoshi
 *    breakRun shld be in ENABLE_DYNAMIC_RUNCHANGE macro.
 *
 *    Revision 1.15  2007/05/03 14:27:31  ljoshi
 *    Ritesh: Added flag isRtoL in runproperties to get the orientation of run.
 *
 *    Revision 1.14  2007/04/23 05:55:07  himanshu
 *    Himanshu:- Implementation for break run.
 *
 *    Revision 1.13  2007/04/18 12:41:47  ljoshi
 *    Comments fixed.
 *
 *    Revision 1.12  2007/04/16 11:03:21  ljoshi
 *    Ritesh:Added new apis to check the first and last node, run, line and record
 *
 *    Revision 1.11  2007/03/27 14:14:40  ljoshi
 *    Ritesh: correction for getting numunicodes from the run plus documentation correction.
 *
 *    Revision 1.10  2007/02/23 12:11:30  ljoshi
 *    Adding the support for language selection.
 *
 *    Revision 1.9  2007/02/22 10:24:51  ljoshi
 *    Language also a property of the run.
 *
 *    Revision 1.8  2007/02/13 06:41:31  ljoshi
 *    Initial CVS Version
 *
 *
******************************************************************************/
