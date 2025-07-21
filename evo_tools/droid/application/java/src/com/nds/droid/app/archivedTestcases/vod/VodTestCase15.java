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
 *  File Name           	:  VodTestCase15.java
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
import com.nds.core.oig.asset.AssetMediaListRequest;
import com.nds.core.oig.asset.SingleAsset;
import com.nds.core.oig.classification.Classification;
import com.nds.core.oig.classification.ClassificationList;
import com.nds.core.oig.classification.ClassificationListRequest;
import com.nds.core.oig.media.MediaList;
import com.nds.core.vod.VODException;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;

/**
 * Send Media request for the selected asset
 */
public class VodTestCase15 extends TestCase {

    /* Will hold the assetList */
    private AssetList assetList;

    private boolean isMediaFound = false;

    public boolean isClassificationsListFound;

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

    public void execute() {

        if (assetList != null && assetList.size() > 0) {
            SingleAsset currentAsset = (SingleAsset) assetList.getElements()
                    .elementAt(vodSuite.DEFAULT_ASSET_INDEX);
            int assetProgId = currentAsset.getProgrammeID();
            AssetMediaListRequest assetMediaRequest = new AssetMediaListRequest(
                    assetProgId);
            try {
                assetMediaRequest.setCount(vodSuite.LIST_COUNT);
                assetMediaRequest
                        .setLanguageCode(vodSuite.DEFAULT_LANGUAGE_CODE);
                assetMediaRequest
                        .setParentalRating(vodSuite.DEFAULT_PARENTAL_RATING);
                assetMediaRequest
                        .setClassificationID(vodSuite.DEFAULT_CLASSIFICATION_INDEX);
                assetMediaRequest.setMediaType(OIGConstants.MEDIA_FILTER_ALL);
                assetMediaRequest
                        .setClassificationID(vodSuite.DEFAULT_CLASSIFICATION_INDEX);
                OIGClient.getInstance().sendRequest(assetMediaRequest,
                        new ResponseHandler());
                stall(vodSuite.DEFAULT_WAIT);
            } catch (MalformedURLException e) {
                setResult(FAIL);
                TestLog.debug("Err: MalformedURLException " + e.getMessage());
            } catch (OIGException e) {
                setResult(FAIL);
                TestLog.debug("Err: OIGException" + e.getMessage());
            }
            stall(vodSuite.DEFAULT_WAIT);
        } else {
            TestLog.debug("[VodTestCase15] [execute] Asset List is empty");
            setResult(FAIL);
        }
    }

    public void unInit() {
        // To handle the scenario when there is no callback
        if (!isMediaFound) {
            TestLog.debug("[VodTestCase15] [unInit] Callback expected");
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

    /**
     * 
     * Handles the response for server update, Catalogue, Classification List,
     * Asset List
     * 
     */
    private class ResponseHandler implements RequestListener {

        public void eventRecieved(ResponseEvent responseEvent) {

            TestLog.debug("[VOD TestCase15][Listener] Event Recieved");
            TestLog.debug("Response Status" + responseEvent.getStatus()
                    + "Response Type" + responseEvent.getType()
                    + "response Object" + responseEvent.getResponse());

            if (responseEvent.getResponse() != null) {

                switch (responseEvent.getType()) {

                case OIGConstants.REQUEST_TYPE_CLASSIFICATION_LIST:
                    ClassificationList classificationList = (ClassificationList) responseEvent
                            .getResponse();
                    if (classificationList != null
                            && classificationList.size() > 0) {
                        isClassificationsListFound = true;
                        try {
                            AssetListRequest assetRequest = DroidVODUtils
                                    .getAssetListRequestObject(((Classification) classificationList
                                            .get(vodSuite.DEFAULT_CLASSIFICATION_INDEX))
                                            .getID());
                            vodSuite.oigInstance.sendRequest(assetRequest,
                                    new ResponseHandler());
                            stall(vodSuite.DEFAULT_WAIT);
                        } catch (OIGException e) {
                            TestLog.debug("Err OIGException" + e.getMessage());
                            setResult(FAIL);
                        } catch (MalformedURLException e) {
                            TestLog.debug("Err MalformedURLException"
                                    + e.getMessage());
                            setResult(FAIL);
                        }
                    } else {
                        TestLog
                                .debug("[VodTestCase15.ResponseHandler] [eventRecieved] Classsification list is empty");
                        setResult(FAIL);
                    }
                    break;

                case OIGConstants.REQUEST_TYPE_ASSET_LIST:
                    if (isClassificationsListFound) {
                        assetList = (AssetList) responseEvent.getResponse();
                        stall(vodSuite.END_WAIT);
                    } else {
                        TestLog
                                .debug("[VodTestCase15.ResponseHandler] [eventRecieved] Classification list not found wait for callback");
                        stall(vodSuite.DEFAULT_WAIT);
                    }
                    break;

                case OIGConstants.REQUEST_TYPE_ASSET_MEDIA_LIST:
                    isMediaFound = true;
                    stall(vodSuite.END_WAIT);
                    MediaList mediaList = (MediaList) responseEvent
                            .getResponse();
                    setResult(PASS);
                    if (mediaList != null && mediaList.size() > 0) {
                        TestLog.debug("Media list size" + mediaList.size());
                    } else {
                        TestLog
                                .debug("[VodTestCase15.ResponseHandler] [eventRecieved] Media list is empty");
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
