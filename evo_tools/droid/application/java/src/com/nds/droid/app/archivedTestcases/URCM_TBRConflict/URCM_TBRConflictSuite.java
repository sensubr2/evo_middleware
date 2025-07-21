package com.nds.droid.app.testcases.URCM_TBRConflict;

import com.nds.droid.app.helper.ServiceSelector;
import com.nds.droid.app.helper.TimerListener;
import com.nds.droid.app.helper.TimerManager;
import com.nds.droid.app.testcases.PPM.PPMHelper.PPMContantFields;
import com.nds.droid.framework.testapp.Suite;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.appbase.EPGTime;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.si.event.DVBEventFilter;
import com.nds.epg.si.service.InvalidServiceException;
import com.nds.epg.si.service.Service;
import com.nds.epg.si.service.ServiceList;
import com.nds.epg.si.service.ServiceNotFoundException;

public class URCM_TBRConflictSuite extends Suite implements TimerListener {

	public static int indexOfServiceThree;
	public static int indexOfServiceFour;
	public static Service serviceFour;
	public static Service serviceLongInitiator;
	public static Service serviceOne;
	public static Service serviceThree;
	public static Service serviceTwo;
	private static String suiteClassName = "URCM_TBRConflictSuite ";
	private ServiceList serList;
	private TimerManager timerManager;
	public static DVBEventFilter eventFilter;

	public void init(TestCaseParam param) {
		TestLog.info(suiteClassName + "Init[]:");
		timerManager = TimerManager.getInstace();
		eventFilter = (DVBEventFilter) DVBEventFilter.getDVBEventFilter();
		try {
			eventFilter.setEventFilterMaxEvent(50);
			eventFilter.setEventFilterStartTime(EPGTime.getUTCCurrentTime());
		} catch (InvalidParameterException e1) {
			TestLog.info(suiteClassName
					+ "Init[]: InvalidParameterException");
		}
		try {
			timerManager.registerTimerListener(this);
		} catch (InvalidParameterException e) {
			TestLog.info(suiteClassName
					+ "init[] InvalidParameterException" + e.getMessageId());
		}

		stall(PPMContantFields.WAIT_FOR_EVENT_LIST_ACQUIRE);
		timerManager.setWaitTime(2 * 60 * 1000);

	}

	public void unInit() {

		TestLog.info("URCM_TBRConflictSuite unInit[] Entry");
		serviceTwo = null;
		serviceOne = null;
		serviceThree = null;
		timerManager = null;
		serList = null;
		TestLog.info("URCM Suit unInit[] Exit");
	}

	public void waitTimeComplete() {
		TestLog.info(suiteClassName + "waitTimeComplete[] Entry");
		int indexOfService;
		TestLog.info(suiteClassName
				+ " waitTimeComplete[]: Get 3 service with overlapping events");
		ServiceSelector serviceSelector = new ServiceSelector();
		serList = serviceSelector.getServiceList();
		TestLog.info(suiteClassName + " init() serList size "
				+ serList.size());
		try {
			indexOfService = serList
					.findService(PPMContantFields.SERVICE_NUMBER_101);

			serviceOne = (Service) serList.elementAt(indexOfService);
			TestLog.info(suiteClassName + " [init] Service 1 Name"
					+ serviceOne.getServiceName());

			indexOfService = serList
					.findService(PPMContantFields.SERVICE_NUMBER_102);

			serviceTwo = (Service) serList.elementAt(indexOfService);
			TestLog.info(suiteClassName + " [init] Service 2 Name"
					+ serviceTwo.getServiceName());

			indexOfServiceThree = serList
					.findService(PPMContantFields.SERVICE_NUMBER_103);
			serviceThree = (Service) serList.elementAt(indexOfServiceThree);
			TestLog.info(suiteClassName + " [init] Service 3 Name"
					+ serviceThree.getServiceName());

			indexOfServiceFour = serList
					.findService(PPMContantFields.SERVICE_NUMBER_104);
			serviceFour = (Service) serList.elementAt(indexOfServiceFour);
			TestLog.info(suiteClassName + " [init] Service 4 Name"
					+ serviceFour.getServiceName());

			indexOfService = serList
					.findService(PPMContantFields.SERVICE_NUMBER_115);
			serviceLongInitiator = (Service) serList.elementAt(indexOfService);
			TestLog.info(suiteClassName
					+ " [init] Service Long Initiator Name"
					+ serviceLongInitiator.getServiceName());
		} catch (ServiceNotFoundException e) {
			TestLog.info(suiteClassName
					+ "waitTimeComplete[] ServiceNotFoundException"
					+ e.getMessageId());
		} catch (InvalidServiceException e) {
			TestLog.info(suiteClassName
					+ "waitTimeComplete[] InvalidServiceException"
					+ e.getMessageId());
		}
		timerManager.deRegisterTimerListener(this);
		TestLog.info(suiteClassName + "waitTimeComplete[] Exit");

	}

}