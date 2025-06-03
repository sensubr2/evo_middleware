/**
 * 
 */
package com.nds.droid.app.testcases.RMD;

import java.io.IOException;

import com.nds.core.content.Content;
import com.nds.core.content.ContentSourceType;
import com.nds.droid.framework.testapp.Suite;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.appbase.ISO639Lang;
import com.nds.epg.appbase.InvalidLocatorException;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.droid.DroidConfig;
import com.nds.epg.globalsearch.GlobalSearchException;
import com.nds.epg.globalsearch.GlobalSearchFilter;
import com.nds.epg.globalsearch.GlobalSearchListener;
import com.nds.epg.globalsearch.GlobalSearchManager;
import com.nds.epg.globalsearch.GlobalSearchProvider;
import com.nds.epg.globalsearch.GlobalSearchResultList;
import com.nds.epg.globalsearch.RetrievalConfig;
import com.nds.epg.globalsearch.RetrievalDirection;
import com.nds.epg.globalsearch.SearchFields;
import com.nds.epg.globalsearch.SearchResultItem;
import com.nds.epg.globalsearch.SearchStatus;
import com.nds.epg.globalsearch.SortCriteria;
import com.nds.epg.globalsearch.SourceType;
import com.nds.epg.metadata.AudioLang;
import com.nds.epg.metadata.AwardInfo;
import com.nds.epg.metadata.BaseContent;
import com.nds.epg.metadata.BaseOffer;
import com.nds.epg.metadata.Classification;
import com.nds.epg.metadata.ContentDRMDetails;
import com.nds.epg.metadata.ContentDelivery;
import com.nds.epg.metadata.Credit;
import com.nds.epg.metadata.CriticsReview;
import com.nds.epg.metadata.DRMDetails;
import com.nds.epg.metadata.ExtendedDescription;
import com.nds.epg.metadata.FECM;
import com.nds.epg.metadata.Genre;
import com.nds.epg.metadata.GroupInfo;
import com.nds.epg.metadata.Keyword;
import com.nds.epg.metadata.Media;
import com.nds.epg.metadata.MetadataException;
import com.nds.epg.metadata.MetadataList;
import com.nds.epg.metadata.OfferDRMDetails;
import com.nds.epg.metadata.RelatedMaterial;
import com.nds.epg.metadata.SubtitleLang;
import com.nds.epg.metadata.WebKey;
import com.nds.epg.si.event.DVBEvent;
import com.nds.epg.si.event.DVBEventLocator;
import com.nds.epg.si.event.Event;
import com.nds.epg.si.event.EventLocator;
import com.nds.epg.si.event.GroupContent;
import com.nds.epg.si.service.DVBServiceLocator;
import com.nds.epg.xtvsi.BookingException;
import com.nds.epg.xtvsi.IPEvent;
import com.nds.epg.xtvsi.XTVEvent;
import com.nds.epg.xtvsi.XTVEventLocator;

/**
 * Common functionalities/variables used in the package GSA
 * 
 */
public class RMDSuite extends Suite implements GlobalSearchListener {

	/*
	 * Wait period for RMD test cases to perform certain operations.
	 */
	public static final int REQUEST_STALL_TIME = 120000;
	public static final int WAIT_TIME_3_SEC = 3000;
	public static final int WAIT_TIME_10_SEC = 10000;
	public static final int WAIT_TIME_0_SEC = 0;
	public static String REGION_ID_DROID = "24833";
	public static String CATALOGUE_ID_DROID = "24833";
	private GlobalSearchFilter gsFilter;
	private SortCriteria sortCriteria;
	private GlobalSearchManager gsManager;
	private GlobalSearchProvider gsProvider;
	private boolean status;
	private boolean recordedResult;
	private SearchResultItem gsResultsOne;
	private Content content;
	GlobalSearchResultList gsResult;
	public static EventLocator eventLocator;
	private boolean locatorGot;
	private boolean retrieveInitiated;
	public static String classificationId;
	public static String classificationIdValidMarketingMsg;
	public static String classificationIdEmptyMarketingMsg;
	public static String regionID;
	public static String catalogID;
	public static String currency;
	public static String swVersion;
	public static long ca_system_id;	
	public static String language;
	public static int maxTimeCancelPerform;

