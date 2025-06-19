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

class TypeClass extends Type {
	static final TypeClass objectType = new TypeClass ("java/lang/Object");
	static final TypeClass stringType = new TypeClass ("java/lang/String");
	static final TypeClass throwableType =
									new TypeClass ("java/lang/Throwable");
	static final TypeClass[] primarr = {
		new TypeClass ("[Z"),		// boolean
		new TypeClass ("[C"),		// char
		new TypeClass ("[F"),		// float
		new TypeClass ("[D"),		// double
		new TypeClass ("[B"),		// byte
		new TypeClass ("[S"),		// short
		new TypeClass ("[I"),		// int
		new TypeClass ("[J")		// long
	};

	String sig;

	public TypeClass (String s) {
		sig = s;
	}

	public String toString () {
		return "class " + sig;
	}

	public SMType smtype (ConstantPool cp) throws AnnotateError {
		return new SMType (SMType.ITEM_Object, sig, cp);
	}

	public boolean equals (Object t) {
		if (t instanceof TypeClass) {
			Debug.preverifln ("Comparing " + t + " and " + this);
		}
		return ((t instanceof TypeClass) && sig.equals (((TypeClass) t).sig));
	}

	public Type gcs (Type t) throws AnnotateError {
		if (t instanceof TypeClass) {
			TypeClass c = (TypeClass) t;

			if (sig.equals (c.sig))
				return this;

			String s;
			try {
				s = ClassDirectory.gcs (sig, c.sig);
			} catch (Exception e) {
				throw new AnnotateError ("Caught exception in gcs " + e);
			}

			if (s.equals (ClassDirectory.object))
				return objectType;
			else
				return new TypeClass (s);
		} else if (t instanceof TypeNull) {
			return this;
		} else
			return TypeNone.noneType ();
	}

	public static TypeClass primArray (int id) {
		return primarr [id-4];
	}

	public static TypeClass stringType () {
		return stringType;
	}

	public Type componentType () throws AnnotateError {
		if (sig.startsWith ("["))
			return Type.getType (sig.substring (1));
		throw new AnnotateError ("Invalid array type " + this);
	}
}

