/*******************************************************************************
 *           Copyright (c) 2008       : NDS - News Digital Systems             	*
 *                                                                             	*
 *            P R O P R I E T A R Y       C O N F I D E N T I A L              	*
 ********************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.       	*
 * without whose prior written permission its contents must not be published,  	*
 * adapted or reproduced in any form or disclosed or issued to any third party.	*
 ********************************************************************************
 *                                                                             	*
 *  Project Name		:  VMEngine                         					*
 *  Task/Module Name	:  com.nds.core.oig.asset								*
 *  File Name           :  ExtendedInfoEx.java		 				 	     	*
 *  Author              :  SHIV K /Abhishek V       		                    *
 *  Originated         	:									                  	*
 *                                                                             	*
 *  Description         :  class to represent ex extendedinfo for asset		   	*
 *                                                                             	*
 ********************************************************************************/
//[FEATURE_IP_OIG_CLIENT_START]//
package com.nds.core.oig.asset;

import com.nds.core.oig.OIGConstants;
import com.nds.core.oig.OIGResponseList;
import com.nds.core.oig.util.ByteReader;

/**
 * This class holds the extended information ex of an asset.
 * 
 */
public final class ExtendedInfoEx extends Info {
	private int programmeId;

	/**
	 * set if catchup tv.
	 */
	private boolean isCatchupTV;

	/**
	 * Asset associated with published offer(s) which are associated with VOD
	 * Server delivery.
	 */
	private boolean vodDeliveryFlag;

	/**
	 * Asset associated with published offer(s) which are associated with
	 * Progressive Download.
	 */
	private boolean pdlDeliveryFlag;

	/**
	 * Asset associated with published offer(s) which are associated with (file)
	 * Download.
	 */
	private boolean dlDeliveryFlag;

	/**
	 * The asset contained.
	 */
	private SingleAsset asset;

	/**
	 * Asset type classification id.
	 */
	private short assetTypeClassifId;

	/**
	 * The asset name.The name contains the emphasis codes to distinguish the
	 * sort name part.
	 */
	private String name;

	/**
	 * The asset synopsis (description).
	 */
	private String description;

	/**
	 * The asset marketing message.
	 */
	private String marketingMsg;

	/**
	 * Number of offers associated with this asset.
	 */
	private byte numberOfOffers;

	/**
	 * 
	 * The offer(s) associated with this particular asset.
	 */
	private OIGResponseList offers;

	/**
	 * The largest end date time of the currently published offers in epoch
	 * time.
	 */
	private int lastOfferEndTime;

	/**
	 * The reserved text.
	 */
	private String reservedText;

	/**
	 * Constructor Used to create object Internally. User should not create
	 * object using this constructor
	 */
	public ExtendedInfoEx(byte[] requestBytes) {
		parse(requestBytes);
	}

	/**
	 * <p>
	 * Gets programme identifier.
	 * </p>
	 * 
	 * @return Assets' programme identifier
	 */
	public int getProgrammeID() {
		return programmeId;
	}

	/**
	 * <p>
	 * Sets programme identifier
	 * </p>
	 * 
	 * @param programmeId
	 *            Assets' Programme identifier
	 */
	public void setProgrammeID(int programmeId) {
		this.programmeId = programmeId;
	}

