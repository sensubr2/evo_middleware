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

import java.util.*;

public class MethodSignature {
	
	// Constructors

	MethodSignature() {
	}

	MethodSignature(String s) {
		raw_sig = s;
		StringIter tmp_sig = new StringIter(raw_sig);
		num_args = 0;
		num_args_words = 0;
		Vector v_args = new Vector();
		Signature sig;
		tmp_sig.nextChar(); // skip over initial '('
		while (tmp_sig.hasMoreElements() && (tmp_sig.currentChar() != ')')) {
			sig = Signature.parse(tmp_sig);
			v_args.addElement(sig);
			++num_args;
			if (sig.getFieldSize() == 4) {
				++num_args_words;
			} else if (sig.getFieldSize() == 8) {
				num_args_words += 2;
			}
		}
		arg_sigs = new Signature[v_args.size()];
		v_args.copyInto(arg_sigs);
		tmp_sig.nextChar(); // skip over closing ')'
		ret_sig = Signature.parse(tmp_sig);
	}

	// Public methods

	// Accessors

	Enumeration getArgumentSigs() {
		return new MethodSignatureEnumerator(arg_sigs);
	}

	Signature[] getArgumentSigArray() {
		return arg_sigs;
	}

	Signature getReturnSig() {
		return ret_sig;
	}

	String getRawSig() {
		return raw_sig;
        }

	int getNumArgs() {
		return num_args;
	}

	int getNumArgWords() {
		return num_args_words;
	}

	// Protected fields

	protected int num_args;
	protected int num_args_words;
	protected String raw_sig;
	protected Signature arg_sigs[];
	protected Signature ret_sig;

	// Inner enumeration class

	class MethodSignatureEnumerator implements Enumeration {
		private Signature arg_sigs[];
		private int index = 0;
		private int len;

		MethodSignatureEnumerator(Signature sigs[]) {
			arg_sigs = sigs;
			len = arg_sigs.length;
		}

		public boolean hasMoreElements() {
			return (index < len);
		}

		public Object nextElement() {
			return arg_sigs[index++];
		}
	}
}




