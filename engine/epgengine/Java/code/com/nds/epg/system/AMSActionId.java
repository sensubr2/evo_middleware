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
 *  File Name           : AMSActionId.java                                      *
 *  Author              : Praveen K                                             *
 *  Originated          :                                                       *
 *                                                                              *
 *  Description         : This interface gives the list of supported actions.   *
 *                        Using these action Id's EPG can log the data for AMS. *
 *                                                                              *
 *                                                                              *
 ********************************************************************************/
//[FEATURE_AMS_START]//
package com.nds.epg.system;

public interface AMSActionId {

	/**
	 * No action.
	 */
	public static final int NONE = 0;

	/**
	 * Action Id indicates a data is added.
	 */
	public static final int ADDED = 1;

	/**
	 * Action Id indicates a data is deleted.
	 */
	public static final int DELETED = 2;

	/**
	 * Action Id indicates a screen is showed.
	 */
	public static final int SHOWED = 3;

	/**
	 * Action Id indicates a screen is dismissed.
	 */
	public static final int HIDDEN = 4;

	/**
	 * Action Id indicates bmail is opened.
	 */
	public static final int OPENED = 5;

	/**
	 * Action Id indicates bmail is closed.
	 */
	public static final int CLOSED = 6;

	/**
	 * Action Id indicates a data is changed.
	 */
	public static final int CHANGED = 7;

	/**
	 * Action Id indicates the data(favourite services in case of favourite
	 * listing) are listed.
	 */
	public static final int LISTED = 8;

	/**
	 * Action Id indicates some entity is selected. For eg: if an event is
	 * selected in planner.
	 */
	public static final int SELECTED = 9;
}
//[FEATURE_AMS_END]//
