/* ***************************************************************************
 *   Copyright (c) 2009  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  NDS Core EPG Engine
 *  Task/Module Name    :  SiganlLock
 *  File Name           :  SignalLockSuite.java
 *  Author              :  ashwinn
 *
 *****************************************************************************
 */
 
package com.nds.droid.app.testcases.SignalLock;

import java.io.IOException;
import com.nds.droid.framework.testapp.Suite;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.droid.DroidConfig;	

public class SignalLockSuite extends Suite {

	public static int invalidTransportStreamIndex = 0;
	public void init(TestCaseParam param) {
		// TODO Auto-generated method stub
		
		int status = 0;
		
		DroidConfig droidcfg = new DroidConfig(); 
		try {
			status = droidcfg.openDroidCfgFile();
			TestLog.debug("status while file opening is = " + status);
			
			invalidTransportStreamIndex = droidcfg.getInteger("SIGNALLOCK", "INVALID_TS_INDEX");			
			TestLog.debug("parameter read from file invalidTransportStreamIndex = " + invalidTransportStreamIndex);
			
			status = droidcfg.closeFile();			
			TestLog.debug("status while file closing is = " + status);
			
		} catch (IOException e) {
			TestLog.debug("IO exception got in suite init");
			// TODO Auto-generated catch block
			e.printStackTrace();
		} catch (InvalidParameterException e) {
			// TODO Auto-generated catch block
			TestLog.debug("InvalidParameterException got in suite init");
			e.printStackTrace();
		}		
		stall(120000);

	}

	public void unInit() {
		// TODO Auto-generated method stub

	}

}

