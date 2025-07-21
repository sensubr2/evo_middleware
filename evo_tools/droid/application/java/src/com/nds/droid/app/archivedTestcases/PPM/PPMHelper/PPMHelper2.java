package com.nds.droid.app.testcases.PPM.PPMHelper;

import com.nds.epg.globalsearch.GlobalSearchListener;
import com.nds.epg.globalsearch.GlobalSearchProvider;


public class PPMHelper2{
	
	private GlobalSearchListener gloabalSearchListener;
	private GlobalSearchProvider globalSearchProvider;
	
	private String mainClassName = "PPMHelper2";
	
	
	/*public void searchForBookedEventOnPlanner(DVRFilter[] dvrFilters, GlobalSearchFilter globalSearchFilter, PPMHelper1 pPMHelper1){
	
		gloabalSearchListener = new GlobalSearchListenerImpl();
		globalSearchProvider = pPMHelper1.getGSProvider(
			globalSearchFilter, gloabalSearchListener);
		
		globalSearchFilter.setDVRFilters(dvrFilters);
		
			try {
				globalSearchProvider.startSearch();
				TestLog.info(mainClassName
						+ " execute() start search : wait for notification");
				stall(PPMContantFields.GSA_WIATING_TIME);
			} catch (GlobalSearchException e) {
				TestLog
						.info(mainClassName
								+ " streamStateChanged() GlobalSearchException while starting search "
								+ e.getMessageId());
				e.printStackTrace();
			}
	}*/
	
	
}