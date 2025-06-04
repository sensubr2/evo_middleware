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


class DeadInstruction extends Instruction {
	Instruction inst;

	DeadInstruction (Instruction inst) {
		this.inst = inst;
		this.index = inst.index;
		this.length = 0;
		this.orig_jpc = inst.orig_jpc;
	}

	public String toString() {
		return "dead " + opstrings.opstring (opcode);
	}

	public int index () { return inst.index (); }

	public int writeOut (byte[] bc, int jpc) throws InlineError {
		return jpc;
	}
}


class InlineProcs {

	InlineProcs (byte[] bc, ExceptionTable[] tab) {
		jpc2inst = new Hashtable ();
		procs = new Hashtable ();
		bytecode = bc;
		excep_tab = tab;
		nested_procs = false;
	}

	private TaggedExceptionHandler handlerAt (int i) {
		return (TaggedExceptionHandler) exceptions.elementAt (i);
	}

	private void copy_exception_tab (ExceptionTable[] tab) {
		exceptions = new Vector ();

		if (tab != null) {
			/* TODO: ensure that inlining doesn't modify exception semantics */
			Debug.preverifln ("Exception table validation not implemented!!");

			/* copy the exception table */
			for (int i=0; i<tab.length; i++) {
				TaggedExceptionHandler e = new TaggedExceptionHandler (tab [i], i);

				e.start_pc = jpc2index (e.start_pc);
				e.end_pc = jpc2index (e.end_pc);
				e.handler_pc = jpc2index (e.handler_pc);

				exceptions.addElement (e);
			}

			Debug.preverifln ("Exception Table:");
			for (int i=0; i<exceptions.size (); i++)
				Debug.preverifln ("\t" + handlerAt (i));
		}
	}

	/* adds and returns procedural ref */
	int addabsref (Segment s, int off) {
		AbsoluteRef r = new AbsoluteRef (s, off, absrefs.size());
		absrefs.addElement (r);
		return r.index;
	}

	/* returns index for specified jpc */
	int jpc2index (int jpc) {
		Instruction inst = (Instruction) jpc2inst.get (new Integer (jpc));
		return inst.index();
	}

	/* returns jpc for absolute ref */
	int absref2jpc (int index) {
		AbsoluteRef zero = new AbsoluteRef (segments.segmentAt (0), 0, -1);

		return zero.delta ((AbsoluteRef) absrefs.elementAt (index), segments);
	}

	void prefix_exception_handler (TaggedExceptionHandler e) {
		exceptions.insertElementAt (e, 0);
	}

	/* returns absolute ref index for specified jpc */
	AbsoluteRef findabsref (int index) {
		return (AbsoluteRef) idx2absref_np.get (new Integer (index));
	}

	/* returns absolute ref for an instruction index */
	int getabsref (int index) throws InlineError {
		AbsoluteRef r = (AbsoluteRef) idx2absref_np.get (new Integer (index));

		for (int i=0; (r == null) && (i<segments.size()); i++) {
			Segment s = segments.segmentAt (i);

			int offset = index - s.inst[0].index;

			if (offset >= 0 && offset < s.inst.length) {
				r = new AbsoluteRef (s, offset, absrefs.size());
				absrefs.addElement (r);
				idx2absref_np.put (new Integer (index), r);
			}
		}

		if (r == null)
			throw new InlineError ("Cannot resolve index: " + index);

		return r.index;
	}

	byte[] bytecode() {
		return bytecode;
	}

	Instruction[] code() {
		return code;
	}

	SegmentList segments () {
		return segments;
	}

	Vector exceptions () {
		return exceptions;
	}

	AbsoluteRef absrefAt (int i) {
		return (AbsoluteRef) absrefs.elementAt (i);
	}

	private void
	add_jpcs (Vector vec, int[] a) {
		for (int i=0; i<a.length; i++) {
			int idx = jpc2index (a [i]);
			vec.addElement (new Integer (idx));
		}
	}

	/*
	 * Unreachable instructions are marked false
	 * Replaces unreachable ops with a special 'dead' op
	 * Returns true only if there is some unreachable op
	 */
	private boolean
	visit_code () {
		boolean[] flags = new boolean [code.length];
		Vector todo = new Vector ();
		boolean compact;

		Debug.preverifln ("Visiting code\n");

		todo.addElement (new Integer (0));

		for (int i=0; i<todo.size (); i++) {
			int j = ((Integer) todo.elementAt (i)).intValue ();

			while (j<code.length && !flags [j]) {
				flags [j] = true;
				add_jpcs (todo, code [j].followers ());
				add_jpcs (todo, code [j].callees ());

				for (int k=0; k<exceptions.size (); k++) {
					ExceptionTable e = handlerAt (k);

					if(e.start_pc == j)
						todo.addElement (new Integer (e.handler_pc));
				}

				if (code [j].endsflow ())
					break;

				j++;
			}
		}

		compact = false;
		for (int i=0; i<code.length; i++) {
			if (flags [i] == false) {
				Debug.preverifln ("\tUnreachable: " + code [i]);
				code [i] = new DeadInstruction (code [i]);
				compact = true;
			}
		}

		return compact;
	}

