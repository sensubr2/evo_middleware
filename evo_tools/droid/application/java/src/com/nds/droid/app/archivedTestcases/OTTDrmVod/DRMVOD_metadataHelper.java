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
 *  File Name               :   DRMVOD_metadataHelper.java
 *  Author                  :   Manjunath B
 *
 *****************************************************************************/

package com.nds.droid.app.testcases.OTTDrmVod;

import com.nds.droid.framework.util.TestLog;
import java.util.Hashtable;
import com.nds.core.Environment;
import com.nds.core.content.Content;
import com.nds.core.content.ContentSourceType;
import com.nds.epg.metadata.MetadataDescriptor;
import com.nds.epg.metadata.MetadataDescriptorList;
import com.nds.epg.metadata.MetadataException;
import com.nds.epg.metadata.MetadataFilterTypes;
import com.nds.epg.metadata.MetadataManager;
import com.nds.epg.metadata.MetadataPropertyType;
import com.nds.epg.metadata.MetadataRequest;
import com.nds.epg.metadata.MetadataRequestListener;
import com.nds.epg.metadata.MetadataRequestStatus;
import com.nds.epg.metadata.MetadataResponseEvent;
import com.nds.epg.metadata.BaseContent;
import com.nds.epg.metadata.ParamBag;
import com.nds.epg.metadata.RequestInfo;
import com.nds.epg.metadata.BaseOffer;
import com.nds.epg.metadata.OfferDRMDetails;
import com.nds.epg.videoguard.VideoGuardManager;
import com.nds.epg.videoguard.VideoGuardException;
import com.nds.epg.globalsearch.GlobalSearchResultList;
import com.nds.epg.globalsearch.SearchResultItem;
import com.nds.epg.appbase.Locator;
import com.nds.epg.xtvsi.IPEvent;
import com.nds.epg.xtvsi.DiskEvent;

/**
 * 
 * 
 *
 * 
 */
public class DRMVOD_metadataHelper implements MetadataRequestListener 
{
	private int 				caSysIdValue;
	private MetadataManager 	manager;
	private RequestInfo 		requestInfo;
	private Hashtable 			hashtable;
	private int[] 				paramArr = new int[1];
	private ParamBag 			paramBag;
	private MetadataRequest 	metadataRequest;
	private String 				className = "DRMVOD_metadataHelper: ";
	private MetadataDescriptor 	metadataDescriptor;
	public static String 		catlougeIDValue;
	public static String 		classificationIDValue;
	private boolean 			bouqetstatus;
	private boolean	 			catIDstatus;
	public static boolean 		mdmCBRecieved;
	private boolean 			baseofferMDM;
	private int	 				bouqetId;
	private int 				count = 0;
	private Locator    		    currLocator = null;
	private String              evtTitle;

	public static int getDuration1;

	public static boolean gotDrmContent1;
	public static boolean gotDrmContent2;
	public static boolean gotFreeContent;
	public static boolean gotFreeContent1;

	public Locator drmLocator1;
	public Locator drmLocator2;
	public Locator freeLocator;
	public Locator freeLocator1;

	public long drmOfferID1;
	public long drmOfferID2;
	public long freeOfferID;
	public long freeOfferID1;


	public void notifyMetadataResponse(MetadataResponseEvent statusEvent)
	{
		System.out.println(className + "***** MDM_RESPONSE: notifyMetadataResponse recieved *****");

		MetadataRequestStatus  reqStatus = null;
		MetadataDescriptorList mdList    = null;

		if (statusEvent != null)
		{
			reqStatus = statusEvent.getRequestStatus();
		}
		else
		{
			System.out.println(className + "notifyMetadataResponse: !!!!!!! NULL statusEvent");
		}

		if(reqStatus != null)
		{
			System.out.println(className + "notifyMetadataResponse: reqStatus:" + reqStatus.getStatus());
			switch (reqStatus.getStatus())
			{
				case MetadataRequestStatus.SUCCESS:

					mdList = statusEvent.getDescriptorList();
					if(null == mdList)
					{
						System.out.println(className + "notifyMetadataResponse: !!!!! NULL mdList");
						break;
					}

					System.out.println(className + "notifyMetadataResponse: mdList.size():" + mdList.size());

					if (mdList.size() <= 0)
					{
						System.out.println(className + "notifyMetadataResponse: !!!!! No MDM results");
						break;
					}

					metadataDescriptor = (MetadataDescriptor) mdList.elementAt(0);

					if (bouqetstatus) 
					{
						getCatalogueId();
					} 
					else 
					if (catIDstatus)
					{
						getClassificationId();
					}
					else
					if (baseofferMDM)
					{
						getOfferId();
					}
				break;
				
				case MetadataRequestStatus.TIMEDOUT:
				case MetadataRequestStatus.PARTIAL:
				case MetadataRequestStatus.FAILURE:
					System.out.println(className + "notifyMetadataResponse: !!!!! notifyMetadataResponse() status:" + reqStatus.getStatus());
				break;
			}
		}
		else
		{
			System.out.println(className + "notifyMetadataResponse: !!!!! NULL reqStatus (or) mdList");
		}
	}

