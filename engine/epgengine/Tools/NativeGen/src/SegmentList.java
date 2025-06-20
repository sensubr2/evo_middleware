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

/* Instruction block */
class SegmentList extends Vector {
	int next_id;

	SegmentList () {
		next_id = 0;
	}

	public Segment segmentAt (int i) {
		return (Segment) elementAt (i);
	}

	/* convert relative offsets to absolute refs */
	public void resolve_refs (InlineProcs j) throws InlineError {
		for (int i=0; i<size(); i++) {
			segmentAt (i).resolve_refs (j);
		}
	}

	/*
	 * Transform absolute refs into jpc-relative offsets
	 * for all segments in list
	 */
	public void recompute_targets (InlineProcs j) {
		for (int i=0; i<size(); i++) {
			segmentAt (i).recompute_targets (j);
		}
	}

	public void reorder () {
		for (int i=0; i<size(); i++) {
			segmentAt (i).id = i;
		}
	}

	public int recompute_size () {
		int jpc = 0;

		for (int i=0; i<size(); i++) {
			jpc += segmentAt (i).recompute_size (jpc);
		}

		return jpc;
	}

	public int writeOut (byte[] bc, int jpc) throws InlineError {
		for (int i=0; i<size(); i++) {
			jpc = segmentAt (i).writeOut (bc, jpc);
		}
		return jpc;
	}

	public Segment
	add_new_segment (Instruction[] code, int start, int end, Procedure p) {
		Segment s = new_segment (code, start, end, p);
		addElement (s);

		return s;
	}

	public Segment
	new_segment (Instruction[] code, int start, int end, Procedure p) {
		return new Segment (code, start, end, p, next_id++);
	}

	public Segment
	new_segment (Instruction[] code) {
		return new Segment (code, next_id++);
	}
};

