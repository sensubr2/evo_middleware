/* ***************************************************************************
f *  Copyright (c) 2010  : NDS Ltd.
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
 *  File Name           	:  VodTestCase13.java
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
import com.nds.core.oig.asset.AssetList;
import com.nds.core.oig.asset.AssetListRequest;
import com.nds.core.oig.classification.Classification;
import com.nds.core.oig.classification.ClassificationList;
import com.nds.core.oig.classification.ClassificationListRequest;
import com.nds.core.vod.VODException;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;

/**
 * 
 * Retrieve The AssetList from the selected classification
 */
public class VodTestCase13 extends TestCase {

    /* Will have the classification list retrieved from the catalog */
    public ClassificationList classificationList;

    private boolean isResponseFound = false;

    private boolean isClassificationListFound;

    /**
     * Check if OIG server is available.
     */
    public boolean init(String sequenceId, TestCaseParam param) {
        if ((vodSuite.serverInfoList == null || !(vodSuite.serverInfoList
                .size() > 0))) {
            TestLog.debug("[VodTestCase11] [init] No server found ");
            return false;
        }
        requestForClassification();
        return true;
    }

    /**
     * Check if any error during retrieval of server information or retrieval of
     * catalog information.
     */
    public void execute() {

        Classification defaultClassification;
        try {

            if (classificationList != null && classificationList.size() > 0) {
                isClassificationListFound = true;
                defaultClassification = (Classification) classificationList
                        .get(vodSuite.DEFAULT_CLASSIFICATION_INDEX);
                AssetListRequest assetListRequest = new AssetListRequest();
                assetListRequest
                        .setClassificationID((short) defaultClassification
                                .getID());
                assetListRequest
                        .setLanguageCode(vodSuite.DEFAULT_LANGUAGE_CODE);
                assetListRequest.setCount(vodSuite.LIST_COUNT);
                assetListRequest
                        .setParentalRating(vodSuite.DEFAULT_PARENTAL_RATING);
                OIGClient.getInstance().sendRequest(assetListRequest,
                        new ResponseHandler());
                stall(vodSuite.DEFAULT_WAIT);
            } else {
                TestLog
                        .debug("[VodTestCase13] [execute] Classification list is empty ");
                setResult(FAIL);
            }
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
                    .debug("[VodTestCase13] [unInit] Callback failed for Asset request");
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
            TestLog.debug("[VOD TestCase13][Listener] Event Recieved");
            TestLog.debug("Response Status" + responseEvent.getStatus()
                    + "Response Type" + responseEvent.getType()
                    + "response Object" + responseEvent.getResponse());
            isResponseFound = true;

            if (responseEvent.getResponse() != null) {

                switch (responseEvent.getType()) {

                case OIGConstants.REQUEST_TYPE_CLASSIFICATION_LIST:
                    classificationList = (ClassificationList) responseEvent
                            .getResponse();
                    stall(vodSuite.END_WAIT);
                    break;

                case OIGConstants.REQUEST_TYPE_ASSET_LIST:
                    if (isClassificationListFound) {
                        stall(vodSuite.END_WAIT);
                        AssetList assetList = (AssetList) responseEvent
                                .getResponse();
                        TestLog.debug("Assets recieved. Size"
                                + Integer.toString(assetList.size()));
                        if (assetList != null && assetList.size() > 0) {
                            setResult(PASS);
                        }
                        isResponseFound = true;
                    } else {
                        TestLog
                                .debug("[VodTestCase13.ResponseHandler] [eventRecieved] Classification call back not recieved");
                        stall(vodSuite.DEFAULT_WAIT);
                    }
                    break;

                default:
                    TestLog.debug("Invalid response found");
                    setResult(FAIL);
                    break;
                }
            } else {
                setResult(FAIL);
                TestLog.debug("Invalid response found");
            }

        }
    }
}
