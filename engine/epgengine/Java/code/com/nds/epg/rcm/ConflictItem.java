/* ******************************************************************************
 *           Copyright (c) 2013       : NDS - News Digital Systems              *
 *                                                                              *
 *            P R O P R I E T A R Y       C O N F I D E N T I A L               *
 ********************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.        *
 * without whose prior written permission its contents must not be published,   *
 * adapted or reproduced in any form or disclosed or issued to any third party. *
 ********************************************************************************
 *                                                                              *
 *  Project Name        :  VMEngine                                             *
 *  Task/Module Name    :  com.nds.epg.rcm                                      *
 *  File Name           :  ConflictItem.java                                    *
 *  Author              :  SHIV KEDIA                                           *
 *  Originated          :                                                       *
 *                                                                              *
 *  Description         :  Interface for various Conflict items.                *
 *                                                                              *
 ****************************************************************************** */

package com.nds.epg.rcm;

import com.nds.epg.appbase.Locator;
import com.nds.epg.si.event.IPEventLocator;
import com.nds.epg.si.service.DVBServiceLocator;
import com.nds.epg.xtvsi.XTVEventLocator;

/**
 * <p>
 * <code>ConflictItem</code> is an interface represents an item involved in
 * conflict. It could be a service to event item.<br>
 * <code>ConflictItem</code> is an interface provides methods to get the
 * Conflict item information.
 * </p>
 * 
 * @see <br>
 *      Relevant method and classes for reference: <br>
 *      {@link ResourceConflictManager#createConflictController(java.util.Hashtable)
 *      ) <br> {@link ConflictController#getConflictItemList(int)} <br>
 *      {@link ConflictSet#getConflictItemList()} <br> {@link ConflictItemList}
 */

public interface ConflictItem {
	/**
	 * Constant to indicate conflict job type is not known. <br>
	 * <p>
	 * <strong>Note:</strong> If application is going with legacy way of
	 * conflict listing [i.e. without conflict SET support] than only this
	 * conflict job type is applicable.<br>
	 * For all SET based implementation conflict job type does not holds good
	 * and it will be UNKNOWN.
	 * </p>
	 */
	public static final int CONFLICT_JOB_TYPE_UNKNOWN = 0;
	/**
	 * Related to item which initiated the conflict in the system.
	 * <p>
	 * <strong>Note:</strong> If application is going with legacy way of
	 * conflict listing [i.e. without conflict SET support] than only this
	 * conflict job type is applicable.</p>
	 */
	public static final int CONFLICT_JOB_TYPE_INITIATING = 1;
	/**
	 * This conflict job type is used for all conflict item which are monitored. <br>
	 * Note: Usually live jobs are monitored jobs.
	 * <p>
	 * <strong>Note:</strong> If application is going with legacy way of
	 * conflict listing [i.e. without conflict SET support] than only this
	 * conflict job type is applicable.</p>
	 */
	public static final int CONFLICT_JOB_TYPE_MONITORING = 2;
	/**
	 * This conflict job type is used for all conflict item which are monitored
	 * & dependent. <br>
	 * Note: Usually Live + Recording jobs are monitored jobs.
	 * <p>
	 * <strong>Note:</strong> If application is going with legacy way of
	 * conflict listing [i.e. without conflict SET support] than only this
	 * conflict job type is applicable.</p>
	 */
	public static final int CONFLICT_JOB_TYPE_MONITORING_DEPENDENT = 3;

	/**
	 * This conflict job type is used for all conflict item which are affected
	 * because of conflicts. <br>
	 * <strong>Note: </strong> Usually except initiator, all recording jobs are
	 * affecting jobs.
	 * <p>
	 * <strong>Note:</strong> If application is going with legacy way of
	 * conflict listing [i.e. without conflict SET support] than only this
	 * conflict job type is applicable.</p>
	 */
	public static final int CONFLICT_JOB_TYPE_AFFECTING = 4;

	/**
	 * Method to get the locator for item involved in conflict. It could be a
	 * service locator or an event locator. It will return null if unable to get
	 * the locator
	 * 
	 * @return locator : {@link com.nds.epg.appbase.Locator} object.<br>
	 * @see <br> {@link IPEventLocator} <br> {@link DVBServiceLocator} <br>
	 *      {@link XTVEventLocator}
	 */
	public Locator getLocator();

	/**
	 * Method to get the job type .Job type can be used to identify the items
	 * involved in conflict.
	 * <p>
	 * <strong>Note:</strong> If application is going with legacy way of
	 * conflict listing [i.e. without conflict SET support]than only this
	 * conflict job type is applicable.<br>
	 * For all SETs or suggestion based implementation conflict job type does
	 * not holds good and it will be {@link #CONFLICT_JOB_TYPE_UNKNOWN}.
	 * </p>
	 * 
	 * @return conflictItemTypeMask :Mask values from
	 *         {@link #CONFLICT_JOB_TYPE_INITIATING} <br>
	 *         {@link #CONFLICT_JOB_TYPE_MONITORING} <br>
	 *         {@link #CONFLICT_JOB_TYPE_MONITORING_DEPENDENT} <br>
	 *         {@link #CONFLICT_JOB_TYPE_AFFECTING}
	 */
	public int getJobType();

	/**
	 * Method to get the item type .Item type can be used to identify the items
	 * involved in conflict. <br>
	 * 
	 * @return conflictItemType : One of item type value from
	 *         {@link ConflictParam.ConflictItemType#LIVE} <br>
	 *         {@link ConflictParam.ConflictItemType#RECORD} <br>
	 *         {@link ConflictParam.ConflictItemType#REMIND} <br>
	 *         {@link ConflictParam.ConflictItemType#TIME_BASE_RECORDING} <br>
	 *         {@link ConflictParam.ConflictItemType#PROGRESSIVE_DOWNLOAD} <br>
	 *         {@link ConflictParam.ConflictItemType#TRANSCODE} <br>
	 *         {@link ConflictParam.ConflictItemType#QUOTA_TRANSFER}
	 */
	public int getItemType();
}
