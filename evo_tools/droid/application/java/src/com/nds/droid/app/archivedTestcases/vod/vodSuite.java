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
 *  File Name               :  vodSuite.java
 *  Author                  :  Prathik R
 *
 *****************************************************************************
 */
package com.nds.droid.app.testcases.vod;

import java.net.MalformedURLException;

import com.nds.core.ip.ServerInfo;
import com.nds.core.ip.ServerInfoList;
import com.nds.core.oig.OIGClient;
import com.nds.core.oig.OIGConstants;
import com.nds.core.oig.OIGException;
import com.nds.core.oig.RequestListener;
import com.nds.core.oig.ResponseEvent;
import com.nds.core.oig.ServerListUpdateListener;
import com.nds.core.oig.catalogue.CatalogueID;
import com.nds.core.oig.catalogue.CatalogueIDRequest;
import com.nds.droid.app.helper.ParameterExtractor;
import com.nds.droid.framework.testapp.Suite;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.videoguard.VideoGuardException;

public class vodSuite extends Suite implements ServerListUpdateListener,
        RequestListener {

    /** Wait before starting execution of any test cases */
    public static int DEFAULT_INITIAL_WAIT;

    /** Index to be used to select the sever from the available OIG servers */
    public static int DEFAULT_SERVER_INDEX;

    /** The wait to be used after sending each request */
    public static int DEFAULT_WAIT;

    /** To retrieve the root classification */
    public static int DEFAULT_CLASSIFICATION_INDEX;

    /** Index from which assets needs to be retrieved */
    public static int DEFAULT_ASSET_INDEX;

    /** Language to be set for the classification/Asset requests */
    public static String DEFAULT_LANGUAGE_CODE;

    /** Parental rating to be set for classification/Asset request */
    public static short DEFAULT_PARENTAL_RATING;

    /** Default List count */
    public static short LIST_COUNT;

    /** Index of the asset having offer */
    public static int DEFAULT_ASSET_WITH_OFFER_INDEX;

    /** List having the available OIG server */
    public static ServerInfoList serverInfoList;

    /** Key to be used for sending classificationinfo request */
    public static String CLASSIFICATION_INFO_KEY = "urn:nnds:Metro:metadata:MediaTypeCS:2007:2.1.2";

    /** OIGClient instance */
    public static OIGClient oigInstance = OIGClient.getInstance();

    /** Has information related to the Server in use */
    public static ServerInfo CURRENT_SERVER_IN_USE;

    /** Headend on which test cases are running */
    public static boolean IS_EVOLUTION;

    /** End the wait time after getting the call back */
    public static int END_WAIT = 100;
    /**
     * Catalog id from which Classifications, Assets, Offers need to be
     * retrieved
     */
    public static short CATALOG_ID;

    public void init(TestCaseParam param) {
        initializeParameters(param);
        oigInstance.registerServerListUpdateListener(this);
        stall(vodSuite.DEFAULT_INITIAL_WAIT);

    }

    public void unInit() {

    }

    public void listUpdated(int status) {
        if (status == OIGConstants.SERVER_LIST_ACQUIRED) {
            TestLog.debug("[vodSuite] [listUpdated] Server_list_acquired");
            serverInfoList = OIGClient.getInstance().getServerInfoList();
            if (serverInfoList != null) {
                CURRENT_SERVER_IN_USE = (ServerInfo) serverInfoList
                        .elementAt(DEFAULT_SERVER_INDEX);
                oigInstance.setOIGServerInfo(CURRENT_SERVER_IN_USE);
                CatalogueIDRequest catalogueIDRequest = DroidVODUtils
                        .getCatalogIdRequestObject();
                try {
                    oigInstance.sendRequest(catalogueIDRequest, this);
                } catch (MalformedURLException e) {
                    TestLog.debug("Err MalformedURLException" + e.getMessage());
                } catch (OIGException e) {
                    TestLog.debug("Err OIGException" + e.getMessage());
                }
            }
        } else {
            TestLog.debug("[vodSuite] [listUpdated] No servers found");
        }

    }

    /**
     * The method initializes the constants with the values read from the
     * vodSuite.xml.The constants will be used by the test cases
     * 
     * @param param
     *            TestCaseParam object to extract the initial parameters
     */
    private void initializeParameters(TestCaseParam param) {

        DEFAULT_INITIAL_WAIT = ParameterExtractor.getIntParamValue(param,
                "initial_wait");
        DEFAULT_SERVER_INDEX = ParameterExtractor.getIntParamValue(param,
                "default_server_index");

        DEFAULT_WAIT = ParameterExtractor.getIntParamValue(param,
                "default_wait");

        DEFAULT_CLASSIFICATION_INDEX = ParameterExtractor.getIntParamValue(
                param, "default_classification_index");

        DEFAULT_ASSET_INDEX = ParameterExtractor.getIntParamValue(param,
                "default_asset_index");

        DEFAULT_LANGUAGE_CODE = ParameterExtractor.getStringParamValue(param,
                "default_language_code");

        DEFAULT_PARENTAL_RATING = (short) ParameterExtractor.getIntParamValue(
                param, "default_parental_rating");

        LIST_COUNT = (short) ParameterExtractor.getIntParamValue(param,
                "default_list_count");

        DEFAULT_ASSET_WITH_OFFER_INDEX = ParameterExtractor.getIntParamValue(
                param, "asset_with_offer_index");

        IS_EVOLUTION = ParameterExtractor.getStringParamValue(param,
                "is_evolution").equals("true") ? true : false;
    }

    public void eventRecieved(ResponseEvent responseEvent) {
        TestLog.debug("[vodSuite] [eventRecieved] " + responseEvent.getType()
                + responseEvent.getStatus());
        if (responseEvent.getResponse() != null
                && responseEvent.getType() == OIGConstants.REQUEST_TYPE_CATALOGUE_ID) {
            CATALOG_ID = ((CatalogueID) responseEvent.getResponse())
                    .getCatalogueID();
            oigInstance.setCatalogueID(CATALOG_ID);
        } else {
            /*
             * Read the catalog id from the smart card
             */
            try {
                CATALOG_ID = DroidVODUtils.readCatalogueIDFromSmartCard();
                TestLog
                        .debug("[vodSuite] [eventRecieved] Catalog set from the smart card "
                                + CATALOG_ID);
                oigInstance.setCatalogueID(CATALOG_ID);
            } catch (InvalidParameterException e) {
                TestLog.debug("Err InvalidParameterException" + e.getMessage());
            } catch (VideoGuardException e) {
                TestLog.debug("Err VideoGuardException" + e.getMessage());
            }
        }
    }

}
