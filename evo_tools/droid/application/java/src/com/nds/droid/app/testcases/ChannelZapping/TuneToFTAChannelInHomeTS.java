/* ***************************************************************************
 *  Copyright (c) Synamedia Limited 2025.
 *
 * P R O P R I E T A R Y & C O N F I D E N T I A L
 *
 * The copyright of this code and related documentation together with
 * any other associated intellectual property rights are vested in
 * Synamedia Limited and may not be used except in accordance with the terms
 * of the licence that you have entered into with Synamedia Limited.
 * Use of this material without an express license from Synamedia Limited
 * shall be an infringement of copyright and any other intellectual
 * property rights that may be incorporated with this material.
 */

/**
 *
 *	Project Name            :       droid
 *	Task/Module Name        :       ChannelZapping
 *	File Name               :       TuneToFTAChannelInHomeTS.java
 *	Author                  :       Devendhiran S
 * 
 *****************************************************************************
*/

package com.nds.droid.app.testcases.ChannelZapping;

import com.nds.core.FeatureNotSupportedException;
import com.nds.droid.app.helper.CFGDataHelper;
import com.nds.droid.app.helper.ServiceSelector;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.appbase.InvalidLocatorException;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.si.SIManager;
import com.nds.epg.si.service.ServiceList;
import com.nds.epg.si.service.DVBServiceFilter;
import com.nds.epg.si.service.InvalidServiceFilterException;
import com.nds.epg.si.service.ServiceNotFoundException;
import com.nds.epg.stream.Stream;
import com.nds.epg.stream.StreamException;
import com.nds.epg.stream.StreamListener;
import com.nds.epg.stream.StreamManager;
import com.nds.epg.stream.StreamStateListener;
import com.nds.epg.stream.StreamType;

/* Tune  to FTAservice as per the LCN  defined for ACT_TS_SD_CLR_SERVICE in the droid.cfg  */

public class TuneToFTAChannelInHomeTS extends TestCase {

    private TestCaseParam tcp = null;

    boolean status = false;

    ServiceList serviceList = null;

    SIManager siManager = null;

    StreamManager streamManager = null;

    Stream stream = null;

    private ServiceSelector serviceSelector = null;

    Listener listener = null;

    private int actTsSdClrSevice = 0;

    public boolean init(String sequenceId, TestCaseParam param) {

        TestLog.debug("Inside init");
        tcp = param;

        siManager = SIManager.getInstance();

        streamManager = StreamManager.getInstance();

        serviceSelector = new ServiceSelector();

        listener = new Listener();

        CFGDataHelper cfgHelper = new CFGDataHelper();
        actTsSdClrSevice = cfgHelper.getActTS_SD_CLR_Service();

        return true;
    }

    public void execute() {

        int serviceFilter = DVBServiceFilter.SVC_TYPE_ALL_MASK;
        try {
            TestLog.debug("Inside execute");

            serviceList = serviceSelector.createServiceList(serviceFilter);

            streamManager = StreamManager.getInstance();

            TestLog.debug("TuneToFTAChannelInHomeTS, init"
                          + ", tuning to channel no: " + actTsSdClrSevice);
            serviceSelector.tuneToChannel(actTsSdClrSevice);

            streamManager.registerListener(
                StreamListener.STREAM_STATE_LISTENER, listener);

            stall(5000);

            status = true;
        } catch (InvalidParameterException e) {

            TestLog.debug("InvalidParameterException");
            e.printStackTrace();

        } catch (ServiceNotFoundException e) {
            TestLog.debug("ServiceNotFoundException is occured !!!!!"
                          + e.getMessageId());
            e.printStackTrace();
        } catch (FeatureNotSupportedException e) {

            TestLog.debug("FeatureNotSupportedException");
            e.printStackTrace();

        } catch (InvalidServiceFilterException e) {

            TestLog.debug("InvalidServiceFilterException");
            e.printStackTrace();

        } catch (InvalidLocatorException e) {

            TestLog.debug("InvalidLocatorException");
            e.printStackTrace();

        } catch (StreamException e) {

            TestLog.debug("StreamException:" + e.getMessageId());
            e.printStackTrace();
        }

        if (!status)

            setResult(FAIL);

    }

    public class Listener implements StreamStateListener {

        public void streamStateChanged(int streamType, int newState) {
            TestLog.debug("Inside TestCase3 Listener");
            TestLog.debug("streamStateChanged: streamType: " + streamType);
            TestLog.debug("streamStateChanged: newState: " + newState);

            if ((newState == STREAM_STARTED) && (streamType == StreamType.LIVE)) {
                setResult(PASS);
            }
        }
    }

    public void unInit() {

        TestLog.debug("Inside unInit");

        try {
            streamManager.deRegisterListener(
                StreamListener.STREAM_STATE_LISTENER, listener);
        } catch (Exception e) {
            TestLog.debug("got General Exception:");
        }

        serviceSelector = null;

        tcp = null;

        streamManager = null;

        siManager = null;
    }

}

