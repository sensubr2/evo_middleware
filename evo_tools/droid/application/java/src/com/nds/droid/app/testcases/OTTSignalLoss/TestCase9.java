package com.nds.droid.app.testcases.OTTSignalLoss;

import com.nds.droid.app.helper.ParameterExtractor;
import com.nds.droid.app.helper.ServiceSelector;
import com.nds.droid.framework.util.TestLog;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.epg.appbase.InvalidLocatorException;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.si.SIManager;
import com.nds.epg.si.ServiceListUpdateEvent;
import com.nds.epg.si.ServiceListUpdateListener;
import com.nds.epg.si.service.DVBService;
import com.nds.epg.si.service.DVBServiceFilter;
import com.nds.epg.si.service.InvalidServiceFilterException;
import com.nds.epg.si.service.Service;
import com.nds.epg.si.service.ServiceList;
import com.nds.epg.si.service.ServiceNotFoundException;
import com.nds.epg.stream.StreamException;
import com.nds.epg.stream.StreamListener;
import com.nds.epg.stream.StreamManager;
import com.nds.epg.stream.StreamStateListener;
import com.nds.epg.stream.StreamType;
import com.nds.epg.system.SystemManager;
import com.nds.epg.system.transportstream.FrontEndType;
import com.nds.epg.system.transportstream.TunerStatus;
import com.nds.epg.system.transportstream.TransportStream;
import com.nds.epg.system.persistentstore.PersistentStoreException;
import com.nds.epg.system.transportstream.SignalLockStatusListener;
import com.nds.epg.system.transportstream.TransportStreamManager;
import com.nds.epg.system.transportstream.TransportStreamException;
import com.nds.epg.videoguard.VideoGuardException;
import com.nds.epg.videoguard.VideoGuardManager;

/**
 * Set the front end type to HYB, Check for Signal Lock Status and Tune to HYB
 * Service with valid Channel Number
 **/

public class TestCase9 extends TestCase {
	private TransportStreamManager tpStreamMgr = null;
	private SystemManager systemManager = null;
	private SignalLockListener sigLockLis = null;
	private TestCaseParam tcp;
	private ServiceSelector serviceSelector = null;
	private ServiceList serviceList = null;
	private boolean sigStatus = false;
	private DVBService dvbService;
	private int BouquetID_xml;
	private VideoGuardManager vgManager = null;
	private TransportStream ts_Obj1 = null;
	private TransportStream ts_Obj2 = null;
	private SIManager siMgr = null;
	private ServiceListUpdateListenerImpl servlistener = null;
	private boolean serListStatus = false;
	private StreamManager streamManager = null;
	private Listener strmListener = null;
	private int MAX_FRONT_END;
	private int count = 0;
	private int index = 0;

	public boolean init(String sequenceId, TestCaseParam param) {
		TestLog.debug("Entering TestCase9: init() ");

		systemManager = SystemManager.getInstance();
		tpStreamMgr = TransportStreamManager.getInstance();
		vgManager = VideoGuardManager.getInstance();
		siMgr = SIManager.getInstance();
		streamManager = StreamManager.getInstance();

		tcp = param;

		/* read the BouquetID from xml */
		BouquetID_xml = ParameterExtractor.getIntParamValue(tcp, "BOUQUETID",
				16);
		TestLog.debug("BouquetID from xml is --->" + BouquetID_xml);

		/* read Maximum Front End from xml */
		MAX_FRONT_END = ParameterExtractor.getIntParamValue(tcp,
				"MAXIMUM_FRONT_END");
		TestLog.debug("Maximum number of front end allowed is --->"
				+ MAX_FRONT_END);
		int[] frontEndType = new int[MAX_FRONT_END];

		try {

			frontEndType[count] = FrontEndType.IP;
			frontEndType[++count] = FrontEndType.SATELLITE;
			systemManager.selectFrontEndTypes(frontEndType);

			TestLog.debug("Selected Front End Type is : "
					+ systemManager.getSelectedFrontEndType());
		} catch (PersistentStoreException e) {
			TestLog.debug("PersistentStoreException:" + e.getMessage());
			setResult(FAIL);
		}
		try {
			vgManager.setBouquetID(BouquetID_xml);
		} catch (VideoGuardException e) {
			TestLog.debug("VideoGuardException" + e.getMessage());
			setResult(FAIL);
		}

		try {
			ts_Obj1 = tpStreamMgr
					.getDefaultTransportStream(FrontEndType.SATELLITE);
			ts_Obj2 = tpStreamMgr.getDefaultTransportStream(FrontEndType.IP);
		} catch (PersistentStoreException e) {
			TestLog.debug("PersistentStoreException:" + e.getMessage());
			setResult(FAIL);
		} catch (InvalidParameterException e) {
			TestLog.debug("InvalidParameterException:" + e.getMessage());
			setResult(FAIL);
		}

		try {
			TestLog.debug("Registering a Signal Lock listener:");
			tpStreamMgr.registerSignalListener(TransportStreamManager.TUNER_1,
					sigLockLis = new SignalLockListener());
		} catch (InvalidParameterException e) {
			TestLog.debug("InvalidParameterException:" + e.getMessage());
			setResult(FAIL);
		}

		try {
			tpStreamMgr.selectTransportStream(TransportStreamManager.TUNER_1,
					ts_Obj1);
			tpStreamMgr.selectTransportStream(TransportStreamManager.TUNER_1,
					ts_Obj2);
		} catch (InvalidParameterException e) {
			TestLog.debug("InvalidParameterException:" + e.getMessage());
			setResult(FAIL);
		} catch (TransportStreamException e) {
			TestLog.debug("TransportStreamException: " + e.getMessage());
			setResult(FAIL);
		}

		TestLog.debug("Registering ServiceListUpdate listener:");

		siMgr
				.addServiceListUpdateListener(servlistener = new ServiceListUpdateListenerImpl());

		stall(60000);
		return true;
	}

