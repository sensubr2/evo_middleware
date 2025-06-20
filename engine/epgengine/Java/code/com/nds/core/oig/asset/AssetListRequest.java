//[FEATURE_IP_OIG_CLIENT_START]//
package com.nds.core.oig.asset;

import com.nds.core.oig.ListRequest;
import com.nds.core.oig.OIGConstants;
import com.nds.core.oig.OIGException;
import com.nds.core.oig.credit.CharacterCredit;
import com.nds.core.oig.credit.Credit;
import com.nds.core.oig.credit.OrganisationCredit;
import com.nds.core.oig.credit.PersonCredit;
import com.nds.core.oig.util.ByteWriter;
import com.nds.core.oig.util.Util;

/**
 *  
 * This class holds the attributes that are required to form asset list request
 * to OIG server. Please note the following:
 * 
 * <pre>
 *         If classification id is set then the request is for getting all assets under
 *         the given classification.
 *   
 *    		If classification id is not set then the request is for getting all assets
 *         under catalogue
 *   
 *         By default asset sort is by asset name and brand name string. If different
 *         sort is required, set it using setSortOrder() method.
 *   
 *         By default no search filter is set for assets that will be returned. If
 *         required set it using setSearchFilter(). Please note the following when
 *         search filter is set:
 *         If search filter is AssetConstants.SEARCH_TYPE_NAME, then search name string
 *         should be set using setName()
 *         If search filter is AssetConstants.SEARCH_TYPE_CHARACTERDATA or
 *         AssetConstants.SEARCH_TYPE_PERSON or AssetConstants.SEARCH_TYPE_ORGANISATION
 *         then set credit using setCredit() method
 *         If search filter is AssetConstants.SEARCH_TYPE_KEYWORD then set keywords
 *         using setKeywords()
 *         By default that request is for getting all kinds of assets viz
 *         Single,Collapsed, Collection and Group. If specific type of asset type is
 *         required then set the asset type filter using setAssetTypesFilter().
 *         If asset type is set to group asset, by default the request is for getting
 *         all kinds of group assets like series, push,pull and pushVOD. If required set
 *         group type filter using setGroupFilter().
 * </pre>
 * 
 * @see com.nds.core.oig.asset.SearchFilter
 * @see com.nds.core.oig.asset.SortOrder
 * @see com.nds.core.oig.asset.AssetTypeFilter
 * @see com.nds.core.oig.asset.GroupFilter
 */

public final class AssetListRequest extends ListRequest {

	// Sort type

	// SortOrder.ASSETNAME_BRANDNAME - Asset lexical sort string, asset name,
	// brand name
	// SortOrder.BRANDNAME_ASSETNAME - Brand name, asset lexical sort string,
	// asset name
	// SortOrder.RANK - Rank order based on the supplied ranking/editorially
	// controlled classification id
	private byte sortOrder;

	// Search type

	// SearchFilter.NONE – none, meaning no search filter on the response
	// data.
	// SearchFilter.NAME - search by asset or branding/provider name.
	// SearchFilter.PERSON - search by person data.
	// SearchFilter.CHARACTER - search by character data.
	// SearchFilter.ORGANISATION - search by organisation data.
	// SearchFilter KEYWORD - search usin keywords.

	private byte searchType;

	// Asset name or brand name
	private String name;

	// Reference to credit object
	private Credit credit;

	// Set of keywords to filter the data
	private String keywords[];

	// The currency code to use for asset price information
	private int currencyCode = 578;

	// Classification id
	private int classificationId;

	// flag isSubscibable
	private boolean isSub;

	// IPPV filter
	private boolean isIppv;

	// OPPV
	private boolean isOppv;

	// Flags
	private int flags;

	// Asset type

	// AssetTypeFilter.ALL - all assets (no asset_types filter)
	// AssetTypeFilter.SINGLE_AND_COLLAPSED - single/collapsed assets
	// AssetTypeFilter.COLLECTION - collection asset
	// AssetTypeFilter.GROUP - group asset

