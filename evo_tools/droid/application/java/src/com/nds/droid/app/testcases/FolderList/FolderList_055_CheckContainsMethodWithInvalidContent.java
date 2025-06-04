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
 *  Task/Module Name		:  Folder List 
 *  File Name           	:  FolderList_055_CheckContainsMethodWithInvalidContent.java
 *  Description				:  Validate contains method with invalid content as input
 *  Author              	:  Gururajk
 *
 *****************************************************************************/
package com.nds.droid.app.testcases.FolderList;

import java.util.NoSuchElementException;

import com.nds.droid.app.helper.RecordHelper;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.appbase.InvalidLocatorException;
import com.nds.epg.content.management.SortCriteria;
import com.nds.epg.content.management.ContentCollection;
import com.nds.epg.content.management.ContentCollectionBrowser;
import com.nds.epg.content.management.ContentCollectionFilter;
import com.nds.epg.content.management.ContentCollectionFilterType;
import com.nds.epg.content.management.ContentCollectionProperty;
import com.nds.epg.content.management.ContentCollectionPropertyType;
import com.nds.epg.content.management.ContentCollectionSortType;
import com.nds.epg.content.management.ContentIterator;
import com.nds.epg.si.event.EventLocator;
import com.nds.epg.xtvsi.BookingException;
import com.nds.epg.xtvsi.XTVEventList;
import com.nds.epg.xtvsi.XTVFilterType;

/**
 * [Steps]-
 * 1. Get an instance of the content collection browser
 * 2. Get an instance of the content collection filter
 * 3. Get a non empty folder from the list
 * 4. Get an xtvEventLocator
 * 5. check if above obtained event locator is part of folder    
 */
public class FolderList_055_CheckContainsMethodWithInvalidContent extends TestCase {

	boolean status;
	TestCaseParam tcp;
    ContentCollectionProperty ccProperty;
    ContentCollection ccFolder;
    ContentCollectionBrowser ccBrowser;
    ContentCollectionFilter ccFilter;
    ContentIterator cIterator;
    SortCriteria sortCriteria;
	
	public boolean init(String sequenceId, TestCaseParam param) {
		TestLog.info("FolderList_055_CheckContainsMethodWithInvalidContent Inside init");
		
		tcp = param;
		ccBrowser = ContentCollectionBrowser.getInstance();
		ccFilter = ContentCollectionFilter.getContentCollectionFilter();

		return true;
	}
	
	public void execute() {
		TestLog.info("FolderList_055_CheckContainsMethodWithInvalidContent Inside execute");
		
		EventLocator eventLoc = null;
		XTVEventList xtvEventList = null;
		RecordHelper recordHelper = new RecordHelper();
		int eventIndx = 0;

		/* Get the list of ContentCollections */
		ccFilter.setFilter(ContentCollectionFilterType.FILTER_NONE);
		sortCriteria = ccFilter.getSortCriteria();
		sortCriteria.setType(ContentCollectionSortType.SORT_TYPE_CREATION_DATE);
		sortCriteria.setOrder(SortCriteria.SORT_ORDER_ASCENDING);
		ccFilter.setSortCriteria(sortCriteria);
		
		cIterator = ccBrowser.getContentIterator(ccFilter);
		
		while(cIterator.hasNext()) {
			ccFolder = (ContentCollection) cIterator.next();
			ccProperty = ccFolder.getCollectionProperty();
			TestLog.info("Folder Name" + ccProperty.getProperty(ContentCollectionPropertyType.NAME));
			if(!ccFolder.isEmpty()) {
				break;
			}
		}
		
		/* Get the eventList and an event to add to the folder 
		 get the xtv event list */
		try {
			xtvEventList = recordHelper.getXTVEventListForType(XTVFilterType.RECORD);
		} catch (Exception e) {
			FolderListSuite.printErrorMessage(e);
		}

		if (null == xtvEventList){
			TestLog.info("[CreateFolderAddAnEvent][execute()] Getting xtv Event List returned NULL ");
		} else {
			TestLog.info("[CreateFolderAddAnEvent][execute()] Got xtv Event List size " + xtvEventList.size());
		}				

		eventIndx = xtvEventList.size();
		eventIndx--;
		try {
			/* Get an event from the folder */ 
			eventLoc = xtvEventList.getEventLocatorAt(eventIndx);
		} catch(NoSuchElementException e) {
			TestLog.info("NoSuchElementException");
			e.printStackTrace();
		}
		
		try {
			if(ccFolder.contains(eventLoc)) {
				TestLog.info("contains method return status- true ");
				status = false;
			} else {
				TestLog.info("contains method return status- false ");
				status = true;
			}
			
		} catch (Exception e) {
			FolderListSuite.printErrorMessage(e);
		}
	}

	public void unInit() {
		TestLog.info("FolderList_055_CheckContainsMethodWithInvalidContent Inside uninit");
		if(status) {
			TestLog.info("FolderList_055_CheckContainsMethodWithInvalidContent PASS");
			setResult(PASS);
		} else {
			TestLog.info("FolderList_055_CheckContainsMethodWithInvalidContent FAIL");
			setResult(FAIL);
		}	
	}
}
