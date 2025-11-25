/* ***************************************************************************
 *  Copyright (c) 2009  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 *****************************************************************************
 *
 *  Project Name        	:  NDS Core EPG Engine
 *  Task/Module Name	:  Signal Lock
 *  File Name           	:  S22_T6_NoSignalOSD.java
 *  Author              	:  vgokulms
 *
 *****************************************************************************
 */

package com.nds.droid.app.testcases.SignalLock;

import com.nds.core.FeatureNotSupportedException;
import java.io.IOException;
import com.nds.droid.app.helper.ServiceSelector;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.si.SIManager;
import com.nds.epg.si.service.DVBServiceFilter;
import com.nds.epg.si.service.DVBServiceLocator;
import com.nds.epg.si.service.InvalidServiceFilterException;
import com.nds.epg.si.service.Service;
import com.nds.epg.si.service.ServiceList;
import com.nds.epg.si.service.ServiceLocator;
import com.nds.epg.stream.StreamListener;
import com.nds.epg.stream.StreamManager;
import com.nds.epg.stream.StreamStateListener;
import com.nds.epg.stream.StreamType;
import com.nds.epg.system.transportstream.TransportStreamManager;
import com.nds.epg.system.transportstream.TunerStatus;
import com.nds.epg.system.transportstream.SignalLockStatusListener;
import com.nds.epg.droid.DroidConfig;
import com.nds.epg.appbase.JNI;
import com.nds.epg.appbase.EPGTime;

public class S22_T6_NoSignalOSD extends TestCase {

    private int dummyService = -1;
    private int numOfLnbs = 0;
    private SIManager siManager = null;
    private StreamManager streamManager = null;
    private ServiceList serviceList = null;
    private Service service = null;
    private ServiceLocator serviceLocator = null;
    private ServiceSelector serviceSelector = null;
    private TransportStreamManager tpStreamMgr = null;

    private SignalLockListener[] sigLockListeners = null;
    private Listener listener = null;

    private TestCaseParam tcp = null;

    private int homeTransportStreamId = 0;

    public boolean init(String sequenceId, TestCaseParam param) {
        TestLog.debug("Inside init");
        tcp = param;
        siManager = SIManager.getInstance();
        streamManager = StreamManager.getInstance();
        serviceSelector = new ServiceSelector();
        listener = new Listener();
        readDroidConfigParameters();
        return true;
    }

    public void execute() {
        int serviceFilter = DVBServiceFilter.SVC_TYPE_ALL_MASK;
        try {
            tpStreamMgr = TransportStreamManager.getInstance();
            serviceList = serviceSelector.createServiceList(serviceFilter);

            if (!serviceList.hasNext()) {
                TestLog.debug("No services found.");
                setResult(FAIL);
                return;
            }

            TestLog.debug("Initial execution: Tuning to a service in homeTS");

            // Register listener before tuning
            streamManager.registerListener(StreamListener.STREAM_STATE_LISTENER, listener);

            // Tune to a service in homeTS initially
            tuneToHomeTS();
            TestLog.debug("Execute: Waiting for stream to start and subsequent tuning to dummy service...");

        } catch (InvalidParameterException e) {
            TestLog.debug("InvalidParameterException");
            e.printStackTrace();
        } catch (FeatureNotSupportedException e) {
            TestLog.debug("FeatureNotSupportedException");
            e.printStackTrace();
        } catch (InvalidServiceFilterException e) {
            TestLog.debug("InvalidServiceFilterException");
            e.printStackTrace();
        }
    }

