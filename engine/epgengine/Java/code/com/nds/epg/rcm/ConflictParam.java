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
 *  File Name           :  ConflictParam.java                                    *
 *  Author              :  SHIV KEDIA                                           *
 *  Originated          :                                                       *
 *                                                                              *
 *  Description         :  Interface to deal with various Conflict info.        *
 *                      :                                                       *
 *                                                                              *
 ****************************************************************************** */

package com.nds.epg.rcm;

/**
 * <code>ConflictParam</code> provides all the conflict constants with their
 * respective group which can be an input and out value to various conflict
 * management operations.
 * 
 * @see ResourceConflictManager#createConflictController(java.util.Hashtable)
 * 
 */
public interface ConflictParam {
	/**
	 * Interface
	 * <code>ConflictType</ConflictType> indicate various conflict types.
	 * 
	 */
	public interface ConflictType {
		/*
		 * Conflict type none
		 */
		// No need to expose it to EPG. Engine to use it internal in Impl class
		// public static final int CONFLICT_TYPE_NONE = 0;

		/**
		 * Immediate tuner conflict(includes all tuner related conflicts), which
		 * can be raised from system due to one of the reason in
		 * ConflictItemType
		 */
		public static final int TUNER_IMMEDIATE = 0x01;

		/**
		 * Predicted tuner conflict when an event is booked for record/remind.
		 */
		public static final int TUNER_PREDICTED = 0x02;

		/**
		 * Immediate disk conflict when there is low disk space.
		 * <p>
		 * This conflict is notified to application, only if Disk deletion mode
		 * is WARNING or MANUAL.
		 * </p>
		 */
		public static final int DISK_IMMEDIATE = 0x04;

		/**
		 * Predicted low disk space conflict when an event is booked for record.
		 */
		public static final int DISK_PREDICTED = 0x08;

		/**
		 * Immediate decoder conflict. (includes all decoder related conflicts).
		 */
		public static final int DECODER_IMMEDIATE = 0x10;

		/**
		 * Predicted/Booking decoder conflict. (includes all decoder related
		 * conflicts).
		 */
		public static final int DECODER_PREDICTED = 0x20;

		/**
		 * Predicted tuner conflict when an event is booked for REMIND for same
		 * start time.
		 */
		public static final int TUNER_PREDICTED_START_TIME_REMINDERS = 0x40;

		/**
		 * Predicted the conflict whether an event from the network quota can be
		 * moved to the user quota. A conflict arises if lack of user quota
		 * space.
		 */
		public static final int DISK_SAVE = 0x80;

		/*
		 * Reminder overlap conflict when events booked are overlapping.
		 */
		// public static final int REMINDER_OVERLAP = 8;
	}

	/**
	 * 
	 * Interface
	 * <code>ConflictItemType</ConflictItemType> indicate various conflict item type can be used to check the conflict in the system.
	 * Also which indicates the reason why conflict raised in case of system generated conflicts.
	 */
	public interface ConflictItemType {
		/**
		 * Conflict item type can be used to check the conflict during live tune
		 * operations. If this item type is in result than it shows conflict
		 * item in LIVE service.
		 */
		public static final int LIVE = 1;
		/**
		 * Conflict item type can be used to check the conflict during event
		 * record booking operations. If this item type is in result than it
		 * shows conflict item in RECORD event.
		 */
		public static final int RECORD = 2;
		/**
		 * Conflict item type can be used to check the conflict during event
		 * reminder booking operations. If this item type is in result than it
		 * shows conflict item in REMIND event.
		 */
		public static final int REMIND = 3;
		/**
		 * Conflict item type can be used to check the conflict during service
		 * time based record [TBR] booking operations. If this item type is in
		 * result than it shows conflict item in TBR service.
		 */
		public static final int TIME_BASE_RECORDING = 4;
		/**
		 * Conflict item type can be used to check the conflict during content
		 * download booking operations. If this item type is in result than it
		 * shows conflict item in DOWNLOAD content.
		 */
		public static final int PROGRESSIVE_DOWNLOAD = 5;
		/**
		 * Conflict item type can be used to check the conflict during content
		 * transcode booking operations. If this item type is in result than it
		 * shows conflict item in transcode content.
		 */
		public static final int TRANSCODE = 6;

		// PIP shall be identified with context id.
		/*
		 * Conflict item type can be used to check the conflict during PIP
		 * [Picture In Picture]service tune operations. If this item type is in
		 * result than it shows conflict item in LIVE service in PIP window.
		 */
		// public static final int PICTURE_IN_PICTURE = 7;
		/**
		 * Conflict item type can be used to check the conflict before content
		 * transfer from network quota to user quota.
		 */
		public static final int QUOTA_TRANSFER = 7;

	}
	/*
	 * Unknown conflict reason.
	 */
	// public static final int CONFLICT_REASON_UNKNOWN = 0;

	/*
	 * Conflict reason is due to Scheduler change of a recording.
	 */
	// public static final int CONFLICT_REASON_SCHEDULE_CHANGE = 1;

	/*
	 * Conflict reason is due to live tv channel change.
	 */
	// public static final int CONFLICT_REASON_LIVE_CHANNEL_CHANGE = 2;

	/*
	 * Conflict reason is due to a recording about to start.
	 */
	// public static final int CONFLICT_REASON_RECORD_STARTING = 3;

	/*
	 * Conflict reason is due to Software upgrade
	 */
	// public static final int CONFLICT_REASON_SOFTWARE_UPGRADE = 4;

}