	/*
	 * (non-Javadoc)
	 * 
	 * @see
	 * com.nds.droid.framework.testapp.Suite#init(com.nds.droid.framework.testapp
	 * .TestCaseParam)
	 */
	public void init(TestCaseParam param) {

		TestLog.info("RMD Init suite started");

		DroidConfig droidCfg = new DroidConfig();

		try {
			// read regionID & swVersion and different dependent parameter from droid.cfg file
			droidCfg.openDroidCfgFile();
			regionID = droidCfg.getString("RMD", "REGION_ID");
			swVersion = droidCfg.getString("RMD", "SW_VERSION");
			catalogID = droidCfg.getString("RMD", "CATALOG_ID");
			classificationId = droidCfg.getString("RMD", "CLASSIFICATION_ID");
			classificationIdValidMarketingMsg = droidCfg.getString("RMD", "CLASSIFICATION_ID_WITH_VALID_MARKETING_MESSAGE");
			classificationIdEmptyMarketingMsg = droidCfg.getString("RMD", "CLASSIFICATION_ID_WITH_EMPTY_MARKETING_MESSAGE");
			maxTimeCancelPerform = droidCfg.getInteger("RMD", "MAX_TIME_CANCEL");
			currency = droidCfg.getString("RMD", "CURRENCY");
			ca_system_id = droidCfg.getInteger("RMD", "CA_SYSTEM_ID");
			language = droidCfg.getString("RMD", "LANGUAGE");
		
			TestLog.debug("regionID: " + regionID);
			TestLog.debug("swVersion: " + swVersion);
			TestLog.debug("catalogID: " + catalogID);
			TestLog.debug("currency: " + currency);
			TestLog.debug("classificationId: " + classificationId);
			TestLog.debug("maxTimeCancelPerform: " + maxTimeCancelPerform);
			TestLog.debug("classificationIdValidMarketingMsg: " + classificationIdValidMarketingMsg);
			TestLog.debug("classificationIdEmptyMarketingMsg: " + classificationIdEmptyMarketingMsg);
			TestLog.debug("ca_system_id: " + ca_system_id);
			droidCfg.closeFile();
/*
*since language(swe) was not supported so it is hard coded here.  
*/
			language = ISO639Lang.English;
		} catch (IOException e) {
			TestLog.debug("IOException in opening the file!!!! " + e.getMessage());
		} catch (InvalidParameterException e) {
			TestLog.debug("InvalidParameterException in opening the file!!!! "
					+ e.getMessage());
		}

		gsFilter = GlobalSearchFilter.getGlobalSearchFilter();

		gsFilter.setMaxResults(1000);
		gsFilter.setRegionId("24833");
		gsFilter.setCatalogueId(24833);
		gsFilter.setSearchField(SearchFields.TITLE);
		gsFilter.setLanguage(4, ISO639Lang.English);
		gsFilter.setSource(SourceType.VOD);
		 //gsFilter.setSearchString("a");
		gsFilter.setTimeLimit(50000);
		//gsFilter.setClassificationId(65506);
		TestLog.info("setClassificationId ");
		sortCriteria = new SortCriteria();
		sortCriteria.setOrder(SortCriteria.SORT_ORDER_ASCENDING);
		sortCriteria.setType(SortCriteria.SORT_TYPE_TITLE);

		gsManager = GlobalSearchManager.getInstance();
		gsProvider = gsManager.getGlobalSearchProvider(gsFilter, sortCriteria,
				this);

		try {
			gsProvider.startSearch();
			stall(50 * 1000);
			TestLog.info("start search ");
		} catch (GlobalSearchException e) {
			TestLog.info("GlobalSearchException  raised: While search start "
					+ e.getMessageId());
			status = false;
		}

		TestLog.info("Init suite end");
	}

	/*
	 * (non-Javadoc)
	 * 
	 * @see com.nds.droid.framework.testapp.Suite#unInit()
	 */
	public void unInit() {

		TestLog.info(" unInit  of suite started");

		try {
			gsProvider.dispose();
			stall(10 * 1000);
		} catch (GlobalSearchException e) {
			TestLog.info("GlobalSearchException raised: while search dispose"
					+ e.getMessageId());
		}
		gsFilter = null;
		gsManager = null;
		gsProvider = null;
		gsResult = null;
		gsResultsOne = null;
		TestLog.info(" unInit  of suite end");
	}

	/**
	 * Method to display the BaseContent details.
	 * 
	 * @param baseContent
	 *            BaseContent object.
	 */
	public static void printBaseContent(BaseContent baseContent) {
		TestLog.info("Displaying BaseContent details--->");
		if (baseContent != null) {
			/* TestLog.info("ContentId: " + baseContent.getContentId()); */
			TestLog.info("Content type: " + baseContent.getType());

			TestLog.info("Locator : " + baseContent.getLocator());
			
			
			TestLog.info("isAdult: " + baseContent.isAdult());
			TestLog.info("ContentSource: " + baseContent.getSource());
			/*
			 * TestLog.info("ContentInstanceId: " +
			 * baseContent.getInstanceId());
			 */TestLog.info("EventId: " + baseContent.getEventId());
			TestLog.info("ParentalRating: " + baseContent.getParentalRating());
			TestLog.info("ContentTitle: " + baseContent.getTitle());
			TestLog.info("GroupInfo: " + baseContent.getGroupInfo());
			TestLog.info("Service: " + baseContent.getService());
			TestLog.info("ContentDuration: " + baseContent.getDuration());
			TestLog.info("ContentStartTime: " + baseContent.getStartTime());
			TestLog.info("StarRating: " + baseContent.getStarRating());
			TestLog.info("AudioType: " + baseContent.getAudioType());
			TestLog.info("AspectRatio: " + baseContent.getAspectRatio());
			TestLog.info("VideoFormat: " + baseContent.getVideoFormat());
			TestLog
					.info("EndAvailibility: "
							+ baseContent.getEndAvailibility());
			TestLog.info("ProductionYear: " + baseContent.getProductionYear());
			TestLog.info("ProductionLocation: "
					+ baseContent.getProductionLocation());
			TestLog.info("isCatchup: " + baseContent.isCatchup());
			printGroupInfo(baseContent.getGroupInfo());
		}
	}

