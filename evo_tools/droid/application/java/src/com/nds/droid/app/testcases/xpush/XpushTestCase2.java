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
 *  File Name               :   XpushTestCase2.java
 *  Author                  :   Prathik R
 *
 *****************************************************************************
 */

package com.nds.droid.app.testcases.xpush;

import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.xtvsi.BookingException;
import com.nds.epg.xtvsi.XTVCollectionInfo;

/**
 * Retrieve Xpush Signup information
 */
public class XpushTestCase2 extends TestCase {

    public boolean init(String sequenceId, TestCaseParam param) {

        return XpushUtils.isXpushGroupInformationPresent();
    }

    public void execute() {

        for (int currentElementIndex = 0; currentElementIndex < XpushUtils.xtv_collection_info
                .size(); currentElementIndex++) {
            XTVCollectionInfo currentPushElement = (XTVCollectionInfo) XpushUtils.xtv_collection_info
                    .elementAt(currentElementIndex);

            try {
                if (currentPushElement.getCollectionType() == XTVCollectionInfo.COLLECTION_TYPE_XPUSH) {
                    TestLog.debug("[XpushTestCase2] [execute] Collection Type"
                            + currentPushElement.getCollectionType());
                    TestLog
                            .debug("[XpushTestCase2] [execute] Number of recorded events"
                                    + currentPushElement
                                            .getNumOfRecordedEvents());
                    TestLog
                            .debug("[XpushTestCase2] [execute] Maximum number of records that can be recorded on to the disk"
                                    + currentPushElement.getMaxRecordedEvents());
                    TestLog.debug("[XpushTestCase2] [execute] Expiration date"
                            + currentPushElement.getExpirationDate());
                    TestLog
                            .debug("[XpushTestCase2] [execute] Maximum Parental rating"
                                    + currentPushElement.getMaxParentalRating());
                    setResult(PASS);
                } else {
                    TestLog
                            .debug("[XpushTestCase2] [execute] The retrieved collection is not of type XPUSH");
                    setResult(FAIL);
                }
            } catch (BookingException e) {
                TestLog.debug("Err: BookingException" + e.getMessage());
                setResult(FAIL);
            }

        }

    }

    public void unInit() {
        TestLog.debug("[XpushTestCase2] [unInit]");
    }

}
