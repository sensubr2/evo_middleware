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
 * 	 File Name			:	 PDLLiteHelper.java            
 * 	 Author				:	 Basawaraj B                  
 * 	 Date				:	 March 13, 2015           
 *****************************************************************************/
package com.nds.droid.app.testcases.PDLLite;


import com.nds.droid.framework.util.TestLog;
import com.nds.epg.ppm.PlannerException;
import com.nds.epg.ppm.PlannerRequest;

/*
 * common methods are maintained here which are used in PDLLite tests 
 */
public class PDLLiteHelper {

	private static String curentClassName = "PDLLiteHelper, ";
	
	
	public boolean destroyPlannerRequest(PlannerRequest plannerRequest) {
		try {
			plannerRequest.destroy();
			return true;
		} catch (PlannerException e) {
			TestLog.info(curentClassName
					+ " destroyPlannerRequest()  :PlannerException "
					+ e.getMessageId());
			e.printStackTrace();
			return false;
		}
	}
}