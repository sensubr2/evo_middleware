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
import java.io.*;
import java.util.zip.*;


/* Extends PrintStream class to output Unix style line terminators */
class UxPrintStream extends java.io.PrintStream {
	private final static char uxlf = (char) 10;

	UxPrintStream(OutputStream o) {
	super(o);
	}

	public void println(String s) {
		print(s + uxlf);
	}

	public void println() {
		print(uxlf);
	}
}

class NativeMethodInfo {
	String stub_name;
	String mangled_name;
	MethodInfo meth;
	long hashval;
}


public class NativeGen {
	// Variables set by command line options

	static Vector input_files;
	static String output_fname;
	static Vector class_list;
	static boolean be_verbose;
	static boolean no_globals;
	static Hashtable signatures;
	static Vector native_meth_list;
	static PrintStream hdr_stream;
	static PrintStream src_stream;
	static int num_natives;

	public static void main(String[] args) {

		for(int i =0; i<args.length; i++)
			System.out.println(args[i]);
		initialize_vars();

		if (!parse_args(args)) {
			usage();
			System.exit(1);
		}

		if (!open_files()) {
			System.exit(1);
		}

		if (!generate_case_stub_file()) {
			System.exit(1);
		}
	}

	public static boolean generate_case_stub_file() {

		gather_native_methods();

		if (be_verbose) {
			dump_sigs();
		}

		if (num_natives == 0) {
			System.out.println("There are no native methods!");
			System.out.println("Not generating a file.");
			return false;
		}

		try {
			hdr_stream = new UxPrintStream(
								new FileOutputStream(output_fname + ".h"));
		} catch (IOException ioe) {
			hdr_stream = null;
		}

		if (hdr_stream == null) {
			System.err.println("Failed to open output file " +
							output_fname + ".h");
			return false;
		}

		try {
			src_stream = new UxPrintStream(
								new FileOutputStream(output_fname + "_intf.c"));
		} catch (IOException ioe) {
			src_stream = null;
		}

		if (src_stream == null) {
			System.err.println("Failed to open output file " +
							output_fname + "_intf.c");
			return false;
		}

		hdr_stream.println("/** Generated file: DO NOT MODIFY! **/\n");

		//hdr_stream.println("#ifndef IN_EXECUTE_NATIVE\n");
        //JamesW(NDS) modified to base conditional include define on file name
		hdr_stream.print("#ifndef _" + output_fname.toUpperCase() + "_H_\n");
        //JamesW(NDS) modified to add #define for above multiple inclusion check..... doh.
		hdr_stream.println("#define _" + output_fname.toUpperCase() + "_H_\n");
		//hdr_stream.println();
		hdr_stream.println("#ifndef FEATURE_STANDARD_JNI");
		hdr_stream.println("#include \"vm_defs.h\"");
		hdr_stream.println("#else");
		hdr_stream.println("#include \"jni.h\"");
		hdr_stream.println("#endif\n");
		write_native_meth_decls(hdr_stream);

		hdr_stream.println("\n\n");
        //JamesW(NDS) modified to add comment to #endif
		hdr_stream.println("#endif /* _" + output_fname + "_H_ */\n");
		hdr_stream.println();


		/* JamesW(NDS) added DO NOT MODIFY comment to src */
        src_stream.println("/** Generated file: DO NOT MODIFY! **/\n");
		src_stream.println();
		src_stream.println("#include \"mchai.h\"");
		//JamesW(NDS) modified to include correct header
        //src_stream.println("#include \"mchai_native.h\"");
		src_stream.println("#include \"" + output_fname + ".h\"");
		src_stream.println();

		write_lookup_function(src_stream);
		write_native_case_stmt_new(src_stream);
		return true;
	}

