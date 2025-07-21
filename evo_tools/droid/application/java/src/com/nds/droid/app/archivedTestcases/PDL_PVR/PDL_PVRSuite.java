/*****************************************************************************
 *
Copyright (c) 2015  : Cisco Video Technologies India Pvt Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in Cisco Video Technologies India Pvt Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 *****************************************************************************
 *
 * 	 Project Name   	:	 EvoInfra
 * 	 Task/Module Name 	:	 PDLPVR
 * 	 File Name			:	 PDLPVRSuite.java
 * 	 Author				:	 V B S Ravi R
 * 	 Date				:	 Nov 20, 2015
 *****************************************************************************/
package com.nds.droid.app.testcases.PDL_PVR;

import java.io.IOException;

import com.nds.core.epg.system.AutoStandbyControlImpl;
import com.nds.core.epg.system.pmm.PassiveStandbyControlImpl;
import com.nds.core.ip.IPDiagnostics;
import com.nds.core.ip.IPException;
import com.nds.core.ip.IPManager;
import com.nds.droid.app.helper.Constants;
import com.nds.droid.app.helper.TimerListener;
import com.nds.droid.app.helper.TimerManager;
import com.nds.droid.framework.testapp.Suite;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.appbase.EPGTime;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.droid.DroidConfig;
import com.nds.epg.system.AutoStandbyControl;
import com.nds.epg.system.pmm.PassiveStandbyControl;


/**
 * Title:  This suite  apart from setting up test environment reading configuration file, down loads a 
 * Group asset asset with specified  series ID (reads series ID from config), and records a event from 
 * given service with specified series ID (both service number and series ID are read from config)
 * 
 * 
 * INIT
 * 1) Read configuration
 * 2) Make sure setup is ready.
 * 3) Book future event of series ID from config for recording 4) On recording
 * started notification, wait for 2 MIN 5) Stop the recording 6) List Group asset required from config
 * 7) Extract the Group title. 8) List episodes of Group asset along with Title,
 * Start time and Duration for episodes. 9) Extract the series ID of Group
 * event. 10) Set series id of group to the group asset and down load the asset.
 * Note: here search string(for eg. "group21") will be configured in droid.cfg
 * as per viasat CMDC config
 * 
 * 
 * UNIIT
 * 
 * 1) Delete the recording.
 * 2) Delete the Group asset.
 * 
 * 
 * 
 * @author ravisan
 *
 */
