/* ******************************************************************************
 *           Copyright (c) 2006       : NDS - News Digital Systems              *
 *                                                                              *
 *            P R O P R I E T A R Y       C O N F I D E N T I A L               *
 ********************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.        *
 * without whose prior written permission its contents must not be published,   *
 * adapted or reproduced in any form or disclosed or issued to any third party. *
 ********************************************************************************
 *                                                                              *
 *  Project Name        :  VMEngine                                             *
 *  Task/Module Name    :  com.nds.epg.xtvsi.rcm                                *
 *  File Name           :  ResourceConflictManager.java                         *
 *  Author              :  Satish Ambati                                        *
 *  Originated          :                                                       *
 *                                                                              *
 *  Description         :  Interface to deal with Conflict module               *
 *                      :                                                       *
 *                                                                              *
 ********************************************************************************
 *                                                                              *
 *  Last Modification  (Ref. PVCS for Modification History)                     *
 *  -------------------------------------------------------                     *
 *  $Revision:   1.1.1.0  $$Author:   satisha  $$Date:   Apr 13 2007 19:34:14  $    *
 *                                                                              *
 ****************************************************************************** */

package com.nds.epg.xtvsi.rcm;

import com.nds.core.epg.xtvsi.rcm.ResourceConflictManagerImpl;
import com.nds.epg.appbase.InvalidLocatorException;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.appbase.Locator;
import com.nds.epg.si.event.EventList;
import com.nds.epg.si.event.EventLocator;
import com.nds.epg.si.service.ServiceLocator;
import com.nds.epg.system.DiskPartitionType;

/**
 * <p>
 * <code>ResourceConflictManager</code> is the singleton class for managing all
 * types of resouces (Tuners, Disk space).
 * </p>
 *
 * <p>
 * <code>ResourceConflictManager</code> will provide the functionality to check
 * for the availability of resources & manage them at that time of
 * unavailabilty.
 *
 */
public abstract class ResourceConflictManager {

    /**
     * Invalid conflict identifier when conflict doesn't exists.
     */
    public static final int INVALID_CONFLICT_IDENTIFER = 0;

    /**
     * Invalid session handle.
     */
    public static final int INVALID_SESSION_HANDLE = 0;

    /**
     * LIVE program identifier.
     */
    public static final int LIVE_LOCATOR_ID = 10000000;

    /*
     * Mask for the corresponding Conflict types.
     */
    public static final int MASK_NONE = 0X0000;

    public static final int TUNER_IMMEDIATE_MASK = 0X0001;

    public static final int TUNER_PREDICTED_MASK = 0X0002;

    public static final int DISK_IMMEDIATE_MASK = 0X0004;

    public static final int DISK_PREDICTED_MASK = 0X0008;

    public static final int TUNER_PREDICTED_STARTTIME_REMINDERS_MASK = 0X0010;

    public static final int DISK_SAVE_MASK = 0X0020;

    public static final int MASK_ALL = 0XFFFF;

    /*
     * Mask for including guard time
     */
    public static final int GUARD_TIME_MASK_NONE = 0X0000;

    public static final int START_GUARD_TIME_MASK = 0X0001;

    public static final int END_GUARD_TIME_MASK = 0X0002;

    /**
     * Private static instance of the Resource Conflict manager.
     */
    private static ResourceConflictManager _Instance = null;

    /**
     * Method returns Singleton XTVResourceManager handle for the application.
     * Application can perform resource operation(PVR Event reterieval, listenr
     * registration... etc) using this.
     *
     * @return an Instance of the ResourceConflictManager.
     */
    public static ResourceConflictManager getInstance() {
        if (_Instance == null) {
            _Instance = new ResourceConflictManagerImpl();
        }
        return _Instance;
    }

    /**
     * Has to register for the Immediate conflict notifications.
     *
     * @deprecated please use new method
     *             {@link #registerConflictEventListenerEx(int,ConflictListenerEx)}
     * @param xtvConflictTypeMask
     * @param listener
     * @throws InvalidParameterException
     */
    public abstract void registerConflictEventListener(int xtvConflictTypeMask,
            ConflictListener listener) throws InvalidParameterException;

    /**
     * De registering the listener when it is no more required.
     *
     * @deprecated please use new method
     *             {@link #deRegisterConflictEventListenerEx(int,ConflictListenerEx)}
     * @param xtvConflictTypeMask
     * @param listener
     * @throws InvalidParameterException
     */
    public abstract void deRegisterConflictEventListener(
            int xtvConflictTypeMask, ConflictListener listener)
            throws InvalidParameterException;