    private void readDroidConfigParameters() {
        DroidConfig droidCfg = new DroidConfig();
        try {
            int status = droidCfg.openDroidCfgFile();
            TestLog.debug("cfg file open status: " + status);

            if (status == JNI.OK) {
                dummyService = droidCfg.getInteger("SERVICE_NUMBER", "OTH_TS_DUMMY_SERVICE");

                // Read homeTransportStreamId from droid.cfg
                try {
                    homeTransportStreamId = droidCfg.getInteger("TRANSPORT_STREAM_ID", "HOME_TS_ID");
                    TestLog.debug("Successfully read HOME_TS_ID from droid.cfg: " + homeTransportStreamId);
                } catch (Exception e) {
                    TestLog.debug("Failed to read HOME_TS_ID from droid.cfg, will use current service's TS: " + e.getMessage());
                    homeTransportStreamId = 0; // Mark as invalid, will use current logic
                }

                status = droidCfg.closeFile();
                TestLog.debug("cfg file close status: " + status);
            }
        } catch (IOException e) {
            TestLog.debug("CfgHelper: IOException: " + e.getMessage());
            e.printStackTrace();
        } catch (InvalidParameterException e) {
            TestLog.debug("CfgHelper: InvalidParameterException: " + e.getMessage());
            e.printStackTrace();
        }
    }

	private void tuneToHomeTS() {
		TestLog.debug("tuneToHomeTS: Starting homeTS tuning logic");

		try {
			// Reset service list for fresh search
			serviceList = serviceSelector.createServiceList(DVBServiceFilter.SVC_TYPE_ALL_MASK);

			if (!serviceList.hasNext()) {
				TestLog.debug("tuneToHomeTS: No services available");
				setResult(FAIL);
				return;
			}

			// First tune: check if we should use homeTransportStreamId from config
			if (homeTransportStreamId != 0) {
				// Successfully read from config, search for service with that TS
				TestLog.debug("Searching for first service with HOME_TS from config: " + homeTransportStreamId);
				boolean foundService = false;

				// Check current service first
				service = (Service) serviceList.getCurrentElement();
				DVBServiceLocator dvbserviceLocator = (DVBServiceLocator) service.getServiceLocator();

				if (dvbserviceLocator.getTransportStreamId() == homeTransportStreamId) {
					TestLog.debug("Current service matches HOME_TS: " + homeTransportStreamId);
					serviceLocator = service.getServiceLocator();
					foundService = true;
				} else {
					// Search through service list
					while (serviceList.hasNext()) {
						service = (Service) serviceList.next();
						dvbserviceLocator = (DVBServiceLocator) service.getServiceLocator();
						if (dvbserviceLocator.getTransportStreamId() == homeTransportStreamId) {
							serviceLocator = service.getServiceLocator();
							TestLog.debug("Found service with HOME_TS: " + homeTransportStreamId + ", serviceId: " + dvbserviceLocator.getServiceId());
							foundService = true;
							break;
						}
					}
				}

				if (!foundService) {
					TestLog.debug("No service found with HOME_TS: " + homeTransportStreamId + ", using first available service");
					serviceList = serviceSelector.createServiceList(DVBServiceFilter.SVC_TYPE_ALL_MASK);
					service = (Service) serviceList.getCurrentElement();
					serviceLocator = service.getServiceLocator();
				}
			} else {
				// Use first available service if homeTS ID not configured
				service = (Service) serviceList.getCurrentElement();
				serviceLocator = service.getServiceLocator();
				TestLog.debug("tuneToHomeTS: HOME_TS_ID not configured, using first available service");
			}

			// Perform the tune
			streamManager.tune(serviceLocator, true);
			TestLog.debug("tuneToHomeTS: Initial tune to homeTS completed, waiting for stream to start");
			stall(5000);

		} catch (Exception e) {
			TestLog.debug("tuneToHomeTS: Exception during tune: " + e.getMessage());
			e.printStackTrace();
		}
	}

	/**
	 * Deregister all signal lock listeners and free resources
	 */
	private void deregisterSignalLockListeners() {
		if (sigLockListeners != null && numOfLnbs > 0) {
			TestLog.debug("Deregistering signal lock listeners");
			for (int i = 0; i < numOfLnbs; i++) {
				if (sigLockListeners[i] != null) {
					try {
						tpStreamMgr.deRegisterSignalListener((byte) i, sigLockListeners[i]);
						TestLog.debug("Deregistered SignalLockListener for Tuner ID: " + i);
					} catch (Exception e) {
						TestLog.debug("Error deregistering listener for Tuner ID " + i + ": " + e.getMessage());
					}
					sigLockListeners[i] = null;
				}
			}
			sigLockListeners = null;
		}
	}

