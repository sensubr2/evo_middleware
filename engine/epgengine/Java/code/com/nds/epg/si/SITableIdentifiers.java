/* ******************************************************************************
 *           Copyright (c) 2008       : NDS - News Digital Systems             	*
 *                                                                             	*
 *            P R O P R I E T A R Y       C O N F I D E N T I A L              	*
 ********************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.       	*
 * without whose prior written permission its contents must not be published,  	*
 * adapted or reproduced in any form or disclosed or issued to any third party.	*
 ********************************************************************************
 *                                                                             	*
 *  Project Name        :  VMEngine                                            	*
 *  Task/Module Name    :  com.nds.epg.si										*
 *  File Name           :  SITableIdentifiers.java                   	*
 *  Author              :  Kalyanasundaram G                                       	*
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Interface to deal with various SI Table *
 *                      :                                                      	*
 *                                                                             	*
 ********************************************************************************
 *                                                                             	*
 *  Last Modification  (Ref. PVCS for Modification History)                    	*
 *  -------------------------------------------------------                    	*
 *                                                                             	*
 ****************************************************************************** */
package com.nds.epg.si;


/**
 * <p>
 * <code>SITableIdentifiers</code> will be the listed the all the SI Table ID.
 * </p>
 */
public interface SITableIdentifiers 
{
	/**
	 * Network Information Table Id as per the DVB specification.
	 */
	public static final int NIT_TABLE_ID = 0x0040;

	/**
	 * Boquet Association Table Id as per the DVB specification.
	 */
	public static final int BAT_TABLE_ID = 0x004A;

	/**
	 * Service Descriptor Table Id as per the DVB specification.
	 */
	public static final int SDT_TABLE_ID = 0x0042;

	/**
	 * Event Information Present/Future Table Id as per the DVB specification.
	 */
	public static final int EIT_PF_TABLE_ID = 0x004E;

	/**
	 * Event Information Scheduler Table Id as per the DVB specification.
	 */
	public static final int EIT_SCH_TABLE_ID = 0x0050;

	/**
	 * Event Information Referrenc Table Id as per the DVB specification.
	 */
	public static final int EIT_REF_TABLE_ID = 0x0051;

	/**
	 * Time & Date Table Id as per the DVB specification.
	 */
	public static final int TDT_TABLE_ID = 0x0070;
    
	/**
	 * Time Offset Table Id as per the DVB specification.
	 */
	public static final int TOT_TABLE_ID = 0x0073;
	
	/**
	 * Private data table ID is as per the project specification. This
	 * table is collected on every content change for the currently decoding data.
	 */
	public static final int PDT_TABLE_ID_001 = 0x009A;

	/*This is not a DVB table but use this to check SDT acquired for all Transport streams(TPs) */
	public static final int SDT_ALL_DUMMY_TABLE_ID = 0x009F;
}

