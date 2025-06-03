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
 *  File Name           	:  FolderList_061_TryToGetFolderCreatedTime.java
 *  Description				:  Get folder creation time
 *  Author              	:  Gururajk
 *
 *****************************************************************************/
package com.nds.droid.app.testcases.FolderList;

import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.content.management.ContentCollection;
import com.nds.epg.content.management.ContentCollectionBrowser;
import com.nds.epg.content.management.ContentCollectionFactory;
import com.nds.epg.content.management.ContentCollectionFilter;
import com.nds.epg.content.management.ContentCollectionFilterType;
import com.nds.epg.content.management.ContentCollectionProperty;
import com.nds.epg.content.management.ContentCollectionPropertyType;
import com.nds.epg.content.management.ContentCollectionSortType;
import com.nds.epg.content.management.ContentIterator;
import com.nds.epg.content.management.SortCriteria;


public class FolderList_061_TryToGetFolderCreatedTime extends TestCase{
	
	boolean status;
	TestCaseParam tcp;
	ContentCollectionFactory ccFactory;
    ContentCollectionProperty ccProperty;
    ContentCollection ccFolder;
    ContentCollectionBrowser ccBrowser;
    ContentCollectionFilter ccFilter;
    ContentIterator cIterator;
    SortCriteria sortCriteria;
    Object creationTime;
	
	public boolean init(String sequenceId, TestCaseParam param) {
		TestLog.info("FolderList_061_TryToGetFolderCreatedTime Inside init");
		
		tcp = param;
		ccFactory = ContentCollectionFactory.getInstance();
		ccBrowser = ContentCollectionBrowser.getInstance();
		ccFilter = ContentCollectionFilter.getContentCollectionFilter();
		ccProperty = ContentCollectionProperty.getContentCollectionProperty();
		
		return true;
	}
	
	public void execute() {
		TestLog.info("FolderList_061_TryToGetFolderCreatedTime Inside execute");
		
		/* Get the list of ContentCollections */
		ccFilter.setFilter(ContentCollectionFilterType.FILTER_NONE);
		sortCriteria = ccFilter.getSortCriteria();
		sortCriteria.setType(ContentCollectionSortType.SORT_TYPE_NAME);
		sortCriteria.setOrder(SortCriteria.SORT_ORDER_DESCENDING);
		ccFilter.setSortCriteria(sortCriteria);
		
		cIterator = ccBrowser.getContentIterator(ccFilter);
		
		while(cIterator.hasNext()) {
			/* Trying to get 3rd folder in the list */
			ccFolder = (ContentCollection) cIterator.next();
			ccFolder = (ContentCollection) cIterator.next();
			ccFolder = (ContentCollection) cIterator.next();
			ccProperty = ccFolder.getCollectionProperty();
			try {
				TestLog.info("Folder Name :" + ccProperty.getProperty(ContentCollectionPropertyType.NAME));

				creationTime = ccProperty.getProperty(ContentCollectionPropertyType.CREATION_TIME);
				TestLog.info("Creation time of folder is: " + creationTime);
				if(creationTime instanceof Integer) {
					TestLog.info("Creation time of folder is: " + creationTime);
					status = true;
				}
				break;
			} catch (Exception e) {
				TestLog.info("Exception");
			}	
		}
	}

	public void unInit() {
		TestLog.info("FolderList_061_TryToGetFolderCreatedTime Inside uninit"); 
		ccProperty= null;
	    ccFolder = null;
	    ccBrowser = null;
	    ccFilter = null;
	    cIterator = null;
	    sortCriteria = null;
	    
	    System.gc();
	    
		if(status) {
			TestLog.info("FolderList_061_TryToGetFolderCreatedTime PASS");
			setResult(PASS);
		} else {
			TestLog.info("FolderList_061_TryToGetFolderCreatedTime FAIL");
			setResult(FAIL);
		}
	}
}
