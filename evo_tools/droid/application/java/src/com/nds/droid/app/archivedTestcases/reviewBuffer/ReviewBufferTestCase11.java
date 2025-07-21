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
import com.nds.epg.si.service.InvalidServiceFilterException;
import com.nds.epg.si.service.Service;
import com.nds.epg.si.service.ServiceList;
import com.nds.epg.si.service.ServiceLocator;
import com.nds.epg.si.service.ServiceNotFoundException;
import com.nds.epg.stream.StreamException;
import com.nds.epg.stream.StreamManager;
import com.nds.epg.stream.StreamRBListener;
import com.nds.epg.system.SystemManager;
import com.nds.epg.system.persistentstore.PersistentStoreException;

/*Check for RB if the box goes to stand-by and coming back from stand-by*/

public class ReviewBufferTestCase11 extends TestCase implements
		StreamRBListener, TimerListener,ReviewBufferParams {

	ServiceSelector serviceSelector = null;
	private StreamManager streamManager;
	private SystemManager systemManager;
	private ServiceList serviceList = null;
	private int index = 0;
	Service service;
	private int serviceFilter;
	ServiceLocator serviceLocator = null;
	private boolean rbStarted = false;
	private boolean rbStopped = false;
	private boolean isRbStartedNotificationAfterStandBy;
	private boolean isSupressNotifications;
    public boolean init(String sequenceId, TestCaseParam param) {
		try {
			TestLog.debug("Reviewbuffer Test case 11 Init() : Start");

			serviceFilter = EnhancedServiceFilter.SVC_TYPE_DIGITAL_TV_MASK;
			serviceSelector = new ServiceSelector();
			serviceList = serviceSelector.createServiceList(serviceFilter);
			systemManager = SystemManager.getInstance();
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
				TestLog.debug("Tuning to channel by index:");
				serviceSelector.tuneToChannelByIndex(index);
				/* Extra 5 seconds for Time manage */
				stall(stall15);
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
		TestLog.debug("Reviewbuffer Test case 11 Init() : End");
		return true;
	}

	public void execute() {
		TestLog.debug("Reviewbuffer Test case 11 execute() : Start");

		try {
			if (rbStopped) {
				if (systemManager.getSTBOperatingMode() == SystemManager.OPERATING_MODE_STANDBY) {
					TestLog.debug("Now STB in STANDBY mode ");
					systemManager
							.setSTBOperatingMode(SystemManager.OPERATING_MODE_NORMAL);
					if (systemManager.getSTBOperatingMode() == SystemManager.OPERATING_MODE_NORMAL) {
						TestLog
								.debug("Now STB coming back from StandBy to Normal");
						serviceSelector.tuneToChannelByIndex(index);
						stall(stall15);
					}
				}
			} else {
				TestLog
						.debug("[ReviewBufferTestCase11] [execute] Failed to recieve RB stopeed notification");
				setResult(FAIL);
			}
		} catch (PersistentStoreException e) {
			TestLog.debug("PersistentStoreException ");
			e.printStackTrace();
		} catch (InvalidParameterException e) {
			TestLog.debug("InvalidParameterException ");
			e.printStackTrace();
		} catch (IllegalArgumentException e) {
			TestLog.debug("IllegalArgumentException ");
			e.printStackTrace();
		} catch (ServiceNotFoundException e) {
			TestLog.debug("ServiceNotFoundException "+e.getMessageId());
			e.printStackTrace();
		} catch (InvalidLocatorException e) {
			TestLog.debug("InvalidLocatorException");
			e.printStackTrace();
		} catch (StreamException e) {
			TestLog.debug("StreamException "+e.getMessageId());
			e.printStackTrace();
		}
		TestLog.debug("Reviewbuffer Test case 11 execute() : End");
	}

	public void rbStateChanged(int newState) {
		TestLog.debug("Reviewbuffer Test case 11 : Inside RBCallBack and newstate:" + newState);
		if (newState == RB_STARTED) {
			TestLog.debug("Review Buffer started");
			if (rbStarted) {
				TestLog
						.debug("[ReviewBufferTestCase11] [rbStateChanged] RB Notification after comming back from standby");
				isRbStartedNotificationAfterStandBy = true;
			} else {
				try {
					TimerManager.getInstace().registerTimerListener(this);
					rbStarted = true;
					stall(stall3*4);
					TimerManager.getInstace().setWaitTime(stall15);
				} catch (InvalidParameterException e) {
					TestLog
							.debug("[ReviewBufferTestCase11] [rbStateChanged] InvalidParameterException"
									+ e.getMessage());
				}
			}
		}

		if (newState == RB_STOPPED) {
			TestLog.debug("RB_STOPPED");
			rbStopped = true;
		}
	}

	public void unInit() {
		TestLog.debug("Reviewbuffer Test case 11 unInit() : Start");

		if (isRbStartedNotificationAfterStandBy) {
			setResult(PASS);
			TestLog
					.debug("[ReviewBufferTestCase11] [unInit] Recieved the required notification");
		} else {
			setResult(FAIL);
			TestLog
					.debug("[ReviewBufferTestCase11] [unInit] Failed to recieve required notification isRbStartedNotificationAfterStandBy"
							+ isRbStartedNotificationAfterStandBy);
		}
		
		try {
			if (systemManager.getSTBOperatingMode() == SystemManager.OPERATING_MODE_STANDBY) {
				systemManager
						.setSTBOperatingMode(SystemManager.OPERATING_MODE_NORMAL);
			}
			streamManager
					.deRegisterListener(StreamRBListener.RB_LISTENER, this);
			TimerManager.getInstace().deRegisterTimerListener(this);
		} catch (InvalidParameterException e) {
			TestLog.debug("InvalidParameterException ");
			e.printStackTrace();
		} catch (PersistentStoreException e) {
			TestLog.debug("PersistentStoreException");
			e.printStackTrace();
		} catch (IllegalArgumentException e) {
			TestLog.debug("IllegalArgumentException");
			e.printStackTrace();
		}
		serviceSelector = null;
		streamManager = null;
		systemManager = null;
		serviceLocator = null;
		serviceList = null;
		TestLog.debug("Reviewbuffer Test case 11 unInit() : End");
	}

	public void waitTimeComplete() {
		TestLog.debug("Reviewbuffer Test case 11 waitTimecomplete");
		if (!isSupressNotifications) {
			try {
				if (systemManager.getSTBOperatingMode() == SystemManager.OPERATING_MODE_NORMAL) {
					TestLog.debug("Now STB in NORMAL mode ");
					streamManager.getStream().stop();
					systemManager
							.setSTBOperatingMode(SystemManager.OPERATING_MODE_STANDBY);
					stall(stall2);
					isSupressNotifications = true;
				}
			} catch (StreamException e) {
				TestLog.info("Err: StreamException" + e.getMessage()+" "
						+ e.getMessageId());
				setResult(FAIL);
			} catch (InvalidParameterException e) {
				TestLog.info("Err: InvalidParameterException" + e.getMessage()
						+ e.getMessageId());
				setResult(FAIL);
			} catch (PersistentStoreException e) {
				TestLog.info("Err: PersistentStoreException" + e.getMessage());
				setResult(FAIL);
			}
		}
	}

}
