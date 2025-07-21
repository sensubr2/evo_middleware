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
 *  File Name           	:  FolderList_069_GetAlreadySetFolderFromBookingOptns.java
 *  Description				:  Get already set folder from booking options
 *  Author              	:  Gururajk
 *
 *****************************************************************************/
package com.nds.droid.app.testcases.FolderList;

import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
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
import com.nds.epg.content.management.Folder;
import com.nds.epg.xtvsi.BookingOptions;

public class FolderList_069_GetAlreadySetFolderFromBookingOptns extends TestCase {

	boolean status;
	TestCaseParam tcp;
    ContentCollectionFactory ccFactory;
    ContentCollectionProperty ccProperty;
    ContentCollectionProperty ccProperty1;
    ContentCollection ccFolder;
    ContentCollection ccFolder1;
    ContentCollectionBrowser ccBrowser;
    ContentCollectionFilter ccFilter;
    ContentIterator cIterator;
    SortCriteria sortCriteria;
	
	public boolean init(String sequenceId, TestCaseParam param) {
		TestLog.info("FolderList_069_GetAlreadySetFolderFromBookingOptns Inside init");
		
		tcp = param;
		ccFactory = ContentCollectionFactory.getInstance();
		ccBrowser = ContentCollectionBrowser.getInstance();
		ccFilter = ContentCollectionFilter.getContentCollectionFilter();
		
		return true;
	}
	
	public void execute() {
		TestLog.info("FolderList_069_GetAlreadySetFolderFromBookingOptns Inside execute");
		
		/* Get the list of ContentCollections */
		ccFilter.setFilter(ContentCollectionFilterType.FILTER_NONE);
		sortCriteria = ccFilter.getSortCriteria();
		sortCriteria.setType(ContentCollectionSortType.SORT_TYPE_CREATION_DATE);
		sortCriteria.setOrder(SortCriteria.SORT_ORDER_ASCENDING);
		ccFilter.setSortCriteria(sortCriteria);
		
		cIterator = ccBrowser.getContentIterator(ccFilter);
		
		if(cIterator.hasNext() && (cIterator != null)) {
			ccFolder = (ContentCollection) cIterator.next();
			ccProperty = ccFolder.getCollectionProperty();
			TestLog.info("Folder Name" + ccProperty.getProperty(ContentCollectionPropertyType.NAME));
		} 
		
		BookingOptions bookingOptns = null;

		/* Get an instance of booking options */ 
		bookingOptns = BookingOptions.getBookingOptions();
		
		/* Set booking options, setFolder */ 
		bookingOptns.setFolder((Folder) ccFolder);

		ccFolder1 = bookingOptns.getFolder();
		ccProperty1 = ccFolder1.getCollectionProperty();
		if(ccFolder1 != null) {
			TestLog.info("Folder Name from booking opts: " + ccProperty1.getProperty(ContentCollectionPropertyType.NAME));
			status = true;
		}
		
	}

	public void unInit() {
		TestLog.info("FolderList_069_GetAlreadySetFolderFromBookingOptns Inside uninit");
		if(status) {
			TestLog.info("FolderList_069_GetAlreadySetFolderFromBookingOptns PASS");
			setResult(PASS);
		} else {
			TestLog.info("FolderList_069_GetAlreadySetFolderFromBookingOptns FAIL");
			setResult(FAIL);
		}
		
	}

}