	public static void gather_native_methods() {
		Enumeration e = class_list.elements();
		ClassFile cf;
		Enumeration meths;
		MethodInfo m;
		NativeMethodInfo nmi;
		boolean add_init = false;

		while (e.hasMoreElements()) {
			cf = (ClassFile)e.nextElement();
			if (cf.getName().equals("java/lang/Object")) {
				add_init = true;
			} else {
				add_init = false;
			}
			meths = cf.getMethods();
			while (meths.hasMoreElements()) {
				m = (MethodInfo)meths.nextElement();
				if (m.isNative()) {
					nmi = new NativeMethodInfo();
					String sig = m.getDescriptor();
					String stub_name = string_to_stub_name(m, sig).intern();
					signatures.put(stub_name, m);
					m.setGlobalIndex(cf, num_natives);
					nmi.meth = m;
					nmi.stub_name = stub_name;
					nmi.mangled_name = Mangler.mangleMethodName(cf, m);
					add_to_sorted_list(nmi);
					num_natives++;
				} else if (add_init) {
					if (m.getName().equals("<init>")) {
						if (be_verbose) {
							System.out.println("Native method " +
								m.getName() + "." + m.getDescriptor() +
								" in class " + cf.getName());
						}
						short access_flags = m.getAccessFlags();
						access_flags |= MethodInfo.ACC_NATIVE;
						m.setAccessFlag(access_flags);
						nmi = new NativeMethodInfo();
						String sig = m.getDescriptor();
						String stub_name = string_to_stub_name(m, sig).intern();
						signatures.put(stub_name, m);
						m.setGlobalIndex(cf, num_natives);
						nmi.meth = m;
						nmi.stub_name = stub_name;
						nmi.mangled_name = Mangler.mangleMethodName(cf, m);
						add_to_sorted_list(nmi);
						num_natives++;
					}
				}
			}
		}

		int i, collisions;
		Hashtable reverse = new Hashtable();

		collisions = 0;
		for (i = 0; i < num_natives; i++) {
			long hash;
			Long hashObj;
			nmi = (NativeMethodInfo) native_meth_list.elementAt(i);

			m = nmi.meth;
			m.setGlobalIndex(m.getDefiningClass(), i);

			hash = hash_meth(nmi.meth.defining_class.getName() +
								nmi.meth.getName() +
								nmi.meth.getDescriptor());
			hashObj = new Long(hash);
			NativeMethodInfo nmiold = (NativeMethodInfo) reverse.get(hashObj);

			String cname = nmi.meth.defining_class.getName();
			String mname = nmi.meth.getName();
			String sig = nmi.meth.getDescriptor();
			if(nmiold != null) {
				System.out.println("Collision for hash 0x" +
					Long.toString(hash, 16));
				System.out.println("\t" + nmiold.meth.defining_class.getName() +
									" " + nmiold.meth.getName() + " " +
									nmiold.meth.getDescriptor());
				System.out.println("\t" + nmi.meth.defining_class.getName() +
									" " + nmi.meth.getName() + " " +
									nmi.meth.getDescriptor());

				collisions++;
			} else {
				if(be_verbose) {
					System.out.println("Hashed " +
						nmi.meth.defining_class.getName() + " " +
						nmi.meth.getName() + " " + nmi.meth.getDescriptor() +
						" to 0x" + Long.toString(hash, 16));
				}

				nmi.hashval = hash;
				reverse.put(hashObj, nmi);
			}
		}

		if(collisions > 0) {
			System.out.println("Fatal error: found " + collisions +
								" collisions");
			System.exit(1);
		}
	}

	public static void add_to_sorted_list(NativeMethodInfo nmi) {
		int i;
		int len;
		String name;
		len = native_meth_list.size();
		for (i = 0; i < len; i++) {
			name = ((NativeMethodInfo)native_meth_list.elementAt(i)).
																mangled_name;
			if (name.compareTo(nmi.mangled_name) >= 0) {
				break;
			}
		}
		if (i == len) {
			native_meth_list.addElement(nmi);
		} else {
			native_meth_list.insertElementAt(nmi, i);
		}
	}

