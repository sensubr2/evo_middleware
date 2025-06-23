/****************************************************************************
 *  Copyright (c) 2014  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  NDS Core EPG Engine
 *  Task/Module Name    :  com.nds.epg.ppm
 *  File Name           :  PlannerResponseExtraData.java
 *  Author              :  Ashwin N
 *  Originated          :
 *
 ******************************************************************************/
package com.nds.epg.ppm;

import java.util.Enumeration;

import com.nds.epg.appbase.Locator;

/**
 * Interface <code>PlannerResponseExtraData</code> will contain the extra data
 * corresponding to the planner response.<br>
 * 
 * This interface provides the methods to get the response which is in the form
 * of key and value pair.
 */

public interface PlannerResponseExtraData {

	/**
	 * To indicate Destination Locator{@link com.nds.epg.appbase.Locator} .<br>
	 * 
	 * Destination locator will be given for the booking request is successful
	 * and it will be XTVEventLocator in case of single event booking, and Group
	 * Locator in case of series or recurrence TBR. If locator is not available,
	 * null will be returned.<br>
	 * 
	 * {@link PlannerResponseExtraData#getValue(PlannerResponseExtraData.DESTINATION_LOCATOR)}
	 * will return {@link com.nds.epg.appbase.Locator} object for booking
	 * request.
	 */
	public static final int DESTINATION_LOCATOR = 1;

	/**
	 * To indicate Conflict mask
	 * {@link com.nds.epg.rcm.ConflictParam.ConflictType}.<br>
	 * 
	 * Conflict Mask will be given in case of conflict during booking.
	 * Application has to create a {@link com.nds.epg.rcm.ConflictController}
	 * and can call
	 * {@link com.nds.epg.rcm.ConflictController#getConflictItemList(int)} by
	 * passing this conflict mask to get the conflict list. This Data is
	 * available only when request status is
	 * {@link PlannerRequestStatus#RESOURCE_CONFLICT}.<br>
	 * 
	 * {@link PlannerResponseExtraData#getValue(PlannerResponseExtraData.CONFLICT_MASK)}
	 * will return {@link Integer} object for booking request.
	 */
	public static final int CONFLICT_MASK = 2;

	/**
	 * To indicate Array of Disk space objects
	 * {@link com.nds.epg.system.DiskSpace} in response data.<br>
	 * 
	 * Disk Space will be given for the request type
	 * {@link PlannerRequestType#FETCH} of
	 * {@link PlannerParam.FetchDataType#DISK_SPACE}.<br>
	 * 
	 * {@link PlannerResponseExtraData#getValue(PlannerResponseExtraData.DISK_SPACE)}
	 * will return {@link com.nds.epg.system.DiskSpace[]} array object for FETCH
	 * request.
	 */
	public static final int DISK_SPACE = 3;
	
	/**
	 * To indicate Array of Disk duration objects
	 * {@link com.nds.epg.system.DiskDuration} in response data.<br>
	 * 
	 * Disk Space will be given for the request type
	 * {@link PlannerRequestType#FETCH} of
	 * {@link PlannerParam.FetchDataType#DISK_DURARTION}.<br>
	 * 
	 * {@link PlannerResponseExtraData#getValue(PlannerResponseExtraData.DISK_SPACE_DURATION)}
	 * will return {@link com.nds.epg.system.DiskSpace[]} array object for FETCH
	 * request.
	 */
	public static final int DISK_DURATION = 4;

	/**
	 * Method to get the response keys once request is success.<br>
	 * 
	 * Application has to get the key Enumeration and can call
	 * {@link PlannerResponseExtraData#getValue(int)} by passing these keys one
	 * by one to get actual data. Enumeration could be empty if there is no
	 * extra response data for the requests.<br>
	 * 
	 * If there is no extra data then application gets empty enumeration.
	 * 
	 * Possible keys could be,
	 * {@link PlannerResponseExtraData#DESTINATION_LOCATOR}
	 * {@link PlannerResponseExtraData#CONFLICT_MASK}
	 * {@link PlannerResponseExtraData#DISK_SPACE}
	 * 
	 * @return {@link Enumeration}.
	 */
	public Enumeration getKeys();

	/**
	 * Method to get the response data once request is success.<br>
	 * 
	 * By getting the response data keys from
	 * {@link PlannerResponseExtraData#getKeys()}, Application can call this
	 * method to get the response data one by one.<br>
	 * 
	 * Based on the input key application has to type cast to corresponding
	 * objects.<br>
	 * If undefined key is passed then 'null' object will be returned.<br>
	 * 
	 * Possible keys and returns are: <br>
	 * {@link PlannerResponseExtraData#DESTINATION_LOCATOR} -
	 * {@link com.nds.epg.appbase.Locator}<br>
	 * {@link PlannerResponseExtraData#CONFLICT_MASK} - {@link Integer}<br>
	 * {@link PlannerResponseExtraData#DISK_SPACE} -
	 * {@link com.nds.epg.system.DiskSpace[]}<br>
	 * 
	 * @return {@link Object}.
	 */
	public Object getValue(int type);

	/**
	 * @deprecated
	 * 
	 *             Method to get the conflict mask, in case of conflict during
	 *             booking. Application has to create a
	 *             {@link com.nds.epg.rcm.ConflictController} and can call
	 *             {@link com.nds.epg.rcm.ConflictController#getConflictItemList(int)}
	 *             by passing this conflict mask to get the conflict list. This
	 *             API is applicable only when request status is
	 *             {@link PlannerRequestStatus#RESOURCE_CONFLICT}
	 * 
	 *             By default the API returns NONE
	 * 
	 * @return {@link com.nds.epg.rcm.ConflictParam.ConflictType}.
	 */
	public int getConflictMask();

	/**
	 * @deprecated
	 * 
	 *             Method to get the destination locator once the booking is
	 *             successful. Destination locator will be XTVEventLocator in
	 *             case of local single event booking, and Group Locator in case
	 *             of series or recurrence TBR. If locator is not available,
	 *             null will be returned
	 * 
	 * 
	 * @return {@link Locator} Destination locator
	 */
	public Locator getDestinationLocator();
}