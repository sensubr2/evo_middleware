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
 *  Task/Module Name	:  com.nds.core.oi.asset								*
 *  File Name           :  AssetList.java 				      	       	        *
 *  Author              :  SHIV K /Abhishek V       		                    *
 *  Originated         	:									                  	*
 *                                                                             	*
 *  Description         :  class to for OIG asset list from response		   	*
 *                                                                             	*
 ********************************************************************************/
//[FEATURE_IP_OIG_CLIENT_START]//
package com.nds.core.oig.asset;

import java.util.Vector;

import com.nds.core.oig.OIGConstants;
import com.nds.core.oig.OIGResponseList;
import com.nds.core.oig.util.ByteReader;

/**
 * This class holds list of Assets.
 * 
 */
public final class AssetList extends OIGResponseList {

	public AssetList(byte[] responseBytes) {
		parse(responseBytes);
	}

	private AssetList() {

	}

	private void parse(byte[] requestBytes) {
		final ByteReader reader = new ByteReader(requestBytes, 0);
		// Get whether response is complete(1) or incomplete(0).
		int response = reader.readByte();
		// Extract the first bit of the response. 0x80 is equivalent to 1000
		// 0000.
		response = (byte) ((response & 0x80) >>> 7);
		// If first bit is set that indicates that request is completed else
		// incomplete.
		responseComplete = response == 1 ? true : false;
		// Read the number of Assets
		final int numAssets = reader.readByte();
		if (elements == null) {
			// Initialize the vector
			elements = new Vector(numAssets);
		}
		SingleAsset asset = null;
		for (int i = 0; i < numAssets; i++) {
			// 13 th byte last 2 bits will have asset type
			final int type = requestBytes[reader.nextIndex() + 13] & 0x03;
			asset = createAsset(type);
			// Read asset program id and set it
			asset.setProgrammeID(reader.readInt());
			// Read parental reating of the asset and set it
			asset.setParentalRating(reader.readByte());
			// Read duration of the event and set it
			asset.setDuration(reader.readShort());
			// Read the asset selling price and set it
			asset.setPrice(reader.readShort());
			// Read Telephone ocde to use for OPPV purchase and set it
			asset.setTelephoneCode(reader.readShort());
			// The next byte will have the following
			// has_media - 1 bit (MSB)
			// orderNum - 7 bits
			int tmp = reader.readShort();
			int hasMedia = (tmp & 0x8000) >>> 15;
			if (hasMedia == 1) {
				asset.setHasMedia(true);
			} else {
				asset.setHasMedia(false);
			}
			final int orderNum = tmp & 0x7FFF;
			asset.setOrderNumber((short) orderNum);
			// The next byte will have the following
			// isIPPV - 1 bit (MSB)
			// isOPPV - 1 bit
			// isFree - 1 bit
			// isSubscribable - 1 bit
			// RFU - 2 bits
			// assetType - 2 bits
			// The above is for SingleAssets
			tmp = reader.readByte();
			int ippv = (tmp & 0x80) >>> 7;
			if (ippv == 1) {
				asset.setIPPV(true);
			} else {
				asset.setIPPV(false);
			}
			int oppv = (tmp & 0x40) >>> 6;
			if (oppv == 1) {
				asset.setOPPV(true);
			} else {
				asset.setOPPV(false);
			}
			int free = (tmp & 0x20) >>> 5;
			if (free == 1) {
				asset.setFree(true);
			} else {
				asset.setFree(false);
			}
			if ((tmp & 0x10) != 0) {
				asset.setSubscribable(true);
			} else {
				asset.setSubscribable(false);
			}

			final int assetType = tmp & 0x03;
			asset.setType(getType(assetType));
			if (asset instanceof CollectionAsset) {
				final CollectionAsset cAsset = (CollectionAsset) asset;
				// The next byte will have the following
				// RFU - 4 bits
				// hasMedia 1 bit
				// isIppv 1 bit
				// isOppv 1 bit
				// isFree 1 bit
				// The above are for Group/Collapsed/Collection assets
				tmp = reader.readByte();
				hasMedia = (tmp & 0x08) >>> 3;
				if (hasMedia == 1) {
					cAsset.setChildHasMedia(true);
				} else {
					cAsset.setChildHasMedia(false);
				}
				ippv = (tmp & 0x04) >>> 2;
				if (ippv == 1) {
					cAsset.setChildIPPV(true);
				} else {
					cAsset.setChildIPPV(false);
				}
				oppv = (tmp & 0x02) >>> 1;
				if (oppv == 1) {
					cAsset.setChildOPPV(true);
				} else {
					cAsset.setChildOPPV(false);
				}
				free = tmp & 0x01;
				if (free == 1) {
					cAsset.setChildFree(true);
				} else {
					cAsset.setChildFree(false);
				}
			}
			// Group Asset
			if (asset instanceof AssetGroup) {
				final AssetGroup gAsset = (AssetGroup) asset;
				gAsset.setID(reader.readInt());
				tmp = reader.readByte();

				final int groupType = (tmp & 0xF0) >>> 4;
				// TODO Error Condotion...if group type is not one of these
				// conditions then set default values

				gAsset.setType(getGroupType(groupType));

				final int subType = tmp & 0x0f;
				gAsset.setSubGroupType(getGroupSubtype(subType));

				gAsset.setGroupCount(reader.readShort());

				gAsset.setMaxEpisodeNumber((short) (reader.readShort() & 0x7fff));
			}
			// The next byte contains the following
			// RFU 4 bits
			// EPG Info bits len 4 bits
			final int epgInfoLength = reader.readByte() & 0x0f;
			// Read epg info bits and set it
			if (epgInfoLength > 0) {
				byte[] b = new byte[epgInfoLength];
				for (int k = 0; k < epgInfoLength; k++) {
					b[k] = reader.readByte();
				}
				asset.setEPGInfoBits(b);
			}
			// Read and set exhibition date and time
			asset.setExhibitionDateTime(reader.readInt());
			// Read the name length and name and set it
			int len = reader.readShort();
			if (len > 0) {
				byte[] strData = new byte[len];
				for (int k = 0; k < strData.length; k++) {
					strData[k] = reader.readByte();
				}
				asset.setName(new String(strData));
			}
			// Read the brand name length and brand name and set it
			len = (reader.readByte() & 0x7F);
			if (len > 0) {
				byte[] strData = new byte[len];
				for (int k = 0; k < strData.length; k++) {
					strData[k] = reader.readByte();
				}
				asset.setBrandName(new String(strData));
			}
			// Read the Rank and set rank text if rank is > 0
			final int rank = reader.readShort();
			asset.setRank(rank);
			if (rank > 0) {
				len = (reader.readByte() & 0x7F);
				if (len > 0) {
					byte[] strData = new byte[len];
					for (int k = 0; k < strData.length; k++) {
						strData[k] = reader.readByte();
					}
					asset.setRankText(new String(strData));
				}
			}
			// Read the episode title length and episode title and set it
			len = reader.readShort();// renjith changed to short
			if (len > 0) {
				byte[] strData = new byte[len];

				for (int k = 0; k < strData.length; k++) {
					strData[k] = reader.readByte();
				}
				asset.setEpisodeTitle(new String(strData));
			}
			// Read the series info length and series info and set it
			// len = (reader.readByte() & 0x1f);
			len = (reader.readByte() & 0x7f);
			if (len > 0) {
				byte[] strData = new byte[len];
				for (int k = 0; k < strData.length; k++) {
					strData[k] = reader.readByte();
				}
				asset.setSeriesInfo(new String(strData));
			}

			// Get length of private data
			final int priLen = reader.readByte();
			// if it is > 0 then read bytes and set private data to object.
			if (priLen > 0) {
				final byte b[] = new byte[priLen];
				reader.read(b);
				asset.setPrivateData(b);
			}
			elements.addElement(asset);
		}
	}

