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
 *  File Name           :  ConflictController.java
 *  Author              :  SHIV KEDIA
 *  Originated          :  Controller class for all kind of conflict actions/operations.
 ******************************************************************************/

package com.nds.epg.rcm;

import java.util.Hashtable;

/**
 * 
 * <code>ConflictController</code> is a controller class which represent an
 * instance where all conflict action can be performed over a desired conflict
 * initiator.
 * <p>
 * Since all the conflict action in <code>ConflictController</code> are
 * asynchronous so it has methods for registration and de-registration of
 * conflict action listener before any conflict action.
 * </p>
 * <p>
 * Application shall create the {@link ConflictController} object for all user
 * triggered conflict operation using
 * {@link ResourceConflictManager#createConflictController(Hashtable)}. <br>
 * Application shall use {@link ConflictController} given during
 * {@link ConflictEvent#getConflictController()} for all system generated
 * conflicts.
 * </p>
 * <p>
 * 1. Application can create the ConflictController instance using
 * {@link ResourceConflictManager#createConflictController(Hashtable)} where
 * desired conflict initiator information is passed in hash table .
 * </p>
 * <p>
 * 2. Application will get the ConflictController instance during all system
 * generated conflict using {@link ConflictEvent#getConflictController()} where
 * application shall register the action listener and shall perform the conflict
 * actions.
 * </p>
 * 3. Application shall use the {@link #getConflictInitiatorInfo()} to get the
 * conflict initiator information like locator , item type etc. </p>
 * 
 * <strong><B><I>Sample code for <br>
 * 1. To add a conflict action lister to check, get , test and resolve the
 * conflicts .<br>
 * 2. How to use conflict actions and their respective callback action
 * events.</I></B></strong> <br>
 * 
 * <B>Code Snippet:</B> <br>
 * 
 * <pre>
 * // Pls check the sample code under ResourceConflictManager to know how
 * // to get conflict controller.&lt;br&gt;
 * // Add the action listener in conflict controller before doing any
 * // Operation on it.
 * // Below handler class implement the action listener and handle all the
 * // respective actions response.
 * class ConflctActionHandler implements ConflictActionListener {
 * 
 * 	&#064;Override
 * 	public void onConflictActionNotification(ConflictActionEvent actionEvent) {
 * 		// Event type CONFLICT_CHECK_ACTION_EVENT_TYPE indicate its a
 * 		// results of conflict check operations.
 * 		if (actionEvent.getEventType() == ConflictActionEvent.CONFLICT_CHECK_ACTION_EVENT_TYPE) {
 * 			// Type cast the action event to conflict check action event
 * 			ConflictCheckActionEvent checkAction = (ConflictCheckActionEvent) actionEvent;
 * 			// Get the status of conflict check on each target
 * 			ConflictStatus[] events = checkAction.getConflictStatus();
 * 			// parse each target and check the status
 * 			for (int i = 0; i &lt; events.length; i++) {
 * 				ConflictStatus status = events[i];
 * 				if (status.getConflictMask() == ConflictParam.ConflictType.TUNER_IMMEDIATE
 * 						&amp;&amp; status.getTargetType() == PlannerParam.TargetType.LOCAL_PVR) {
 * 					// There is tuner immediate conflict on local target
 * 				}
 * 			}
 * 
 * 		}
 * 		if (actionEvent.getEventType() == ConflictActionEvent.CONFLICT_ITEM_RETRIEVAL_ACTION_EVENT_TYPE) {
 * 			// Type cast the action event to conflict item retrieval
 * 			// action event
 * 			ConflictItemsRetrievalActionEvent itemsAction = (ConflictItemsRetrievalActionEvent) actionEvent;
 * 			// Get the conflict item list and display to user.
 * 			ConflictItemList list = itemsAction.getConflictItemList();
 * 
 * 		}
 * 		if (actionEvent.getEventType() == ConflictActionEvent.CONFLICT_SET_RETRIEVAL_ACTION_EVENT_TYPE) {
 * 			// Type cast the action event to conflict set retrieval
 * 			// action event
 * 			ConflictSetsRetrievalActionEvent setAction = (ConflictSetsRetrievalActionEvent) actionEvent;
 * 			// Get the conflict sets
 * 			ConflictSet[] sets = setAction.getConflictSets();
 * 			// Get the list of conflict items under each set and
 * 			// display to user.
 * 			for (int i = 0; i &lt; sets.length; i++) {
 * 				ConflictSet set = sets[i];
 * 				ConflictItemList list = set.getConflictItemList();
 * 			}
 * 		}
 * 		if (actionEvent.getEventType() == ConflictActionEvent.CONFLICT_RESOLUTION_ACTION_EVENT_TYPE) {
 * 
 * 			// Type cast the action event to conflict resolution action
 * 			// event
 * 			ConflictResolutionActionEvent resAction = (ConflictResolutionActionEvent) actionEvent;
 * 			if (resAction.getConflictResolutionStatus() == ConflictResolutionActionEvent.CONFLICT_RESOLUTION_STATUS_ALREADY_RESOLVED) {
 * 				// CONFLIC IS RESOLVED.DISPOSE THE CONTROLLER.
 * 				// controller.dispose();
 * 
 * 			}
 * 		}
 * 	}
 * }
 * // Associate a lister with conflict controller before any action.
 * controller.registerConflictActionListener(new ConflctActionHandler());
 * // UseCase 1 . Check the conflict using conflict controller
 * 
 * try {
 * 	controller.checkConflict();
 * 
 * 	// Wait for call back with event type
 * 	// CONFLICT_CHECK_ACTION_EVENT_TYPE in ConflctActionHandler on
 * 	// successful
 * 	// operation.
 * } catch (ConflictException e) {
 * 	// handle exception
 * 	e.printStackTrace();
 * }
 * // UseCase 2. Get the conflict item list by using conflict controller
 * 
 * try {
 * 	controller.getConflictItemList(ConflictParam.ConflictType.TUNER_IMMEDIATE);
 * 	// Wait for call back with event type
 * 	// CONFLICT_ITEM_RETRIEVAL_ACTION_EVENT_TYPE in ConflctActionHandler
 * 	// on successful
 * 	// operation.
 * } catch (ConflictException e) {
 * 	// handle exception
 * 	e.printStackTrace();
 * }
 * 
 * // UseCase 3. Get the resolve the conflicts by passing the user selected
 * // conflict items.
 * 
 * try {
 * 	controller.resolveConflict(ConflictParam.ConflictType.TUNER_IMMEDIATE,
 * 			conflictItems);
 * 	// Wait for call back with event type
 * 	// CONFLICT_ITEM_RETRIEVAL_ACTION_EVENT_TYPE in ConflctActionHandler
 * 	// on successful
 * 	// operation.
 * } catch (ConflictException e) {
 * 	// handle exception
 * 	e.printStackTrace();
 * }
 * </pre>
 */
