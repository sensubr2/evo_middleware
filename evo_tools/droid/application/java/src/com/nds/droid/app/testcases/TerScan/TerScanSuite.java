/*****************************************************************************
*  Copyright (c) 2010       : CISCO
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in CISCO without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or  issued  to any third party.
******************************************************************************
*
*  Project Name         : Evolution PVR Metadata
*  Task/Module Name     : TerScan
*  File Name            : TerScanSuite
*  Author               :
*  Originated           :
*  Description          : Testing terrestrial auto scan
*
******************************************************************************/

package com.nds.droid.app.testcases.TerScan;

import com.nds.droid.framework.testapp.Suite;
import com.nds.droid.framework.testapp.TestCaseParam;

public class TerScanSuite extends Suite {

	/** Wait before starting execution of any test cases */
	public static int DEFAULT_INITIAL_WAIT;

	/** Wait until scanning completes */
	public static int TER_SCAN_WAIT_600_SEC = 600000;

	/** Wait until delete completes */
	public static int TER_SCAN_WAIT_10_SEC = 10000;

	/** End the wait time after getting the call back */
	public static int END_WAIT = 2000;

	/** Service index to Tune */
	public static int DEFAULT_SERVICE_INDEX = 0;

	public void init(TestCaseParam param) {

	}

	public void unInit() {

	}
}