	/**
	 * Method to display the GroupInfo details.
	 * 
	 * @param grpInfo
	 *            GroupInfo object.
	 */
	public static void printGroupInfo(GroupInfo grpInfo) {
		TestLog.info("Displaying GroupInfo details--->");
		if (grpInfo != null) {
			TestLog.info("SeriesId: " + grpInfo.getId());
			TestLog.info("Parent Locator: " + grpInfo.getParentLocator());
			TestLog.info("GroupType: " + grpInfo.getType());
			TestLog.info("EpisodeTitle: " + grpInfo.getEpisodeTitle());
			TestLog.info("SeasonNumber: " + grpInfo.getSeasonNumber());
			TestLog.info("EpisodeNumber: " + grpInfo.getEpisodeNumber());
			TestLog.info("MemberCount: " + grpInfo.getMemberCount());
		}
	}

	/**
	 * Method to display the DRMDetails details.
	 * 
	 * @param drmFlags
	 *            DRMDetails object.
	 */
	public static void printDRMDetails(DRMDetails drmDetails) {
		TestLog.info("Displaying DRMDetails details--->");
		if (drmDetails != null) {
			TestLog.info("isIPPV: " + drmDetails.isIPPV());
			TestLog.info("isOPPV: " + drmDetails.isOPPV());
			TestLog.info("isSubscription: " + drmDetails.isSubscription());
			TestLog.info("isFree: " + drmDetails.isFree());
			TestLog.info("Price: " + drmDetails.getPrice());
			TestLog.info("CurrencySymbol: " + drmDetails.getCurrencySymbol());
			TestLog.info("isISU: " + drmDetails.isISU());
			TestLog.info("rentalDuration: " + drmDetails.getRentalDuration());
		}
	}

	/**
	 * Method to display the ContentDRMDetails details.
	 * 
	 * @param contentDrmDetails
	 *            DRMDetails object.
	 */
	public static void printContentDRMFlags(ContentDRMDetails contentDrmDetails) {
		TestLog.info("Displaying ContentDRMDetails details--->");
		if (contentDrmDetails != null) {
			printDRMDetails(contentDrmDetails.getDRMDetails());
			TestLog.info("OfferEndDateTime: "
					+ contentDrmDetails.getOfferEndDateTime());
		}
	}

	/**
	 * Method to display the Media details.
	 * 
	 * @param media
	 *            Media object.
	 */
	public static void printExtendedDescription(ExtendedDescription extndDesc) {
		TestLog.info("Displaying ExtendedDescription details--->");
		if (extndDesc != null) {
			TestLog.info("Key: " + extndDesc.getKey());
			TestLog.info("Value: " + extndDesc.getValue());
		}
	}

	/**
	 * Method to display the ExtendedDescription list.
	 * 
	 * @param extdDescList
	 *            MetadataList object.
	 */
	public static void printExtendedDescriptionList(MetadataList extdDescList) {
		TestLog.info("Displaying ExtendedDescriptionList details--->");
		if (extdDescList != null) {
			TestLog.info("ListSize: " + extdDescList.size());
			if (extdDescList.size() > 0) {
				for (int count = 0; count < extdDescList.size(); count++) {
					TestLog.info("Media Item[" + count + "]--->");
					printExtendedDescription((ExtendedDescription) extdDescList
							.get(count));
				}
			}
		}
	}

	/**
	 * Method to display the OfferDRMDetails details.
	 * 
	 * @param offerDrmDetails
	 *            DRMDetails object.
	 */
	public static void printOfferDRMFlags(OfferDRMDetails offerDrmDetails) {
		TestLog.info("Displaying OfferDRMDetails details--->");
		if (offerDrmDetails != null) {
			printDRMDetails(offerDrmDetails.getDRMDetails());
			TestLog.info("hasFECM: " + offerDrmDetails.hasFECM());
		}
	}

	/**
	 * Method to display the Media details.
	 * 
	 * @param media
	 *            Media object.
	 */
	public static void printMedia(Media media) {
		TestLog.info("Displaying Media details--->");
		if (media != null) {
			TestLog.info("MediaUri: " + media.getUri());
			TestLog.info("MediaType: " + media.getType());
		}
	}

	/**
	 * Method to display the MediaList details.
	 * 
	 * @param mediaList
	 *            CreditList object.
	 */
	public static void printMediaList(MetadataList mediaList) {
		TestLog.info("Displaying MediaList details--->");
		if (mediaList != null) {
			TestLog.info("ListSize: " + mediaList.size());
			if (mediaList.size() > 0) {
				for (int count = 0; count < mediaList.size(); count++) {
					TestLog.info("Media Item[" + count + "]--->");
					printMedia((Media) mediaList.get(count));
				}
			}
		}
	}

	/**
	 * Method to display the Webkey details.
	 * 
	 * @param webKey
	 *            WebKey object.
	 */
	public static void printWebKey(WebKey webKey) {
		TestLog.info("Displaying WebKey details--->");
		if (webKey != null) {
			TestLog.info("Key: " + webKey.getKey());
			TestLog.info("SourceName: " + webKey.getSourceName());
			TestLog.info("SourceLogo: " + webKey.getSourceLogo());
			TestLog.info("SourceHomePage: " + webKey.getSourceHomePage());
			TestLog.info("Uri: " + webKey.getUri());
		}
	}