	// This method creates the asset object depending on the type.
	private static SingleAsset createAsset(int type) {
		SingleAsset asset = null;
		switch (type) {
		case OIGConstants.ASSET_TYPE_SINGLE:
			asset = new SingleAsset();
			break;
		case OIGConstants.ASSET_TYPE_COLLAPSED:
			asset = new CollapsedAsset();
			break;
		case OIGConstants.ASSET_TYPE_COLLECTION:
			asset = new CollectionAsset();
			break;
		case OIGConstants.ASSET_TYPE_GROUP:
			asset = new AssetGroup();
			break;
		default:
			break;
		}
		return asset;
	}

	/**
	 * Returns true if the response of the current request is complete else
	 * returns false. Normally if the response is not complete then you should
	 * send the same request again with the last asset as the locator.
	 * 
	 * @return response state
	 */
	public boolean isResponseComplete() {
		return responseComplete;
	}

	/**
	 * Casts another OIGResponseList to AssetList type. It should be ensured
	 * that the elements are of type SingleAsset or instances of derived classes
	 * of SingleAsset.
	 */
	public static AssetList toAsset(OIGResponseList list) {
		final AssetList assetList = new AssetList();
		assetList.elements = list.getElements();
		return assetList;
	}

	private static byte getGroupType(int val) {
		switch (val) {
		case OIGConstants.ASSET_GROUP_SERIES:
		case OIGConstants.ASSET_GROUP_PUSH:
		case OIGConstants.ASSET_GROUP_PULL:
		case OIGConstants.ASSET_GROUP_PUSH_VOD:
			return (byte) val;
		default:
			return -1;
		}
	}

	private static byte getType(int val) {
		switch (val) {
		case OIGConstants.ASSET_TYPE_SINGLE:
		case OIGConstants.ASSET_TYPE_COLLECTION:
		case OIGConstants.ASSET_TYPE_COLLAPSED:
		case OIGConstants.ASSET_TYPE_GROUP:
			return (byte) val;
		default:
			break;
		}

		return -1;
	}

	private static byte getGroupSubtype(int val) {
		switch (val) {
		case OIGConstants.ASSET_SUBGROUP_UNDEFINED:
		case OIGConstants.ASSET_SUBGROUP_SEQUENTIAL_CLOSED:
		case OIGConstants.ASSET_SUBGROUP_SEQUENTIAL_OPENED:
		case OIGConstants.ASSET_SUBGROUP_OPEN:
			return (byte) val;
		default:
			return -1;
		}
	}

	/**
	 * Returns the type of response.
	 */
	public int getType() {
		return OIGConstants.REQUEST_TYPE_ASSET_LIST;
	}
}
//[FEATURE_IP_OIG_CLIENT_END]//
