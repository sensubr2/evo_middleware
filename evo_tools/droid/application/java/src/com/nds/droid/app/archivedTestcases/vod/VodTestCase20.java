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
 *  Project Name            :  NDS Core EPG Engine
 *  Task/Module Name        :  VOD
 *  File Name               :  VodTestCase20.java
 *  Author                  :  Prathik R
 *
 *****************************************************************************
 */
package com.nds.droid.app.testcases.vod;

import java.net.MalformedURLException;

import com.nds.core.oig.OIGConstants;
import com.nds.core.oig.OIGException;
import com.nds.core.oig.RequestListener;
import com.nds.core.oig.ResponseEvent;
import com.nds.core.oig.StatusListener;
import com.nds.core.oig.asset.AssetList;
import com.nds.core.oig.asset.AssetListRequest;
import com.nds.core.oig.asset.Offer;
import com.nds.core.oig.asset.OfferList;
import com.nds.core.oig.asset.OfferListRequest;
import com.nds.core.oig.asset.SingleAsset;
import com.nds.core.oig.classification.Classification;
import com.nds.core.oig.classification.ClassificationList;
import com.nds.core.oig.classification.ClassificationListRequest;
import com.nds.core.vod.VODException;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;

/**
 * Perform purchase initialization for the selected offers
 */
public class VodTestCase20 extends TestCase {

    /* Offer list for the asset */
    private OfferList offerList;

    /* Selected offer */
    private Offer currentOffer;

    private boolean isOfferListFound = false;

    public boolean isClassificationListFound;

    public boolean isAssetListFound;

    /**
     * Check if OIG server is available.
     */
    public boolean init(String sequenceId, TestCaseParam param) {
        if ((vodSuite.serverInfoList == null || !(vodSuite.serverInfoList
                .size() > 0))) {
            TestLog.debug("[VodTestCase20] [init] No server found ");
            return false;
        }
        requestForClassification();
        return true;
    }

