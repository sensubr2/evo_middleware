using System;

namespace NativeCodeGen.Src
{
	using System.Text;
	using NativeCodeGen.Src.Parser.Common;
	using NativeCodeGen.Src.Parser.Common.ConstPool;

	/// <summary>
	/// Summary description for HeaderGen.
	/// </summary>
	public class HeaderGenerator
	{
		private StringBuilder stringBuilder;
		private static HeaderGenerator obj = new HeaderGenerator();
		private ClassFile parsedFile;

		private HeaderGenerator()
		{
		}
		public static HeaderGenerator getInstance()
		{
			return obj;
		}
		public string generateHeader(ClassFile parsedFile, bool innerClass)
		{
			try
			{
				string className = null;
				this.parsedFile = parsedFile;
				bool headerAdded = false; 
				stringBuilder = new StringBuilder();

				/* Define a class for the object if there is any instance member */ 
				if(!innerClass && instanceMemberPresent())
				{
					addHeader(); 
					headerAdded = true;
					addClassStructure(stringBuilder);
					stringBuilder.Append("\n");
				}
				if(nativeMemberPresent())
				{
					if(!headerAdded)
					{
						addHeader();
						headerAdded = true;
					}
					
					className = parsedFile.getName();
					className = className.Substring(className.LastIndexOf("/") + 1);
					for(int i = 0; i < parsedFile.methods_count; i++)
					{
						bool overloadedNative = overloadedNativeMethodPresent(parsedFile.methods[i]);
						addMethodInfo(stringBuilder, 
							className, 
							parsedFile.methods[i], 
							overloadedNative);
					}
				}
				if(headerAdded)
				{
					stringBuilder.Append("#endif /*_NAT_" + className.ToUpper() + "_H_ */\n");
				}
			}
			catch(Exception e){}
			string str = stringBuilder.ToString();
			Debug.printDebug(str);
			return str;
		}
		private void addMethodInfo(StringBuilder stringBuilder, 
			String className, 
			MethodInfo methodInfo,
			bool overloaded)
		{
			if(methodInfo.isNative())
			{
				stringBuilder.Append("#define ");
				stringBuilder.Append(this.getClassNameString(className, true).ToUpper());
				stringBuilder.Append("_"+methodInfo.getName());
				stringBuilder.Append(" \\\n\t\t");
				stringBuilder.Append(methodInfo.getNativeName(overloaded) + "\n\n");
			}
		}
		private bool overloadedNativeMethodPresent(MethodInfo methodInfo)
		{
			for(int j = 0; j < parsedFile.methods.Length; j++)
			{
				MethodInfo temp = parsedFile.methods[j];
				if(temp.isNative() && (temp != methodInfo))
				{
					if(methodInfo.getName().CompareTo(temp.getName()) == 0)
					{
						return true;
					}
				}
			}
			return false;
		}
		private bool nativeMemberPresent()
		{
			/* Chcek if there is any native method. */
			for(int i = 0; i < parsedFile.methods_count; i++)
			{
				MethodInfo method = parsedFile.methods[i];
				if(method.isNative())
				{
					return true;
				}
			}
			return false;
		}
		private bool instanceMemberPresent()
		{
			/* Chcek if there is any non static member variable. */
			for(int i = 0; i < parsedFile.fields_count; i++)
			{
				FieldInfo field = parsedFile.fields[i];
				if(!field.isStatic())
				{
					return true;
				}
			}
			return false;
		}
		private void addClassStructure(StringBuilder stringBuilder)
		{
			String className = getClassString(parsedFile.constant_pool[parsedFile.this_class]).ToLower();
			className = getClassNameString(className, true);
			stringBuilder.Append("typedef struct _nat_" + className + "_ \n{\n");
			for(int i = 0; i < parsedFile.fields_count; i++)
			{
				FieldInfo field = parsedFile.fields[i];
				if(!field.isStatic())
				{
					stringBuilder.Append("\t" + getFieldString(parsedFile.constant_pool[field.descriptorIndex], parsedFile.constant_pool[field.nameIndex]) + ";\n");
				}
			}
			stringBuilder.Append("}NAT_" + className.ToUpper() + ";");
			
			stringBuilder.Append("\n\n");

			stringBuilder.Append("#ifndef FEATURE_STANDARD_JNI\n\n"); 

			stringBuilder.Append("typedef NAT_"+className.ToUpper()+"* NAT_" + className.ToUpper() + "_OBJREF;\n"); 
			stringBuilder.Append("#define NAT_GET_OBJREF(env, obj) 	GET_OBJPTR(env, obj)\n\n");
			
			/* Define field constants for mchai */
			for(int i = 0; i < parsedFile.fields_count; i++)
			{
				FieldInfo field = parsedFile.fields[i];
				if(!field.isStatic())
				{
					string fieldName = parsedFile.constant_pool[field.nameIndex].ToString();
					stringBuilder.Append("#define " + className.ToUpper() + "_" + fieldName.ToUpper() + " " + fieldName);	
					string descName = parsedFile.constant_pool[field.descriptorIndex].ToString();
					descName = getTypeInfoIfPrimitive(descName);
					if(descName != null)
					{
						stringBuilder.Append("\t/* Use this define with NAT_GET_" + descName.ToUpper() + "() */");  
					}
					stringBuilder.Append("\n");
				}
			}
			stringBuilder.Append("\n#else /* FEATURE_STANDARD_JNI */\n\n"); 
			
			stringBuilder.Append("typedef jobject NAT_COREAUDIO_OBJREF;\n"); 
			stringBuilder.Append("#define NAT_GET_OBJREF(env, obj) 		obj\n\n");
			
			/* Define field constants for std JNI */
			for(int i = 0; i < parsedFile.fields_count; i++)
			{
				FieldInfo field = parsedFile.fields[i];
				if(!field.isStatic())
				{
					string fieldName = parsedFile.constant_pool[field.nameIndex].ToString();
					stringBuilder.Append("#define " + getClassNameString(className, false).ToUpper() + "_" + fieldName.ToUpper() + " \"" + fieldName + "\"");	
					string descName = parsedFile.constant_pool[field.descriptorIndex].ToString();
					descName = getTypeInfoIfPrimitive(descName);
					if(descName != null)
					{
						stringBuilder.Append("\t/* Use this define with NAT_GET_" + descName.ToUpper() + "() */");  
					}
					stringBuilder.Append("\n");
				}
			}
			stringBuilder.Append("\n#endif /* FEATURE_STANDARD_JNI */"); 
		}
		private string getTypeInfoIfPrimitive(string name)
		{
			String retVal = null;
			switch(name[0])
			{
				case 'Z':
					retVal = "boolean";
					break;
				case 'S':
					retVal = "short";
					break;
				case 'B':
					retVal = "byte";
					break;
				case 'I':
					retVal = "int";
					break;
			}
			return retVal;
		}
		private string getClassString(ConstantPoolInfo info)
		{
			string str = info.ToString();
			int last = str.LastIndexOf("/");
			if(last > 0)
			{
				return str.Substring(last+1);
			}
			else
			{
				return str;
			}
		}
		private string getClassNameString(String className, bool replaceDollerSignOnly)
		{
			if(replaceDollerSignOnly)
			{
				return className.Replace("$", "__");
			}
			return className.Replace("$", "_00024");
		}
		
