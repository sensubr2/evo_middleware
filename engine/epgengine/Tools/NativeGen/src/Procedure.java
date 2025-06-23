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


class Procedure {
	int index;
	Vector blocks;				/* procedure code */
	Vector procs;				/* called procedures */
	Vector exits;				/* procedure exit points */
	Vector exceptions;			/* nested exceptions */
	InlineProcs j;
	boolean is_subproc;
	boolean assembled;

	Procedure (InlineProcs j, int i) {
		index = i;

		blocks = new Vector ();
		procs = new Vector ();
		exits = new Vector ();
		exceptions = new Vector ();
		is_subproc = false;
		assembled = false;
		this.j = j;
	}

	TaggedExceptionHandler handlerAt (int i) {
		return (TaggedExceptionHandler) exceptions.elementAt (i);
	}

	Block blockAt (int i) {
		return (Block) blocks.elementAt (i);
	}

	Block block () {
		Debug.assert (blocks.size() == 1,
				"Internal error assembling blocks");

		return (Block) blocks.elementAt (0);
	}

	void check_and_insert_block (Block b) throws InlineError {
		int i;

		Block first, next;

		first = blockAt (0);
		next = blockAt (blocks.size () - 1);

		if (first.start >= b.end || next.end < b.start)
			return;

		for (i=1; i<blocks.size(); i++) {
			next = blockAt (i);

			/* check if b fits in between first and next */
			if (first.end > b.start) {
				throw new InlineError ("Invalid overlapping jsr blocks");
			} else if (first.end == b.start) {
				if (b.end > next.start)
					throw new InlineError ("Invalid overlapping jsr blocks");

				if (b.end == next.start) {
					first.end = next.end;
					blocks.removeElement (next);
				} else
					first.end = b.end;

				return;
			} else {
				/* first.end < b.start */
				if (b.end < next.start) {
					blocks.insertElementAt (b, blocks.indexOf(next));
					return;
				} else if (b.end == next.start) {
					next.start = b.start;
					return;
				} else if (b.start <= next.start)
					throw new InlineError ("Invalid overlapping jsr blocks");
			}

			first = next;
		}
	}

	void assemble (Vector list, Hashtable map) throws InlineError {
		Hashtable subprocs = new Hashtable ();

		if (list.contains (this)) {
			throw new InlineError ("Found circular jsr dependency");
		}

		if (assembled)
			/* has already been assembled */
			return;
		assembled = true;

		list.addElement (this);

		/* recursively check subprocedures */
		for (int i=0; i<procs.size(); i++) {
			Procedure p = (Procedure) map.get (procs.elementAt (i));

			/* this subprocedure has been assimilated */
			if (subprocs.get (p) != null)
				continue;

			subprocs.put (p, p);

			Debug.assert (p != this, "Internal error: procedure contains itself");
			p.assemble (list, map);
			p.is_subproc = true;

			Vector sub_excep = p.exceptions;
			for (int j=0; j<sub_excep.size(); j++) {
				exceptions.addElement (sub_excep.elementAt (j));
			}

			/* incorporate subprocedure block */
			check_and_insert_block (p.block ());
		}

		if (blocks.size() != 1)
			throw new InlineError ("Invalid non-contiguous jsr block");

		/* verify that procedure contains each of its exception handlers */
		Block b = block ();
		for (int i=0; i<exceptions.size (); i++) {
			if (!b.contains (handlerAt (i).block ()))
				throw new InlineError ("Procedure " + index +
					" partially contains exception handler " +
					handlerAt (i).block ());
		}

		list.removeElement (this);
	}

	/*
	 * Searches global exception table for entries that begin in this block
	 * Those found are transferred into the procedure's exception table
	 * and the corresponding catch pc added to the block's followers
	 */
	void
	add_exception_entries (Block b, Vector followers) {
		Vector glob_exceptions = j.exceptions ();

		int i=0;
		while (i<glob_exceptions.size ()) {
			TaggedExceptionHandler e =
				(TaggedExceptionHandler) glob_exceptions.elementAt (i);

			if (b.contains (e.start_pc)) {
				/* relative order for procedure handlers must be preserved */
				int k;
				for (k=0; k<exceptions.size (); k++) {
					if (handlerAt (k).index > e.index)
						break;
				}

				exceptions.insertElementAt (e, k);
				glob_exceptions.removeElementAt (i);

				followers.addElement (new Integer (e.handler_pc));
			} else
				i++;
		}
	}