	/**
	 * Method to display the WebKeyList details.
	 * 
	 * @param webKeyList
	 *            WebKeyList object.
	 */
	public static void printWebKeyList(MetadataList webKeyList) {
		TestLog.info("Displaying WebKeyList details--->");
		if (webKeyList != null) {
			TestLog.info("ListSize: " + webKeyList.size());
			if (webKeyList.size() > 0) {
				for (int count = 0; count < webKeyList.size(); count++) {
					TestLog.info("WebKey Item[" + count + "]--->");
					printWebKey((WebKey) webKeyList.get(count));
				}
			}
		}
	}

	/**
	 * Method to display the Genre details.
	 * 
	 * @param genre
	 *            Genre object.
	 */
	public static void printGenre(Genre genre) {
		TestLog.info("Displaying Genre details--->");
		if (genre != null) {
			TestLog.info("Category: " + genre.getCategory());
			if (genre.getCategory() != null) {
				TestLog.info("CategoryValue: "
						+ genre.getCategory().getCategory());
				TestLog.info("CategoryMask: "
						+ genre.getCategory().getCategoryMask());
			}
			TestLog.info("GenreName: " + genre.getName());
		}
	}

	/**
	 * Method to display the GenreList details.
	 * 
	 * @param genreList
	 *            GenreList object.
	 */
	public static void printGenreList(MetadataList genreList) {
		TestLog.info("Displaying GenreList details--->");
		if (genreList != null) {
			TestLog.info("ListSize: " + genreList.size());
			if (genreList.size() > 0) {
				for (int count = 0; count < genreList.size(); count++) {
					TestLog.info("Genre Item[" + count + "]--->");
					printGenre((Genre) genreList.get(count));
				}
			}
		}
	}

	/**
	 * Method to display the Credit details.
	 * 
	 * @param credit
	 *            Credit object.
	 */
	public static void printCredits(Credit credit) {
		TestLog.info("Displaying Credit details--->");
		if (credit != null) {
			TestLog.info("CreditType: " + credit.getType());
			TestLog.info("PersonTitle: " + credit.getPersonTitle());
			TestLog.info("PersonGivenName: " + credit.getPersonGivenName());
			TestLog.info("PersonFamilyName: " + credit.getPersonFamilyName());
			TestLog.info("OrganisationName: " + credit.getOrganisationName());
			// Media List.
			try {
				printMediaList(credit.getMediaList());
			} catch (MetadataException e) {
				TestLog.info("Getting the Media List failed.");
			}
		}
	}

	/**
	 * Method to display the CreditList details.
	 * 
	 * @param creditList
	 *            CreditList object.
	 */
	public static void printCreditList(MetadataList creditList) {
		TestLog.info("Displaying CreditList details--->");
		if (creditList != null) {
			TestLog.info("ListSize: " + creditList.size());
			if (creditList.size() > 0) {
				for (int count = 0; count < creditList.size(); count++) {
					TestLog.info("Credit Item[" + count + "]--->");
					printCredits((Credit) creditList.get(count));
				}
			}
		}
	}

	/**
	 * Method to display the ContentDelivery details.
	 * 
	 * @param contentDelivery
	 *            ContentDelivery object.
	 */
	public static void printContentDelivery(ContentDelivery contentDelivery) {
		TestLog.info("Displaying ContentDelivery details--->");
		if (contentDelivery != null) {
			TestLog.info("Instance Locator: " + contentDelivery.getLocator());
			TestLog.info("Uri: " + contentDelivery.getUri());
			TestLog.info("PysicalContentId: "
					+ contentDelivery.getPysicalContentId());
			TestLog.info("KeyFileURL: " + contentDelivery.getKeyFileURL());
			TestLog.info("DeliveryType: " + contentDelivery.getDeliveryType());
		}
	}

	/**
	 * Method to display the ContentDeliveryList details.
	 * 
	 * @param contentDeliveryList
	 *            ContentDeliveryList object.
	 */
	public static void printContentDeliveryList(MetadataList contentDeliveryList) {
		TestLog.info("Displaying ContentDeliveryList details--->");
		if (contentDeliveryList != null) {
			TestLog.info("ListSize: " + contentDeliveryList.size());
			if (contentDeliveryList.size() > 0) {
				for (int count = 0; count < contentDeliveryList.size(); count++) {
					TestLog.info("ContentDelivery Item[" + count + "]--->");
					printContentDelivery((ContentDelivery) contentDeliveryList
							.get(count));
				}
			}
		}
	}

	/**
	 * Method to display the RelatedMaterial details.
	 * 
	 * @param relatedMaterial
	 *            RelatedMaterial object.
	 */
	public static void printRelatedMaterial(RelatedMaterial relatedMaterial) {
		TestLog.info("Displaying RelatedMaterial details--->");
		if (relatedMaterial != null) {
			TestLog.info("Material Classification Type: "
					+ relatedMaterial.getClassificationType());
			TestLog.info("Material Instance Locator: "
					+ relatedMaterial.getLocator());
			 TestLog.info("Material ContentType: " + relatedMaterial.getContentType());
		}
	}

