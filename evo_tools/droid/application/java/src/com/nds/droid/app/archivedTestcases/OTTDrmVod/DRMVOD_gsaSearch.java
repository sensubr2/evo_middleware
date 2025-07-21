/* ***************************************************************************
 *  Copyright (c) 2011  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 *****************************************************************************
 *
 *  Project Name            :   MHC Droid
 *  Task/Module Name        :   com.nds.droid.app.testcases.OTTDrmVod
 *  File Name               :   DRMVOD_gsaSearch.java
 *  Author                  :   Manjunath B
 *
 *****************************************************************************
 */

package com.nds.droid.app.testcases.OTTDrmVod;

import com.nds.droid.framework.util.TestLog;
import com.nds.core.content.Content;
import com.nds.core.content.ContentSourceType;
import com.nds.epg.appbase.Locator;
import com.nds.epg.globalsearch.GlobalSearchException;
import com.nds.epg.globalsearch.GlobalSearchFilter;
import com.nds.epg.globalsearch.GlobalSearchListener;
import com.nds.epg.globalsearch.GlobalSearchManager;
import com.nds.epg.globalsearch.GlobalSearchProvider;
import com.nds.epg.globalsearch.GlobalSearchResultList;
import com.nds.epg.globalsearch.RetrievalConfig;
import com.nds.epg.globalsearch.RetrievalDirection;
import com.nds.epg.globalsearch.SearchResultItem;
import com.nds.epg.globalsearch.SearchStatus;
import com.nds.epg.globalsearch.SortCriteria;
import com.nds.epg.globalsearch.SourceType;
import com.nds.epg.xtvsi.IPEvent;

/**
 * 
 * 
 *
 *
 *
 *
 * 
 */
public class DRMVOD_gsaSearch implements GlobalSearchListener
{
	GlobalSearchFilter gsFilter;
	SortCriteria sortCriteria;
	GlobalSearchProvider gsProvider;
	GlobalSearchManager gsManager;
	GlobalSearchResultList gsResultList;
	RetrievalConfig retrievalConfig;
	boolean status;
	boolean retrieveInitiated;
	int totalResultCount;
	Content content;
	IPEvent ipEvent;
	String className = "DRMVOD_gsaSearch: ";
	boolean isGsaStarted;
	SearchResultItem gsResult;
	public static boolean isGsaClosed;

	public boolean doGsaSearch()
	{
		try 
		{
			System.out.println(className + "doGsaSearch: GSA Search starts to get VOD asset lists");
			gsFilter = GlobalSearchFilter.getGlobalSearchFilter();
			gsFilter.setSource(SourceType.VOD);
			gsFilter.setMaxResults(20);
			
			System.out.println(className + "doGsaSearch: catlougeIDValue:" +DRMVOD_metadataHelper.catlougeIDValue);
			System.out.println(className + "doGsaSearch: classificationIDValue:" +DRMVOD_metadataHelper.classificationIDValue);
			
			gsFilter.setCatalogueId(Integer.parseInt(DRMVOD_metadataHelper.catlougeIDValue));
			gsFilter.setClassificationId(Integer.parseInt(DRMVOD_metadataHelper.classificationIDValue));
			
			sortCriteria = new SortCriteria();
			sortCriteria.setOrder(SortCriteria.SORT_ORDER_ASCENDING);
			sortCriteria.setType(SortCriteria.SORT_TYPE_TITLE);

			gsManager = GlobalSearchManager.getInstance();
			gsProvider = gsManager.getGlobalSearchProvider(gsFilter, sortCriteria, this);
			status = true;
		} 
		catch (NumberFormatException e)
		{
			System.out.println(className + "doGsaSearch: !!!!! NumberFormatException");
			status = false;
		}
		catch (Exception e)
		{
			System.out.println(className + "doGsaSearch: !!!!! Exception");
			status = false;
		}

		if (status) 
		{
			try
			{
				gsProvider.startSearch();
				isGsaStarted = true;
				System.out.println(className + "doGsaSearch: Global Search started successfully");
			}
			catch (GlobalSearchException e)
			{
				System.out.println(className + "doGsaSearch: !!!!! GlobalSearchException:" + e.getMessageId());
				status = false;
			}
		}

		return isGsaStarted;
	}

	public boolean doGsaSearch1(String str)
	{
		try 
		{
			System.out.println(className + "doGsaSearch: GSA Search starts to get VOD asset lists");
			gsFilter = GlobalSearchFilter.getGlobalSearchFilter();
			gsFilter.setSource(SourceType.VOD);
			gsFilter.setMaxResults(20);
			gsFilter.setString(str, 1);
			
			System.out.println(className + "doGsaSearch: catlougeIDValue:" +DRMVOD_metadataHelper.catlougeIDValue);
			System.out.println(className + "doGsaSearch: classificationIDValue:" +DRMVOD_metadataHelper.classificationIDValue);
			
			gsFilter.setCatalogueId(Integer.parseInt(DRMVOD_metadataHelper.catlougeIDValue));
			gsFilter.setClassificationId(Integer.parseInt(DRMVOD_metadataHelper.classificationIDValue));
			
			sortCriteria = new SortCriteria();
			sortCriteria.setOrder(SortCriteria.SORT_ORDER_ASCENDING);
			sortCriteria.setType(SortCriteria.SORT_TYPE_TITLE);

			gsManager = GlobalSearchManager.getInstance();
			gsProvider = gsManager.getGlobalSearchProvider(gsFilter, sortCriteria, this);
			status = true;
		} 
		catch (NumberFormatException e)
		{
			System.out.println(className + "doGsaSearch: !!!!! NumberFormatException");
			status = false;
		}
		catch (Exception e)
		{
			System.out.println(className + "doGsaSearch: !!!!! Exception");
			status = false;
		}

		if (status) 
		{
			try
			{
				gsProvider.startSearch();
				isGsaStarted = true;
				System.out.println(className + "doGsaSearch: Global Search started successfully");
			}
			catch (GlobalSearchException e)
			{
				System.out.println(className + "doGsaSearch: !!!!! GlobalSearchException:" + e.getMessageId());
				status = false;
			}
		}

		return isGsaStarted;
	}
	
