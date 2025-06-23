/* ***************************************************************************
 *  Copyright (c) 2002  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  NDS Core EPG Engine
 *  Task/Module Name    :  com.nds.epg.content.management
 *  File Name           :  ContentCollection.java
 *  Author              :  Asha Thampi
 *  Originated          :  
 *
 ******************************************************************************
 *
 *  Last Modification  (Ref. PVCS for Modification History)
 *  -------------------------------------------------------
 *  $Revision:     $$Author:     $$Date:   Oct 22 2012 12:00:02  $
 *
 ******************************************************************************/

package com.nds.epg.content.management;

import com.nds.core.content.Content;
import com.nds.epg.appbase.InvalidLocatorException;
import com.nds.epg.appbase.Locator;

/**
 * <p>
 * <code>ContentCollection</code> is an ordered collection and provides
 * interface for grouping of {@link com.nds.core.content.Content}.
 * </p>
 * 
 */

public interface ContentCollection extends com.nds.core.content.Content {

	/**
	 * Method to get the type of Collection.
	 * 
	 * @return type of collection as defined in {@link ContentCollectionFactory}
	 */
	public int getType();

	/**
	 * Method to change collection properties of the ContentCollection, after it
	 * has been created.
	 * 
	 * @return true if success, false otherwise.
	 * @throws IllegalArgumentException
	 *             if the property is not valid for a particular collection.
	 * @throws UnsupportedOperationException
	 *             if not supported for a particular collection.
	 */
	public boolean updateCollectionProperty(
			ContentCollectionProperty contentCollectionProperty);

	/**
	 * Get the properties of the collection
	 * 
	 * @return the {@link ContentCollectionProperty} object associated with the
	 *         ContentCollection.
	 */
	public ContentCollectionProperty getCollectionProperty();

	/**
	 * Return the number of child nodes present in the ContentCollection.
	 * 
	 * @return the number of child node in this collection. Each node is an
	 *         instance of Content.
	 */
	public int getChildCount();

	/**
	 * Returns true if this collection contains no elements.
	 * 
	 * @return <code>true</code> if the collection is empty
	 */
	public boolean isEmpty();

	/**
	 * Returns the <code>ContentIterator</code> to navigate in
	 * ContentCollection.
	 * 
	 * @return <code>ContentIterator</code> of the elements in this collection.
	 * 
	 */
	public ContentIterator getIterator();

	/**
	 * Returns true if this collection contains the specified element.
	 * 
	 * @param The
	 *            {@link com.nds.core.content.Content} object to be queried.
	 * @throws IllegalArgumentException
	 *             if the content is null.	
	 */
	public boolean contains(Content content);

	/**
	 * Returns true if this collection contains the content identified by the
	 * {@link com.nds.epg.appbase.Locator}
	 * @throws IllegalArgumentException
	 *             if the content is null.	
	 * @throws InvalidLocatorException
     	 *        	 if the locator is not valid.
	 */
	public boolean contains(Locator contentLocator) throws InvalidLocatorException;

	/**
	 * Method to add the specified content to this collection.
	 * 
	 * @param The
	 *            {@link com.nds.core.content.Content} object to be added.
	 * @throws UnsupportedOperationException. if the add method is not supported
	 *         	  by the collection.
	 * @throws IllegalArgumentException
	 *             if the content is not a valid instance of DiskEvent.
	 * 
	 */
	public boolean add(Content content);

	/**
	 * Method to add the specified content using the content locator object to
	 * this collection.
	 * 
	 * @param {@link com.nds.epg.appbase.Locator} object for the Content to be
	 *        	 added.
	 * @throws InvalidLocatorException
	 *             if the locator is not valid.
	 * @throws UnsupportedOperationException. if the add method is not supported
	 *         	 by the collection.
	 * 
	 */
	public boolean add(Locator contentLocator) throws InvalidLocatorException;

	/**
	 * Method to Remove the specified content from the collection.
	 * 
	 * @param The
	 *            {@link com.nds.core.content.Content} object to be removed.
	 * 
	 * @throws UnsupportedOperationException
	 *             if not a valid operation for a collection.
	 */
	public boolean remove(Content content);

	/**
	 * Method to Remove the specified content from the collection, using the
	 * Locator object.
	 * 
	 * @param Locator
	 *            the {@link com.nds.epg.appbase.Locator} object for the Content
	 *            to be removed.
	 * @throws InvalidLocatorException
	 *             if the locator is not valid.
	 * @throws UnsupportedOperationException
	 *             if not a valid operation for a collection.
	 * 
	 */
	public boolean remove(Locator contentLocator)
			throws InvalidLocatorException;

	/**
	 * Method to Remove all the content from the collection.
	 * 
	 * @throws UnsupportedOperationException
	 *             if not valid for a collection.
	 */
	public boolean removeAll();

	/**
	 * Method returns the {@link com.epg.appbase.Locator} of the Collection
	 * Object
	 * 
	 * @return a locator for the ContentCollection
	 */
	public Locator getLocator();

}