	/**
	 * Method to display the RelatedMaterialList details.
	 * 
	 * @param relatedMaterialList
	 *            RelatedMaterialList object.
	 */
	public static void printRelatedMaterialList(MetadataList relatedMaterialList) {
		TestLog.info("Displaying RelatedMaterialList details--->");
		if (relatedMaterialList != null) {
			TestLog.info("ListSize: " + relatedMaterialList.size());
			if (relatedMaterialList.size() > 0) {
				for (int count = 0; count < relatedMaterialList.size(); count++) {
					TestLog.info("RelatedMaterial Item[" + count + "]--->");
					printRelatedMaterial((RelatedMaterial) relatedMaterialList
							.get(count));
				}
			}
		}
	}

	/**
	 * Method to display the AudioLang details.
	 * 
	 * @param audioLang
	 *            AudioLang object.
	 */
	public static void printAudioLang(AudioLang audioLang) {
		TestLog.info("Displaying AudioLang details--->");
		if (audioLang != null) {
			TestLog.info("Audio Language: " + audioLang.getAudioLang());
		}
	}

	/**
	 * Method to display the AudioLangList details.
	 * 
	 * @param audioLangList
	 *            AudioLangList object.
	 */
	public static void printAudioLangList(MetadataList audioLangList) {
		TestLog.info("Displaying AudioLangList details--->");
		if (audioLangList != null) {
			TestLog.info("ListSize: " + audioLangList.size());
			if (audioLangList.size() > 0) {
				for (int count = 0; count < audioLangList.size(); count++) {
					TestLog.info("AudioLang Item[" + count + "]--->");
					printAudioLang((AudioLang) audioLangList.get(count));
				}
			}
		}
	}

	/**
	 * Method to display the AwardInfo details.
	 * 
	 * @param awardInfo
	 *            AwardInfo object.
	 */
	public static void printAwardInfo(AwardInfo awardInfo) {
		TestLog.info("Displaying AwardInfo details--->");
		if (awardInfo != null) {
			TestLog.info("Award Info: " + awardInfo.getAwardInfo());
		}
	}

	/**
	 * Method to display the AwardInfoList details.
	 * 
	 * @param awardInfoList
	 *            AwardInfoList object.
	 */
	public static void printAwardInfoList(MetadataList awardInfoList) {
		TestLog.info("Displaying AwardInfoList details--->");
		if (awardInfoList != null) {
			TestLog.info("ListSize: " + awardInfoList.size());
			if (awardInfoList.size() > 0) {
				for (int count = 0; count < awardInfoList.size(); count++) {
					TestLog.info("AudioLang Item[" + count + "]--->");
					printAwardInfo((AwardInfo) awardInfoList.get(count));
				}
			}
		}
	}

	/**
	 * Method to display the CriticsReview details.
	 * 
	 * @param criticsReview
	 *            CriticsReview object.
	 */
	public static void printCriticsReview(CriticsReview criticsReview) {
		TestLog.info("Displaying CriticsReview details--->");
		if (criticsReview != null) {
			TestLog.info("Critics Review: " + criticsReview.getCriticsReview());
		}
	}

	/**
	 * Method to display the CriticsReviewList details.
	 * 
	 * @param criticsReviewList
	 *            CriticsReviewList object.
	 */

	public static void printCriticsReviewList(MetadataList criticsReviewList) {
		TestLog.info("Displaying CriticsReviewList details--->");
		if (criticsReviewList != null) {
			TestLog.info("ListSize: " + criticsReviewList.size());
			if (criticsReviewList.size() > 0) {
				for (int count = 0; count < criticsReviewList.size(); count++) {
					TestLog.info("CriticsReview Item[" + count + "]--->");
					printCriticsReview((CriticsReview) criticsReviewList
							.get(count));
				}
			}
		}
	}

	/**
	 * Method to display the Keyword details.
	 * 
	 * @param keyword
	 *            Keyword object.
	 */
	public static void printKeyword(Keyword keyword) {
		TestLog.info("Displaying Keyword details--->");
		if (keyword != null) {
			TestLog.info("Key word: " + keyword.getKeyword());
		}
	}

	/**
	 * Method to display the KeywordList details.
	 * 
	 * @param keywordList
	 *            KeywordList object.
	 */
	public static void printKeywordList(MetadataList keywordList) {
		TestLog.info("Displaying KeywordList details--->");
		if (keywordList != null) {
			TestLog.info("ListSize: " + keywordList.size());
			if (keywordList.size() > 0) {
				for (int count = 0; count < keywordList.size(); count++) {
					TestLog.info("Keyword Item[" + count + "]--->");
					printKeyword((Keyword) keywordList.get(count));
				}
			}
		}
	}

	/**
	 * Method to display the SubtitleLang details.
	 * 
	 * @param subtitleLang
	 *            SubtitleLang object.
	 */
	public static void printSubtitleLang(SubtitleLang subtitleLang) {
		TestLog.info("Displaying SubtitleLang details--->");
		if (subtitleLang != null) {
			TestLog.info("Sub title language: "
					+ subtitleLang.getSubtitleLang());
		}
	}

	/**
	 * Method to display the SubtitleLangList details.
	 * 
	 * @param subtitleLangList
	 *            SubtitleLangList object.
	 */

