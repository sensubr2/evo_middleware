/* ***************************************************************************
 *  Copyright (c) 2010  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 *****************************************************************************
 *
 *  Project Name            :   NDS Core EPG Engine
 *  Task/Module Name        :   xpush
 *  File Name               :   XpushTestCase5.java
 *  Author                  :   Prathik R
 *
 *****************************************************************************
 */
package com.nds.droid.app.testcases.xpush;

import com.nds.droid.app.helper.ParameterExtractor;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.appbase.SortType;
import com.nds.epg.stream.PlaybackConfig;
import com.nds.epg.stream.StreamException;
import com.nds.epg.stream.StreamListener;
import com.nds.epg.stream.StreamManager;
import com.nds.epg.stream.StreamStateListener;
import com.nds.epg.xtvsi.BookingException;
import com.nds.epg.xtvsi.XTVEvent;
import com.nds.epg.xtvsi.XTVEventFilter;
import com.nds.epg.xtvsi.XTVEventList;
import com.nds.epg.xtvsi.XTVEventLocator;
import com.nds.epg.xtvsi.XTVFilterType;
import com.nds.epg.xtvsi.XTVManager;

/**
 * Playback of Xpush event
 */
public class XpushTestCase15 extends TestCase implements StreamStateListener {

    private int freeEventIndex;

    private PlaybackConfig playBackConfig;

    public boolean init(String sequenceId, TestCaseParam param) {
        freeEventIndex = ParameterExtractor.getIntParamValue(param,
                "Free_to_air_event_index");
        TestLog.debug("[XpushTestCase15] [init] Index " + freeEventIndex);
        return XpushUtils.isXpushGroupInformationPresent();
    }

    public void execute() {
        XTVEventFilter eventFilter = (XTVEventFilter) XTVEventFilter
                .getXTVEventFilter();
        eventFilter.setXTVFilterType(XTVFilterType.XPUSH_ALL);

        XTVEventList xtvEventList;
        try {
            xtvEventList = (XTVEventList) XTVManager.getInstance()
                    .getXTVEventList(eventFilter,
                            SortType.EVENT_START_TIME_REVERSE);
            XTVEvent freeToAirEvent = (XTVEvent) xtvEventList
                    .elementAt(freeEventIndex);
            playBackConfig = PlaybackConfig.getPlaybackConfig();

            playBackConfig.setPosition(PlaybackConfig.PLAYBACK_OFFSET_START);

            try {

                StreamManager.getInstance().registerListener(
                        StreamListener.STREAM_STATE_LISTENER, this);
                StreamManager.getInstance().playback(
                        (XTVEventLocator) freeToAirEvent.getEventLocator(),
                        playBackConfig);
                stall(10000);

            } catch (InvalidParameterException e) {
                TestLog.debug("InvalidParameterException" + e.getMessageId());
                e.printStackTrace();
            } catch (StreamException e) {
                TestLog.debug("StreamException" + e.getMessageId());
                e.printStackTrace();
            } catch (Exception e) {
                TestLog.debug("Geneal Exception" + e.getMessage());
            }
        } catch (InvalidParameterException e) {
            TestLog.debug("Err: InvalidParameterException" + e.getMessage());
            setResult(FAIL);

        } catch (BookingException e) {
            TestLog.debug("Err: BookingException" + e.getMessage());
            setResult(FAIL);
        }
    }

    public void unInit() {
        TestLog.debug("[XpushTestCase15] [unInit] ");
    }

    public void streamStateChanged(int streamType, int newState) {

        TestLog.debug("Callback for streamstateChanged");
        TestLog.debug("StreamType : " + streamType + "and NewState : "
                + newState);
        if (newState == StreamStateListener.STREAM_STARTED) {
            setResult(PASS);
            TestLog.debug("Test Case Passed");
            stall(0);
        } else {
            TestLog.debug("No STREAM_STARTED callBack : TestCase Failed");
            setResult(FAIL);
        }
    }

}
