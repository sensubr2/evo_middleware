/* **************************************************************************
 *  Copyright (c) 2013  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  RCM
 *  Task/Module Name    :  com.nds.epg.rcm
 *  File Name           :  ResourceConflictManager.java
 *  Author              :  SHIV KEDIA
 *  Originated          :  Manager class for all kind of conflict.
 ******************************************************************************/

package com.nds.epg.rcm;

import java.util.Hashtable;

import com.nds.core.epg.rcm.ResourceConflictManagerImpl;

/**
 * 
 * <code>ResourceConflictManager</code> is a singleton manager class to provide
 * single level operations on conflict management. <br>
 * The interface provides with registration and de-registration of system
 * conflict listeners with desired masks, which are used for listening the
 * dynamic [runtime] system generated conflict notifications.
 * <p>
 * <strong><B><I>Sample code for <br>
 * 1. To add a lister to get the system generated conflicts.<br>
 * 2. How to create conflict controller object for user driven
 * conflicts</I></B></strong>
 * 
 * <B>Code Snippet:</B>
 * 
 * <pre>
 * // Create the instance of resource conflict manager.
 * ResourceConflictManager instance = ResourceConflictManager.getInstance();
 * 
 * // &lt;strong&gt; A:: Use below step in order to register the conflict
 * // listener for system generate conflict notification.&lt;/strong&gt;&lt;br&gt;
 * // 1. Add a class which implements ConflictListener
 * class ConflctEventHandler implements ConflictListener {
 * 
 * 	// implement listener method
 * 	public void onConflictNotification(ConflictEvent event) {
 * 		// do action on tuner immediate conflict , if conflict exists.
 * 		if (event.getConflictTypeMask() == ConflictParam.ConflictType.TUNER_IMMEDIATE
 * 				&amp;&amp; event.getConflictNotificationType() == ConflictEvent.CONFLICT_NOTIFICATION_TYPE_CONFLICT_OPENED) {
 * 			Hashtable initiatorParams = event.getConflictInitiatorInfo();
 * 			ConflictController ctrl = new ResourceManager.getInstancs()
 * 					.createConflictController(initiatorParams);
 * 			// 3. Check the sample code under conflict controller to
 * 			// know how to get the conflict items list, test and resolve
 * 			// the
 * 			// conflict using conflict controller.
 * 			// 5. Invoke conflict controller dispose once its not
 * 			// required any more.
 * 			try {
 * 				ctrl.dispose();
 * 			} catch (ConflictException e) {
 * 				// handle exception
 * 				e.printStackTrace();
 * 			}
 * 		}
 * 	}
 * 
 * }
 * ConflctEventHandler handler = new ConflctEventHandler();
 * // 2. Register a listener object with desired conflict Mask.
 * instance.addConflictListener(ConflictParam.ConflictType.TUNER_IMMEDIATE
 * 		| ConflictParam.ConflictType.TUNER_PREDICTED, handler);
 * // 6. Use below steps to deregister listener at any time.
 * instance.removeConflictListener(ConflictParam.ConflictType.TUNER_IMMEDIATE,
 * 		handler);
 * </pre>
 * 
 * <pre>
 * // &lt;strong&gt; B:: Use below step in order to create the conflict
 * // controller for user driven conflict action and operations.
 * // 1. Create a hash table and pass the mandatory data for conflict
 * // initiator for which conflict actions has to perform.
 * // In below example conflict initiator is a DVB event which user wants
 * // to book for record,before booking how to check the conflicts.
 * Hashtable initiator = new Hashtable();
 * initiator.put(ConflictParamType.LOCATOR, dvbEventlocator);
 * initiator.put(ConflictParamType.CONFLICT_ITEM_TYPE, new Integer(
 * 		ConflictParam.ConflictItemType.RECORD));
 * initiator.put(ConflictParamType.TARGET_TYPE, new Integer(
 * 		PlannerParam.TargetType.LOCAL_PVR));
 * // 2. Create the controller instance by passing the above conflict
 * // initiator data.
 * ConflictController controller = instance.createConflictController(initiator);
 * // 3. Check the sample code under conflict controller class to know how
 * // to use it.
 * </pre>
 * 
 */
public abstract class ResourceConflictManager {
	/**
	 * Mask for excluding the guard time in {@link #isTunerAvailable(int, int)}
	 * operation.
	 */
	public static final int GUARD_TIME_MASK_NONE = 0X0000;
	/**
	 * Mask for including the start guard time in
	 * {@link #isTunerAvailable(int, int)} operation.
	 */
	public static final int START_GUARD_TIME_MASK = 0X0001;
	/**
	 * Mask for including the end guard time in
	 * {@link #isTunerAvailable(int, int)} operation.
	 */

