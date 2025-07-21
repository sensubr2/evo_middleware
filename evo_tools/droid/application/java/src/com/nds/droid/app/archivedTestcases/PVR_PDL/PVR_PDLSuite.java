/**
 * **************************************************************************
 * <p/>
 * Copyright (c) 2013  : Cisco Video Technologies India Pvt Ltd.
 * <p/>
 * P R O P R I E T A R Y        C O N F I D E N T I A L
 * <p/>
 * The copyright of this document is vested in Cisco Video Technologies India Pvt Ltd. without
 * whose prior written permission its contents must not be published,adapted
 * or reproduced in any form or disclosed or issued to any third party.
 * ****************************************************************************
 * <p/>
 * Project Name   	:	 PDLLite
 * Task/Module Name 	:	 PDL
 * File Name			:	 PVR_PDLSuite.java
 * Author				:	 Basawaraj B
 * Date				:	 Feb 25, 2015
 * ***************************************************************************
 */
package com.nds.droid.app.testcases.PVR_PDL;

import java.io.IOException;

import com.nds.core.ObjectNotCreatedException;
import com.nds.core.ip.IPDiagnostics;
import com.nds.core.ip.IPException;
import com.nds.core.ip.IPManager;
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
import com.nds.droid.app.helper.TimerListener;
import com.nds.droid.app.helper.TimerManager;
import com.nds.droid.framework.testapp.Suite;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.appbase.EPGTime;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.droid.DroidConfig;
import com.nds.epg.system.PVRException;
import com.nds.epg.system.SystemManager;
import com.nds.epg.system.SystemState;
import com.nds.epg.system.SystemStateChangeListener;

/**
 * In this suite file pre-requisites operation are done
 * 1) project specific config params are read from droid.cfg file
 * 2) Check PDL Lite box should be in PVR_MODE
 * 3) Check box should have acquired IP(IP connection status should be success)
 * 4) All above 3 points should be success before going to tests
 */

