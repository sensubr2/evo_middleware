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
 *  File Name               :   XpushTestCase9.java
 *  Author                  :   Prathik R
 *
 *****************************************************************************
 */
package com.nds.droid.app.testcases.xpush;

import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.xtvsi.XTVCollectionInfo;

/**
 * Events recorded should not be more than Max recorded events
 */
public class XpushTestCase9 extends TestCase {

    public boolean init(String sequenceId, TestCaseParam param) {
        return XpushUtils.isXpushGroupInformationPresent();
    }

    public void execute() {
        int totalEventCount = 0;
        int currentElementIndex;
        for (currentElementIndex = 0; currentElementIndex < XpushUtils.xtv_collection_info
                .size(); currentElementIndex++) {
            XTVCollectionInfo xtvCollectionInfo = (XTVCollectionInfo) XpushUtils.xtv_collection_info
                    .elementAt(currentElementIndex);
            totalEventCount += xtvCollectionInfo.getNumOfRecordedEvents();
            if (totalEventCount > xtvCollectionInfo.getMaxRecordedEvents()) {
                setResult(FAIL);
                break;
            }
        }
        if (currentElementIndex == XpushUtils.xtv_collection_info.size()) {
            setResult(PASS);
        }
    }

    public void unInit() {
        TestLog.debug("[XpushTestCase9] [unInit] ");
    }

}