    public void execute() {
        TestLog
                .debug("[VodTestCase20] [execute] Initilizing purchase for the for the default offer");
        if (isClassificationListFound && isAssetListFound && isOfferListFound) {
            if (offerList != null && offerList.size() > 0) {
                try {
                    currentOffer = (Offer) offerList
                            .get(vodSuite.DEFAULT_ASSET_INDEX);
                    currentOffer.initializePurchase(new ResponseHandler());
                    stall(vodSuite.DEFAULT_WAIT);
                } catch (OIGException e) {
                    setResult(FAIL);
                    e.printStackTrace();
                } catch (MalformedURLException e) {
                    setResult(FAIL);
                    e.printStackTrace();
                }
            } else {
                TestLog.debug("[VodTestCase20] [execute] offer list is empty");
                setResult(FAIL);
            }
        } else {
            stall(vodSuite.DEFAULT_WAIT);
            TestLog
                    .debug("[VodTestCase20] [execute] Wait since the required information for proccesing offer list not found");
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

    public void unInit() {
        // To handle the scenario when there is no callback
        if (!isOfferListFound) {
            TestLog.debug("[VodTestCase20] [unInit] Callback expected");
            setResult(FAIL);
        }
    }

    /**
     * 
     * Handles the response for server update, Catalogue, Classification List,
     * Asset List
     * 
     */
    private class ResponseHandler implements RequestListener, StatusListener {

        /* List will have assets retrieved from the OIG server */
        private AssetList assetList;

        public void eventRecieved(ResponseEvent responseEvent) {

            TestLog.debug("Response Status" + responseEvent.getStatus()
                    + "Response Type" + responseEvent.getType()
                    + "response Object" + responseEvent.getResponse());

            if (responseEvent.getResponse() != null) {

                switch (responseEvent.getType()) {

                case OIGConstants.REQUEST_TYPE_CLASSIFICATION_LIST:
                    processResponse((ClassificationList) responseEvent
                            .getResponse());
                    break;

                case OIGConstants.REQUEST_TYPE_ASSET_LIST:
                    if (isClassificationListFound) {
                        assetList = (AssetList) responseEvent.getResponse();
                        requestForAssetOffers();
                    } else {
                        TestLog
                                .debug("[VodTestCase20.ResponseHandler] [eventRecieved] Required information for offerlist not found wait for the callback");
                        stall(vodSuite.END_WAIT);
                    }
                    break;

                case OIGConstants.REQUEST_TYPE_ASSET_OFFER_LIST:
                    if (isClassificationListFound && isAssetListFound) {
                        offerList = (OfferList) responseEvent.getResponse();
                        isOfferListFound = true;
                        stall(vodSuite.END_WAIT);
                    } else {
                        TestLog
                                .debug("[VodTestCase20.ResponseHandler] [eventRecieved] Required information for offerlist not found wait for the callback");
                        stall(vodSuite.END_WAIT);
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

        public void initialisationStatus(int status) {
            TestLog.debug("The status of the request"
                    + Integer.toString(status));

            switch (status) {
            case StatusListener.PURCHASE_INITIALISATION_FAILED:
                TestLog.debug("Purchase Initialization failed");
                setResult(FAIL);
                break;

            case StatusListener.PURCHASE_INITIALISATION_SUCESS:
                TestLog.debug("Purchase initialization sucess");
                stall(vodSuite.END_WAIT);
                setResult(PASS);
                break;
            }
        }

        /**
         * Send a Request for the Asset List and set the filter to be used for
         * the response
         * 
         * @param classificationList
         * 
         */
        private void processResponse(ClassificationList classificationList) {
            if (classificationList != null && classificationList.size() > 0) {
                isClassificationListFound = true;
                try {
                    AssetListRequest assetRequest = DroidVODUtils
                            .getAssetListRequestObject(((Classification) classificationList
                                    .get(vodSuite.DEFAULT_CLASSIFICATION_INDEX))
                                    .getID());
                    assetRequest.setTypesFilter(OIGConstants.ASSET_TYPE_SINGLE);
                    vodSuite.oigInstance.sendRequest(assetRequest,
                            new ResponseHandler());
                    stall(vodSuite.DEFAULT_WAIT);
                } catch (OIGException e) {
                    TestLog.debug("Err OIGException" + e.getMessage());
                    setResult(FAIL);
                } catch (MalformedURLException e) {
                    TestLog.debug("Err MalformedURLException" + e.getMessage());
                    setResult(FAIL);
                }
            } else {
                TestLog
                        .debug("[VodTestCase20.ResponseHandler] [processResponse] Classification list is empty");
                setResult(FAIL);
            }
        }

        /**
         * Request for asset offer
         */
        private void requestForAssetOffers() {
            if (assetList != null && assetList.size() > 0) {
                isAssetListFound = true;
                SingleAsset currentAsset = (SingleAsset) assetList
                        .getElements().elementAt(
                                vodSuite.DEFAULT_ASSET_WITH_OFFER_INDEX);
                OfferListRequest offerRequest = new OfferListRequest(
                        currentAsset.getProgrammeID());
                try {
                    offerRequest
                            .setLanguageCode(vodSuite.DEFAULT_LANGUAGE_CODE);
                    offerRequest.setCount(vodSuite.LIST_COUNT);
                    offerRequest
                            .setParentalRating(vodSuite.DEFAULT_PARENTAL_RATING);
                    currentAsset.requestOffers(offerRequest, this);
                } catch (MalformedURLException e) {
                    setResult(FAIL);
                    TestLog
                            .debug("Err: MalformedURLException"
                                    + e.getMessage());
                } catch (OIGException e) {
                    setResult(FAIL);
                    TestLog.debug("Err: OIGException" + e.getMessage());
                }
                stall(vodSuite.DEFAULT_WAIT);
            } else {
                TestLog
                        .debug("[VodTestCase20.ResponseHandler] [requestForAssetOffers] asset list is empty");
                setResult(FAIL);
            }
        }
    }
}
