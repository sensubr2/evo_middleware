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
 *  Task/Module Name    :  com.nds.epg.xtvsi        							*
 *  File Name           :  AssetInfo.java			 							*
 *  Author              :  Abhoy Goyal				                            *
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  		                                             	*
 *                                                                             	*
 ****************************************************************************** */
package com.nds.epg.xtvsi;

/**
 * <code>AssetInfo</code> provides interface to application for getting the
 * extra information related to <code>IPEvent</code>.
 * 
 * <p>
 * The extra information could be the rank, star rating, group type or info
 * bits.
 * </p>
 * 
 */
public interface AssetInfo {

	/**
	 * Returns the rank of the asset within a ranking/editorially controlled
	 * classification.
	 * 
	 * @return rank
	 */
	public int getRank();

	/**
	 * Method returns the end time for the asset.
	 * 
	 * @return End Time
	 */
	public int getEndTime();

	/**
	 * Method to get the Group to which this asset belongs to.
	 * 
	 * @return Group Type
	 */
	public int getGroupType();

	/**
	 * Get the EPG Info bytes. The number of bytes returned may be less than or
	 * equal to the number of bytes requested, depending on the number of bytes
	 * actually fetched.
	 * 
	 * @param numBytes
	 *            the number of bytes to be fetched, this should be less than
	 *            the total number of info bits present.
	 * @return epg-info byte array.
	 * @throws IllegalArgumentException
	 *             If <code>numBytes</code> passed is greater than the info
	 *             bit length.
	 */
	public byte[] getEPGInfoBits(int numBytes) throws IllegalArgumentException;

}
