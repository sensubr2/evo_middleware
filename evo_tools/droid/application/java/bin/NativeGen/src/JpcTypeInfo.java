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


class JpcTypeInfo {
	static final int MAX = 256;		/* max allowed opstack size */

	int jpc;

	Type[] opstypes;
	int opslen;

	Type[] locals;

	boolean set;

	JpcTypeInfo (int j) {
		jpc = j;

		set = false;
	}

	JpcTypeInfo (JpcTypeInfo src) {
		jpc = src.jpc;
		set = src.set;

		if (set) {
			opstypes = new Type [MAX];
			opslen = src.opslen;
			System.arraycopy (src.opstypes, 0, opstypes, 0, opslen);

			locals = new Type [src.locals.length];
			System.arraycopy (src.locals, 0, locals, 0, locals.length);
		}
	}

	JpcTypeInfo (int j, Type[] l) {
		jpc = j;
		set = true;

		opstypes = new Type [MAX];
		opslen = 0;

		locals = l;
	}

	StackMap stackmap (ConstantPool cp) throws AnnotateError {
		if (!set)
			throw new AnnotateError ("Uninitialized information for jpc "+jpc);

		/* skip trailing boguses */
		int len = locals.length;
		while (len > 0 && !locals [len-1].isvalid ())
			len--;

		Debug.preverifln ("doing locals, len = " + len);
		int j=0;
		SMType[] larr = new SMType [len];
		for (int i=0; i<len; i++) {
			larr [j++] = locals [i].smtype (cp);
			if (locals [i].iswide ()) {
				i++;

				if (i == locals.length || locals [i].isvalid ()) {
					Debug.preverifln ("Long at " + (i-1) +
								" is followed by valid type! " + locals [i]);
					Debug.preverifln (this);
					throw new AnnotateError ("long/double integrity failure");
				}
			}
		}

		Debug.preverifln ("doing opstack");
		SMType[] oarr = new SMType [opslen];
		for (int i=0; i<opslen; i++) {
			/* no boguses allowed */
			if (!opstypes [i].isvalid ())
				throw new AnnotateError ("invalid type on opstack");

			oarr [i] = opstypes [i].smtype (cp);
		}

		Debug.preverifln ("done");
		return new StackMap (jpc, larr, j, oarr, opslen);
	}

	Type getlocal (int idx) {
		return locals [idx];
	}

	void setlocal (int idx, Type t) {
		locals [idx] = t;
	}

 	boolean update (JpcTypeInfo j) throws AnnotateError {
		if (set == false) {
			opslen = j.opslen;
			opstypes = new Type [opslen];

			System.arraycopy (j.opstypes, 0, opstypes, 0, opslen);

			locals = new Type [j.locals.length];
			System.arraycopy (j.locals, 0, locals, 0, locals.length);

			set = true;
			return true;
		}

		if (opslen != j.opslen || locals.length != j.locals.length) {
			Debug.preverifln ("Error comparing:");
			Debug.preverifln (this);
			Debug.preverifln (j);
			throw new AnnotateError ("Operand lengths donot match for jpc " +
								jpc);
		}

		boolean updated = false;
		for (int i=0; i<opslen; i++) {
			Type g = opstypes [i].gcs (j.opstypes [i]);
			if (!opstypes [i].equals (g)) {
				opstypes [i] = g;
				updated = true;
			}
		}

		for (int i=0; i<locals.length; i++) {
			Type g = locals [i].gcs (j.locals [i]);
			if (!locals [i].equals (g)) {
				Debug.preverifln ("local " + i + " " +
						locals [i] + " differs from " + g);
				locals [i] = g;
				Debug.preverifln ("local " + i + " " + locals [i]);
				updated = true;
			}
		}

		return updated;
	}

 	boolean update_exception (JpcTypeInfo j, String catch_class)
				throws AnnotateError {
		int num_ops;
		Type handler_type;

		num_ops = 1;
		handler_type = (catch_class == null) ?
			TypeClass.throwableType : new TypeClass (catch_class);

		if (set == false) {
			opslen = num_ops;
			opstypes = new Type [opslen];

			opstypes [0] = handler_type;

			locals = new Type [j.locals.length];
			System.arraycopy (j.locals, 0, locals, 0, locals.length);

			set = true;
			return true;
		}

		if (opslen != num_ops || locals.length != j.locals.length) {
			Debug.preverifln ("Error (exception) comparing:");
			Debug.preverifln (this);
			Debug.preverifln (j);
			throw new AnnotateError ("Operand lengths donot match for jpc " +
								jpc);
		}

		boolean updated = false;
		Type g = opstypes [0].gcs (handler_type);
		if (!opstypes [0].equals (g)) {
			opstypes [0] = g;
			updated = true;
		}

		for (int i=0; i<locals.length; i++) {
			g = locals [i].gcs (j.locals [i]);
			if (!locals [i].equals (g)) {
				Debug.preverifln ("local " + i + " " +
						locals [i] + " differs from " + j.locals [i]);
				locals [i] = g;
				Debug.preverifln ("local " + i + " " + locals [i]);
				updated = true;
			}
		}

		return updated;
	}

	public String toString () {
		String s = "Stackmap : " + jpc;

		if (!set) {
			s += " invalid\n";
			return s;
		}

		if (locals.length != 0) {
			s += "\n\tlocals: " + locals [0];
			for (int i=1; i<locals.length; i++) {
				s += ", " + locals [i];
			}
		}

		s += "\n\toperands: ";

		if (opslen != 0) {
			s += opstypes [0];
			for (int i=1; i<opslen; i++) {
				s += ", " + opstypes [i];
			}
		}

		return (s + "\n");
	}
}