	public static void write_native_meth_decls(PrintStream out_stream) {
		int i;
		MethodInfo m;
		NativeMethodInfo nmi;
		Enumeration meth_args;

		out_stream.println("/* count of native methods implemented */");
		//out_stream.println("\n");
		out_stream.println("#define NATVFN_COUNT " + num_natives);
		out_stream.println("\n");

		out_stream.println("/* Added below lines to use standard JNI prototype */");
		hdr_stream.println("#ifndef FEATURE_STANDARD_JNI");
		out_stream.println("#define NATEXPORT ");
		out_stream.println("#define NATCALL");
		out_stream.println("typedef void NatEnv;");
		hdr_stream.println("#else /* FEATURE_STANDARD_JNI */");
		out_stream.println("#define NATEXPORT JNIEXPORT ");
		out_stream.println("#define NATCALL JNICALL");
		hdr_stream.println("#endif /* FEATURE_STANDARD_JNI */ \n");
		out_stream.println("");

		out_stream.println("#ifdef __cplusplus");
		out_stream.println("extern \"C\" {");
 		out_stream.println("#endif");
		out_stream.println("/* executes specified native method */");
		out_stream.println("#ifndef FEATURE_STANDARD_JNI");
		out_stream.println("void");
		out_stream.println("execute_native(Globals *g, u16 idx);");
		out_stream.println();

		out_stream.println("/* returns VM index for native method hash */");
		out_stream.println("i32");
		out_stream.println("vm_natv_idx(u32 hash);");
		out_stream.println();

/* Start FEATURE_VM_NATIVE_PROFILING */
		out_stream.println("#ifdef FEATURE_VM_NATIVE_PROFILING");
		out_stream.println("/* returns ptr to the native function name for corresponding index */");
		out_stream.println("char *getNativeFunctionName(u16 native_index);");
		out_stream.println("#endif /* FEATURE_VM_NATIVE_PROFILING */");
		out_stream.println("#endif /*FEATURE_STANDARD_JNI*/");
		out_stream.println();
/* End FEATURE_VM_NATIVE_PROFILING */

		out_stream.println(
			"/* Declarations of native method implementations */");

		for (i = 0; i < num_natives; i++) {
			nmi = (NativeMethodInfo)native_meth_list.elementAt(i);
			m = nmi.meth;

			out_stream.print("NATEXPORT ");
			out_stream.print(Mangler.getSignatureTypeString(
								m.getSignature().getReturnSig()));
			out_stream.print(" NATCALL");
			out_stream.print(" " + nmi.mangled_name + "(");
			meth_args = m.getSignature().getArgumentSigs();
			out_stream.print("NatEnv * ");
			if (!m.isStatic()) {
				out_stream.print(", jobject");
			}
			else
			{
				out_stream.print(", jclass");
			}
			if (meth_args.hasMoreElements()) {
				out_stream.print(", ");
			}
			while (meth_args.hasMoreElements()) {
				Signature s = (Signature)meth_args.nextElement();
				out_stream.print(Mangler.getSignatureTypeString(s));
				if (meth_args.hasMoreElements()) {
					out_stream.print(", ");
				}
			}
			out_stream.println(");");
		}
		out_stream.println();
		out_stream.println("#ifdef __cplusplus");
		out_stream.println("}  /* Closing extern \"C\" */");
		out_stream.println("#endif");
	}