    /**
     * To register for the Immediate conflict notifications and conflict
     * resolved notifications. If this function is used for registering conflict
     * listener, then conflict notifications will be sent only through the
     * extended listener method,
     * ConflictListenerEx.conflictNotificationEx(ConflictInfo), even if any
     * listeners are registered through the depreciated method.
     *
     * @param xtvConflictTypeMask
     *            TUNER_IMMEDIATE_MASK or DISK_IMMEDIATE_MASK for getting
     *            immediate conflict notifications. TUNER_IMMEDIATE_MASK or
     *            DISK_IMMEDIATE_MASK or TUNER_PREDICTED_MASK for getting
     *            conflict resolved notifications.
     * @param listener
     * @throws IllegalArgumentException
     */
    public abstract void registerConflictEventListenerEx(
            int xtvConflictTypeMask, ConflictListenerEx listener)
            throws IllegalArgumentException;

    /**
     * De registering the listener when it is no more required.
     *
     * @param xtvConflictTypeMask
     * @param listener
     * @throws IllegalArgumentException
     */
    public abstract void deRegisterConflictEventListenerEx(
            int xtvConflictTypeMask, ConflictListenerEx listener)
            throws IllegalArgumentException;

    /**
     * Get the conflict event list with all events involved in conflict based on
     * the query type passed.
     *
     * @param conflictIdentifier
     *            uniquely identifes an opened conflict.
     * @param sessionHandle
     *            Handler for an opened session for a specific conflict.
     * @param queryType
     *            Takes the values of com.nds.epg.xtvsi.rcm.QueryType
     *
     * @return the list of conflicting events invloved for the query type
     *         passed.
     *
     * @throws ConflictException
     */
    public abstract EventList getConflictEventList(int conflictIdentifier,
            int sessionHandle, int queryType) throws ConflictException;

    /**
     * Checks if conflict exists or not at booking time.
     *
     * @param xtvEventLocator
     *            Xtv Event locator of the event that is booked for
     *            RECORD/REMIND.
     * @param ConflictTypeMask
     *            Takes the corresponding conflict type Mask. This is used to
     *            check the predicted conflict types TUNER_PREDICTED &
     *            DISK_PREDICTED only.
     *            <P>
     *            This should be used only at the time of booking an event. It
     *            is advisable to use the appropriate & minimal conflict type
     *            masks.
     *            </P>
     *
     * @return ConflictTypeMask.
     *
     * @throws InvalidParameterException
     * @throws ConflictException
     */
    public abstract int checkConflict(EventLocator xtvEventLocator,
            int ConflictTypeMask) throws InvalidParameterException,
            ConflictException;

    /**
     * Acquires the conflict identifier to a conflict if conflict exists.
     *
     * @param xtvEventLocator
     *            Xtv Event locator of the event that is booked for
     *            RECORD/REMIND.
     * @param ConflictType
     *            Takes the values of com.nds.epg.xtvsi.rcm.conflictType
     *            <p>
     *            The allowed conflict types are TUNER_PREDICTED &
     *            DISK_PREDICTED
     *            </p>
     * @return the ConflictIdentifier if corresponding conflict type exists else
     *         returns INVALID_CONFLICT_IDENTIFER
     *
     * @throws InvalidParameterException
     * @throws ConflictException
     */
    public abstract int getConflictIdentifier(EventLocator xtvEventLocator,
            int ConflictType) throws InvalidParameterException,
            ConflictException;

    /**
     * To identify the conflict (disk space availability) on targeted partition
     * type for copying an event from one partition to targeted partition on
     * same disk. Application should handle the conflict if conflict exists. <br>
     * NOTE: if conflict exists application should use
     * {@link QueryType#DISK_QUOTA_FREE_FOR_SAVE_OFFER} query type in
     * {@link ResourceConflictManager#getConflictEventList(int, int, int)} to
     * fetch the conflict list.<br>
     * This API can be called before, for getting Disk conflict, i.e. to check
     * whether there is enough space available for the event to store in disk.
     *
     * @param eventLocator
     *            Event locator of the event that is planned to move from one
     *            partition to targeted partition on same disk.
     *
     * @param conflictType
     *            Takes the values of {@link ConflictType}
     *            <p>
     *            Allowed conflict type is {@link ConflictType#DISK_SAVE}
     *            </p>
     *
     * @param targetPartitionType
     *            Takes the values of {@link DiskPartitionType}
     *            <p>
     *            Allowed partition types are {@link DiskPartitionType#USER} and
     *            {@link DiskPartitionType#NETWORK}
     *            </p>
     *
     * @return the ConflictIdentifier if corresponding conflict type exists else
     *         returns INVALID_CONFLICT_IDENTIFER
     *
     * @throws IllegalArgumentException
     *
     * @throws InvalidLocatorException
     *             Throws Invalid Locator Exception, If locator type is other
     *             than {@link Locator#LOCATOR_TYPE_XTV_EVENT}
     * @throws ConflictException
     *             Throws conflict exception
     */
    public abstract int getConflictIdentifier(Locator eventLocator,
            int conflictType, int targetPartitionType)
            throws ConflictException, InvalidLocatorException;

