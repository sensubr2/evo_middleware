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
 *  Project Name		:  VMEngine                         					*
 *  Task/Module Name	:  com.nds.core.oig										*
 *  File Name           :  ListRequest.java       	                  	        *
 *  Author              :  SHIV K /Abhishek V       		                    *
 *  Originated         	:									                  	*
 *                                                                             	*
 *  Description         :  Interface to deal with OIG Requst list			   	*
 *                                                                             	*
 ********************************************************************************/
//[FEATURE_IP_OIG_CLIENT_START]//
package com.nds.core.oig;


/**
 * This class is super class of all <code>List</code> requests. Its used
 * internally for creating Lists.
 */

public abstract class ListRequest extends Request {
	// Number of classification to skip (size 8 bits)
	protected short skipCount;

	// Fetch direction (Size 1 bit)
	protected byte direction = OIGConstants.FETCH_DIRECTION_FORWARD;

	// Number items expected in the response
	private short count;

	// Paretnal Rating value to filter the response
	private short parentalRatingValue;

	/**
	 * The constructor gets the count and parental rating value from VODDatabase
	 * and initializes this object's corresponding attributes.
	 */
	public ListRequest() {
		// count = OIGClient.getInstance().getCount();
	}

	/**
	 * Returns the fetch direction from the seed item
	 * 
	 * @return fetch direction
	 */
	public int getDirection() {
		return direction;
	}

	/**
	 * Sets the direction from the seed item for which to locate response data.
	 * 
	 * @param direction
	 *            Direction to fetch the response
	 */
	public void setDirection(byte direction) {
		this.direction = direction;
	}

	/**
	 * Returns the number of items after the supplied locator data seed that
	 * will be skipped in the response.
	 * 
	 * @return skip count
	 */
	public short getSkipCount() {
		return skipCount;
	}

	/**
	 * Sets the number of items after the supplied locator data seed to skip in
	 * the response. If zero (0), then the first item in the response shall be
	 * the seed. If one (1), then the first item in the response shall be the
	 * first item after the seed item. If two (2), then the first item in the
	 * response shall be the second item after the seed item. And so on.<br>
	 * Default is 0.
	 * 
	 * @param skipCount
	 * @throws OIGException
	 *             Throws exception if the skip count is greater than 255 or
	 *             less than 0.
	 */
	public void setSkipCount(short skipCount) throws OIGException {
		if (skipCount > Byte.MAX_VALUE || skipCount < 0) {
			throw new OIGException(OIGException.INVALID_INPUT_VALUE);
		}
		this.skipCount = skipCount;
	}

	/**
	 * Returns the number of items expected in response.
	 * 
	 * @return count
	 */
	public short getCount() {
		return count;
	}

	/**
	 * Sets the number of items expected in response. Count will be used by most
	 * of the requests, so set it before sending any request. If not set then
	 * deafult is 0.<br>
	 * The response may contain fewer items but will not exceed this number. If
	 * set to 0 then the server shall not return more assets than fit in a
	 * single OQTP data block (i.e. maximum returned data shall not exceed the
	 * MTU of the network)
	 * 
	 * @param count
	 *            The number of items expected in response.
	 * @throws OIGException
	 *             Throws exception if the count is greater than 255 or less
	 *             than 0.
	 * 
	 */
	public void setCount(short count) throws OIGException {
		if (count > 255 || count < 0) {
			throw new OIGException(OIGException.INVALID_INPUT_VALUE);
		}
		this.count = count;
	}

	/**
	 * Returns the parental rating that will be used to filter response
	 * 
	 * @return paretnal rating value
	 */
	public short getParentalRatingValue() {
		return parentalRatingValue;
	}

	/**
	 * Sets the parental rating to apply and filter response. Parental Rating
	 * will be used by most of the requests, so set it before sending any
	 * request. If not set then deafult is 0.
	 * 
	 * @param rating
	 *            Parental rating to apply and filter response
	 */
	public void setParentalRating(short rating) {
		this.parentalRatingValue = rating;
	}
}
//[FEATURE_IP_OIG_CLIENT_END]//
