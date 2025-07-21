package com.nds.droid.app.testcases.streamState_DVRLite;

import com.nds.core.FeatureNotSupportedException;
import com.nds.core.ObjectNotCreatedException;
import com.nds.core.pluggable.device.BusType;
import com.nds.core.pluggable.device.Device;
import com.nds.core.pluggable.device.DeviceException;
import com.nds.core.pluggable.device.DeviceFilter;
import com.nds.core.pluggable.device.DeviceList;
import com.nds.core.pluggable.device.DeviceManager;
import com.nds.core.pluggable.device.DeviceMode;
import com.nds.core.pluggable.device.DeviceType;
import com.nds.core.pluggable.device.StorageDevice;
import com.nds.core.pluggable.device.StorageDeviceStatus;
import com.nds.core.pluggable.device.StorageDeviceStatusListener;
import com.nds.core.pluggable.device.StorageDeviceValidationListener;
import com.nds.core.pluggable.device.StorageDeviceValidationReport;
import com.nds.core.pluggable.device.StorageDeviceValidator;
import com.nds.droid.app.helper.RecordHelper;
import com.nds.droid.app.helper.ServiceSelector;
import com.nds.droid.app.helper.TimerListener;
import com.nds.droid.app.helper.TimerManager;
import com.nds.droid.framework.testapp.Suite;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.appbase.EPGTime;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.si.event.DVBEvent;
import com.nds.epg.si.event.DVBEventFilter;
import com.nds.epg.si.event.DVBEventList;
import com.nds.epg.si.event.EventLocator;
import com.nds.epg.si.event.InvalidEventFilterException;
import com.nds.epg.si.service.DVBService;
import com.nds.epg.si.service.DVBServiceFilter;
import com.nds.epg.si.service.InvalidServiceException;
import com.nds.epg.si.service.InvalidServiceFilterException;
import com.nds.epg.si.service.ServiceList;
import com.nds.epg.system.PVRControl;
import com.nds.epg.system.SystemManager;
import com.nds.epg.system.SystemState;
import com.nds.epg.system.SystemStateChangeListener;
import com.nds.epg.system.persistentstore.PersistentStoreException;
import com.nds.epg.xtvsi.BookingException;
import com.nds.epg.xtvsi.BookingType;
import com.nds.epg.xtvsi.CancelOption;
import com.nds.epg.xtvsi.RecordListener;
import com.nds.epg.xtvsi.RecordNotificationType;
import com.nds.epg.xtvsi.XTVEvent;
import com.nds.epg.xtvsi.XTVEventFilter;
import com.nds.epg.xtvsi.XTVEventList;
import com.nds.epg.xtvsi.XTVEventLocator;
import com.nds.epg.xtvsi.XTVFilterType;
import com.nds.epg.xtvsi.XTVManager;
import com.nds.epg.xtvsi.XTVSortType;
import com.nds.epg.xtvsi.rcm.ConflictException;

public class streamState_DVRLiteSuite extends Suite implements TimerListener, RecordListener, SystemStateChangeListener, StorageDeviceValidationListener, StorageDeviceStatusListener {

	TimerManager timerManager = TimerManager.getInstace();
	private RecordHelper firstRecordHelper;
	private RecordHelper secondRecordHelper;
	private RecordHelper thirdRecordHelper;
	private ServiceSelector serviceSelector;
	private ServiceList serviceList;
	private DVBService firstService;
	private DVBEventFilter eventFilter;
	private DVBEventList firstEventList;
	private DVBEvent firstServiceEvent;
	private XTVEventFilter xEventFilter;
	private XTVEventList xtvEventList;
	private XTVEvent xtvEvent;
	private PVRControl pvrControl;
	private int checkCondition = 0;
	private boolean serviceListStatus;
	public static final int FORWARD = 2000;
	public static final int REVERSE = -2000;
	public static final int FASTFORWARD = 4000;
	public static final int PLAY = 1000;
	public static final int STALL_6_MIN = 6 * 60 * 1000;
	public static final int STALL_2_MIN = 2 * 60 * 1000;
	public static final int STALL_30_SEC = 30 * 1000;
	public static final int STALL_ZERO = 0;
	public static final int STALL_1_MIN = 60 * 1000;
	public static final int STALL_30_MIN = 30 * 60 * 1000;
	public static final int STALL_20_MIN = 20 * 60 * 1000;
	public static final int FILTER_DURATION = 6 * 60 * 60;