	private int assetTypeFilter;

	// Group type

	// GroupFilter.ALL = all group types
	// GroupFilter.SERIES = series
	// GroupFilter.PUSH = push
	// GroupFilter.PULL = pull
	// GroupFilter.PUSH_VOD = push VOD

	private byte groupType;

	// Reference to type of locator
	// Set to null when locator flag is 1.
	private AssetLocator locator;

	/**
	 * Default constructor. This will create the asset list request object that
	 * will get all assets in a catalogue.
	 */
	public AssetListRequest() {
		sortOrder = OIGConstants.SORT_BY_NAME_BRAND;
		searchType = OIGConstants.SEARCH_TYPE_NONE;
		direction = OIGConstants.FETCH_DIRECTION_FORWARD;
		assetTypeFilter = OIGConstants.ASSET_TYPE_FILTER_ALL;
		groupType = OIGConstants.ASSET_GROUP_SERIES;
	}

	/**
	 * This constructor creates the asset list request object that will be used
	 * to get all asset in a classification whose id is classifId.
	 * 
	 * @param classifiId
	 *            Classification id to fitler the response
	 */
	public AssetListRequest(final int classifiId) {
		this();
		this.classificationId = classifiId;
	}

	/**
	 * <p>
	 * Resets the attributes to default values
	 * </p>
	 * 
	 * The default values are: <br>
	 * sortOrder = SortOrderFilter.ASSETNAME_BRANDNAME <br>
	 * searchType = SearchFilter.NONE <br>
	 * name = null <br>
	 * credits = null<br>
	 * classificationId = 0<br>
	 * direction = Direction.FORWARD <br>
	 * ippv = false<br>
	 * oppv = false<br>
	 * skipCount = 0 <br>
	 * assetType = AssetTypeFilter.ALL<br>
	 * groupType = GroupFilter.ALL<br>
	 * primaryAssetsFlag = 1<br>
	 * locator = null<br>
	 * currencyCode = 0<br>
	 * privateData = null;
	 */
	public void reset() {
		sortOrder = OIGConstants.SORT_BY_NAME_BRAND;
		searchType = OIGConstants.SEARCH_TYPE_NONE;
		name = null;
		credit = null;
		classificationId = 0;
		assetTypeFilter = OIGConstants.ASSET_TYPE_FILTER_ALL;
		isIppv = false;
		isOppv = false;
		groupType = OIGConstants.ASSET_GROUP_ALL;
		locator = null;
		currencyCode = 578;
		privateData = null;
		direction = OIGConstants.FETCH_DIRECTION_FORWARD;
		skipCount = 0;
		flags = 0;
	}

