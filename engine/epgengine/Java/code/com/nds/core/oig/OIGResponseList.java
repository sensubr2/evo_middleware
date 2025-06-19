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
 *  File Name           :  OIGResponseList.java       	                  	    *
 *  Author              :  SHIV K /Abhishek V       		                    *
 *  Originated         	:									                  	*
 *                                                                             	*
 *  Description         :  Abstract class used to create OIG response list   	*
 *                                                                             	*
 ********************************************************************************/

//[FEATURE_IP_OIG_CLIENT_START]//
package com.nds.core.oig;

import java.util.Vector;

/**
 * The <code>OIGResponseList</code> class is the super class of all List
 * objects like <code>ClassificationList</code> etc. This class has
 * implementation for traversing the elments of the list.
 */
public abstract class OIGResponseList implements Response {

	protected boolean responseComplete;

	public Vector elements;

	int cursor = -1;

	protected OIGResponseList() {
		// TODO Auto-generated constructor stub
	}

	/**
	 * Returns size of the list. That is nothing but number of elements in the
	 * list.
	 * 
	 * @return size of list.
	 */
	public int size() {
		int size = 0;
		if (elements != null) {
			size = elements.size();
		}
		return size;
	}

	/**
	 * Returns the next element in the list. This method may be called
	 * repeatedly to iterate through the list, or intermixed with calls to
	 * previous to go back and forth. (Note that alternating calls to next and
	 * previous will return the same element repeatedly.)
	 * 
	 * @return the next element in the list.
	 * @throws OIGException
	 *             if the iteration has no next element.
	 */
	public Object next() throws OIGException {
		if (elements == null || elements.size() == 0
				|| (cursor + 1) == elements.size()) {
			throw new OIGException(OIGException.NO_SUCH_ELEMENT);
		}
		cursor++;
		return elements.elementAt(cursor);
	}

	/**
	 * Returns the previous element in the list. This method may be called
	 * repeatedly to iterate through the list backwards, or intermixed with
	 * calls to next to go back and forth. (Note that alternating calls to next
	 * and previous will return the same element repeatedly.)
	 * 
	 * @return the previous element in the list.
	 * @throws OIGException
	 *             if the iteration has no previous element.
	 */
	public Object previous() throws OIGException {
		if (elements == null || elements.size() == 0 || cursor <= 0) {
			throw new OIGException(OIGException.NO_SUCH_ELEMENT);
		}
		cursor--;
		return elements.elementAt(cursor);
	}

	/**
	 * Returns the first element of the list.
	 * 
	 * @return the first element of the list. The cursor will be pointing to the
	 *         second element now.
	 * @throws OIGException -
	 *             if element not initalized or length is 0
	 */
	public Object first() throws OIGException {
		if (elements == null) {
			throw new OIGException(OIGException.INVALID_INPUT_VALUE);
		}
		if (elements.size() == 0) {
			throw new OIGException(OIGException.NO_SUCH_ELEMENT);
		}
		cursor = 0;
		return elements.firstElement();
	}

	/**
	 * Returns true if this list has more elements when traversing the list in
	 * the forward direction. (In other words, returns true if next would return
	 * an element rather than throwing an exception.)
	 * 
	 * @return true if the list iterator has more elements when traversing the
	 *         list in the forward direction
	 */
	public boolean hasNext() {
		boolean result = false;
		if (elements != null && elements.size() != 0
				&& (cursor + 1) < elements.size()) {
			result = true;
		}
		return result;
	}

	/**
	 * Returns true if this list iterator has more elements when traversing the
	 * list in the reverse direction. (In other words, returns true if previous
	 * would return an element rather than throwing an exception.)
	 * 
	 * @return true if the list iterator has more elements when traversing the
	 *         list in the reverse direction.
	 */
	public boolean hasPrevious() {
		boolean result = false;
		if (elements != null && elements.size() != 0 && cursor > 0) {
			result = true;
		}
		return result;
	}

	/**
	 * Returns the element at the specified position in this list.
	 * 
	 * @param index
	 *            index of element to return
	 * @return object at the specified index. index starts at 0.
	 * @throws OIGException
	 *             index is out of range
	 */
	public Object get(int index) throws OIGException {
		if (elements != null && index >= 0 && elements.size() > index) {
			return elements.elementAt(index);
		} else {
			throw new OIGException(OIGException.INDEX_OUT_OF_RANGE);
		}

	}