	public static void write_lookup_function(PrintStream out_stream) {

		out_stream.println();
		if(no_globals == false) {
			/* emit table of native method hash ids */

			out_stream.println("static const u32 vm_natvfn_tab[] = {");
			for (int n=0; n<num_natives; n++) {
				NativeMethodInfo nmi =
					(NativeMethodInfo)native_meth_list.elementAt(n);

				out_stream.print("\t0x" + Long.toString(nmi.hashval, 16)+ ",");

				out_stream.println("\t/* " + nmi.meth.defining_class.getName() +
							" " + nmi.meth.getName() + " " +
							nmi.meth.getDescriptor() + "*/");
			}

			/* final entry is an unused dummy */
			out_stream.println("\t0");
			out_stream.println("\t};");
			out_stream.println();
			out_stream.println();

			/* Start FEATURE_VM_NATIVE_PROFILING */
			out_stream.println("#ifdef FEATURE_VM_NATIVE_PROFILING");
			out_stream.println("static char *vm_natvfn_names_table[] = {");
			for (int n=0; n < num_natives; n++) {
				NativeMethodInfo nmi =
					(NativeMethodInfo)native_meth_list.elementAt(n);

				out_stream.print("\t \"" + nmi.meth.defining_class.getName() +
							" " + nmi.meth.getName() + " " +
							nmi.meth.getDescriptor());
				if(n< num_natives-1)
							out_stream.println("\",");
				else
					out_stream.print("\"");
			}

			out_stream.println("\t");
			out_stream.println("\t};");

            /* emit the getNativeFunctionName() function */
            out_stream.println();
            out_stream.println();
            out_stream.println("char *getNativeFunctionName(u16 native_index)");
            out_stream.println("{");
            out_stream.println("\treturn (vm_natvfn_names_table[native_index]);");
			out_stream.println("}");

			out_stream.println("#endif /* FEATURE_VM_NATIVE_PROFILING */");
			out_stream.println();
			out_stream.println();
			/* End FEATURE_VM_NATIVE_PROFILING */
		}

		/* emit the lookup function */
		out_stream.println("i32");
		out_stream.println("vm_natv_idx(u32 hash) {");
		if(no_globals == true) {
/* The case statement produced optimization (consequently linkage) issues */
/* on CodeWarrior 4.0.1. Instead we use a series of 'if' statements */
/*
			// emit switch statement
			out_stream.println("\tswitch(hash) {");

			for (int n = 0; n < num_natives; n++) {
				// emit case statement
				NativeMethodInfo nmi =
					(NativeMethodInfo)native_meth_list.elementAt(n);
				out_stream.println("\t\tcase 0x" +
					Long.toString(nmi.hashval, 16) + ":\treturn " + n + ";");
			}

			out_stream.println("\t}");
*/

			for (int n = 0; n < num_natives; n++) {
				// emit 'if' statement for hash value
				NativeMethodInfo nmi =
					(NativeMethodInfo)native_meth_list.elementAt(n);
				out_stream.println("\tif(hash == 0x" +
					Long.toString(nmi.hashval, 16) + ")\treturn " + n + ";");
			}

			out_stream.println("\n\treturn NATVFN_COUNT;");

		} else {
			/* emit for loop */
			out_stream.println("\tint i;");
			out_stream.println("");
			out_stream.println("\tfor (i=0; i<NATVFN_COUNT; i++)");
			out_stream.println("\t\tif (vm_natvfn_tab[i] == hash)");
			out_stream.println("\t\t\tbreak;");
			out_stream.println();
			out_stream.println("\treturn i;");
		}

		out_stream.println("}");
		out_stream.println();
		out_stream.println();
	}

