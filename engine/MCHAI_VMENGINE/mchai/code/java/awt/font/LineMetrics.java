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
*  Project Name        :  Krakatoa 2
*  Task/Module Name    :  java.awt.font.LineMetrics object implementation
*  File Name           :  LineMetrics.java
*  Author              :  Steve Coul
*  Originated          :  Steve Coul
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.1  $$Author:   Couls  $$Date:   28 Mar 2002 16:05:28  $
*
******************************************************************************/

package java.awt.font;

/**
 * The <code>LineMetrics</code> class allows access to the
 * metrics needed to layout characters along a line
 * and to layout of a set of lines.  A <code>LineMetrics</code>
 * object encapsulates the measurement information associated
 * with a run of text.
 * <p>
 * Fonts can have different metrics for different ranges of
 * characters.  The <code>getLineMetrics</code> methods of
 * {@link java.awt.Font Font} take some text as an argument
 * and return a <code>LineMetrics</code> object describing the
 * metrics of the initial number of characters in that text, as
 * returned by {@link #getNumChars}.
 *
 * <h3>Interfaces not implemented</h3>
 *
 * <p> none </p>
 *
 * <h3>SuperClasses not implemented</h3>
 *
 * <p> none </p>
 *
 * <h3>Local Methods not implemented</h3>
 *
 * <li><code>float getAscent()</code></li>
 * <li><code>float getDescent()</code></li>
 * <li><code>float getLeading()</code></li>
 * <li><code>float getHeight()</code></li>
 * <li><code>float[] getBaselineOffsets()</code></li>
 * <li><code>float getStrikethroughOffset()</code></li>
 * <li><code>float getStrikethroughThickness()</code></li>
 * <li><code>float getUnderlineOffset()</code></li>
 * <li><code>float getUnderlineThickness()</code></li>
 *
 * <h3>NDS Specific Methods Added</h3>
 *
 * <p> none </p>
 *
 */

public abstract
class LineMetrics
{

	public 
	LineMetrics()
	{
	}

    /**
     * Returns the number of characters in the text whose
     * metrics are encapsulated by this <code>LineMetrics</code>
     * object.
     * @return the number of characters in the text with which
     *         this <code>LineMetrics</code> was created.
     */
    public abstract int getNumChars();

    /**
     * Returns the baseline index of the text.
     * The index is one of 
     * {@link java.awt.Font#ROMAN_BASELINE ROMAN_BASELINE},
     * {@link java.awt.Font#CENTER_BASELINE CENTER_BASELINE}, 
     * {@link java.awt.Font#HANGING_BASELINE HANGING_BASELINE}.
     * @return the baseline of the text.
     */
	public abstract int getBaseLineIndex();

}
