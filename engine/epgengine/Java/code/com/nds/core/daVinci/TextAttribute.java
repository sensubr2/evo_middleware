
package com.nds.core.daVinci;

/**
 * The TextAttribute class is a final non instantial class.
 * The TextAttribute class defines attribute keys and attribute values used for text rendering.
 * TextAttribute instances are used as attribute keys to identify attributes in Canvas class handling text attributes. 
 * Other constants defined in this class are used as attribute values.
 *
 * 1.For each text attribute, the documentation describes:
 *  a.the type of their values,
 *  b.the valid values if there are limitations
 *  c.relevant constants
 *  d.the default effect if the attribute is absent (or has a null value).

 * 2.Types of Values
 *  a.The values of attributes must always be immutable.
 *  b.Where a list of limitations is given, any value outside of that set is reserved for future use, and ignored at present.
 */

public final class TextAttribute {


    /** The UNDERLINE text attribute. 
     * An embellishment added to the glyphs rendered by a font.
     */
    public static final TextAttribute UNDERLINE = new TextAttribute("underline");
    
    /**
    * The Constant UNDERLINE_ON indicates Standard underline below the baseline.
    */ 
    public static final Integer UNDERLINE_ON = new Integer(1);

    /**
    * The Constant UNDERLINE_OFF indicates the underline property to be disabled.
    */ 
    public static final Integer UNDERLINE_OFF = new Integer(0);
    
    /** The STRIKETHROUGH text attribute.
     * An embellishment added to the glyphs rendered by a font.
     */
    public static final TextAttribute STRIKETHROUGH = new TextAttribute("strikethrough");

    /** The Constant STRIKETHROUGH_ON indicates a single strikethrough.
     */
    public static final Boolean STRIKETHROUGH_ON = new Boolean(true);

    /** The Constant STRIKETHROUGH_OFF indicates the strikethrough property to be disabled.
     */
    public static final Boolean STRIKETHROUGH_OFF = new Boolean(false);

    /** The HORIZONTAL ALIGN text attribute. 
     * An embellishment added to the glyphs rendered by a font.
     */
    public static final TextAttribute HALIGN = new TextAttribute("halign");

    /** The VERTICAL ALIGN text attribute. 
     * An embellishment added to the glyphs rendered by a font.
     */
    public static final TextAttribute VALIGN = new TextAttribute("valign");

    /** The Constant LEFT_ALIGN indicates text rendered wrt left bound.
     */
    public static final Integer LEFT_ALIGN = new Integer(1);

    /** The Constant RIGHT_ALIGN indicates text rendered wrt right bound
     */
    public static final Integer RIGHT_ALIGN = new Integer(2);

    /** The Constant CENTER_ALIGN indicates CENTER ALIGNMENT and it varies depend on Vertical/Horizontal.
     */
    public static final Integer CENTER_ALIGN = new Integer(3);  

    /**
    * The Constant TOP_ALIGN indicates text rendered wrt top bound.
    */ 
    public static final Integer TOP_ALIGN = new Integer(1);
    
    /**
    * The Constant BOTTOM_ALIGN indicates text rendered wrt bottom bound.
    */ 
    public static final Integer BOTTOM_ALIGN = new Integer(2);

    /** The UNDERLINE_POSITION text attribute. 
     * Position is from the text base line.
     * An embellishment added to the glyphs rendered by a font.
     */
    public static final TextAttribute UNDERLINE_POSITION = new TextAttribute("underline_position");

    /** The UNDERLINE_THICKNESS text attribute. 
     * An embellishment added to the glyphs rendered by a font.
     */
    public static final TextAttribute UNDERLINE_THICKNESS = new TextAttribute("underline_thickness");
	
    public static final int INVALID_ATTRIBUTE     =   65535;

    protected TextAttribute(String name)
    {
        this.name = name;
    }

	/* Instantiates a new TextAttribute with the specified name.
	*
	* @param name the name of TextAttribute.
	*/
    private String name;
	
}

