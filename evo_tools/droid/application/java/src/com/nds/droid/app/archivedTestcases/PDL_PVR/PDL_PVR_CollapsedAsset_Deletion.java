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
 *   File Name          :    PDL_PVR_CollapsedAsset_Deletion            
 *   Author             :    V B S Ravi R                   
 *   Date               :    DEC 16, 2015           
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
import com.nds.epg.appbase.InvalidLocatorException;
import com.nds.epg.appbase.Locator;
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
import com.nds.epg.xtvsi.BookingException;
import com.nds.epg.xtvsi.CancelOption;
import com.nds.epg.xtvsi.GroupCancelNotificationEvent;
import com.nds.epg.xtvsi.GroupEventCancelNotificationListener;
import com.nds.epg.xtvsi.PDLEvent;
import com.nds.epg.xtvsi.XTVEvent;
import com.nds.epg.xtvsi.XTVManager;

public class PDL_PVR_CollapsedAsset_Deletion extends TestCase {

    private String TN = " PDL_PVR_CollapsedAsset_Deletion, ";
    private int SEARCH_TYPE_PLANNER = 2;

    private GSASearchHelper gsaHelper;
    private SortCriteria sortCriteria;

    private GroupContent groupEvent;
    private boolean isGroupAvailable = false;
    private boolean isGroupDeletedSucessfully = false;

    private GroupEventNotifier gcNotifier;
    private Locator groupLoc, deletedGroupLoc;

    /**
     * 1) Set sort criteria for search result. 2) Search planner for collapsed
     * event.
     */

    public boolean init(String sequenceId, TestCaseParam param) {
        log(TN + "  init started >>>>>>>>>>>>>>>>>>> ");
        gsaHelper = new GSASearchHelper();
        gcNotifier = new GroupEventNotifier();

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
     * 1) Fire query for delete the  collapsed asset
     * 2) For deleting the cancel options used are 
     *    1) delete type : DELETE_ALL_RECORDED_RETAIN_EPISODES
     *    2) Preference type  : DELETION_PREF_TYPE_SERIES
     *    3) includeExplicitBooking  : true;
     */
    public void execute() {

        log(TN + "  execute started >>>>>>>>>>>>>>>>>>> ");

        deleteCollapsedAsset();

        stall(Constants.WAIT_TIME_60_SEC);

        log(TN + "  execute ended >>>>>>>>>>>>>>>>>>> ");

    }

    private void deleteCollapsedAsset() {
        log(" Delete Collapsed  Asset Started  started ");

        log(TN + " onGSACallback, Tyring delete group event = "
                + groupEvent.getTitle());

        XTVManager xtvManager = XTVManager.getInstance();

        CancelOption cancelOptions = xtvManager.getCancelOption();

        cancelOptions
                .setDeleteType(CancelOption.DELETE_ALL_RECORDED_RETAIN_EPISODES);
        cancelOptions
                .setDeletionPreference(CancelOption.DELETION_PREF_TYPE_SERIES);
        cancelOptions.includeExplicitBooking(true);

        try {
            xtvManager.cancelGroupEvent(groupLoc, cancelOptions, gcNotifier);
            log(TN + " onGSACallback, Delete Group content call sucessful ");
        } catch (IllegalArgumentException e) {
            log(TN + " IllegalArgumentException in deletion of  Group content ");
            e.printStackTrace();
        } catch (BookingException e) {
            log(TN + " BookingException in deletion of  Group content ");
            e.printStackTrace();
        }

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
     * 1) Validate deletion  of collapsed asset as expected.
     * 
     */
    public void unInit() {

        log(TN + "   unInit, Started >>>>>>>>>>>>>>>>");
        validate();
        log(TN + "   unInit, Ended >>>>>>>>>>>>>>>>");
    }

    private void validate() {
        boolean result = false;
        boolean isLocatorsSame = false;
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

        log(TN + "   is group available  : " + isGroupAvailable);

        log(TN + "  is Group deleted sucessfully  : "
                + isGroupDeletedSucessfully);

        log(TN + "   The delete requested for Locator  : " + groupLoc);
        log(TN + "   The deleted the asset of locator  : " + deletedGroupLoc);

        try {
            isLocatorsSame = groupLoc.equal(deletedGroupLoc);
        } catch (InvalidLocatorException e) {
            log(TN + "  Exception in comparing locators : " + isLocatorsSame);
            e.printStackTrace();
        }

        log(TN + "  is requested and deleted locators same   : "
                + isLocatorsSame);

        result = PDL_PVRSuite.pdlPVRGroupAssetDownload.validation()
                && PDL_PVRSuite.pdlPVRRecordHelper.validate()
                && isGroupAvailable && isGroupDeletedSucessfully
                && isLocatorsSame;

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

                                groupLoc = groupEvent.getLocator();
                                isGroupAvailable = true;

                                log(TN
                                        + "onGSACallback, Group Locator retrived from GSA query is = "
                                        + groupEvent.getLocator());

                                log(TN + " onGSACallback, Found group event = "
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
            }
        }
    }

    private class GroupEventNotifier implements
            GroupEventCancelNotificationListener {

        /**
         * Method will be triggered to indicate the deletion of the group event.
         * 
         * @param GroupCancelNotificationEvent
         *            will give the values of
         *            com.nds.epg.xtvsi.GroupCancelNotificationEvent
         */
        public void handleGroupEventCancelNotification(
                GroupCancelNotificationEvent groupCancelNotificationEvent) {
            log(TN
                    + "handleGroupEventCancelNotification, Got deletion callback ");

            log(TN
                    + "handleGroupEventCancelNotification, Got dleteted asset locator is "
                    + groupCancelNotificationEvent.getLocator());
            deletedGroupLoc = groupCancelNotificationEvent.getLocator();
            isGroupDeletedSucessfully = true;
            log(TN
                    + "handleGroupEventCancelNotification, Deleted group sucessfully "
                    + isGroupDeletedSucessfully);

        }

    }

}