	/**
	 * @see com.nds.core.oig.Request#getBytes()
	 * @throws OIGException
	 *             If the search name string is null or request data is invalid.
	 */
	public byte[] getBytes() throws OIGException {
		int byteRFU = 0;
		short shortRFU = 0;
		final ByteWriter writer = new ByteWriter();
		// Sort Type (2 bits), search flag (1 bit), search type (5 bits)
		// 0xC0 is equivalent to 1100 0000 (7th and 8th bits are set)
		int firstByte = (sortOrder << 6) & 0xC0;
		final int noLocatorFlag = locator != null ? 0 : 1;
		// 0x20 is equivalent to 0010 0000 (only 6th bit is set)
		firstByte |= ((noLocatorFlag << 5) & 0x20);
		// 0x1F is equivalent to 0001 1111
		firstByte |= (searchType & 0x1f);
		writer.writeByte((byte) firstByte);

		switch (searchType) {
		case OIGConstants.SEARCH_TYPE_NAME:
			// Write length of the name and name string
			if (name == null) {
				throw new OIGException(OIGException.INVALID_INPUT_VALUE);
			}
			writer.writeShort((short) name.length());
			writer.writeBytes(name.getBytes(), name.length());
			break;
		case OIGConstants.SEARCH_TYPE_PERSON:
			if (credit != null && (credit instanceof PersonCredit)) {
				// 0x80 is euivalent to 1000 0000. which means that first bit is
				// set.
				byteRFU = 0x80;
				final PersonCredit pCredit = (PersonCredit) credit;
				// Credits Classification
				writer.writeShort(credit.getClassificationID());
				// Person given name
				if (pCredit.getGivenName() != null
						&& pCredit.getGivenName().length() > 0) {
					// One bit is rfu and 7-bits are length of the name
					writer.writeByte((byte) pCredit.getGivenName().length());
					writer.writeBytes(pCredit.getGivenName().getBytes(),
							pCredit.getGivenName().length());
				} else {
					// One bit is rfu and rest zero bits
					writer.writeByte((byte) 0);
				}
				// Person family name
				if (pCredit.getFamilyName() != null
						&& pCredit.getFamilyName().length() > 0) {
					// One bit is rfu and 7-bits are length of the family name
					writer.writeByte((byte) (byteRFU | (byte) pCredit
							.getFamilyName().length()));
					writer.writeBytes(pCredit.getFamilyName().getBytes(),
							pCredit.getFamilyName().length());
				} else {
					// One bit is rfu and rest zero bits
					writer.writeByte((byte) byteRFU);
				}
				// Title
				if (pCredit.getTitle() != null
						&& pCredit.getTitle().length() > 0) {
					// 0xE0 is equivalent to 1110 0000 (first 3 bits are set
					byteRFU = 0xE0;
					// 3 bits are rfu and 5-bits are length of the title name
					writer.writeByte((byte) (byteRFU | (byte) pCredit
							.getTitle().length()));
					writer.writeBytes(pCredit.getTitle().getBytes(), pCredit
							.getTitle().length());
				} else {
					// 3 bits are rfu and 5-bits are length of the title name
					writer.writeByte((byte) (0xE0));
				}
			} else {
				throw new OIGException(OIGException.INVALID_INPUT_VALUE);
			}
			break;
		case OIGConstants.SEARCH_TYPE_CHARACTERDATA:
			if (credit != null && (credit instanceof CharacterCredit)) {
				// 0x80 is euivalent to 1000 0000. which means that first bit is
				// set.
				byteRFU = 0x80;
				final CharacterCredit cCredit = (CharacterCredit) credit;
				// Credits Classification
				writer.writeShort(credit.getClassificationID());
				// Person given name
				if (cCredit.getGivenName() != null
						&& cCredit.getGivenName().length() > 0) {
					// One bit is rfu and 7-bits are length of the name
					writer.writeByte((byte) (/* byteRFU | (byte) */cCredit
							.getGivenName().length()));
					writer.writeBytes(cCredit.getGivenName().getBytes(),
							cCredit.getGivenName().length());
				} else {
					// One bit is rfu and rest zero bits
					writer.writeByte((byte) 0/* byteRFU */);
				}
				// Person family name
				if (cCredit.getFamilyName() != null
						&& cCredit.getFamilyName().length() > 0) {
					// One bit is rfu and 7-bits are length of the family name
					writer.writeByte((byte) (/* byteRFU | (byte) */cCredit
							.getFamilyName().length()));
					writer.writeBytes(cCredit.getFamilyName().getBytes(),
							cCredit.getFamilyName().length());
				} else {
					// One bit is rfu and rest zero bits
					writer.writeByte((byte) 0);
				}
				// Title
				if (cCredit.getTitle() != null
						&& cCredit.getTitle().length() > 0) {
					// 0xE0 is equivalent to 1110 0000 (first 3 bits are set
					byteRFU = 0xE0;
					// 3 bits are rfu and 5-bits are length of the title name
					writer.writeByte((byte) (byteRFU | (byte) cCredit
							.getTitle().length()));
					writer.writeBytes(cCredit.getTitle().getBytes(), cCredit
							.getTitle().length());
				} else {
					// 3 bits are rfu and 5-bits are length of the title name
					writer.writeByte((byte) (0xE0));
				}
			} else {
				throw new OIGException(OIGException.INVALID_INPUT_VALUE);
			}
			break;
		case OIGConstants.SEARCH_TYPE_ORGANISATION: {
			// Organization classification ID
			if (credit != null && credit instanceof OrganisationCredit) {
				writer.writeShort(credit.getClassificationID());
				// 7 - bits are RFU and 9 bits are organisation name length
				// 0xFE00 is equivalent to 1111 1110 0000 0000
				shortRFU = (short) 0xFE00;
				final OrganisationCredit oCredit = (OrganisationCredit) credit;
				if (oCredit.getOrganisationName() != null
						&& oCredit.getOrganisationName().length() > 0) {
					writer.writeShort((short) (shortRFU | (short) oCredit
							.getOrganisationName().length()));
					writer.writeBytes(oCredit.getOrganisationName().getBytes(),
							oCredit.getOrganisationName().length());
				} else {
					// Write 7 bits RFU and 9 bits 0
					writer.writeShort((short) (0xFE00));
				}

			} else {
				throw new OIGException(OIGException.INVALID_INPUT_VALUE);
			}
			break;
		}
		case OIGConstants.SEARCH_TYPE_KEYWORD:
			// Write number of Keywords.
			// 5 bits are RFU and 3 bits for length of number of keywords
			// 0xF8 is equivalent to 1111 1000
			// System.err.println("From keyword search");
			if (keywords != null && keywords.length > 0) {
				/*
				 * System.err.println("Inside if number of keywords " +
				 * keywords.length);
				 */
				byteRFU = 0xF8;
				writer.writeByte((byte) (byteRFU | keywords.length));
				/*
				 * System.err.println("Number of Keywords with rfu " + (byte)
				 * (byteRFU | keywords.length));
				 */
				// 0x80 = 1000 0000
				byteRFU = 0x80;
				for (int i = 0; i < keywords.length; i++) {
					/*
					 * System.err.println("Size of keyword [" + i + "]" +
					 * keywords[i].length()); System.err.println("Size of
					 * keyword [" + i + "] bytes " +
					 * keywords[i].getBytes().length);
					 */
					// Write RFU 1 bit and 7 bit keyword length
					writer.writeByte((byte) (byteRFU | keywords[i].length()));
					// System.err.println(keywords[i]);
					// write keyword
					writer.writeBytes(keywords[i].getBytes(), keywords[i]
							.length());
				}
			} else {
				// writer.writeByte((byte) 0xF8);
				throw new OIGException(OIGException.INVALID_INPUT_VALUE);
			}
			break;
		default:
			break;
		}
		// Catalogue ID
		writer.writeShort(getCatalogueID());
		// Currency code
		writer.writeShort((short) currencyCode);
		// Parenatal Rating
		writer.writeByte((byte) getParentalRatingValue());
		// Classification ID
		writer.writeShort((short) classificationId);

		// Write direction,ippv and oppv
		// direction - 1bit, RFU - 5bits, ippv 1 bit and oppv 1 bit
		int b = getDirection() << 7 & 0x80;
		// byteRFU = 0x7C;
		byteRFU = 0x78;
		b |= byteRFU;
		int isSubscribable = 0;
		if (isSub) {
			isSubscribable = 4;
		} else {
			isSubscribable = 0;
		}
		b |= isSubscribable;
		int ppvByte = 0;
		if (isIppv) {
			ppvByte |= ((1 << 1) & 0x2);
		} else {
			ppvByte |= ((0 << 1) & 0x2);
		}
		if (isOppv) {
			ppvByte |= 1;
		} else {
			ppvByte |= 0;
		}
		// Write the above
		writer.writeByte((byte) (b | ppvByte));

		// Write skip count
		writer.writeByte((byte) getSkipCount());

		// Write RFU (1 bit), assetTypes(3 bits), groupType(4 bits) or
		// RFU(4-bits)
		int assetByte = (byte) ((1 << 7) | ((assetTypeFilter << 4) & 0x70));

		if (assetTypeFilter == OIGConstants.ASSET_TYPE_GROUP) {
			assetByte |= groupType;
		} else {
			assetByte |= 0x0f;
		}
		writer.writeByte((byte) assetByte);

		// Write language code - 3 bytes
		writer.writeBytes(getLanguageCode().getBytes(), 3);

		// If search by locator data
		if (locator != null) {
			// Write 1 bit primary assets flag and 7 bits RFU
			writer
					.writeByte((byte) (((locator.isPrimaryFlag() ? 1 : 0) << 7) | (0x7F)));
			if (sortOrder != OIGConstants.SORT_BY_RANK
					&& locator.isPrimaryFlag()) {
				// Write asset name length and asset name
				if (locator.getAssetName() != null
						&& locator.getAssetName().length() > 0) {
					// writer.writeByte((byte) locator.getAssetName().length());
					writer.writeShort((short) locator.getAssetName().length());
					writer.writeBytes(locator.getAssetName().getBytes(),
							locator.getAssetName().length());
				} else {
					// writer.writeByte((byte) 0);
					writer.writeShort((short) 0);
				}
				// Write brand name length and brand name
				if (locator.getBrandName() != null
						&& locator.getBrandName().length() > 0) {
					writer.writeByte((byte) locator.getBrandName().length());
					writer.writeBytes(locator.getBrandName().getBytes(),
							locator.getBrandName().length());
				} else {
					writer.writeByte((byte) 0);
				}

			}
			if (sortOrder != OIGConstants.SORT_BY_RANK) {
				// Write locator program id
				writer.writeInt(locator.getPrimaryProgrammeID());
			} else {
				// Write locator rank
				writer.writeShort((short) locator.getRank());
			}
			if (sortOrder != OIGConstants.SORT_BY_RANK
					&& !locator.isPrimaryFlag()) {
				// Write locator asset program id within
				// collapsed/collection/group.
				writer.writeInt(locator.getSecondaryProgrammeID());
			}
		}
		// Write count
		writer.writeByte((byte) getCount());
		// write flags..
		writer.writeByte((byte) flags);
		// till here
		// write private data length and private data
		if (getPrivateData() != null && getPrivateData().length > 0) {
			writer.writeByte((byte) getPrivateData().length);
			writer.writeBytes(getPrivateData(), getPrivateData().length);
		} else {
			writer.writeByte((byte) 0);
		}
		// System.out.println("Before padding...." + writer.nextIndex());
		Util.padIfRequired(writer, OIGConstants.REQUEST_SIZE_MULTIPLIER);
		// System.out.println("After padding...." + writer.nextIndex());
		final byte bytes[] = writer.getBytes();
		writer.close();
		return bytes;
	}