	public static void printSubtitleLangList(MetadataList subtitleLangList) {
		TestLog.info("Displaying SubtitleLangList details--->");
		if (subtitleLangList != null) {
			TestLog.info("ListSize: " + subtitleLangList.size());
			if (subtitleLangList.size() > 0) {
				for (int count = 0; count < subtitleLangList.size(); count++) {
					System.out
							.print("SubtitleLangList Item[" + count + "]--->");
					printSubtitleLang((SubtitleLang) subtitleLangList
							.get(count));
				}
			}
		}
	}

	/**
	 * Method to display the Classification details.
	 * 
	 * @param classification
	 *            Classification object.
	 */
	public static void printClassification(Classification classification) {
		TestLog.info("Displaying Classification details--->");
		if (classification != null) {
			TestLog.info("Classification Key: "
					+ classification.getClassificationKey());
			TestLog.info("Name: " + classification.getName());
			TestLog.info("Parental Rating: "
					+ classification.getParentalRating());
			TestLog.info("Short Name: " + classification.getShortName());
			TestLog.info("Recommendation Attributes: "
					+ classification.getRecommendationAttributes());
			TestLog.info("Type: " + classification.getType());
			TestLog.info("Is Adult: " + classification.isAdult());
			TestLog.info("Is Default: " + classification.isDefault());
			TestLog.info("Is Hidden: " + classification.isHidden());
			// Media list
			try {
				printMediaList(classification.getMediaList());
			} catch (MetadataException e) {
				TestLog.info("Getting the Media List failed.");
			}
		}
	}

	/**
	 * Method to display the BaseOffer details.
	 * 
	 * @param baseOffer
	 *            BaseOffer object.
	 */
	public static void printBaseOffer(BaseOffer baseOffer) {
		TestLog.info("Displaying BaseOffer details--->");
		if (baseOffer != null) {
			TestLog.info("Offer ID: " + baseOffer.getOfferId());
			System.out
					.print("Start Date Time: " + baseOffer.getStartDateTime());
			TestLog.info("Expiry Date Time: " + baseOffer.getExpiryDateTime());
			TestLog.info("Planner Retension: "
					+ baseOffer.getPlannerRetention());
			TestLog.info("Description: " + baseOffer.getDescription());
		}
	}

	/**
	 * Method to display the FECM details.
	 * 
	 * @param fecm
	 *            FECM object.
	 */
	public static void printFECM(FECM fecm) {
		TestLog.info("Displaying FECM details--->");
		if (fecm != null) {
			byte[] payload = fecm.getPayload();
			TestLog.info("Pay Load: " + fecm.getPayload());
			TestLog.info("Pay Load Length: " + payload.length);

			for (int i = 0; i < payload.length; i++) {
				TestLog.info("Payload byte[" + i + "]: " + payload[i]);
			}

			String payloadStr = new String(payload);
			TestLog.info("FECM Payload(in String): " + payloadStr);
		}
	}

	/**
	 * Method to display the Indivisual String properties.
	 * 
	 * @param propertyName
	 *            Name of the property.
	 * @param propertyValue
	 *            Property value.
	 */
	public static void printStringProperty(String propertyName,
			String propertyValue) {
		TestLog.info("Displaying " + propertyName + " details--->");
		if (propertyValue != null) {
			TestLog.info("Value: " + propertyValue);
		}
	}

	/**
	 * Method to display the Indivisual Integer properties.
	 * 
	 * @param propertyName
	 *            Name of the property.
	 * @param propertyValue
	 *            Property value.
	 */
	public static void printIntegerProperty(String propertyName,
			Integer propertyValue) {
		TestLog.info("Displaying " + propertyName + " details--->");
		if (propertyValue != null) {
			TestLog.info("Value: " + propertyValue.intValue());
		}
	}

	/**
	 * Method to display the Indivisual Long properties.
	 * 
	 * @param propertyName
	 *            Name of the property.
	 * @param propertyValue
	 *            Property value.
	 */
	public static void printLongProperty(String propertyName, Long propertyValue) {
		TestLog.info("Displaying " + propertyName + " details--->");
		if (propertyValue != null) {
			TestLog.info("Value: " + propertyValue.longValue());
		}
	}

	/**
	 * Method to display the Indivisual Boolean properties.
	 * 
	 * @param propertyName
	 *            Name of the property.
	 * @param propertyValue
	 *            Property value.
	 */
	public static void printBoolProperty(String propertyName,
			Boolean propertyValue) {
		TestLog.info("Displaying " + propertyName + " details--->");
		if (propertyValue != null) {
			TestLog.info("Value: " + propertyValue.booleanValue());
		}
	}

	public void onGlobalSearchClose(GlobalSearchProvider globalSearchProvider,
			int status) {
		TestLog.info("onGlobalSearchClose : callback");
		stall(0);
	}

	public void onGlobalSearchError(GlobalSearchProvider globalSearchProvider,
			int status) {
		TestLog.info("onGlobalSearchError : callback");
		printGlobalSearchErroStatus(status);
		stall(0);
	}

	public void onGlobalSearchExpand(GlobalSearchProvider globalSearchProvider,
			int status) {
		TestLog.info("onGlobalSearchExpand : callback");
	}