	public void execute() {

		TestLog.debug("Entering TestCase9: execute() ");

		if (sigStatus && serListStatus) {
			try {
				serviceSelector = new ServiceSelector();
				serviceList = serviceSelector
						.createServiceList(DVBServiceFilter.SVC_TYPE_ALL_MASK);
			} catch (InvalidParameterException e) {
				TestLog.debug("InvalidParameterException" + e.getMessage());
				setResult(FAIL);
			} catch (InvalidServiceFilterException e) {
				TestLog.debug("InvalidServiceFilterException" + e.getMessage());
				setResult(FAIL);
			}

			TestLog.debug("ServiceList size is --->" + serviceList.size());

			if (!serviceList.isEmpty()) {

				for (index = 0; index < serviceList.size(); index++) {
					dvbService = (DVBService) serviceList.elementAt(index);
					
					
					TestLog.debug("Available mask type is --->"+ dvbService.getAvailableDeliveryTypeMask());
					if (dvbService.getAvailableDeliveryTypeMask() == (Service.DELIVERY_TYPE_IP|Service.DELIVERY_TYPE_SATELLITE)) {

						try {
							TestLog
									.debug("Registering the StreamState listener:");
							streamManager.registerListener(
									StreamListener.STREAM_STATE_LISTENER,
									strmListener = new Listener());
						} catch (InvalidParameterException e) {
							TestLog.debug("InvalidParameterException"
									+ e.getMessage());
							setResult(FAIL);
						}

						stall(30000);

						TestLog.debug("Channel number is : "
								+ dvbService.getServiceChannelNumber());
						TestLog.debug("Tuning to channel by channel number :");
						try {
							serviceSelector.tuneToChannel(dvbService
									.getServiceChannelNumber());
							break;

						} catch (ServiceNotFoundException e) {
							TestLog.debug("ServiceNotFoundException"
									+ e.getMessage());
							setResult(FAIL);
						} catch (InvalidLocatorException e) {
							TestLog.debug("InvalidLocatorException"
									+ e.getMessage());
							setResult(FAIL);
						} catch (StreamException e) {
							TestLog.debug("StreamException" + e.getMessage());
							setResult(FAIL);
						}
					}

					else {
						TestLog.debug("Available service's is not of HYB type");
						setResult(FAIL);
					}

				}
			} else {

				TestLog.debug("Service List is empty");
				setResult(FAIL);
			}
		} else {
			TestLog
					.debug("Either Singal is not locked or service list is not updated");
			setResult(FAIL);
		}
	}

	public class SignalLockListener implements SignalLockStatusListener {
		public void signalLockStatus(int tunerID, int lockStatus) {

			TestLog.debug("Got Signal Lock Status call back for the Tuner ID: "
					+ tunerID);
			if (lockStatus == TunerStatus.NOT_LOCKED) {
				TestLog.debug("Signal is Not locked");
				sigStatus = false;

			} else if (lockStatus == TunerStatus.LOCKED) {
				TestLog.debug("Signal is Locked");
				sigStatus = true;

			} else {
				TestLog.debug("No Signal !!!");
			}
		}
	}

	public class ServiceListUpdateListenerImpl implements
			ServiceListUpdateListener {

		public void notifyServiceListUpdate(ServiceListUpdateEvent event) {

			TestLog
					.debug("***Inside ServiceListUpdateEventRecieved callback***");
			TestLog.debug("ServiceListUpdateEvent's Source : "
					+ event.getSource());
			TestLog.debug("ServiceListUpdateEvent's Status : "
					+ event.getStatus());
			if ((event.getSource() == ServiceListUpdateEvent.SOURCE_HOME_NETWORK)
					&& (event.getStatus() == ServiceListUpdateEvent.STATUS_SUCCESS)) {
				TestLog.debug("Service list update is success");
				serListStatus = true;

			} else {
				TestLog.debug("Service list update is failure");
				serListStatus = false;
			}

		}
	}

	public class Listener implements StreamStateListener {

		public void streamStateChanged(int streamType, int newState) {
			TestLog.debug("Inside StreamStateListener");
			if ((newState == STREAM_STARTED) && (streamType == StreamType.LIVE)) {
				setResult(PASS);
			} else {
				setResult(FAIL);
			}
		}
	}

	public void unInit() {

		TestLog.debug("Entering TestCase9: unInit()");

		try {
			tpStreamMgr.deRegisterSignalListener(
					TransportStreamManager.TUNER_1, sigLockLis);
			siMgr.removeServiceListUpdateListener(servlistener);
			streamManager.deRegisterListener(
					StreamListener.STREAM_STATE_LISTENER, strmListener);

		} catch (InvalidParameterException e) {
			TestLog.debug("InvalidParameterException-->" + e.getMessage());
		}
		tpStreamMgr = null;
		systemManager = null;
		sigLockLis = null;
		serviceSelector = null;
		serviceList = null;
		vgManager = null;
		ts_Obj1 = null;
		ts_Obj2 = null;
		siMgr = null;
		servlistener = null;
		streamManager = null;
		strmListener = null;

	}

}
