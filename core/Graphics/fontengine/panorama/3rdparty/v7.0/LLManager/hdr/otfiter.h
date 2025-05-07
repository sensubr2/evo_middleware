/*
 * otfiter.h
 * $Header: /home/archive/Panorama/layout/LLManager/hdr/otfiter.h,v 1.22 2010/08/19 11:45:02 asharma Exp $
 * Font Fusion Copyright (c) 1989-2004 all rights reserved by Bitstream Inc.
 * http://www.bitstream.com/
 * http://www.typesolutions.com/
 * Author: Lokesh Joshi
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


#ifndef __OTFITER_HEADER__
#define __OTFITER_HEADER__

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

/* These should work when OTF and LLE are there */
#ifdef ENABLE_LLE

#if (defined(ENABLE_MANUAL_OTF) && (defined(ENABLE_OTF_GSUB) || defined(ENABLE_OTF_GPOS))) || defined(ENABLE_LLM_EXTENSION)
/* Forward referencing */
class LLManager;
#endif /* (defined(ENABLE_MANUAL_OTF) && (defined(ENABLE_OTF_GSUB) || defined(ENABLE_OTF_GPOS))) || defined(ENABLE_LLM_EXTENSION) */

#ifdef ENABLE_MANUAL_OTF
#if defined(ENABLE_OTF_GSUB) || defined(ENABLE_OTF_GPOS)

/*
 * This file provides the API for iterators related to OTF.
 * ScriptIter is the simplest and efficient way to access the
 * scripts present in the current font.
 * LangIter is another simplest way to get the info about the languages
 * in the current font under script ID provided.
 * FeatureIter should be used by the client to get the details about the
 * features present in a particular language. Features can be marked so
 * as to apply them using the same iterator.
 */

/* Forward referencing */
class LangIter;
class FeatureIter;

/**
 * ScriptIter -
 * This Iterator is the only way to get the IDs for the Scripts in an OTF file.<br>
 * A Handle to this object can be obtained from the factory method of FFManager.
 * To set the script and the language, client needs to call the setScriptLang
 * API of FFManager with ID for Language and the Script.
 */
class ScriptIter {

public:

	/**
	 * Moves to the next element.
	 *
	 * @return Returns 1 if it is able to go further to the next element,
	 * i.e. not at the end, else returns zero.
	 */
	int next();


	/**
	 * Directly moves to the desired location, zero based indexing.
	 *
	 * @param index zero based index.
	 * @return non-zero if successful else zero.
	 */
	int moveTo(uint32 index);

#ifdef ENABLE_OTFTAGS_STRINGS
	/**
	 * Returns the name of the Script to which the iterator is currently pointing to.
	 * @return The name of the script.
	 */
	const char * getName() const;
#endif /* ENABLE_OTFTAGS_STRINGS */


	/**
	 * Returns the ID of the Script to which the iterator is pointing to.
	 *
	 * @return the ID of the script.
	 */
	LLMScriptName getID() const;


	/**
	 * Moves the iterator to initial position i.e. Zero.
	 *
	 * @return None
	 */
	void reverse();


	/**
	 * Factory method. Returns an handle to LangIter for the current Script to
	 * which the iterator is pointing to.
	 *
	 * @return The LangIter class for the current script.
	 */
	LangIter * getLangIter() const;


	/**
	 * Deletes the memory of handle to LangIter. <br>Remember that the
	 * LangIter should have been created from the same ScriptIter object.
	 *
	 * @param langIter - Handle to LangIter object.
	 * @return None
	 */
	void deleteLangIter(LangIter * langIter) const;

private:

	/*
	 * Private Members.
	 */
	int16 index;
	const ScriptList * scriptList;
	const FeatureList * featureList;
	/* We need this reference so as to get the iterator for default language
	 * I am treating the def lang as different */
	const gsubposClass * gSubpos;

	/* The Memory Manager. ScriptIter will share from FFManager and
	 * in turn will be shared by LangSysIter and the FeatureIter. Reason
	 * for not having own memory manager is to have very thin iterator
	 * which will take very less time to get created */
	tsiMemObject    *memObject;

