/********************************************************************************
 *           Copyright (c) 2006       : NDS - News Digital Systems             	*
 *                                                                             	*
 *            P R O P R I E T A R Y       C O N F I D E N T I A L              	*
 ********************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.       	*
 * without whose prior written permission its contents must not be published,  	*
 * adapted or reproduced in any form or disclosed or issued to any third party.	*
 ********************************************************************************
 *                                                                              *
 *  Project Name        : EPG Engine                                            *
 *  Task/Module Name    : com.nds.epg.system                                    *
 *  File Name           : AMSLogData.java                                       *
 *  Author              : Praveen K                                             *
 *  Originated          :                                                       *
 *                                                                              *
 *  Description         : This class exposes the interface to set all the       *
 *                        data required for logging with AMSEngine.             *
 *                                                                              *
 ********************************************************************************/
//[FEATURE_AMS_START]//
package com.nds.epg.system;

public interface AMSLogData {

	/**
	 * This method gets the data type set at the time of the object creation.
	 * 
	 * @return Data type of the object which was set at the time of object
	 *         creation. It will be any of the {@link AMSDataType}
	 */
	public int getDataType();

	/**
	 * This method sets the Action type. This indicates for which action this
	 * logging to be done.
	 * 
	 * @param actionId
	 *            Type of action for the logging required . It can be any of the
	 *            action from {@link AMSActionId}
	 */
	public void setActionId(int actionId);

	/**
	 * This method gets the action Id for which was set with this object.
	 * 
	 * @return Action id. This will be any of {@link AMSActionId}
	 */
	public int getActionId();

	/**
	 * Method adds the given data to the private data byte array which is
	 * required to be logged with Middleware. Based on the given size of the
	 * data, the data will be added into byte array.
	 * 
	 * @param data
	 *            The data which needs to be added to the private data byte
	 *            array.
	 * 
	 * @param size
	 *            The size of the given data(in bytes).
	 * 
	 * @throws IllegalArgumentException
	 *             It throws exception if the given size is zero.
	 * 
	 */
	public void setPrivateData(int data, int size);
}
//[FEATURE_AMS_END]//
