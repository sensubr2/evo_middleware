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
 *  File Name           	:  FolderList_071_TryToAddSameEventToSameFolderTwice.java
 *  Description				:  Adding same event to same folder twice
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
import com.nds.epg.content.management.SortCriteria;
import com.nds.epg.content.management.ContentCollection;
import com.nds.epg.content.management.ContentCollectionBrowser;
import com.nds.epg.content.management.ContentCollectionFactory;
import com.nds.epg.content.management.ContentCollectionFilter;
import com.nds.epg.content.management.ContentCollectionFilterType;
import com.nds.epg.content.management.ContentCollectionProperty;
import com.nds.epg.content.management.ContentCollectionPropertyType;
import com.nds.epg.content.management.ContentCollectionSortType;
import com.nds.epg.content.management.ContentIterator;
import com.nds.epg.xtvsi.BookingException;
import com.nds.epg.xtvsi.XTVEvent;
import com.nds.epg.xtvsi.XTVEventList;
import com.nds.epg.xtvsi.XTVFilterType;

public class FolderList_071_TryToAddSameEventToSameFolderTwice extends TestCase {

	boolean status1;
	boolean status2;
	TestCaseParam tcp;
    ContentCollectionFactory ccFactory;
    ContentCollectionProperty ccProperty;
    ContentCollection ccFolder;
    ContentCollectionBrowser ccBrowser;
    ContentCollectionFilter ccFilter;
    ContentIterator cIterator;
    SortCriteria sortCriteria;
	
	public boolean init(String sequenceId, TestCaseParam param) {
		TestLog.info("FolderList_071_TryToAddSameEventToSameFolderTwice Inside init");
		
		tcp = param;
		ccFactory = ContentCollectionFactory.getInstance();
		ccBrowser = ContentCollectionBrowser.getInstance();
		ccFilter = ContentCollectionFilter.getContentCollectionFilter();

		return true;
	}
	
	public void execute() {
		TestLog.info("FolderList_071_TryToAddSameEventToSameFolderTwice Inside execute");
		
		XTVEvent xtvEvent = null;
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
			TestLog.info("Folder Name: " + ccProperty.getProperty(ContentCollectionPropertyType.NAME));
			if(ccFolder.isEmpty()) {
				break;
			}
		}
		
		/* 
		 * Get the eventList and an event to add to the folder 
		 * get the xtv event list 
		 */
		try {
			xtvEventList = recordHelper.getXTVEventListForType(XTVFilterType.RECORD);
		} catch (InvalidParameterException e1) {
			TestLog.info("InvalidParameterException");
			e1.printStackTrace();
		} catch (BookingException e1) {
			FolderListSuite.printErrorMessage(e1);
		}	

		if (null == xtvEventList){
			TestLog.info("[CreateFolderAddAnEvent][execute()] Getting xtv Event List returned NULL ");
		} else {
			TestLog.info("[CreateFolderAddAnEvent][execute()] Got xtv Event List size " + xtvEventList.size());
		}				

		eventIndx = xtvEventList.size();
		try {
			/* Get an event from the list */ 
			xtvEvent = (XTVEvent) xtvEventList.elementAt(eventIndx - 1);
		} catch(NoSuchElementException e) {
			FolderListSuite.printErrorMessage(e);
		}
		
		/* Add an event to folder */
		try {
			status1 = ccFolder.add(xtvEvent);
			TestLog.info("status1: " + status1);
		} catch (IllegalArgumentException e1) {
			FolderListSuite.printErrorMessage(e1);
			
		} catch (UnsupportedOperationException e1) {
			FolderListSuite.printErrorMessage(e1);
		}
		
		/* Add same event again to same folder */
		try {
			status2 = ccFolder.add(xtvEvent);
			TestLog.info("status2: " + status2);
			if(status2) {
				TestLog.info("Adding already existing event doesn't return false, not an expected behavoir");
			} else {
				TestLog.info("Adding already existing event returns false");
			}
		} catch (IllegalArgumentException e1) {
			FolderListSuite.printErrorMessage(e1);
			
		} catch (UnsupportedOperationException e1) {
			FolderListSuite.printErrorMessage(e1);
		}
	}

	public void unInit() {
		TestLog.info("FolderList_071_TryToAddSameEventToSameFolderTwice uninit");
		if(status1 && !status2) {
			TestLog.info("FolderList_071_TryToAddSameEventToSameFolderTwice PASS");
			setResult(PASS);
		} else {
			TestLog.info("FolderList_071_TryToAddSameEventToSameFolderTwice FAIL");
			setResult(FAIL);
		}	
	}
}
