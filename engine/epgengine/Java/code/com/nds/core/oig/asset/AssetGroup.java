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
 *  File Name           :  AssetGroup.java       	                  	        *
 *  Author              :  SHIV K /Abhishek V       		                    *
 *  Originated         	:									                  	*
 *                                                                             	*
 *  Description         :  class to for OIG asset group						   	*
 *                                                                             	*
 ********************************************************************************/
//[FEATURE_IP_OIG_CLIENT_START]//
package com.nds.core.oig.asset;

import java.net.MalformedURLException;

import com.nds.core.oig.OIGClient;
import com.nds.core.oig.OIGException;
import com.nds.core.oig.RequestListener;

/**
 * This class represents the Group Asset that will have child assets.
 * 
 * 
 */
public final class AssetGroup extends CollectionAsset {
	// The unique group identifier of this group asset
	private int groupId;

	// Group type
	// 0 - undefined
	// 1 - series
	// 2 - push
	// 3 - pull
	// 4 - pushVOD
	private byte groupType;

	// Group subtype
	// 0 - undeifined
	// 1 - sequential closed
	// 2 - sequential open
	// 3 - open
	private byte groupSubType;

	// The group number of this group
	private int groupNum;

	// The maximum episode number of an asset immediately within this group.
	// If set to 0, this signals that this group asset has no immediate group
	// assets but may have child groups.
	private int maxEpisodeNum;

	AssetGroup() {
		/* Default constructor */
	}

	protected AssetGroup(SingleAsset sa) {
		super(sa);
	}

	protected AssetGroup(CollectionAsset ca) {
		super(ca);
	}

	/**
	 * Constructor Used to create object Internally. User should not create
	 * object using this constructor
	 */
	public AssetGroup(AssetGroup ga) {
		super(ga);
		this.groupId = ga.getID();
		this.groupNum = ga.getGroupCount();
		this.groupSubType = ga.getSubGroupType();
		this.groupType = ga.getType();
		this.maxEpisodeNum = ga.getMaxEpisodeNumber();
	}

	/**
	 * Returns the unique group identifier of this group asset.
	 * 
	 * @return group id
	 */
	public int getID() {
		return groupId;
	}

	/**
	 * Sets the unique group identifier of this group asset.
	 * 
	 * @param groupId
	 */
	void setID(int groupId) {
		this.groupId = groupId;
	}

	/**
	 * Returns the group number of this group
	 * 
	 * @return group number
	 */
	public int getGroupCount() {
		return groupNum;
	}

	/**
	 * Sets the group number of this group
	 * 
	 * @param groupNum
	 */
	void setGroupCount(int count) {
		this.groupNum = count;
	}

	/**
	 * Returns the Group sub-type.
	 * 
	 * @return group sub type
	 */
	public byte getSubGroupType() {
		return groupSubType;
	}

	/**
	 * Sets the Group sub-type
	 * 
	 * @param groupSubType
	 */
	void setSubGroupType(byte groupSubType) {
		this.groupSubType = groupSubType;
	}

	/**
	 * Returns the Asset group type.
	 * 
	 * @return group type
	 */
	public byte getType() {
		return groupType;
	}

	/**
	 * Sets the Asset group type.
	 * 
	 * @param groupType
	 */
	public void setType(byte groupType) {
		this.groupType = groupType;
	}

	/**
	 * Returns the group assets max episode number.
	 * 
	 * @return
	 */
	public int getMaxEpisodeNumber() {
		return maxEpisodeNum;
	}

	/**
	 * The maximum episode number of an asset immediately within this group. If
	 * set to zero, this signals that this group asset has no immediate group
	 * assets but may have child groups.
	 * 
	 * @param maxEpisodeNum
	 */
	void setMaxEpisodeNumber(int maxEpisodeNum) {
		this.maxEpisodeNum = maxEpisodeNum;
	}

	/**
	 * This method will send the group asset list request to OIGServer. The
	 * caller will be notified once the response/error is received from OIG
	 * Server. The response for this request should be retrieved from the passed
	 * parameter 'request'.
	 * 
	 * @param request *
	 * @exception MalformedURLException
	 *                If the URL string in server info object is of an protocol.
	 * @exception IllegalArgumentException
	 *                if server information is null or request or requestor
	 *                objects are null.
	 * @throws OIGException
	 *             An exception will be thrown if database is not initialized or
	 *             request type is invalid or send request to OIG server fails .
	 */
	public void requestChildAssets(AssetGroupListRequest request,
			RequestListener listener) throws OIGException,
			MalformedURLException {
		OIGClient.getInstance().sendRequest(request, listener);
	}
}
//[FEATURE_IP_OIG_CLIENT_END]//
