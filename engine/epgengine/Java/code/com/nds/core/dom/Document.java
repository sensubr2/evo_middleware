/*****************************************************************************
*  Copyright (c) 2002  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  NDS Java Platform
*  Task/Module Name    :  Document Object Module
*  File Name           :  Document.java
*  Author              :  Steve Coul
*  Originated          :  Steve Coul
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.4  $$Author:   mardella  $$Date:   Jun 13 2005 11:46:30  $
*
******************************************************************************/

package com.nds.core.dom;
//[FEATURE_BDOM_START]//

/**
 * <p>
 *   The class <code>Document</code> provides the root class for accessing 
 *   compiled XML data. 
 * </p>
 *
 * @author Steve Coul (NDS)
 * @version 2.0
 */

public final
class Document 
{
	/* This comes out as the second field because the listener is placed first by FDCON */
	private
	int			nativeReference				=	-1;

	private
	DocumentEventListener		listener	=	null;

	/* Must be first method */
	private
	void		eventDispatch( int whichEvent )
	{
		if ( listener != null ) 
		{
			switch (whichEvent) {
			case 1: /* must be matched in native code */
				listener.DomDocumentOutOfMemory(this);
				break;
			case 2: /* must be matched in native code */
				listener.DomDocumentDataReady(this);
				break;
			case 3: /* must be matched in native code */
				listener.DomDocumentDataNotFound(this);
				break;
			case 4: /* must be matched in native code */
				listener.DomDocumentStructureChanged(this);
				break;
			case 5: /* must be matched in native code */
				listener.DomDocumentContentChanged(this);
				break;
			default:
				break;
			}
		}
	}

	/* ******************************************************************** */

	private native	short	constructor();
	private native	void	dispose();
	private native	short	doLoad( String name );
	private	native	short	isLoading( Boolean rc );
	private native	short	doLock();
	private native	short	doUnlock();
	private	native	short	doFlush();
	private native	short	getDocumentElement( Integer rc );
	private native	short	getElementsByTagName( String name, Integer rc );
	private native	short	getElementById( String name, Integer rc );
	private	native	short	getInternalMemoryUsage( Integer rc );
	private	native	short	getModuleMemoryUsage( Integer rc );

	/* ******************************************************************** */

	/**
	 * Default constructor. Calls the BDOM API in the iEngine to create the
	 * native object reference underneath the Java wrapper.
     * @throws DOMException if the Document cannot be created.
	 */
	public
	Document()
	{
		final int exception = DOMException.getExceptionCodeFromNative( constructor() );
		if ( exception != 0 ) throw new DOMException( exception );
	}

	/**
	 * This constructor acts as the default, then performs a load() operation.
	 *
	 * @param	name		Filename URL for root of BDOM document to load.
	 * @return	Nothing.
	 */
	public
	Document( String name )
	{
		this();
		load( name );
	}

	public
	Document( DocumentEventListener listen )
	{
		this();
		setListener( listen );
	}

	public
	Document( String name, DocumentEventListener listen )
	{
		this(name);
		setListener( listen );
	}

	/**
	 * This is a destructor. Since the Virtual Machine doesn't support finalizers
	 * this method has been added to public namespace and should be called by the
	 * application when the given object is no longer required.
	 */
	public
	void finalize()
	{
		dispose();
	}

	/**
	 * Begin a load operation for a DOM context.
	 *
	 * @param	name	Filename URL for root of BDOM document to load.
     * @throws  DOMException if file cannot be loaded
	 */
	public
	void load( String name )
	{
		final int exception = DOMException.getExceptionCodeFromNative( doLoad( name ) );
		if ( exception != 0 ) throw new DOMException( exception );
	}

	public
	void setListener( DocumentEventListener listen )
	{
		this.listener = listen;
	}

	/* ******************************************************************** */

	/**
	 * Protect a Document from content updates.
     * @throws DOMException if item cannot be locked.
	 */
	public
	void lock()
	{
		final int exception = DOMException.getExceptionCodeFromNative( doLock() );
		if ( exception != 0 ) throw new DOMException( exception );
	}