public interface ConflictController {

	/**
	 * Method to get the conflict initiator info.
	 * 
	 * @return data : A {@link Hashtable} object which has a key value pair
	 *         where each hash table item is a set of
	 *         <code><ConflictParamType, Object></code> where
	 *         {@link ConflictParamType} provides the constants for parameters
	 *         and {@link Object} provides the corresponding data.
	 * @see {@link ConflictParamType} <br> {@link ConflictParam} <br>
	 *      {@link ResourceConflictManager#createConflictController(Hashtable)}
	 */

	public Hashtable getConflictInitiatorInfo();

	/**
	 * Method to register the conflict action listener to receive the results of
	 * action operations like check,list,test and resolve conflicts performed on
	 * {@link ConflictController} object. <br>
	 * 
	 * @param listener
	 *            : {@link ConflictListener} object.
	 * @throws IllegalArgumentException
	 *             : If listener object is null.
	 *             <p>
	 *             Note: <br>
	 *             1. Registering a lister is mandatory operation before
	 *             performing below asynchronous operation.<br>
	 *             a. {@link #checkConflict()} <br>
	 *             b. {@link #getConflictItemList(int)} <br>
	 *             c. {@link #getConflictSets(int)} <br>
	 *             d. {@link #testConflictResolution(int, ConflictItem[])} <br>
	 *             e. {@link #resolveConflict(int, ConflictItem[])} <br>
	 *             f. {@link #resolveConflict(int, ConflictSet)} <br>
	 *             2. Second time calling of this api will result into replacing
	 *             the previously passed listener object.<br>
	 *             </p>
	 * @throws ConflictException
	 *             : If system is unable to accept the registration because of
	 *             application already created maximum number of controllers, so
	 *             system unable to perform asynchronous requests on this
	 *             controller.
	 *             <P>
	 *             Note: Listener overridden allowed at any time on a controller
	 *             object, but application will get the responses on the latest
	 *             registered.
	 * 
	 */
	public void registerConflictActionListener(ConflictActionListener listener)
			throws ConflictException;

