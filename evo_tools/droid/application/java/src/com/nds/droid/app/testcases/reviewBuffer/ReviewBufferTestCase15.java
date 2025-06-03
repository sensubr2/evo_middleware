package com.nds.droid.app.testcases.reviewBuffer;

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
import com.nds.epg.system.PVRControl;
import com.nds.epg.system.SystemManager;
import com.nds.epg.system.persistentstore.PersistentStoreException;

/*Check for the RB depth if it is equal to zero*/

public class ReviewBufferTestCase15 extends TestCase implements
		StreamRBListener, TimerListener,ReviewBufferParams {

	ServiceSelector serviceSelector = null;
	private StreamManager streamManager;
	private ServiceList serviceList = null;
	private int index = 0;
	Service service;
	private int serviceFilter;
	ServiceLocator serviceLocator = null;
	PVRControl pvrControl;
	private boolean RBNotify = false;
	private int RBDuration = 0;
	private TimerManager timer = TimerManager.getInstace();
	private int defaultRbDuration;
	private boolean passstatus;

	public boolean init(String sequenceId, TestCaseParam param) {
		try {
			TestLog.debug("Reviewbuffer Test case 15 Init() : Start");

			pvrControl = SystemManager.getInstance().getXTVControl();
			serviceFilter = EnhancedServiceFilter.SVC_TYPE_DIGITAL_TV_MASK;
			serviceSelector = new ServiceSelector();
			serviceList = serviceSelector.createServiceList(serviceFilter);
			streamManager = StreamManager.getInstance();
			service = (Service) serviceList.getCurrentElement();
			serviceLocator = service.getServiceLocator();
			if (!serviceList.isEmpty()) {
				TestLog.debug("service list size:" + serviceList.size());
				index = serviceList.findService(serviceLocator);
				TestLog.debug("Found at " + index);
				TestLog.debug("Registering RB_LISTENER:");
				streamManager.registerListener(StreamRBListener.RB_LISTENER,
						this);
				TestLog.debug("Setting RB_DURATION ");
				defaultRbDuration = pvrControl.getRBDuration();
				TestLog
						.debug("[ReviewBufferTestCase15] [init] The default RB duration is "
								+ defaultRbDuration);
				pvrControl.setRBDuration(RBDuration, true);
				SystemManager.getInstance().setXTVControl(pvrControl);
				// Wait for Timer Listener
				stall(stall1);

				timer.registerTimerListener(this);
				timer.setWaitTime(stall0*5);
			} else {
				TestLog.debug("Empty service list");
			}
		} catch (InvalidLocatorException e) {
			TestLog.debug("InvalidLocatorException");
			e.printStackTrace();
		} catch (IllegalArgumentException e) {
			TestLog.debug("IllegalArgumentException");
			e.printStackTrace();
		} catch (ServiceNotFoundException e) {
			TestLog.debug("ServiceNotFoundException "+e.getMessageId());
			setResult(FAIL);
			e.printStackTrace();
		} catch (InvalidServiceFilterException e) {
			TestLog.debug(" InvalidServiceFilterException "+e.getMessageId());
		} catch (InvalidParameterException e) {
			TestLog.debug("InvalidParameterException");
			e.printStackTrace();
		} catch (PersistentStoreException e) {
			TestLog.debug("PersistentStoreException");
			e.printStackTrace();
		}
		TestLog.debug("Reviewbuffer Test case 15 Init() : End");
		return true;
	}

	public void execute() {

		TestLog.debug("Reviewbuffer Test case 15 execute() : Start");
		if ((pvrControl.getRBDuration() == RBDuration) && (!RBNotify)) {
			passstatus=true; 
		} else {
			TestLog.debug("pvrControl.getRBDuration(): "
					+ pvrControl.getRBDuration());
			passstatus=false;
		}
		TestLog.debug("Reviewbuffer Test case 15 execute() : End");
	}

	public void rbStateChanged(int newState) {
		TestLog.debug("Reviewbuffer Test case 15 : Inside RBCallBack and newstate:" + newState);

		if (pvrControl.getRBDuration() == RBDuration) {
			if (newState == RB_STARTED) {
				TestLog.debug("Review Buffer started");
				RBNotify = true;
			}
		}
	}

	public void unInit() {
		TestLog.debug("Reviewbuffer Test case 15 unInit() : Start");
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
			pvrControl.setRBDuration(defaultRbDuration, true);
			SystemManager.getInstance().setXTVControl(pvrControl);
		} catch (ServiceNotFoundException e) {
			TestLog.debug("ServiceNotFoundException "+e.getMessageId());
			e.printStackTrace();
		} catch (InvalidLocatorException e) {
			TestLog.debug("InvalidLocatorException");
			e.printStackTrace();
		} catch (StreamException e) {
			TestLog.debug("StreamException "+e.getMessageId());
			e.printStackTrace();
		} catch (InvalidParameterException e) {
			TestLog.debug("InvalidParameterException");
			e.printStackTrace();
		} catch (InvalidServiceException e) {
			TestLog.debug("InvalidServiceException "+e.getMessageId());
			e.printStackTrace();
		} catch (PersistentStoreException e) {
			TestLog.info("Err: PersistentStoreException" + e.getMessage());
			setResult(FAIL);

		}
		serviceSelector = null;
		streamManager = null;
		serviceLocator = null;
		serviceList = null;
		pvrControl = null;
		TestLog.debug("Reviewbuffer Test case 15 unInit() : End");
	}

	public void waitTimeComplete() {
		TestLog.debug("Reviewbuffer Test case 15 waitTimecomplete");
		try {
			TestLog.debug("Tuning to channel by index:");
			serviceSelector.tuneToChannelByIndex(index);
			stall(stall15);
			timer.deRegisterTimerListener(this);

		} catch (IllegalArgumentException e) {
			TestLog.info("Err: IllegalArgumentException" + e.getMessage());
			setResult(FAIL);
		} catch (ServiceNotFoundException e) {
			TestLog.info("Err: ServiceNotFoundException" + e.getMessage()+" "
					+ e.getMessageId());
			setResult(FAIL);
		} catch (InvalidLocatorException e) {
			TestLog.info("Err: InvalidLocatorException" + e.getMessage()+" "
					+ e.getMessageId());
			setResult(FAIL);
		} catch (StreamException e) {
			TestLog.info("Err: StreamException" + e.getMessage()+" "
					+ e.getMessageId());
			setResult(FAIL);
		}
	}
}
