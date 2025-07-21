/* ***************************************************************************
 *  Created on Feb 9, 2009
 *  Copyright (c) 2009  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 *****************************************************************************
 *
 *  Project Name			:  NDS Core EPG Engine
 *  Task/Module Name		:  ParentalLock
 *  File Name				:  ParentalLocksuite.java
 *  Author				:  tusharp
 *
 ****************************************************************************/
 
package com.nds.droid.app.testcases.ParentalLock;

import com.nds.droid.app.helper.ParameterExtractor;
import com.nds.droid.framework.testapp.Suite;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;

public class ParentalLockSuite extends Suite {
	public static int highParentalService = 0;
	public static int lowParentalService = 0;
	public static int ftaService = 0;
	public static int blockService = 0;
	public static byte[] defaultPassword = new byte[4];
	public static byte[] newPassword = new byte[4];
	
	public void init(TestCaseParam param) {
		try {
			/* Get the pseudo channel number or logical channel number from suite param*/
			highParentalService = ParameterExtractor.getIntParamValue(param, "high_parental");
			lowParentalService = ParameterExtractor.getIntParamValue(param, "low_parental");
			ftaService = ParameterExtractor.getIntParamValue(param, "FTA_service");
			blockService = ParameterExtractor.getIntParamValue(param, "block_Service");
			
			TestLog.debug("[ParentalLockSuite][init()] pseudoNumber highParentalService service = "
					+highParentalService);
			TestLog.debug("[ParentalLockSuite][init()] pseudoNumber lowParentalService service = "
					+lowParentalService);
			TestLog.debug("[ParentalLockSuite][init()] pseudoNumber ftaService = "
					+ftaService);
			TestLog.debug("[ParentalLockSuite][init()] pseudoNumber blockService = "
					+blockService);
			
			/* Get the default pin number from suite param*/
			defaultPassword[0] = (byte) (48 + ParameterExtractor.getIntParamValue(param, "DEFAULT_PASSWORD"));
			defaultPassword[1] = (byte) (48 + ParameterExtractor.getIntParamValue(param, "DEFAULT_PASSWORD"));
			defaultPassword[2] = (byte) (48 + ParameterExtractor.getIntParamValue(param, "DEFAULT_PASSWORD"));
			defaultPassword[3] = (byte) (48 + ParameterExtractor.getIntParamValue(param, "DEFAULT_PASSWORD"));
			
			TestLog.debug("[ParentalLockSuite][init()] defaultPassword = " +defaultPassword);
			
			/* Get the new pin number from suite param*/
			newPassword[0] = (byte) (48 + ParameterExtractor.getIntParamValue(param, "NEW_PASSWORD"));
			newPassword[1] = (byte) (48 + ParameterExtractor.getIntParamValue(param, "NEW_PASSWORD"));
			newPassword[2] = (byte) (48 + ParameterExtractor.getIntParamValue(param, "NEW_PASSWORD"));
			newPassword[3] = (byte) (48 + ParameterExtractor.getIntParamValue(param, "NEW_PASSWORD"));
			
			TestLog.debug("[ParentalLockSuite][init()] newPassword = " +newPassword);
			
		} catch (IllegalArgumentException e) {
			TestLog.debug("[ParentalLockSuite][init()] Exception Caught:IllegalArgumentException "
					+e.getMessage());
		}
		
		stall(60000);

	}

	public void unInit() {
		// TODO Auto-generated method stub

	}

}
