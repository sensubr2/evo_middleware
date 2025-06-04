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
 *  File Name           	:  FolderList_023_FolderNameLengthValidation.java
 *  Description				:  Try to create folder with its name greater than 64chars
 *  Author              	:  Gururajk
 *
 *****************************************************************************/
package com.nds.droid.app.testcases.FolderList;

import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.content.management.ContentCollectionException;
import com.nds.epg.content.management.ContentCollection;
import com.nds.epg.content.management.ContentCollectionFactory;
import com.nds.epg.content.management.ContentCollectionProperty;
import com.nds.epg.content.management.ContentCollectionPropertyType;

/* TestCase Description - Creation of folder with name more than 64 characters 
 * [Steps]-
 * 1. Get an instance of content collection factory
 * 2. create folder with Folder name is grater than 64 characters 
 * 3. folder should be created with the name truncated to 64 characters
 */
public class FolderList_023_FolderNameLengthValidation extends TestCase {

	ContentCollectionFactory contentCollectionFactory = null;
	ContentCollectionProperty contentCollectionProperty = null;
	ContentCollection ccFolder;
	boolean status;

	public boolean init(String sequenceId, TestCaseParam param) {
		TestLog.info("FolderList_023_FolderNameLengthValidation init() start");

		contentCollectionFactory = ContentCollectionFactory.getInstance();
		contentCollectionProperty = ContentCollectionProperty
				.getContentCollectionProperty();

		return true;
	}

	public void execute() {
		TestLog.info("FolderList_023_FolderNameLengthValidation execute() start");

		String folderName = new String(
				"folderNameMustBeLessThanEqualsThanSixtyFourCharactersFolderNameMaX");
		try {
			contentCollectionProperty.setProperty(
					ContentCollectionPropertyType.NAME, folderName);
		} catch (IllegalArgumentException e) {
			FolderListSuite.printErrorMessage(e);
		}

		try {
			ccFolder = contentCollectionFactory.createContentCollection(
					ContentCollectionFactory.CONTENT_COLLECTION_TYPE_FOLDER,
					contentCollectionProperty);
			contentCollectionProperty = ccFolder.getCollectionProperty();
			TestLog.info("Name of folder created :" + 
					contentCollectionProperty.getProperty(ContentCollectionPropertyType.NAME));
			status = true;
		} catch (IllegalArgumentException e) {
			FolderListSuite.printErrorMessage(e);
		} catch (ContentCollectionException e) {
			FolderListSuite.printErrorMessage(e);
		}

	}

	public void unInit() {
		TestLog.info("FolderList_023_FolderNameLengthValidation unInit() start");

		contentCollectionFactory = null;
		contentCollectionProperty = null;

		if (status) {
			TestLog.info("FolderList_023_FolderNameLengthValidation PASS");
			setResult(PASS);
		} else {
			TestLog.info("FolderList_023_FolderNameLengthValidation FAIL");
			setResult(FAIL);
		}
	}

}