	public void destroyMetadataQuery()
	{
		try
		{
			metadataRequest.destroy();
		}
		catch(MetadataException e)
		{	
			System.out.println(className + "destroyMetadataQuery: !!!!! MetadataException:" +e.getMessage(e.getMessageId()));
		}
	}

	public void doMdmQueryForClassificationId()
	{
		System.out.println(className + "doMdmQueryForClassificationId: MDM query is started to get ClassificationId");
		
		try
		{
			manager = MetadataManager.getInstance();
			requestInfo = manager.createRequestInfo();
			hashtable = new Hashtable();

			hashtable.put(new Integer(MetadataFilterTypes.TYPE_CATALOGUE_ID), DRMVOD_metadataHelper.catlougeIDValue);

			paramArr[0] = MetadataPropertyType.PROPERTY_CLASSIFICATION_ID;
			paramBag = manager.createParamBag(paramArr);

			/* setting for Content List response type */
			requestInfo.setRequestData(RequestInfo.CLASSIFICATION_HIERARCHY, hashtable);

			/* creating metadata request */
			metadataRequest = manager.createMetadataRequest(requestInfo, paramBag);

			mdmCBRecieved = false;
			baseofferMDM  = false;
			catIDstatus   = true;
			bouqetstatus  = false;

			/* Registering Metadata Request Listener */
			metadataRequest.registerMetadataRequestListener(this);
			metadataRequest.send();

			System.out.println(className + "doMdmQueryForClassificationId: MDM query send successfully");
		} 
		catch (IllegalArgumentException e)
		{
			System.out.println(className + "doMdmQueryForClassificationId: !!!!! doMdmQueryForClassificationId: IllegalArgumentException:" + e.getMessage());
		} 
		catch (MetadataException e)
		{
			System.out.println(className + "doMdmQueryForClassificationId: !!!!! doMdmQueryForClassificationId: MetadataException:" + e.getMessage());
		}
	}
	
	public void doMdmQueryForCatalogueId()
	{
		System.out.println(className + "doMdmQueryForCatalogueId: MDM query is started to get CatalogueId");
		
		try 
		{
			bouqetId = VideoGuardManager.getInstance().getBouquetID();
			System.out.println(className + "doMdmQueryForCatalogueId: VideoGuardManager bouqetId:"+ bouqetId);
			bouqetId = 20496;
		} 
		catch (VideoGuardException e)
		{
			System.out.println(className + "doMdmQueryForCatalogueId: !!!!! VideoGuardException:"+ e.getExceptionId());
		}

		try 
		{
			manager = MetadataManager.getInstance();
			requestInfo = manager.createRequestInfo();
			hashtable = new Hashtable();

			hashtable.put(new Integer(MetadataFilterTypes.REGION_ID), Integer.toString(bouqetId));

			paramArr[0] = MetadataPropertyType.PROPERTY_CATALOGUE_ID;
			paramBag = manager.createParamBag(paramArr);

			requestInfo.setRequestData(RequestInfo.CATALOGUE_ID, hashtable);

			/* creating metadata request */
			metadataRequest = manager.createMetadataRequest(requestInfo, paramBag);

			mdmCBRecieved = false;
			baseofferMDM  = false;
			catIDstatus   = false;
			bouqetstatus  = true;

			/* Registering Metadata Request Listener */
			metadataRequest.registerMetadataRequestListener(this);
			metadataRequest.send();

			System.out.println(className + "doMdmQueryForCatalogueId: MDM query send successfully");
		} 
		catch (IllegalArgumentException e)
		{
			System.out.println(className + "doMdmQueryForCatalogueId: !!!!! IllegalArgumentException:" + e.getMessage());
		} 
		catch (MetadataException e) 
		{
			System.out.println(className + "doMdmQueryForCatalogueId: !!!!! MetadataException:" + e.getMessage());
		} 
		catch (Exception e)
		{
			System.out.println(className + "doMdmQueryForCatalogueId: !!!!! Exception:" + e.getMessage());
		}
	}

