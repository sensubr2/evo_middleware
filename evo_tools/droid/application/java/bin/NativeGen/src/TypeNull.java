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

class TypeNull extends Type {
	static final TypeNull theNull = new TypeNull ();

	private TypeNull () {
	}

	public String toString () {
		return "null";
	}

	public SMType smtype (ConstantPool cp) throws AnnotateError {
		return new SMType (SMType.ITEM_Null);
	}

	public static TypeNull nullType () {
		return theNull;
	}

	public boolean equals (Object t) {
		return (t instanceof TypeNull);
	}

	public Type gcs (Type t) {
		if (t instanceof TypeNull)
			return this;
		else if (t instanceof TypeClass)
			return t;
		else
			return TypeNone.noneType ();
	}

	public Type componentType () throws AnnotateError {
		return this;
	}
}