	void
	compute_block (Instruction[] code, int start, Vector followers) {
		int idx, end_idx;
		Block b;

		b = Block.find_block (blocks, start);

		if (b != null && b.contains (start))
			return;

		idx = start;
		end_idx = (b == null) ? code.length : b.start;

		while (idx < end_idx) {
			int [] f = code [idx].followers ();
			for (int i=0; i<f.length; i++)
				followers.addElement (new Integer (j.jpc2index (f[i])));

			int [] c = code [idx].callees ();
			for (int i=0; i<c.length; i++) {
				procs.addElement (new Integer (j.jpc2index (c[i])));
			}

			if (code [idx].exits ()) {
				exits.addElement (new Integer (idx));
			}

			if (code [idx++].endsflow()) {
				break;
			}
		}

		b = new Block (start, idx);
		add_exception_entries (b, followers);

		b.insert_block (blocks);
	}

	void
	compute () {
		Instruction[] code = j.code ();
		Vector f = new Vector();	

		f.addElement (new Integer (index));
		for (int i=0; i<f.size (); i++) {
			compute_block (code,
				((Integer) f.elementAt (i)).intValue (), f);
		}

		Debug.preverifln ("Blocks for proc " + index);
		for (int i=0; i<blocks.size(); i++) {
			Debug.preverifln (i + ": " + blockAt(i));
		}

		Debug.preverifln ("Subprocs for proc " + index);
		for (int i=0; i<procs.size(); i++) {
			Debug.preverifln (i + ": " + procs.elementAt(i));
		}
	}

	public String toString () {
		String s = "Procedure " + index;
		s += " (" + (is_subproc ? "no inline" : "inline") + ")\n";

		int i;
		s += "Blocks: ";
		for (i=0; i<blocks.size(); i++)
			s += ", " + blockAt (i);

		s += "\nCalls: ";
		for (i=0; i<procs.size(); i++)
			s += ", " + (Integer) procs.elementAt (i);

		s += "\nExits: ";
		for (i=0; i<exits.size(); i++)
			s += ", " + (Integer) exits.elementAt (i);

		s += "\nException Table:\n";
		for (i=0; i<exceptions.size(); i++)
			s += "\t" + exceptions.elementAt (i) + "\n";

		return s + "\n";
	}

	public boolean can_inline () {
		return !is_subproc;
	}

	private int
	add_proc_ref (int index, Block b, Segment s) throws VerifyError {
		int offset = index - b.start;

		Debug.assert ((offset < (b.end - b.start)) && (offset >= 0),
						"bad procedural reference: " + index);

		return j.addabsref (s, offset);
	}

	public Segment replicate (int end, SegmentList segs) {
		int i, k, l, offset;
		Block b = blockAt (0);
		Instruction[] ninst = new Instruction [b.end - b.start];
		Instruction[] inst = j.code ();

		Segment s = segs.new_segment (ninst);

		/* copy the instructions */
		/* replace procedure returns with jumps */
		for (i=0, k=b.start; i<ninst.length; i++, k++) {
			/* if (inst[k].exits ()) */
			if (exits.indexOf (new Integer (k)) >= 0) {
				ninst [i] = Instruction.goto_instruction (end, k);
			} else {
				ninst [i] = (Instruction) inst [k].clone ();

				int[] f = ninst [i].followers ();
				for (l=0; l<f.length; l++) {
					f [l] = add_proc_ref (j.jpc2index (f [l]), b, s);
				}

				int[] c = ninst [i].callees ();
				for (l=0; l<c.length; l++) {
					c [l] = add_proc_ref (j.jpc2index (c [l]), b, s);
				}
			}
		}

		/* prefix procedure exception handlers to global table */
		i = exceptions.size ();
		while (i-- > 0) {
			TaggedExceptionHandler e =
				(TaggedExceptionHandler) exceptions.elementAt (i);

			Debug.preverifln ("Resolving " + e);
			e = new TaggedExceptionHandler (e);

			e.start_pc = add_proc_ref (e.start_pc, b, s);
			e.end_pc = add_proc_ref (e.end_pc, b, s);
			e.handler_pc = add_proc_ref (e.handler_pc, b, s);

			j.prefix_exception_handler (e);
		}

		return s;
	}
};

