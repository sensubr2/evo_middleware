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
 *  File Name           	:  FolderList_024_MaxNoOfFoldersCreation.java
 *  Description				:  Try to create more than 64 (Max no allowed)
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
import com.nds.epg.content.management.Folder;

/* TestCase Description - 
 * [Steps]-
 * 1. Try to create 65 folders in loop
 * 2. it should throw Exception when 65th folder creation is attempted
 */
public class FolderList_024_MaxNoOfFoldersCreation extends TestCase {

	private ContentCollectionFactory contentCollectionFactory = null;
	ContentCollectionProperty contentCollectionProperty = null;
	ContentCollectionProperty ccProperty = null;
	ContentCollection contentCollection = null;

	String folderNames[] = new String[65];
	private Folder folder = null;
	int cnt = 0;
	private boolean status;
	
	public boolean init(String sequenceId, TestCaseParam param) {
		TestLog.info("FolderList_024_MaxNoOfFoldersCreation init() start");

		contentCollectionFactory = ContentCollectionFactory.getInstance();
		ccProperty = ContentCollectionProperty.getContentCollectionProperty();

		return true;
	}

	public void execute() {
		TestLog.info("FolderList_024_MaxNoOfFoldersCreation execute() start");

		folderNames[0] = new String("FolderTC15x1");
		folderNames[1] = new String("FolderTC15x2");
		folderNames[2] = new String("FolderTC15x3");
		folderNames[3] = new String("FolderTC15x4");
		folderNames[4] = new String("FolderTC15x5");
		folderNames[5] = new String("FolderTC15x6");
		folderNames[6] = new String("FolderTC15x7");
		folderNames[7] = new String("FolderTC15x8");
		folderNames[8] = new String("FolderTC15x9");
		folderNames[9] = new String("FolderTC15x10");
		folderNames[10] = new String("FolderTC15x11");
		folderNames[11] = new String("FolderTC15x12");
		folderNames[12] = new String("FolderTC15x13");
		folderNames[13] = new String("FolderTC15x14");
		folderNames[14] = new String("FolderTC15x15");
		folderNames[15] = new String("FolderTC15x16");
		folderNames[16] = new String("FolderTC15x17");
		folderNames[17] = new String("FolderTC15x18");
		folderNames[18] = new String("FolderTC15x19");
		folderNames[19] = new String("FolderTC15x20");
		folderNames[20] = new String("FolderTC15x21");
		folderNames[21] = new String("FolderTC15x22");
		folderNames[22] = new String("FolderTC15x23");
		folderNames[23] = new String("FolderTC15x24");
		folderNames[24] = new String("FolderTC15x25");
		folderNames[25] = new String("FolderTC15x26");
		folderNames[26] = new String("FolderTC15x27");
		folderNames[27] = new String("FolderTC15x28");
		folderNames[28] = new String("FolderTC15x29");
		folderNames[29] = new String("FolderTC15x30");
		folderNames[30] = new String("FolderTC15x31");
		folderNames[31] = new String("FolderTC15x32");
		folderNames[32] = new String("FolderTC15x33");
		folderNames[33] = new String("FolderTC15x34");
		folderNames[34] = new String("FolderTC15x35");
		folderNames[35] = new String("FolderTC15x36");
		folderNames[36] = new String("FolderTC15x37");
		folderNames[37] = new String("FolderTC15x38");
		folderNames[38] = new String("FolderTC15x39");
		folderNames[39] = new String("FolderTC15x40");
		folderNames[40] = new String("FolderTC15x41");
		folderNames[41] = new String("FolderTC15x42");
		folderNames[42] = new String("FolderTC15x43");
		folderNames[43] = new String("FolderTC15x44");
		folderNames[44] = new String("FolderTC15x45");
		folderNames[45] = new String("FolderTC15x46");
		folderNames[46] = new String("FolderTC15x47");
		folderNames[47] = new String("FolderTC15x48");
		folderNames[48] = new String("FolderTC15x49");
		folderNames[49] = new String("FolderTC15x50");
		folderNames[50] = new String("FolderTC15x51");
		folderNames[51] = new String("FolderTC15x52");
		folderNames[52] = new String("FolderTC15x53");
		folderNames[53] = new String("FolderTC15x54");
		folderNames[54] = new String("FolderTC15x55");
		folderNames[55] = new String("FolderTC15x56");
		folderNames[56] = new String("FolderTC15x57");
		folderNames[57] = new String("FolderTC15x58");
		folderNames[58] = new String("FolderTC15x59");
		folderNames[59] = new String("FolderTC15x60");
		folderNames[60] = new String("FolderTC15x61");
		folderNames[61] = new String("FolderTC15x62");
		folderNames[62] = new String("FolderTC15x63");
		folderNames[63] = new String("FolderTC15x64");
		
		while(cnt < 64) {
			String folderName = folderNames[cnt];
			folder = (Folder) getContentCollection(folderName);
			if(folder != null) {
				ccProperty = folder.getCollectionProperty();
				TestLog.info("checking content in folder1 : " + ccProperty.getProperty(ContentCollectionPropertyType.NAME));
			}
			cnt++;
		}
		
		String folderName1 = new String("FolderTC15x65");
		folder = (Folder) getContentCollection(folderName1);
		if(folder != null) {
			TestLog.info("Unexpected: checking content in folder1 : " + folder.isEmpty());
		} else {
			TestLog.info("Expected: 65th folder creation failed");
			status = true;
		}
	}

	ContentCollection getContentCollection(String folderName) {
		TestLog.info("FolderList_024_MaxNoOfFoldersCreation getContentCollection() start");

		contentCollectionProperty = null;
		contentCollection = null;

		contentCollectionProperty = ContentCollectionProperty
				.getContentCollectionProperty();

		try {
			contentCollectionProperty.setProperty(
					ContentCollectionPropertyType.NAME, folderName);

			contentCollection = contentCollectionFactory
					.createContentCollection(
							ContentCollectionFactory.CONTENT_COLLECTION_TYPE_FOLDER,
							contentCollectionProperty);
		} catch (IllegalArgumentException e) {
			FolderListSuite.printErrorMessage(e);
		} catch (ContentCollectionException e) {
			FolderListSuite.printErrorMessage(e);
		}

		return contentCollection;
	}

	public void unInit() {
		TestLog.info("FolderList_024_MaxNoOfFoldersCreation unInit() start");

		contentCollectionFactory = null;

		if (status) {
			TestLog.info("FolderList_024_MaxNoOfFoldersCreation PASS");
			setResult(PASS);
		} else {
			TestLog.info("FolderList_024_MaxNoOfFoldersCreation FAIL");
			setResult(FAIL);
		}
	}

}
