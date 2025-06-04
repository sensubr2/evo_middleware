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

class UnaryOp extends GenericOp {
	static final UnaryOp unaryVoidOp = new UnaryOp (TypeVoid.voidType ());
	static final UnaryOp unaryIntOp = new UnaryOp (TypeInt.intType ());
	static final UnaryOp unaryLongOp = new UnaryOp (TypeLong.longType ());
	static final UnaryOp unaryFloatOp = new UnaryOp (TypeFloat.floatType ());
	static final UnaryOp unaryDoubleOp = new UnaryOp (TypeDouble.doubleType ());

	Type t;

	UnaryOp (Type t) {
		super (t, 1);
	}

	static UnaryOp voidOp () { return unaryVoidOp; };
	static UnaryOp intOp () { return unaryIntOp; };
	static UnaryOp longOp () { return unaryLongOp; };
	static UnaryOp floatOp () { return unaryFloatOp; };
	static UnaryOp doubleOp () { return unaryDoubleOp; };
}