	public static void write_native_case_stmt(PrintStream out_stream) {
		int i;
		int n;
		MethodInfo m;
		NativeMethodInfo nmi;
		MethodSignature meth_sig;
		Signature sigs[];
		int len;

		/* generate function execute_native() with the giant */
		/* switch statement */
		out_stream.println("void");
		out_stream.println("execute_native(Globals *env, u16 idx)");
		out_stream.println("{");
		out_stream.println("\tswitch (env->natv_idx_map[idx]) {");
		for (n = 0; n < num_natives; n++) {
			nmi = (NativeMethodInfo)native_meth_list.elementAt(n);
			m = nmi.meth;
			out_stream.println("\t\tcase " + n + ": {");
			meth_sig = m.getSignature();
			sigs = meth_sig.getArgumentSigArray();
			len = m.getNumArgs();

				// Now things get interesting.
				// First step through the arguments in reverse order and
				// pop their values into local variables.

/*** SJC(NDS) ****

This section of code has been commented out and rewritten between the block comments
below. It produces code that can be compiled on the M5 r3000 compiler.

This compiler had "issues" with the I64_MAKE macro being used as part of a variable
declaration. The new code fixes this.

Where originally this would generate:

{
	jlong arg1 = I64_MAKE(env->Op_stack[-2], env->Op_stack[-1]);
	jlong retval = somemethod( env, arg1 );
	*--(env->Op_stack) = I64_HI(retval);
	*--(env->Op_stack) = I64_LO(retval);
	break;
}

The new generator will write:

{
	jlong arg1;
	jlong retval;
	arg1 = I64_MAKE(env->Op_stack[-2], env->Op_stack[-1]);
	retval = somemethod( env, arg1 );
	*--(env->Op_stack) = I64_HI(retval);
	*--(env->Op_stack) = I64_LO(retval);
	break;
}

Which all of our compilers are happy with.



			for (i = m.getNumArgs() - 1; i >= 0; i--) {
				Signature arg_sig = sigs[i];
				String sig_string = Mangler.getSignatureTypeString(arg_sig);
				if (arg_sig.getFieldSize() == 4) {
					out_stream.println("\t\t\t" + sig_string + " arg" + i +
						" = (" + sig_string + ")*(env->Op_stack)++;");
				} else {
					out_stream.println("\t\t\t" + sig_string + " arg" + i +
						" = (env->Op_stack += 2, " +
						"I64_MAKE(env->Op_stack[-2], env->Op_stack[-1]));");
				}
			}


			if (!m.isStatic()) {
				out_stream.println("\t\t\tjobject obj = (jobject)*(env->Op_stack)++;");
			}

			out_stream.println();

			out_stream.print("\t\t\t");
			Signature ret_sig = meth_sig.getReturnSig();
			if (ret_sig.getDataType() != Signature.SIG_VOID) {
				out_stream.print(Mangler.getSignatureTypeString(ret_sig) +
					" retval = ");
			}

************** */
			Signature ret_sig;

			for (i = m.getNumArgs() - 1; i >= 0; i--) {
				Signature arg_sig = sigs[i];
				String sig_string = Mangler.getSignatureTypeString(arg_sig);
				out_stream.println("\t\t\t" + sig_string + " arg" + i + ";" );
			}

			if (!m.isStatic()) {
				out_stream.println("\t\t\tjobject obj;");
			}
			else
			{
				out_stream.println("\t\t\tjclass cls = 0;");
			}
			out_stream.print("\t\t\t");
			ret_sig = meth_sig.getReturnSig();
			if (ret_sig.getDataType() != Signature.SIG_VOID) {
				out_stream.print(Mangler.getSignatureTypeString(ret_sig) + " retval;" );
			}

			out_stream.println();

			for (i = m.getNumArgs() - 1; i >= 0; i--) {
				Signature arg_sig = sigs[i];
				String sig_string = Mangler.getSignatureTypeString(arg_sig);
				if (arg_sig.getFieldSize() == 4) {
					out_stream.println("\t\t\targ" + i +
						" = (" + sig_string + ")*(env->Op_stack)++;");
				} else {
					out_stream.println("\t\t\targ" + i +
						" = (env->Op_stack += 2, " +
						"I64_MAKE(env->Op_stack[-2], env->Op_stack[-1]));");
				}
			}


			if (!m.isStatic()) {
				out_stream.println("\t\t\tobj = (jobject)*(env->Op_stack)++;");
			}

			out_stream.println();

			out_stream.print("\t\t\t");
			ret_sig = meth_sig.getReturnSig();
			if (ret_sig.getDataType() != Signature.SIG_VOID) {
				out_stream.print("retval = ");
			}

/* ****************** */

			out_stream.print(nmi.mangled_name + "(");
			out_stream.print("env ");
			if (!m.isStatic()) {
				out_stream.print(", obj");
			}
			else
			{
				out_stream.print(", cls");
			}
			if (len > 0) {
				out_stream.print(", ");
			}
			for (i = 0; i < len; i++) {
				out_stream.print("arg" + i);
				if (i < (len - 1)) {
					out_stream.print(", ");
				}
			}

			out_stream.println(");");
			if (ret_sig.getDataType() != Signature.SIG_VOID) {
				if (ret_sig.getFieldSize() == 4) {
					out_stream.println("\t\t\t*--(env->Op_stack) = (i32)retval;");
				} else {
					out_stream.println("\t\t\t*--(env->Op_stack) = I64_HI(retval);");
					out_stream.println("\t\t\t*--(env->Op_stack) = I64_LO(retval);");
				}
			}
			out_stream.println("\t\t\t}");
			out_stream.println("\t\t\tbreak;");
		}

		out_stream.println("\t\tdefault:");
		out_stream.println("\t\t\t/* error */");
		out_stream.println("\t\t\t/* TODO: throw an exception */");
		out_stream.println("\t\t\tPDdbg_msg(\"Could not resolve native method "
			+ " %d\\n\", idx);");
		out_stream.println("\t}");

		out_stream.println("}");
		out_stream.println();
	}

