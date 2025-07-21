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
 *  File Name           	:  FolderList_002_GetFolderAddAnEvent.java
 *  Description				:  To create a new folder then add an event to it.
 *  Author              	:  Gururajk
 *
 *****************************************************************************/
package com.nds.droid.app.testcases.FolderList;

import java.util.NoSuchElementException;

import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.droid.app.helper.RecordHelper;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.content.management.ContentCollectionBrowser;
import com.nds.epg.content.management.ContentCollectionFactory;
import com.nds.epg.content.management.ContentCollectionFilter;
import com.nds.epg.content.management.ContentCollectionFilterType;
import com.nds.epg.content.management.ContentCollectionProperty;
import com.nds.epg.content.management.ContentCollectionPropertyType;
import com.nds.epg.content.management.ContentCollection;
import com.nds.epg.content.management.ContentCollectionSortType;
import com.nds.epg.content.management.ContentIterator;
import com.nds.epg.content.management.SortCriteria;
import com.nds.epg.xtvsi.BookingException;
import com.nds.epg.xtvsi.XTVEvent;
import com.nds.epg.xtvsi.XTVEventList;
import com.nds.epg.xtvsi.XTVFilterType;

/**
 * Create new folder then add an event to it. 
 * Steps:
 * 1. Get XTV Event list from that an event to be added to Folder
 * 2. Then get the folder list
 * 4. Choose a folder from the list to which event to be added.
 * 5. add an event to the folder
 */
public class FolderList_002_GetFolderAddAnEvent extends TestCase {

	boolean status;
	TestCaseParam tcp;
    ContentCollectionFactory ccFactory;
    ContentCollectionProperty ccProperty;
    ContentCollection ccFolder;
    ContentCollectionBrowser ccBrowser;
    ContentCollectionFilter ccFilter;
    ContentIterator cIterator;
    SortCriteria sortCriteria;
	
	public boolean init(String sequenceId, TestCaseParam param) {
		TestLog.info("FolderList_002_GetFolderAddAnEvent Inside init");
		
		tcp = param;
		ccFactory = ContentCollectionFactory.getInstance();
		ccProperty = ContentCollectionProperty.getContentCollectionProperty();
		ccBrowser = ContentCollectionBrowser.getInstance();
		ccFilter = ContentCollectionFilter.getContentCollectionFilter();
		return true;
	}
	
	public void execute() {
		XTVEvent xtvEvent = null;
		XTVEventList xtvEventList = null;
		RecordHelper recordHelper = new RecordHelper();
		do {
			TestLog.info("FolderList_002_GetFolderAddAnEvent Inside execute");
			/* get the xtv event list */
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

			if(xtvEventList.size() > 0) {
				try {
					/* Getting the first event from the list */
					xtvEvent = (XTVEvent) xtvEventList.elementAt(0);
					TestLog.info("event name" + xtvEvent.getName());
				} catch(NoSuchElementException e) {
					FolderListSuite.printErrorMessage(e);
				}
			} else {
				TestLog.info("There are no events in the list");
				break;
			}

			/* Get the list of ContentCollections */
			ccFilter.setFilter(ContentCollectionFilterType.FILTER_NONE);
			sortCriteria = ccFilter.getSortCriteria();
			sortCriteria.setType(ContentCollectionSortType.SORT_TYPE_NONE);
			sortCriteria.setOrder(SortCriteria.SORT_ORDER_ASCENDING);
			ccFilter.setSortCriteria(sortCriteria);
			
			cIterator = ccBrowser.getContentIterator(ccFilter);
			
			while(cIterator.hasNext()) {
				ccFolder = (ContentCollection) cIterator.next();
				ccProperty = ccFolder.getCollectionProperty();
				TestLog.info("Folder Name: " + ccProperty.getProperty(ContentCollectionPropertyType.NAME));
				break;
			}
			if ((ccFolder != null) && (ContentCollectionFactory.CONTENT_COLLECTION_TYPE_FOLDER == ccFolder.getType())) {
				TestLog.info("adding an event to folder");
				try {
					status = ccFolder.add(xtvEvent);
				} catch (UnsupportedOperationException e) {
					FolderListSuite.printErrorMessage(e);
				} catch (IllegalArgumentException e){
					FolderListSuite.printErrorMessage(e);
				}
			}
			if(status) {
				TestLog.info("After adding an event to folder: xtvEventList.size" + xtvEventList.size());
			} else {
				TestLog.info("adding an event failed : xtvEventList.size" + xtvEventList.size());
			}
		} while(false);
	}

	public void unInit() {
		TestLog.info("FolderList_002_GetFolderAddAnEvent Inside uninit");
		
		ccFactory = null;
	    ccProperty= null;
	    ccFolder = null;
	    ccBrowser = null;
	    ccFilter = null;
	    cIterator = null;
	    sortCriteria = null;
	    
	    System.gc();
	    
		if(status) {
			TestLog.info("FolderList_002_GetFolderAddAnEvent PASS");
			setResult(PASS);
		} else {
			TestLog.info("FolderList_002_GetFolderAddAnEvent FAIL");
			setResult(FAIL);
		}
		
	}

}