	/**
	 * Allow a Document to act on incoming content updates.
     * @throws DOMException if item cannot be unlocked
	 */
	public
	void unlock()
	{
		final int exception = DOMException.getExceptionCodeFromNative( doUnlock() );
		if ( exception != 0 ) throw new DOMException( exception );
	}

	/* ******************************************************************** */

	/**
	 * Check to see if this DOM Document is still loading data
     * @throws DOMException if there is a loading problem
	 */
	public 
	boolean isLoading()
	{
		final Boolean	rc = new Boolean(false);
		final int exception = DOMException.getExceptionCodeFromNative( isLoading(rc) );
		if ( exception != 0 ) throw new DOMException( exception );
		return rc.booleanValue();
	}

	/**
	 * Perform a flush operation removing any DOM module which has a zero
	 * Node reference count, or is loading.
     * @throws DOMException if there is a flushing problem
	 */
	public 
	void flush()
	{
		final int exception = DOMException.getExceptionCodeFromNative( doFlush() );
		if ( exception != 0 ) throw new DOMException( exception );
	}

	/* ******************************************************************** */

	/**
	 * Attempt to get the root element node for a given document.
	 *
	 * @return	Either a valid document element, or null.
     * @throws DOMException if an invalid element is supplied
	 */
    public 
	Node getDocumentElement()
	{
    	final Integer	rc	=	new Integer( -1 );
		final int exception = DOMException.getExceptionCodeFromNative( getDocumentElement(rc) );
		if ( exception != 0 ) throw new DOMException( exception );
		return new Node( nativeReference, rc.intValue() );
	}

	/**
	 * From the index, get a list of all elements across all data modules which have
	 * the given tag name. Note that the resulting list can span multiple modules
	 * and that these modules may not be in memory at the time an item() request is
	 * made.
	 *
	 * @param	tagname		The name of the tag to search for.
	 * @return	A nodelist.
     * @throws DOMException if an invalid TAG name is requested
	 */
    public 
	NodeList getElementsByTagName(String tagname)
	{
    	final Integer	rc	=	new Integer( -1 );
		final int exception = DOMException.getExceptionCodeFromNative( getElementsByTagName(tagname,rc) );
		if ( exception != 0 ) throw new DOMException( exception );
		return new NodeList( nativeReference, rc.intValue() );
	}

	/**
	 * Get an element from it's ID as stored in the Index file. 
	 * @param	elementId	
     * @throws DOMException if an invalid element ID is requested
	 */
    public 
	Node getElementById(String elementId)
	{
    	final Integer	rc	=	new Integer( -1 );
		final int exception = DOMException.getExceptionCodeFromNative( getElementById(elementId,rc) );
		if ( exception != 0 ) throw new DOMException( exception );

		if ( rc.intValue() == 0 ) 
		{
			return null;
		} else {
			return new Node( nativeReference, rc.intValue() );
		}
	}

	/**
	 * Get the amount of memory in bytes used by the bDom engine for it's own
	 * data management in this context.
     * @throws DOMException if there are problems getting memory usage
	 */
	public
	int getInternalMemoryUsage()
	{
		final Integer	rc	=	new Integer( -1 );
		final int exception = DOMException.getExceptionCodeFromNative( getInternalMemoryUsage(rc) );
		if ( exception != 0 ) throw new DOMException( exception );
		return rc.intValue();
	}

	/**
	 * Get the amount of memory in bytes used by the bDom engine for storing
	 * binary modules in this context.
     * @throws DOMException  if there are problems getting memory usage
	 */
	public
	int getModuleMemoryUsage()
	{
		final Integer	rc	=	new Integer( -1 );
		final int exception = DOMException.getExceptionCodeFromNative( getModuleMemoryUsage(rc) );
		if ( exception != 0 ) throw new DOMException( exception );
		return rc.intValue();
	}


}

//[FEATURE_BDOM_END]//