    /**
     * Checks whether a conflict still exists.
     * <p>
     * This check has to be done on a opened conflict only
     * </p>
     *
     * @param conflictIdentifier
     *            Conflict identifier of the opened conflict.
     *
     * @return conflict exists or not
     *
     * @throws ConflictException
     */
    public abstract boolean isResolved(int conflictIdentifier)
            throws ConflictException;

    /**
     * Closes the conflict if it is no longer used.
     * <p>
     * It is mandatory to close the conflict identifier once the conflict is
     * resolved.
     * </P>
     *
     * @param conflictIdentifier
     *            Valid Conflict identifier of the opened conflict.
     *
     * @throws ConflictException
     */
    public abstract void releaseConflictIdentifier(int conflictIdentifier)
            throws ConflictException;

    /**
     * Opens a conflict session for resolution of conflicting resources.
     * <p>
     * Only one conflict session can be opened for one conflict
     * </p>
     *
     * @param conflictIdentifier
     *            Conflict identifier of the opened conflict.
     *
     * @return the session handle of the opened conflict session.
     *
     * @throws ConflictException
     *             if a session is already opened for the conflict.
     */
    public abstract int openConflictSession(int conflictIdentifier)
            throws ConflictException;

    /**
     * Updates the dynamic resolution of conflict session by cancelling the
     * items involved in the conflict.
     *
     * @param conflictIdentifier
     *            Conflict identifier of the opened conflict.
     * @param sessionHandle
     *            session handle of the opened session.
     * @param xtvEventLocator
     *            Xtv Event locator of the event that has to be cancelled.
     *            <p>
     *            It is mandatory to send the EventLocator of the events which
     *            has recieved through the API getConflictEventList() only.
     *            </p>
     *            <p>
     *            The LIVE event locator(Xtv event locator with event id as
     *            LIVE_LOCATOR_ID) is not allowed to use in resolution through
     *            this method.
     *            </p>
     *
     * @throws InvalidParameterException
     * @throws ConflictException
     */
    public abstract void cancelEventInResolution(int conflictIdentifier,
            int sessionHandle, EventLocator xtvEventLocator)
            throws InvalidParameterException, ConflictException;

    /**
     * Closes a conflict session which is opened for resolution of conflicting
     * resources.
     *
     * @param conflictIdentifier
     *            Conflict identifier of the opened conflict.
     * @param sessionHandle
     *            session handle of the opened session.
     *
     * @throws ConflictException
     */
    public abstract void closeConflictSession(int conflictIdentifier,
            int sessionHandle) throws ConflictException;

    /**
     * Reset the all the operations made on the resolution untill this time.
     *
     * @param conflictIdentifier
     *            Conflict identifier of the opened conflict.
     * @param sessionHandle
     *            session handle of the opened session.
     *
     * @throws ConflictException
     */
    public abstract void resetResolution(int conflictIdentifier,
            int sessionHandle) throws ConflictException;

    /**
     * Reset the cancelled event made on the resolution.
     *
     * @param conflictIdentifier
     *            Conflict identifier of the opened conflict.
     * @param sessionHandle
     *            session handle of the opened session.
     * @param xtvEventLocator
     *            XTV Event locator of the event that has to be reset.
     *            <p>
     *            It is mandatory to send the EventLocator of the events which
     *            has received through the API getConflictEventList() only.
     *            </p>
     *            <p>
     *            This method is applicable for conflict type TUNER_PREDICTED
     *            </p>
     *
     * @throws ConflictException
     */
    public abstract void resetEventInResolution(int conflictIdentifier,
            int sessionHandle, EventLocator xtvEventLocator)
            throws ConflictException;

    /**
     * Check whether the resolution if commited will resolve the conflict or
     * not.
     * <p>
     * This check is on the session level only
     * </p>
     *
     * @param conflictIdentifier
     *            Conflict identifier of the opened conflict.
     * @param sessionHandle
     *            session handle of the opened session.
     *
     * @return TRUE - if conflict is resolved, FALSE - if conflict is not
     *         reolved
     *
     * @throws ConflictException
     */
    public abstract boolean checkResolution(int conflictIdentifier,
            int sessionHandle) throws ConflictException;

