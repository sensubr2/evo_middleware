//[FEATURE_GLOBAL_SEARCH_START]//
/****************************************************************************
 *  Copyright (c) 2011  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  NDS Core EPG Engine - Core 4.2 Implementation
 *  Task/Module Name    :  com.nds.epg.globalsearch
 *  File Name           :  SearchFields.java
 *  Author              :  Abhoy Goyal
 *  Originated          :
 *
 ******************************************************************************/
package com.nds.epg.globalsearch;

/**
 * <code>SearchFields</code> provides interface to application for specifying
 * the fields in which the given string shall be searched.
 * 
 */
public interface SearchFields {

	/**
	 * Search the given string in Result Title only.
	 */
	public final int TITLE = 0x00000001;

	/**
	 * Search the given string in Result Synopsis only.
	 */
	public final int SYNOPSIS = 0x00000002;

	/**
	 * Search the string in Result person family name field only.
	 * <p>
	 * <b>NOTE:</b> This field is required only for DLNA
	 * </p>
	 */
	public final int PERSON_FAMILY_NAME = 0x00000004;

	/**
	 * Search the string in Result person person given name field only.
	 * <p>
	 * <b>NOTE:</b> This field is required only for DLNA
	 * </p>
	 */
	public final int PERSON_GIVEN_NAME = 0x00000008;

	/**
	 * Search the string in Result person name field only.
	 * <p>
	 * <b>NOTE:</b> This field is required only for DLNA
	 * </p>
	 */
	public final int PERSON_TITLE = 0x00000010;

	/**
	 * Search the string in Result character credit field only.
	 */
	public final int CHARACTER_CREDIT = 0x00000020;

	/**
	 * Search the string in Result organisation credit field only.
	 */
	public final int ORGANISATION_CREDIT = 0x000000040;

	/**
	 * Search the string in Result keyword field only.
	 */
	public final int KEYWORD = 0x000000080;

	/**
	 * Search the string in Result artist name field only.
	 * <p>
	 * <b>NOTE:</b> This field is required only for DLNA
	 * </p>
	 */
	public final int ARTIST_NAME = 0x00000100;

	/**
	 * Search the string in Result album name field only.
	 * <p>
	 * <b>NOTE:</b> This field is required only for DLNA
	 * </p>
	 */
	public final int ALBUM_NAME = 0x00000200;

	/**
	 * Search the string in all possible string field.
	 */
	public final int ALL_STRING_FIELDS = 0xfffffff;
}
//[FEATURE_GLOBAL_SEARCH_END]//
