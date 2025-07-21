package com.nds.droid.app.testcases.EMD_Metadata;

import com.nds.core.content.Content;
import com.nds.core.content.ContentOriginType;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.globalsearch.*;

/**
 * Created by PratapS on 5/28/2015.
 */
public class GSASearchHelper {

    private static final int PAGE_SIZE = 5;
    private GlobalSearchProvider searchProvider;
    private GSAResultListener testCase;
    private boolean isRetrivalPage = false;


    void startGSASearch(GlobalSearchFilter globalSearchFilter, SortCriteria sortCriteria, GSAResultListener testCaseListener, boolean isRetrivalPage) {

        log(" Starting GSA search");
        this.testCase = testCaseListener;
        this.isRetrivalPage = isRetrivalPage;


        ContentOriginFilter[] originFilters = new ContentOriginFilter[]{ContentOriginFilter
                .getContentOriginFilter(SourceType.VOD)};
        int[] origins = new int[]{ContentOriginType.REMOTE_NETWORK};
        originFilters[0].setOrigin(origins);

        GlobalSearchManager searchManager = GlobalSearchManager.getInstance();
        searchProvider = searchManager.getGlobalSearchProvider(globalSearchFilter,
                sortCriteria, new locGlobalSearchListener());

        try {
            searchProvider.startSearch();
        } catch (GlobalSearchException e) {

            TestLog.info(" startGSASearch :: GlobalSeachException ->errorId "
                    + e.getMessageId());
            e.printStackTrace();
        }
        log("GSA search completed");
    }

    public GlobalSearchFilter getGSASearchFileter(String regionID, int catalogueID, int classificationID, ContentOriginFilter[] originFilters, int maxResults) {
        GlobalSearchFilter searchFilter = GlobalSearchFilter
                .getGlobalSearchFilter();
        searchFilter.setContentOriginFilters(originFilters);
        int resultElementType = SearchFilter.RESULT_ELEMENT_TYPE_INDIVIDUAL
                | SearchFilter.RESULT_ELEMENT_TYPE_GROUP;
        searchFilter.setResultElementType(resultElementType);
        searchFilter.setSource(SourceType.ALL);
        searchFilter.setSearchLanguage("eng");
        searchFilter.setRegionId(regionID);
        searchFilter.setCatalogueId(catalogueID);
        searchFilter.setClassificationId(classificationID);
        // Timeout 3 Sec.
        searchFilter.setTimeLimit(3000);
        searchFilter.setMaxResults(maxResults);
        searchFilter.setThreshold(5);
        return searchFilter;
    }

    private void log(String msg) {
        TestLog.info(msg);
        System.out.println(msg);
    }


    private class locGlobalSearchListener implements GlobalSearchListener {

        public void onGlobalSearchClose(GlobalSearchProvider arg0, int arg1) {

        }

        public void onGlobalSearchError(GlobalSearchProvider arg0, int arg1) {
            log("onGlobalSeachError :: " + arg1);
        }

        public void onGlobalSearchExpand(GlobalSearchProvider arg0, int arg1) {


        }

        public void onGlobalSearchRetrieval(
                GlobalSearchProvider globalSearchProvider, int status) {
            log(" onGlobalSearchRetrieval() :: status " + status);
            try {
                GlobalSearchResultList searchResultList = globalSearchProvider
                        .getSearchResultList();
                if (searchResultList != null) {
                    getSearchList(searchResultList);
                } else {
                    log("onGlobalSearchResultList() :: searchResultList is null ");
                }

                globalSearchProvider.dispose();
            } catch (GlobalSearchException e) {
                log(" onGlobalSearchStop() :: GlobalSearchException "
                        + e.getMessageId());
                e.printStackTrace();
            }

        }

        public void onGlobalSearchStart(
                GlobalSearchProvider globalSearchProvider, int status) {

            log(" onGlobalSearchStart() :: status " + status + " isRetr " + isRetrivalPage);

            if (status == SearchStatus.COMPLETED) {


                if (isRetrivalPage) {
                    // This code is not for SI Data retrival.

                    RetrievalConfig retrievalConfig = new RetrievalConfig();

                    retrievalConfig.setSize(PAGE_SIZE);
                    retrievalConfig.setDirection(RetrievalDirection.FIRST_PAGE);
                    try {
                        globalSearchProvider.retrievePage(retrievalConfig);
                    } catch (IllegalArgumentException e) {
                        log("isRetrivalPage IllegalArgumentExcepion ");
                    } catch (GlobalSearchException e) {
                        log("isRetrivalPage GlobalSearchException " + e.getMessageId());
                        e.printStackTrace();
                    }

                } else {

                    try {

                        int count = globalSearchProvider.getResultCount();
                        log(" onGlobarSeachStart :: count  " + count);
                        if (count == 1) {
                            GlobalSearchResultList list = globalSearchProvider.getSearchResultList();
                            testCase.onGSACallback(list);
                        }
                        globalSearchProvider.dispose();
                    } catch (GlobalSearchException e) {
                        log(" GlobalSearchException " + e.getMessageId());
                        e.printStackTrace();
                    }
                }
            }

        }

        public void onGlobalSearchStop(GlobalSearchProvider arg0, int arg1) {
        }

    }

    private void getSearchList(GlobalSearchResultList list) {
        log(" getSearchList :: list Size" + list.size());
        SearchResultItem resultItem = null;
        Content content = null;
        boolean eventFound = false;
        if (list.size() > 0) {

            testCase.onGSACallback(list);
        } else {
            log(" getSearchList:: List is empty");
        }
    }

}
