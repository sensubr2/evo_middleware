//[FEATURE_XMLDOM_PARSER_START]//
/*****************************************************************************
*  Copyright (c) 2001  : NDS Ltd.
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
*  File Name           :  NamedNodeMap.java
*  Author              :  Steve Coul
*  Originated          :  Steve Coul
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.3  $$Author:   mardella  $$Date:   Jun 13 2005 11:46:30  $
*
******************************************************************************/

package com.nds.core.epg.xmlparser.dom;

/**
 * <p>
 *   The class <code>NamedNodeMap</code> provides a list of candidate nodes
 *   which are accessible either by index or by name. This is used to enumerate
 *   attributes of a given node.
 * </p>
 *
 */

public class NamedNodeMap
{

    /* ********************************************************************** */

    private
    int         domContext      =   0;

    private
    int         nativeReference =   0;

    /* ******************************************************************** */

    private native  void    natConstructor();
    private native  void    natDispose();
    private native  short   natGetLength( Integer rc );
    private native  short   natGetItem( int index, Integer rc );
    private native  short   natGetNamedItem( String name, Integer rc );

    /* ******************************************************************** */

    /**
     * A default constructor used to allocate array space. An object created
     * with this constructor is not directly useable.
     */
    private
    NamedNodeMap()
    {
		natConstructor();
    }

    /**
     * The constructor used from within the implementation of this package to
     * create useable instances of a NamedNodeMap object.
     *
     * @param   nativeReference     The native DOM context passed down by the creator.
     */
    NamedNodeMap( int domContext, int nativeReference )
    {
		this.domContext = domContext;
		this.nativeReference = nativeReference;
		natConstructor();
    }

    /**
     * The class finalizer. Must be explicitly invoked by the app programmer when
     * an object is no longer required.
     */
    public
    void finalize()
    {
        natDispose();
    }

    /* ********************************************************************** */

    /**
     * Get an item from the node map by name. If the named entry does not exist
     * return null.
     *
     * @param   name    Name of item node to acquire.
     * @return  A Node object or null.
     * @throws  DOMException if any error occurs while getting named item.
     */
    public
    Node getNamedItem(String name)
    {
    	final Integer rc  =   new Integer( -1 );
        final int exception = DOMException.getExceptionCodeFromNative( natGetNamedItem(name, rc) );
        if ( exception != 0 ) throw new DOMException( exception );

        if ( rc.intValue() == 0 )
        {
            return null;
        } else {
            return new Node( domContext, rc.intValue() );
        }
    }

   /**
     * Get the index'th item from the nodelist.
     * @param   index   Zero based offset into the list for item to retreive.
     * @return  The associated node if it exists, otherwise null.
     * @throws  DOMException if any error occurs in getting the indexed item.
     */
    public
    Node item(int index)
    {
    	final Integer rc  =   new Integer( -1 );
        final int exception = DOMException.getExceptionCodeFromNative( natGetItem(index,rc) );
        if ( exception != 0 ) throw new DOMException( exception );

        if ( rc.intValue() == 0 )
        {
            return null;
        } else {
            return new Node( domContext, rc.intValue() );
        }
    }

    /**
     * Get the number of Node entires in the current list.
     * @return     The associated node length.
     * @throws     DOMException if any error occurs while getting length.
     */
    public
    int getLength()
    {
    	final Integer rc  =   new Integer( 0 );
        final int exception = DOMException.getExceptionCodeFromNative( natGetLength(rc) );
        if ( exception != 0 ) throw new DOMException( exception );
        return rc.intValue();
    }

}
//[FEATURE_XMLDOM_PARSER_END]//