	/**
	 * Returns the asset types that are required as part of the response.
	 * 
	 * @return type of assets required in the response.
	 */
	int getTypes() {
		return assetTypeFilter;
	}

	/**
	 * Sets the assset types to filter for:
	 * 
	 * <pre>
	 *                            AssetTypeFilter.ALL - all assets (no asset_types filter)
	 *                            AssetTypeFilter.SINGLE_AND_COLLAPSED - single/collapsed assets
	 *                            AssetTypeFilter.COLLECTION - collection asset
	 *                            AssetTypeFilter.GROUP - group asset
	 * </pre>
	 * 
	 * Default is AssetTypeFilter.ALL
	 * 
	 * @see AssetTypeFilter
	 * @param assetTypes
	 *            Type of assets to include in the response.
	 * @throws OIGException
	 *             Exception is thrown if <code>assetTypes</code> is null
	 */
	public void setTypesFilter(final int assetTypes) throws OIGException {
		if (assetTypes == -1)
			throw new OIGException(OIGException.INVALID_INPUT_VALUE);

		this.assetTypeFilter = assetTypes;
	}

	/**
	 * Returns the classification identifier used to filter the response.
	 * 
	 * @return classification identifier
	 */
	public int getClassificationID() {
		return classificationId;
	}

	/**
	 * <p>
	 * Sets classification ID
	 * </p>
	 * Classification identifier to use to filter response asset data<br>
	 * If zero, then no classification filter is applied<br>
	 * Default value is 0.
	 * 
	 * @param classificationId
	 *            Classification id for which assets are required.
	 */
	public void setClassificationID(final short classificationId) {
		this.classificationId = classificationId;
	}

