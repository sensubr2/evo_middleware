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
*  File Name           :  Node.java
*  Author              :  Sujay B
*  Originated          :  Sujay B
*
******************************************************************************/

package com.nds.core.epg.xmlparser.dom;


/**
 * <p>
 *   The class <code>Node</code> is the base class for all document elements.
 * </p>
 *
 * <p>
 *   Specific types of node have subclasses of the Node object.
 * </p>
 *
 */

public class Node
{
    /* ********************************************************************** */

    private
    int         domContext      =   0;

    private
    int         nativeReference =   0;

    /* ******************************************************************** */
    private native  void    natConstructor();
    private native  void    natDispose();
    private native  String  natGetNodeNameString();
    private native  String  natGetNodeValue();
    private native  short   natGetAttributeNode( String name, Integer rc);
    private native  short   natGetParent( Integer rc);
    private native  short   natGetFirstChild( Integer rc);
    private native  short   natGetLastChild( Integer rc);
    private native  short   natGetPrevious( Integer rc);
    private native  short   natGetNext( Integer rc);
    private native  short   natGetType( Integer rc );
    private native  short   natHasChildren( Boolean rc );
    private native  short   natGetChildren( Integer rc );
    private native  short   natGetAttributes( Integer rc );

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
    public static final int NOTATION_NODE               =   12;

    /* ********************************************************************** */

    /**
     * A default constructor used to allocate array space. An object created
     * with this constructor is not directly useable.
     */
    private
    Node()
    {
		natConstructor();
    }

    /**
     * The constructor used from within the implementation of this package to
     * create useable instances of a Node object.
     *
     * @param   domContext		    The native DOM context passed down by the creator.
     * @param   nativeReference     The native Node Reference passed down by the creator.
     */

