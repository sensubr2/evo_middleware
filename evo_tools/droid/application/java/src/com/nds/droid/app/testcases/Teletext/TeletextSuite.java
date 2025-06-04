/* ***************************************************************************
 *  Created on Feb 9, 2009
 *  Copyright (c) 2009  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        	: NDS Core EPG Engine
 *  Task/Module Name   :  Teletext
 *  File Name           	:  TeletextSuite.java
 *  Description			: Tuning to service which has teletext data
 *  Author              	:  babug
 *
 *****************************************************************************
 */
 
package com.nds.droid.app.testcases.Teletext;

import com.nds.droid.framework.testapp.Suite;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.app.helper.ParameterExtractor;
import com.nds.droid.app.helper.ServiceSelector;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.appbase.InvalidLocatorException;
import com.nds.epg.si.service.ServiceNotFoundException;
import com.nds.epg.stream.StreamException;
import com.nds.epg.system.SystemManager;

public class TeletextSuite extends Suite {
	
	private TestCaseParam tcp 					= null;
	
	ServiceSelector 		serviceSelector 		= null;

	public void init(TestCaseParam param) {
	
	int channelNumber=-1;
	tcp=param;
		
	TestLog.debug("Entering TeletextSuite: init ");

	try {
				TestLog.debug("serviceSelector = new ServiceSelector()");
				serviceSelector = new ServiceSelector();
				
				channelNumber = ParameterExtractor.getIntParamValue(tcp, "CHANNELNUMBER");

	    			TestLog.debug("channelNumber is : " + channelNumber);
				 
				serviceSelector.tuneToChannel(channelNumber);

				TestLog.debug("wait 30 seconds");
				stall(30000);
				
			}catch (ServiceNotFoundException e) {
			    TestLog.debug("ServiceNotFoundException:"+e.getMessage());
				setResult(FAIL);
			} catch (InvalidLocatorException e) {
			    TestLog.debug("InvalidLocatorException:"+e.getMessage());
				setResult(FAIL);
			} catch (StreamException e) {
			    TestLog.debug("StreamException:"+e.getMessage());
				setResult(FAIL);
			} catch (IllegalArgumentException e) {
			    TestLog.debug("IllegalArgumentException:"+e.getMessage());
				setResult(FAIL);
			}
	}

	public void unInit() {
		TestLog.debug("Entering TeletextSuite: uninit ");
		
		if(serviceSelector != null)
		{
			serviceSelector 	= null;	
		}

	}

}