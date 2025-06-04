package com.nds.droid.app.testcases.reviewBuffer;

import com.nds.core.FeatureNotSupportedException;
import com.nds.droid.app.helper.ServiceSelector;
import com.nds.droid.app.helper.TimerListener;
import com.nds.droid.app.helper.TimerManager;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.appbase.InvalidLocatorException;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.servicequery.EnhancedServiceFilter;
import com.nds.epg.si.service.InvalidServiceException;
import com.nds.epg.si.service.InvalidServiceFilterException;
import com.nds.epg.si.service.Service;
import com.nds.epg.si.service.ServiceList;
import com.nds.epg.si.service.ServiceLocator;
import com.nds.epg.si.service.ServiceNotFoundException;
import com.nds.epg.stream.StreamException;
import com.nds.epg.stream.StreamManager;
import com.nds.epg.stream.StreamRBListener;

/*From current service after 10 seconds go to another service, then go back to previous service check for RB*/

public class ReviewBufferTestCase13 extends TestCase implements
		StreamRBListener, TimerListener,ReviewBufferParams {

	ServiceSelector serviceSelector = null;
	private StreamManager streamManager;
	private ServiceList serviceList = null;
	private int index = 0;
	Service service;
	private int serviceFilter;
	ServiceLocator serviceLocator = null;
	private boolean serviceTwo = false;
	private boolean tuneChannel = false;
	private TimerManager timer = TimerManager.getInstace();
	private boolean passstatus;   

	public boolean init(String sequenceId, TestCaseParam param) {
		try {
			TestLog.debug("Reviewbuffer Test case 13 Init() : Start");

			serviceFilter = EnhancedServiceFilter.SVC_TYPE_DIGITAL_TV_MASK;
			serviceSelector = new ServiceSelector();
			serviceList = serviceSelector.createServiceList(serviceFilter);
			streamManager = StreamManager.getInstance();
			service = (Service) serviceList.getCurrentElement();
			serviceLocator = service.getServiceLocator();
			if (!serviceList.isEmpty() && (!tuneChannel)) {
				TestLog.debug("service list size:" + serviceList.size());
				index = serviceList.findService(serviceLocator);
				TestLog.debug("Found at " + index);
				TestLog.debug("Tuning to channel by index:");
				serviceSelector.tuneToChannelByIndex(index);
				/* Extra 5 seconds for Time manage */
				stall(stall15);

				// Wait for 10 seconds before tuning to second service
				timer.registerTimerListener(this);
				timer.setWaitTime(stall1);

			} else {
				TestLog.debug("Empty service list");
			}
		} catch (InvalidServiceFilterException e) {
			TestLog.debug(" InvalidServiceFilterException "+e.getMessageId());
			e.printStackTrace();
		} catch (IllegalArgumentException e) {
			TestLog.debug(" IllegalArgumentException ");
			e.printStackTrace();
		} catch (ServiceNotFoundException e) {
			TestLog.debug(" ServiceNotFoundException "+e.getMessageId());
			e.printStackTrace();
		} catch (InvalidLocatorException e) {
			TestLog.debug(" InvalidLocatorException ");
			e.printStackTrace();
		} catch (StreamException e) {
			TestLog.debug(" StreamException "+e.getMessageId());
			e.printStackTrace();
		} catch (FeatureNotSupportedException e) {
			TestLog.debug(" FeatureNotSupportedException ");
			e.printStackTrace();
		} catch (InvalidParameterException e) {
			TestLog.debug(" InvalidParameterException ");
			e.printStackTrace();
		}
		TestLog.debug("Reviewbuffer Test case 13 Init() : End");
		return true;
	}

	public void execute() {
		TestLog.debug("Reviewbuffer Test case 13 execute() : Start");

		try {
			if (serviceTwo) {
				TestLog.debug("Registering RB_LISTENER:");
				streamManager.registerListener(StreamRBListener.RB_LISTENER,
						this);
				serviceSelector.tuneToChannelByIndex(index);
				tuneChannel = true;
				TestLog.debug("[Inside Execute] Current ChannelNumber is: "
						+ serviceSelector.getCurrentChannelNumber());
				stall(stall15);
			}
		} catch (IllegalArgumentException e) {
			TestLog.debug(" IllegalArgumentException ");
			e.printStackTrace();
		} catch (ServiceNotFoundException e) {
			TestLog.debug(" ServiceNotFoundException "+e.getMessageId());
			e.printStackTrace();
		} catch (InvalidLocatorException e) {
			TestLog.debug(" InvalidLocatorException ");
			e.printStackTrace();
		} catch (StreamException e) {
			TestLog.debug(" StreamException "+e.getMessageId());
			e.printStackTrace();
		} catch (InvalidParameterException e) {
			TestLog.debug(" InvalidParameterException ");
			e.printStackTrace();
		}
		TestLog.debug("Reviewbuffer Test case 13 execute() : End");
	}

	public void rbStateChanged(int newState) {
		TestLog.debug("Reviewbuffer Test case 13 : Inside RBCallBack and newstate: " + newState);

		if (newState == RB_STARTED) {
			TestLog.debug("Review Buffer started");
			passstatus=true;
			stall(0);
		} else {
			TestLog.debug("RB not started");
			passstatus=false;
		}
	}

	public void unInit() {
		TestLog.debug("Reviewbuffer Test case 13 unInit() : Start");
        if(passstatus==true)
        {
        	setResult(PASS);
        }
        else
        {
        	setResult(FAIL);
        }
		try {
			serviceSelector.channelUp();
			streamManager
					.deRegisterListener(StreamRBListener.RB_LISTENER, this);
		} catch (StreamException e) {
			TestLog.debug(" StreamException "+e.getMessageId());
			e.printStackTrace();
		} catch (IllegalArgumentException e) {
			TestLog.debug("IllegalArgumentException");
			e.printStackTrace();
		} catch (InvalidParameterException e) {
			TestLog.debug("InvalidParameterException");
			e.printStackTrace();
		} catch (ServiceNotFoundException e) {
			TestLog.debug("ServiceNotFoundException "+e.getMessageId());
			e.printStackTrace();
		} catch (InvalidLocatorException e) {
			TestLog.debug("InvalidLocatorException");
			e.printStackTrace();
		} catch (InvalidServiceException e) {
			TestLog.debug("InvalidServiceException "+e.getMessageId());
			e.printStackTrace();
		}
		serviceSelector = null;
		streamManager = null;
		serviceLocator = null;
		serviceList = null;
		TestLog.debug("Reviewbuffer Test case 13 unInit() : End");
	}

	public void waitTimeComplete() {
		TestLog.debug("Reviewbuffer Test case 13 waitTimecomplete");
		if (index == 0) {
			try {
				serviceSelector.channelUp();
				timer.deRegisterTimerListener(this);
				stall(stall1);
			} catch (InvalidLocatorException e) {
				TestLog.info("Err: InvalidLocatorException" + e.getMessage()
						+ e.getMessageId());
				setResult(FAIL);

			} catch (StreamException e) {
				TestLog.info("Err: StreamException" + e.getMessage()+" "
						+ e.getMessageId());
				setResult(FAIL);

			} catch (ServiceNotFoundException e) {
				TestLog.info("Err: ServiceNotFoundException" + e.getMessage()+" "
						+ e.getMessageId());
				setResult(FAIL);

			} catch (InvalidServiceException e) {
				TestLog.info("Err: InvalidServiceException" + e.getMessage()+" "
						+ e.getMessageId());
				setResult(FAIL);
			}
			serviceTwo = true;
		}

	}
}