	public static void write_native_func_array(PrintStream out_stream) {
		int n;
		NativeMethodInfo nmi;

		out_stream.println("\n");
		out_stream.println("typedef void (*NATIVE_FUNCTION)(Globals *env);\n");
		out_stream.println("static const NATIVE_FUNCTION vm_native_functions[] = {");
		/* Next two lines are added for efficiency */
		nmi = (NativeMethodInfo)native_meth_list.elementAt(0);
		out_stream.print("\t\t/*0*/\t" + nmi.mangled_name);
		for (n = 1; n < num_natives; n++) {
			nmi = (NativeMethodInfo)native_meth_list.elementAt(n);

			out_stream.print("_wrapper,\t\n\t\t/*"+Integer.toString(n)+"*/\t"+ nmi.mangled_name);

		}
		out_stream.println("_wrapper\n};\n");
	}
	private static void write_native_func_call(PrintStream out_stream) {
		out_stream.println("void execute_native(Globals *env, u16 idx)");
		out_stream.println("{");
		out_stream.println("\tif(env->natv_idx_map[idx] >= NATVFN_COUNT)");
		out_stream.println("\t{");
		out_stream.println("\t\tPDdbg_msg(\"Could not resolve native method  %d\\n\", idx);");
		out_stream.println("\t} else {");
		out_stream.println("\t\tvm_native_functions[env->natv_idx_map[idx]](env);");
		out_stream.println("\t}");
		out_stream.println("}");
	}
	private static void write_native_wrapper_func(PrintStream out_stream) {
		int n;
		NativeMethodInfo nmi;
		for (n = 0; n < num_natives; n++) {
			nmi = (NativeMethodInfo)native_meth_list.elementAt(n);
			out_stream.print("static void " + nmi.mangled_name + "_wrapper(Globals *env)");
			out_stream.println("{");
			write_native_wrapper_body(out_stream, nmi);
			out_stream.println("}");
		}
	}
	private static void write_native_wrapper_body(PrintStream out_stream,
												 NativeMethodInfo nmi)
	{
		int i;
		int n;
		MethodInfo m;
		MethodSignature meth_sig;
		Signature sigs[];
		int len;
		Signature ret_sig;

		m = nmi.meth;
		meth_sig = m.getSignature();
		sigs = meth_sig.getArgumentSigArray();
		len = m.getNumArgs();

		for (i = m.getNumArgs() - 1; i >= 0; i--) {
			Signature arg_sig = sigs[i];
			String sig_string = Mangler.getSignatureTypeString(arg_sig);
			out_stream.println("\t" + sig_string + " arg" + i + ";" );
		}

		if (!m.isStatic()) {
			out_stream.println("\tjobject obj;");
		}
		else
		{
			out_stream.println("\tjclass cls = 0;");
		}
		out_stream.print("\t");
		ret_sig = meth_sig.getReturnSig();
		if (ret_sig.getDataType() != Signature.SIG_VOID) {
			out_stream.print(Mangler.getSignatureTypeString(ret_sig) + " retval;" );
		}

		out_stream.println();

		for (i = m.getNumArgs() - 1; i >= 0; i--) {
			Signature arg_sig = sigs[i];
			String sig_string = Mangler.getSignatureTypeString(arg_sig);
			if (arg_sig.getFieldSize() == 4) {
				out_stream.println("\targ" + i +
					" = (" + sig_string + ")*(env->Op_stack)++;");
			} else {
				out_stream.println("\targ" + i +
					" = (env->Op_stack += 2, " +
					"I64_MAKE(env->Op_stack[-2], env->Op_stack[-1]));");
			}
		}


		if (!m.isStatic()) {
			out_stream.println("\tobj = (jobject)*(env->Op_stack)++;");
		}

		out_stream.println();

		out_stream.print("\t");
		ret_sig = meth_sig.getReturnSig();
		if (ret_sig.getDataType() != Signature.SIG_VOID) {
			out_stream.print("retval = ");
		}

		out_stream.print(nmi.mangled_name + "(");
		out_stream.print("env");
		if (!m.isStatic()) {
			out_stream.print(", obj");
		}
		else
		{
			out_stream.print(", cls");
		}
		if (len > 0) {
			out_stream.print(", ");
		}
		for (i = 0; i < len; i++) {
			out_stream.print("arg" + i);
			if (i < (len - 1)) {
				out_stream.print(", ");
			}
		}

		out_stream.println(");");
		if (ret_sig.getDataType() != Signature.SIG_VOID) {
			if (ret_sig.getFieldSize() == 4) {
				out_stream.println("\t*--(env->Op_stack) = (i32)retval;");
			} else {
				out_stream.println("\t*--(env->Op_stack) = I64_HI(retval);");
				out_stream.println("\t*--(env->Op_stack) = I64_LO(retval);");
			}
		}
	}