	/**
	 * Method to remove the conflict action listener when conflict operation
	 * notification are no more required.
	 * 
	 * @param listener
	 *            : {@link ConflictActionListener} object.
	 * @throws IllegalArgumentException
	 *             : if listener object is null.
	 */
	public void deRegisterConflictActionListener(ConflictActionListener listener);

	/**
	 * Method can be used to check the conflict in the system.<br>
	 * Conflict can be checked on local,network and home network system, based
	 * on target specified in {@link Hashtable} object during
	 * {@link ResourceConflictManager#createConflictController(Hashtable)}.<br>
	 * Application shall use this method to check different kind of resource
	 * conflicts during booking,live tuning etc. operation.Application shall
	 * pass all the conflict initiator information like content locator for
	 * which conflict has to checked, target information which indicate where
	 * conflict has to check ,conflict item type which indicate item type of
	 * conflict which needs to be check etc. in {@link Hashtable} object during
	 * {@link ResourceConflictManager#createConflictController(Hashtable)}.<br>
	 * 
	 * @return requestTag : Unique tag (int) for each action on controller which
	 *         can be used to differentiate multiple response events for same
	 *         action type {@link ConflictActionEvent}.
	 * @throws ConflictException
	 *             : If system is unable to perform the check operation.
	 * @throws IllegalArgumentException
	 *             : If {@link ConflictActionListener} object is not registered
	 *             before invocation of this method.
	 * 
	 * @see <p>
	 *      <strong>Note:</strong> This method is an asynchronous method where
	 *      conflict check status is being notified using
	 *      {@link ConflictActionListener} with {@link ConflictCheckActionEvent}
	 *      .<br>
	 *      After invoking the check operation and before receiving the response
	 *      if application is interested to discard the check operation along
	 *      with controller object than application shall use
	 *      {@link ConflictController#dispose()} .
	 *      </p>
	 */
	public int checkConflict() throws ConflictException;

	/**
	 * Method can be used to get the conflicts sets for the given conflict
	 * initiator.The conflict set are group of conflict items suggested by
	 * system to resolve the conflict. Application shall use one of the conflict
	 * set to resolve the conflict.Conflict Sets are also known as Suggestions.
	 * 
	 * @param conflictTypeMask
	 *            : Conflict type which needs to be consider during set
	 *            formation.Expected value are mask of
	 *            {@link ConflictParam.ConflictType} .
	 * @return requestTag : unique tag (int) for each action on controller which
	 *         can be used to differentiate multiple response events for same
	 *         action type {@link ConflictActionEvent}.
	 * @throws ConflictException
	 *             : If system is unable to perform the sets query operation.
	 * @throws IllegalArgumentException
	 *             : If input parameter is invalid or
	 *             {@link ConflictActionListener} object is not registered
	 *             before invocation of this method.
	 * 
	 * @see <p>
	 *      <strong>Note:</strong> This method is an asynchronous method where
	 *      conflict sets query status is being notified using
	 *      {ConflictActionListener} with
	 *      {@link ConflictSetsRetrievalActionEvent} .<br>
	 *      After invoking the set retrieval operation and before receiving the
	 *      response if application is interested to discard the set retrieval
	 *      operation results along with controller object than application
	 *      shall use {@link ConflictController#dispose()} .
	 *      </p>
	 */
	public int getConflictSets(int conflictTypeMask) throws ConflictException;

