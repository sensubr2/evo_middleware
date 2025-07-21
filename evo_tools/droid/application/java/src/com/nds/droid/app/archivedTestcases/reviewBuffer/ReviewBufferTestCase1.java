package com.nds.droid.app.testcases.reviewBuffer;

import com.nds.core.FeatureNotSupportedException;
import com.nds.droid.app.helper.ServiceSelector;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.appbase.InvalidLocatorException;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.servicequery.EnhancedServiceFilter;
import com.nds.epg.si.service.InvalidServiceFilterException;
import com.nds.epg.si.service.Service;
import com.nds.epg.si.service.ServiceList;
import com.nds.epg.si.service.ServiceLocator;
import com.nds.epg.si.service.ServiceNotFoundException;
import com.nds.epg.stream.StreamException;
import com.nds.epg.stream.StreamManager;
import com.nds.epg.stream.StreamRBListener;

/*Tune to a service, check for review buffer has started after 10 seconds*/

public class ReviewBufferTestCase1 extends TestCase implements StreamRBListener,ReviewBufferParams    {

	ServiceSelector serviceSelector = null;
	private StreamManager streamManager;
	private ServiceList serviceList = null;
	private int index = 0;
	Service service;
	private int serviceFilter;
	ServiceLocator serviceLocator = null;
    private boolean passstatus;
	
    public boolean init(String sequenceId, TestCaseParam param) {
		try {
			TestLog.debug("Reviewbuffer Test case 1 Init() : Start");
		
			serviceFilter = EnhancedServiceFilter.SVC_TYPE_DIGITAL_TV_MASK;
			serviceSelector = new ServiceSelector();
			serviceList = serviceSelector.createServiceList(serviceFilter);
			streamManager = StreamManager.getInstance();
			service = (Service) serviceList.getCurrentElement();
			serviceLocator = service.getServiceLocator();
		} catch (InvalidServiceFilterException e) {
		  	TestLog.debug(" InvalidServiceFilterException "); }
		 catch (FeatureNotSupportedException e) {
			TestLog.debug(" FeatureNotSupportedException ");
			e.printStackTrace();
		} catch (InvalidParameterException e) {
			TestLog.debug(" InvalidParameterException ");
			e.printStackTrace();
		}
		catch (Exception e) {
			TestLog.debug("Exception caught in init");
			return false;
		}	
		TestLog.debug("Reviewbuffer Test case 1 Init() : End");
		return true;
	}

	public void execute() {
		TestLog.debug("Reviewbuffer Test case 1 execute() : Start");

		try {
			if (!serviceList.isEmpty()) {
				TestLog.debug("service list size:" + serviceList.size());
				index = serviceList.findService(serviceLocator);
				TestLog.debug("Found at " + index);
				TestLog.debug("Registering RB_LISTENER:");
				streamManager.registerListener(StreamRBListener.RB_LISTENER,
						this);
				TestLog.debug("Tuning to channel by index:");
				serviceSelector.tuneToChannelByIndex(index);
				/* Extra 5 seconds for Time manage */
				stall(stall15);
			} else { 
				TestLog.debug("Empty service list");
			}
			
			
		} catch (InvalidLocatorException e) {
			TestLog.debug("InvalidLocatorException");
			e.printStackTrace();
		} catch (StreamException e) {
			TestLog.debug("StreamException "+e.getMessageId());
			e.printStackTrace();
		} catch (InvalidParameterException e) {
			TestLog.debug("InvalidParameterException");
			e.printStackTrace();
		} catch (IllegalArgumentException e) {
			TestLog.debug("IllegalArgumentException");
			e.printStackTrace();
		} catch (ServiceNotFoundException e) {
			TestLog.debug("ServiceNotFoundException");
			setResult(FAIL);
			e.printStackTrace();
		}
		TestLog.debug("Reviewbuffer Test case 1 execute() : End");
	}
  
	public void rbStateChanged(int newState) {
		TestLog.debug("Reviewbuffer Test case 1 :Inside RBCallBack and newstate:" + newState);
		if (newState == RB_STARTED) {
			TestLog.debug("RB started");
			passstatus=true;
			stall(0);
		} else {
			TestLog.debug("RB not started");
			passstatus=false;
		}
	}

	public void unInit() {
		TestLog.debug("Reviewbuffer Test case 1 unInit() : Start");
        if(passstatus==true)
        {
        	setResult(PASS);
        }
        else
        {
        	setResult(FAIL);
        }
		try {
			streamManager
					.deRegisterListener(StreamRBListener.RB_LISTENER, this);
			
		} catch (Exception e) {
			TestLog.debug("Exception caught");
		}
		serviceSelector = null;
		streamManager = null;
		serviceList = null;
		serviceLocator = null;
		TestLog.debug("Reviewbuffer Test case 1 unInit() : End");
	}
	
	
}