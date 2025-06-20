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
 *  Project Name        :  EPG engine                                         	*
 *  Task/Module Name    :  Proj.com.nds.core.PnP                  				*
 *  File Name           :  PnPDeviceListimpl.java	     	        				*
 *  Author              :  Rajesh Jain                                	        *
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Plug and Play List implementation                    	*
 *                      :                                                      	*
 *                                                                             	*
 ********************************************************************************
 *                                                                             	*
 *  Last Modification  (Ref. PVCS for Modification History)                    	*
 *  -------------------------------------------------------                    	*
 *
 *                                                                             	*
 ****************************************************************************** */


package com.nds.core.pnp;

import java.util.NoSuchElementException;
import java.util.Vector;



class PnPDeviceListimpl extends Vector implements
		PnPDeviceList{

		/**
		 * Current indexing cursor
		 */
		private int listIndex = 0;




	public PnPDeviceListimpl()
	{

		//Create the PnpDeviceInfoList
		int ret = natCreatePnpUsbDeviceInfoListCache();

		if(ret > 0)
		{
			for (int i = 0; i < ret; i++){
				this.addElement(new PnPDeviceImpl());
			}
			// fill the object array.
			ret = natGetPnpUsbDeviceInfoList(super.elementData,0,ret);
			this.setCurrentIndex(0);
		}
	}


	public Object previous(){
		final PnPDevice obj = (PnPDevice) super.elementAt(this.listIndex - 1);
			this.listIndex--;
			return obj;
		}

	public Object next() {
		final PnPDevice obj = (PnPDevice) super.elementAt(this.listIndex);
		this.listIndex++;
		return obj;
	}

	public Object elementAt(int index){
		return (PnPDevice)(super.elementAt(index));
	}


	/**
	 * Method implementation specific to PnPDeviceListimpl class.
	 */
	private void setCurrentIndex(int index) throws IndexOutOfBoundsException {
		if (index < 0 || index >= this.size()) {
			throw new IndexOutOfBoundsException();
		}
		this.listIndex = index;


	}


	/**
	 * ListIterator
	 *
	 * @see com.nds.core.util interface method implementation.
	 *
	 * @see com.nds.core.util.ListIterator#hasPrevious()
	 */
	public boolean hasPrevious() {
		boolean isPrevAvaliable = false;
		if (this.listIndex > 0) {
			isPrevAvaliable = true;
		}
		return isPrevAvaliable;
	}


	/**
	 * Iterator interface method implementation.
	 *
	 * @see com.nds.core.util.Iterator#hasNext() implementation of interface
	 *      methods.
	 */
	public boolean hasNext() {
		boolean isNextAvaliable = false;
		if (this.listIndex < (this.size() - 1)) {
			isNextAvaliable = true;
		}
		return isNextAvaliable;
	}


		/**
	 * ListIterator
	 *
	 * @see com.nds.core.util interface method implementation. Returns the index
	 *      of the element that would be returned by a subsequent call to
	 *      next(). (Returns list size if the list iterator is at the end of the
	 *      list.)
	 *
	 * @return the index of the element that would be returned by a subsequent
	 *         call to next(), or list size if list iterator is at end of list.
	 */
	public int nextIndex() {
		if (hasNext()) {
			return listIndex + 1;
		} else {
			throw new NoSuchElementException();
		}
	}

		/**
	 * ListIterator [@see com.nds.core.util] interface method implementation.
	 * Returns the index of the element that would be returned by a subsequent
	 * call to previous().(Returns -1 if the list iterator is at the beginning
	 * of the list.)
	 *
	 * @return the index of the element that would be returned by a subsequent
	 *         call to previous(), or -1 if list iterator is at beginning of
	 *         list.
	 */
	public int previousIndex() {
		if (hasPrevious()) {
			return listIndex - 1;
		} else {
			throw new NoSuchElementException();
		}
	}

	public int getCurrentIndex() {
			return this.listIndex;
		}


	// implementation of native PnPDeviceListImpl list methods.
	private static native int natCreatePnpUsbDeviceInfoListCache();


	private static native int natGetPnpUsbDeviceInfoList(Object[] obj,int startIndex,int numItems);


}


