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
import java.util.zip.*;

class ComputeMaps {
	static class IntegerSet {
		Hashtable map = new Hashtable ();

		void add (int i) {
			add (new Integer (i));
		}

		void add (Integer i) {
			if (map.get (i) == null) {
				map.put (i, i);
			}
		}

		void remove (Integer i) {
			map.remove (i);
		}

		boolean empty () {
			return (map.size () == 0);
		}

		int pickSome () {
			Enumeration e = map.keys ();
			Integer i = (Integer) e.nextElement ();

			map.remove (i);
			return i.intValue ();
		}
	};

	public static final StackMap[] noMaps = {};

	public Type getlocal (int i) {
		return inf.getlocal (i);
	}

	public void setlocal (int i, Type t) {
		inf.setlocal (i, t);
	}

	public ClassFile classfile () {
		return cf;
	}

	void add_target (int i) {
		Integer t = new Integer (i);
		targets.put (t, t);
	}

	boolean is_target (int i) {
		return (targets.get (new Integer (i)) != null);
	}

	JpcTypeInfo info (int jpc) {
		return (JpcTypeInfo) jpc2info.get (new Integer (jpc));
	}

	JpcTypeInfo info (Object jpc) {
		return (JpcTypeInfo) jpc2info.get (jpc);
	}

	public ComputeMaps (MethodInfo m, ClassFile c) throws AnnotateError {
		CodeAttribute ca = m.getCodeAttribute ();
		bytecode = ca.getBytecodes ();

		if (bytecode == null)
			return;

		exceptions = ca.getExceptionHandlers ();
		if (exceptions == null) {
			exceptions = new ExceptionTable [0];
		}

		cf = c;
		start_locals = new Type [ca.getMaxLocals ()];

		/* Set method argument types */
		Debug.preverifln ("Setting argument types " + m.getSignature());
		int i=0;
		if (!m.isStatic()) {
			Debug.preverifln ("Class name is " + c.getName ());

			/* Sometimes max locals is zero for a instance method */
			/* if it does nothing */
			if (start_locals.length > 0) {
				if (m.isInitializer ())
					start_locals [i++] = new TypeInitClass (c.getName ());
				else
					start_locals [i++] = new TypeClass (c.getName ());
			}
		}

		Signature[] args = m.getSignature ().getArgumentSigArray ();
		for (int j=0; j<args.length && i<start_locals.length; j++) {
			start_locals [i] = Type.getType (args [j]);

			if (start_locals [i++].iswide ()) {
				start_locals [i++] = TypeNone.noneType ();
			}
		}

		while (i < start_locals.length)
			start_locals [i++] = TypeNone.noneType ();
	}

	ExceptionTable[] exception_handlers (int jpc) {
		Vector vec = new Vector ();

		for (int i=0; i<exceptions.length; i++) {
			if (exceptions [i].start_pc <= jpc && jpc < exceptions [i].end_pc)
				vec.addElement (exceptions [i]);
		}

		ExceptionTable[] handlers = new ExceptionTable [vec.size ()];
		vec.copyInto (handlers);

		return handlers;
	}

	boolean initialize_targets () throws AnnotateError {
		/* first add all branch targets */

		Debug.preverifln ("Identifying targets");

		int jpc = 0;
		for (jpc = 0; jpc < bytecode.length; 
					jpc = Instruction.next_instruction (bytecode, jpc)) {
			AInstruction inst = AInstruction.parse (bytecode, jpc, this);

			Debug.preverifln ("\t" + jpc + " " + inst);
			int[] followers = inst.followers ();
			for (int i=0; i<followers.length; i++) {
				Integer f = new Integer (followers [i]);
				targets.put (f, f);
			}
		}

		/* add all exception handlers */
		for (int i=0; i<exceptions.length; i++) {
			add_target (exceptions [i].handler_pc);
		}

		/* initialize info for each target jpc */
		Enumeration e = targets.keys ();
		while (e.hasMoreElements ()) {
			Integer i = (Integer) e.nextElement ();
			jpc2info.put (i, new JpcTypeInfo (i.intValue ()));
		}

		if (targets.size () > 0) {
			Debug.preverifln ("Targets:");
			e = targets.keys ();
			while (e.hasMoreElements ()) {
				Integer i = (Integer) e.nextElement ();
				Debug.preverifln ("\t" + i);
			}

			return true;
		} else {
			return false;
		}
	}