	public static final int END_GUARD_TIME_MASK = 0X0002;

	/* Singleton instance of ResourceConflictManagerImpl */
	private static ResourceConflictManager instance = null;

	/* Default constructor */
	protected ResourceConflictManager() {
		/* Default constructor */
	}

	/**
	 * <code>ResourceConflictManager</code> class is a singleton, so do not
	 * allow access to constructor but do offer a <code>getInstance()</code>
	 * method.
	 * 
	 * <p>
	 * <code>ResourceConflictManager</code> is a singleton class which provides
	 * with registration and de-registration of conflict listeners
	 * </p>
	 * 
	 * @return the instance of <code>ResourceConflictManager</code>.
	 */
	public static ResourceConflictManager getInstance() {

		if (null == instance) {
			instance = new ResourceConflictManagerImpl();
		}
		return instance;
	}

	/**
	 * Method to add the conflict listener to receive any kind of conflict in
	 * the system. <br>
	 * This could be for tuner immediate conflict ,for disk conflict, for
	 * decoder conflicts and for recording conflict notification based on the
	 * input conflict type mask.
	 * 
	 * @param conflictNotificationMask
	 *            : Mask of conflict types from
	 *            {@link ConflictParam.ConflictType}.
	 * @param listener
	 *            : {@link ConflictListener}.
	 * @throws IllegalArgumentException
	 *             : If mask is invalid or listener object is null.
	 */
	public abstract void addConflictListener(int conflictTypeMask,
			ConflictListener listener);

	/**
	 * Method to remove the conflict listener when conflict notification are no
	 * more required.
	 * 
	 * @param conflictNotificationMask
	 *            : Mask of conflict type from
	 *            {@link ConflictParam.ConflictType}
	 * @param listener
	 *            : {@link ConflictListener}.
	 * @throws IllegalArgumentException
	 *             : If mask is invalid or listener object is null.
	 */
	public abstract void removeConflictListener(int conflictTypeMask,
			ConflictListener listener);

	/**
	 * Method to create the conflict conflict controller object.Application can
	 * use this method to check , list,test and resolve the conflicts in system.
	 * <p>
	 * Application will provide a hash table to create the conflict controller
	 * which contains all the information related to conflict initiator item.<br>
	 * Each hash table item will be a set of
	 * <code><ConflictParamType, Object></code> where {@link ConflictParamType}
	 * provides the constants for input parameters and {@link Object} provides
	 * the corresponding data.
	 * </p>
	 * 
	 * @param conflictInitiator
	 *            : Input data which contains the information about the content
	 *            against which conflict management has to performed.
	 *            {@link Hashtable}
	 * @throws IllegalArgumentException
	 *             If hash table parameter validation fails or mandatory
	 *             parameter not presents in hash table or null input object.
	 * 
	 * <br>
	 *             <strong>Note:</strong> All the action operation like
	 *             check,list,test and resolve conflict under conflict
	 *             controller object are asynchronous. <br>
	 *             Application shall register their listener with conflict
	 *             controller using
	 *             {@link ConflictController#registerConflictActionListener(ConflictActionListener)}
	 *             before performing any actions.<br>
	 *             It is <b>MANDATORY</b> to dispose the
	 *             {@link ConflictController} object using
	 *             {@link ConflictController#dispose()} once it is no more
	 *             needed. </p>
	 */
	public abstract ConflictController createConflictController(
			Hashtable conflictInitiator);

	/**
	 * Method returns TRUE if there is atleast one tuner available for a period
	 * of time deemed sufficient by the application. <br>
	 * <strong>Note:</strong> This Interface will check the tuner availability
	 * only on local target. <br>
	 * 
	 * @param seconds
	 *            :Estimated time for which tuner is required.
	 * @param guardTimeMask
	 *            : From {@link #GUARD_TIME_MASK_NONE},
	 *            {@link #START_GUARD_TIME_MASK} and
	 *            {@link #END_GUARD_TIME_MASK}
	 * @return : TRUE if tuner is available.<br>
	 *         FALSE if tuner is not available.
	 * @throws IllegalArgumentException
	 *             thrown if inputs are invalid.
	 */
	public abstract boolean isTunerAvailable(int seconds, int guardTimeMask);
}