	/**
	 * <p>
	 * Parses extended infoEx response
	 * </p>
	 */
	private void parse(byte[] data) {
		final ByteReader reader = new ByteReader(data, 0);
		// Get whether response is complete(1) or incomplete(0).
		int response = reader.readByte();
		// Extract the first bit of the response. 0x80 is equivalent to 1000
		// 0000.
		response = (response & 0x80) >>> 7;
		// If first bit is set that indicates that request is completed else
		// incomplete.
		final boolean responseComplete = response == 1 ? true : false;
		setResponseComplete(responseComplete);
		// Read programme id which is 32 bit
		setProgrammeID(reader.readInt());
		SingleAsset asset = new SingleAsset();
		// setting the parental rating.
		asset.setParentalRating(reader.readByte());
		// Read the next byte
		// Counting from MSB
		// byte 1 - isCatchupTv flag
		// byte 2 - vodDelivery flag
		// byte 3 - pdlDelivery flag
		// byte 4 - dlDelivery flag
		// byte 5-8 - RFU
		byte btemp = reader.readByte();
		if ((btemp & 0x80) != 0)
			setCatchupTV(true);
		if ((btemp & 0x40) != 0)
			setVODDeliveryFlag(true);
		if ((btemp & 0x20) != 0)
			setPDLDeliveryFlag(true);
		if ((btemp & 0x10) != 0)
			setDlDeliveryFlag(true);
		// Next byte is two user nibbles. Dont know how to
		// handle that at this point of time.
		reader.readByte();
		// Read the price of the asset.
		asset.setPrice(reader.readShort());
		// Read the telephone code.
		asset.setTelephoneCode(reader.readShort());
		// Read the next byte
		// counting from MSB
		// byte 1 - hasMedia flag
		// byte 2-16 - RFU(all will be set to 0)
		short stemp = reader.readShort();
		if ((stemp & 0x8000) != 0)
			asset.setHasMedia(true);
		// Read the next byte
		// counting from MSB
		// byte 1 - isIPPV flag
		// byte 2 - isOPPV flag
		// byte 3 - isFree flag
		// byte 4 - isSubscribable flag
		// byte 5,6 - RFU
		// byte 7,8 - asset type(00-single asset, 01- reserverd, 02-collection
		// asset, 03-group asset)
		btemp = reader.readByte();
		if ((btemp & 0x80) != 0)
			asset.setIPPV(true);
		if ((btemp & 0x40) != 0)
			asset.setOPPV(true);
		if ((btemp & 0x20) != 0)
			asset.setFree(true);
		if ((btemp & 0x10) != 0)
			asset.setSubscribable(true);
		switch (btemp & 0x03) {
		case 0:
			asset.setType(OIGConstants.ASSET_TYPE_SINGLE);
			break;
		case 1: // this case is reserved for now.
			break;
		case 2:
			asset = new CollectionAsset(asset);
			asset.setType(OIGConstants.ASSET_TYPE_COLLECTION);
			break;
		case 3:
			asset = new AssetGroup(asset);
			asset.setType(OIGConstants.ASSET_TYPE_GROUP);
			break;
		default:
			break;
		}
		if (asset instanceof CollectionAsset) {
			// Read the next byte
			// counting from MSB
			// byte 1-3 - RFU
			// byte 4 - isChildSubscribable flag
			// byte 5 - hasChildMedia flag
			// byte 6 - isChildIPPV flag
			// byte 7 - isChildOPPV flag
			// byte 8 - isChildFree flag
			btemp = reader.readByte();
			if ((btemp & 0x10) != 0)
				((CollectionAsset) asset).setChildSubscribable(true);
			if ((btemp & 0x08) != 0)
				((CollectionAsset) asset).setChildHasMedia(true);
			if ((btemp & 0x04) != 0)
				((CollectionAsset) asset).setChildIPPV(true);
			if ((btemp & 0x02) != 0)
				((CollectionAsset) asset).setChildOPPV(true);
			if ((btemp & 0x01) != 0)
				((CollectionAsset) asset).setChildFree(true);
		}
		if (asset instanceof AssetGroup) {
			// Read the group id
			((AssetGroup) asset).setID(reader.readInt());
			// Read the next byte
			// counting from MSB
			// byte 1-4 - groupType(0-undefined, 1-series, 2-push, 3-pull,
			// 4-pushVOD)
			// byte 5-8 - groupSubType(0-undefined, 1-sequential closed,
			// 2-sequential open, 3-open)
			btemp = reader.readByte();
			// Setting group type
			switch ((btemp & 0xF0) >> 4) {
			case 0: // undefined
				break;
			case 1: //series
				((AssetGroup) asset).setType(OIGConstants.ASSET_GROUP_SERIES);
				break;
			case 2: //push
				((AssetGroup) asset).setType(OIGConstants.ASSET_GROUP_PUSH);
				break;
			case 3: //pull
				((AssetGroup) asset).setType(OIGConstants.ASSET_GROUP_PULL);
				break;
			case 4: //pushVOD
				((AssetGroup) asset).setType(OIGConstants.ASSET_GROUP_PUSH_VOD);
				break;
			default:
				break;
			}
			// Setting group subtype
			switch (btemp & 0x0F) {
			case 0: // undefined
				break;
			case 1: //sequential closed
				((AssetGroup) asset)
						.setSubGroupType(OIGConstants.ASSET_SUBGROUP_SEQUENTIAL_CLOSED);
				break;
			case 2://sequential open
				((AssetGroup) asset)
						.setSubGroupType(OIGConstants.ASSET_SUBGROUP_SEQUENTIAL_OPENED);
				break;
			case 3://open
				((AssetGroup) asset)
						.setSubGroupType(OIGConstants.ASSET_SUBGROUP_OPEN);
			default:
				break;
			}
			// Read the group number
			((AssetGroup) asset).setGroupCount(reader.readShort());
			// Read the next short
			// counting from MSB
			// byte 1 - RFU
			// byte 2-16 - maximumEpisode Number
			stemp = reader.readShort();
			((AssetGroup) asset).setMaxEpisodeNumber(stemp & 0x7F);
		}
		// Read the asset type classification id
		setClassificationID(reader.readShort());
		// Read the epg info bit length
		btemp = (byte) (reader.readByte() & 0x0F);
		// Read the epg info bits
		if (btemp > 0) {
			final byte[] epg = new byte[btemp];
			reader.read(epg);
			asset.setEPGInfoBits(epg);
		}
		// Read the exhibition date time
		asset.setExhibitionDateTime(reader.readInt());
		// length of name
		stemp = reader.readShort();
		// Read the asset name
		if (stemp > 0) {
			final byte[] strName = new byte[stemp];
			reader.read(strName);
			asset.setName(new String(strName));
		}
		// brand name length
		btemp = (byte) (reader.readByte() & 0x7F);
		// Read the brand name
		if (btemp > 0) {
			final byte[] strBName = new byte[btemp];
			reader.read(strBName);
			asset.setBrandName(new String(strBName));
		}
		// read the reserved_0 short
		stemp = reader.readShort();
		// read the reserved text.
		if (stemp > 0) {
			btemp = (byte) (reader.readByte() & 0x7F);
			if (btemp > 0) {
				final byte[] resText = new byte[btemp];
				reader.read(resText);
				setReservedText(new String(resText));
			}
		}
		// episode title length
		stemp = reader.readShort();
		// Read the episode title
		if (stemp > 0) {
			final byte[] episodeTitle = new byte[stemp];
			reader.read(episodeTitle);
			asset.setEpisodeTitle(new String(episodeTitle));
		}
		// series info length
		btemp = (byte) (reader.readByte() & 0x7F);
		// Read the series info
		if (btemp > 0) {
			final byte[] seriesInfoText = new byte[btemp];
			reader.read(seriesInfoText);
			asset.setSeriesInfo(new String(seriesInfoText));
		}
		setAsset(asset);
		// Read duration which is 32 bit
		setDuration(reader.readInt());
		// Read description length
		final int descLen = reader.readShort();
		// If description length is > 0 then read description
		if (descLen > 0) {
			final byte b[] = new byte[descLen];
			reader.read(b);
			setDescription(new String(b));
		}
		// Read marketing message length
		final int mktMesLen = reader.readShort();
		// If marketing message length is > 0 then read marketing message
		if (mktMesLen > 0) {
			final byte b[] = new byte[mktMesLen];
			reader.read(b);
			setMarketingMessage(new String(b));
		}
		// Read the number of offers
		setNumberOfOffers(reader.readByte());
		// Read the last offer date time
		setLastOfferEndTime(reader.readInt());
		// Get length of private data
		final int priLen = reader.readByte();
		// if it is > 0 then read bytes and set private data to object.
		if (priLen > 0) {
			final byte b[] = new byte[priLen];
			reader.read(b);
			setPrivateData(b);
		}
	}

