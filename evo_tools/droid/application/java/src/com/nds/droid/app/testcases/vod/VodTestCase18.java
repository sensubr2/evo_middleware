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
 *  File Name               :  VodTestCase18.java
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
 * Retrieve Asset offers from the selected asset
 */
public class VodTestCase18 extends TestCase {

    /* Will hold the assetList */
    private AssetList assetList;

    /* current Asset */
    private SingleAsset currentAsset;

    private boolean isResponseFound = false;

    public boolean isClassificationFound;

    private boolean isAsssetListFound;

    /**
     * Check if OIG server is available.
     */
    public boolean init(String sequenceId, TestCaseParam param) {
        if ((vodSuite.serverInfoList == null || !(vodSuite.serverInfoList
                .size() > 0))) {
            TestLog.debug("[VodTestCase18] [init] No server found ");
            return false;
        }
        requestForClassification();
        return true;
    }

    public void execute() {

        if (assetList != null && assetList.size() > 0) {
            isAsssetListFound = true;
            currentAsset = (SingleAsset) assetList.getElements().elementAt(
                    vodSuite.DEFAULT_ASSET_WITH_OFFER_INDEX);
            OfferListRequest offerRequest = new OfferListRequest(currentAsset
                    .getProgrammeID());
            try {
                offerRequest.setLanguageCode(vodSuite.DEFAULT_LANGUAGE_CODE);
                offerRequest.setCount(vodSuite.LIST_COUNT);
                offerRequest
                        .setParentalRating(vodSuite.DEFAULT_PARENTAL_RATING);
                currentAsset.requestOffers(offerRequest, new ResponseHandler());
            } catch (MalformedURLException e) {
                setResult(FAIL);
                TestLog.debug("Err: MalformedURLException" + e.getMessage());
            } catch (OIGException e) {
                setResult(FAIL);
                TestLog.debug("Err: OIGException" + e.getMessage());
            }
        } else {
            TestLog.debug("[VodTestCase18] [execute] asset list is empty");
            setResult(FAIL);
        }
        stall(vodSuite.DEFAULT_WAIT);

    }

    public void unInit() {
        // To handle the scenario when there is no callback
        if (!isResponseFound) {
            TestLog.debug("[VodTestCase18] [unInit] Callback expected");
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

            TestLog.debug("[VOD TestCase18][Listener] Event Recieved");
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
                    if (isClassificationFound) {
                        assetList = (AssetList) responseEvent.getResponse();
                        stall(vodSuite.END_WAIT);
                    }
                    break;

                case OIGConstants.REQUEST_TYPE_ASSET_OFFER_LIST:
                    if (isClassificationFound && isAsssetListFound) {
                        processResponse((OfferList) responseEvent.getResponse());
                        isResponseFound = true;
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

        /**
         * Send a Request for the Asset List and set the filter to be used for
         * the response
         * 
         * @param classificationList
         * 
         */
        private void processResponse(ClassificationList classificationList) {
            isClassificationFound = true;
            if (classificationList != null && classificationList.size() > 0) {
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
                        .debug("[VodTestCase18.ResponseHandler] [processResponse] Classification list is empty");
                setResult(FAIL);
            }
        }

        /**
         * Traverse through each of the offers and set the test case result
         * 
         * @param offerList
         *            offer list retrieved from the OIG server
         */
        private void processResponse(OfferList offerList) {
            if (offerList != null && offerList.size() > 0) {
                TestLog.debug("Offers Found The offers of current Asset are ");
                for (int currentOfferIndex = 0; currentOfferIndex < offerList
                        .size(); currentOfferIndex++) {
                    try {
                        Offer currentOffer = (Offer) offerList
                                .get(currentOfferIndex);

                        TestLog.debug("Offer No: " + currentOffer.getOfferNo()
                                + " \n Offer Description: "
                                + currentOffer.getDescription()
                                + " \n Offer Expiry: "
                                + currentOffer.getOfferExpiryDateTime()
                                + " \n Offer Start date Time: "
                                + currentOffer.getOfferStartDateTime());
                        setResult(PASS);
                    } catch (OIGException e) {
                        TestLog.debug("Err: OIGException" + e.getMessage());
                        e.printStackTrace();
                    }
                }
            } else {
                TestLog
                        .debug("[VodTestCase18.ResponseHandler] [processResponse] offer list is empty for the selected asset");
                setResult(FAIL);
            }
        }

    }
}
