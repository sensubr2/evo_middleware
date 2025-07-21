/*****************************************************************************
 *  
Copyright (c) 2015  : Cisco Video Technologies India Pvt Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in Cisco Video Technologies India Pvt Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 *****************************************************************************
 *
 *   Project Name       :    PVR         
 *   Task/Module Name   :    PDL_PVR
 *   File Name          :    PDL_PVR_CollapsedAsset_Expansion            
 *   Author             :    V B S Ravi R                   
 *   Date               :    DEC 10, 2015           
 *****************************************************************************/

package com.nds.droid.app.testcases.PDL_PVR;

import com.nds.core.content.Content;
import com.nds.core.content.ContentSourceType;
import com.nds.droid.app.helper.Constants;
import com.nds.droid.app.helper.GSAResultListener;
import com.nds.droid.app.helper.GSASearchHelper;
import com.nds.droid.app.testcases.PPM.PPMHelper.PPMContantFields;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.globalsearch.ContentFilterConstants;
import com.nds.epg.globalsearch.DVRFilter;
import com.nds.epg.globalsearch.GlobalSearchFilter;
import com.nds.epg.globalsearch.GlobalSearchResultList;
import com.nds.epg.globalsearch.SearchFields;
import com.nds.epg.globalsearch.SearchFilter;
import com.nds.epg.globalsearch.SearchResultItem;
import com.nds.epg.globalsearch.SortCriteria;
import com.nds.epg.globalsearch.SourceType;
import com.nds.epg.si.event.GroupContent;
import com.nds.epg.xtvsi.PDLEvent;
import com.nds.epg.xtvsi.XTVEvent;

public class PDL_PVR_CollapsedAsset_Expansion extends TestCase {

    private String TN = " PDL_PVR_CollapsedAsset_Expansion, ";
    private int SEARCH_TYPE_PLANNER = 2;
    private int SEARCH_TYPE_EXPANSION = 3;

    private GSASearchHelper gsaHelper;
    private SortCriteria sortCriteria;

    private GroupContent groupEvent;
    private boolean isDownloadFound;
    private boolean isRecordedContentFound;

    /**
     * 1) Set sort criteria for search result. 2) Search planner for collapsed
     * event.
     */

    public boolean init(String sequenceId, TestCaseParam param) {
        log(TN + "  init started >>>>>>>>>>>>>>>>>>> ");
        gsaHelper = new GSASearchHelper();

        sortCriteria = new SortCriteria();
        sortCriteria.setOrder(SortCriteria.SORT_ORDER_ASCENDING);
        sortCriteria.setType(SortCriteria.SORT_TYPE_START_TIME);
        log(TN + "  init ended >>>>>>>>>>>>>>>>>>> ");

        log(TN + "  execute started >>>>>>>>>>>>>>>>>>> ");

        plannerGSASearch();

        stall(Constants.WAIT_TIME_60_SEC);

        log(TN + "  execute ended >>>>>>>>>>>>>>>>>>> ");
        return true;
    }

    /**
     * 1) Fire query for expansion of collapsed asset
     */
    public void execute() {

        log(TN + "  execute started >>>>>>>>>>>>>>>>>>> ");

        expansionGSASearch();

        stall(Constants.WAIT_TIME_60_SEC);

        log(TN + "  execute ended >>>>>>>>>>>>>>>>>>> ");

    }