	/**
	 * Method can be used to get the list of conflict items for given conflict
	 * initiator. These conflict item shall be presented to user and shall be
	 * resolved by user. <br>
	 * <strong>Note : </strong>This API is to support the legacy UI's which does
	 * not have Conflict sets or conflict suggestion based support for conflict
	 * resolution.
	 * 
	 * @param conflictTypeMask
	 *            : Conflict type which needs to be consider during conflict
	 *            item list formation.Expected value are mask of
	 *            {@link ConflictParam.ConflictType} .
	 * @return requestTag : Unique integer tag for each action on controller
	 *         which can be used to differentiate multiple response events for
	 *         same action type {@link ConflictActionEvent}.
	 * @throws ConflictException
	 *             : If system is unable to perform the conflict item list query
	 *             operation.
	 * @throws IllegalArgumentException
	 *             : If input parameter is invalid or
	 *             {@link ConflictActionListener} object is not registered
	 *             before invocation of this method.
	 * 
	 * @see <p>
	 *      <strong>Note:</strong> This method is an asynchronous method where
	 *      conflict items query status is being notified using
	 *      {@link ConflictActionListener} with
	 *      {@link ConflictItemsRetrievalActionEvent} .<br>
	 *      After invoking the item retrieval operation and before receiving the
	 *      response if application is interested to discard the item retrieval
	 *      operation results along with controller object than application
	 *      shall use {@link ConflictController#dispose()} .
	 *      </p>
	 */

	public int getConflictItemList(int conflictTypeMask)
			throws ConflictException;

	/**
	 * Method can be used to resolve the conflict by passing the conflict set
	 * which was queried for given conflict initiator. Application shall invoke
	 * this method once they have queried the conflict sets [using
	 * {@link #getConflictSets(int)}] and user has selected one of the conflict
	 * SET to resolve the conflict.
	 * 
	 * @param conflictType
	 *            : Conflict type which needs to be consider during conflict
	 *            resolution.Expected value is one from
	 *            {@link ConflictParam.ConflictType} .<b>Note:</b> Mask is not
	 *            supported as of now in resolution.
	 * @param set
	 *            : {@link ConflictSet} object which is selected from user for
	 *            resolution.
	 * @return requestTag : Unique integer tag for each action on controller
	 *         which can be used to differentiate multiple response events for
	 *         same action type {@link ConflictActionEvent}.
	 * @throws ConflictException
	 *             : If system is unable to perform the conflict resolution
	 *             operation.
	 * @throws IllegalArgumentException
	 *             : If input parameter is invalid/null or
	 *             {@link ConflictActionListener} object is not registered
	 *             before invocation of this method.
	 * 
	 * @see <p>
	 *      <strong>Note:</strong> This method is an asynchronous method where
	 *      conflict resolution status is being notified using
	 *      {@link ConflictActionListener} with
	 *      {@link ConflictResolutionActionEvent} . <br>
	 *      After invoking the resolution operation and before receiving the
	 *      response if application is interested to discard the resolution
	 *      operation results along with controller object than application
	 *      shall use {@link ConflictController#dispose()} .
	 *      </p>
	 */
	public int resolveConflict(int conflictType, ConflictSet set)
			throws ConflictException;

