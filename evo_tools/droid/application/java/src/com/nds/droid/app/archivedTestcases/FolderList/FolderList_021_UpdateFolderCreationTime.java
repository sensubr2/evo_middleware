package com.nds.droid.app.testcases.FolderList;

import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.appbase.EPGTime;
import com.nds.epg.content.management.ContentCollection;
import com.nds.epg.content.management.ContentCollectionFactory;
import com.nds.epg.content.management.ContentCollectionProperty;
import com.nds.epg.content.management.ContentCollectionPropertyType;
import com.nds.epg.content.management.Folder;

//NOTE: NOT A VALID SCENARIO

/* TestCase Description - 
 * [Steps]-
 * 1. get one folder
 * 2. set property for CREATION_TIME and value is integer
 * 3. try to update other creation time value  
 */
public class FolderList_021_UpdateFolderCreationTime extends TestCase {

	private ContentCollectionFactory contentCollectionFactory = null;
	private ContentCollectionProperty contentCollectionPropertyCreatingFolder = null;
	private ContentCollectionProperty contentCollectionPropertyChangeCreationTime = null;
	private ContentCollection contentCollection = null;
	private Folder folder = null;
	private boolean status;

	public boolean init(String sequenceId, TestCaseParam param) {
		TestLog.info("FolderList_021_UpdateFolderCreationTime init() start");

		contentCollectionFactory = ContentCollectionFactory.getInstance();
		contentCollectionPropertyCreatingFolder = ContentCollectionProperty
				.getContentCollectionProperty();

		return true;
	}

	public void execute() {
		TestLog.info("FolderList_021_UpdateFolderCreationTime execute() start");

		Integer startValue = new Integer(EPGTime.getUTCCurrentTime());
		try {
			contentCollectionPropertyCreatingFolder.setProperty(
					ContentCollectionPropertyType.CREATION_TIME, startValue);
		} catch (IllegalArgumentException e) {
			FolderListSuite.printErrorMessage(e);
			status = true;
		}

	}

	public void unInit() {
		TestLog.info("FolderList_021_UpdateFolderCreationTime unInit() start");

		contentCollectionFactory = null;
		contentCollectionPropertyCreatingFolder = null;
		contentCollectionPropertyChangeCreationTime = null;
		contentCollection = null;
		folder = null;

		if (status) {
			TestLog.info("FolderList_021_UpdateFolderCreationTime PASS");
			setResult(PASS);
		} else {
			TestLog.info("FolderList_021_UpdateFolderCreationTime FAIL");
			setResult(FAIL);
		}
	}

}
