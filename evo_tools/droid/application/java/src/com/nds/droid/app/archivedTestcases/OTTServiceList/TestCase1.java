package com.nds.droid.app.testcases.OTTServiceList;

import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.droid.SelfEventPoster;
import com.nds.epg.si.SIManager;
import com.nds.epg.si.ServiceListUpdateEvent;
import com.nds.epg.si.ServiceListUpdateListener;

/** Verification of service list update notification [TIME OUT] **/

public class TestCase1 extends TestCase {

	private SIManager siMgr = null;
	private ServiceListUpdateListenerImpl srvListUpdateListener = new ServiceListUpdateListenerImpl();
	private SelfEventPoster selfPostEvent = new SelfEventPoster();

	public boolean init(String sequenceId, TestCaseParam param) {
		TestLog.debug("*** Inside OTT ServiceList TestCase1: init ****");
		siMgr = SIManager.getInstance();
		try {
			siMgr.addServiceListUpdateListener(srvListUpdateListener);
		} catch (IllegalArgumentException e) {
			TestLog.debug("Illegal Argument Exception");
		}
		return true;
	}

	public void execute() {
		TestLog.debug("**** Inside OTT ServiceList TestCase1: Execute ****");
		selfPostEvent
				.post(SelfEventPoster.SELF_POST_SERVICE_LIST_EVENT_STATUS_TIME_OUT);
		stall(60000);
	}

	public class ServiceListUpdateListenerImpl implements
			ServiceListUpdateListener {
		public void notifyServiceListUpdate(ServiceListUpdateEvent servListEvent) {
			TestLog
					.debug("***Inside ServiceListUpdateEventRecieved callback***");
			TestLog.debug("ServiceListUpdateEvent's Source : "
					+ servListEvent.getSource());
			TestLog.debug("ServiceListUpdateEvent's Status : "
					+ servListEvent.getStatus());
			if ((servListEvent.getSource() == ServiceListUpdateEvent.SOURCE_HOME_NETWORK)
					&& (servListEvent.getStatus() == ServiceListUpdateEvent.STATUS_TIME_OUT)) {
				setResult(PASS);
			} else {
				setResult(FAIL);
			}
		}
	}

	public void unInit() {
		TestLog.debug("*** Inside OTT ServiceList TestCase1: unInit***");
		try {
			siMgr.removeServiceListUpdateListener(srvListUpdateListener);
		} catch (IllegalArgumentException e) {
			TestLog.debug("*** Illegal Argument Exception***");
		}
		siMgr = null;
		srvListUpdateListener = null;
       	selfPostEvent = null;
	}
}
