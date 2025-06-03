/* ***************************************************************************
 * Copyright (c) 2009  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  Droid
 *  Task/Module Name    :  EITSC GridWindow Testcases
 *  File Name           :  EitScSuite.java
 *  Author              :  Manjunath
 *
 *****************************************************************************
 */
 
package com.nds.droid.app.testcases.EitSc;

import com.nds.droid.framework.testapp.Suite;
import com.nds.droid.framework.testapp.TestCaseParam;

public class EitScSuite extends Suite {

	public void init(TestCaseParam param) {
		// Waiting to complete EIT acquisition before starting GridWindow TCs
		stall(600000);
	}

	public void unInit() {
		// TODO Auto-generated method stub
	}

}

