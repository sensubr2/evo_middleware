package com.nds.droid.app.testcases.NegativeSIData;

import com.nds.core.ip.IPDiagnostics;
import com.nds.core.ip.IPException;
import com.nds.core.ip.IPManager;
import com.nds.droid.app.helper.TimerListener;
import com.nds.droid.app.helper.TimerManager;
import com.nds.droid.framework.testapp.Suite;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.appbase.EPGTime;
import com.nds.epg.appbase.InvalidParameterException;
/**
 * Suite class for all negative SI data .
 * Check the IP condition is up as pre condition. 
 * 
 * (Used for Negative Guide)
 * 
 * @author Subrata Saha
 *
 */
public class NegativeSIDataSuite extends Suite implements TimerListener{

	private String testClassName = "NegativeSIDataSuite , ";
	
	private static final int WAIT_TIME_10_SEC = 10000;
	private static final int WAIT_TIME_30_SEC = 30000;
	
	private int ipStatus = 0;	
	
	public void init(TestCaseParam param) {
		TestLog.debug("Inside NegativeSIDataSuite : init");
		
		ipStatus = getIPConnectionStatus();
		TestLog.info(testClassName + "init, ipStatus: " + ipStatus);
		
		if(ipStatus == IPDiagnostics.IP_STATUS_SUCCESS) {
			TestLog.info(testClassName + "init, IP_STATUS_SUCCESS");			
		}else {
			TimerManager timerManager = new TimerManager();
			try {
				timerManager.registerTimerListener(this);
				TestLog.info(testClassName + "init, before setWaitTime getUTCCurrentTime = " + EPGTime.getUTCCurrentTime());
			
				timerManager.setWaitTime(WAIT_TIME_30_SEC);
				TestLog.info(testClassName + "init, after  setWaitTime getUTCCurrentTime = " + EPGTime.getUTCCurrentTime());
				
			} catch (InvalidParameterException e) {
				TestLog.info(testClassName + "init, InvalidParameterException for registerTimerListener");				
			}			
		}

		// wait time 30 sec for setting standby modes to NVRAM and service list population
		stall(WAIT_TIME_30_SEC);
	}

	public void unInit() {
		TestLog.debug("Inside NegativeSIDataSuite : unInit");
	}
	
	public void waitTimeComplete() {
		TestLog.info(testClassName + "waitTimeComplete, start getUTCCurrentTime = " + EPGTime.getUTCCurrentTime());
		
		ipStatus = getIPConnectionStatus();
		TestLog.info(testClassName + "waitTimeComplete, ipStatus = " + ipStatus);

		if((ipStatus == IPDiagnostics.IP_STATUS_SUCCESS)){
			TestLog.info(testClassName + "waitTimeComplete, Got IP !!");
		}else {
			TestLog.info(testClassName + "waitTimeComplete, either IP not yet acquired OR PVR_MODE not yet ready, wait for some more time");
			stall(WAIT_TIME_10_SEC);
		}

		TestLog.info(testClassName + "waitTimeComplete, end");		
	}
	
	private int getIPConnectionStatus() {
		int ipConnStatus = -1;
		
		TestLog.info(testClassName + "getIPConnectionStatus, start");		
		
		IPManager ipManager = IPManager.getInstance();
		IPDiagnostics ipDiagnostic;
		try {
			ipDiagnostic = ipManager.getIPDiagnostics();
			ipConnStatus = ipDiagnostic.getIPConnectionStatus();
		} catch (IPException e) {
			TestLog.info(testClassName + "getIPConnectionStatus, getIPDiagnostics/getIPConnectionStatus IPException e.getMessage = " + e.getMessage() + "!!!!");			
		}
		
		TestLog.info(testClassName + "getIPConnectionStatus, ipConnStatus = " + ipConnStatus+"getIPConnectionStatus, end");
		
		return ipConnStatus;		
	}
	
}
