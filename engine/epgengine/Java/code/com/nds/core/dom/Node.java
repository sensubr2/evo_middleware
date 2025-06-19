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
*  File Name           :  Node.java
*  Author              :  Steve Coul
*  Originated          :  Steve Coul
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.5  $$Author:   avinashp  $$Date:   18 Jan 2007 18:51:10  $
* 
******************************************************************************/
package com.nds.core.dom;
//[FEATURE_BDOM_START]//


/**
 * <p>
 *   The class <code>Node</code> is the base class for all document elements. 
 * </p>
 *
 * <p>
 *   Specific types of node have subclasses of the Node object.
 * </p>
 *
 * @author Steve Coul (NDS)
 * @version 2.0
 */

public class Node 
{
    /* ********************************************************************** */

    private
    int         domContext      =   -1;

    private
    int         nativeReference =   -1;

    /* ******************************************************************** */

    private native  void    setFinalizer();
    private native  void    dispose();
    private native  short   getNodeName( byte[] array );
    private native  String  getNodeNameString();
    private native  short   getNodeValue( byte[] array ); // Redundant native call but required for backwards compatibility
    private native  short   getNodeValueAndLength( byte[] array, Integer arraySize );
    private native  short   getAttributeNode( String name, Integer rc);
    private native  short   getParent( Integer rc);
    private native  short   getFirstChild( Integer rc);
    private native  short   getLastChild( Integer rc);
    private native  short   getPrevious( Integer rc);
    private native  short   getNext( Integer rc);
    private native  short   getTextLength( Integer rc );
    private native  short   getType( Integer rc );
    private native  short   hasChildren( Boolean rc );
    private native  short   getChildren( Integer rc );
    private native  short   getAttributes( Integer rc );

    /* ******************************************************************** */

    /** This value for a NodeType, indicates an Element Node used for navigation. */
    public static final int ELEMENT_NODE                    =   1;

    /** This value for a NodeType, indicates an Attribute Node. */
    public static final int ATTRIBUTE_NODE              =   2;

    /** This value for a NodeType, indicates Text Data node. */
    public static final int TEXT_NODE                       =   3;

    /** This value for a NodeType, is not used in the NDS implementation. */
    public static final int CDATA_SECTION_NODE          =   4;

    /** This value for a NodeType, is not used in the NDS implementation. */
    public static final int ENTITY_REFERENCE_NODE           =   5;

    /** This value for a NodeType, is not used in the NDS implementation. */
    public static final int ENTITY_NODE                 =   6;

    /** This value for a NodeType, is not used in the NDS implementation. */
    public static final int PROCESSING_INSTRUCTION_NODE =   7;

    /** This value for a NodeType, is not used in the NDS implementation. */
    public static final int COMMENT_NODE                    =   8;

    /** This value for a NodeType, indicates a document root element Node. */
    public static final int DOCUMENT_NODE                   =   9;

    /** This value for a NodeType, is not used in the NDS implementation. */
    public static final int DOCUMENT_TYPE_NODE          =   10;

    /** This value for a NodeType, is not used in the NDS implementation. */
    public static final int DOCUMENT_FRAGMENT_NODE      =   11;

    /** This value for a NodeType, is not used in the NDS implementation. */
    public static final int NOTATION_NODE                   =   12;

    /* ********************************************************************** */

    /**
     * A default constructor used to allocate array space. An object created
     * with this constructor is not directly useable.
     */
    public
    Node()
    {
        domContext      =   -1;
        nativeReference =   -1;
    }

    /**
     * The constructor used from within the implementation of this package to
     * create useable instances of a Node object.
     * 
     * @param   nativeReference     The native DOM context passed down by the creator.
     */
    Node( int nativeReference, int nativeReference2 )
    {
        setFinalizer();
        domContext = nativeReference;
        this.nativeReference = nativeReference2;
    }

    /**
     * The class finalizer. Must be explicitly invoked by the app programmer when
     * an object is no longer required.
     */
    public
    void finalize()
    {
        dispose();
    }

    /* ********************************************************************** */