	public static int pseudoNumberService1 = 0;
	public static int pseudoNumberService2 = 0;
	public static int pseudoNumberService3 = 0;
	private DeviceFilter filter = null;
	ServiceList serList = null;
	int indexOfService = 0;
	private DeviceList deviceList;
	private Device device;
	private StorageDevice storageDevice;

	public static final int WAIT_TIME_FOR_VALIDATION = 10 * 60 * 1000;

	public void init(TestCaseParam param) {

		TestLog.info("SUITE->Inside init");
		try {
			pvrControl = SystemManager.getInstance().getXTVControl();
			pvrControl.setRecordGuardTime(300 * 1000, 1);
			SystemManager.getInstance().setXTVControl(pvrControl);
		} catch (PersistentStoreException e1) {
			TestLog.info("SUITE->PersistentStoreException " + e1.getExceptionID());

		} catch (InvalidParameterException e) {
			TestLog.info("SUITE-> InvalidParameterException " + e.getMessageId());
		}

		try {
			timerManager.registerTimerListener(this);
		} catch (InvalidParameterException e) {
			TestLog.info("SUITE->InvalidParameterException");
		}

		TestLog.info("SUITE->TimerManager : Wait for 2 mins");
		// Wait for to get waitTimeComplete call back
		timerManager.setWaitTime(STALL_2_MIN);
		// Suite will wait for 6min Default
		stall(STALL_6_MIN);
		setupExternal();
	}

	public void waitTimeComplete() {

		TestLog.info("SUITE->Inside waitComplete()");
		cancelRecording();
		TestLog.info("streamStateSuite.waitTimeComplete()");
		if (!serviceListStatus) {
			serviceSelector = new ServiceSelector();

			try {
				serviceList = serviceSelector.createServiceList(DVBServiceFilter.SVC_TYPE_DIGITAL_TV_MASK);
			} catch (FeatureNotSupportedException e) {
				e.printStackTrace();
			} catch (InvalidParameterException e) {
				e.printStackTrace();
			} catch (InvalidServiceFilterException e) {
				e.printStackTrace();
			}

			TestLog.info("SUITE->serviceList size is : " + serviceList.size());

		}
		if (serviceList.size() > 0) {
			serviceListStatus = true;
		}
		TestLog.info("SUITE OUTSIDE ->serviceList size is : " + serviceList.size());
		firstRecordHelper = new RecordHelper();
		try {
			firstRecordHelper.registerRecordListener(this, null);
		} catch (InvalidParameterException e) {
			TestLog.info("SUITE->InvalidParameterException : " + e.getMessage());
		}

		switch (checkCondition) {
		case 0:
			TestLog.info("SUITE-> 1st recordings");
			System.out.println("SUITE-> 1st recordings");
			doRecording(0);

			break;
		case 1:
			TestLog.info("SUITE-> 2nd recordings");
			System.out.println("SUITE-> 2nd recordings");

			doRecording(1);

			break;
		case 2:
			TestLog.info("SUITE-> 3rd recordings");
			System.out.println("SUITE-> 3rd recordings");

			doRecording(2);
			break;

		case 3:
			TestLog.info("SUITE-> streamStateSuite.waitTimeComplete() inside all true");
			try {
				firstRecordHelper.deRegisterRecordListener(this, null);
			} catch (InvalidParameterException e) {
				TestLog.info("SUITE-> streamStateSuite.waitTimeComplete() deregistering");
				e.getMessageId();
			}
			timerManager.deRegisterTimerListener(this);
			stall(STALL_ZERO);
			break;
		}

	}

	public void recordNotification(EventLocator eventLocator, int type, int reason) {

		TestLog.info("SUITE->Got recordNotification  : ");

		TestLog.info("SUITE->Got recordNotification  : Event ID : " + ((XTVEventLocator) eventLocator).getXTVEventId() + ": type : " + type + "reason : " + reason);

		if (type == RecordNotificationType.RECORD_STARTED) {
			TestLog.info("SUITE-> streamStateSuite.recordNotification()");
			TestLog.info("SUITE-> TimerManager : Wait for 1 min");
			TestLog.info("SUITE-> streamStateSuite.recordNotification()-->Record started in record notification call back");

			timerManager.setWaitTime(STALL_1_MIN);
		}
		if (type == RecordNotificationType.RECORD_STOPED) {
			TestLog.info("SUITE-> streamStateSuite.recordNotification() stopped");

		}

	}

