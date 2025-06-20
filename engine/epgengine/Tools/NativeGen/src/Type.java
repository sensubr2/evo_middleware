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

abstract class Type {
	public abstract String toString ();
	public abstract SMType smtype (ConstantPool cp) throws AnnotateError;

	public boolean iswide () {
		return false;
	}

	public boolean isvoid () {
		return false;
	}

	public boolean isvalid () {
		return true;
	}

	public Type gcs (Type t) throws AnnotateError {
		throw new AnnotateError ("Type.gcs called");
	}

	public static Type getType (String str) throws AnnotateError {
		return getType (new Signature (str));
	}

	public static Type getType (Signature sig) throws AnnotateError {
		switch (sig.getDataType ()) {
			case Signature.SIG_VOID:
				return TypeVoid.voidType ();

			case Signature.SIG_BYTE:
			case Signature.SIG_BOOLEAN:
			case Signature.SIG_CHAR:
			case Signature.SIG_SHORT:
			case Signature.SIG_INT:
				return TypeInt.intType ();

			case Signature.SIG_LONG:
				return TypeLong.longType ();

			case Signature.SIG_FLOAT:
				return TypeFloat.floatType ();

			case Signature.SIG_DOUBLE:
				return TypeDouble.doubleType ();

			case Signature.SIG_CLASS:
				return new TypeClass (sig.getClassName ());

			case Signature.SIG_ARRAY: {
				String raw_sig = "[";
				String cname = sig.getClassName ();

				for (int i=1; i<sig.getNumDims (); i++) {
					raw_sig += "[";
				}

				if (cname == null)
					raw_sig += sig.elem_data_type;
				else
					raw_sig += 'L' + cname + ';';

				return new TypeClass (raw_sig);
			}

			default:
				throw new AnnotateError ("Invalid signature " + sig);
		}
	}

	public Type componentType () throws AnnotateError {
		throw new AnnotateError ("Invalid array type " + this);
	}

	public Type initialize () throws AnnotateError {
		throw new AnnotateError ("Can't initialize type " + this);
	}

	void initialize_list (Type [] list, int len) throws AnnotateError {
		for (int i=0; i<len; i++)
			if (equals (list [i])) {
				list [i] = list [i].initialize ();
			}
	}
}