	/**
	 * Constructor.
	 * should not be and cannot be created by external guy.
	 * Handle to object of ScriptIter can be obtained from gerScriptIter
	 * method of FFManager.
	 */
	void ScriptIterCtor(gsubposClass *, tsiMemObject * memObject);

	/**
	 * operator new
	 * @param size_t the size of the memory to be allocated
	 * @param tsiMemObject The memory manager handle.
	 * @returns The memory.
	 * The two argument new operator, which will allocate the memory
	 * from the tsiMemObject and not from the native memory.
	 */
    /* Removing this type of new operator. Doing the allocation and call of ctor manually */
	/* void * operator new (size_t, tsiMemObject *); */
	/* void operator delete (void *, tsiMemObject * ) {  }; */

	/**
	 * These are unimplemented, so that no user should call this
	 */
	void * operator new (size_t);
	void operator delete(void *);

	friend class LLManager;

};/* end class ScriptIter */


/**
 * LangIter -
 * This iterator can only be obtained from the factory method of ScriptIter. This
 * is the only method to get the ID for the languages. To set the language and the script
 * client should use the setScriptLang API of FFManager.
 */
class LangIter {

public:

	/**
	 * Moves to the next element.
	 *
	 * @return Returns 1 if its actually able to go further i.e. not at the
	 * end, else returns zero.
	 */
	int next();


	/**
	 * Directly moves to the desired location, zero based indexing.
	 *
	 * @param index Zero based index.
	 * @return non-zero if successful else zero.
	 */
	int moveTo(uint32 index);

#ifdef ENABLE_OTFTAGS_STRINGS
	/**
	 * Returns the name of the Language to which the iterator is currently
	 * pointing to.
	 * @return The name of the script.
	 */
	const char * getName() const;
#endif /* ENABLE_OTFTAGS_STRINGS */


	/**
	 * Returns the ID of the Language to which the iterator is pointing to.
	 *
	 * @return the ID of the script.
	 */
	LLMLangName getID() const;


	/**
	 * Moves the iterator to initial position i.e. Zero.
	 *
	 * @return None
	 */
	void reverse();


	/**
	 * Factory Method. Returns the object of FeatureIter of the current language
	 * to which the LangIter is pointing to.
	 * @return The FeatureIter class for the current script.
	 */
	FeatureIter * getFeatureIter() const;


	/**
	 * Factory Method. Returns the object of FeatureIter pointing to the DeafultFeature
	 * of the current language to which the LangIter is pointing to.
	 * @return The FeatureIter class for the current script.
	 */
	FeatureIter * getDefLangFeatureIter() const;


	/**
	 * Deletes the FeatureIter object created through the same instance of LangIter.<br>
	 * The object from which FeatureIter is created and through which it is deleted
	 * should be the same. This should be called so as to delete the DefaultFeatureIter also.
	 * @param featureIter - Handle to FeatureIter object to be deleted.
	 * @return None.
	 */
	void deleteFeatureIter(FeatureIter * featureIter) const;

private:

	/*
	 * Private members.
	 */
	int16 index;
	const ScriptTable * scriptTable;
	const FeatureList * featureList;
	/* The Memory Manager. LangIter will share from ScriptIter and
	 * in turn will be shared by the FeatureIter. */
	tsiMemObject    *memObject;

	/**
	 * Should not be and cannot be created by external guy. Handle to the
	 * LangIter can be obtained from getLangIter method of ScriptIter.
	 */
	void LangIterCtor (const ScriptTable *, const FeatureList *, tsiMemObject * );

	/**
	 * The two argument new operator, which will allocate the memory
	 * from the tsiMemObject and not from the native memory.
	 *
	 * @param size_t the size of the memory to be allocated
	 * @param tsiMemObject The memory manager handle.
	 * @returns The memory.
	 */
	/* void * operator new (size_t, tsiMemObject *); */
    /* void operator delete (void *, tsiMemObject * ) { }; */

	/**
	 * This is unimplemented, so that no user should call this. Handle to
	 * the instance of LangIter should be deleted by using deleteLangIter
	 * method of ScriptIter instance.
	 */
	void * operator new (size_t);
	void operator delete(void * mem);

	friend class ScriptIter;

};/* end class LangIter */
#endif /* ENABLE_OTF_GSUB || ENABLE_OTF_GPOS */

