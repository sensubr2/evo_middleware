/*****************************************************************************
*  Copyright (c) 2010  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  NDS Java Platform
*  Task/Module Name    :  AppStore - Catalogue
*  File Name           :  AppCatalogFilterType.java
*  Author              :  Briju Mohan
*  Originated          :  Briju Mohan
*
******************************************************************************/

package com.nds.core.appstore;

/**
 * Class provides methods to set the App Catalog search types and sort types .
 */

public final class AppCatalogFilter {

	private int searchTypeSet = SEARCHBY_ALL;
	private int sortTypeSet = SORTBY_DEFAULT;

	/**
	 * No search Filter was applied. display all apps 
	 */
	public static final int SEARCHBY_ALL = 0/*0xFFFF*/;
	
	/**
	 * Filter all the apps belonging to drama genre.
	 */
	public static final int SEARCHBY_GENRE_DRAMA = 1;
	
	/**
	 * Filter all the apps belonging to game genre.
	 */
	public static final int SEARCHBY_GENRE_GAME = 2;
	
	/**
	 * Filter all the html apps.
	 */
	public static final int SEARCHBY_APPTYPE_HTML = 4;
	
	/**
	 * Filter all the java apps.
	 */
	public static final int SEARCHBY_APPTYPE_JAVA = 8;
	
	/**
	 * Filter all the apps of unknown type
	 */
	public static final int SEARCHBY_APPTYPE_UNKNOWN = 16;
	
	/**
	 * Filter all the apps that are not visible
	 */
	public static final int SEARCHBY_VISIBILITY_NOTVISIBLE = 32;
	
	/**
	 * Filter all the apps that are not visible to users, but
	 * visible to app
	 */
	public static final int SEARCHBY_VISIBILITY_VISIBLETOAPPONLY = 64;
	
	/**
	 * Filter all the apps that are visible to users and apps
	 */
	public static final int SEARCHBY_VISIBILITY_VISIBLETOALL = 128;

	/**
	 * No sort Type selected. To use default.
	 */
	public static final int SORTBY_DEFAULT = 0;
	
	/**
	 * sort by app name alphabetically
	 */
	public static final int SORTBY_APPNAME = 1;
	
	/**
	 * sort by app id in incremental order
	 */
	public static final int SORTBY_APPID_INCREMENTAL = 2;
	
	/**
	 * sort by app id in decremental order
	 */
	public static final int SORTBY_APPID_DECREMENTAL = 3;
	
	/**
	 * sort by app priority in incremental order
	 */
	public static final int SORTBY_PRIORITY_INCREMENTAL = 4;
	
	/**
	 * sort by app priority in decremental order
	 */
	public static final int SORTBY_PRIORITY_DECREMENTAL = 5;

       /**
	 * Method sets the search Type for the apps in the app catalog. This along with setSortType 
	 * can be invoked to set the desired filter parameters before creating the AppCatalog object.
	 * If this method is not invoked the search type takes the default value, i.e., SEARCHBY_ALL.
	 * If the searchType set is not in the valid range as specified below, IllegalArgumentException shall
	 * be thrown.
	 *
	 * @param searchType this can be either SEARCHBY_ALL or an ORed combination of any of the given
	 *                               searchTypes -SEARCHBY_GENRE_DRAMA to SEARCHBY_VISIBILITY_VISIBLETOALL. <br>
	 *                               e.g.1 - SEARCHBY_GENRE_GAME ORed with SEARCHBY_APPTYPE_HTML shall filter 
	 *                               all the HTML apps of Games genre. <br>
	 *                               e.g.2 - SEARCHBY_APPTYPE_HTML Ored with SEARCHBY_APPTYPE_JAVA shall return
	 *                               all the HTML and Java apps.
	 */
	public void setSearchType(int searchType) throws  IllegalArgumentException 
	{
		/*if((searchType < SEARCHBY_GENRE_DRAMA) || ((searchType > 255) && (searchType != SEARCHBY_ALL)))
		{
			throw new IllegalArgumentException("Invalid search type");
		}
		else
		{
		searchTypeSet = searchType;
		}*/

		if((searchType < SEARCHBY_ALL) || (searchType > 255))
		{
			throw new IllegalArgumentException("Invalid search type");
		}
		else
		{
			searchTypeSet = searchType;
		}

	}

       /**
	 * Method sets the sort type for the apps in the app catalog. This along with setSearchType 
	 * can be invoked to set the desired filter parameters before creating the AppCatalog object.
	 * If this method is not invoked the sort type takes the default value, i.e., SORTBY_DEFAULT.
	 * If the sortType set is not in the valid range as specified below, IllegalArgumentException shall
	 * be thrown.
	 *
	 * @param sortType this can be either SORTBY_DEFAULT or any of the given
	 *                           sort types -SORTBY_APPNAME to SORTBY_PRIORITY_DECREMENTAL.
	 */
	public void setSortType(int sortType) throws IllegalArgumentException
	{

		if((sortType < SORTBY_DEFAULT) || (sortType > SORTBY_PRIORITY_DECREMENTAL))
		{
			throw new IllegalArgumentException("Invalid sort type");
		}
		else
		{
			sortTypeSet = sortType;
		}
	}


}

