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
 *  File Name           	:  FolderList_068_TryToSetFolderInBookingOptnWithNullInput.java
 *  Description				:  Set folder in booking option with null input
 *  Author              	:  Gururajk
 *
 *****************************************************************************/
package com.nds.droid.app.testcases.FolderList;

import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.appbase.EPGTime;
import com.nds.epg.content.management.ContentCollection;
import com.nds.epg.content.management.Folder;
import com.nds.epg.xtvsi.BookingOptions;
import com.nds.epg.xtvsi.BookingType;
import com.nds.epg.xtvsi.DiskStoreType;
import com.nds.epg.xtvsi.ManualRecordFrequency;

public class FolderList_068_TryToSetFolderInBookingOptnWithNullInput extends TestCase {

	boolean status;
	TestCaseParam tcp;
    ContentCollection ccFolder;
    final int WAIT_TIME_OF_6_MINS = 6 * 60 * 1000;
	
	public boolean init(String sequenceId, TestCaseParam param) {
		TestLog.info("FolderList_068_TryToSetFolderInBookingOptnWithNullInput Inside init");
		
		tcp = param;
		
		return true;
	}
	
	public void execute() {		
		TestLog.info("FolderList_068_TryToSetFolderInBookingOptnWithNullInput Inside execute");
		
		BookingOptions bookingOptns = null;

		/* Get an instance of booking options */ 
		bookingOptns = BookingOptions.getBookingOptions();
		
		/* Set booking options */ 
		bookingOptns.setBookingType(BookingType.MANUAL_RECORD);
		bookingOptns.setDiskStoringType(DiskStoreType.RESIDENT);
		bookingOptns.setManualRecordFrequency(ManualRecordFrequency.ONCE);
		bookingOptns.setManualRecordStartTime(EPGTime.getUTCCurrentTime());
		bookingOptns.setManualRecordDuration(WAIT_TIME_OF_6_MINS);
		bookingOptns.setManualRecordEndTime(EPGTime.getUTCCurrentTime() + (WAIT_TIME_OF_6_MINS));
		try {
			bookingOptns.setFolder((Folder) ccFolder);
		}  catch (Exception e) {
			FolderListSuite.printErrorMessage(e);
			status=true;
		}
	}

	public void unInit() {
		TestLog.info("FolderList_068_TryToSetFolderInBookingOptnWithNullInput uninit");
		if(status) {
			TestLog.info("FolderList_068_TryToSetFolderInBookingOptnWithNullInput PASS");
			setResult(PASS);
		} else {
			TestLog.info("FolderList_068_TryToSetFolderInBookingOptnWithNullInput FAIL");
			setResult(FAIL);
		}
	}
}