    private void expansionGSASearch() {
        try {
            log(" expansion GSA Search  started ");
            int sourceType = SourceType.RECORDED | SourceType.PDL;
            int searchField = SearchFields.TITLE;
            String languageCode = "eng";

            GlobalSearchFilter globalSearchFilter = getGSPlannerFilter(
                    sourceType, searchField, languageCode);
            DVRFilter dvrFilters[] = new DVRFilter[2];
            dvrFilters[0] = DVRFilter.getDVRFilter();
            dvrFilters[0]
                    .setBookingType(ContentFilterConstants.CONTENT_BOOKING_TYPE_FILTER_EXPLICIT);

            dvrFilters[1] = DVRFilter.getDVRFilter();
            dvrFilters[1]
                    .setBookingType(ContentFilterConstants.CONTENT_BOOKING_TYPE_FILTER_DOWNLOAD);

            globalSearchFilter.setDVRFilters(dvrFilters);

            globalSearchFilter.setGroupContentLocator(groupEvent.getLocator());
            gsaHelper.startGSASearch(globalSearchFilter, sortCriteria,
                    new gsaSearchListener(SEARCH_TYPE_EXPANSION), true);
        } catch (Exception e) {
            log(TN + " Exception in execution " + e.getMessage());
            e.printStackTrace();
        }
        log("expansion  GSA Search  ended ");

    }

    private void plannerGSASearch() {
        try {
            log(" planner GSA Search  started ");
            int sourceType = SourceType.RECORDED | SourceType.PDL;
            int searchField = SearchFields.TITLE;
            String languageCode = "eng";

            GlobalSearchFilter globalSearchFilter = getGSPlannerFilter(
                    sourceType, searchField, languageCode);
            DVRFilter dvrFilters[] = new DVRFilter[2];
            dvrFilters[0] = DVRFilter.getDVRFilter();
            dvrFilters[0]
                    .setBookingType(ContentFilterConstants.CONTENT_BOOKING_TYPE_FILTER_EXPLICIT);

            dvrFilters[1] = DVRFilter.getDVRFilter();
            dvrFilters[1]
                    .setBookingType(ContentFilterConstants.CONTENT_BOOKING_TYPE_FILTER_DOWNLOAD);

            globalSearchFilter
                    .setResultElementType(SearchFilter.RESULT_ELEMENT_TYPE_GROUP
                            | SearchFilter.RESULT_ELEMENT_TYPE_INDIVIDUAL);

            globalSearchFilter.setGroupType(GroupContent.GROUP_TYPE_SERIES
                    | GroupContent.GROUP_TYPE_PRESENTATION
                    | GroupContent.GROUP_TYPE_ACTIVE_SERIES);
            globalSearchFilter.setDVRFilters(dvrFilters);
            gsaHelper.startGSASearch(globalSearchFilter, sortCriteria,
                    new gsaSearchListener(SEARCH_TYPE_PLANNER), true);
        } catch (Exception e) {
            log(TN + " Exception in execution " + e.getMessage());
            e.printStackTrace();
        }
        log(" planner GSA Search  ended ");

    }

    public GlobalSearchFilter getGSPlannerFilter(int sourceType,
            int searchField, String languageCode) {

        GlobalSearchFilter globalSearchFilter = GlobalSearchFilter
                .getGlobalSearchFilter();
        globalSearchFilter.setSource(sourceType);
        // globalSearchFilter.setSearchField(searchField);
        globalSearchFilter.setMaxResults(PPMContantFields.MAX_GSA_RESULTS);
        // globalSearchFilter.setSearchLanguage(languageCode);
        globalSearchFilter.setThreshold(PPMContantFields.GSA_THRESHOLD_LIMIT);

        return globalSearchFilter;
    }

    /**
     * 1) Validate expansion of collapsed asset as expected.
     * 
     */
    public void unInit() {

        log(TN + "   unInit, Started >>>>>>>>>>>>>>>>");
        validate();
        log(TN + "   unInit, Ended >>>>>>>>>>>>>>>>");
    }

    private void validate() {
        boolean result = false;

        boolean pdlPVRGroupAssetDownloadValidatiion = PDL_PVRSuite.pdlPVRGroupAssetDownload
                .validation();
        boolean pdlPVRRecordHelperValidation = PDL_PVRSuite.pdlPVRRecordHelper
                .validate();

        log(TN + "   pdlPVRGroupAssetDownloadValidation  : "
                + pdlPVRGroupAssetDownloadValidatiion);
        log(TN + "   pdlPVRRecordHelperValidation  : "
                + pdlPVRRecordHelperValidation);
        log(TN + "   pdlPVRRecordHelperValidation  : "
                + pdlPVRRecordHelperValidation);
        log(TN + "   isDownloadFound  : " + isDownloadFound);
        log(TN + "   isRecordedContentFound  : " + isRecordedContentFound);

        result = PDL_PVRSuite.pdlPVRGroupAssetDownload.validation()
                && PDL_PVRSuite.pdlPVRRecordHelper.validate()
                && isDownloadFound && isRecordedContentFound;

        if (result) {
            setResult(PASS);
        } else {
            setResult(FAIL);
        }
    }

