package com.nds.core.epg.content.management;

import com.nds.epg.appbase.CloneNotSupportedException;
import com.nds.epg.appbase.InvalidLocatorException;
import com.nds.epg.appbase.Locator;

public class FolderLocatorImpl implements Locator {

	private int tagID = 0;

	/*
	 * Default constructor used within the package
	 */
	FolderLocatorImpl(final int tagID) {
		this.tagID = tagID;
	}

	/*
	 * This method is used within the package
	 */

	int getTagId() {
		return tagID;
	}

	/**
	 * Used to get the locator type information from the locator object.
	 * 
	 * @return the type information of this locator
	 */
	public int getType() {
		return Locator.LOCATOR_TYPE_CONTENT_COLLECTION;
	}

	/**
	 * Used to check the equality of the locator object.
	 * 
	 * @param locator
	 *            object to check for object equivalence
	 * @return <code>true</code> on the same locator object.
	 * @throws InvalidLocatorException
	 *             when the locator object is invalid or when the locator object
	 *             type is invalid.
	 */
	public boolean equal(final Locator locator) throws InvalidLocatorException {
		if ((locator == null)
				|| (locator.getType() != Locator.LOCATOR_TYPE_CONTENT_COLLECTION)) {
			throw new InvalidLocatorException(0);
		}
		return ((FolderLocatorImpl) locator).getTagId() == this.tagID;
	}

	/**
	 * Used to compare two non-liked type locators based on what each locator
	 * actually represents, where applicable.  Here, the locator type is
	 * LOCATOR_TYPE_CONTENT_COLLECTION, so this method is same as the equal()
	 * method above.
	 * 
	 * @param locator
	 *            object to check for equivalence
	 * @return true if the locators
	 * @throws InvalidLocatorException
	 *             when the locator object is invalid
	 */
	public boolean compareLocator(final Locator locator)
			throws InvalidLocatorException {
		return equal(locator);
	}
	
	/**
	 * Clone the current object.
	 * 
	 * @return <code>Object</code> that is cloned
	 * @throws CloneNotSupportedException when unable to clone the object
	 */
	public Object clone() throws CloneNotSupportedException{
		return new FolderLocatorImpl(tagID); 
	}	

}