	public GlobalSearchResultList getGsaResultList()
	{
		return gsResultList;
	}

	public void stopGSA() 
	{
		try 
		{
			gsProvider.dispose();
			System.out.println(className + "stopGSA: Closing GSA");
		} 
		catch (GlobalSearchException e)
		{
			System.out.println(className + "stopGSA: !!!!! GlobalSearchException:" + e.getMessageId());
		}
	}

	public void onGlobalSearchStart(GlobalSearchProvider globalSearchProvider, int status) 
	{
		System.out.println(className + "**** onGlobalSearchStart notification recieved ****, status:" +status);
		
		if (status == SearchStatus.IN_PROGRESS) 
		{
			System.out.println(className + "onGlobalSearchStart: %%% SEARCH IN_PROGRESS");
		}
		if (status == SearchStatus.INITIATED)
		{
			System.out.println(className + "onGlobalSearchStart: %%% SEARCH  INITIATED");
		}
		if (status == SearchStatus.COMPLETED)
		{
			System.out.println(className + "onGlobalSearchStart: %%% SEARCH COMPLETED");
			try 
			{
				totalResultCount = globalSearchProvider.getResultCount();
				System.out.println(className + "onGlobalSearchStart: Total Results count:" + totalResultCount);
			} 
			catch (GlobalSearchException e)
			{
				System.out.println(className + "onGlobalSearchStart: !!!!! GlobalSearchException:" + e.getMessage());
			}
		}

		if (((status == SearchStatus.IN_PROGRESS) || (status == SearchStatus.COMPLETED)) && !retrieveInitiated)
		{
			try
			{
				System.out.println(className + "onGlobalSearchStart: Initiating for Retrieve GSA results");
				retrievalConfig = new RetrievalConfig();
				retrievalConfig.setDirection(RetrievalDirection.FIRST_PAGE);
				retrievalConfig.setSize(totalResultCount);
				globalSearchProvider.retrievePage(retrievalConfig);
				//retrieveInitiated = true;
				System.out.println(className + "onGlobalSearchStart: Initiated sucsessfully");
			} 
			catch (GlobalSearchException e)
			{
				System.out.println(className + "onGlobalSearchStart: !!!!! GlobalSearchException:" + e.getMessageId());
			}
		}
	}

	public void onGlobalSearchRetrieval(GlobalSearchProvider globalSearchProvider, int status) 
	{
		System.out.println(className + "**** onGlobalSearchRetrieval notification recieved ****, status:" +status);

		try 
		{
			gsResultList = globalSearchProvider.getSearchResultList();
			System.out.println(className + "onGlobalSearchRetrieval: gsResultList size:" + gsResultList.size());
			
//			for (int i = 0; i < gsResultList.size(); i++)
//			{
//				gsResult = (SearchResultItem) gsResultList.elementAt(i);
//				content = (Content) gsResult.getContent();
//				if (content.getSource() == ContentSourceType.TYPE_VOD) 
//				{
//					ipEvent = (IPEvent) content;
//					locator14 = ipEvent.getEventLocator();
//					System.out.println(className + "onGlobalSearchRetrieval: locator14 value: " + locator14);
//				}
				
//				gsResult = (SearchResultItem) gsResultList.elementAt(2);
//				content = (Content) gsResult.getContent();
//				if (content.getSource() == ContentSourceType.TYPE_VOD)
//				{
//					ipEvent = (IPEvent) content;
//					locator16 = ipEvent.getEventLocator();
//					System.out.println(className + "onGlobalSearchRetrieval: locator16 value: " + locator16);
//				}
//
//				gsResult = (SearchResultItem) gsResultList.elementAt(0);
//				content = (Content) gsResult.getContent();
//				if (content.getSource() == ContentSourceType.TYPE_VOD) 
//				{
//					ipEvent = (IPEvent) content;
//					locator = ipEvent.getEventLocator();
//					System.out.println(className + "onGlobalSearchRetrieval: locator value dynamic: " + locator);
//				}
//			}
		}
		catch (GlobalSearchException e)
		{
			System.out.println(className + "onGlobalSearchRetrieval: !!!!! GlobalSearchException" + e.getMessageId());
		}
	}
	
	public void onGlobalSearchClose(GlobalSearchProvider globalSearchProvider, int status) 
	{
		System.out.println(className + "**** onGlobalSearchClose notification recieved ****, status:" +status);

		if (status == SearchStatus.DISPOSE_SUCCESS) 
		{
			isGsaClosed = true;
		}
	}

	public void onGlobalSearchError(GlobalSearchProvider globalSearchProvider, int status) 
	{
		System.out.println(className + "**** onGlobalSearchError notification recieved ****, status:" +status);
	}

	public void onGlobalSearchExpand(GlobalSearchProvider globalSearchProvider, int status)
	{
		System.out.println(className + "**** onGlobalSearchExpand notification recieved ****, status:" +status);
	}

	public void onGlobalSearchStop(GlobalSearchProvider globalSearchProvider, int status) 
	{
		System.out.println(className + "**** onGlobalSearchStop notification recieved ****, status:" +status);
	}
}