	/**
	 * Returns the credit object that will be used create the search string.
	 * 
	 * @return credit object.
	 */
	public Credit getCredit() {
		return credit;
	}

	/**
	 * Sets the search string data from the given <code>Credit</code> object.
	 * Set this only when <code>SearchFilter</code> is set as
	 * SearchFilter.CHARACTER or SearchFilter.PERSON or
	 * SearchFilter.ORGANISATION.
	 * 
	 * <pre>
	 *                            Pass the correct object type depending on the Search type
	 *                            SearchTypeFilter 			- Object to be passed
	 *   
	 *                            SearchFilter.PERSON 		- PeronCredit object
	 *                            SearchFilter.CHARACTER 		- CharacterCredit object
	 *                            SearchFilter.ORGANISATION 	- Organisation object.
	 * </pre>
	 * 
	 * Default is null.
	 * 
	 * @see SearchFilter
	 * @param credit
	 *            The credit object that will have search data.
	 */
	public void setCredit(final Credit credit) {
		this.credit = credit;
	}

	/**
	 * <p>
	 * Returns the group type filter.
	 * </p>
	 * 
	 * GroupFilter.ALL = all group types<br>
	 * GroupFilter.SERIES = series<br>
	 * GroupFilter.PUSH = push<br>
	 * GroupFilter.PULL = pull<br>
	 * GroupFilter.PUSH_VOD = push VOD<br>
	 * 
	 * @see GroupFilter
	 * @return group type filter
	 */
	public byte getGroupType() {
		return groupType;
	}

