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

import java.io.*;
import java.util.*;

class AbsoluteRef  {
	int index;
	Segment s;
	int offset;

	AbsoluteRef (Segment s, int offset, int index) {
		this.s = s;
		this.offset = offset;
		this.index = index;
	}

	public String toString () {
		return s.id + ":" + offset;
	}

	public boolean equals (Object o) {
		if (o instanceof AbsoluteRef)
			if (((AbsoluteRef) o).s == s &&
				((AbsoluteRef) o).offset == offset)
				return true;

		return false;
	}

	public int delta (AbsoluteRef r, SegmentList l) {
		return delta (this, r, l);
	}

	/* segs must be ordered on id */
	public static int delta (AbsoluteRef r1, AbsoluteRef r2, SegmentList l) {
		if (r1.s.id > r2.s.id ||
			(r1.s.id == r2.s.id && r1.offset > r2.offset)) {
			return -delta (r2, r1, l);
		}

		int size = 0;
		Segment s = r1.s;
		int offset = r1.offset;

		while (s.id < r2.s.id) {
			size += s.size (offset, s.length());

			s = l.segmentAt(s.id + 1);
			offset = 0;
		}

		size += r2.s.size (offset, r2.offset);

		return size;
	}
};

