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
 * 	 File Name			:	 PDLLite_003_ReqDeliveryUrlForAnOffer.java            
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
 * Title: Test to perform metadata request for delivery URI for an asset with offerID 
 * (store delivery URI info in global to be used in further tests)
 *		
 * validation: 1) metadata request send should be success 
 * 2) metadata response should come 
 * 3) in metadata response, metadata request status should be SUCCESS 
 * 4) deluvery uri should be valid one(non null)
 * 5) metadata request destroy should be success
 *
 */

public class PDLLite_006_GetMultipleURI extends TestCase	{

	private String TN = "PDLLite_006_GetMultipleURI, ";
	public static PDLLite_003_ReqDeliveryUrlForAnOffer uri = new PDLLite_003_ReqDeliveryUrlForAnOffer();

	public boolean init(String sequenceId, TestCaseParam param) {
		IPEvent locIPEvent;
		EventLocator eventLocator;

		locIPEvent = PDLLite_001_PerformSearchToListPdlAssets.globalPdlIPEvent[PDLLite_PDLSuite.multiBookingIndices[0]];		
		eventLocator = locIPEvent.getEventLocator();
		uri.setOfferList(PDLLite_001_PerformSearchToListPdlAssets.globalPdlIPEvent);
		uri.getURI(eventLocator, PDLLite_005_GetMultipleOfferID.offerID.offerIdList[0]);
		
		stall(PDLLite_PDLSuite.WAIT_TIME_20_SEC);
		return true;
	}

	public void execute() {
		int i;
		TestLog.info(TN + "execute start");

		for (i = 0; i < 12; i++)	{
			if (uri.uriList[i] == null)	{
				break;
			}
		}
		
		if (i == 12)	{
			TestLog.debug(TN + "PASSED");
			setResult(PASS);
		}
		else	{
			TestLog.debug(TN + "FAILED" + "num of uri successfully retrieved: " + i);
			setResult(FAIL);
		}
		
		TestLog.info(TN + "execute end");
	}

	public void unInit() {
		uri.cleanup();
		TestLog.info(TN + " unInit");
	}
}
	