	public void doMdmQueryForOfferId(Locator locator)
	{
		System.out.println(className + "doMdmQueryForOfferId: MDM query is started to get OfferId");
		
		caSysIdValue = Environment.getCASystemId();
		System.out.println(className + "doMdmQueryForOfferId: caSysIdValue:" +caSysIdValue);
		
		try 
		{
			manager = MetadataManager.getInstance();
			requestInfo = manager.createRequestInfo();
			hashtable = new Hashtable();
			
			hashtable.put(new Integer(MetadataFilterTypes.LOCATOR), locator);
			hashtable.put(new Integer(MetadataFilterTypes.CA_SYSTEM_ID), new Long(caSysIdValue));
			
			/* requesting the rich metadata Base offer type */
			paramArr[0] = MetadataPropertyType.PROPERTY_BASE_OFFER;
			paramBag = manager.createParamBag(paramArr);
			
			/* setting for Content List response type */
			requestInfo.setRequestData(RequestInfo.CONTENT_OFFER_LIST, hashtable);
			//requestInfo.setRequestData(RequestInfo.CONTENT_OFFER_PROPERTY, hashtable);
			
			/* creating metadata request */
			metadataRequest = manager.createMetadataRequest(requestInfo, paramBag);

			bouqetstatus  = false;
			catIDstatus   = false;
			baseofferMDM  = true;
			mdmCBRecieved = false;
			
			/* Registering Metadata Request Listener */
			metadataRequest.registerMetadataRequestListener(this);
			metadataRequest.send();
			
			System.out.println(className + "doMdmQueryForOfferId: MDM query send successfully");

		} 
		catch (IllegalArgumentException e)
		{
			System.out.println(className + "doMdmQueryForOfferId: !!!!! IllegalArgumentException " + e.getMessage());
		} 
		catch (MetadataException e) 
		{
			System.out.println(className + "doMdmQueryForOfferId: !!!!! MetadataException " + e.getMessage());
		}
	}

	public boolean doMdmQueryForContentDetails(GlobalSearchResultList gsResultList)
	{
		SearchResultItem gsResult = null;
		Content          content  = null; 
		IPEvent          ipEvent  = null;
		boolean          status   = true;

		if(count < gsResultList.size())
		{
			System.out.println(className + "doMdmQueryForContentDetails: count:" +count);

			/*if(count == 0)
			{	
				gsResult = (SearchResultItem) gsResultList.elementAt(13);
			}
			else if(count == 1)
			{	
				gsResult = (SearchResultItem) gsResultList.elementAt(7);
			}
			else if(count == 2)
			{	
				gsResult = (SearchResultItem) gsResultList.elementAt(0);
			}
			else*/
				gsResult = (SearchResultItem) gsResultList.elementAt(count);
			
			content  = (Content)gsResult.getContent();
		
			if (content.getSource() == ContentSourceType.TYPE_VOD) 
			{
				ipEvent = (IPEvent) content;
				currLocator = ipEvent.getEventLocator();
				evtTitle = ipEvent.getEventName();

				if(evtTitle == "Salinger-Part:3") getDuration1 = ipEvent.getEventDuration();

				if ( (evtTitle == "A Few Good Men")  ||
					 (evtTitle == "Salinger-Part:3") || 
					 (evtTitle == "Gravity")  )
				{
					System.out.println(className + "SUCCES : evtTitle:" + evtTitle);
					doMdmQueryForOfferId(currLocator);
				}
				else
					System.out.println(className + "FAILED : evtTitle:" + evtTitle);
			}
			//count++;
		}
		else
			status = false;

		return status;
	}