		private string getFieldString(ConstantPoolInfo type, ConstantPoolInfo name)
		{
			string str = type.ToString();
			/* Chevk if its an object reference */
			if(str.Substring(0,1).CompareTo("L") == 0)
			{
				return "jobject " + name.ToString();
			}
			else
			{
				NativeCodeGen.Src.Parser.ClassFileParser parser = NativeCodeGen.Src.Parser.ClassFileParser.getInstance();
				str = parser.interpretDescriptorString(str);
				str = "j" + str + " " + name.ToString(); 
				return str;
			}
		}
		private void addHeader()
		{
			string className = getClassNameString(parsedFile.getName(), true);
			className = className.Substring(className.LastIndexOf("/") + 1);
			
			stringBuilder.Append("/*****************************************************************************\n*  Copyright (c) 2003  : NDS Ltd.\n*\n*  P R O P R I E T A R Y        C O N F I D E N T I A L\n*\n*  The copyright of this document is vested in NDS Ltd. without\n*  whose prior written permission its contents must not be published,adapted\n*  or reproduced in any form or disclosed or issued to any third party.\n******************************************************************************\n*\n*  Project Name     : NDS VmEngine\n*  Task/Module Name : VM native methods\n*  File Name        : ");
			stringBuilder.Append(className.ToLower() + ".h");
			stringBuilder.Append("\n*  Author           : \n*  Originated       : \n*\n*  Description      : Implementation of ");
			stringBuilder.Append(parsedFile.getName().Replace("/", "."));
			stringBuilder.Append(" native\n*                     methods\n*\n*  Native method names are autogenerated and cannot adhere to coding standard.\n*\n******************************************************************************\n*\n*  Last Modification  (Ref. PVCS for Modification History)\n*  -------------------------------------------------------\n*\n******************************************************************************/\n");

			stringBuilder.Append("\n\n#ifndef _NAT_" + className.ToUpper() + "_H_");
			stringBuilder.Append("\n#define _NAT_" + className.ToUpper() + "_H_\n\n");
		}
	}
}
