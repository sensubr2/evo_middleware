/* ***************************************************************************
 *  Copyright (c) 2005  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  NDS Core EPG Engine - Implementation
 *  Task/Module Name    :  com.nds.core.epg.user
 *  File Name           :  FavouriteServiceImpl.java
 *  Author              :  BaskarA
 *  Originated          :
 *
 ******************************************************************************
 *
 *  Last Modification  (Ref. PVCS for Modification History)
 *  -------------------------------------------------------
 *
 ******************************************************************************/

package com.nds.core.epg.user;

public class FavouriteServiceImpl {

	private int channelNum;

	private int userID;

	/**
	 * Default constructor which assigns ILLEGAL_SERVICE to the channel number
	 * and ILLEGAL_USER to the userID
	 */
	public FavouriteServiceImpl() {
		channelNum = FavouriteServiceListImpl.ILLEGAL_SERVICE;
		userID = UserManagerImpl.ILLEGAL_USER;
	}

	/**
	 * Parameterised constructor which is taking channel number and userID and
	 * assigns it to the object
	 * 
	 * @param channelNum
	 * @param userID
	 */
	public FavouriteServiceImpl(final int channelNum, final int userID) {
		this.channelNum = channelNum;
		this.userID = userID;
	}

	/**
	 * This is a copy constructor which takes a FavouriteServiceInfo and assigns
	 * those values to the object
	 * 
	 * @param favouriteServiceInfo
	 */
	public FavouriteServiceImpl(final FavouriteServiceImpl favouriteServiceInfo) {
		this.channelNum = favouriteServiceInfo.channelNum;
		this.userID = favouriteServiceInfo.userID;
	}

	/**
	 * Through this methos we can check the channel number and userID values are
	 * equal or not
	 * 
	 * @param favourtiteServiceInfo
	 * @return ok if both the objects are equal or not ok
	 */
	public boolean isEqualTo(final FavouriteServiceImpl favourtiteServiceInfo) {

		// Parameter Checking ignored as it used internally
		boolean found = false;
		
		found = (this.channelNum == favourtiteServiceInfo.channelNum) && (this.userID == favourtiteServiceInfo.userID);
		return found;
	}
	
	/**
	 * Through this methos we can check the channel number is equal or not
	 * 
	 * @param favourtiteServiceInfo
	 * @return ok if both the channel number are equal or not ok
	 */
	public boolean isEqaulChannelNum(final FavouriteServiceImpl favouriteServiceImpl) {
		boolean found = false;

		found = (this.channelNum == favouriteServiceImpl.channelNum);
		return found;
	}

	/**
	 * this method returns the channel number
	 * 
	 * @return
	 */
	public int getChannelNum() {
		return this.channelNum;
	}

	/**
	 * this method returns the userID
	 * 
	 * @return
	 */
	public int getUserID() {
		return this.userID;
	}

	/**
	 * this method sets the channel number
	 * 
	 * @param channelNum
	 */
	public void setChannelNum(final int channelNum) {
		this.channelNum = channelNum;
	}

	/**
	 * this method sets userID
	 * 
	 * @param userID
	 */
	public void setUserID(final int userID) {
		this.userID = userID;
	}

}
