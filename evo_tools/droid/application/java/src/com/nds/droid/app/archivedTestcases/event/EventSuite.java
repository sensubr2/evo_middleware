package com.nds.droid.app.testcases.event;

import com.nds.droid.app.helper.CFGDataHelper;
import com.nds.droid.app.helper.ServiceSelector;
import com.nds.droid.framework.testapp.Suite;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.appbase.InvalidLocatorException;
import com.nds.epg.si.service.ServiceNotFoundException;
import com.nds.epg.stream.StreamException;

public class EventSuite  extends Suite{
	
	public static final int GET_MAX_NUMBER_OF_EVENT_FOR_PF_VALIDATION = 3;
	
	public void init(TestCaseParam param) {
		
		TestLog.debug("inside init of event Suite");
		ServiceSelector serviceSelector = new ServiceSelector();
		CFGDataHelper cfg = new CFGDataHelper();
		int default_service = cfg.getActTS_Default_Service();
		try {			
			serviceSelector.tuneToChannel(default_service);
		} catch (IllegalArgumentException e) {
		
			e.printStackTrace();
		} catch (ServiceNotFoundException e) {
		
			e.printStackTrace();
		} catch (InvalidLocatorException e) {
	
			e.printStackTrace();
		} catch (StreamException e) {
	
			e.printStackTrace();
		}
		stall(30000);
	}

	
	public void unInit() {
		
		TestLog.debug("inside uninit of event suite");
		
	}

}
