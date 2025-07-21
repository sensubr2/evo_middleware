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
 *  File Name           	:  VodTestCase16.java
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
import com.nds.core.oig.asset.AssetList;
import com.nds.core.oig.asset.AssetListRequest;
import com.nds.core.oig.asset.ExtendedInfo;
import com.nds.core.oig.asset.SingleAsset;
import com.nds.core.oig.classification.Classification;
import com.nds.core.oig.classification.ClassificationList;
import com.nds.core.oig.classification.ClassificationListRequest;
import com.nds.core.vod.VODException;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;

/**
 * 
 * Display the extended asset information
 */
public class VodTestCase16 extends TestCase {

    /* Will hold the assetList */
    private AssetList assetList;

    private boolean isResponseFound = false;

    public boolean isClassificationListFound;

    private boolean isAssetListFound;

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
            isAssetListFound = true;
            try {
                currentAsset.requestExtendedInfo(new ResponseHandler());
            } catch (MalformedURLException e) {
                setResult(FAIL);
                TestLog.debug("Err: MalformedURLException" + e.getMessage());
            } catch (OIGException e) {
                setResult(FAIL);
                TestLog.debug("Err: OIGException" + e.getMessage());
            }
        } else {
            TestLog.debug("[VodTestCase16] [execute] asset list is empty");
            setResult(FAIL);
        }
        stall(vodSuite.DEFAULT_WAIT);
    }

    public void unInit() {
        // To handle the scenario when there is no callback
        if (!isResponseFound) {
            TestLog.debug("[VodTestCase16] [unInit] Callback expected");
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
     * Handles the response for server update, Catalog, Classification List,
     * Asset List
     * 
     */
    private class ResponseHandler implements RequestListener {

        public void eventRecieved(ResponseEvent responseEvent) {

            TestLog.debug("[VOD TestCase16][Listener] Event Recieved");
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
                        isClassificationListFound = true;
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
                                .debug("[VodTestCase16.ResponseHandler] [eventRecieved] Classification list size is empty");
                        setResult(FAIL);
                    }
                    break;

                case OIGConstants.REQUEST_TYPE_ASSET_LIST:
                    if (isClassificationListFound) {
                        assetList = (AssetList) responseEvent.getResponse();
                        stall(vodSuite.END_WAIT);
                    } else {
                        TestLog
                                .debug("[VodTestCase16.ResponseHandler] [eventRecieved] Classifications not found wait for the callback");
                        stall(vodSuite.DEFAULT_WAIT);
                    }
                    break;

                case OIGConstants.REQUEST_TYPE_ASSET_EXINFO:
                    if (isClassificationListFound && isAssetListFound) {
                        ExtendedInfo extendedInfo = (ExtendedInfo) responseEvent
                                .getResponse();
                        stall(vodSuite.END_WAIT);
                        if (extendedInfo != null) {
                            setResult(PASS);
                            TestLog.debug("Description"
                                    + extendedInfo.getDescription()
                                    + "Duration" + extendedInfo.getDuration()
                                    + "Id" + extendedInfo.getId());
                        } else {
                            TestLog
                                    .debug("[VodTestCase16.ResponseHandler] [eventRecieved] Extended info not found for the selected asset");
                            setResult(FAIL);
                        }
                        isResponseFound = true;
                    } else {
                        TestLog
                                .debug("[VodTestCase16.ResponseHandler] [eventRecieved] Required info for Extended info not found");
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