	public void doRecording(int index) {

		TestLog.info("SUITE->Initialise recording");

		try {

			TestLog.info("SUITE->registerRecordListener for first record event");

			if (serviceList.size() > 0) {

				firstService = (DVBService) serviceList.elementAt(index);

				eventFilter = (DVBEventFilter) DVBEventFilter.getDVBEventFilter();

				eventFilter.setEventFilterStartTime(EPGTime.getUTCCurrentTime());

				eventFilter.setEventFilterDuration(FILTER_DURATION);

				firstEventList = (DVBEventList) firstService.getServiceEventList(eventFilter);

				TestLog.info("SUITE->firstEventList size is : " + firstEventList.size());

				if (firstEventList.size() > 0) {
					firstServiceEvent = (DVBEvent) firstEventList.elementAt(0);

					firstRecordHelper.addXTVBooking(firstServiceEvent, BookingType.SCHEDULER_RECORD);
					this.checkCondition++;

				}
			}

		} catch (InvalidParameterException e) {
			TestLog.info("SUITE->InvalidParameterException : " + e.getMessage());
		} catch (BookingException e) {
			TestLog.info("SUITE->BookingException : " + e.getMessage());
		} catch (FeatureNotSupportedException e) {
			TestLog.info("SUITE->FeatureNotSupportedException : " + e.getMessage());
		} catch (InvalidServiceException e) {
			TestLog.info("SUITE->InvalidServiceException : " + e.getMessage());
		} catch (InvalidEventFilterException e) {
			TestLog.info("SUITE->InvalidEventFilterException : " + e.getMessage());
		} catch (ConflictException e) {
			TestLog.info("SUITE->ConflictException : " + e.getMessage());
		}

	}

	public void cancelRecording() {

		xEventFilter = (XTVEventFilter) XTVEventFilter.getXTVEventFilter();
		xEventFilter.setXTVFilterType(XTVFilterType.RECORD);

		try {
			xtvEventList = (XTVEventList) XTVManager.getInstance().getXTVEventList(xEventFilter, XTVSortType.EVENT_START_TIME);
		} catch (InvalidParameterException e) {
			TestLog.info("SUITE->InvalidParameterException : " + e.getMessage());
		} catch (BookingException e) {
			TestLog.info("SUITE->BookingException : " + e.getMessage());
		}

		TestLog.info("SUITE->xtvEventList size : " + xtvEventList.size());

		for (int i = 0; i < xtvEventList.size(); i++) {
			xtvEvent = (XTVEvent) xtvEventList.elementAt(i);
			try {
				XTVManager.getInstance().cancelXTVEvent(xtvEvent.getEventLocator(), CancelOption.USER_RECORD_SUSPEND);

				TestLog.info("SUITE->XTVManager.getInstance().cancelXTVEvent(xtvEvent.getEventLocator().CancelOption.USER_RECORD_SUSPEND)");
				TestLog.info("SUITE-> CANCELLED SUCESSFULLY ");
			} catch (InvalidParameterException e) {
				TestLog.info("SUITE->InvalidParameterException : " + e.getMessage());
			} catch (BookingException e) {
				TestLog.info("SUITE->BookingException : " + e.getMessage());
			}

		}

		TestLog.info("SUITE-> streamStateSuite.cancelRecording() DONE");

	}

	public void unInit() {
		TestLog.info("SUITE->Inside uninit");

		try {
			TestLog.info("SUITE->deleting records ");
			firstRecordHelper.deleteAllRecords();
			secondRecordHelper.deleteAllRecords();
			thirdRecordHelper.deleteAllRecords();

		} catch (InvalidParameterException e) {
			TestLog.info("SUITE->InvalidParameterException : " + e.getMessageId());
		} catch (BookingException e) {
			TestLog.info("SUITE->BookingException : " + e.getMessageId());
		}

		timerManager = null;
		firstRecordHelper = null;
		secondRecordHelper = null;
		thirdRecordHelper = null;
		serviceSelector = null;
		serviceList = null;
		firstService = null;
		eventFilter = null;
		firstEventList = null;
		firstServiceEvent = null;
		xEventFilter = null;
		xtvEventList = null;
		xtvEvent = null;
		pvrControl = null;

	}

