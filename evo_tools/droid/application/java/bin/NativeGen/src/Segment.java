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
class Segment {
	static int glob_id = 0;

	Instruction[] inst;
	Procedure proc;
	int id;
	int size;

	Segment (Instruction[] code, int start, int end, Procedure p, int i) {
		inst = new Instruction [end - start];
		System.arraycopy (code, start, inst, 0, inst.length);

		proc = p;
		size = 0;
		id = i;
	}

	Segment (Instruction[] code, int i) {
		inst = code;
		proc = null;
		id = i;
		size = 0;
	}

	public String toString () {
		int i;
		String s = "Segment id: " + id;

		s += "    calls " + ((proc == null) ? -1 : proc.index) + "\n";
		for (i=0; i<inst.length; i++) {
			s += "\t" + i + " " + inst[i].index + " " + inst[i] + "\n";
		}
		return s;
	}

	public void resolve_refs (InlineProcs j) throws InlineError {
		Debug.preverifln ("Resolving segment: " + id);
		for (int i=0; i<inst.length; i++) {
			Debug.preverifln ("Resolving: " + inst [i]);
			int[] f = inst [i].followers ();

			for (int k=0; k<f.length; k++) {
				f [k] = j.getabsref (j.jpc2index (f [k]));
			}

			int[] c = inst [i].callees ();
			for (int k=0; k<c.length; k++) {
				c [k] = j.getabsref (j.jpc2index (c [k]));
			}
		}
	}

	public void recompute_target_array (int[] arr, int offset, InlineProcs j) {
		if (arr.length > 0) {
			AbsoluteRef r = new AbsoluteRef (this, offset, -1);

			for (int i=0; i<arr.length; i++) {
				AbsoluteRef r1 = j.absrefAt (arr [i]);
				arr [i] = r.delta (r1, j.segments ());
			}
		}
	}

	/*
	 * Transform absolute refs into jpc-relative offsets
	 */
	public void recompute_targets (InlineProcs in) {
		Debug.preverifln ("Recomputing segment " + id);

		for (int i=0; i<inst.length; i++) {
			recompute_target_array (inst [i].followers (), i, in);
			recompute_target_array (inst [i].callees (), i, in);
		}
	}

	public int length () {
		return inst.length;
	}

	public int size () {
		return size;
	}

	public int size (int start, int end) {
		int s = 0;

		for (int i=start; i<end; i++) {
			s += inst [i].length ();
		}

		return s;
	}

	public int recompute_size (int jpc) {
		int old_jpc = jpc;

		for (int i=0; i<inst.length; i++) {
			jpc += inst [i].resize (jpc);
		}

		return (jpc - old_jpc);
	}

	public int writeOut (byte[] bc, int jpc) throws InlineError {
		for (int i=0; i<inst.length; i++) {
			Debug.preverifln ("Output: " + jpc + " " +
						inst [i].toString_full ());
			jpc = inst [i].writeOut (bc, jpc);
		}

		return jpc;
	}
}