public class PDL_PVRSuite extends Suite implements TimerListener,
        StallInterface {

    private String SN = "PDL_PVRSuite, ";

    public static PDL_PVR_DownloadGroupAssetHelper pdlPVRGroupAssetDownload;
    public static PDL_PVRRecordHelper pdlPVRRecordHelper;

    private AutoStandbyControl autoStandby;
    private PassiveStandbyControl passiveStandby;
    private TimerManager timerManager;

    private int ipStatus;
    public static String regionID;
    public static int catalogueID;
    public static int classificationID;
    public static String currency;
    public static long caSystemID;
    public static String searchString = "dummy";
    public static String assetName = "dummy";
    public static int serviceNumber;
    public static int seriesID;

    public void init(TestCaseParam param) {
        TestLog.info(SN + "init, start");

        /*
         * disable both auto and passive standby, as box is going to passive
         * standby mode in CI setup if no operation done for long time(2 to 3
         * hrs). This is pre-requisite before running any suite.
         */
        disableAutoAndPassiveStandby();

        /* read project specific cfg params from droid.cfg file */
        readDroidCfgParam();

        /* check PVR_MODE setup */
        // setupExternalPvr();

        /* check IP status */
        ipStatus = getIPConnectionStatus();
        TestLog.info(SN + "init, ipStatus: " + ipStatus);

        stall(Constants.WAIT_TIME_15_MIN);

        timerManager = new TimerManager();
        try {
            timerManager.registerTimerListener(this);
            TestLog.info(SN + "init, before setWaitTime getUTCCurrentTime = "
                    + EPGTime.getUTCCurrentTime());

            timerManager.setWaitTime(Constants.WAIT_TIME_120_SEC);
            TestLog.info(SN + "init, after  setWaitTime getUTCCurrentTime = "
                    + EPGTime.getUTCCurrentTime());

        } catch (InvalidParameterException e) {
            TestLog
                    .info(SN
                            + "init, InvalidParameterException for registerTimerListener");
            e.printStackTrace();
        }

        // wait time 20 sec for setting standby modes to NVRAM and service list
        // population

        TestLog.info(SN + "init, end");
    }

    public void unInit() {
        TestLog.info(SN + "unInit, start");

        autoStandby = null;
        passiveStandby = null;

        log(SN + "   unInit, Started >>>>>>>>>>>>>>>>");

        pdlPVRRecordHelper.cleanup();

        pdlPVRGroupAssetDownload.cleanup();
        
        

        log(SN + "   unInit, Ended >>>>>>>>>>>>>>>>");

        TestLog.info(SN + "unInit, end");
    }

    private void disableAutoAndPassiveStandby() {
        TestLog.info(SN + "disableAutoAndPassiveStandby, start");

        autoStandby = new AutoStandbyControlImpl();
        passiveStandby = new PassiveStandbyControlImpl();

        TestLog.info(SN
                + "disableAutoAndPassiveStandby, before auto standby mode = "
                + autoStandby.getAutoStandbyMode());
        TestLog
                .info(SN
                        + "disableAutoAndPassiveStandby, before passive standby, isPassiveStandbyEnabled = "
                        + passiveStandby.isPassiveStandbyEnabled());

        // Disabling Auto and passive standby feature, as droid image going to
        // passive standby
        TestLog.info(SN
                + "disableAutoAndPassiveStandby, Disabling auto standby");
        autoStandby.setAutoStandbyMode(AutoStandbyControl.MODE_DISABLE);

        TestLog.info(SN
                + "disableAutoAndPassiveStandby, Disabling passive standby");
        passiveStandby.disablePassiveStandby();

        TestLog.info(SN + "disableAutoAndPassiveStandby, auto standby mode = "
                + autoStandby.getAutoStandbyMode());
        TestLog
                .info(SN
                        + "disableAutoAndPassiveStandby, passive standby, isPassiveStandbyEnabled = "
                        + passiveStandby.isPassiveStandbyEnabled());

        TestLog.info(SN + "disableAutoAndPassiveStandby, end");
    }

    private void readDroidCfgParam() {
        DroidConfig droidCfg = new DroidConfig();

        TestLog.info(SN + "readDroidCfgParam, start");

        try {
            droidCfg.openDroidCfgFile();

            regionID = droidCfg.getString("COMMON", "REGION_ID");
            catalogueID = droidCfg.getInteger("COMMON", "CATALOGUE_ID");
            classificationID = droidCfg.getInteger("COMMON",
                    "CLASSIFICATION_ID");
            currency = droidCfg.getString("COMMON", "CURRENCY");
            caSystemID = droidCfg.getInteger("COMMON", "CA_SYSTEM_ID");
            searchString = droidCfg.getString("COMMON", "SEARCH_STRING");
            assetName = droidCfg.getString("COMMON", "ASSET_NAME");
            serviceNumber = droidCfg.getInteger("COMMON", "SERIES_SERVICE");
            seriesID = droidCfg.getInteger("COMMON", "SERIES_ID");

            TestLog.info(SN + "readDroidCfgParam, regionID = " + regionID);
            TestLog
                    .info(SN + "readDroidCfgParam, catalogueID = "
                            + catalogueID);
            TestLog.info(SN + "readDroidCfgParam, classificationID = "
                    + classificationID);
            TestLog.info(SN + "readDroidCfgParam, currency = " + currency);
            TestLog.info(SN + "readDroidCfgParam, caSystemID = " + caSystemID);
            TestLog.info(SN + "readDroidCfgParam, searchString = "
                    + searchString);
            TestLog.info(SN + "readDroidCfgParam, assetName = " + assetName);
            TestLog.info(SN + "readDroidCfgParam, serviceNumber = "
                    + serviceNumber);
            TestLog.info(SN + "readDroidCfgParam, seriesID = " + seriesID);

            droidCfg.closeFile();
        } catch (IOException e) {
            TestLog
                    .info(SN
                            + "readDroidCfgParam, IOException while openDroidCfgFile or closeFile call "
                            + e.getMessage());
            e.printStackTrace();
        } catch (InvalidParameterException e1) {
            TestLog
                    .info(SN
                            + "readDroidCfgParam, InvalidParameterException while openDroidCfgFile or closeFile call "
                            + e1.getMessage());
            e1.printStackTrace();
        }

        TestLog.info(SN + "readDroidCfgParam, end");
    }

    private int getIPConnectionStatus() {
        int ipConnStatus = -1;

        TestLog.info(SN + "getIPConnectionStatus, start");

        IPManager ipManager = IPManager.getInstance();
        IPDiagnostics ipDiagnostic;
        try {
            ipDiagnostic = ipManager.getIPDiagnostics();
            ipConnStatus = ipDiagnostic.getIPConnectionStatus();
        } catch (IPException e) {
            TestLog
                    .info(SN
                            + "getIPConnectionStatus, getIPDiagnostics/getIPConnectionStatus IPException e.getMessage = "
                            + e.getMessage() + "!!!!");
            e.printStackTrace();
        }

        TestLog.info(SN + "getIPConnectionStatus, ipConnStatus = "
                + ipConnStatus);
        TestLog.info(SN + "getIPConnectionStatus, end");

        return ipConnStatus;
    }

    public void waitTimeComplete() {
        TestLog.info(SN + "waitTimeComplete, start getUTCCurrentTime = "
                + EPGTime.getUTCCurrentTime());

        ipStatus = getIPConnectionStatus();

        if ((ipStatus == IPDiagnostics.IP_STATUS_SUCCESS)) {
            TestLog.info(SN + "waitTimeComplete, Got IP and PVR_MODE ready");
            TestLog.info(SN + "waitTimeComplete, PDLLite Setup Ready ");

            // Program init

            log(SN
                    + "  Recording and Downloadin preperation started >>>>>>>>>>>>>>>>>>> ");
            boolean sucessful = false;
            pdlPVRGroupAssetDownload = new PDL_PVR_DownloadGroupAssetHelper(
                    "DOWN Load HELPER");
            pdlPVRRecordHelper = new PDL_PVRRecordHelper("RECORD HELPER ", this);
            sucessful = pdlPVRRecordHelper.prepareForRecording();
            sucessful &= pdlPVRGroupAssetDownload.prepareDownLoad();

            log(SN + "  init ended >>>>>>>>>>>>>>>>>>> ");

        } else {
            TestLog
                    .info(SN
                            + "waitTimeComplete, either IP not yet acquired OR PVR_MODE not yet ready, wait for some more time");
            stall(Constants.WAIT_TIME_10_SEC);
        }

        TestLog.info(SN + "waitTimeComplete, end");
    }

    private void log(String msg) {        
        TestLog.debug(msg);
    }

    public void stallForTime(int time) {
        log(" Stall called with time " + time);
        stall(time);

    }

}