	public void onGlobalSearchRetrieval(
			GlobalSearchProvider globalSearchProvider, int status) {
		TestLog.info("onGlobalSearchRetrieval : callback");

		try {
			gsResult = globalSearchProvider.getSearchResultList();
			recordedResult = true;
		} catch (GlobalSearchException e) {
			TestLog.info("GlobalSearchException : while getting results"
					+ e.getMessageId());
			recordedResult = false;
		}

		if (recordedResult == true) {
			TestLog.info("gsResult : size" + gsResult.size());

			for (int i = 0; i < gsResult.size(); i++) {
				gsResultsOne = (SearchResultItem) gsResult.elementAt(i);
				TestLog.info("CurrentIndex: " + gsResult.getCurrentIndex());

				printGlobalSearchResult(gsResultsOne);
				int sourceOfResults = gsResultsOne.getContent().getSource();
				content = gsResultsOne.getContent();
				Event event = null;

				if (content.getSource() == ContentSourceType.TYPE_RECORDED) {

					event = (XTVEvent) content;
				} else if (content.getSource() == ContentSourceType.TYPE_VOD) {
					event = (IPEvent) content;

				} else if (content.getSource() == ContentSourceType.TYPE_BROADCAST) {
					event = (IPEvent) content;

				}

				String eventName = event.getEventName();
				TestLog.info("eventName: " + eventName);

				if (locatorGot == false) {
					eventLocator = event.getEventLocator();
					locatorGot = true;
				}

			}

		}
		/* Got the retrlieve success notification. Stop the timer. */
		stall(0);
	}

	public void onGlobalSearchStart(GlobalSearchProvider globalSearchProvider,
			int status) {
		boolean retrieveStatus = false;

		TestLog.info("onGlobalSearchStart : callback");
		if (status == SearchStatus.IN_PROGRESS) {
			TestLog.info("SEARCH IN_PROGRESS");
		}
		if (status == SearchStatus.INITIATED) {
			TestLog.info("SEARCH INITIATED");
		}
		if (status == SearchStatus.COMPLETED) {
			TestLog.info("SEARCH COMPLETED");
		}

		if (((status == SearchStatus.IN_PROGRESS) || (status == SearchStatus.COMPLETED))
				&& (retrieveInitiated == false)) {

			if (globalSearchProvider != null) {
				try {
					int totalResultCount = globalSearchProvider
							.getResultCount();
					TestLog
							.info("onGlobalSearchStart: getPage() totalResultCount is :  "
									+ totalResultCount);

					RetrievalConfig retrievalConfig = new RetrievalConfig();

					retrievalConfig.setDirection(RetrievalDirection.FIRST_PAGE);

					retrievalConfig.setSize(5);

					globalSearchProvider.retrievePage(retrievalConfig);

					retrieveInitiated = true;
					TestLog.info("onGlobalSearchStart : retrive sucess "
							+ retrieveInitiated);
					stall(60 * 1000);

				} catch (GlobalSearchException e) {
					TestLog
							.info("onGlobalSearchStart: GlobalSearchException : while retrive page   "
									+ e.getMessageId());
				}
			} else {
				TestLog
						.info("onGlobalSearchStart :Globlas search provider is null");
			}
		}
	}

