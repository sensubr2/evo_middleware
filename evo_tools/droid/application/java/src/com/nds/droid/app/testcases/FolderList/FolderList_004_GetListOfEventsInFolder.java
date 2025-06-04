/* ***************************************************************************
 *  Copyright (c) 2009  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 *****************************************************************************
 *
 *  Project Name        	:  NDS Core EPG Engine
 *  Task/Module Name		:  FolderList Part1
 *  File Name           	:  FolderList_004_GetListOfEventsInFolder.java
 *  Description				:  Get the list of events in a folder
 *  Author              	:  Gururajk
 *
 *****************************************************************************/
package com.nds.droid.app.testcases.FolderList;

import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.content.management.ContentCollectionProperty;
import com.nds.epg.content.management.ContentCollectionPropertyType;
import com.nds.epg.content.management.ContentCollection;
import com.nds.epg.content.management.ContentCollectionFilter;
import com.nds.epg.content.management.ContentCollectionBrowser;
import com.nds.epg.content.management.ContentCollectionFilterType;
import com.nds.epg.content.management.ContentCollectionSortType;
import com.nds.epg.content.management.ContentIterator;
import com.nds.epg.xtvsi.XTVEvent;
import com.nds.epg.content.management.SortCriteria;

/**
 * Get the list of events from folder 
 * Steps:
 * 1. Get an instance of content collection factory, browser and filter
 * 2. Then set the content collection filter
 * 3. Then get the content iterator from browser to navigate, and get one folder and break
 * 4. Then get the folder iterator to get event list from folder
 */
public class FolderList_004_GetListOfEventsInFolder extends TestCase {

	boolean status;
	TestCaseParam tcp;
    ContentCollectionProperty ccProperty;
    ContentCollection ccFolder;
    ContentCollectionBrowser ccBrowser;
    ContentCollectionFilter ccFilter;
    ContentIterator cIterator;
    XTVEvent event;
    SortCriteria sortCriteria;
	
	public boolean init(String sequenceId, TestCaseParam param) {
		TestLog.info("FolderList_004_GetListOfEventsInFolder Inside init");
		
		tcp = param;
		ccBrowser = ContentCollectionBrowser.getInstance();
		ccFilter = ContentCollectionFilter.getContentCollectionFilter();

		return true;
	}
	
	public void execute() {
		TestLog.info("FolderList_004_GetListOfEventsInFolder Inside execute");
		
		int childCnt = 0;

		/* Get the list of ContentCollections */
		ccFilter.setFilter(ContentCollectionFilterType.FILTER_NONE);
		sortCriteria = ccFilter.getSortCriteria();
		sortCriteria.setType(ContentCollectionSortType.SORT_TYPE_CREATION_DATE);
		sortCriteria.setOrder(SortCriteria.SORT_ORDER_ASCENDING);
		ccFilter.setSortCriteria(sortCriteria);
		
		cIterator = ccBrowser.getContentIterator(ccFilter);

		//Get the folder which has some contents
		while(cIterator.hasNext()) {
			ccFolder = (ContentCollection) cIterator.next();
			ccProperty = ccFolder.getCollectionProperty();
			TestLog.info("Folder Name: " + ccProperty.getProperty(ContentCollectionPropertyType.NAME));
			if(!ccFolder.isEmpty())
				break;
		}
		childCnt = ccFolder.getChildCount();
		TestLog.info("child cnt is -: " +childCnt);
		cIterator = ccFolder.getIterator();
		
		while((childCnt > 0)&& (cIterator.hasNext())) {
			event = (XTVEvent)cIterator.next();
			TestLog.info("Event in the folder" + event.getName());
			childCnt--;
		}
		if(childCnt == 0) {
			TestLog.info("yes all events are listed, child cnt is 0");
			status = true;
		}
	}

	public void unInit() {
		TestLog.info("FolderList_004_GetListOfEventsInFolder Inside uninit");
		//Clean up
		ccProperty= null;
	    ccFolder = null;
	    ccBrowser = null;
	    ccFilter = null;
	    cIterator = null;
	    sortCriteria = null;
	    event = null;
	    
	    System.gc();
	    
		if(status) {
			TestLog.info("FolderList_004_GetListOfEventsInFolder PASS");
			setResult(PASS);
		} else {
			TestLog.info("FolderList_004_GetListOfEventsInFolder FAIL");
			setResult(FAIL);
		}
	}
}
