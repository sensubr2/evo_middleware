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
 *  File Name           	:  FolderList_059_TryToRemoveContentFrmFolderWhichIsNtPartOfIt.java
 *  Description				:  Remove content from folder which is not part of it
 *  Author              	:  Gururajk
 *
 *****************************************************************************/
package com.nds.droid.app.testcases.FolderList;

import java.util.NoSuchElementException;

import com.nds.core.content.Content;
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

public class FolderList_059_TryToRemoveContentFrmFolderWhichIsNtPartOfIt extends TestCase {

	boolean status;
	boolean retStatus;
	TestCaseParam tcp;
    ContentCollectionFactory ccFactory;
    ContentCollectionProperty ccProperty;
    ContentCollection ccFolder;
    ContentCollectionBrowser ccBrowser;
    ContentCollectionFilter ccFilter;
    ContentIterator cIterator;
    SortCriteria sortCriteria;
	
	public boolean init(String sequenceId, TestCaseParam param) {
		TestLog.info("FolderList_059_TryToRemoveContentFrmFolderWhichIsNtPartOfIt : Inside init");
		
		tcp = param;
		ccFactory = ContentCollectionFactory.getInstance();
		ccBrowser = ContentCollectionBrowser.getInstance();
		ccFilter = ContentCollectionFilter.getContentCollectionFilter();

		return true;
	}
	
	public void execute() {
		TestLog.info("FolderList_059_TryToRemoveContentFrmFolderWhichIsNtPartOfIt: Inside execute");
		
		XTVEvent xtvEvent1 = null;
		XTVEvent xtvEvent2 = null;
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
			if(ccFolder.isEmpty()) {
				break;
			}
		}
		
		/* Get the eventList and an event to add to the folder 
		 * get the xtv event list */
		try {
			xtvEventList = recordHelper.getXTVEventListForType(XTVFilterType.RECORD);
		} catch (InvalidParameterException e1) {
			FolderListSuite.printErrorMessage(e1);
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
			/* Get an event from the list*/ 
			xtvEvent1 = (XTVEvent) xtvEventList.elementAt(eventIndx - 1);
		} catch(NoSuchElementException e) {
			FolderListSuite.printErrorMessage(e);
		}
		//Get an event to be added 
		xtvEvent2 = (XTVEvent) xtvEventList.elementAt(0);
		try {
			ccFolder.add(xtvEvent2);
			TestLog.info("folder isEmpty()?" + ccFolder.isEmpty());
		} catch(IllegalArgumentException e) {
			FolderListSuite.printErrorMessage(e);
		}
		try {
			/* Check if the folder already has the event */
			if(!ccFolder.contains(xtvEvent1)) {
				TestLog.info("Removing an event which is not part of it");
				if(ccFolder.remove(xtvEvent1)) {
					status = false;
				} else {
					status = true;
				}
			} else {
				TestLog.info("xtvEvent is already part of folder, so TC will fail");
			}
			TestLog.info("remove method return status " + status);
		} catch (Exception e) {
			FolderListSuite.printErrorMessage(e);
		}
	}

	public void unInit() {
		TestLog.info("FolderList_059_TryToRemoveContentFrmFolderWhichIsNtPartOfIt inside uninit");
		if(!status) {
			TestLog.info("FolderList_059_TryToRemoveContentFrmFolderWhichIsNtPartOfIt PASS");
			setResult(PASS);
		} else {
			TestLog.info("FolderList_059_TryToRemoveContentFrmFolderWhichIsNtPartOfIt FAIL");
			setResult(FAIL);
		}	
	}
}
