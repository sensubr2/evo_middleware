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
 *   File Name          :    PDL_PVR_DownloadGroupAsset_RecordSeriesEvent_CheckforColapsing.java            
 *   Author             :    V B S Ravi R                   
 *   Date               :    NOV 20, 2015           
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

/**
 * Title: Test for collapsing of group when a ltv event of series id N is
 * recorded and a PDL event of series id of N are downloaded, both should be
 * Collapsed into one group
 * 
 * INIT
 * 
 * 1)1) Set sort criteria.
 * 
 * Execution
 * 
 * 1) Query for the planner event
 * 
 * 
 * 
 * UINIT
 *  1) Validate the test findings.
 *  2) set test result.
 * 
 */
public class PDL_PVR_DownloadGroupAsset_RecordSeriesEvent_CheckforColapsing
        extends TestCase  {

    private String TN = " PDL_PVR_DownloadGroupAsset_RecordEvent_CheckforColapsing, ";
    private int SEARCH_TYPE_PLANNER = 2;

    private GSASearchHelper gsaHelper;
    private SortCriteria sortCriteria;

    private String groupTitle;
    private boolean isGroupTitleFound;

    /**
     * 1) Set sort criteria.
     * 
     */

    public boolean init(String sequenceId, TestCaseParam param) {
        log(TN + "  init started >>>>>>>>>>>>>>>>>>> ");
        gsaHelper = new GSASearchHelper();

        sortCriteria = new SortCriteria();
        sortCriteria.setOrder(SortCriteria.SORT_ORDER_ASCENDING);
        sortCriteria.setType(SortCriteria.SORT_TYPE_START_TIME);
        log(TN + "  init ended >>>>>>>>>>>>>>>>>>> ");
        return true;
    }

    /**
     * 1) Query for the planner event
     */
    public void execute() {

        log(TN + "  execute started >>>>>>>>>>>>>>>>>>> ");

        plannerGSASearch();

        stall(Constants.WAIT_TIME_60_SEC);

        log(TN + "  execute ended >>>>>>>>>>>>>>>>>>> ");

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
     * 1) Validate the test findings.
     * 2) set test result
     * 
     */
    public void unInit() {

        log(TN + "   unInit, Started >>>>>>>>>>>>>>>>");
        boolean result = false;

        log(TN + "   group title   : " + this.groupTitle);

        boolean pdlPVRGroupAssetDownloadValidatiion = PDL_PVRSuite.pdlPVRGroupAssetDownload
                .validation();
        boolean pdlPVRRecordHelperValidation = PDL_PVRSuite.pdlPVRRecordHelper
                .validate();
        boolean isGroupTitleMatching = this.groupTitle.trim().equals(
                PDL_PVRSuite.searchString);

        log(TN + "   pdlPVRGroupAssetDownloadValidation  : "
                + pdlPVRGroupAssetDownloadValidatiion);
        log(TN + "   pdlPVRRecordHelperValidation  : "
                + pdlPVRRecordHelperValidation);
        log(TN + "   pdlPVRRecordHelperValidation  : "
                + pdlPVRRecordHelperValidation);
        log(TN + "   isGroupTitleFound  : " + isGroupTitleFound);
        log(TN + "   isGroupTitleMatching   : " + isGroupTitleMatching);

        result = PDL_PVRSuite.pdlPVRGroupAssetDownload.validation()
                && PDL_PVRSuite.pdlPVRRecordHelper.validate()
                && isGroupTitleFound && isGroupTitleMatching;

        if (result) {
            setResult(PASS);
        } else {
            setResult(FAIL);
        }
        log(TN + "   unInit, Ended >>>>>>>>>>>>>>>>");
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
                                GroupContent event = (GroupContent) content;
                                log(TN + "onGSACallback, Found group event = "
                                        + event.getTitle());
                                groupTitle = event.getTitle();
                                if (null != groupTitle) {
                                    isGroupTitleFound = true;
                                }
                            } else if (ContentSourceType.TYPE_DOWNLOADED == content
                                    .getSource()) {
                                PDLEvent locPDLEvent = (PDLEvent) content;

                                log(TN + "onGSACallback, Downloaded = "
                                        + locPDLEvent.getName());

                            } else if (ContentSourceType.TYPE_RECORDED == content
                                    .getSource()) {

                                XTVEvent recEvent = (XTVEvent) content;

                                log(TN + "onGSACallback, Recorded event = "
                                        + recEvent.getName());

                            }

                        }
                    }
                }
            }

        }
    }

}