	public static void write_native_case_stmt_new(PrintStream out_stream) {
		write_native_wrapper_func(out_stream);
		write_native_func_array(out_stream);
		write_native_func_call(out_stream);
	}


	public static String string_to_stub_name(MethodInfo m, String sig_name) {
		char c[] = sig_name.toCharArray();
		int i;
		int len = c.length;
		StringBuffer stub_name = new StringBuffer(len);
		stub_name.append("mc_stub_");
		if (m.isStatic()) {
			stub_name.append("S_");
		} else {
			stub_name.append("I_");
		}
		for (i = 1; i < len; i++) {
			if (c[i] == 'L') {
				stub_name.append('L');
				while (c[++i] != ';')
					;
			} else if (c[i] == '[') {
				stub_name.append('L');
				while (c[++i] == '[')
					;
				if (c[i] == 'L') {
					while (c[++i] != ';')
						;
				}
			} else if (c[i] == ')') {
				if (c[i-1] == '(') {
					stub_name.append('V');
				}
				stub_name.append('_');
			} else {
				stub_name.append(c[i]);
			}
		}
		return stub_name.toString();
	}

	public static void dump_sigs() {
		Enumeration e;
		System.out.println("Unique sigs");
		e = signatures.elements();
		while (e.hasMoreElements()) {
			String sig_name = ((MethodInfo)e.nextElement())
												.getSignature().getRawSig();
			System.out.println(sig_name);
		}
	}

	public static boolean add_class(InputStream is) {
		ClassFile cf = null;
		try {
			cf = new ClassFile(is);
			is.close();
			if (be_verbose) {
				System.out.println("Loaded class " + cf.getName());
			}
			class_list.addElement(cf);
		} catch (Exception e) {
			return false;
		}
		return true;
	}

