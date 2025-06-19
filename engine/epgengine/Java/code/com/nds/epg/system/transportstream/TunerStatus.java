/* ******************************************************************************
 *           Copyright (c) 2006       : NDS - News Digital Systems             	*
 *                                                                             	*
 *            P R O P R I E T A R Y       C O N F I D E N T I A L              	*
 ********************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.       	*
 * without whose prior written permission its contents must not be published,  	*
 * adapted or reproduced in any form or disclosed or issued to any third party.	*
 ********************************************************************************
 *                                                                             	*
 *  Project Name        :  VMEngine                                            	*
 *  Task/Module Name    :  com.nds.epg.system.TransportStream					*
 *  File Name           :  TunerStatus.java			                         	*
 *  Author              :  Raghu G  	                                       	*
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Interface to deal with various TransportStream module*
 *                      :                                                      	*
 *                                                                             	*
 ********************************************************************************
 *                                                                             	*
 *  Last Modification  (Ref. PVCS for Modification History)                    	*
 *  -------------------------------------------------------                    	*
 *  $Revision:   1.4  $$Author:   sujaln  $$Date:   Feb 27 2007 11:31:22  $ 	*
 *                                                                             	*
 ****************************************************************************** */

package com.nds.epg.system.transportstream;

/**
 * This TunerStatus interface states all the tuning status. The different status
 * in this interface are LOCKED, NOT_LOCKED AND NOT_AVAILABLE.
 */

public interface TunerStatus {

	/**
	 * Tuning Status - Locked
	 */
	public static final int LOCKED = 0;

	/**
	 * Tuning Status - Not Locked
	 */
	public static final int NOT_LOCKED = 1;

	/**
	 * Tuning Status - Service Unavailable
	 */
	public static final int SERVICE_UNAVAILABLE = 2;

	/**
	 * Tuning Status - Service Running
	 */
	public static final int SERVICE_RUNNING = 3;

	/**
	 * Tuning Status - Not available. This may be for an invalid tunerId.
	 */
	public static final int NOT_AVAILABLE = 4;

	/**
	 * Tuning Status - Transport Stream ID mismatch from the scanned entry to
	 * the actual entry present in PAT table
	 */
	public static final int TS_ID_MISMATCH = 5;

	/**
	 * Tuning Status - In multiple frequency network, the currently tuned
	 * frequency is not locked, attempting to tune to next frequency in
	 * frequency list descriptor
	 */
	public static final int TUNING_TO_ALTERNATE_FREQUENCY = 6;

	/**
	 * Tuning Status - Delivery Not found in the NIT - O as the MFN scan has not
	 * been performed or it is a newly added delivery
	 */
	public static final int DELIVERY_NOT_FOUND = 7;

	/**
	 * service unavailable because PMT PID is not available in PAT.
	 */
	public static final int PMT_PID_UNAVAILABLE = 8;

	/**
	 * Tuning Status - Non Existent. This is notified to application when
	 * pluggable tuner is being removed.
	 */
	public static final int NON_EXISTENT = 9;
}
