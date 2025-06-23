//[FEATURE_XMLDOM_PARSER_START]//
/*****************************************************************************
*  Copyright (c) 2010  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  NDS Java Platform
*  Task/Module Name    :  XMLParser - Document Object Module (DOM)
*  File Name           :  Document.java
*  Author              :  Mazahir Andaleeb
*  Originated          :  Mazahir Andaleeb
*
******************************************************************************/

package com.nds.core.epg.xmlparser.dom;

/**
 * <p>
 *   The class <code>Document</code> provides the root class for accessing
 *   the XML data.
 * </p>
 *
 */

public final
class Document
{
    private
    int         nativeReference             =   0;

    /* ******************************************************************** */

    private native  short   natConstructor();
    private native  void    natDispose();
    private native  short   natDoLoadDataContent( byte[] xmldata );
    private native  short   natDoLoadDataFile( com.nds.core.CoreFile xmlCoreFile );
    private native  short   natGetDocumentElement( Integer rc );
    private native  short   natGetElementsByTagName( String name, Integer rc );
    private native  short   natGetInternalMemoryUsage( Integer rc );

    /* ******************************************************************** */

    /**
     * Default constructor.
     */
    public
    Document()
    {
    	final int exception = DOMException.getExceptionCodeFromNative( natConstructor() );
		if ( exception != 0 )
			throw new DOMException( exception );
    }

    /**
     * Creates a Document object with the supplied XML data content.
     *
     * @param	xmldata     XML Data.
     * @return  Nothing.
     */
    public
    Document( byte[] xmldata )
    {
        this();
        load( xmldata );
    }

    /**
     * Creates a Document object with the supplied XML File.
     *
	 * @param	xmlCoreFile     XML CoreFile.
     * @return  Nothing.
     */
    public
    Document( com.nds.core.CoreFile xmlCoreFile )
    {
        this();
        load( xmlCoreFile );
    }

    /**
     * This is a destructor. It should be called by the
     * application when the given object is no longer required.
     */
    public
    void finalize()
    {
        natDispose();
    }


	/**
	 * Loads the XML data.
	 *
	 * @param	xmldata     XML Data.
     * @throws  DOMException if xml data cannot be loaded
	 */
	public
	void load( byte[] xmldata )
	{
		final int exception = DOMException.getExceptionCodeFromNative( natDoLoadDataContent( xmldata ) );
		if ( exception != 0 )
			throw new DOMException( exception );
	}


	/**
	 * Loads the XML CoreFile.
	 *
	 * @param	xmlCoreFile  Acquired XML Corefile.
     * @throws  DOMException if file cannot be loaded
	 */
	public
	void load( com.nds.core.CoreFile xmlCoreFile )
	{
		final int exception = DOMException.getExceptionCodeFromNative( natDoLoadDataFile( xmlCoreFile ) );
		if ( exception != 0 )
			throw new DOMException( exception );
	}

    /* ******************************************************************** */

    /**
     * Returns the root node for a given document.
     *
     * @return  Either a valid document element, or null.
     * @throws DOMException if anything goes wrong.
     */
    public
    Node getDocumentElement()
    {
    	final Integer rc  =   new Integer( -1 );
        final int exception = DOMException.getExceptionCodeFromNative( natGetDocumentElement(rc) );
        if ( exception == 0 )
        {
        	return new Node( nativeReference, rc.intValue() );
		}
		else if( exception == DOMException.ERR_XMLDOM_DATA_NOT_AVAILABLE )
		{
			return null;
		}
		else
		{
			throw new DOMException( exception );
		}
    }

    /**
     *  Returns a NodeList of all Elements that match the given tag name
     *  in the order in which they were encountered in a preorder
     *  traversal of the Document tree.
     *
     * @param   tagname     The name of the tag to search for.
     * @return  Either a valid nodelist or null.
     * @throws DOMException if anything goes wrong.
     */
    public
    NodeList getElementsByTagName(String tagname)
    {
    	final Integer rc  =   new Integer( -1 );
        final int exception = DOMException.getExceptionCodeFromNative( natGetElementsByTagName(tagname,rc) );
        if ( exception == 0 )
        {
        	return new NodeList( nativeReference, rc.intValue() );
		}
		else if( exception == DOMException.ERR_XMLDOM_DATA_NOT_AVAILABLE )
		{
			return null;
		}
		else
		{
			throw new DOMException( exception );
		}
    }

    /**
     * Get the amount of memory in bytes used by the XML DOM Parser for this document.
     * @throws DOMException if there are problems getting memory usage.
     */
    public
    int getInternalMemoryUsage()
    {
    	final Integer rc  =   new Integer( -1 );
        final int exception = DOMException.getExceptionCodeFromNative( natGetInternalMemoryUsage(rc) );
        if ( exception != 0 )
			throw new DOMException( exception );
        return rc.intValue();
    }

}
//[FEATURE_XMLDOM_PARSER_END]//
