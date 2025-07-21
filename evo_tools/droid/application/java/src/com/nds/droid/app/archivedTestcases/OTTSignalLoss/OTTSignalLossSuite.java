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
 *  Author              :  neetan
 *
 *****************************************************************************
 */
 
package com.nds.droid.app.testcases.OTTSignalLoss;

import com.nds.droid.framework.testapp.Suite;
import com.nds.droid.framework.testapp.TestCaseParam;

public class OTTSignalLossSuite extends Suite {

	public void init(TestCaseParam param) {
		
		stall(60000);

	}

	public void unInit() {
		

	}

}