/**
 * FeatureIter -
 * This class can only be obtained from the Factory method of LangIter class.
 * <br>There are two methods to get the instance for the FeatureIter class,
 * one for the features for the default language system and other for the other
 * language listed in the LangSysRecord. If there is no Language other than
 * default there, then the iterator returned for normal languages will be NULL.
 * This class is also responsible to MARK a feature to be applied.
 */
class FeatureIter {

public:

	/**
	 * Moves to the next element.
	 *
	 * @return Returns 1 if it is able to go further i.e. not at the
	 * end, else returns zero.
	 */
	int next();

#ifdef ENABLE_OTFTAGS_STRINGS
	/**
	 * Returns the full name of the Feature to which the iterator is currently
	 * pointing to.
	 * @return The name of the script.
	 */
	const char * getName() const;
#endif /* ENABLE_OTFTAGS_STRINGS */

	/**
	 * Returns the ID of the feature to which the iterator is pointing to.
	 *
	 * @return the ID of the script.
	 */
	LLMFeatureName getID() const;

	/**
	 * This method fills the string with the tag, terminated by null, the
	 * string should be at least 5 bytes long. The memory for this string
	 * should be managed by the user. This method is provided for feature
	 * tags since the feature names are big to display.
	 *
	 * @param string Is filled with the tag name of the current feature.
	 */
	inline void getTagString(char * string)
	{
		/* get the tag string */
		GetStringFromTag (this->langSysRecord->featureRecords[this->index]->featureTag->tag, string);

	}/* end method getTagString */

	/**
	 * Moves the iterator to initial position i.e. Zero.
	 *
	 * @return None
	 */
	void reverse();


	/**
	 * Provides an easy and safe way to turn ON a feature. After all the
	 * desired "Features" are turned ON or OFF, the client should call the
	 * "applyMarkedFeatures" API of FontManager to activate the features. Once
	 * the Language script is changed all the features are turned OFF by default.
	 * So client needs to turn them ON.<br> Mark method will take effect only when
	 * the correct language and the script has been set, else it will not take any effect.
	 *
	 * @return None
	 */
	void mark();


	/**
	 * This API will turn off the mark flag of the current feature to which the
	 * FeatureTag is pointing to. This will have same conditions to take effect as in
	 * API mark.
	 *
	 * @return None
	 */
	void clear();


	/**
	 * Clears all the flags for the features under the FeatureIter object.
	 *
	 * @return None
	 */
	void clearAll();


	/**
	 * Directly moves to the desired location, zero based indexing.
	 *
	 * @param index Zero based index.
	 * @return NonZero if successful else zero.
	 */
	int moveTo(uint32 index);


private:

	int16 index;
	const LangSysRecord * langSysRecord;
	const FeatureList * featureList;

	/* The Memory Manager. FeatureIter will share from LangIter. Reason
	 * for not having own memory manager is to have very thin iterator
	 * which will take very less time to get created */
	tsiMemObject    *memObject;

	/* Should not be created by external guy */
	void FeatureIterCtor (const LangSysRecord *, const FeatureList *, tsiMemObject *);

	/**
	 * The two argument new operator, which will allocate the memory
	 * from the tsiMemObject and not from the native memory.
	 *
	 * @param size_t the size of the memory to be allocated
	 * @param tsiMemObject The memory manager handle.
	 * @return The memory.
	 */
	/* removing the overloaded memory operators */
	/* void * operator new (size_t, tsiMemObject *); */
	/* void operator delete (void *, tsiMemObject * ) { }; */

	/**
	 * This is unimplemented, so that no user should call this. Handle to FeatureIter
	 * should be deleted by using deleteFeatureIter method of LangIter instance.
	 */
	void * operator new (size_t);
	void operator delete(void * mem);

	friend class LangIter;

};/* end class FeatureIter */
#endif /* ENABLE_MANUAL_OTF */

#ifdef ENABLE_LLM_EXTENSION
/**
 * LLMFontIter -
 * Used to set style-based font linking.
 */

class LLMFontIter
{
private:
	int numFontFamily;
	int numFont;
	int familyId;
	uint16 familyIndexSize;

