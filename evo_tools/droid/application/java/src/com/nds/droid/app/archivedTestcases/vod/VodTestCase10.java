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
 *  File Name           	:  VodTestCase10.java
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
import com.nds.core.oig.classification.Classification;
import com.nds.core.oig.classification.ClassificationList;
import com.nds.core.oig.classification.ClassificationListRequest;
import com.nds.core.vod.VODException;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;

/**
 * Retrieve the Sub classification information from the default Catalog and
 * Default Classification
 */
public class VodTestCase10 extends TestCase {

    /* Will have the classification list retrieved from the catalog */
    public ClassificationList classificationList;

    boolean isSubClassification = false;

    private boolean isResponseFound = false;

    /**
     * Check if OIG server is available.
     */
    public boolean init(String sequenceId, TestCaseParam param) {
        if ((vodSuite.serverInfoList == null || !(vodSuite.serverInfoList
                .size() > 0))) {
            TestLog.debug("[VodTestCase10] [init] No server found ");
            return false;
        }
        requestForClassification();
        return true;
    }

    /**
     * Send a request for sub classification
     */
    public void execute() {

        if (classificationList != null && classificationList.size() > 0) {
            Classification currentClassification = ((Classification) classificationList.elements
                    .elementAt(vodSuite.DEFAULT_CLASSIFICATION_INDEX));

            try {
                ClassificationListRequest classificationListRequest = DroidVODUtils
                        .getClassificationListRequestObject(currentClassification
                                .getID());
                OIGClient.getInstance().sendRequest(classificationListRequest,
                        new ResponseHandler());
                stall(vodSuite.DEFAULT_WAIT);

            } catch (MalformedURLException e) {
                TestLog.debug("Err MalformedURLException" + e.getMessage());
                setResult(FAIL);
            } catch (OIGException e) {
                TestLog.debug("Err OIGException" + e.getMessage());
                setResult(FAIL);
            } catch (VODException e) {
                TestLog.debug("Err VODException" + e.getMessage());
                setResult(FAIL);
            }
        } else {
            TestLog
                    .debug("[VodTestCase10] [execute] classification list is empty");
            setResult(FAIL);
        }

    }

    public void unInit() {
        // To handle the scenario when there is no callback
        if (!isResponseFound) {
            TestLog
                    .debug("[VodTestCase10] [unInit] Callback failed for classification request");
            setResult(FAIL);
        }
    }

    /**
     * Send a request to the OIG server for retrieval of classifications & sub
     * classifications
     */
    private void requestForClassification() {

        try {
            ClassificationListRequest classificationListRequest = DroidVODUtils
                    .getClassificationListRequestObject(vodSuite.DEFAULT_CLASSIFICATION_INDEX);
            vodSuite.oigInstance.sendRequest(classificationListRequest,
                    new ResponseHandler());
            stall(vodSuite.DEFAULT_WAIT);
        } catch (MalformedURLException e) {
            TestLog.debug("Err MalformedURLException" + e.getMessage());
            setResult(FAIL);
        } catch (OIGException e) {
            TestLog.debug("Err OIGException" + e.getMessage());
            setResult(FAIL);
        } catch (VODException e) {
            TestLog.debug("Err VODException" + e.getMessage());
            setResult(FAIL);
        }
    }

    private class ResponseHandler implements RequestListener {

        public void eventRecieved(ResponseEvent responseEvent) {

            TestLog.debug("Response Status" + responseEvent.getStatus()
                    + "Response Type" + responseEvent.getType()
                    + "response Object" + responseEvent.getResponse());

            if (responseEvent.getResponse() != null
                    && responseEvent.getType() == OIGConstants.REQUEST_TYPE_CLASSIFICATION_LIST) {
                if (!isSubClassification) {
                    stall(vodSuite.END_WAIT);
                    classificationList = (ClassificationList) responseEvent
                            .getResponse();
                    isSubClassification = true;
                    setResult(PASS);
                } else {
                    isResponseFound = true;
                    stall(vodSuite.END_WAIT);
                    classificationList = (ClassificationList) responseEvent
                            .getResponse();
                    if (classificationList != null
                            && classificationList.size() > 0) {
                        for (int i = 0; i < classificationList.size(); i++) {
                            try {
                                TestLog.debug("current Classification"
                                        + ((Classification) classificationList
                                                .get(i)).getName());
                            } catch (OIGException e) {
                                TestLog.debug("Err OIGException"
                                        + e.getMessage());
                                setResult(FAIL);
                            }
                        }
                    } else {
                        TestLog
                                .debug("[VodTestCase10.ResponseHandler] [eventRecieved] Sub classification list empty");
                        setResult(FAIL);
                    }
                }
            } else {
                setResult(FAIL);
                TestLog
                        .debug("[VOD TestCase10][Listener] Invalid Response found");
            }
        }

    }
}