	private void tuneToDummyService() {
		TestLog.debug("tuneToDummyService: Starting search for dummy service to simulate no signal");
        boolean serviceFound = false;
		try {
			// Reset service list for search
			serviceList = serviceSelector.createServiceList(DVBServiceFilter.SVC_TYPE_ALL_MASK);

			while (serviceList.hasNext()) {
				service = (Service) serviceList.next();
				DVBServiceLocator dvbLocator = (DVBServiceLocator) service.getServiceLocator();

				if (dvbLocator.getServiceId() == dummyService) {
					TestLog.debug("tuneToDummyService: MATCH FOUND for dummy service ID: " + dvbLocator.getServiceId());
                    serviceFound = true;
					serviceLocator = service.getServiceLocator();

					// Deregister existing signal listeners if any (defensive coding for multiple calls)
					deregisterSignalLockListeners();

					// Register signal listeners for all LNBs
					numOfLnbs = tpStreamMgr.getActiveNumOfLnbs();
					TestLog.debug("tuneToDummyService: Number of LNBs supported: " + numOfLnbs);
					sigLockListeners = new SignalLockListener[numOfLnbs];
					for (int i = 0; i < numOfLnbs; i++) {
						sigLockListeners[i] = new SignalLockListener();
						tpStreamMgr.registerSignalListener((byte) i, sigLockListeners[i]);
						TestLog.debug("tuneToDummyService: Registered SignalLockListener for Tuner ID: " + i);
					}

                    // Tune to dummy service (which should have no signal)
					streamManager.tune(serviceLocator, true);
					TestLog.debug("tuneToDummyService: Tuned to dummy service, waiting for signal check:"+EPGTime.getOSTicks());
                    stall(10000); // Wait for signal lock status callbacks
					break;
				}
			}
            if (!serviceFound) {
                TestLog.debug("tuneToDummyService: Dummy service ID: " + dummyService + " not found in service list");
                setResult(FAIL);
                stall(0); // End test immediately after FAIL
            }

		} catch (Exception e) {
			TestLog.debug("tuneToDummyService: Exception during dummy service tune: " + e.getMessage());
			e.printStackTrace();
		}
	}

    public class Listener implements StreamStateListener {
        public void streamStateChanged(int streamType, int newState) {
            TestLog.debug("Inside Listener");
            TestLog.debug("streamStateChanged: streamType=" + streamType + ", newState=" + newState);
            if ((newState == STREAM_STARTED) && (streamType == StreamType.LIVE)) {
                TestLog.debug("STREAM_STARTED received from homeTS service");

                // Once stream is started from homeTS, tune to dummy service to simulate no signal
                TestLog.debug("Now tuning to dummy service to simulate no signal condition");
                try {
                    streamManager.deRegisterListener(StreamListener.STREAM_STATE_LISTENER, this);
                } catch (Exception e) {
                    TestLog.debug("Error de-registering listener: " + e.getMessage());
                }
                tuneToDummyService();
            }
        }
    }

    public class SignalLockListener implements SignalLockStatusListener {
        public void signalLockStatus(int tunerID, int lockStatus) {
            TestLog.debug("SignalLockStatus callback for Tuner ID: " + tunerID + " time: " + EPGTime.getOSTicks());

            if (lockStatus == TunerStatus.NOT_LOCKED) {
                TestLog.debug("Signal is Not locked");
                setResult(PASS);
                stall(0); // End test immediately after PASS
            } else if (lockStatus == TunerStatus.LOCKED) {
                TestLog.debug("Signal is Locked");
                setResult(FAIL);
                stall(0); // End test immediately after FAIL
            } else {
                TestLog.debug("Unknown signal status");
            }
        }
    }

    public void unInit() {
        TestLog.debug("Inside unInit");

        // Deregister all signal lock listeners
        deregisterSignalLockListeners();

        // Clear references
        serviceSelector = null;
        tcp = null;
        streamManager = null;
        siManager = null;
        serviceList = null;
        serviceLocator = null;
        service = null;
        tpStreamMgr = null;
    }
}

