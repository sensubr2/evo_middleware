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
 *  File Name               :   XpushTestCase6.java
 *  Author                  :   Prathik R
 *
 *****************************************************************************
 */
package com.nds.droid.app.testcases.xpush;

import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.appbase.SortType;
import com.nds.epg.xtvsi.BookingException;
import com.nds.epg.xtvsi.XTVEvent;
import com.nds.epg.xtvsi.XTVEventFilter;
import com.nds.epg.xtvsi.XTVEventList;
import com.nds.epg.xtvsi.XTVFilterType;
import com.nds.epg.xtvsi.XTVManager;

/**
 * Retrieve event list with filter type XPUSH_VIEWED
 */
public class XpushTestCase6 extends TestCase {

    public boolean init(String sequenceId, TestCaseParam param) {
        return XpushUtils.isXpushGroupInformationPresent();

    }

    public void execute() {
        XTVEventFilter eventFilter = (XTVEventFilter) XTVEventFilter
                .getXTVEventFilter();
        eventFilter.setXTVFilterType(XTVFilterType.XPUSH_VIEWED);

        XTVEventList xtvEventList;
        try {
            xtvEventList = (XTVEventList) XTVManager.getInstance()
                    .getXTVEventList(eventFilter,
                            SortType.EVENT_START_TIME_REVERSE);
            if (xtvEventList != null && xtvEventList.size() > 0) {
                int currentPushElementIndex = 0;
                for (currentPushElementIndex = 0; currentPushElementIndex < xtvEventList
                        .size(); currentPushElementIndex++) {
                    XTVEvent currentPushEvent = (XTVEvent) xtvEventList
                            .elementAt(currentPushElementIndex);
                    if (!currentPushEvent.getEventViewedStatus()) {
                        TestLog
                                .debug("[XpushTestCase6] [execute] Event not viewed is shown in the list of Viewed events");
                        setResult(FAIL);
                    }
                }
                if (currentPushElementIndex == xtvEventList.size()) {
                    setResult(PASS);
                }
            } else {
                TestLog
                        .debug("[XpushTestCase6] [execute] No events found with the specified filter");
                setResult(PASS);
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
        TestLog.debug("[XpushTestCase6] [unInit] ");
    }

}