	private Instruction[]
	parse_method () {
		int i, j;

		Vector vec = new Vector ();

		i = 0;
		for (j=0; i < bytecode.length; j++) {
			Instruction inst = Instruction.parse_instruction (bytecode, i);

			vec.addElement (inst);
			jpc2inst.put (new Integer (i), inst);

			inst.index (j);
			i += inst.length();
		}

		Instruction[] inst = new Instruction [vec.size ()];
		vec.copyInto (inst);

		Debug.preverifln ("Instructions:");
		i=0;
		for (j=0; j<inst.length; j++) {
			Debug.preverifln (j + " " + i + " " + inst [j]);
			i += inst [j].length ();
		}

		return inst;
	}

	private void verify_nesting (int caller, Procedure proc)
			throws InlineError {
		Block proc_blk = proc.block ();

		for (int i=0; i<exceptions.size (); i++) {
			Block excp_blk = handlerAt (i).block ();

			if (excp_blk.contains (caller) != excp_blk.contains (proc_blk)) {
				throw new InlineError ("Procedure at " + proc.index +
						" has different exception handlers than caller " +
						caller);
			}
		}
	}

	/* partitions code into segments */
	/* inlined procedure bodies are factored out */
	/* inlining may only occur at the end of a segment, not in the middle */
	private SegmentList partition () throws InlineError {
		int i;

		Debug.preverifln ("Creating segments");

		/* segments are delimited by code boundaries,
		/* procedure calls (jpc ops) and inlined procedure bodies */
		SegmentList segs = new SegmentList();
		int start=0;
		i=0;
		Debug.preverifln ("Code length is " + code.length);
		while (i<code.length) {
			Procedure p = (Procedure) procs.get (new Integer (i));
			int[] c = code [i].callees();

			if (p != null) {
				/* verify that caller and procedure are nested */
				/* in the same global exception handlers */
				verify_nesting (i, p);

				/* skip following to-be inlined procedure */
				segs.add_new_segment (code, start, i, null);

				Block b = (Block) p.blocks.elementAt (0);

				/* skip to end of procedure */
				i = start = b.end;

				Debug.preverifln ("Skipping proc at " + b.start);
				Debug.preverifln ("Resuming at " + i);
			} else if (c.length > 0) {
				/* current instruction is a procedure call */
				/* convert it into a push & start new segment */

				p = (Procedure) procs.get (new Integer (jpc2index (c[0])));
				code [i] = Instruction.pushnull_instruction (code [i].index);

				i++;
				if (p != null) {
					segs.add_new_segment (code, start, i, p);
					start = i;
				} /* else, ignore non-inlinable procedure */
			} else
				i++;
		}

		if (start != code.length) {
			segs.add_new_segment (code, start, i, null);
		}

		return segs;
	}

	private SegmentList soleSegment () throws InlineError {
		SegmentList segs = new SegmentList();
		segs.add_new_segment (code, 0, code.length, null);

		return segs;
	}

	private void resolve_global_exceptions () throws InlineError {
		for (int i=0; i<exceptions.size (); i++) {
			TaggedExceptionHandler e = handlerAt (i);

			Debug.preverifln ("Resolving " + e);

			e.start_pc = getabsref (e.start_pc);
			e.end_pc = getabsref (e.end_pc);
			e.handler_pc = getabsref (e.handler_pc);

			Debug.preverifln (" ... into " + e);
		}
	}

	private void recompute_global_exceptions () throws InlineError {
		for (int i=0; i<exceptions.size(); i++) {
			TaggedExceptionHandler e = handlerAt (i);

			Debug.preverifln ("Recomputing " + e);

			e.start_pc = absref2jpc (e.start_pc);
			e.end_pc = absref2jpc (e.end_pc);
			e.handler_pc = absref2jpc (e.handler_pc);

			Debug.preverifln (" ... into " + e);
		}
	}

	private byte[] writeOut (int size) throws InlineError {
		byte[] bc = new byte [size];

		int jpc = segments.writeOut (bc, 0);

		if (jpc != size) {
			Debug.preverifln ("size = " + size + " jpc = " + jpc);
			throw new InlineError ("Error writing out bytestream");
		}

		return bc;
	}

	public boolean find_procedure_blocks () throws InlineError {
		int i, j;

		for (i=0; i<code.length; i++) {
			int[] callees = code[i].callees ();

			for (j=0; j<callees.length; j++) {
				int idx = jpc2index (callees [j]);

				if (procs.get (new Integer (idx)) == null) {
					Debug.preverifln ("JSR at " + callees [j]);

					Procedure p = new Procedure (this, idx);
					p.compute ();

					procs.put (new Integer (idx), p);
				}
			}
		}

		return (procs.size () > 0);
	}

	/* Constructs final procedure code block by incorporating */
	/* embedded subprocedures and coalescing adjacent blocks */
	/* Also marks procedures which are called by other procedures */
	public void assemble_procedure_blocks () throws InlineError {
		Vector list = new Vector();
		Enumeration e = procs.elements();

		while (e.hasMoreElements()) {
			Procedure p = (Procedure) e.nextElement ();
			p.assemble (list, procs);
		}

		Debug.preverifln ("Assembled procedures: ");

		e = procs.elements();
		while (e.hasMoreElements()) {
			Procedure p = (Procedure) e.nextElement ();
			Debug.preverifln (p);
		}
	}

