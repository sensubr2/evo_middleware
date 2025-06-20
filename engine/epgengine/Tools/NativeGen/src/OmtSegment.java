/*
   (c) Copyright 1997-2000  Hewlett-Packard Company. All rights reserved.

   The contents of this software are proprietary and confidential to 
   the Hewlett-Packard Company. Use of this information is to be in
   accordance with the terms of the license agreement you entered 
   into with Hewlett-Packard. Individuals having access to this
   software are responsible for maintaining the confidentiality of
   the content and for keeping the software secure when not in use.  
   Transfer to any party is strictly forbidden other than as expressly 
   permitted in writing by Hewlett-Packard Company.  Unauthorized 
   transfer to or possession by any unauthorized party may be a 
   criminal offense.
   
   HEWLETT-PACKARD MAKES NO WARRANTIES EITHER EXPRESS OR IMPLIED, 
   INCLUDING BUT NOT LIMITED TO THE IMPLIED WARRANTIES OF MERCHANTABILITY, 
   FITNESS FOR A PARTICULAR PURPOSE, OR NON-INFRINGEMENT. HEWLETT-PACKARD
   SHALL NOT BE LIABLE FOR ANY DAMAGES SUFFERED BY LICENSEE AS A RESULT 
   OF USING, MODIFYING OR DISTRIBUTING THIS SOFTWARE OR ITS DERIVATIVES.
   
                HEWLETT-PACKARD COMPANY
                3000 Hanover St.
                Palo Alto, CA  94304
*/

public class OmtSegment {

	// Constructors

	OmtSegment(ClassFile theIntf, int start, int len) {
		// Actually, the only thing we need to romize is the index
		// of the class. This way, an OmtSegment only needs to
		// take 4 bytes instead of 8.
		theInterface = theIntf;
		omt_start_index = start;
		// Why is the length needed?
		omt_length = len;
	}

	OmtSegment(OmtSegment other) {
		theInterface = other.theInterface;
		omt_start_index = other.omt_start_index;
		omt_length = other.omt_length;
	}

	// Public methods

	// Accessor methods

	public ClassFile getInterface() {
		return theInterface;
	}

	public int getStart() {
		return omt_start_index;
	}

	public int getLength() {
		return omt_length;
	}

	// Protected fields

	protected ClassFile theInterface;
	protected int omt_start_index;
	protected int omt_length;

}