    private void log(String msg) {
        TestLog.debug(msg);
    }

    private class gsaSearchListener implements GSAResultListener {

        private int searchType;

        public gsaSearchListener(int type) {
            this.searchType = type;
        }

        public void onGSACallback(GlobalSearchResultList list) {

            log("  onGSACallback search type  " + searchType);
            if (searchType == SEARCH_TYPE_PLANNER) {

                log(" >>>>> getPDLAssetsList " + list.size());

                SearchResultItem gsResult;

                for (int i = 0; i < list.size(); i++) {
                    gsResult = (SearchResultItem) list.elementAt(i);

                    log(TN + "onGSACallback, gsResult = " + gsResult);

                    if (gsResult != null) {

                        log(TN + "onGSACallback, gsResult is collapsed  = "
                                + gsResult.isCollapsed());
                        Content content = gsResult.getContent();

                        if (content != null) {
                            // enable below TestLog.info on failure to debug
                            log(TN + "onGSACallback, Content Source = "
                                    + content.getSource());

                            if (ContentSourceType.TYPE_GROUP == content
                                    .getSource()) {
                                groupEvent = (GroupContent) content;
                                log(TN + "onGSACallback, Found group event = "
                                        + groupEvent.getTitle());
                            } else if (ContentSourceType.TYPE_DOWNLOADED == content
                                    .getSource()) {
                                PDLEvent locPDLEvent = (PDLEvent) content;
                                log(TN + "onGSACallback, Found Downloaded = "
                                        + locPDLEvent.getName());

                            } else if (ContentSourceType.TYPE_RECORDED == content
                                    .getSource()) {

                                XTVEvent recEvent = (XTVEvent) content;
                                log(TN
                                        + "onGSACallback, Found Recorded event = "
                                        + recEvent.getName());

                            }

                        }
                    }
                }
            } else if (searchType == SEARCH_TYPE_EXPANSION) {

                log(" >>>>>  SEARCH_TYPE_EXPANSION getPDLAssetsList "
                        + list.size());

                SearchResultItem gsResult;

                for (int i = 0; i < list.size(); i++) {
                    gsResult = (SearchResultItem) list.elementAt(i);

                    log(TN + "onGSACallback, gsResult = " + gsResult);

                    if (gsResult != null) {

                        log(TN + "onGSACallback, gsResult is collapsed  = "
                                + gsResult.isCollapsed());
                        Content content = gsResult.getContent();

                        if (content != null) {
                            // enable below TestLog.info on failure to debug
                            log(TN + "onGSACallback, Content Source = "
                                    + content.getSource());

                            if (ContentSourceType.TYPE_GROUP == content
                                    .getSource()) {
                                groupEvent = (GroupContent) content;
                                log(TN + "onGSACallback, Found group event = "
                                        + groupEvent.getTitle());

                            } else if (ContentSourceType.TYPE_DOWNLOADED == content
                                    .getSource()) {
                                PDLEvent locPDLEvent = (PDLEvent) content;
                                isDownloadFound = true;
                                log(TN + "onGSACallback, Found Downloaded = "
                                        + locPDLEvent.getName());

                            } else if (ContentSourceType.TYPE_RECORDED == content
                                    .getSource()) {

                                XTVEvent recEvent = (XTVEvent) content;
                                isRecordedContentFound = true;
                                log(TN
                                        + "onGSACallback, Found Recorded event = "
                                        + recEvent.getName());

                            }

                        }
                    }
                }

            }

        }
    }

}
