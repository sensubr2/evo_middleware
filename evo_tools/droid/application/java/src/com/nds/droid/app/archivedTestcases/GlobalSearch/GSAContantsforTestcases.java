package com.nds.droid.app.testcases.GlobalSearch;

import com.nds.epg.appbase.ISO639Lang;
import com.nds.epg.globalsearch.SearchFields;
import com.nds.epg.globalsearch.SortCriteria;
import com.nds.epg.globalsearch.SourceType;

public interface GSAContantsforTestcases {

	/*
	 * source type as recorded
	 * */
	int SOURCE_RECORDED=SourceType.RECORDED;

	
	/*
	 * source type as Broadcast
	 * */
	int SOURCE_BROADCAST=SourceType.BROADCAST;
	
	/*
	 * source type as VOD
	 * */
	int SOURCE_VOD=SourceType.VOD;

	
	/*
	 * source type as VOD
	 * */
//	int SOURCE_GROUP=SourceType.GROUP;

	
	/*
	 * source type as All
	 * */
	int SOURCE_ALL=SourceType.ALL;
	
	/*
	 * language code
	 * */
	
	String LANGUAGE_ENGLISH=ISO639Lang.English;
	
	
	/*
	 *search field Title
	 */
	int SEARCH_FIELD_TITLE=SearchFields.TITLE;
	
	/*
	 *search field Synopsis
	 */
	int SEARCH_FIELD_SYNOPSIS=SearchFields.SYNOPSIS;
	
	/*
	 *search field All String Fields
	 */
	int SEARCH_FIELD_ALL_STRING_FIELDS=SearchFields.ALL_STRING_FIELDS;
	
	/*
	 *sort order 
	 * */
	int SORT_ORDER=SortCriteria.SORT_ORDER_ASCENDING;
	
	/*
	 * sourt type
	 * */
	int SORT_TYPE=SortCriteria.SORT_TYPE_TITLE;
	
	
	/*
	 *  search string for recorded  
	 */
	String SEARCH_STRING_FOR_RECORDED_CONTENT="event"; 
	
	/*
	 *  search string for broadcast  
	 */
	String SEARCH_STRING_FOR_BROADCAST_CONTENT="broadcast";
	
	
	/*
	 *  search string for vod 
	 */
	String SEARCH_STRING_FOR_VOD_CONTENT="vod";


	String REGION_ID = "3";
	
	
	/*
	 * Global Search Time Limit
	 */
	public static final int GS_TIME_LIMIT = 1*60*1000;
	
	

	
}