	void follow () throws AnnotateError {
		Debug.preverifln ("Processing block: " + inf.jpc);
		Debug.preverifln (inf);

		int jpc = inf.jpc;
		int start_jpc = jpc;
		while (jpc < bytecode.length) {
			AInstruction inst = AInstruction.parse (bytecode, jpc, this);

			Debug.preverifln ("\t" + jpc + " " + inst);

			if (is_target (jpc) && (jpc != start_jpc)) {
				info (jpc).update (inf);
			}

			inst.operator ().apply (inf);

			Debug.preverifln (inf);

			int[] followers = inst.followers ();
			for (int i=0; i<followers.length; i++) {
				if (info (followers [i]).update (inf)) {
					Debug.preverifln ("Update jpc:  " + followers [i]);
					Debug.preverifln (info (followers [i]));

					successors.add (followers [i]);
				}
			}

			/* TODO: Optimization
			 * It is sufficient to do this in following cases
			 *   a. for the initial value jpc in this function
			 *   b. if jpc is start or end pc for some exception handler
			 *   c. if instruction sets local variable
			 */
			ExceptionTable[] handlers = exception_handlers (jpc);
			for (int i=0; i<handlers.length; i++) {
				ExceptionTable e = handlers [i];
				Debug.preverifln ("Checking handler jpc:  " + e);
				if (info (e.handler_pc).update_exception (inf, e.catch_class)) {
					Debug.preverifln ("Update handler jpc:  " + e);
					Debug.preverifln (info (e.handler_pc));

					successors.add (e.handler_pc);
				}
			}

			if (inst.endsflow ()) {
				Debug.preverifln ("Finished block");
				break;
			}

			jpc = Instruction.next_instruction (bytecode, jpc);
		}
	}

	public StackMap[] stackmaps (ConstantPool cp) throws AnnotateError {
		Vector vec = new Vector ();
		Enumeration e = jpc2info.elements ();

		while (e.hasMoreElements ()) {
			vec.addElement (((JpcTypeInfo) e.nextElement ()).stackmap (cp));
		}

		StackMap[] smaps = new StackMap [vec.size ()];
		vec.copyInto (smaps);

		/* bubble sort on jpc */
		int i = smaps.length;
		while (i-- > 0)
			for (int j=0; j<i; j++) {
				if (smaps [j].jpc > smaps [j+1].jpc) {
					StackMap tmp = smaps [j];
					smaps [j] = smaps [j+1];
					smaps [j+1] = tmp;
				}
			}

		return smaps;
	}

	public StackMap[] compute () throws AnnotateError {
		if (bytecode == null)
			return new StackMap [0];

		targets = new Hashtable ();
		jpc2info = new Hashtable ();

		if (initialize_targets ()) {

			successors = new IntegerSet ();

			inf = new JpcTypeInfo (0, start_locals);
			follow ();

			/* TODO: use queue instead of a vector */
			while (!successors.empty ()) {
				inf = new JpcTypeInfo (info (successors.pickSome ()));
				follow ();
			}

			return stackmaps (cf.getConstantPool ());
		} else {
			return noMaps;
		}
	}

	byte[] bytecode;
	Hashtable targets;
	ExceptionTable[] exceptions;
	Hashtable jpc2info;
	ClassFile cf;
	Type[] start_locals;

	JpcTypeInfo inf;
	IntegerSet successors;
}


