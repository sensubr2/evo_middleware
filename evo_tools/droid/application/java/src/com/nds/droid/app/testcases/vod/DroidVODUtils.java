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
 *  File Name           	:  DroidVODUtils.java
 *  Author              	:  Prathik R
 *
 *****************************************************************************
 */
package com.nds.droid.app.testcases.vod;

import com.nds.core.oig.OIGClient;
import com.nds.core.oig.OIGConstants;
import com.nds.core.oig.OIGException;
import com.nds.core.oig.asset.AssetListRequest;
import com.nds.core.oig.asset.OfferListRequest;
import com.nds.core.oig.asset.SingleAsset;
import com.nds.core.oig.catalogue.CatalogueIDRequest;
import com.nds.core.oig.classification.ClassificationListRequest;
import com.nds.core.vod.VODException;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.videoguard.VideoGuardException;
import com.nds.epg.videoguard.VideoGuardManager;

public class DroidVODUtils {

    /* OIG client instance */
    public OIGClient oigClient = OIGClient.getInstance();
    /* Flag to notify error in creation of catalog request object */
    public static boolean isCatalogRequestError = false;

    /**
     * Prepare the catalogId request object to be used in the test cases
     * 
     * @return CatalogueIDRequestOIG
     */
    public static CatalogueIDRequest getCatalogIdRequestObject() {

        if (vodSuite.IS_EVOLUTION) {
            TestLog.debug("[DroidVODUtils] [getCatalogIdRequestObject] "
                    + "Requesting information from the Evolution get");
            CatalogueIDRequest catalogueIDRequest = new CatalogueIDRequest(
                    (short) 25264, (short) 65535, "HD");
            return catalogueIDRequest;
        } else {
            String stbVersion = "0.1";
            int currentBouquetID = 0;
            short subBouqetID = (short) 0xFFFF;
            try {
                currentBouquetID = VideoGuardManager.getInstance()
                        .getBouquetID();

            } catch (VideoGuardException e1) {
                TestLog.debug("Err VideoGuardException" + e1.getMessage());
                DroidVODUtils.isCatalogRequestError = true;
            }
            CatalogueIDRequest catalogueIDRequest = new CatalogueIDRequest(
                    (short) currentBouquetID, subBouqetID, stbVersion);

            return catalogueIDRequest;
        }
    }

    /**
     * Prepare the Classification List request object to be used by the Test
     * cases
     * 
     * @param classificationId
     *            classificationId to be used for retrieval of Assets and sub
     *            classification
     * @return ClassificationListRequest ClassificationList Object
     * @throws OIGException
     * @throws VODException
     */
    public static ClassificationListRequest getClassificationListRequestObject(
            int classificationId) throws OIGException, VODException {
        ClassificationListRequest classificationListRequest = new ClassificationListRequest();
        classificationListRequest.setClassificationID(classificationId);
        classificationListRequest
                .setParentalRating(vodSuite.DEFAULT_PARENTAL_RATING);
        classificationListRequest
                .setLanguageCode(vodSuite.DEFAULT_LANGUAGE_CODE);
        classificationListRequest.setCount(vodSuite.LIST_COUNT);
        classificationListRequest
                .setCategoryFilter(OIGConstants.CLASSIFICATION_TYPE_ALL);
        return classificationListRequest;
    }

    /**
     * Prepare the Asset list request object to be used by the test cases
     * 
     * @param classificationId
     *            Classifiactionid to be used for retrieval of assets
     * @return
     * @throws OIGException
     */
    public static AssetListRequest getAssetListRequestObject(
            int classificationId) throws OIGException {

        AssetListRequest assetListRequest = new AssetListRequest();
        assetListRequest.setClassificationID((short) classificationId);
        assetListRequest.setLanguageCode(vodSuite.DEFAULT_LANGUAGE_CODE);
        assetListRequest.setCount(vodSuite.LIST_COUNT);
        assetListRequest.setParentalRating(vodSuite.DEFAULT_PARENTAL_RATING);
        return assetListRequest;
    }

    /**
     * Prepares the offer list object to be used by the test cases
     * 
     * @param currentAsset
     *            CurrentAsset object from which offers need be retrieved
     * @return OfferListRequestObject to be used by the test case
     * @throws OIGException
     */
    public static OfferListRequest getOfferListRequestObject(
            SingleAsset currentAsset) throws OIGException {
        OfferListRequest offerRequest = new OfferListRequest(currentAsset
                .getProgrammeID());
        offerRequest.setLanguageCode(vodSuite.DEFAULT_LANGUAGE_CODE);
        offerRequest.setParentalRating(vodSuite.DEFAULT_PARENTAL_RATING);
        return offerRequest;
    }

    /**
     * Read catalogue id from smart card.
     * 
     * @throws VideoGuardException
     * @throws InvalidParameterException
     */
    public static short readCatalogueIDFromSmartCard()
            throws InvalidParameterException, VideoGuardException {
        short catalogueIdFromCard = -1;
        byte regionBlockIndex = 0;
        byte numberOfBytes = 2;

        byte personalBytes[];

        personalBytes = VideoGuardManager.getInstance().readCAPersonalBytes(
                regionBlockIndex, (byte) 28, numberOfBytes);
        catalogueIdFromCard = (short) ((personalBytes[0] & 0xff) << 8);
        catalogueIdFromCard |= ((personalBytes[1] & 0xff));
        return catalogueIdFromCard;
    }
}