    /**
     * Get the text name of the node. The actual return string is dependant on
     * the node type.<br>
     * <I>Attributes</I>, the name of the attribute<br>
     * <I>CData/Text</I>, the string "#cdata-section"<br>
     * <I>Elements</I>, the tag name<br>
     * @return  A text string or null.
     * @throws  DOMException if string cannot be returned
     */
    public 
    String getNodeName()
    {
        return getNodeNameString();
    }

    /**
     * Get the text value of the node. The actual return string is dependant on
     * the node type.<br>
     * <I>CData/Text</I>, the text string associated with this node.<br>
     * <I>Attributes</I>, the attribute value as a string.<br>
     * <I>Others</I>, nothing, illegal type.<br>
     * @return  A text string or null.
     */
    public 
    String getNodeValue() throws DOMException
    {
    	final byte[] v = getBinaryNodeValue();
        final com.nds.core.util.UTF8String    s = new com.nds.core.util.UTF8String( v, v.length );
        return s.toString();
    }

    /**
     * Get a binary node value.
     * @throws  DOMException if String is too long
     */
    public
    byte[] getBinaryNodeValue() throws DOMException
    {
        byte[]  dataArray   =   null;
        byte[]  returnArray =   null;
        int     dataArraySize   =   0;
        int     exception   =   0;
        Integer  returnArraySize;
    
        // SK 180303 CQ17628
        // We cannot get the sizeof a node without getting the entire data. We can only find out the full 
        // data length by requesting more than there is.
        // Once we have managed to acquire the data we then need to reduce the size of the array to the 
        // correct size to avoid spurious lengths being returned to the user.

        do
        {
            dataArraySize+=1024;
            dataArray = new byte[ dataArraySize ];
            returnArraySize = new Integer(dataArraySize);

            exception = DOMException.getExceptionCodeFromNative( getNodeValueAndLength( dataArray, returnArraySize ) );
        } while ( exception == DOMException.STRING_TOO_BIG );

        if ( exception != 0 ) 
        {
            throw new DOMException( exception );
        }

        /* Shorten array to correct length */
        if ( returnArraySize.intValue()  < dataArraySize )
        {
            returnArray = new byte[ returnArraySize.intValue()  ];
            System.arraycopy( dataArray, 0, returnArray, 0, returnArraySize.intValue()  );
        }

        return returnArray;
    }       

    /**
     * Get the node type constant for this node. In the NDS implementation, a return of 0
     * means inconclusive or special case.
     * @return NodeType field
     * @throws DOMException if there is a problem finding the type of a node.
     */
    public 
    int getNodeType()
    {
    	final Integer rc  =   new Integer( 0 );
        final int exception = DOMException.getExceptionCodeFromNative( getType(rc) );
        if ( exception != 0 ) throw new DOMException( exception );
        return rc.intValue();
    }

    /**
     * Get the parent (if any) of the current node.
     * @return  A new node reference or null.
     * @throws DOMException if the parent node cannot be obtained.
     */
    public 
    Node getParentNode()
    {
    	final Integer rc  =   new Integer( -1 );
        final int exception = DOMException.getExceptionCodeFromNative( getParent(rc) );
        if ( exception != 0 ) throw new DOMException( exception );
        if ( rc.intValue() == 0 ) 
        {
            return null;
        } else {
            return new Node( domContext, rc.intValue() );
        }
    }

    /**
     * Get a list of all the children of the current node.
     * @return Either a nodelist, or when an error occurs a NULL pointer.
     * @throws DOMException if child nodes cannot be obtained
     */
    public 
    NodeList getChildNodes()
    {
    	final Integer rc  =   new Integer( -1 );
        final int exception = DOMException.getExceptionCodeFromNative( getChildren(rc) );
        if ( exception != 0 ) throw new DOMException( exception );
        return new NodeList( domContext, rc.intValue() );
    }

    /**
     * Get the first child (if any) of the current node.
     * @return  A new node reference or null.
     * @throws DOMException first child node cannot be obtained.
     */
    public 
    Node getFirstChild()
    {
    	final Integer rc  =   new Integer( -1 );
        final int exception = DOMException.getExceptionCodeFromNative( getFirstChild(rc) );
        if ( exception != 0 ) throw new DOMException( exception );
        if ( rc.intValue() == 0 ) 
        {
            return null;
        } else {
            return new Node( domContext, rc.intValue() );
        }
    }