	/**
	 * Resetting the cursor. Helps to traverse from the beginning, once
	 * partially/fully traversed.
	 * 
	 * @throws OIGException
	 *             -Elements not initialized.
	 */
	public void reset() throws OIGException {
		if (elements == null) {
			throw new OIGException(OIGException.INVALID_INPUT_VALUE);
		}
		cursor = -1;
	}

	/**
	 * Removing element at the particular index and returns it.
	 * 
	 * @param index
	 *            is the index from which element has to be removed.
	 * @return the Object removed from that index.
	 * @throws OIGException
	 *             if Elements not initialized or index is out of range.
	 */
	public Object remove(int index) throws OIGException {
		if (elements == null) {
			throw new OIGException(OIGException.INVALID_INPUT_VALUE);
		}
		if (index < 0 || index >= elements.size()) {
			throw new OIGException(OIGException.INDEX_OUT_OF_RANGE);
		}
		final Object obj = elements.elementAt(index);
		elements.removeElementAt(index);
		return obj;
	}

	/*
	 * Renjith-to test multiple requests.
	 */
	/**
	 * This method append elements of a given list into the current list.
	 * 
	 * @param list
	 *            an object of OIGResponseList
	 * @throws OIGException
	 *             if index is out of range.
	 */
	public void append(OIGResponseList list) throws OIGException {
		if (list == null || list.elements == null || elements == null) {
			throw new OIGException(OIGException.INDEX_OUT_OF_RANGE);
		}
		for (Object obj = list.first(); list.hasNext(); obj = list.next()) {
			elements.addElement(obj);
		}
	}

	/**
	 * Retruns the vector containing the data.
	 * 
	 * @return Vector elements.
	 */
	public Vector getElements() {
		return this.elements;
	}

	/**
	 * <P>
	 * String representing the list.
	 * </P>
	 */
	public String toString() {
		final StringBuffer stringBuffer = new StringBuffer();
		try {
			for (int i = 0; i < this.size(); i++) {
				stringBuffer.append(i + "   -  " + this.get(i));
			}
		} catch (Exception e) {
			e.printStackTrace();
		}
		return stringBuffer.toString();
	}

	/**
	 * <P>
	 * Gets the response progress status.
	 * </P>
	 */
	public abstract boolean isResponseComplete();

	/*
	 * static OIGList parse(Response response){ OIGList oigList = null; switch
	 * (response.getType()) { case
	 * OIGConstants.REQUEST_TYPE_CLASSIFICATION_ATTRIBUTE_LIST: oigList =
	 * ClassificationAttributeList.parse(response); break; case
	 * OIGConstants.REQUEST_TYPE_CLASSIFICATION_LIST: oigList =
	 * ClassificationList.parse(response); break; case
	 * OIGConstants.REQUEST_TYPE_ASSET_LIST: oigList =
	 * AssetList.parse(response); break; case
	 * OIGConstants.REQUEST_TYPE_ASSET_DELINFO: oigList =
	 * DeliveryList.parse(response); break; case
	 * OIGConstants.REQUEST_TYPE_ASSET_FECM_EX : oigList =
	 * FECMList.parse(response); break; case
	 * OIGConstants.REQUEST_TYPE_ASSET_MEDIA_LIST: oigList =
	 * MediaList.parse(response); break; case
	 * OIGConstants.REQUEST_TYPE_ASSET_MEDIA_DESC_LIST: oigList =
	 * MediaDescList.parse(response); break; case
	 * OIGConstants.REQUEST_TYPE_PROVIDER_LIST: oigList =
	 * ProviderList.parse(response); break; case
	 * OIGConstants.REQUEST_TYPE_ASSET_OFFER_LIST: oigList =
	 * OfferList.parse(response); break; case
	 * OIGConstants.REQUEST_TYPE_GROUP_ASSET_LIST: oigList =
	 * GroupAssetList.parse(response); break; case
	 * OIGConstants.REQUEST_TYPE_CREDIT_LIST: oigList =
	 * CreditList.parse(response); break; case
	 * OIGConstants.REQUEST_TYPE_KEYWORD_LIST: oigList =
	 * KeywordList.parse(response); break; case
	 * OIGConstants.REQUEST_TYPE_MEDIA_LIST: oigList =
	 * MediaList.parse(response); break; case
	 * OIGConstants.REQUEST_TYPE_MEDIA_DESC_LIST: oigList =
	 * MediaDescList.parse(response); break; case
	 * OIGConstants.REQUEST_TYPE_MEDIA_EX_LIST: oigList =
	 * MediaListEx.parse(response); break; } return oigList; }
	 */
}
//[FEATURE_IP_OIG_CLIENT_END]//