    Node( int domContext, int nativeReference )
    {
        this.domContext = domContext;
        this.nativeReference = nativeReference;
		natConstructor();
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

    /* ********************************************************************** */

    /**
     * Get the text name of the node. The actual return string is dependant on
     * the node type.<br>
     * The Name String length should not be more than 4k.<br>
     * <I>Attributes</I>, the name of the attribute<br>
     * <I>CData/Text</I>, the string "#cdata-section"<br>
     * <I>Elements</I>, the tag name<br>
     * @return  A text string or null.
     */
    public
    String getNodeName()
    {
        return natGetNodeNameString();
    }

    /**
     * Get the text value of the node. The actual return string is dependant on
     * the node type.<br>
     * Nde Value String length should not be more than 4k.<br>
     * <I>CData/Text</I>, the text string associated with this node.<br>
     * <I>Attributes</I>, the attribute value as a string.<br>
     * <I>Others</I>, nothing, illegal type.<br>
     * @return  A text string or null.
     */
    public
    String getNodeValue()
    {
    	final String s = natGetNodeValue();
		if( s != null)
		{
			final byte[] v = s.getBytes();
			final com.nds.core.util.UTF8String    ss = new com.nds.core.util.UTF8String( v, v.length );
			return ss.toString();
		}
		return null;
    }


    /**
     * Get the node type constant for this node.
     * @return NodeType field
     * @throws DOMException if there is a problem finding the type of a node.
     */
    public
    int getNodeType()
    {
    	final Integer rc  =   new Integer( 0 );
        final int exception = DOMException.getExceptionCodeFromNative( natGetType(rc) );
        if ( exception != 0 )
        	throw new DOMException( exception );
        return rc.intValue();
    }

    /**
     * Get the parent (if any) of the current node.
     * @return  A new node reference to the parent node or null if the node has no parent.
     * @throws DOMException if there is any problem in obtaining parent node.
     */
    public
    Node getParentNode()
    {
    	final Integer rc  =   new Integer( -1 );
        final int exception = DOMException.getExceptionCodeFromNative( natGetParent(rc) );
        if ( exception != 0 )
        	throw new DOMException( exception );
        if ( rc.intValue() == 0 )
        {
            return null;
        } else {
            return new Node( domContext, rc.intValue() );
        }
    }

    /**
     * Get a list of all the children of the current node.
     * @return Either a nodelist or null if the node has no children.
     * @throws DOMException if there is any problem in obtaining child nodes.
     */
    public
    NodeList getChildNodes()
    {
    	final Integer rc  =   new Integer( -1 );
        final int exception = DOMException.getExceptionCodeFromNative( natGetChildren(rc) );
        if ( exception != 0 )
        	throw new DOMException( exception );
        if ( rc.intValue() == 0 )
        {
            return null;
        } else {
        	return new NodeList( domContext, rc.intValue() );
		}
    }

    /**
     * Get the first child (if any) of the current node.
     * @return  A new node reference to the first child node or null if the node has no children.
     * @throws DOMException if there is any problem in obtaining first child node.
     */
    public
    Node getFirstChild()
    {
    	final Integer rc  =   new Integer( -1 );
        final int exception = DOMException.getExceptionCodeFromNative( natGetFirstChild(rc) );
        if ( exception != 0 )
        	throw new DOMException( exception );
        if ( rc.intValue() == 0 )
        {
            return null;
        } else {
            return new Node( domContext, rc.intValue() );
        }
    }

    /**
     * Get the last child (if any) of the current node.
     * @return  A new node reference to the last child node or null if the node has no children.
     * @throws DOMException if there is any problem in obtaining last child node.
     */
    public
    Node getLastChild()
    {
    	final Integer rc  =   new Integer( -1 );
        final int exception = DOMException.getExceptionCodeFromNative( natGetLastChild(rc) );
        if ( exception != 0 )
        	throw new DOMException( exception );
        if ( rc.intValue() == 0 )
        {
            return null;
        } else {
            return new Node( domContext, rc.intValue() );
        }
    }

    /**
     * Get the previous sibling (if any) of the current node.
     * @return  A new node reference to the previous sibling or null if no such node exists.
     * @throws DOMException if there is any problem in obtaining previous sibling node.
     */
    public
    Node getPreviousSibling()
    {
    	final Integer rc  =   new Integer( -1 );
        final int exception = DOMException.getExceptionCodeFromNative( natGetPrevious(rc) );
        if ( exception != 0 )
        	throw new DOMException( exception );
        if ( rc.intValue() == 0 )
        {
            return null;
        } else {
            return new Node( domContext, rc.intValue() );
        }
    }

    /**
     * Get the next sibling (if any) of the current node.
     * @return  A new node reference to the next sibling or null if no such node exists.
     * @throws DOMException if there is any problem in obtaining next sibling node.
     */
    public
    Node getNextSibling()
    {
    	final Integer rc  =   new Integer( -1 );
        final int exception = DOMException.getExceptionCodeFromNative( natGetNext(rc) );
        if ( exception != 0 )
        	throw new DOMException( exception );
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
     * @return  A new NamedNodeMap containing the list of attributes associated with the
     * current element or null if no attributes.
     * @throws DOMException if there is any problem in obtaining attributes.
     */
    public
    NamedNodeMap getAttributes()
    {
    	final Integer rc  =   new Integer( -1 );
        final int exception = DOMException.getExceptionCodeFromNative( natGetAttributes(rc) );
        if ( exception != 0 )
        	throw new DOMException( exception );
        if ( rc.intValue() == 0 )
        {
            return null;
        } else {
            return new NamedNodeMap( domContext, rc.intValue() );
        }
    }

    /**
     * Test to see if the current node has any children.
     * @return  TRUE or FALSE
     * @throws DOMException if the presence of child nodes cannot be ascertained.
     */
    public
    boolean hasChildNodes()
    {
    	final Boolean rc  =   new Boolean( false );
        final int exception = DOMException.getExceptionCodeFromNative( natHasChildren(rc) );
        if ( exception != 0 )
        	throw new DOMException( exception );
        return rc.booleanValue();
    }

    /**
     * Get the value of the named attribute if it exists, otherwise return null.
     * @return  value of the named attribute if it exists.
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
     * Get an attribute node by name, returns null if the named attribute does not exist.
     * @return  named attribute node.
     * @throws DOMException if there are problems obtaining the attribute node.
     */
    public
    Node getAttributeNode(String name)
    {
    	final Integer rc  =   new Integer( -1 );
        final int exception = DOMException.getExceptionCodeFromNative( natGetAttributeNode(name,rc) );
        if ( exception == 0 )
        {
			return new Node( domContext, rc.intValue() );
		}
		else if ( exception == DOMException.ERR_XMLDOM_DATA_NOT_AVAILABLE)
		{
			return null;
		}
		else
		{
			throw new DOMException(exception);
		}
    }


}
//[FEATURE_XMLDOM_PARSER_END]//