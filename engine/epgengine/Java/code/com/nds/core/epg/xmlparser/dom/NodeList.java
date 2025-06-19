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
*  File Name           :  NodeList.java
*  Author              :  Sujay B
*  Originated          :  Sujay B
*
******************************************************************************/


package com.nds.core.epg.xmlparser.dom;

/**
 * <p>
 *   The class <code>NodeList</code> provides a list of candidate nodes which are
 *   accessible either by index. This is used to enumerate children of a given node.
 * </p>
 *
 */

public class NodeList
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

    /* ******************************************************************** */

    /**
     * A default constructor used to allocate array space. An object created
     * with this constructor is not directly useable.
     */
    private
    NodeList()
    {
    	natConstructor();
    }

    /**
     * The constructor used from within the implementation of this package to
     * create useable instances of a NodeList object.
     *
     * @param   nativeReference     The native DOM context passed down by the creator.
     */

    NodeList( int domContext, int nativeReference )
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
     * Get the index'th item from the nodelist.
     * @param   index   Zero based offset into the list for item to retreive.
     * @return  The associated node if it exists, otherwise null.
     * @throws  DOMException if any error occurs while getting indexed item.
     */
    public
    Node item(int index)
    {
    	final Integer rc  =   new Integer( -1 );
        final int exception = DOMException.getExceptionCodeFromNative( natGetItem(index, rc) );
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
     * @throws DOMException if any error occurs while querying for length.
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