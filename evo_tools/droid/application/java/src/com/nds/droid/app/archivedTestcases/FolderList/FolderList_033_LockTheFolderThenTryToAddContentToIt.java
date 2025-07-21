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
 *  File Name           	:  FolderList_033_LockTheFolderThenTryToAddContentToIt.java
 *  Description				:  Lock the folder then try to add content to it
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

/** 
 * [Steps]-
 * 1. Get the folder and lock it
 * 2. Get xtv event list, from that retrieve an event
 * 3. then add that event to the locked folder
 */
public class FolderList_033_LockTheFolderThenTryToAddContentToIt extends TestCase{

	ContentCollectionBrowser ccBrowser;
	ContentCollectionFilter ccFilter;
	SortCriteria sortCriteria;
	ContentIterator cIterator;
	ContentCollection ccFolder;
	ContentCollection ccFolder1;
	ContentCollectionProperty folder1Prop;
	XTVEvent xtvEvent = null;
	boolean status;
	Boolean bvalue = new Boolean(true);

	public boolean init(String sequenceId, TestCaseParam param) {
		TestLog.info("FolderList_033_LockTheFolderThenTryToAddContentToIt init() start");

		ccBrowser = ContentCollectionBrowser.getInstance();
		ccFilter = ContentCollectionFilter.getContentCollectionFilter();

		return true;
	}

	public void execute() {
		TestLog.info("FolderList_033_LockTheFolderThenTryToAddContentToIt execute() start");
		XTVEventList xtvEventList = null;
		RecordHelper recordHelper = new RecordHelper();
		
		try {
			/* Get the list of available folders */
			ccFilter.setFilter(ContentCollectionFilterType.FILTER_NONE);
			sortCriteria = ccFilter.getSortCriteria();
			sortCriteria.setType(ContentCollectionSortType.SORT_TYPE_CREATION_DATE);
			sortCriteria.setOrder(SortCriteria.SORT_ORDER_ASCENDING);
			ccFilter.setSortCriteria(sortCriteria);
		} catch(IllegalArgumentException e) {
			FolderListSuite.printErrorMessage(e);
			
		}
		cIterator = ccBrowser.getContentIterator(ccFilter);
		
		while(cIterator.hasNext()) {
			try {
				/* Repeating the same steps so as to get 2nd folder */
				ccFolder = (ContentCollection) cIterator.next();
				ccFolder = (ContentCollection) cIterator.next();
				if(!ccFolder.isEmpty()) {
					ccFolder1 = ccFolder;
					break;
				}
			} catch (NoSuchElementException e) {
				FolderListSuite.printErrorMessage(e);
			}
		}

		folder1Prop = ccFolder1.getCollectionProperty();
		TestLog.info("folder name " + folder1Prop.getProperty(ContentCollectionPropertyType.NAME));
		
		try {
			folder1Prop.setProperty(ContentCollectionPropertyType.LOCK_ENABLED, bvalue);
			TestLog.info("Fodler Lock enabled");
		} catch(IllegalArgumentException e) {
			FolderListSuite.printErrorMessage(e);
			
		}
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

		try {
			/* Assuming list is not empty */
			xtvEvent = (XTVEvent) xtvEventList.elementAt(0);
		} catch(NoSuchElementException e) {
			FolderListSuite.printErrorMessage(e);
		}

		/* Now try to add an event to folder */
		try {
			ccFolder1.add(xtvEvent);
		} catch (IllegalArgumentException e) {
			FolderListSuite.printErrorMessage(e);
		}

		/* Now try to check if an event present in folder */
		try {
			status = ccFolder1.contains(xtvEvent);
		} catch (IllegalArgumentException e) {
			FolderListSuite.printErrorMessage(e);
		}
	}

	public void unInit() {
		TestLog.info("FolderList_033_LockTheFolderThenTryToAddContentToIt unInit() start");

		folder1Prop = null;
		ccFolder1 = null;
		xtvEvent = null;

		if (status) {
			TestLog.info("FolderList_033_LockTheFolderThenTryToAddContentToIt PASS");
			setResult(PASS);
		} else {
			TestLog.info("FolderList_033_LockTheFolderThenTryToAddContentToIt FAIL");
			setResult(FAIL);
		}
	}


}
