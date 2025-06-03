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
 *  Task/Module Name		:  Embratel FolderList Part1
 *  File Name           	:  FolderList_020_UpdateFolderProperty.java
 *  Description				:  Update folder property
 *  Author              	:  Gururajk
 *
 *****************************************************************************/
package com.nds.droid.app.testcases.FolderList;

import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.content.management.ContentCollectionFactory;
import com.nds.epg.content.management.ContentCollectionProperty;
import com.nds.epg.content.management.ContentCollectionPropertyType;
import com.nds.epg.content.management.ContentCollection;
import com.nds.epg.content.management.ContentCollectionFilter;
import com.nds.epg.content.management.ContentCollectionBrowser;
import com.nds.epg.content.management.ContentCollectionFilterType;
import com.nds.epg.content.management.ContentCollectionSortType;
import com.nds.epg.content.management.ContentIterator;
import com.nds.epg.content.management.SortCriteria;

/**
 * Update folder name (Property) 
 * Steps:
 * 1. Get list of folders from that a folder to update its prop
 * 2. Then change the name of folder
 * 3. validate if changed
 */
public class FolderList_020_UpdateFolderProperty extends TestCase {
	
	boolean status;
	TestCaseParam tcp;
	ContentCollectionFactory ccFactory;
    ContentCollectionProperty ccProperty;
    ContentCollection ccFolder;
    ContentCollectionBrowser ccBrowser;
    ContentCollectionFilter ccFilter;
    ContentIterator cIterator;
    String folderName = new String("TC06");
    String newFolderName = new String("NewBLTestingName");
    SortCriteria sortCriteria;
	
	public boolean init(String sequenceId, TestCaseParam param) {
		TestLog.info("FolderList_020_UpdateFolderProperty Inside init");
		
		tcp = param;
		ccFactory = ContentCollectionFactory.getInstance();
		ccBrowser = ContentCollectionBrowser.getInstance();
		ccFilter = ContentCollectionFilter.getContentCollectionFilter();
		ccProperty = ContentCollectionProperty.getContentCollectionProperty();
		
		return true;
	}
	
	public void execute() {
		TestLog.info("FolderList_020_UpdateFolderProperty Inside execute");
		
		/* Get the list of ContentCollections */
		ccFilter.setFilter(ContentCollectionFilterType.FILTER_NONE);
		sortCriteria = ccFilter.getSortCriteria();
		sortCriteria.setType(ContentCollectionSortType.SORT_TYPE_NAME);
		sortCriteria.setOrder(SortCriteria.SORT_ORDER_DESCENDING);
		ccFilter.setSortCriteria(sortCriteria);
		
		cIterator = ccBrowser.getContentIterator(ccFilter);
		
		while(cIterator.hasNext()) {
			ccFolder = (ContentCollection) cIterator.next();
			ccProperty = ccFolder.getCollectionProperty();
			try {
				TestLog.info("Folder Name :" + ccProperty.getProperty(ContentCollectionPropertyType.NAME));
				TestLog.info("Setting new Name");
				ccProperty.setProperty(ContentCollectionPropertyType.NAME, newFolderName);
				TestLog.info("Now updating collection property");
				ccFolder.updateCollectionProperty(ccProperty);
				TestLog.info("New Folder Name :" + ccProperty.getProperty(ContentCollectionPropertyType.NAME));
				ccProperty = ccFolder.getCollectionProperty();
				if(ccProperty.getProperty(ContentCollectionPropertyType.NAME).equals("NewBLTestingName")) {
					TestLog.info("Seems like New Folder Name is set but check with list of folders");
					break;
				}
			} catch (Exception e) {
				FolderListSuite.printErrorMessage(e);
			}
			break;
		}
		
		/* Reset the filter to get again list of folders */
		ccFilter.setFilter(ContentCollectionFilterType.FILTER_NONE);
		sortCriteria = ccFilter.getSortCriteria();
		sortCriteria.setType(ContentCollectionSortType.SORT_TYPE_NAME);
		sortCriteria.setOrder(SortCriteria.SORT_ORDER_DESCENDING);
		ccFilter.setSortCriteria(sortCriteria);
		
		cIterator = ccBrowser.getContentIterator(ccFilter);
		
		while(cIterator.hasNext()) {
			ccFolder = (ContentCollection) cIterator.next();
			ccProperty = ccFolder.getCollectionProperty();
			TestLog.info("Folder Name :" + ccProperty.getProperty(ContentCollectionPropertyType.NAME));
			if(ccProperty.getProperty(ContentCollectionPropertyType.NAME).equals("NewBLTestingName")) {
				TestLog.info("New Folder Name is set");
				status = true;
				break;
			} else {
				TestLog.info("In list of folderes any folder deosn't have updated name");
			}
		}
	}

	public void unInit() {
		TestLog.info("FolderList_020_UpdateFolderProperty Inside uninit"); 
		ccProperty= null;
	    ccFolder = null;
	    ccBrowser = null;
	    ccFilter = null;
	    cIterator = null;
	    sortCriteria = null;
	    
	    System.gc();
	    
	    //TODO as a clean up folder with "NewBLTestingName" is to be deleted
	    // This part of code will be added once folder deletion is supported
	    
		if(status) {
			TestLog.info("FolderList_020_UpdateFolderProperty PASS");
			setResult(PASS);
		} else {
			TestLog.info("FolderList_020_UpdateFolderProperty FAIL");
			setResult(FAIL);
		}	
	}
}