	/* eliminate called procedures, since they can't be inlined */
	/* they'll be handled in the next inlining pass */
	public void eliminate_called_procedures () throws InlineError {
		Enumeration e = procs.elements();

		while (e.hasMoreElements()) {
			Procedure p = (Procedure) e.nextElement ();

			if (!p.can_inline ()) {
				procs.remove (new Integer (p.index));
				nested_procs = true;
			}
		}

		/*  If no procedures to inline then error */
		if (procs.size () == 0)
			throw new InlineError ("Internal error: no procedures to inline!");
	}

	/* inserts procedure code at appropriate places */
	void inline_toplevel_procs () throws InlineError {
		int i;

		for (i=0; i<segments.size(); i++) {
			Segment s = segments.segmentAt (i);
			Procedure p = s.proc;

			if (p == null) {
				continue;
			}

			/* found caller, inline the procedure */
			Debug.preverifln ("Inlining procedure after " + i);

			i++;

			if (i == segments.size()) {
				throw new VerifyError (
						"Code falls off after procedure call");
			}

			/* inline procedure */
			Segment next = segments.segmentAt (i);
			Debug.preverifln ("resolving idx " + next.inst [0].index);
			int proc_end = getabsref (next.inst [0].index);

			s = p.replicate (proc_end, segments);
			segments.insertElementAt (s, i);
		}
	}

	/*
	 * returns true if there were any procedures to inline, false otherwise
	 */
	public boolean inline (boolean dfa) throws InlineError {
		int i;
		boolean inline, compact;

		/* convert raw bytecode into instructions */
		code = parse_method ();

		copy_exception_tab (excep_tab);

		compact = dfa ? visit_code () : false;

		if (find_procedure_blocks ()) {
			assemble_procedure_blocks ();

			eliminate_called_procedures ();

			/* partition non-procedural code to facilitate inlining */
			segments = partition ();
		} else if (compact) {
			segments = soleSegment ();
		} else
			return false;

		Debug.preverifln ("Segments:");
		Debug.preverifln (segments);

		/* convert jpc offsets into absolute refs */
		/* this also detects illegal jumps */
		/* into procedure bodies */
		absrefs = new Vector ();
		idx2absref_np = new Hashtable ();

		Debug.preverifln ("Resolving segment refs");
		segments.resolve_refs (this);

		Debug.preverifln ("Resolving global exception table");
		resolve_global_exceptions ();

		Debug.preverifln ("Inlining procedures");
		inline_toplevel_procs ();

		segments.reorder ();

		Debug.preverifln ("Resolved segments:");
		Debug.preverifln (segments);

		Debug.preverifln ("Reference table:");
		for (i=0; i<absrefs.size(); i++) {
			AbsoluteRef r = (AbsoluteRef) absrefs.elementAt (i);
			Debug.preverifln ("\t" + i + " " + r);
		}

		Debug.preverifln ("Recomputing targets");
		int new_size = segments.recompute_size ();

		Debug.preverifln ("Recomputing targets");
		segments.recompute_targets (this);

		/* rewrite bytecode */
		Debug.preverifln ("Rewriting bytecode");
		bytecode = writeOut (new_size);

		Debug.preverifln ("Recomputing exception table");
		recompute_global_exceptions ();

		Debug.preverifln ("Exception Table:");
		for (i=0; i<exceptions.size(); i++) {
			Debug.preverifln (handlerAt (i));
		}

		return true;
	}

	public static void inline (MethodInfo m) throws InlineError {
		int i;
		boolean modified, dfa;
		InlineProcs j;

		CodeAttribute ca = m.getCodeAttribute();
		ExceptionTable[] exception_tab;

		byte[] code = ca.getBytecodes();
		exception_tab = ca.getExceptionHandlers ();

		Debug.preverifln ("Processing method " + m.getName());

		modified = false;
		dfa = true;
		do {
			Debug.preverifln ("********** Inlining pass *******");
			j = new InlineProcs (code, exception_tab);

			if(j.inline (dfa))
				modified = true;

			dfa = false;
			code = j.bytecode;
			exception_tab = new ExceptionTable [j.exceptions.size()];
			j.exceptions.copyInto (exception_tab);
		} while (j.nested_procs);

		if (modified) {
			ca.setBytecodes (code);
			ca.setExceptionHandlers (exception_tab);
		}
    }


	byte[] bytecode;			/* raw bytecode */
	Instruction[] code;			/* parsed instructions */

	Hashtable jpc2inst;			/* maps java pc to instruction */
	Hashtable procs;			/* maps instruction to proc entry */
	SegmentList segments;
	boolean nested_procs = false;

	ExceptionTable[] excep_tab;
	Vector exceptions;			/* global exception table */

	Vector absrefs;				/* all absolute refs */
	Hashtable idx2absref_np;	/* mapping for non-proc absolute refs */

}