	/**
	 * Returns the asset.
	 */
	public SingleAsset getAsset() {
		return asset;
	}

	/**
	 * <p>
	 * Sets the asset.
	 * </p>
	 */
	void setAsset(SingleAsset asset) {
		this.asset = asset;
	}

	/**
	 * <p>
	 * Gets the classification ID.
	 * </p>
	 */
	public short getClassificationID() {
		return assetTypeClassifId;
	}

	/**
	 * <p>
	 * Sets the classification ID.
	 * </p>
	 */
	void setClassificationID(short assetTypeClassifId) {
		this.assetTypeClassifId = assetTypeClassifId;
	}

	/**
	 * <p>
	 * Gets description.
	 * </p>
	 */
	public String getDescription() {
		return description;
	}

	/**
	 * <p>
	 * Sets description string.
	 * </p>
	 */
	void setDescription(String description) {
		this.description = description;
	}

	/**
	 * <p>
	 * Returns the dlDeliveryFlag.
	 * </p>
	 */
	public boolean isDlDeliveryFlag() {
		return dlDeliveryFlag;
	}

	/**
	 * <p>
	 * Sets dlDeliveryFlag.
	 * </p>
	 */
	void setDlDeliveryFlag(boolean dlDeliveryFlag) {
		this.dlDeliveryFlag = dlDeliveryFlag;
	}

