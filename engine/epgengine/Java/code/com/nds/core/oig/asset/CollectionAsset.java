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
 *  File Name           :  CollectionAsset.java		 					      	*
 *  Author              :  SHIV K /Abhishek V       		                    *
 *  Originated         	:									                  	*
 *                                                                             	*
 *  Description         :  class to represent CollectionAsset				   	*
 *                                                                             	*
 ********************************************************************************/
//[FEATURE_IP_OIG_CLIENT_START]//
package com.nds.core.oig.asset;

/**
 * This class represents collection asset.
 */
public class CollectionAsset extends SingleAsset {

	// The following indicates whether children of Collapsed/Collection/Group
	// assets will have any of this property
	private boolean isChildHasMedia;

	private boolean isChildIPPV;

	private boolean isChildOPPV;

	private boolean isChildFree;

	// flag indicating whether child is subscribable -- Renjitha
	private boolean isChildSubscribable;

	/**
	 * Constructor Used to create object Internally. User should not create
	 * object using this constructor
	 */
	CollectionAsset() {
		/* Default constructor */
	}

	CollectionAsset(SingleAsset asset) {
		super(asset);
	}

	/**
	 * Constructor which is supposed to be called by the immediate subclass.
	 * 
	 * @param ga
	 *            the object of immediate subclass.
	 */
	CollectionAsset(CollectionAsset ca) {
		super(ca);
		this.isChildFree = ca.isChildFree();
		this.isChildHasMedia = ca.isChildHasMedia();
		this.isChildIPPV = ca.isChildIPPV();
		this.isChildOPPV = ca.isChildOPPV();

	}

	/**
	 * Returns true if any of the assets within this collapse, collection or
	 * group has a free offer i.e. has no associated CA else false
	 * 
	 * @return any child asset is free or not
	 */
	public boolean isChildFree() {
		return isChildFree;
	}

	/**
	 * Sets the flag to indicate if any of the assets within this collapse,
	 * collection or group has a free offer i.e. has no associated CA.
	 * 
	 * @param childFree
	 */
	void setChildFree(boolean childFree) {
		this.isChildFree = childFree;
	}

	/**
	 * Returns true if any child asset within collapse, collection, or group
	 * asset has a trailer else false.
	 * 
	 * @return child media flag
	 */
	public boolean isChildHasMedia() {
		return isChildHasMedia;
	}

	/**
	 * Sets the flag that indicates whether any of the assets within this
	 * collapse, collection, or group has a trailer.
	 * 
	 * @param childHasMedia
	 */
	void setChildHasMedia(boolean childHasMedia) {
		this.isChildHasMedia = childHasMedia;
	}

	/**
	 * Returns true if any child asset within collapse, collection, or group
	 * asset is purchasable through IPPV else false.
	 * 
	 * @return child ippv flag
	 */
	public boolean isChildIPPV() {
		return isChildIPPV;
	}

	/**
	 * Sets the flag to indicate if any of the assets within this collapse,
	 * collection, or group is purchasable through IPPV.
	 * 
	 * @param childIPPV
	 */
	void setChildIPPV(boolean childIPPV) {
		this.isChildIPPV = childIPPV;
	}

	/**
	 * Returns true if any child asset within collapse, collection, or group
	 * asset is purchasable through OPPV else false.
	 * 
	 * @return
	 */
	public boolean isChildOPPV() {
		return isChildOPPV;
	}

	/**
	 * Sets the flag to indicate if any of the assets within this collapse,
	 * collection, or group is purchasable through OPPV.
	 * 
	 * @param childOPPV
	 */
	void setChildOPPV(boolean childOPPV) {
		this.isChildOPPV = childOPPV;
	}

	/**
	 * @return Returns the isChildSubscribable.
	 */
	public boolean isChildSubscribable() {
		return isChildSubscribable;
	}

	/**
	 * @param isChildSubscribable
	 *            The isChildSubscribable to set.
	 */
	void setChildSubscribable(boolean isChildSubscribable) {
		this.isChildSubscribable = isChildSubscribable;
	}

}
//[FEATURE_IP_OIG_CLIENT_END]//