    /**
     * Commits the conflict resolution. All the cancelled jobs are cancelled
     * with the appropriate action type.
     *
     * @param conflictIdentifier
     *            Conflict identifier of the opened conflict.
     * @param sessionHandle
     *            session handle of the opened session.
     * @param commitIfResolved
     *            <p>
     *            TRUE - Commit will be executed only if the conflict is
     *            resolved at that time.
     *            </p>
     *            <p>
     *            FALSE - Commit will be executed irrespective of conflict
     *            resolved or not.
     *            </p>
     *
     * @return TRUE - if conflict is resolved , FALSE - if conflict is not
     *         resolved
     *
     * @throws ConflictException
     */
    public abstract boolean commitResolution(int conflictIdentifier,
            int sessionHandle, boolean commitIfResolved)
            throws ConflictException;

    /**
     * Get the service locator of the LIVE invloved in the conflict.
     *
     * @return Locator - DVB service locator of the LIVE invloved in the
     *         conflict
     *
     * @throws ConflictException
     */
    public abstract Locator getConflictLiveLocator() throws ConflictException;

    /**
     * Get the service locators of the LIVE involved in the conflict. This API
     * is to be used to get the live locators, after getting the list of
     * conflicting items, which includes both live as well as recorded events.
     *
     * @return Locator[] - Array of {@link DVBServiceLocator} of the LIVE
     *         involved in the conflict
     *
     * @throws ConflictException
     *             if unable to get the locators
     */
    public abstract Locator[] getConflictLiveLocators()
            throws ConflictException;

    /**
     * Get the event locator of the event which initiated the conflict.
     * <p>
     * Applicable for all conflict types except Channel Change Conflict.
     * (Channel Change Conflict is an TUNER IMMEDIATE Conflict with conflict
     * reason as LIVE_CHANNEL_CHANGE)
     * </p>
     * <p>
     * For TUNER_PREDICTED & DISK_PREDICTED conflicts - The new booking event is
     * conflict initiator. TUNER_IMMEDIATE - The ongoing recording with least
     * priority is initiator.
     * </p>
     *
     * @param conflictIdentifier
     *            Conflict identifier of the opened conflict.
     * @param sessionHandle
     *            session handle of the opened session.
     *
     * @return EventLocator - Xtv event locator of the event which initiated the
     *         conflict.
     *
     * @throws ConflictException
     */
    public abstract EventLocator getConflictInitiator(int conflictIdentifier,
            int sessionHandle) throws ConflictException;

    /**
     * Checks if the conflict exists or not for the given service.
     *
     * @param dvbServiceLocator
     *            service locator of the event that is currently being checked
     *            for conflicts.
     *
     * @return true, if tuner is not availible for tuning. false, if tuner is
     *         availible for tuning.
     *
     * @throws InvalidParameterException
     * @throws ConflictException
     */
    public abstract boolean isConflictExist(ServiceLocator dvbServiceLocator)
            throws InvalidParameterException, ConflictException;

    /**
     * Method returns TRUE if there is atleast one tuner available for a period
     * of time deemed sufficient by the Application.
     *
     * @param seconds
     * <br>
     *            estimated time for which tuner is required
     * @param guardTimeMask
     *            {@link #GUARD_TIME_MASK_NONE} {@link #START_GUARD_TIME_MASK}
     *            {@link #END_GUARD_TIME_MASK}
     * @return boolean <br>
     *         TRUE if tuner is available.
     * @throws IllegalArgumentException
     *             thrown if inputs are invalid.
     */
    public abstract boolean isTunerAvailable(int seconds, int guardTimeMask)
            throws IllegalArgumentException;

    /**
     * Method checks if there is atleast one tuner free for the estimated period
     * of time and returns the least among the end times of the events blocking
     * the tuners for recording in this time slot. Application should still call
     * isTunerAvailable() before tuning to DU service.
     *
     * @param seconds
     * <br>
     *            estimated time for which tuner is required
     * @param guardTimeMask
     *            {@link #GUARD_TIME_MASK_NONE} {@link #START_GUARD_TIME_MASK}
     *            {@link #END_GUARD_TIME_MASK}
     * @return int <br>
     *         nearest time for which tuner is available.
     * @throws IllegalArgumentException
     *             thrown if inputs are invalid.
     */
    public abstract int getNextAvailableTunerSlot(int seconds, int guardTimeMask)
            throws IllegalArgumentException;

}