	public void onGlobalSearchStop(GlobalSearchProvider globalSearchProvider,
			int status) {
		TestLog.info("onGlobalSearchStop : callback");
	}
	public static void printGlobalSearchResult(SearchResultItem gsResult) {
		DVBEventLocator evtLoc = null;
		DVBServiceLocator svcLoc = null;
		XTVEventLocator xtvLoc = null;

		TestLog.info("");
		if (gsResult != null) {
			TestLog.info("Is Collapsed: " + gsResult.isCollapsed());
			TestLog.info("Result Attributes: " + gsResult.getAttributes());
			TestLog.info("Relevency Score: " + gsResult.getRelevancyScore());
			TestLog.info("Content: " + gsResult.getContent());

			Content content = gsResult.getContent();
			if ((content != null) && (gsResult.isCollapsed() != true)) {
				TestLog.info("Content Source: " + content.getSource());

				switch (content.getSource()) {
				case ContentSourceType.TYPE_BROADCAST:
					DVBEvent dvbEvent = (DVBEvent) content;
					TestLog.info("Name: " + dvbEvent.getEventName());
					TestLog.info("Rating: " + dvbEvent.getEventRating());
					TestLog.info("Content: " + dvbEvent.getEventContent());
					TestLog.info("Duration: " + dvbEvent.getEventDuration());
					TestLog.info("Start Time: " + dvbEvent.getEventStartTime());
					TestLog
							.info("Thumbnail URL: "
									+ dvbEvent.getThumbnailURL());
					TestLog.info("Star Rating: " + dvbEvent.getStarRating());
					TestLog.info("Year Of Release: "
							+ dvbEvent.getYearOfRelease());

					evtLoc = (DVBEventLocator) dvbEvent.getEventLocator();
					try {
						if (evtLoc != null) {
							svcLoc = (DVBServiceLocator) evtLoc
									.getServiceLocator();
							TestLog
									.info("Svc Id: " + svcLoc.getServiceId()
											+ " TSID: "
											+ svcLoc.getTransportStreamId()
											+ " ONID: "
											+ svcLoc.getOriginalNetworkId());

						} else {
							TestLog.info("NULL dvbLocator");
						}
					} catch (InvalidLocatorException e) {
						TestLog
								.info("InvalidLocatorException is thrown while retrieving the svcLoc");

					}
					break;

				case ContentSourceType.TYPE_RECORDED:
					XTVEvent xtvEvent = (XTVEvent) content;
					TestLog.info("Name: " + xtvEvent.getName());
					TestLog.info("Rating: " + xtvEvent.getEventRating());
					TestLog.info("Content: " + xtvEvent.getEventContent());
					TestLog.info("Duration: " + xtvEvent.getEventDuration());
					TestLog.info("Start Time: " + xtvEvent.getEventStartTime());
					TestLog
							.info("Thumbnail URL: "
									+ xtvEvent.getThumbnailURL());
					TestLog.info("Star Rating: " + xtvEvent.getStarRating());
					TestLog.info("Year Of Release: "
							+ xtvEvent.getYearOfRelease());
					xtvLoc = (XTVEventLocator) xtvEvent.getEventLocator();
					if (xtvLoc != null) {
						TestLog.info("XTV Prog Id: " + xtvLoc.getXTVEventId());
					} else {
						TestLog.info("NULL xtvLocator");
					}
					try {
						TestLog.info("Event Viewed Status: "
								+ xtvEvent.getEventViewedStatus());
					} catch (BookingException e) {
						TestLog.info("BookingException: " + e.getMessage());
					}
					TestLog.info("Event Booking Time: "
							+ xtvEvent.getEventBookingTime());
					break;

				case ContentSourceType.TYPE_PDL:
				case ContentSourceType.TYPE_VOD:
				case ContentSourceType.TYPE_RESTART_TV:
				case ContentSourceType.TYPE_CATCHUP_TV:
					IPEvent ipEvent = (IPEvent) content;
					String progIdStr = new String(Integer.toHexString(ipEvent
							.getEventProgramID()));
					TestLog.info("ProgId{in String}: " + progIdStr);
					TestLog.info("AssetTitle: " + ipEvent.getEventName());
					TestLog
							.info("AssetGroupId: "
									+ ipEvent.getGroupProgramID());
					TestLog
							.info("AssetDuration: "
									+ ipEvent.getEventDuration());
					TestLog.info("AssetRating: " + ipEvent.getEventRating());
					TestLog.info("AssetStartTime: "
							+ ipEvent.getEventStartTime());
					TestLog.info("AssetCatalogueId: "
							+ ipEvent.getEventCatalogID());
					TestLog.info("Thumbnail URL: " + ipEvent.getThumbnailURL());
					TestLog.info("Star Rating: " + ipEvent.getStarRating());
					TestLog.info("Year Of Release: "
							+ ipEvent.getYearOfRelease());
					break;

				case ContentSourceType.TYPE_GROUP:
					GroupContent grpContent = (GroupContent) content;
					TestLog.info("Group Locator: " + grpContent.getLocator());
					TestLog.info("ParentGroup Locator: " + grpContent.getParentLocator());
					TestLog.info("Title: " + grpContent.getTitle());
					TestLog.info("GroupType: " + grpContent.getType());
					TestLog.info("ContentBits: " + grpContent.getContentBits());
					TestLog.info("StarRating: " + grpContent.getStarRating());
					TestLog.info("ParentalRating: "
							+ grpContent.getParentalRating());
					TestLog.info("SeasonNumber: "
							+ grpContent.getSeasonNumber());
					TestLog.info("NumberOfMembers: "
							+ grpContent.getNumberOfMembers());
					TestLog.info("Thumbnail URL: "
							+ grpContent.getThumbnailURL());
					TestLog.info("Year Of Release: "
							+ grpContent.getYearOfRelease());
					break;

				default:
					TestLog.info("Invalid content source type");
					break;
				}

			}
		} else {
			TestLog.info("NULL SearchResultItem");
		}
	}

	
	/**
	 * Method to print Search Error compare SourceAndResultSame
	 * 
	 * @param status
	 *            :SearchStatus
	 */

	public static void printGlobalSearchErroStatus(int status) {

		TestLog.info("Error status  " + status);
		switch (status) {
		case SearchStatus.FAILED:
			TestLog.info("onSearchError: Search FAILED");
			break;
		case SearchStatus.INTERRUPTED:
			TestLog.info("onSearchError: Search INTERRUPTED");
			break;
		case SearchStatus.TIMEDOUT:
			TestLog.info("onSearchError: Search TIMEDOUT");
			break;
		case SearchStatus.TIMEDOUT_STOP_FAILED:
			TestLog.info("onSearchError: Search TIMEDOUT_STOP_FAILED");
			break;
		case SearchStatus.DISPOSE_FAILED:
			TestLog.info("onSearchError: Search DISPOSE_FAILED");
			break;
		case SearchStatus.RETRIEVAL_FAILED:
			TestLog.info("onSearchError: Search RETRIEVAL_FAILED");
			break;
		case SearchStatus.RETRIEVAL_INSUFFICIENT:
			TestLog.info("onSearchError: Search RETRIEVAL_INSUFFICIENT");
			break;
		case SearchStatus.STOP_FAILED:
			TestLog.info("onSearchError: Search STOP_FAILED");
			break;
		case SearchStatus.EXPAND_RESULT_FAILED:
			TestLog.info("onSearchError: Search EXPAND_RESULT_FAILED");
			break;
		}

	}

}
