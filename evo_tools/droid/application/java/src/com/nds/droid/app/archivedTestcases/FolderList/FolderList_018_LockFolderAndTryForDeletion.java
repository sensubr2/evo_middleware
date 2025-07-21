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
 *  File Name           	:  FolderList_018_LockFolderAndTryForDeletion.java
 *  Description				:  Lock the folder and try for deletion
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
import com.nds.epg.content.management.ContentCollectionBrowser;
import com.nds.epg.content.management.ContentCollection;
import com.nds.epg.content.management.ContentCollectionFactory;
import com.nds.epg.content.management.ContentCollectionFilter;
import com.nds.epg.content.management.ContentCollectionFilterType;
import com.nds.epg.content.management.ContentCollectionProperty;
import com.nds.epg.content.management.ContentCollectionPropertyType;
import com.nds.epg.content.management.ContentCollectionSortType;
import com.nds.epg.content.management.ContentIterator;
import com.nds.epg.content.management.SortCriteria;
import com.nds.epg.xtvsi.BookingException;
import com.nds.epg.xtvsi.CancelOption;
import com.nds.epg.xtvsi.XTVEvent;
import com.nds.epg.xtvsi.XTVEventList;
import com.nds.epg.xtvsi.XTVFilterType;
import com.nds.epg.xtvsi.XTVManager;

/* TestCase Description - 
 * [Steps]-
 * 1. get an empty folder from the list
 * 2. set property for LOCK_ENABLE and value is true
 * 3. and update folder property then try to delete events from folder 
 */
public class FolderList_018_LockFolderAndTryForDeletion extends TestCase {

	ContentCollectionProperty ccProperty;
	ContentCollectionProperty ccProperty1;
	ContentCollectionBrowser ccBrowser;
	ContentCollectionFilter ccFilter;
	ContentCollection ccFolder;
	ContentIterator cIterator;
	SortCriteria sortCriteria;
	boolean status;
	boolean delStatus;
	boolean result;

	public boolean init(String sequenceId, TestCaseParam param) {
		TestLog.info("FolderList_018_LockFolderAndTryForDeletion init() start");

		ccProperty = ContentCollectionProperty.getContentCollectionProperty();
		ccBrowser = ContentCollectionBrowser.getInstance();
		ccFilter = ContentCollectionFilter.getContentCollectionFilter();

		return true;
	}

	public void execute() {
		TestLog.info("FolderList_018_LockFolderAndTryForDeletion execute() start");

		XTVEvent xtvEvent = null;
		XTVEventList xtvEventList = null;
		RecordHelper recordHelper = new RecordHelper();
		XTVManager xtvMgr = XTVManager.getInstance();
		int eventListSize = 0;
		
		do {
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
			if ((ccFolder != null) && (ContentCollectionFactory.CONTENT_COLLECTION_TYPE_FOLDER == ccFolder.getType())) {
				TestLog.info("adding an event to folder");
				try {
					status = ccFolder.add(xtvEvent);
					TestLog.info("Return status of add: " + status);
				} catch (UnsupportedOperationException e) {
					FolderListSuite.printErrorMessage(e);
				} catch (IllegalArgumentException e) {
					FolderListSuite.printErrorMessage(e);
				}
			}

			/* get the xtv event list */
			try {
				xtvEventList = recordHelper.getXTVEventListForType(XTVFilterType.RECORD);
			} catch (InvalidParameterException e1) {
				TestLog.info("InvalidParameterException");
				e1.printStackTrace();
			} catch (BookingException e1) {
				TestLog.info("BookingException");
				e1.printStackTrace();
			}
			eventListSize = xtvEventList.size();
			TestLog.info("xtv Event List size: after adding" + eventListSize);
			
			TestLog.info("After adding event : folder.isEmpty ? :" + ccFolder.isEmpty());

			ccProperty1 = ContentCollectionProperty.getContentCollectionProperty();

			Boolean value = new Boolean(true);

			ccProperty1.setProperty(ContentCollectionPropertyType.LOCK_ENABLED, value);

			TestLog.info("Folder lock status: before lock: "+ ccProperty.getProperty(ContentCollectionPropertyType.LOCK_ENABLED));
			result = ccFolder.updateCollectionProperty(ccProperty1);
			TestLog.info("Folder is locked: return status: "	+ result);
			TestLog.info("Folder lock status: after lock: "	+ ccProperty.getProperty(ContentCollectionPropertyType.LOCK_ENABLED));

			if (result) {
				try {
					xtvMgr.cancelXTVEvent(xtvEvent.getEventLocator(), CancelOption.DELETE);
					TestLog.info("After Deletion: folder.isEmpty() ? : "	+ ccFolder.isEmpty());
					/* get the xtv event list */
					try {
						xtvEventList = recordHelper.getXTVEventListForType(XTVFilterType.RECORD);
					} catch (InvalidParameterException e1) {
						FolderListSuite.printErrorMessage(e1);
					} catch (BookingException e1) {
						FolderListSuite.printErrorMessage(e1);
					}
					//Compare event list size with that of event list size before deletion
					if(xtvEventList.size() != eventListSize) {
						TestLog.info("xtv Event List size: after deleting" + xtvEventList.size());
						status = false;
					} else {
						TestLog.info("xtv Event List size: after deleting" + xtvEventList.size());
						status = true;
					}
				} catch (Exception e) {
					FolderListSuite.printErrorMessage(e);
				}
			} else {
				TestLog.info("Update collection property failed: " +result);
			}
		} while(false);
	}

	public void unInit() {
		TestLog.info("FolderList_018_LockFolderAndTryForDeletion unInit() start");

		ccProperty = null;
		ccProperty1 = null;
		ccFolder = null;

		if (status) {
			TestLog.info("FolderList_018_LockFolderAndTryForDeletion PASS");
			setResult(PASS);
		} else {
			TestLog.info("FolderList_018_LockFolderAndTryForDeletion FAIL");
			setResult(FAIL);
		}
	}

}
