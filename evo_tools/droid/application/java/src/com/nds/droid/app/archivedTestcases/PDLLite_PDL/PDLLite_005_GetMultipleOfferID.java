/*****************************************************************************
 *  
Copyright (c) 2013  : Cisco Video Technologies India Pvt Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in Cisco Video Technologies India Pvt Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 *****************************************************************************
 *
 * 	 Project Name   	:	 PDLLite         
 * 	 Task/Module Name 	:	 PDL
 * 	 File Name			:	 PDLLite_002_ReqBaseOfferPropOfferId.java            
 * 	 Author				:	 Basawaraj B                  
 * 	 Date				:	 Feb 25, 2015           
 *****************************************************************************/
package com.nds.droid.app.testcases.PDLLite_PDL;

import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.si.event.EventLocator;
import com.nds.epg.xtvsi.IPEvent;

/**
 * Title: Test to perform metadata request for offerID for one PDL asset 
 * (store offerID info in global to be used in further tests)
 *		
 * validation: 1) metadata request send should be success 
 * 2) metadata response should come 
 * 3) in metadata response, metadata request status should be SUCCESS
 * 4) offerID should be valid(non zero) 
 * 5) metadata request destroy should success
 *
 */

public class PDLLite_005_GetMultipleOfferID extends TestCase	{

	private String TN = "PDLLite_005_GetMultipleOfferID, ";
	public static PDLLite_002_ReqBaseOfferInfo offerID = new PDLLite_002_ReqBaseOfferInfo();
	
	public boolean init(String sequenceId, TestCaseParam param) {
		IPEvent locIPEvent;
		EventLocator eventLocator;

		TestLog.info(TN + "looking at index:" + PDLLite_PDLSuite.multiBookingIndices[0]);
		locIPEvent = PDLLite_001_PerformSearchToListPdlAssets.globalPdlIPEvent[PDLLite_PDLSuite.multiBookingIndices[0]];
		eventLocator = locIPEvent.getEventLocator();
		offerID.setOfferList(PDLLite_001_PerformSearchToListPdlAssets.globalPdlIPEvent);
		offerID.getOfferID(eventLocator); // trigger for the first and rest will be taken care
		stall(PDLLite_PDLSuite.WAIT_TIME_20_SEC);
		return true;
	}

	public void execute() {
		int i;
		TestLog.info(TN + "execute start");

		for (i = 0; i < 12; i++)	{
			if (offerID.offerIdList[i] == 0)	{
				break;
			}
		}
		
		if (i == 12)	{
			TestLog.debug(TN + "PASSED");
			setResult(PASS);
		}
		else	{
			TestLog.debug(TN + "FAILED" + "num of ids successfully retrieved: " + i);
			setResult(FAIL);
		}
		
		TestLog.info(TN + "execute end");
	}

	public void unInit() {
		offerID.cleanup();
		TestLog.info(TN + " unInit");
	}
}