public class PVR_PDLSuite extends Suite implements TimerListener,
        SystemStateChangeListener {

    private String SN = "PVRPDLSuite, ";

    static final int WAIT_TIME_0_SEC = 0;
    static final int WAIT_TIME_3_SEC = 3000;
    static final int WAIT_TIME_6_SEC = 6000;
    static final int WAIT_TIME_10_SEC = 10000;
    static final int WAIT_TIME_20_SEC = 20000;
    static final int WAIT_TIME_60_SEC = 60000;
    static final int WAIT_TIME_90_SEC = 90000;

    public static String regionID;
    public static int catalogueID;
    public static int classificationID;
    public static long caSystemID;
    //	public static String swVersion;
    public static String currency;
    public static int sort;
    public static int sortOrder;
    public static int[] multiBookingIndices = new int[12];

    public static boolean pvrModeReady = false;
    private int ipStatus = -1;
    public static boolean pdlliteSetupReady = false;
    private int twoStepPVRInit;

    public void init(TestCaseParam param) {
        TestLog.info(SN + "init start");
        
		/* read project specific cfg params from droid.cfg file */
        readDroidCfgParam();

		/* check PVR_MODE setup */
//		setupExternalPvr();

		/* check IP status */
        ipStatus = getIPConnectionStatus();
        TestLog.info(SN + "init ipStatus: " + ipStatus);

        if (ipStatus == IPDiagnostics.IP_STATUS_SUCCESS) {
            TestLog.info(SN + "init IP_STATUS_SUCCESS");
        } else {
            TimerManager timerManager = new TimerManager();
            try {
                timerManager.registerTimerListener(this);
                TestLog.info(SN + "init before setWaitTime getUTCCurrentTime:" + EPGTime.getUTCCurrentTime());

                timerManager.setWaitTime(WAIT_TIME_20_SEC);
                TestLog.info(SN + "init after  setWaitTime getUTCCurrentTime:" + EPGTime.getUTCCurrentTime());

            } catch (InvalidParameterException e) {
                TestLog.info(SN + "init InvalidParameterException for registerTimerListener");
                e.printStackTrace();
            }
        }

        if (twoStepPVRInit == 1) {
            enableTwoStepPVRInit();
            stall(2 * 60 * 1000);
        } else {

            stall(60 * 1000);
        }
        TestLog.info(SN + "init end");
    }

    private void enableTwoStepPVRInit() {

        log("getSystemState: " + SystemManager.getInstance().getSystemState());
        log("wait for pvr mode");
        try {
            SystemManager.getInstance().registerSystemStateChangeListener(new SystemStateChangeListener() {
                public void notifySystemStateChanged(int state) {
                    pvrModeReady = true;
                }
            });
            SystemManager.getInstance().enablePVRMode();
            log("enablePVRMode called");
          
        } catch (PVRException e) {
            log("exception");
        }

    }


    public void unInit() {
        TestLog.info(SN + "unInit start");

        TestLog.info(SN + "unInit end");
    }

    public void readDroidCfgParam() {
        DroidConfig droidCfg = new DroidConfig();

        TestLog.info(SN + "readDroidCfgParam start");

        try {
            droidCfg.openDroidCfgFile();

            regionID = droidCfg.getString("PDLLite_PDL", "REGION_ID");
            catalogueID = droidCfg.getInteger("PDLLite_PDL", "CATALOGUE_ID");
            twoStepPVRInit = droidCfg.getInteger("PDLLite_PDL", "TWO_STEP_PVR_INIT");
//			classificationID =  droidCfg.getInteger("PDLLite_PDL", "CLASSIFICATION_ID");
//			swVersion = droidCfg.getString("PDLLite_PDL", "SW_VERSION");
            currency = droidCfg.getString("PDLLite_PDL", "CURRENCY");
//			caSystemID = (long)droidCfg.getInteger("PDLLite_PDL", "CA_SYSTEM_ID");
            sort = droidCfg.getInteger("PDLLite_PDL", "SORT");
            sortOrder = droidCfg.getInteger("PDLLite_PDL", "SORT_ORDER");
            multiBookingIndices[0] = droidCfg.getInteger("PDLLite_PDL", "MULTI_BOOKING_INDEX1");
            multiBookingIndices[1] = droidCfg.getInteger("PDLLite_PDL", "MULTI_BOOKING_INDEX2");
            multiBookingIndices[2] = droidCfg.getInteger("PDLLite_PDL", "MULTI_BOOKING_INDEX3");
            multiBookingIndices[3] = droidCfg.getInteger("PDLLite_PDL", "MULTI_BOOKING_INDEX4");
            multiBookingIndices[4] = droidCfg.getInteger("PDLLite_PDL", "MULTI_BOOKING_INDEX5");
            multiBookingIndices[5] = droidCfg.getInteger("PDLLite_PDL", "MULTI_BOOKING_INDEX6");
            multiBookingIndices[6] = droidCfg.getInteger("PDLLite_PDL", "MULTI_BOOKING_INDEX7");
            multiBookingIndices[7] = droidCfg.getInteger("PDLLite_PDL", "MULTI_BOOKING_INDEX8");
            multiBookingIndices[8] = droidCfg.getInteger("PDLLite_PDL", "MULTI_BOOKING_INDEX9");
            multiBookingIndices[9] = droidCfg.getInteger("PDLLite_PDL", "MULTI_BOOKING_INDEX1");
            multiBookingIndices[10] = droidCfg.getInteger("PDLLite_PDL", "MULTI_BOOKING_INDEX1");
            multiBookingIndices[11] = droidCfg.getInteger("PDLLite_PDL", "MULTI_BOOKING_INDEX1");

            log(SN + "init regionID: " + regionID);
            log(SN + "init catalogueID: " + catalogueID);
            log(SN + "init classificationID: " + classificationID);
//			log(SN + "init swVersion: " + swVersion);
            log(SN + "init twoStepPVRInit: " + twoStepPVRInit);
//			log(SN + "init caSystemID: " + caSystemID);
            log(SN + "init sort: " + sort);
            log(SN + "init sortOrder: " + sortOrder);

            droidCfg.closeFile();
        } catch (IOException e) {
            TestLog.info(SN + "readDroidCfgParam IOException while openDroidCfgFile or closeFile call " + e.getMessage());
            e.printStackTrace();
        } catch (InvalidParameterException e1) {
            TestLog.info(SN + "readDroidCfgParam InvalidParameterException while openDroidCfgFile or closeFile call " + e1.getMessage());
            e1.printStackTrace();
        }

        TestLog.info(SN + "readDroidCfgParam end");
    }

    public int getIPConnectionStatus() {
        int ipConnStatus = -1;

        TestLog.info(SN + "getIPConnectionStatus start");

        IPManager ipManager = IPManager.getInstance();
        IPDiagnostics ipDiagnostic;
        try {
            ipDiagnostic = ipManager.getIPDiagnostics();
            ipConnStatus = ipDiagnostic.getIPConnectionStatus();
        } catch (IPException e) {
            TestLog.info(SN + "getIPConnectionStatus, getIPDiagnostics/getIPConnectionStatus IPException e.getMessage: " + e.getMessage() + "!!!!");
            e.printStackTrace();
        }

        TestLog.info(SN + "getIPConnectionStatus" + " ipConnStatus:" + ipConnStatus);
        TestLog.info(SN + "getIPConnectionStatus end");

        return ipConnStatus;
    }


    public void notifySystemStateChanged(int state) {
        TestLog.info(SN + "notifySystemStateChange start");

        if (state == SystemState.PVR_MODE) {
            TestLog.info(SN + "notifySystemStateChanged state is PVR_MODE");
            pvrModeReady = true;

            if ((ipStatus == IPDiagnostics.IP_STATUS_SUCCESS) && (pvrModeReady == true)) {
                TestLog.info(SN + "notifySystemStateChanged, Got IP and PVR_MODE ready");
                pdlliteSetupReady = true;
                TestLog.info(SN + "notifySystemStateChanged, PDLLite Setup Ready, pdlliteSetupReady: " + pdlliteSetupReady);
            }

        } else {
            TestLog.info(SN + "notifySystemStateChanged state is not PVR_MODE");
            stall(WAIT_TIME_60_SEC);
        }

        TestLog.info(SN + "notifySystemStateChange end");
    }


    public void waitTimeComplete() {

        TestLog.info(SN + "waitTimeComplete start getUTCCurrentTime:" + EPGTime.getUTCCurrentTime());

        ipStatus = getIPConnectionStatus();
        TestLog.info(SN + "waitTimeComplete ipStatus: " + ipStatus + ", pvrModeReady: " + pvrModeReady);

        if (ipStatus == IPDiagnostics.IP_STATUS_SUCCESS) {
            TestLog.info(SN + "waitTimeComplete, Got IP and PVR_MODE ready");
            pdlliteSetupReady = true;
            TestLog.info(SN + "waitTimeComplete, PDLLite Setup Ready, pdlliteSetupReady: " + pdlliteSetupReady);
        } else {
            TestLog.info(SN + "waitTimeComplete,  IP not yet , wait for some more time");
            stall(WAIT_TIME_10_SEC);
        }

        TestLog.info(SN + "waitTimeComplete end");
    }

    private void log(String msg) {
        TestLog.info("PVR_PDLSuite :: " + msg);
    }
}
