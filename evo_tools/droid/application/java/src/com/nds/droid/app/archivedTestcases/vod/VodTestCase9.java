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
 *  File Name           	:  VodTestCase9.java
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
 * 
 * The Retrieved classifications should not have the parental rating greater
 * than as set in the parental rating filter
 * 
 */
public class VodTestCase9 extends TestCase {

    /* Will have the classification list retrieved from the catalog */
    public ClassificationList classificationList;

    private boolean isSubClassification = false;

    private boolean isResponseFound = false;

    /**
     * Check if OIG server is available.
     */
    public boolean init(String sequenceId, TestCaseParam param) {
        if ((vodSuite.serverInfoList == null || !(vodSuite.serverInfoList
                .size() > 0))) {
            TestLog.debug("[VodTestCase9] [init] No server found ");
            return false;
        }
        requestForClassification();
        return true;
    }

    /**
     * Check if any error during retrieval of server information or retrieval of
     * catalog information. Display the catalog information.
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
                    .debug("[VodTestCase9] [Execute] Root classification list is empty");
            setResult(FAIL);
        }
    }

    public void unInit() {

        // To handle the scenario when there is no callback
        if (!isResponseFound) {
            TestLog
                    .info("[VodTestCase9] [unInit] Callback failed for classification request");
            setResult(FAIL);
        }

    }

    /**
     * Send a request to the OIG server for retrieval of classifications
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

            TestLog.debug("[VOD TestCase9][Listener] Event Recieved");
            TestLog.debug("Response Status" + responseEvent.getStatus()
                    + "Response Type" + responseEvent.getType()
                    + "response Object" + responseEvent.getResponse());

            if (responseEvent.getResponse() != null
                    && responseEvent.getType() == OIGConstants.REQUEST_TYPE_CLASSIFICATION_LIST) {
                stall(vodSuite.END_WAIT);
                if (!isSubClassification) {
                    classificationList = (ClassificationList) responseEvent
                            .getResponse();
                    isSubClassification = true;
                } else {
                    isResponseFound = true;
                    stall(vodSuite.END_WAIT);
                    classificationList = (ClassificationList) responseEvent
                            .getResponse();
                    TestLog.debug("Size of the sub classification is"
                            + classificationList.size());
                    int currentElementIndex;

                    if (classificationList != null
                            && classificationList.size() > 0) {
                        for (currentElementIndex = 0; currentElementIndex < classificationList
                                .size(); currentElementIndex++) {
                            try {
                                Classification currentClassification = (Classification) classificationList
                                        .get(currentElementIndex);
                                if (currentClassification.getParentalRating() > vodSuite.DEFAULT_PARENTAL_RATING) {
                                    TestLog
                                            .debug("[VOD TestCase9][Listener] Parental rating is grater than default parental rating");
                                    setResult(FAIL);
                                    break;
                                }
                            } catch (OIGException e) {
                                TestLog.debug("Err OIGException"
                                        + e.getMessage());
                                setResult(FAIL);
                            }
                        }
                        if (currentElementIndex == classificationList.size()) {
                            setResult(PASS);
                        }
                    }
                }
            } else {
                setResult(FAIL);
                TestLog
                        .info("[VOD TestCase9][Listener] Invalid Response found");
            }
        }

    }
}