	void setupExternal() {

		TestLog.info("StreamState : inside setupExternal()");
		System.out.println("StreamState : inside setupExternal()");
		filter = new DeviceFilter();
		filter.setBusType(BusType.USB);
		filter.setDeviceType(DeviceType.MASS_STORAGE);

		try {
			/*
			 * registering for System State Change using
			 * registerSystemStateChangeListener() API
			 */
			SystemManager.getInstance().registerSystemStateChangeListener(this);

			deviceList = DeviceManager.getInstance().getDeviceList(filter);

			TestLog.info("deviceList size is " + deviceList.size());
			System.out.println("deviceList size is " + deviceList.size());
			TestLog.info(" System State : " + SystemManager.getInstance().getSystemState());
			System.out.println(" System State : " + SystemManager.getInstance().getSystemState());
		} catch (IllegalArgumentException e) {
			TestLog.info("IllegalArgumentException in registerSystemStateChangeListener()" + e.getMessage());
		} catch (ObjectNotCreatedException e) {

			TestLog.info("setupExternal ObjectNotFoundException thrown " + e.getMessage());
		}

		device = (Device) deviceList.get(0);

		TestLog.info(" Device Name : " + device.getName() + " Type :" + device.getType());

		System.out.println(" Device Name : " + device.getName() + " Type :" + device.getType() + " Bus information " + device.getBusInformation().getType());

		if ((device.getBusInformation().getType() == BusType.USB) && (device.getType() == DeviceType.MASS_STORAGE)) {

			storageDevice = (StorageDevice) device;

			/*
			 * Register to listen storage device validation notification using
			 * addValidationListener()API
			 */
			try {
				storageDevice.addValidationListener(this);

				// DeviceManager.getInstance().addDeviceValidationListener(this);
			} catch (IllegalArgumentException e) {
				TestLog.info("IllegalArgumentException in addValidationListener()" + e.getMessage());
			}

			/*
			 * Register to listen storage device status notification using
			 * addStatusListener() API
			 */
			try {
				storageDevice.addStatusListener(this);
				stall(WAIT_TIME_FOR_VALIDATION);
			} catch (IllegalArgumentException e) {
				TestLog.info("IllegalArgumentException in addStatusListener()" + e.getMessage());
			}

			StorageDeviceValidator deviceValidator = new StorageDeviceValidator(storageDevice);

			/*
			 * initiate the device validation process uding initiateValidation()
			 * API
			 */
			try {
				TestLog.info("StreamState Suite : Initaiting Device Validation");
				System.out.println("StreamState Suite : Initaiting Device Validation");
				deviceValidator.initiateValidation();
				stall(WAIT_TIME_FOR_VALIDATION);
			} catch (DeviceException e) {
				TestLog.info("DeviceException in initiateValidation()" + e.getExceptionID());
			}
		}
	}

	public void notifySystemStateChanged(int state) {

		TestLog.info("StreamStateSuite  notifySystemStateChange");
		if (state == SystemState.PVR_MODE) {
			TestLog.info("StreamState notifySystemStateChanged() state is PVR_MODE");
		} else {
			TestLog.info("StreamState notifySystemStateChanged() state is not PVR_MODE");
		}

	}

	public void storageDeviceStatusChanged(StorageDevice storageDevice, int storageDeviceStatus) {
		TestLog.info("StreamStateSuite storageDeviceStatusChanged() : device status is " + storageDeviceStatus);
		System.out.println("StreamStateSuite storageDeviceStatusChanged() : device status is "

		+ storageDeviceStatus);

		switch (storageDeviceStatus) {

		case StorageDeviceStatus.STORAGE_DEVICE_ACTIVATED:

			TestLog.info("Storage device is Activated");
			break;

		case StorageDeviceStatus.STORAGE_DEVICE_MOUNTING_SUCCESS:

			TestLog.info("Storage device is Mounted Successfully");
			break;
		case StorageDeviceStatus.STORAGE_DEVICE_FORMAT_SUCCESS:

			TestLog.info("Storage device is Formatted Successfully");
			break;

		default:
			TestLog.info(" Storage device processing");
			break;
		}

	}

	public void notifyValidationReport(StorageDevice storageDevice, StorageDeviceValidationReport storageDeviceValidationReport) {
		try {
			/*
			 * setting device mode as XTV in storageDevice object using
			 * setMode() API
			 */
			storageDevice.setMode(DeviceMode.XTV, true);
			// stall(WAIT_TIME_FOR_DELETE_ALL_EXITING_RECORD);
		} catch (IllegalArgumentException e) {
			TestLog.info("IllegalArgumentException in setMode()" + e.getMessage());
		} catch (DeviceException e) {
			TestLog.info("DeviceException in setMode()" + e.getExceptionID());
		}
	}

}
