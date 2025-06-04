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
 *  File Name               :   XpushTestCase10.java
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
 * PPV event should have expiration data
 */
public class XpushTestCase10 extends TestCase {

    public boolean init(String sequenceId, TestCaseParam param) {
        return XpushUtils.isXpushGroupInformationPresent();
    }

    public void execute() {
        XTVEventFilter eventFilter = (XTVEventFilter) XTVEventFilter
                .getXTVEventFilter();
        eventFilter.setXTVFilterType(XTVFilterType.XPUSH_ALL);
        boolean isInvalidExpirationTime = false;
        XTVEventList xtvEventList;
        try {
            xtvEventList = (XTVEventList) XTVManager.getInstance()
                    .getXTVEventList(eventFilter,
                            SortType.EVENT_START_TIME_REVERSE);
            if (xtvEventList != null && xtvEventList.size() > 0) {
                for (int currentPushElementIndex = 0; currentPushElementIndex < xtvEventList
                        .size(); currentPushElementIndex++) {
                    XTVEvent currentPushEvent = (XTVEvent) xtvEventList
                            .elementAt(currentPushElementIndex);

                    if (currentPushEvent.isPPVEvent()) {
                        long ExpirationDate = -1;
                        ExpirationDate = currentPushEvent
                                .getFinalExpirationDate();

                        if (ExpirationDate != -1) {
                            setResult(PASS);
                        } else {
                            isInvalidExpirationTime = true;
                        }
                    }
                }

                if (isInvalidExpirationTime) {
                    setResult(FAIL);
                } else {
                    setResult(PASS);
                }

            } else {
                TestLog
                        .debug("[XpushTestCase5] [execute] No Xpush events present");
                setResult(FAIL);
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
        TestLog.debug("[XpushTestCase10] [unInit] ");
    }

}
