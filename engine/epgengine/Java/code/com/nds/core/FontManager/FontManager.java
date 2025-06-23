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
 *  Task/Module Name    :  FontManager object implementation
 *  File Name           :  FontManager.java
 *  Author              :  Steve Coul
 *  Originated          :  Steve Coul
 *
 ******************************************************************************
 *
 *  Last Modification  (Ref. PVCS for Modification History)
 *  -------------------------------------------------------
 *  $Revision:   1.0  $$Author:   CoulS  $$Date:   Jul 22 2002 15:07:52  $
 *
 ******************************************************************************/

package com.nds.core.FontManager;

/* Internal object which implements FontDescription */

class FontDescriptionInternal extends FontDescription {
	private String faceName;

	private int pointSize;

	private int charSet;

	private int myIndex;

	private boolean dataValid;

	FontDescriptionInternal(int index) {
		myIndex = index;
		dataValid = false;
		FontManager.gatherFontDetails(this);
	}

	public String getName() {
		if (dataValid == false)
			throw new FontDescriptionUnavailableException();
		return new String(faceName);
	}

	public int getPointSize() {
		if (dataValid == false)
			throw new FontDescriptionUnavailableException();
		return pointSize;
	}

	public int getCharSet() {
		if (dataValid == false)
			throw new FontDescriptionUnavailableException();
		return charSet;
	}

	public boolean hasMoreElements() {
		boolean rc = false;
		if (dataValid) {
			rc = ((myIndex + 1) < FontManager.numberRegisteredFonts());
		}
		return rc;
	}

	public Object nextElement() {
		Object rc = null;
		if (hasMoreElements())
			rc = new FontDescriptionInternal(myIndex + 1);
		return rc;
	}
}

/**
 * This class is used to access the Font management interface.
 */
public final class FontManager {
	/* package */static native void gatherFontDetails(FontDescriptionInternal fd);

	/**
	 * Query the number of fonts registered.
	 */
	public static native int numberRegisteredFonts();

	private static native int registerFFS(com.nds.core.CoreFile cf,
			String name, int cs);

	private static native int nativeRegisterFont(com.nds.core.CoreFile cf,
			String name, int cs, int font_type);

	FontManager() {
		/* Default Constructor */
	}

	/**
	 * Register a new FFS (scalable) font.
	 * 
	 * @param cf
	 *            Loaded <code>CoreFile</code> object which contains the font
	 *            data. After registering the font - this file object <b>must
	 *            not be closed</b>.
	 * @param name
	 *            Text name to associate with this font - for lookup purposes.
	 * @param cs
	 *            Character set this font is encoded for. Valid values for this
	 *            parameter can be found in the <code>FontDescription</code>
	 *            object.
	 * @throws IllegalDownloadableFontException
	 *             if the font data is not a valid FFS font.
	 */
	public static void registerNewFFSFont(com.nds.core.CoreFile cf,
			String name, int cs) {
		final int code = registerFFS(cf, name, cs);
		if (code != 0)
			throw new IllegalDownloadableFontException();
	}

	/**
	 * Register a new (scalable) font.
	 * 
	 * @param cf
	 *            Loaded <code>CoreFile</code> object which contains the font
	 *            data. After registering the font - this file object <b>must
	 *            not be closed</b>.
	 * @param name
	 *            Text name to associate with this font - for lookup purposes.
	 * @param cs
	 *            Character set this font is encoded for. Valid values for this
	 *            parameter can be found in the <code>FontDescription</code>
	 *            object.
	 * @param fontType
	 *            Indicates the type of the font engine to be used to decode
	 *            this font. Valid values for this parameter can be found in the
	 *            {@link com.nds.core.FontManager.FontDescription} object.
	 * @throws IllegalDownloadableFontException
	 *             if the font data is not one of the supported font types.
	 */
	public static void registerNewFont(com.nds.core.CoreFile cf, String name,
			int cs, int fontType) {
		final int code = nativeRegisterFont(cf, name, cs, fontType);
		if (code != 0)
			throw new IllegalDownloadableFontException();
	}

	/**
	 * Get an enumerated list describing registered fonts.
	 * 
	 * @return <code>FontDescription</code> object describing the first
	 *         registered font in the list.
	 */
	public static FontDescription getRegisteredFontList() {
		FontDescription rc = null;
		if (numberRegisteredFonts() > 0)
			rc = new FontDescriptionInternal(0);
		return rc;
	}

}
