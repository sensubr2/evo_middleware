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
 *  File Name           :  AssetLocator.java 				      	            *
 *  Author              :  SHIV K /Abhishek V       		                    *
 *  Originated         	:									                  	*
 *                                                                             	*
 *  Description         :  class to create the locator for an asset.		   	*
 *                                                                             	*
 ********************************************************************************/
//[FEATURE_IP_OIG_CLIENT_START]//
package com.nds.core.oig.asset;

/**
 * 
 * This class holds the locator information that will be set while fetching the
 * assets from OIG Server.This class is under review and subject to change in
 * near future.
 * 
 * @see com.nds.core.oig.asset.AssetListRequest
 */

public final class AssetLocator {
	private boolean primaryAssetsFlag;

	private String assetName;

	private String brandName;

	private int rank;

	private int primaryProgrammeId;

	private int secondaryProgrammeId;

	/**
	 * Constructs the default asset locator data object. Default value of
	 * primary assets flag is true.
	 * 
	 */
	public AssetLocator() {
		primaryAssetsFlag = true;
	}

	/**
	 * Returns locator asset brand name
	 * 
	 * @return locator asset brand name
	 */
	public String getBrandName() {
		return brandName;
	}

	/**
	 * Sets locator asset brand name. Required only if the request if for
	 * primary assets (ie primary assets flag is true).
	 * 
	 * @param assetBrandName
	 */
	public void setBrandName(String assetBrandName) {
		this.brandName = assetBrandName;
	}

	/**
	 * Returns locator asset name.
	 * 
	 * @return locator asset name
	 */
	public String getAssetName() {
		return assetName;
	}

	/**
	 * Sets locator asset name. Required only if the request if for primary
	 * assets (ie primary assets flag is true).
	 * 
	 * @param assetName
	 */
	public void setAssetName(String assetName) {
		this.assetName = assetName;
	}

	/**
	 * Returns the primary assets flag.
	 * 
	 * @return true if flag is set else false
	 */
	public boolean isPrimaryFlag() {
		return primaryAssetsFlag;
	}

	/**
	 * Sets the primary assets flag.
	 * 
	 * <pre>
	 *            false - return assets within the collapsed/collection/group asset
	 *            provided by the primary programme id up to the last in the
	 *            collapsed/collection/group list or the count in the request
	 *                                 
	 *            true - returns the primary assets – single assets, first asset of a
	 *            collapsed, collection asset, group asset..
	 *                                 
	 *            Not used if sort_order_type is SortORder.RANK
	 * </pre>
	 * 
	 * Default is true.
	 * 
	 * @param primaryAssetsFlag
	 */
	public void setPrimaryFlag(boolean primaryAssetsFlag) {
		this.primaryAssetsFlag = primaryAssetsFlag;
	}

	/**
	 * Returns the primary locator id.
	 * 
	 * @return primary locator id.
	 */
	public int getPrimaryProgrammeID() {
		return primaryProgrammeId;
	}

	/**
	 * Sets primary locator programme id. This will be used to provide fast
	 * indexing, rather than asset and branding name. If locator programme_id
	 * does not exist, then asset and branding names will be used to locate a
	 * seed.
	 * <p>
	 * If the request is for assets under a Catalogue or Classification then
	 * this is the id of the last asset in last response
	 * <p>
	 * If the request is for assets under group/collection/collapsed asset then
	 * this is the id of the group/collection/collapsed asset.
	 * 
	 * @param primaryProgrammeId
	 */
	public void setPrimaryProgrammeID(int primaryProgrammeId) {
		this.primaryProgrammeId = primaryProgrammeId;
	}

	/**
	 * Returns locator asset rank.
	 * 
	 * @return locator asset rank.
	 */
	public int getRank() {
		return rank;
	}

	/**
	 * Sets locator asset rank. This is required if the sort order is
	 * SortOrder.RANK.
	 * 
	 * @param rank
	 */
	public void setRank(int rank) {
		this.rank = rank;
	}

	/**
	 * Returns the secondary programme id.
	 * 
	 * @return secondary programme id.
	 */
	public int getSecondaryProgrammeID() {
		return secondaryProgrammeId;
	}

	/**
	 * Sets secondary programme id. This will be used only if the request is for
	 * getting assets under group/collection/collapsed asset. For the first
	 * request this should be set to 0. For further requests this should be the
	 * id of last asset of last response.
	 * 
	 * @param secondaryProgrammeId
	 */
	public void setSecondaryProgrammeID(int secondaryProgrammeId) {
		this.secondaryProgrammeId = secondaryProgrammeId;
	}

}
//[FEATURE_IP_OIG_CLIENT_END]//