	public static boolean open_files() {
		int i;
		int len = input_files.size();
		String in_fname;
		File in_file;

		for (i = 0; i < len; i++) {
			in_fname = (String)(input_files.elementAt(i));
			try {
				in_file = new File(in_fname);
				if (!in_file.exists()) {
					System.err.println("File " + in_fname + " does not exist");
					return false;
				}
				if (!in_file.isFile()) {
					System.err.println("File " + in_fname + " is not a file");
					return false;
				}
				String lower_name = in_fname.toLowerCase();
				if (lower_name.endsWith(".class")) {
					if (!add_class(new BufferedInputStream(
										new FileInputStream(in_file)))) {
						System.err.println("Could not load class from file " +
								in_fname);
						return false;
					}
				} else if (lower_name.endsWith(".zip") ||
											lower_name.endsWith("jar")) {
					ZipFile zf = new ZipFile(in_file);
					Enumeration clist = zf.entries();
					while (clist.hasMoreElements()) {
						ZipEntry ze = (ZipEntry)clist.nextElement();
						if (ze.getName().toLowerCase().endsWith(".class")) {
							if (!add_class(new BufferedInputStream(
													zf.getInputStream(ze)))) {
								System.err.println("Could not add class " +
									ze.getName() + " from archive " + in_fname);
								return false;
							}
						}
					}
				} else {
					System.err.println(in_fname + ": Only .class, .zip, and " +
								".jar files can be handled by NativeGen");
					return false;
				}
			} catch (Exception e) {
				System.err.println("Got exception " + e + " while trying to");
				System.err.println("open file " + in_fname);
				return false;
			}
		}
		return true;
	}

	/*
		Parse the command line arguments supplied to the tool.
		Return true if arguments parsed successfully, false otherwise.
	 */
	public static boolean parse_args(String[] args) {
		int i;

		for (i = 0; i < args.length; i++) {
			if (!args[i].startsWith("-")) {
				break;
			}
			if (args[i].equals("-o")) {
				if ((i+1) < args.length) {
					output_fname = args[i+1];
					++i;
				} else {
					System.err.println("Must supply filename after -o");
					return false;
				}
			} else if (args[i].equals("-noglobals")) {
				no_globals = true;
			} else if (args[i].equals("-v")) {
				be_verbose = true;
			} else {
				System.err.println("Unrecognized argument " + args[i]);
				return false;
			}
		}
		for (; i < args.length; i++) {
			input_files.addElement(args[i]);
		}

		if (input_files.size() == 0) {
			System.err.println("Must supply at least one input file");
			return false;
		}
		return true;
	}

	public static void initialize_vars() {
		input_files = new Vector();
		class_list = new Vector();
		output_fname = "nat";
		be_verbose = false;
		no_globals = false;
		signatures = new Hashtable();
		native_meth_list = new Vector();
		hdr_stream = null;
		src_stream = null;
		num_natives = 0;
	}

	public static void usage() {
		for (int i = 0; i < usage_msg.length; i++) {
			System.err.println(usage_msg[i]);
		}
	}

	/*
     * fullname is formed by concatenation of internal classname,
	 * simple method name and method signature
     */
	static long hash_meth(String fullname)
	{
		long hash=0;
		int i;

		for(i=0; i<fullname.length(); i++)
			hash = 131*hash + fullname.charAt(i);

		return (hash & 0xFFFFFFFFL);
	}

	static String usage_msg[] = {
"NativeGen is a program used to generate stubs for all native methods",
"to be used by MicroChai.  It takes as input one or more class libraries.",
"These class libraries can be raw .class files, .zip archives, or .jar",
"archives.  By default the name of the output file created is",
"nat.h.  However, using the -o <fname> argument, you can have it",
"generate a different file name.  Do not supply the .h suffix - it will",
"be added for you by NativeGen.",
"If you want verbose output, specify -v."
	};

}

