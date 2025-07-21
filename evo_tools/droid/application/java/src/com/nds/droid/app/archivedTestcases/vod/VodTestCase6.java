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
 *  Project Name        	:  NDS Core EPG Engine
 *  Task/Module Name		:  VOD
 *  File Name           	:  VodTestCase6.java
 *  Author              	:  Prathik R
 *
 *****************************************************************************
 */

package com.nds.droid.app.testcases.vod;

import java.net.MalformedURLException;

import com.nds.core.oig.OIGClient;
import com.nds.core.oig.OIGConstants;
import com.nds.core.oig.OIGException;
import com.nds.core.oig.RequestListener;
import com.nds.core.oig.ResponseEvent;
import com.nds.core.oig.classification.ClassificationList;
import com.nds.core.oig.classification.ClassificationListRequest;
import com.nds.core.vod.VODException;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;

/**
 * Request Classification list from the default server.
 */
public class VodTestCase6 extends TestCase {

    private boolean isResponseFound = false;

    /**
     * Check if OIG server is available.
     */
    public boolean init(String sequenceId, TestCaseParam param) {
        if ((vodSuite.serverInfoList == null || !(vodSuite.serverInfoList
                .size() > 0))) {
            TestLog.debug("[VodTestCase6] [init] No server found ");
            return false;
        }
        return true;
    }

    /**
     * Send a request for classification list. Register a listener to be invoked
     * when the information is available
     */
    public void execute() {

        TestLog.debug("[VodTestCase6] [execute] current catalog id "
                + vodSuite.oigInstance.getCatlogueID());
        ClassificationListRequest classificationListRequest = new ClassificationListRequest();
        classificationListRequest.reset();
        try {

            classificationListRequest
                    .setClassificationID(vodSuite.DEFAULT_CLASSIFICATION_INDEX);
            classificationListRequest
                    .setParentalRating(vodSuite.DEFAULT_PARENTAL_RATING);
            classificationListRequest.setLanguageCode("NOR");
            classificationListRequest.setCount(vodSuite.LIST_COUNT);
            classificationListRequest
                    .setCategoryFilter(OIGConstants.CLASSIFICATION_TYPE_ALL);

            OIGClient.getInstance().sendRequest(classificationListRequest,
                    new ResponseHandler());
            stall(vodSuite.DEFAULT_WAIT);
        } catch (MalformedURLException e) {
            setResult(FAIL);
            TestLog.debug("Err MalformedURLException" + e.getMessage());
        } catch (OIGException e) {
            setResult(FAIL);
            TestLog.debug("Err MalformedURLException" + e.getMessage());
        } catch (VODException e) {
            TestLog.debug("Err VODException" + e.getMessage());
            setResult(FAIL);
        }
    }

    public void unInit() {
        // To handle the scenario when there is no callback
        if (!isResponseFound) {
            TestLog
                    .debug("[VodTestCase6] [unInit] Callback failed for classification request");
            setResult(FAIL);
        }
    }

    /**
     * Listener will invoked once the information is available and the displays
     * the classification list
     */
    private class ResponseHandler implements RequestListener {

        public void eventRecieved(ResponseEvent responseEvent) {

            TestLog.debug("Response Status" + responseEvent.getStatus()
                    + "Response Type" + responseEvent.getType()
                    + "response Object" + responseEvent.getResponse());

            if (responseEvent.getResponse() != null
                    && responseEvent.getType() == OIGConstants.REQUEST_TYPE_CLASSIFICATION_LIST) {
                ClassificationList classificationList = (ClassificationList) responseEvent
                        .getResponse();
                isResponseFound = true;
                stall(vodSuite.END_WAIT);
                if (classificationList != null && classificationList.size() > 0) {
                    setResult(PASS);
                    TestLog
                            .debug("[VOD TestCase6][Listener] Classifications recieved"
                                    + classificationList.size());
                } else {
                    TestLog.debug("[VOD TestCase6][Listener] list is Empty");
                    setResult(FAIL);
                }
            } else {
                TestLog
                        .debug("[VOD TestCase6][Listener] Invalid Response found");
                setResult(FAIL);
            }
        }
    }

}