    /**
     * Get the last child (if any) of the current node.
     * @return  A new node reference or null.
     * @throws DOMException if last child node cannot be obtained
     */
    public 
    Node getLastChild()
    {
    	final Integer rc  =   new Integer( -1 );
        final int exception = DOMException.getExceptionCodeFromNative( getLastChild(rc) );
        if ( exception != 0 ) throw new DOMException( exception );
        if ( rc.intValue() == 0 ) 
        {
            return null;
        } else {
            return new Node( domContext, rc.intValue() );
        }
    }

    /**
     * Get the previous sibling (if any) of the current node.
     * @return  A new node reference or null.
     * @throws DOMException if previous node cannot be obtained
     */
    public 
    Node getPreviousSibling()
    {
    	final Integer rc  =   new Integer( -1 );
        final int exception = DOMException.getExceptionCodeFromNative( getPrevious(rc) );
        if ( exception != 0 ) throw new DOMException( exception );
        if ( rc.intValue() == 0 ) 
        {
            return null;
        } else {
            return new Node( domContext, rc.intValue() );
        }
    }

    /**
     * Get the next sibling (if any) of the current node.
     * @return  A new node reference or null.
     * @throws DOMException if next node cannot be obtained
     */
    public 
    Node getNextSibling()
    {
    	final Integer rc  =   new Integer( -1 );
        final int exception = DOMException.getExceptionCodeFromNative( getNext(rc) );
        if ( exception != 0 ) throw new DOMException( exception );
        if ( rc.intValue() == 0 ) 
        {
            return null;
        } else {
            return new Node( domContext, rc.intValue() );
        }
    }

    /**
     * Get a named-node-map containing the list of attributes associated with the
     * current element.
     * @throws DOMException if attributes cannot be obtained
     */
    public 
    NamedNodeMap getAttributes()
    {
    	final Integer rc  =   new Integer( -1 );
        final int exception = DOMException.getExceptionCodeFromNative( getAttributes(rc) );
        if ( exception != 0 ) throw new DOMException( exception );
        return new NamedNodeMap( domContext, rc.intValue() );
    }

    /**
     * Test to see if the current node has any children.
     * @return  TRUE or FALSE
     * @throws DOMException if the presence of child nodes cannot be asertained.
     */
    public 
    boolean hasChildNodes()
    {
    	final Boolean rc  =   new Boolean( false );
        final int exception = DOMException.getExceptionCodeFromNative( hasChildren(rc) );
        if ( exception != 0 ) throw new DOMException( exception );
        return rc.booleanValue();
    }

    /**
     * Get the length of the text if this is a text data node.
     * @return  length of text or 0 if called on a non-text node.
     * @throws DOMException if the text length cannot be obtained
     */
    public 
    int getLength()
    {
    	final Integer rc  =   new Integer( 0 );
        final int exception = DOMException.getExceptionCodeFromNative( getTextLength(rc) );
        if ( exception != 0 ) throw new DOMException( exception );
        return rc.intValue();
    }

    /**
     * Get the value of the named attribute if it exists, otherwise return null.
     * @param   name        Name of attribute to query from this node.
     */
    public 
    String getAttribute(String name)
    {
    	final Node n = getAttributeNode( name );
        if ( n == null )
        {
            return null;
        } else {
            return n.getNodeValue();
        }
    }

    /**
     * Get the binary value of the named attribute if it exists, otherwise return null.
     * @param   name        Name of attribute to query from this node.
     */
    public 
    byte[] getBinaryAttribute(String name)
    {
    	final Node n = getAttributeNode( name );
        if ( n == null )
        {
            return null;
        } else {
            return n.getBinaryNodeValue();
        }
    }

    /**
     * Get an attribute node by name, returns null if the named attribute does not exist.
     * @throws DOMException if there are problems obtaining the attribute node
     */
    public 
    Node getAttributeNode(String name)
    {
    	final Integer rc  =   new Integer( -1 );
        final int exception = DOMException.getExceptionCodeFromNative( getAttributeNode(name,rc) );
        if ( exception != 0 ) throw new DOMException( exception );
        if ( rc.intValue() == 0 ) 
        {
            return null;
        } else {
            return new Node( domContext, rc.intValue() );
        }
    }


}
//[FEATURE_BDOM_END]//