	/**
	 * <p>
	 * Returns the isCatchupTV flag.
	 * </p>
	 */
	public boolean isCatchupTV() {
		return isCatchupTV;
	}

	/**
	 * <p>
	 * Sets isCatchupTV flag.
	 * </p>
	 */
	void setCatchupTV(boolean isCatchupTV) {
		this.isCatchupTV = isCatchupTV;
	}

	/**
	 * <p>
	 * Returns the last offer end time.
	 * </p>
	 */
	public int getLastOfferEndTime() {
		return lastOfferEndTime;
	}

	/**
	 * <p>
	 * Sets last offer end time.
	 * </p>
	 */
	void setLastOfferEndTime(int lastOfferEndTime) {
		this.lastOfferEndTime = lastOfferEndTime;
	}

	/**
	 * <p>
	 * Returns the marketing messsage.
	 * </p>
	 */
	public String getMarketingMessage() {
		return marketingMsg;
	}

	/**
	 * <P>
	 * Sets the marketing message.
	 * </p>
	 */
	void setMarketingMessage(String marketingMsg) {
		this.marketingMsg = marketingMsg;
	}

	/**
	 * <p>
	 * Gets the name.
	 * </p>
	 */
	public String getName() {
		return name;
	}

	/**
	 * <p>
	 * Sets the name.
	 * </p>
	 */
	void setName(String name) {
		this.name = name;
	}

	/**
	 * <p>
	 * Returns number of offers.
	 * </p>
	 */
	public byte getNumberOfOffers() {
		return numberOfOffers;
	}

	/**
	 * <p>
	 * Sets number of offers.
	 * </p>
	 */
	void setNumberOfOffers(byte numberOfOffers) {
		this.numberOfOffers = numberOfOffers;
	}

	/**
	 * <p>
	 * Returns PDL delivery flag.
	 * </p>
	 */
	public boolean isPDLDeliveryFlag() {
		return pdlDeliveryFlag;
	}

	/**
	 * @Sets PDL delivery Flag.
	 *       </p>
	 */
	void setPDLDeliveryFlag(boolean pdlDeliveryFlag) {
		this.pdlDeliveryFlag = pdlDeliveryFlag;
	}

	/**
	 * <p>
	 * Returns the VOD delivery flag.
	 * </p>
	 */
	public boolean isVODDeliveryFlag() {
		return vodDeliveryFlag;
	}

	/**
	 * <p>
	 * Sets VOD delivery flag.
	 * </p>
	 */
	void setVODDeliveryFlag(boolean vodDeliveryFlag) {
		this.vodDeliveryFlag = vodDeliveryFlag;
	}

	/**
	 * <p>
	 * Returns offer list.
	 * </p>
	 */
	public OIGResponseList getOfferList() {
		return offers;
	}

	/**
	 * <p>
	 * Sets offer list.
	 * </p>
	 */
	void setOfferList(OIGResponseList offers) {
		this.offers = offers;
	}

	/**
	 * <p>
	 * Returns the reservedText.
	 * </p>
	 */
	public String getReservedText() {
		return reservedText;
	}

	/**
	 * <p>
	 * Sets the reservedText.
	 * </p>
	 */
	void setReservedText(String reservedText) {
		this.reservedText = reservedText;
	}

	/**
	 * Return request Type.
	 */
	public int getType() {
		return OIGConstants.REQUEST_TYPE_ASSET_EXINFO_EX;
	}
}
//[FEATURE_IP_OIG_CLIENT_END]//
