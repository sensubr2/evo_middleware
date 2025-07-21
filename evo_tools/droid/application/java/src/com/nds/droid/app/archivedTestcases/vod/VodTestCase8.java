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
 *  File Name           	:  VodTestCase8.java
 *  Author              	:  Prathik R
 *
 *****************************************************************************
 */

package com.nds.droid.app.testcases.vod;

import java.net.MalformedURLException;

import com.nds.core.oig.OIGConstants;
import com.nds.core.oig.OIGException;
import com.nds.core.oig.RequestListener;
import com.nds.core.oig.ResponseEvent;
import com.nds.core.oig.classification.ClassificationInfo;
import com.nds.core.oig.classification.ClassificationInfoRequest;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;

/**
 * Send a request to the server based using the classificationInfoRequest
 */
public class VodTestCase8 extends TestCase {

    private boolean isResponseFound = false;

    /**
     * Check if OIG server is available.
     */
    public boolean init(String sequenceId, TestCaseParam param) {
        if ((vodSuite.serverInfoList == null || !(vodSuite.serverInfoList
                .size() > 0))) {
            TestLog.debug("[VodTestCase8] [init] No server found ");
            return false;
        }
        return true;
    }

    public void execute() {

        try {
            ClassificationInfoRequest classificationInfoRequest = new ClassificationInfoRequest(
                    vodSuite.CLASSIFICATION_INFO_KEY);
            vodSuite.oigInstance.sendRequest(classificationInfoRequest,
                    new ResponseHandler());
            stall(vodSuite.DEFAULT_WAIT);
        } catch (OIGException e) {
            TestLog.debug("Err OIGException" + e.getMessage());
            setResult(FAIL);
        } catch (MalformedURLException e) {
            TestLog.debug("Err MalformedURLException" + e.getMessage());
            setResult(FAIL);
        }

    }

    public void unInit() {

        // To handle the scenario when there is no callback
        if (!isResponseFound) {
            TestLog
                    .info("[VodTestCase8] [unInit] Callback failed for classification request");
            setResult(FAIL);
        }

    }

    private class ResponseHandler implements RequestListener {

        public void eventRecieved(ResponseEvent responseEvent) {
            stall(vodSuite.END_WAIT);
            if (responseEvent.getResponse() != null
                    && responseEvent.getType() == OIGConstants.REQUEST_TYPE_CLASSIFICATION_INFO) {
                ClassificationInfo currentClassification = (ClassificationInfo) responseEvent
                        .getResponse();
                if (currentClassification != null) {
                    TestLog.debug("Classification ID"
                            + currentClassification.getClassificationID()
                            + "\n Parental rating"
                            + currentClassification.getParentalRating());
                    setResult(PASS);
                } else {
                    TestLog
                            .debug("[VodTestCase8] Classification element object is null. Check classification key  in the request");
                    setResult(FAIL);
                }
                isResponseFound = true;
            } else {
                TestLog.debug("Invalid response found");
                setResult(FAIL);
            }
        }
    }

}
