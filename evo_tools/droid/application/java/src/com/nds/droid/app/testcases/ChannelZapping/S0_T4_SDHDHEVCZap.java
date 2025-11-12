package com.nds.droid.app.testcases.ChannelZapping;

import com.nds.droid.app.helper.ServiceSelector;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.stream.StreamListener;
import com.nds.epg.stream.StreamManager;
import com.nds.epg.stream.StreamStateListener;
import com.nds.epg.stream.StreamType;
import com.nds.epg.droid.DroidConfig;

public class S0_T4_SDHDHEVCZap extends TestCase {
    private ServiceSelector serviceSelector = null;
    private StreamManager streamManager = null;
    private Listener listener = null;
    private int[] ChannelNos = new int[4]; // [SD, HD, SD, HEVC]
    private int tuneStep = 0;
    private static final int TOTAL_TUNES = 4; // SD -> HD -> SD -> HEVC
    private String testcaseName = "S0_T4_SDHDHEVCZap ";
    private final int NUM_TUNESTEPS = TOTAL_TUNES;
    private final int STALL_MS = 20 * 1000; //20 seconds

    public boolean init(String sequenceId, TestCaseParam param) {
        boolean retVal = false;
        TestLog.debug(testcaseName + "init start");
        streamManager = StreamManager.getInstance();
        listener = new Listener();
        serviceSelector = new ServiceSelector();
        try {
            streamManager.registerListener(StreamListener.STREAM_STATE_LISTENER, listener);
            // Read pseudo channel numbers from droid.cfg
            DroidConfig drcfg = new DroidConfig();
            drcfg.openDroidCfgFile();
            ChannelNos[0] = drcfg.getInteger("LIVE_VIEW", "ACT_TS_SD_1_SCRAMBLED_SERVICE");
            ChannelNos[1] = drcfg.getInteger("LIVE_VIEW", "ACT_TS_HD_SCRAMBLED_SERVICE");
            ChannelNos[2] = drcfg.getInteger("LIVE_VIEW", "ACT_TS_SD_2_SCRAMBLED_SERVICE");
            ChannelNos[3] = drcfg.getInteger("LIVE_VIEW", "ACT_TS_HEVC_SERVICE");
            drcfg.closeFile();
            TestLog.debug(testcaseName + " SD_1=" + ChannelNos[0] + " HD=" + ChannelNos[1] + " SD_2=" + ChannelNos[2] + " HEVC=" + ChannelNos[3]);
            retVal = true;
        } catch (Exception e) {
            TestLog.debug(testcaseName + " Exception in init: " + e.getMessage());
            e.printStackTrace();
        }
        return retVal;
    }

    public void execute() {
        TestLog.debug(testcaseName + "execute start");
        tuneStep = 0;
        tuneToNext(tuneStep);
        
        for (int i = 0; i < NUM_TUNESTEPS; i++) {
            TestLog.debug(testcaseName + "stall 20 secs for Tuning to idx: " + i);
            stall(STALL_MS);
        }
    }
    /* */
    private void tuneToNext(int tuneStep) {
        try {
            int pseudoCh = 0;
            
            pseudoCh = ChannelNos[tuneStep];
            TestLog.debug(testcaseName + "Tuning to service: " + pseudoCh);
         
            boolean status = serviceSelector.tuneToChannel(pseudoCh);
            if (!status) {
                TestLog.debug(testcaseName + "Tune failed at step " + tuneStep);
                setResult(FAIL);
            }
        } catch (Exception e) {
            TestLog.debug(testcaseName + "Exception in tuneToNext: " + e.getMessage());
            setResult(FAIL);
        }
    }

    public void unInit() {
        TestLog.debug(testcaseName + "unInit start");
        try {
            if (streamManager != null && listener != null) {
                streamManager.deRegisterListener(StreamListener.STREAM_STATE_LISTENER, listener);
            }
        } catch (Exception e) {
            TestLog.debug(testcaseName + "Exception in unInit: " + e.getMessage());
        }
        serviceSelector = null;
        streamManager = null;
        listener = null;
    }

    public class Listener implements StreamStateListener {
        public void streamStateChanged(int streamType, int newState) {
            TestLog.debug(testcaseName + "Listener: streamStateChanged: " + newState + " streamType: " + streamType);
            if ((newState == StreamStateListener.STREAM_STARTED) && (streamType == StreamType.LIVE)) {
                tuneStep++;
                if (tuneStep < TOTAL_TUNES) {
                    tuneToNext(tuneStep);
                } else {
                    TestLog.debug(testcaseName + "All tunes completed. Setting PASS.");
                    setResult(PASS);
                }
            }
        }
    }
}

