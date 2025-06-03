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
 *  File Name           	:  FolderList_048_TryToSetFolderPorpertyTypeLockEnabledAndValueBeingString.java
 *  Description				:  Set folder prop type with lock enabled bt value being string
 *  Author              	:  Gururajk
 *
 *****************************************************************************/
package com.nds.droid.app.testcases.FolderList;

import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.content.management.ContentCollection;
import com.nds.epg.content.management.ContentCollectionProperty;
import com.nds.epg.content.management.ContentCollectionPropertyType;

/**
 * [Steps]-
 * 1. Get an instance of content collection property
 * 2. then try to set property type lock enabled with value being string    
 */
public class FolderList_048_TryToSetFolderPorpertyTypeLockEnabledAndValueBeingString extends TestCase{

	boolean status;
	TestCaseParam tcp;
    ContentCollectionProperty ccProperty;
    ContentCollection ccFolder;
    String folderName = new String("Tc40");
	
	public boolean init(String sequenceId, TestCaseParam param) {
		TestLog.info("FolderList_048_TryToSetFolderPorpertyTypeLockEnabledAndValueBeingString Inside init");
		tcp = param;
		ccProperty = ContentCollectionProperty.getContentCollectionProperty();
	
		return true;
	}
	
	public void execute() {
		TestLog.info("FolderList_048_TryToSetFolderPorpertyTypeLockEnabledAndValueBeingString Inside execute");
		try {
			/*Passing boolean folderName argument */
			ccProperty.setProperty(ContentCollectionPropertyType.LOCK_ENABLED, folderName);
			
		} catch (IllegalArgumentException e){
			FolderListSuite.printErrorMessage(e);
			status = true;
		}
		
	}

	public void unInit() {
		TestLog.info("FolderList_048_TryToSetFolderPorpertyTypeLockEnabledAndValueBeingString Inside uninit");
		if(status) {
			TestLog.info("FolderList_048_TryToSetFolderPorpertyTypeLockEnabledAndValueBeingString PASS");
			setResult(PASS);
		} else {
			TestLog.info("FolderList_048_TryToSetFolderPorpertyTypeLockEnabledAndValueBeingString FAIL");
			setResult(FAIL);
		}
		
	}

}