	private void getCatalogueId()
	{
		try 
		{
			catlougeIDValue = (String) metadataDescriptor.getProperty(MetadataPropertyType.PROPERTY_CATALOGUE_ID);
			if (catlougeIDValue != null)
			{
				System.out.println(className + "getCatalogueId: Catalogue ID : " + catlougeIDValue);
				mdmCBRecieved = true;
			}
			else
			{
				System.out.println(className + "getCatalogueId: !!!!! Null Catalogue ID");
			}
		} 
		catch (IllegalArgumentException e)
		{
			System.out.println(className + "getCatalogueId: !!!!! IllegalArgumentException:" + e.getMessage());
		} 
		catch (MetadataException e)
		{
			System.out.println(className + "getCatalogueId: !!!!! MetadataException:" + e.getMessageId());
		}
	}

	private void getClassificationId()
	{
		try 
		{
			classificationIDValue = (String) metadataDescriptor.getProperty(MetadataPropertyType.PROPERTY_CLASSIFICATION_ID);
			if (classificationIDValue != null) 
			{
				System.out.println(className + "getClassificationId: classification ID : " + classificationIDValue);
				mdmCBRecieved = true;
			} 
			else 
			{
				System.out.println(className + "getClassificationId: !!!!! Null classification ID");
			}
		} 
		catch (IllegalArgumentException e)
		{
			System.out.println(className + "getClassificationId: !!!!! IllegalArgumentException " + e.getMessage());
		} 
		catch (MetadataException e)
		{
			System.out.println(className + "getClassificationId: !!!!! MetadataException " + e.getMessageId());
		}
	}

	private void getOfferId()
	{
		BaseOffer 		  baseOffer			= null;
		OfferDRMDetails   offerDrmDetails   = null;
	
		try 
		{
			baseOffer = (BaseOffer) metadataDescriptor.getProperty(MetadataPropertyType.PROPERTY_BASE_OFFER);
			offerDrmDetails = (OfferDRMDetails) metadataDescriptor.getProperty(MetadataPropertyType.PROPERTY_OFFER_DRM_FLAGS);
			
			if ((baseOffer != null) && !(offerDrmDetails.getDRMDetails().isFree()) && !gotDrmContent1 && (evtTitle == "Salinger-Part:3"))
			{
				drmLocator1 = currLocator;
				drmOfferID1 = baseOffer.getOfferId();
				
				gotDrmContent1 = true;
				System.out.println(className + "gotDrmContent1: drmLocator1 : " + drmLocator1);
				System.out.println(className + "gotDrmContent1: drmOfferID1 : " + drmOfferID1);
			}
			else
			if ((baseOffer != null) && !(offerDrmDetails.getDRMDetails().isFree()) && !gotDrmContent2 && (evtTitle == "Gravity"))
			{
				drmLocator2 = currLocator;
				drmOfferID2 = baseOffer.getOfferId();
				
				gotDrmContent2 = true;
				System.out.println(className + "gotDrmContent2: drmLocator2 : " + drmLocator2);
				System.out.println(className + "gotDrmContent2: drmOfferID2 : " + drmOfferID2);
			}
			else
			if ((baseOffer != null) && (offerDrmDetails.getDRMDetails().isFree()) && !gotFreeContent && (evtTitle == "A Few Good Men"))
			{
				freeLocator = currLocator;
				freeOfferID = baseOffer.getOfferId();
				
				gotFreeContent = true;
				System.out.println(className + "gotFreeContent: freeLocator : " + freeLocator);
				System.out.println(className + "gotFreeContent: freeOfferID : " + freeOfferID);
			}
			else
			if ((baseOffer != null) && (offerDrmDetails.getDRMDetails().isFree()) && !gotFreeContent1)
			{
				freeLocator1 = currLocator;
				freeOfferID1 = baseOffer.getOfferId();
				
				gotFreeContent1 = true;
				System.out.println(className + "gotFreeContent: freeLocator1 : " + freeLocator1);
				System.out.println(className + "gotFreeContent: freeOfferID1 : " + freeOfferID1);
			}
			if (baseOffer == null)
			{
				System.out.println(className + "getOfferId: !!!!! Null baseOffer");
			}
			else
			{
				System.out.println(className + "getOfferId: !!!!! Go to next locator");
			}
		} 
		catch (IllegalArgumentException e)
		{
			System.out.println(className + "getOfferId: !!!!! IllegalArgumentException " + e.getMessage());
		} 
		catch (MetadataException e)
		{
			System.out.println(className + "getOfferId: !!!!! MetadataException " + e.getMessageId());
		}
	}
}
