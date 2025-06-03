/*
   (c) Copyright 1999-2000  Hewlett-Packard Company. All rights reserved.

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

class Mangler {

    static String mangleMethodName(ClassFile c, MethodInfo m) {
	String method_name = m.getName();
	StringBuffer retName = new StringBuffer();

	int overloaded = 0;
	int num_methods = c.getNumMethods();
	for (int i = 0; i < num_methods; i++) {
	    if (c.getMethod(i).isNative()) {
		if (c.getMethod(i).getName().equals(method_name)) {
		    ++overloaded;
		}
	    }
	}
	retName.append("Java_");
	retName.append(mangleClassName(c));
	retName.append("_");
	retName.append(mangleName(method_name, true));

	if (overloaded > 1) {
	    retName.append("__");
	    MethodSignature the_sig = m.getSignature();
	    Enumeration e = the_sig.getArgumentSigs();
	    while (e.hasMoreElements()) {
		Signature s = (Signature)e.nextElement();
		retName.append(mangleJavaSignature(s));
	    }
	}
	return retName.toString();
    }

    static String mangleMethodNameToTurbo(ClassFile c, MethodInfo m, int counter) {
 	String method_name = m.getName();
	StringBuffer retName = new StringBuffer();

	retName.append("TurboJ__");
	retName.append(mangleClassName(c));
	retName.append("_");
	retName.append(mangleName(method_name, true));

        retName.append(counter);

  	return retName.toString();     
    }

    static String convertSigToTurboWrapper(MethodInfo m, int wrapperType) {

	StringBuffer retName = new StringBuffer();
	String sig = m.getSignature().getRawSig();
	StringIter sigI = new StringIter(sig);
	char c;


	if (wrapperType == turboChaiDirectWrapper) {
	  retName.append("TJdirect_");
        }
	else
	{
          if (m.isNative())
	    retName.append("TJrevToNat_");
          else
	    retName.append("TJrevToInter_");
        }

	retName.append("E");

        if (!m.isStatic())
	  retName.append("T");


	for ( ;; )
        {
	    sigI.nextChar();
	    c = sigI.currentChar();

	    if ( c == ')' )
              break;

            if ( c == '[' )
            {
	      sigI.nextChar();
              while ( sigI.currentChar() == '[' )
	        sigI.nextChar();

	      if ( sigI.currentChar() == 'L' )
		c = sigI.currentChar();
	      else
	        c = 'R';
	    }
	    if ( c == 'L' )
	    {
	      sigI.nextChar();
	      while ( sigI.currentChar() != ';' )
		sigI.nextChar();

	      c = 'R';
	    }
	    if ( c == 'B' || c == 'C' || c == 'S' || c == 'Z' )
	      c = 'I';

	    retName.append(c);
	}

	sigI.nextChar();
	c = sigI.currentChar();

	if ( c == 'L' || c == '[' )
	  c = 'R';
	else
	if ( c == 'B' || c == 'C' || c == 'S' || c == 'Z' )
	  c = 'I';

	retName.append("_");
	retName.append(c);

  	return retName.toString();     
    }
        
        

    static String mangleClassName(ClassFile c) {
	return mangleName(c.getName(), false);
    }

    static String mangleName(String name, boolean turboChaiMethodMangle) {
	StringBuffer mangledName = new StringBuffer();
	for (int i = 0; i < name.length(); i++) {
	    char c = name.charAt(i);
	    if (c > 127) {
		mangledName.append("_0");
		mangledName.append((int)c);
	    } else {

		switch (c) {
		
		case '/':
		    mangledName.append("_");
		    break;
		case '$':
		    mangledName.append("_00024");
		    break;
		case '_':
		    mangledName.append("_1");
		    break;
		case ';':
		    mangledName.append("_2");
		    break;
		case '[':
		    mangledName.append("_3");
		    break;
		case '<':
		    if (turboChaiMethodMangle) 
		      mangledName.append("_0003c");
                    else
		      mangledName.append(c);
		    break;
                case '>':
		    if (turboChaiMethodMangle) 
		      mangledName.append("_0003e");
                    else
		      mangledName.append(c);
		    break;
		default:
		    mangledName.append(c);
		    break;
		}
	    }
	}
	return mangledName.toString();
    }

    static String mangleJavaSignature(Signature s) {
	StringBuffer mangledName = new StringBuffer();
	switch (s.getDataType()) {

	case Signature.SIG_CLASS:
	    mangledName.append("L");
	    mangledName.append(s.getClassName());
	    mangledName.append(";");
	    return mangleName(mangledName.toString(), false);
	
	case Signature.SIG_ARRAY: {
	    mangledName.append("_3"); // _3 == '['
	    Signature comp_sig = s.getComponentSignature();
	    mangledName.append(mangleJavaSignature(comp_sig));
	    break;
	}
	
	case Signature.SIG_BYTE:
	case Signature.SIG_CHAR:
	case Signature.SIG_DOUBLE:
	case Signature.SIG_FLOAT:
	case Signature.SIG_INT:
	case Signature.SIG_LONG:
	case Signature.SIG_SHORT:
	case Signature.SIG_BOOLEAN:
	case Signature.SIG_VOID:
	    mangledName.append(s.getDataType());
	    break;

	default:	
	    break;
	}
	
	return mangledName.toString();
    }

    static String getSignatureTypeString(Signature s) {

	switch (s.getDataType()) {

	case Signature.SIG_BYTE:
	    return "jbyte";
	case Signature.SIG_CHAR:
	    return "jchar";
	case Signature.SIG_DOUBLE:
	    return "jdouble";
	case Signature.SIG_FLOAT:
	    return "jfloat";
	case Signature.SIG_INT:
	    return "jint";
	case Signature.SIG_LONG:
	    return "jlong";
	case Signature.SIG_SHORT:
	    return "jshort";
	case Signature.SIG_BOOLEAN:
	    return "jboolean";
	case Signature.SIG_VOID:
	    return "void";
	case Signature.SIG_CLASS:
	    if (s.getClassName().equals("java/lang/String")) {
		return "jstring";
	    } else if (s.getClassName().equals("java/lang/Throwable")) {
		return "jthrowable";
	    } else if (s.getClassName().equals("java/lang/Class")) {
		return "jclass";
	    } else {
		return "jobject";
	    }
	case Signature.SIG_ARRAY: {
	    Signature comp_sig = s.getComponentSignature();
	    switch (comp_sig.getDataType()) {

	    case Signature.SIG_BYTE:
		return "jbyteArray";
	    case Signature.SIG_CHAR:
		return "jcharArray";
	    case Signature.SIG_DOUBLE:
		return "jdoubleArray";
	    case Signature.SIG_FLOAT:
		return "jfloatArray";
	    case Signature.SIG_INT:
		return "jintArray";
	    case Signature.SIG_LONG:
		return "jlongArray";
	    case Signature.SIG_SHORT:
		return "jshortArray";
	    case Signature.SIG_BOOLEAN:
		return "jbooleanArray";
	    case Signature.SIG_CLASS:
	    case Signature.SIG_ARRAY:
		return "jobjectArray";
	    default:
		break;
	    }
	}
	default:	
	    break;
	}
	return null;
    }

    static String getJavaSignatureString(Signature s) {
	StringBuffer retBuff = new StringBuffer();
	switch (s.getDataType()) {
	case Signature.SIG_CLASS:
	    return "L" + s.getClassName() + ";";
	case Signature.SIG_ARRAY: {
	    Signature the_sig = s;
	    Signature elem_sig;
	    for (int i = 0; i < s.getNumDims(); i++) {
		retBuff.append("[");
	    }
	    elem_sig = s.getElementSignature();
	    switch (elem_sig.getDataType()) {

	    case Signature.SIG_CLASS:
		retBuff.append("L");
		retBuff.append(elem_sig.getClassName());
		retBuff.append(";");
		break;
	    default:	
		retBuff.append(elem_sig.getDataType());
	    }
	    break;
	}
	default:	
	    retBuff.append(s.getDataType());
	}
	return retBuff.toString();
    }


    public static final short turboChaiDirectWrapper  = 1;
    public static final short turboChaiReverseWrapper = 2;
}