	/**
	 * <p>
	 * Sets the Asset group type filter that will filter the assets in the
	 * response.
	 * </p>
	 * The filter can be
	 * 
	 * <pre>
	 *                GroupFilter.ALL = all group types
	 *                GroupFilter.SERIES = series
	 *                GroupFilter.PUSH = push
	 *                GroupFilter.PULL = pull
	 *                GroupFilter.PUSH_VOD = push VOD
	 * </pre>
	 * 
	 * Default is GroupFilter.ALL. Set this only when AssetTypesFilter is set as
	 * AssetTypeFilter.GROUP (GroupAsset)
	 * 
	 * @see GroupFilter
	 * @param groupType
	 *            Type of group assets that should be included as part of
	 *            response
	 * @throws OIGException
	 *             Exception is thrown if <code>groupType</code> is null.
	 */
	public void setGroupFilter(final byte groupType) throws OIGException {
		if (groupType == -1)
			throw new OIGException(OIGException.INVALID_INPUT_VALUE);

		this.groupType = groupType;
	}

	/**
	 * Returns true if ippv filter is set else false.
	 * 
	 * @return ippv filter
	 */
	public boolean isIPPV() {
		return isIppv;
	}

	/**
	 * <p>
	 * Filter for IPPV assets
	 * </p>
	 * false - no IPPV filter<br>
	 * true - filter for IPPV assets<br>
	 * Default is false
	 * 
	 * @param ippv
	 *            IPPV filter
	 */
	public void setIPPV(final boolean ippv) {
		this.isIppv = ippv;
	}

	/**
	 * Returns the list of kewords that will be used as search string.
	 * 
	 * @return list of keywords
	 */
	String[] getKeywords() {
		return keywords;
	}

