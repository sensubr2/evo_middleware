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
 *  File Name               :   XpushTestCase1.java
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
import com.nds.epg.xtvsi.XTVCollectionInfoList;
import com.nds.epg.xtvsi.XTVManager;

/**
 * Test case to Retrieve Xpush Group list.
 */
public class XpushTestCase1 extends TestCase {

    private XTVCollectionInfoList xtvCollectionInfoList;

    public boolean init(String sequenceId, TestCaseParam param) {
        return true;
    }

    public void execute() {

        try {
            xtvCollectionInfoList = XTVManager.getInstance()
                    .getXTVCollectionInfoList(
                            XTVCollectionInfo.COLLECTION_TYPE_XPUSH);

            boolean isInvalidResponseFound = false;
            if (xtvCollectionInfoList != null
                    && xtvCollectionInfoList.size() > 0) {
                TestLog
                        .debug("[XpushTestCase1] [execute] The size of the list is "
                                + xtvCollectionInfoList.size());

                for (int currentElementIndex = 0; currentElementIndex < xtvCollectionInfoList
                        .size(); currentElementIndex++) {
                    XTVCollectionInfo currentPushElement = (XTVCollectionInfo) xtvCollectionInfoList
                            .elementAt(currentElementIndex);
                    if (currentPushElement.getCollectionType() != XTVCollectionInfo.COLLECTION_TYPE_XPUSH) {
                        TestLog
                                .debug("[XpushTestCase1] [execute] Non Xpush event found");
                        isInvalidResponseFound = true;
                        break;
                    }
                }

                if (isInvalidResponseFound) {
                    setResult(FAIL);
                } else {
                    TestLog
                            .debug("[XpushTestCase1] [execute] The list contains collections only of type XPUSH");
                    setResult(PASS);
                }
            } else {
                TestLog
                        .debug("[XpushTestCase1] [execute] Xpush Signup list is empty");
                setResult(FAIL);
            }
        } catch (BookingException e) {
            TestLog.debug("Err: BookingException" + e.getMessage()
                    + e.getMessageId());
            setResult(FAIL);
        }

    }

    public void unInit() {
        TestLog.debug("[XpushTestCase1] [unInit] ");
    }

}