	/**
	 * Method can be used to resolve the conflict by passing the conflict items
	 * which were queried for given conflict initiator. Application shall invoke
	 * this method once they have queried the conflict items [using
	 * {@link #getConflictItemList(int)}] and user has selected conflict items
	 * for the resolution. <br>
	 * Note : This API is to support the legacy UI's which does not have
	 * conflict sets or conflict suggestion based support for conflict
	 * resolution.It is advisable to application to test the conflict resolution
	 * using {@link #testConflictResolution(int, ConflictItem[])} before
	 * Invoking {@link #resolveConflict(int, ConflictItem[])} .
	 * 
	 * @param conflictType
	 *            : Conflict type which needs to be consider during conflict
	 *            resolution.Expected value is one from
	 *            {@link ConflictParam.ConflictType} .<b>Note:</b> Mask is not
	 *            supported as of now in resolution.
	 * @param conflictItems
	 *            : {@link ConflictItem} objects which are selected from user
	 *            for resolution.
	 * @return requestTag : Unique integer tag for each action on controller
	 *         which can be used to differentiate multiple response events for
	 *         same action type {@link ConflictActionEvent}.
	 * @throws ConflictException
	 *             : If system is unable to perform the conflict resolution
	 *             operation.
	 * @throws IllegalArgumentException
	 *             : If input parameter is invalid/null or
	 *             {@link ConflictActionListener} object is not registered
	 *             before invocation of this method.
	 * 
	 * @see <p>
	 *      <strong>Note:</strong> This method is an asynchronous method where
	 *      conflict resolution status is being notified using {
	 *      {@link ConflictActionListener} with
	 *      {@link ConflictResolutionActionEvent} . <br>
	 *      After invoking the resolution operation and before receiving the
	 *      response if application is interested to discard the resolution
	 *      operation results along with controller object than application
	 *      shall use {@link ConflictController#dispose()} .
	 *      </p>
	 */
	public int resolveConflict(int conflictType, ConflictItem[] conflictItems)
			throws ConflictException;

	/**
	 * Method can be used to test the conflict resolution before the actual
	 * resolution . Application shall invoke this method once they have queried
	 * the conflict items [using {@link #getConflictItemList(int)}] and user has
	 * selected conflict items to test the resolution. <br>
	 * <strong>Note : </strong>This API is to support the legacy UI's which does
	 * not have conflict sets or conflict suggestion based support for conflict
	 * resolution.It is advisable for application to invoke the resolution
	 * method after test status is successful. The conflict resolution can be
	 * done using {@link #resolveConflict(int, ConflictItem[])} once
	 * {@link #testConflictResolution(int, ConflictItem[])} result is
	 * successful.
	 * 
	 * @param conflictType
	 *            : Conflict type which needs to be consider during conflict
	 *            test resolution.Expected value is one from
	 *            {@link ConflictParam.ConflictType} .<b>Note:</b> Mask is not
	 *            supported as of now in resolution.
	 * @param conflictItems
	 *            : {@link ConflictItem} objects which are selected from user
	 *            for test resolution.
	 * @return requestTag : Unique integer tag for each action on controller
	 *         which can be used to differentiate multiple response events for
	 *         same action type {@link ConflictActionEvent}.
	 * @throws ConflictException
	 *             : If system is unable to perform the conflict test resolution
	 *             operation.
	 * @throws IllegalArgumentException
	 *             : If input parameter is invalid/null or
	 *             {@link ConflictActionListener} object is not registered
	 *             before invocation of this method.
	 * 
	 * @see <p>
	 *      <strong>Note:</strong> This method is an asynchronous method where
	 *      conflict test status is being notified using
	 *      {@link ConflictActionListener} with
	 *      {@link ConflictResolutionActionEvent} . <br>
	 *      After invoking the test operation and before receiving the response
	 *      if application is interested to discard the test operation results
	 *      along with controller object than application shall use
	 *      {@link ConflictController#dispose()} .
	 *      </p>
	 */

	public int testConflictResolution(int conflictType, ConflictItem[] items)
			throws ConflictException;

	/**
	 * Method to dispose this {@link ConflictController} object.
	 * 
	 * <p>
	 * <strong>NOTE:</strong> This is a <i><b>mandatory</b></i> call to be made
	 * by application when <code>ConflictController</code> object is no longer
	 * in use. This call will ensure that the resources allocated for this
	 * object are flushed completely. <br>
	 * Once destroyed, application will not get any conflict action response, if
	 * it is in queue.
	 * </p>
	 * 
	 * @throws ConflictException
	 *             : If any error occurred while destroying the conflict
	 *             controller like Unrecognized controller object or controller
	 *             is already destroyed etc.
	 */
	public void dispose() throws ConflictException;

	/*
	 * Test operation on set to be supported on need basic.
	 * 
	 * 
	 * public void testConflictResolution(int conflictTypeMask, ConflictSet set)
	 * throws ConflictException;
	 */

}