	/**
	 * </p>
	 * Sets the list of keywords that will be used as search string(s)
	 * <p>
	 * Set this only when the <b>searchTypeFilter</b> is SearchFilter.KEYWORD<br>
	 * Default is null
	 * 
	 * @param keywords
	 *            list of keyWords that form search data.
	 * @throws OIGException
	 *             Exception is thrown if <code>keywords</code> is null.
	 */
	public void setKeywords(final String[] keywords) throws OIGException {
		if (keywords == null) {
			throw new OIGException(OIGException.INVALID_INPUT_VALUE);
		}
		this.keywords = keywords;
	}

	/**
	 * Returns the locator asset that will be used as seed.
	 * 
	 * @return locator data to seed.
	 */
	AssetLocator getLocator() {
		return locator;
	}

	/**
	 * Set the locator to seed assets. Default is null. If you set the locator
	 * and locator is found then assets will be fetched from the locator onwards
	 * [depends on skipcount and direction also]. If locator is not provided
	 * then assets will be fetched from the beginning.
	 * 
	 * @param locator
	 *            Locator to seed assets.
	 */
	public void setLocator(final AssetLocator locator) {
		this.locator = locator;
	}

	/**
	 * Returns true if oppv filet is set else false.
	 * 
	 * @return oppv filter
	 */
	public boolean isOPPV() {
		return isOppv;
	}

	/**
	 * <p>
	 * Sets filter for OPPV assets
	 * </p>
	 * false - no OPPV filter<br>
	 * true - filter for OPPV assets<br>
	 * Default is false
	 * 
	 * @param oppv
	 *            OPPV filter
	 */
	public void setOPPV(final boolean oppv) {
		this.isOppv = oppv;
	}

	/**
	 * Returns search type filter that is set to fetch the data.
	 * 
	 * <pre>
	 *              SearchFilter.NONE – none, meaning no search filter on the response data.
	 *              SearchFilter.NAME - search by asset or branding/provider name.
	 *              SearchFilter.PERSON - search by person data.
	 *              SearchFilter.CHARACTER - search by character data.
	 *              SearchFilter.ORGANISATION - search by organisation data.
	 *              SearchFilter KEYWORD - search usin keywords.
	 * </pre>
	 * 
	 * @see SearchFilter
	 * @return search type that will be used to filter response
	 */
	public byte getSearchType() {
		return searchType;
	}

	/**
	 * Search type to filter the response data.
	 * 
	 * <pre>
	 *                                 	SearchFilter.NONE – none, meaning no search filter on the response data.
	 *                                   SearchFilter.NAME - search by asset or branding/provider name.
	 *                                   SearchFilter.PERSON - search by person data.
	 *                                   SearchFilter.CHARACTER - search by character data.
	 *                                   SearchFilter.ORGANISATION - search by organisation data.
	 *                                   SearchFilter KEYWORD - search usin keywords.
	 * </pre>
	 * 
	 * Default is SearchFilter.NONE.
	 * 
	 * @see SearchFilter
	 * @param searchType
	 *            Search type to filter assets.
	 * @throws OIGException
	 *             Exception is thrown if <code>searchType</code> is null
	 * 
	 */
	public void setSearchFilter(final byte searchType) throws OIGException {
		if (searchType == -1) {
			throw new OIGException(OIGException.INVALID_INPUT_VALUE);
		}
		this.searchType = searchType;
	}

	/**
	 * This method returns the sort order type.
	 * 
	 * <pre>
	 *                     SortOrder.ASSETNAME_BRANDNAME - Asset lexical sort string, asset name,
	 *                     brand name
	 *                     SortOrder.BRANDNAME_ASSETNAME - Brand name, asset lexical sort string,
	 *                     asset name
	 *                     SortOrder.RANK - Rank order based on the supplied ranking/editorially
	 *                     controlled classification id
	 * </pre>
	 * 
	 * @see SortOrder
	 * @return sort order of the assets the will be returned.
	 */
	byte getSortOrder() {
		return sortOrder;
	}