	uint16 *familyIndex;
	tsiMemObject *mem;
	LLManager *llManager;

public:
	/**
	 * Factory method. Initialises the font iterator and return 1 on success and 0
	 * if fails to initialise.
	 *
	 * @param llManager - pointer to llManager class.
	 * @return The 0 if getFontIter fails to initialise else 1 depicting success.
	 */
	int getFontIter(LLManager *llManager);

	/**
	 * Reinitialises the font iterator and return 1 on success and 0
	 * if fails to initialise.
	 *
	 * @param llManager - pointer to llManager class.
	 * @return The 0 if getFontIter fails to initialise else 1 depicting success.
	 */
	int sync(LLManager *llManager);

	/**
	 * Deletes the memory of fontIter.
	 *
	 * @return None
	 */
	void deleteFontIter();

	/**
	 * Moves to the next family element.
	 *
	 * @return Returns family name if it is able to go further i.e. not at the
	 * end, else returns NULL.
	 */
	const uint16* getNextFamily();

	/**
	 * Returns the total number of font families present.
	 *
	 * @return The total number of font families.
	 */
	int getNumFamily() const;

	/**
	 * Returns the total number of fonts present.
	 *
	 * @return The total number of fonts present.
	 */
	int getTotalFont() const;

	/**
	 * Returns the array initialised with the font indices for the current font Family.
	 * Also initialise the numFonts with the length of array
	 *
	 *
	 * @return Returns the uint8 array initialised with the font indices of the fonts
	 * belonging currentfontfamily.Valid font indexes are less than 0xffff.
	 */
	const uint16* getFontIndexArray();

	/**
	 * Returns the total number of fonts belonging to the current family.
	 *
	 * @return Returns the total number of fonts belonging to the current family.
	 */
	int getNumFont() const;

	/**
	 * Directly moves to the desired family index, zero based indexing. If index
	 * is -ve, then iterator will move to 0 and if index is exceeding the last
	 * valid index, the it will move to last Valid index.
	 * @param familyIndex - index zero based index.
	 * @return 0 if familyIndex is out of valid range else iterator moves to
	 * index asked by user.
	 */
	int moveTo(int familyIndex);
};
#endif /* ENABLE_LLM_EXTENSION */
#endif /* ENABLE_LLE */

#endif /* __OTFITER_HEADER__ */


/*********************** R E V I S I O N   H I S T O R Y **********************
 *
 *    $Header: /home/archive/Panorama/layout/LLManager/hdr/otfiter.h,v 1.22 2010/08/19 11:45:02 asharma Exp $
 *
 *    $Log: otfiter.h,v $
 *    Revision 1.22  2010/08/19 11:45:02  asharma
 *    Fixing compile issues and warnings for different macro combinations.
 *
 *    Revision 1.21  2009/07/10 12:28:57  ljoshi
 *    Changes in comments for 5.0 release.
 *
 *    Revision 1.20  2008/02/07 12:10:00  ljoshi
 *    Macro correction
 *
 *    Revision 1.19  2008/02/07 08:33:37  ljoshi
 *    Having OTF manual application helpers under manifest ENABLE_MANUAL_OTF
 *
 *    Revision 1.18  2007/11/12 04:47:57  himanshu
 *    Making changes to Pano files according to the new Include system in FF.
 *
 *    Revision 1.17  2007/10/19 14:00:55  ljoshi
 *    Ritesh:Changed done for style based selection of fonts under the macro ENABLE_LLM_EXTENSION.
 *
 *    Revision 1.16  2007/09/13 09:18:14  ljoshi
 *    Adding support to make LLConfig.h file name configurable.
 *
 *    Revision 1.15  2007/09/13 06:40:10  ljoshi
 *    Adding support for configurable header names.
 *
 *    Revision 1.14  2007/09/10 10:28:14  ljoshi
 *    Adding new line to end of file.
 *
 *    Revision 1.13  2007/09/10 10:14:57  ljoshi
 *    Adding new line to end of file.
 *
 *    Revision 1.12  2007/08/09 14:24:51  ljoshi
 *    Garima: Correcting/Adding the comments.
 *
 *    Revision 1.11  2007/02/22 10:24:12  ljoshi
 *    Adding support for direct feature record access.
 *
 *    Revision 1.10  2007/02/13 06:41:31  ljoshi
 *    Initial CVS Version
 *
 *
******************************************************************************/