	/**
	 * This method sets the sort order type for the assets that will be returned
	 * for this request.
	 * 
	 * <pre>
	 *           SortOrder.ASSETNAME_BRANDNAME - Asset lexical sort string, asset name,
	 *           brand name
	 *           SortOrder.BRANDNAME_ASSETNAME - Brand name, asset lexical sort string,
	 *           asset name
	 *           SortOrder.RANK - Rank order based on the supplied ranking/editorially
	 *           controlled classification id
	 * </pre>
	 * 
	 * The default value is SortOrder.ASSETNAME_BRANDNAME.
	 * 
	 * @see SortOrder
	 * @param sortOrder
	 *            Order of assets in the response.
	 * @throws OIGException
	 *             Exception is thrown if <code>sortOrder</code> is null
	 */
	public void setSortOrder(final byte sortOrderType) throws OIGException {
		if (sortOrderType == -1) {
			throw new OIGException(OIGException.INVALID_INPUT_VALUE);
		}
		this.sortOrder = sortOrderType;
	}

	/**
	 * Returns asset name sub-string or branding/proivder sub-string that is
	 * used for searching
	 * 
	 * @return asset name sub-string or branding/provider sub-string
	 */
	String getName() {
		return name;
	}

	/**
	 * Sets the asset name sub-string or branding/provider sub-string as search
	 * string. <br>
	 * Set this only when <b>searchTypeFilter</b> is SearchFilter.NAME<br>
	 * Default is null
	 * 
	 * @param name
	 *            asset name sub-string or branding/provider sub-string
	 */
	public void setName(final String name) {
		this.name = name;
	}

	/**
	 * Returns the currency code used for asset price information.
	 * 
	 * @return currency code
	 */
	int getCurrencyCode() {
		return currencyCode;
	}

	/**
	 * Sets the currency code to use for asset price information.
	 * 
	 * @param currencyCode
	 */
	public void setCurrencyCode(final int currencyCode) {
		this.currencyCode = currencyCode;
	}

	public int getType() {
		return OIGConstants.REQUEST_TYPE_ASSET_LIST;
	}

	// Renjith-

	// For test
	public String toString() {
		final StringBuffer sb = new StringBuffer();
		sb
				.append("Sort Order: " + sortOrder + "\n")
				.append(
						"No locator flag: " + locator == null ? "0" : "1"
								+ "\n")
				.append("Search Type:  " + searchType + "\n")
				.append("Currency code:  " + currencyCode + "\n")
				.append("Parental Rating:  " + getParentalRatingValue() + "\n")
				.append("Classif Id:  " + classificationId + "\n")
				.append("Direction:  " + getDirection() + "\n")
				.append("IPPV:  " + isIppv + "\n")
				.append("OPPV:  " + isOppv + "\n")
				.append("Skip count:  " + skipCount + "\n")
				.append("Asset Types:  " + assetTypeFilter + "\n")
				.append("Lang:  " + getLanguageCode() + "\n")
				.append(
						"Primary Asset flag:  "
								+ (locator != null ? (locator.isPrimaryFlag() ? "true"
										: "false")
										: "false") + "\n").append(
						"Locator Asset Name:  "
								+ (locator != null ? locator.getAssetName()
										: null) + "\n").append(
						"Locator Program Id:  "
								+ (locator != null ? ""
										+ locator.getPrimaryProgrammeID()
										: "null") + "\n").append(
						"Count:  " + getCount());
		return sb.toString();
	}

	/**
	 * @return Returns the flags.
	 */
	int getFlags() {
		return flags;
	}

	/**
	 * @param flags
	 *            The flags to set.
	 */
	void setFlags(final int flags) {
		this.flags = flags;
	}

	/**
	 * Gets if asset list is subscription..
	 */
	public boolean isSubscription() {
		return isSub;
	}

	/**
	 * @param isSub
	 *            The isSub to set.
	 */
	public void setSubscription(final boolean isSub) {
		this.isSub = isSub;
	}

}
//[FEATURE_IP_OIG_CLIENT_END]//
