/*****************************************************************************
*  Copyright (c) 2005  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : XTV
*  Task/Module Name    : XTV Object Generator
*  File Name           :
*  Author              : Dooby Harvey & Avi Fruchter
*  Originated          :
*
*  \PURPOSE: Generator for Xobject files -- For each type in the input files
*            The generator creates auxiliary functions such as serialize, 
*            deserialize, to_string, free etc. 
*            Note: The name 'Xobject' is because of similarity to functions in a Java object.
*
*            Uses CINT C interpreter.
*
*  given a list of APIs, the generator creates the following files:
*  ================================================================
*  XOBJECT_structs.h   Auxiliary functions for different types.
*  XOBJECT_structs.c   Implements XOBJECT_structs.h
*
*  !!! NOTE: The input files must have proper RPC tags/comments.
*
******************************************************************************/


/*****************************************************************************\
  \Include files
\*****************************************************************************/

/* project include files */
#include "NDScodeGenerator.h"


/*****************************************************************************\
  \Definitions
\*****************************************************************************/

/* version definitions for WHAT.COM */
static const char *FILE_NAME    =	"$Workfile: XOBJECTgenerator.cpp $";
static const char *FILE_VERSION	=	"$Revision: 6 $";
/*#define BUILD_DATE __DATE__" " __TIME__*/

static const char *_ver_version_str = "@(#)XOBJECTgenerator.cpp version 1.1"; 

/* types of functions for the XOBJECT_structs file*/
typedef enum _XOBJECTfuncType
{
    SERIALIZE_P,         /* serialize a given sequence of arguments on buffer */
    SIZEOF_SERIALIZE_P,  /* get size in bytes it would take to serialize the argument on buffer */
	DESERIALIZE_P,		 /* deserialize the value on buffer to the given pointer (opposite of serialize)*/
	FREE_P,				 /* free memory allocated to the given pointer (by previous calls to deserialize) */
	GET_SIZE_NULLTERM_P, /* get size of a null-terminated sequence of elements*/
	TOSTRING_P           /* get a string (nell terminated char*) represenation of argument*/

} XOBJECTfuncType;


/*****************************************************************************\
  \Constants
\*****************************************************************************/


/*****************************************************************************\
  \Variables
\*****************************************************************************/

/* generated files */
static FILE *xobjectCfile; /* XOBJECT files */
static FILE *xobjectHfile;

char patchBuf[MAX_LINE+100]; /* patch string for fprintf crash (used as a buffer for fprintf)*/


/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

/* functions for generating code for serialize/deserialize XOBJECT files */
static void printXobjectFilesHeaders();
static void deanonymizeType (char *typeName);
static void buildXobjectFunctions(char *typeName);
static void buildXobjectFunction(char *typeName, XOBJECTfuncType type);
static void buildBasicXobject(char *typeName, XOBJECTfuncType type);
static void buildTypedefXobject(char *typeName, XOBJECTfuncType type);
static void buildStructXobject(char *typeName, XOBJECTfuncType type);
static void buildUnionXobject(char *typeName, XOBJECTfuncType type);
static void buildDataMemberXobject(G__DataMemberInfo& dat, XOBJECTfuncType type,char *parentStructName);
static void buildEnumXobject(XOBJECTfuncType type);


/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/*===========================================================================*/
void runGenerator()
{
    
	TRACEMSG ("runXOBJECTgenerator()\n");
	char filePath[MAX_FILE_NAME];
	
	/* print start message */
	OUTMSG("%s\n",_ver_version_str);
	OUTMSG("Generating XOBJECT files:\n\n");

	/* create a list of the types */
    createTypesList();

	/* open XOBJECT C file */
    sprintf(filePath, "%s\\XOBJECT_structs.c", outDirName);
	TRACEMSG ("Creating %s ...\n", filePath);
    if ( (xobjectCfile = fopen(filePath,"w")) == NULL )
	{
		ERRMSG("could not open file: '%s'\n", filePath);
		exitError();
    }
    
	
	/* open XOBJECT H file */
    sprintf(filePath, "%s\\XOBJECT_structs.h", outDirName);
	TRACEMSG ("Creating %s ...\n", filePath);
    if ( (xobjectHfile = fopen(filePath,"w")) == NULL )
	{
		ERRMSG("could not open file: '%s'\n", filePath);
		exitError();
    }
    
	/* print headers for the serialize files */
	printXobjectFilesHeaders();
	
	/* build the functions for each type */
	for (int structNum = 0;  structNum < structLastIndex ; structNum++) {
		buildXobjectFunctions(structList[structNum]);
    }
	
	/*in the 'h' file we must end the ifndef (written by printXobjectFilesHeaders()) */
	sprintf(patchBuf,"\n\n#endif\n\n"), fputs(patchBuf, xobjectHfile);
	
	/*close both XOBJECT files*/
	fclose(xobjectCfile);
    fclose(xobjectHfile);
	
	return;
}


/*---------------------------------------------------------------------------*/
static void printXobjectFilesHeaders()
/*!<
  \Description: Print the headers of the XOBJECT_structs.h and XOBJECT_structs.c files.
\*---------------------------------------------------------------------------*/
{	
	TRACEMSG("printXobjectFilesHeaders()\n");
	char temp[MAX_LINE];

	/* print header comments*/
	printFileHeader(xobjectCfile, "XOBJECT_structs.c","Implementation of XOBJECT_structs interface.\n", _ver_version_str);
    printFileHeader(xobjectHfile, "XOBJECT_structs.h","XOBJECT functions for different types, which allow serialization of c types.\n", _ver_version_str);

	/* add include files and initialization code */
	sprintf(temp,"INCLUDE FILES");
	printSectionHeader(temp,xobjectCfile);
	printSectionHeader(temp,xobjectHfile);
	
	/* C file */ 
	sprintf(patchBuf,"#include \"XOBJECT_structs.h\"\n\n"), fputs(patchBuf, xobjectCfile);
	sprintf(patchBuf,"#if defined(__ghs) /* For Green Hills Multi - use xmalloc */\n"), fputs(patchBuf, xobjectCfile);
	sprintf(patchBuf,"#include \"Xmalloc.h\"\n#endif\n\n"), fputs(patchBuf, xobjectCfile);
        
    /* H file */ 
	sprintf(patchBuf,"#ifndef XOBJECT_STRUCTS_H\n#define XOBJECT_STRUCTS_H\n\n"), fputs(patchBuf, xobjectHfile);
    sprintf(patchBuf,"#include \"XOBJECT_basic.h\"\n\n"), fputs(patchBuf, xobjectHfile);
	for (int j=0;j<numIncludeFiles;j++) { /* include all the APIs */
		sprintf(patchBuf,"#include \"%s\"\n",includeFiles[j]), fputs(patchBuf, xobjectHfile);
	}
	
	

	/* H file */
	/* add global definitions and variables */
	sprintf(temp,"GLOBAL DEFINITIONS AND VARIABLES");
	printSectionHeader(temp,xobjectHfile);
	
	/* generate the "deanonimized" types */
	for (int structNum = structLastIndex;  structNum >= 0 ; structNum--) {
		if(strstr(structList[structNum],"::")) {
			TRACEMSG ("shai: deanonymizeType %s ...\n", structList[structNum]);
			deanonymizeType (structList[structNum]);					
		}
	}
	

	/* H and C files */

	/* add functions header */
	sprintf(temp,"FUNCTIONS");
	
	printSectionHeader(temp,xobjectCfile);
	printSectionHeader(temp,xobjectHfile);
	
	return;
}


/*---------------------------------------------------------------------------*/
static void deanonymizeType 
(
 char* typeName /* name of a type with anonymous subtypes */
 )
 /*!<
  \Description: Adds a typedef to nested anonymous types in XOBJECT_structs.h file. 
  \             (written by Shai Kroner - modified by Dooby Harvey)
\*---------------------------------------------------------------------------*/
{
	
	TRACEMSG("deanonymizeType: start type %s\n", typeName);
	  	
	char typeCallName[MAX_TYPE_NAME];
	char element[7];
	char normalizedTypeName[MAX_TYPE_NAME];
	char normalizedMemberTypeName[MAX_TYPE_NAME];
	char arraySize[MAX_VAR_NAME];
	arraySize[0]='\0';
	sprintf(typeCallName,typeName);	
	G__TypeInfo sType(typeCallName);
	G__ClassInfo cls(sType.TrueName()); /* info about our struct*/
	G__DataMemberInfo dat(cls);  /* info about our struct's data members*/
    long property = sType.Property();
	if(property&G__BIT_ISCLASS)  sprintf (element,"class");
    else if(property&G__BIT_ISSTRUCT) sprintf(element,"struct");
    else if(property&G__BIT_ISUNION)  sprintf(element,"union");
    else if(property&G__BIT_ISENUM)   sprintf(element,"enum");
	else return; /* better error handling should be implemented... */
	
	TRACEMSG("deanonymizeType: element is %s\n", element);
	sprintf(normalizedTypeName,typeName);
	removeWhiteSpace(normalizedTypeName);
	replaceStr(normalizedTypeName, "::","_");
	TRACEMSG("deanonymizeType: normalizedTypeName is %s\n", normalizedTypeName);
	
	/* begin writing the typedef */
	sprintf(patchBuf,"\n/* typedef for an anonymous sub-type  */\ntypedef %s %s {\n",element,normalizedTypeName), fputs(patchBuf, xobjectHfile);
	
	/* inside the struct - declare it's data members */
	while (dat.Next()) {
		
		/* get info about data member */
		long property = dat.Property();

		/* get and manipulate the member's type name */
		sprintf(normalizedMemberTypeName,dat.Type()->Name() );
		removeWhiteSpace (normalizedMemberTypeName);
		addPrefixToType (normalizedMemberTypeName);
		replaceStr(normalizedMemberTypeName,"::","_");

		/* deal with a data member which is an array -- need to declare with size: x[a][b][c] */
		if (property & G__BIT_ISARRAY) {
			for(int k=0; k<dat.ArrayDim(); k++) {
				sprintf(patchBuf,"[%d]",dat.MaxIndex(k));
				strcat(arraySize,patchBuf);
			}	
		}
		
		/* print data mamber declaration */
		sprintf(patchBuf,"\t\%s %s%s;\n",normalizedMemberTypeName,getArgName(dat.Name()),arraySize), fputs(patchBuf, xobjectHfile);			
		arraySize[0]='\0'; /* reset array size */
		TRACEMSG("deanonymizeType: adding member %s %s\n", normalizedMemberTypeName,dat.Name());			    
	}
	sprintf(patchBuf,"} _%s;\n\n",normalizedTypeName), fputs(patchBuf, xobjectHfile);
	
	return;
}


/*---------------------------------------------------------------------------*/
static void buildXobjectFunctions
(
 char* typeName /* Name of a struct type. */
 )
/*!<
  \Description: create all serialize functions for given structure type.
\*---------------------------------------------------------------------------*/
{
	TRACEMSG("buildXobjectFunctions()\n");

	/*print section header in both files*/
	char msg[MAX_LINE];
	sprintf(msg, "Xobject functions for %s",typeName);

	printSectionHeader(msg,xobjectCfile);
	printSectionHeader(msg,xobjectHfile);

    
	/*add an 'ifndef' to avoid multiple definitions of serialize functions for this type */
	sprintf(msg, "_FUNCS_%s_",typeName); /* create name of define: "_FUNCS_typeName_" */
	removeWhiteSpace(msg);
	replaceStr(msg,"::","_");
	replaceStr(msg,"*","");

	/*now print the ifndef */
	sprintf(patchBuf,"#ifndef %sH_\n",msg), fputs(patchBuf, xobjectHfile);
	sprintf(patchBuf,"#define %sH_\n\n",msg), fputs(patchBuf, xobjectHfile);
	sprintf(patchBuf,"#ifndef %sC_\n",msg), fputs(patchBuf, xobjectCfile);
	sprintf(patchBuf,"#define %sC_\n\n",msg), fputs(patchBuf, xobjectCfile);


    /*now create all XOBJECT functions for the type*/
    buildXobjectFunction(typeName, SERIALIZE_P);
    buildXobjectFunction(typeName, SIZEOF_SERIALIZE_P);
    buildXobjectFunction(typeName, DESERIALIZE_P);
    buildXobjectFunction(typeName, FREE_P);
	buildXobjectFunction(typeName, GET_SIZE_NULLTERM_P);
	buildXobjectFunction(typeName, TOSTRING_P);

	/* print the endif */
	sprintf(patchBuf,"#endif /*%s*/\n",msg), fputs(patchBuf, xobjectHfile);
	sprintf(patchBuf,"#endif /*%s*/\n",msg), fputs(patchBuf, xobjectCfile);

	return;
}


/*---------------------------------------------------------------------------*/
static void buildXobjectFunction
(
 char* typeName, /* name of struct type */
 XOBJECTfuncType type /* what serialize function to build */
 )
/*!<
  \Description: Builds a specific serialize function for the given type.
  \Note: This function only prints the header of the function and then calls
  \      the proper method which builds the actual function itself.
\*---------------------------------------------------------------------------*/

{
	TRACEMSG("buildXobjectFunction: typeName %s, XOBJECTfuncType = %d\n", typeName,type);
    char typeCallName[MAX_TYPE_NAME];
	sprintf(typeCallName,typeName);

	/*get info about type - to determine what kind of serialize function it needs:
      for typdefs or structs*/
	G__TypeInfo sType(typeCallName);
    long property = sType.Property();
	
	/* 'clean' the struct name*/
    removeConst(typeCallName);
	replaceStr(typeCallName,"*","");
	removeWhiteSpace(typeCallName);
	replaceStr(typeCallName,"::","_");

    TRACEMSG("buildXobjectFunction: typeName %s, property = 0x%x, XOBJECTfuncType = %d\n", typeName, property,type);
	
	/* check if we are building a function for a null terminated array*/
	if (type==GET_SIZE_NULLTERM_P) {
		/* neither struct nor union can have NULL value so return without creating a nullterm function */
		if((property & G__BIT_ISSTRUCT) || (property & G__BIT_ISUNION)){
			return;
		}
	}

	/* remove :: from type name*/
	char normalizedType[MAX_TYPE_NAME]; 
	sprintf(normalizedType,typeName);
	
	addPrefixToType(normalizedType);
	
	replaceStr(normalizedType,"::","_");
	


	/*print function headers in serialize h and c files*/
    sprintf(patchBuf, "/*===========================================================================*/\n"), fputs(patchBuf, xobjectCfile);
    sprintf(patchBuf, "/*===========================================================================*/\n"), fputs(patchBuf, xobjectHfile);

	/*print function prototype and comments in 'h' and 'c' files*/
    switch(type) 
	{
    case SERIALIZE_P: 
		
		/* C file */
		sprintf(patchBuf,"XOBJECT_STATUS XOBJECT_serialize_%s\n(\n",typeCallName), fputs(patchBuf, xobjectCfile);
        sprintf(patchBuf,"\tchar *buf,\n\tconst %s *arg,\n\tlong num_args,\n\tlong *offset\n)\n{\n",normalizedType), fputs(patchBuf, xobjectCfile);
        
		/* H file */
		sprintf(patchBuf,"XOBJECT_STATUS XOBJECT_serialize_%s\n(\n",typeCallName), fputs(patchBuf, xobjectHfile);
        sprintf(patchBuf,"\tchar *buf,\n\tconst %s *arg,\n\tlong num_args,\n\tlong *offset\n);\n",normalizedType), fputs(patchBuf, xobjectHfile);
		sprintf(patchBuf,"/*\n\\Description: Serializes an array of %ss with the given size onto the buffer\n",normalizedType), fputs(patchBuf, xobjectHfile);
		sprintf(patchBuf,"\\Returns: XOBJECT_OK if ok, other if error\n"), fputs(patchBuf, xobjectHfile);
		break;
    
	case SIZEOF_SERIALIZE_P: 
		
		/* C file */
		sprintf(patchBuf,"XOBJECT_STATUS XOBJECT_sizeof_serialize_%s\n(\n",typeCallName), fputs(patchBuf, xobjectCfile);
        sprintf(patchBuf,"\tconst %s *arg,\n\tlong num_args,\n\tlong *size\n)\n{\n",normalizedType), fputs(patchBuf, xobjectCfile);
        
		/* H file */
		sprintf(patchBuf,"XOBJECT_STATUS XOBJECT_sizeof_serialize_%s\n(\n",typeCallName), fputs(patchBuf, xobjectHfile);
        sprintf(patchBuf,"\tconst %s *arg,\n\tlong num_args,\n\tlong *size\n);\n",normalizedType), fputs(patchBuf, xobjectHfile);
		sprintf(patchBuf,"/*\n\\Description: Sets 'size' as number of bytes it would take to serialize the given array of %ss\n",normalizedType), fputs(patchBuf, xobjectHfile);
		sprintf(patchBuf,"\\Returns: XOBJECT_OK if ok, other if error\n"), fputs(patchBuf, xobjectHfile);
		break;
	
	case DESERIALIZE_P: 
		
		/* C file */
		sprintf(patchBuf,"XOBJECT_STATUS XOBJECT_deserialize_%s\n(\n",typeCallName), fputs(patchBuf, xobjectCfile);
        sprintf(patchBuf,"\tchar *buf,\n\t%s *arg,\n\tlong *offset\n)\n{\n",normalizedType), fputs(patchBuf, xobjectCfile);
        
		/* H file */
		sprintf(patchBuf,"XOBJECT_STATUS XOBJECT_deserialize_%s\n(\n",typeCallName), fputs(patchBuf, xobjectHfile);
        sprintf(patchBuf,"\tchar *buf,\n\t%s *arg,\n\tlong *offset\n);\n",normalizedType), fputs(patchBuf, xobjectHfile);
        sprintf(patchBuf,"/*\n\\Description: Deserializes from the buffer an array of %ss\n",normalizedType), fputs(patchBuf, xobjectHfile);
		sprintf(patchBuf,"\\Returns: XOBJECT_OK if ok, other if error\n"), fputs(patchBuf, xobjectHfile);
		break;
	
	case FREE_P: 
		
		/* C file */
		sprintf(patchBuf,"XOBJECT_STATUS XOBJECT_free_%s\n(\n",typeCallName), fputs(patchBuf, xobjectCfile);
        sprintf(patchBuf,"\tlong num_args,\n\t%s *arg\n)\n{\n",normalizedType), fputs(patchBuf, xobjectCfile);
        
		/* H file */
		sprintf(patchBuf,"XOBJECT_STATUS XOBJECT_free_%s\n(\n",typeCallName), fputs(patchBuf, xobjectHfile);
        sprintf(patchBuf,"\tlong num_args,\n\t%s *arg\n);\n",normalizedType), fputs(patchBuf, xobjectHfile);
		sprintf(patchBuf,"/*\n\\Description: Frees the memory allocated to the elements of the %s array of the specified size\n",normalizedType), fputs(patchBuf, xobjectHfile);
		sprintf(patchBuf,"\\Note: does not free the array pointer itself!\n"), fputs(patchBuf, xobjectHfile);
		sprintf(patchBuf,"\\Returns: XOBJECT_OK if ok, other if error\n"), fputs(patchBuf, xobjectHfile);
		break;
	
	case GET_SIZE_NULLTERM_P:
		
		/* C file */
		sprintf(patchBuf,"XOBJECT_STATUS XOBJECT_num_nullterm_elements_%s\n(\n",typeCallName), fputs(patchBuf, xobjectCfile);
        sprintf(patchBuf,"\tconst %s *arg,\n\tlong *size\n)\n{\n",normalizedType), fputs(patchBuf, xobjectCfile);
        
		/* H file */
		sprintf(patchBuf,"XOBJECT_STATUS XOBJECT_num_nullterm_elements_%s\n(\n",typeCallName), fputs(patchBuf, xobjectHfile);
        sprintf(patchBuf,"\tconst %s *arg,\n\tlong *size\n);\n",normalizedType), fputs(patchBuf, xobjectHfile);
		sprintf(patchBuf,"/*\n\\Description: Returns number of elements in a null-terminated %s array (including the '0')\n",normalizedType), fputs(patchBuf, xobjectHfile);
		sprintf(patchBuf,"\\Returns: XOBJECT_OK if ok, other if error\n"), fputs(patchBuf, xobjectHfile);
		break;

	case TOSTRING_P:
	
		/* C file */
		sprintf(patchBuf,"XOBJECT_STATUS XOBJECT_to_string_%s\n(\n",typeCallName), fputs(patchBuf, xobjectCfile);
        sprintf(patchBuf,"\tconst %s *arg,\n\tlong num_args,\n\tint depth,\n\tchar *result_string\n)\n{\n",normalizedType), fputs(patchBuf, xobjectCfile);
        
		/* H file */
		sprintf(patchBuf,"XOBJECT_STATUS XOBJECT_to_string_%s\n(\n",typeCallName), fputs(patchBuf, xobjectHfile);
        sprintf(patchBuf,"\tconst %s *arg,\n\tlong num_args,\n\tint depth,\n\tchar *result_string\n);\n",normalizedType), fputs(patchBuf, xobjectHfile);
		sprintf(patchBuf,"/*\n\\Description: Creates a string version of arg\n",normalizedType), fputs(patchBuf, xobjectHfile);
		sprintf(patchBuf,"\\Returns: XOBJECT_OK if ok, other if error\n"), fputs(patchBuf, xobjectHfile);
		break;
	
	default:
		
		break;
		
    }
	sprintf(patchBuf, "\\*===========================================================================*/\n\n"), fputs(patchBuf, xobjectHfile);

	/* build proper function according to type */
	if ((property & G__BIT_ISTYPEDEF) && !myOwnFather(typeName)) {
        buildTypedefXobject(typeName, type);
	}
	else if (property & G__BIT_ISENUM) {
		buildEnumXobject(type);
	}
	else if (property & G__BIT_ISSTRUCT) {
        buildStructXobject(typeName, type);
	}
	else if (property & G__BIT_ISUNION) {
        buildBasicXobject(typeName, type);
		/*buildUnionXobject(typeName, type);*/
	}	
	
	else {
		ERRMSG("Warning: assuming this is a basic type: '%s'\n", typeName);
		buildBasicXobject(typeName, type);
	}
    
	/*print closing of function parenthesis*/
    sprintf(patchBuf,"}\n\n"), fputs(patchBuf, xobjectCfile);

	return;
}


/*---------------------------------------------------------------------------*/
static void buildBasicXobject
(
 char* typeName, /* Name of the type to be serialized. */
 XOBJECTfuncType type /* Kind of serialize function to be built */
 )
/*!<
  \Description: builds the sepcified serialize function for the given basic type.
\*---------------------------------------------------------------------------*/
{
	/* prepare the type name for casting */
	TRACEMSG("buildBasicXobject: typeName= %s\n", typeName);
		
	int isBasic = isBasicType(typeName);

	char castName[MAX_TYPE_NAME];
	char callName[MAX_TYPE_NAME];
	sprintf(castName,typeName);
	addPrefixToType(castName);
	removeConst(castName);
	replaceStr(castName, "::","_");
	replaceStr(castName, "*","");
	sprintf(callName,castName);
	removeWhiteSpace(callName);

	
	switch(type) { 

        case SERIALIZE_P: /* we will simply copy the memory as it is */
			
			/* case of a null pointer set num args to 0*/
			sprintf(patchBuf,"\t/* case of a null pointer set num args to 0*/\n"), fputs(patchBuf, xobjectCfile);
			sprintf(patchBuf,"\tif(!arg) {\n\t\tnum_args=0;\n\t}\n\n"), fputs(patchBuf, xobjectCfile);
			
			/* compute size of null terminated array (note only real basic types may be null)*/
			if (isBasic) {
				sprintf(patchBuf,"\tif (num_args==XOBJECT_NULLTERM_ARRAY) {\n"), fputs(patchBuf, xobjectCfile);
				sprintf(patchBuf,"\t\tXOBJECT_num_nullterm_elements_%s(arg,&num_args);\n\t}\n\n",callName), fputs(patchBuf, xobjectCfile);
			}

			/* first copy onto the buffer the number of arguments that will be copied */
			sprintf(patchBuf,"\t/* first copy onto the buffer the number of arguments that will be copied */\n"), fputs(patchBuf, xobjectCfile);
			sprintf(patchBuf,"\tXOBJECT_encode_size(buf,&num_args,offset);\n\n"), fputs(patchBuf, xobjectCfile);
			
			/* copy arguments onto buffer */
			sprintf(patchBuf,"\t/* copy arguments onto buffer */\n"), fputs(patchBuf, xobjectCfile);
			sprintf(patchBuf,"\tbufWrite(buf,arg,sizeof(%s),num_args,offset);\n\n",castName), fputs(patchBuf, xobjectCfile);
			sprintf(patchBuf,"\treturn XOBJECT_OK;\n"), fputs(patchBuf, xobjectCfile);
			
			break;

        case SIZEOF_SERIALIZE_P: /* (long denoting size) + (size of the type)*(number of elements)   */
			
			sprintf(patchBuf,"\t/* (long denoting size) + (size of the type)*(number of elements) */\n"), fputs(patchBuf, xobjectCfile);
			sprintf(patchBuf,"\t(*size) = sizeof(long);\n\n"), fputs(patchBuf, xobjectCfile);
			sprintf(patchBuf,"\tif(arg) {\n"), fputs(patchBuf, xobjectCfile);
			
			/*null terminated -- compute number of args */
			if (isBasic) {
				sprintf(patchBuf,"\t\tif (num_args==XOBJECT_NULLTERM_ARRAY) {\n"), fputs(patchBuf, xobjectCfile);
				sprintf(patchBuf,"\t\t\tXOBJECT_num_nullterm_elements_%s(arg,&num_args);\n\t\t}\n\n",callName), fputs(patchBuf, xobjectCfile);
			}

			sprintf(patchBuf,"\t\t(*size) += (sizeof(%s) * num_args);\n\t}\n",castName), fputs(patchBuf, xobjectCfile);
			sprintf(patchBuf,"\treturn XOBJECT_OK;\n"), fputs(patchBuf, xobjectCfile);

			break;

        case DESERIALIZE_P:
			
			sprintf(patchBuf,"\tlong num_args = 0;\n"), fputs(patchBuf, xobjectCfile);
			sprintf(patchBuf,"\tXOBJECT_STATUS status = XOBJECT_OK;\n\n"), fputs(patchBuf, xobjectCfile);
			sprintf(patchBuf,"\tXOBJECT_decode_size(buf,&num_args,offset);\n\n"), fputs(patchBuf, xobjectCfile);
			
			/* case of no elements to deserialize. return*/
			sprintf(patchBuf,"\t/* case of no elements to deserialize. return*/\n"), fputs(patchBuf, xobjectCfile);
			sprintf(patchBuf,"\tif(num_args==0) {\n\t\treturn XOBJECT_OK;\n\t}\n\n"), fputs(patchBuf, xobjectCfile);
			
			/* deal with null pointer - this is an error, because we cannot write on it*/
			sprintf(patchBuf,"\t/* deal with null pointer - this is an error, because we cannot write on it*/\n"), fputs(patchBuf, xobjectCfile);
			sprintf(patchBuf,"\tif(!arg) {\n\t\treturn XOBJECT_NULL_POINTER_ERROR;\n\t}\n\n"), fputs(patchBuf, xobjectCfile);
			
			/* copy arguments from buffer */
			sprintf(patchBuf,"\t/* copy arguments from buffer */\n"), fputs(patchBuf, xobjectCfile);
			sprintf(patchBuf,"\tbufRead(buf,arg,sizeof(%s),num_args,offset);\n",castName), fputs(patchBuf, xobjectCfile);
			sprintf(patchBuf,"\treturn XOBJECT_OK;\n"),	fputs(patchBuf, xobjectCfile);

			break;

        case FREE_P:

			/* we did not serialize recursively so nothing to do*/
			sprintf(patchBuf,"\treturn XOBJECT_OK;\n"), fputs(patchBuf, xobjectCfile);
			break;

		case GET_SIZE_NULLTERM_P:

			sprintf(patchBuf,"\tXOBJECT_STATUS status = XOBJECT_OK;\n"), fputs(patchBuf, xobjectCfile);
			sprintf(patchBuf,"\t%s *my_arg  = (%s*) arg;\n\n",castName, castName), fputs(patchBuf, xobjectCfile);
			
			/* checking if it's a null pointer in which case - set size to 0*/
			sprintf(patchBuf,"\tif(!arg) {\n\t\t(*size)=0;\n\t\treturn status;\n\t}\n\n"), fputs(patchBuf, xobjectCfile);
			
			/* otherwise loop through the array and count items, (until '\0', including)*/
			sprintf(patchBuf,"\t(*size) = 1;\n"), fputs(patchBuf, xobjectCfile);
			sprintf(patchBuf,"\twhile (*my_arg) {\n"), fputs(patchBuf, xobjectCfile);
			sprintf(patchBuf,"\t\tif ((*size) >= XOBJECT_MAX_ARGLEN) {\n"), fputs(patchBuf, xobjectCfile);
			sprintf(patchBuf,"\t\t\tstatus = XOBJECT_ARGLEN_ERROR;\n\t\t\tbreak;\n\t\t}\n"), fputs(patchBuf, xobjectCfile);
			sprintf(patchBuf,"\t\t(*size)++;\n"), fputs(patchBuf, xobjectCfile);
			sprintf(patchBuf,"\t\tmy_arg++;\n\t}\n\n"), fputs(patchBuf, xobjectCfile);
			sprintf(patchBuf,"\treturn(status);\n"), fputs(patchBuf, xobjectCfile);	
			break;
		
		case TOSTRING_P:
			
			/* format used for sprintf command for this type.*/
			char printFormat[10];
			char delim[2] = {0,0};

			if(!strcmp(castName,"int") || !strcmp(castName,"short") || !strcmp(castName,"long")) {
				strcpy(printFormat,"%i");
				delim[0] = ',';
			}
			else if(!strcmp(castName,"unsigned int") || !strcmp(castName,"unsigned short") || !strcmp(castName,"unsigned long")) {
				strcpy(printFormat,"%u");
				delim[0] = ',';
			}
			else if(!strcmp(castName,"void")) {
				strcpy(printFormat,"0x%x");
				delim[0] = ',';
			}
			else if(!strcmp(castName,"unsigned char")) {
				strcpy(printFormat,"%02X");
			}
			else if(!strcmp(castName,"double")) {
				strcpy(printFormat,"%f");
				delim[0] = ',';
			}
			else if(!strcmp(castName,"float")) {
				strcpy(printFormat,"%f");
				delim[0] = ',';
			}
			else { /* treated as char by default */
				strcpy(printFormat,"%c");
			}

			int isChar = (!strcmp(castName,"char"));


			sprintf(patchBuf,"\tlong i=0;\n"), fputs(patchBuf, xobjectCfile);
			if (!isChar) {
				sprintf(patchBuf,"\tchar delim[2] = {0,0};\n\n"), fputs(patchBuf, xobjectCfile);
			}
			
			/* case of a null pointer */
			sprintf(patchBuf,"\tif(!arg) {\n"), fputs(patchBuf, xobjectCfile);
			sprintf(patchBuf,"\t\tsprintf(result_string, \"null\");\n"), fputs(patchBuf, xobjectCfile);
			sprintf(patchBuf,"\t\treturn XOBJECT_OK;\n\t}\n\n"), fputs(patchBuf, xobjectCfile);
			
			/* case of a null terminated array, get number of elements. if it's a string - simply use sprintf */
			/* note: we currently (until a solution for unions is implmented) check this is a basic type 
				because this part irrelevant for unions which can't be NULL */
			if(isBasic) {
				sprintf(patchBuf,"\tif (num_args==XOBJECT_NULLTERM_ARRAY) {\n"), fputs(patchBuf, xobjectCfile);
				if (!isChar) {
					sprintf(patchBuf,"\t\tXOBJECT_num_nullterm_elements_%s(arg,&num_args);\n",callName), fputs(patchBuf, xobjectCfile);
				}
				else {
					sprintf(patchBuf,"\t\tsprintf(result_string,arg);\n"), fputs(patchBuf, xobjectCfile);
					sprintf(patchBuf,"\t\treturn XOBJECT_OK;\n"), fputs(patchBuf, xobjectCfile);
				}
				sprintf(patchBuf,"\t}\n\n"), fputs(patchBuf, xobjectCfile);
			}

			/* print each argument */
			sprintf(patchBuf,"\tfor(i=0;i<num_args;i++) {\n"), fputs(patchBuf, xobjectCfile);
			if (!isChar) {
				sprintf(patchBuf,"\t\tsprintf(result_string,\"%%s%s\",delim,arg[i]);\n",printFormat), fputs(patchBuf, xobjectCfile);
				sprintf(patchBuf,"\t\twhile(*result_string) {result_string++;};\n"), fputs(patchBuf, xobjectCfile);
				sprintf(patchBuf,"\t\tsprintf(delim,\"%s\");\n",delim), fputs(patchBuf, xobjectCfile);
			}
			else {
				sprintf(patchBuf,"\t\tresult_string[i] = arg[i];"), fputs(patchBuf, xobjectCfile);
			}
			sprintf(patchBuf,"\t}\n\n"), fputs(patchBuf, xobjectCfile);
			sprintf(patchBuf,"\treturn XOBJECT_OK;\n"), fputs(patchBuf, xobjectCfile);
			
			break;


		default:

			break;
        
	}

	return;
}


/*---------------------------------------------------------------------------*/
static void buildTypedefXobject
(
 char* typeName, /* Name of the type to be serialized. */
 XOBJECTfuncType type /* Kind of serialize function to be built */
 )
/*!<
  \Description: builds the given type of serialize function for the given typedef.
\*---------------------------------------------------------------------------*/
{
	
	/* first get some info about the struct*/
    
	/* if the struct is only a typedef of an existing type 
		then we only need to call the serialize function of the true type */
    G__TypeInfo sType(typeName);
    int isPointer=FALSE; /* true if type is found to be a pointer*/
	
	/* create 'true' type name (complies with serialize function names, e.g. "unsignedlong")*/
	
	char sTypeTruName[MAX_TYPE_NAME]; 
	sprintf(sTypeTruName,sType.TrueName());
    
	char badType[MAX_TYPE_NAME];
	
	removeConst(sTypeTruName);
	
    removeWhiteSpace(sTypeTruName);  /* remove the spaces */
	replaceStr(sTypeTruName,"::","_"); /* replace "::" with "_" */
	
	int isVoidPointer = isTypeVoidPointer(sTypeTruName); /* check if typedef of void pointer */

    if (countStars(sTypeTruName) > 0) { /* type ends with '*' */
        replaceStr(sTypeTruName,"*","");/* truncate the '*' */
		isPointer=TRUE;
	}
	
	/* create 'cast name' type name used for casting: e.g. "unsigned long"*/
	char sCastName[MAX_TYPE_NAME];
	sprintf(sCastName,sType.TrueName());
	addPrefixToType(sCastName);
    removeConst(sCastName);
	replaceStr(sCastName,"*","");
	
	/* handle the case of "typedef void* xxx" */
	if(isVoidPointer) { 
		
		/* we have to call the serialize function of the true type */
        switch(type)
        {
        case SERIALIZE_P:
            sprintf(patchBuf,"\treturn(XOBJECT_serialize_void(buf, (void* const*)arg, num_args, offset));\n"), fputs(patchBuf, xobjectCfile);
            break;
        case SIZEOF_SERIALIZE_P:
            sprintf(patchBuf,"\treturn(XOBJECT_sizeof_serialize_void((void* const*)arg, num_args, size));\n"), fputs(patchBuf, xobjectCfile);
            break;
        case DESERIALIZE_P:
            sprintf(patchBuf,"\treturn(XOBJECT_deserialize_void(buf, (void**)arg, offset));\n"), fputs(patchBuf, xobjectCfile);
            break;
        case FREE_P:
			/*we treat void* as a primitive so nothing to free!*/
			sprintf(patchBuf,"\treturn XOBJECT_OK;\n"), fputs(patchBuf, xobjectCfile);
            break;
		case GET_SIZE_NULLTERM_P:
			sprintf(patchBuf,"\treturn XOBJECT_num_nullterm_elements_void((void* const*)arg,size);\n"), fputs(patchBuf, xobjectCfile); 			
			break;
		case TOSTRING_P:
            sprintf(patchBuf,"\treturn(XOBJECT_to_string_void((void* const*)arg, num_args, depth, result_string));\n"), fputs(patchBuf, xobjectCfile);
            break;
		default:
			break;
        }
	}
    
	/* check if the type is a pointer to a base type: i.e. "typedef char* XSTRING;"  */
	else if (isPointer) {

		switch(type) {
		
		/* build the XOBJECT function, depending on the case */
        case SERIALIZE_P:
            
			sprintf(patchBuf,"\tXOBJECT_STATUS status = XOBJECT_OK;\n"), fputs(patchBuf, xobjectCfile);
			sprintf(patchBuf,"\tlong i=0;\n\n"), fputs(patchBuf, xobjectCfile);
			
			/* deal with null pointer - simply set num_args to 0 */
			sprintf(patchBuf,"\tif(!arg) {\n\t\tnum_args=0;\n\t}\n\n"), fputs(patchBuf, xobjectCfile);
			
			/* case of null terminated array -- compute size */
			sprintf(patchBuf,"\tif (num_args==XOBJECT_NULLTERM_ARRAY) {\n"), fputs(patchBuf, xobjectCfile);
			sprintf(patchBuf,"\t\tXOBJECT_num_nullterm_elements_void((void* const*)arg,&num_args);\n\t}\n\n"), fputs(patchBuf, xobjectCfile);

			/* write size on buffer*/
			sprintf(patchBuf,"\tXOBJECT_encode_size(buf,&num_args,offset);\n\n"), fputs(patchBuf, xobjectCfile);
            
			
			/* we have to get the size for each element of the type (either global variable or Null terminated) */
            sprintf(patchBuf,"\tfor (i=0; (i<num_args)&&(status==XOBJECT_OK); i++) {\n"), fputs(patchBuf, xobjectCfile);
            if (isTypeSizeNullTerminated(typeName))
            {
                sprintf(patchBuf,"\t\tstatus = XOBJECT_serialize_%s(buf, arg[i], XOBJECT_NULLTERM_ARRAY, offset);\n",sTypeTruName), fputs(patchBuf, xobjectCfile);
            }
			/*
			else if(isTypeSizeGlobal(typeName))
            {
                sprintf(patchBuf,"\t\tstatus = XOBJECT_serialize_%s(buf, arg[i], %s%s, offset);\n",sTypeTruName,"sizeof_",typeName), fputs(patchBuf, xobjectCfile);
            }
            */
            else /*default case: size 1*/
            {
                sprintf(patchBuf,"\t\tstatus = XOBJECT_serialize_%s(buf, arg[i], 1, offset);\n",sTypeTruName), fputs(patchBuf, xobjectCfile);
            }
            sprintf(patchBuf,"\t}\n\n"), fputs(patchBuf, xobjectCfile); /* end for loop*/
            sprintf(patchBuf,"\treturn(status);\n"), fputs(patchBuf, xobjectCfile);
            break;
        
        case SIZEOF_SERIALIZE_P:
			
			sprintf(patchBuf,"\tXOBJECT_STATUS status = XOBJECT_OK;\n"), fputs(patchBuf, xobjectCfile);
            sprintf(patchBuf,"\tlong i=0;\n"), fputs(patchBuf, xobjectCfile);
			sprintf(patchBuf,"\tlong temp = 0;\n\n"), fputs(patchBuf, xobjectCfile);
			
			/*serialize size is at least the size of one long (encoding of size on buffer)*/
			sprintf(patchBuf,"\tlong result = sizeof(long);\n\n"), fputs(patchBuf, xobjectCfile);
			
			/* deal with null pointer - return without making recursive calls*/
			sprintf(patchBuf,"\tif(!arg) {\n\t\treturn status;\n\t}\n\n"), fputs(patchBuf, xobjectCfile);
			
			/* case of null terminated array -- compute size */
			sprintf(patchBuf,"\tif (num_args==XOBJECT_NULLTERM_ARRAY) {\n"), fputs(patchBuf, xobjectCfile);
			sprintf(patchBuf,"\t\tXOBJECT_num_nullterm_elements_void((void* const*)arg,&num_args);\n\t}\n\n"), fputs(patchBuf, xobjectCfile);

			/* find the size of each element */
			/* begin for loop which finds the size of each element */
			sprintf(patchBuf,"\tfor (i=0; (i<num_args) && (status==XOBJECT_OK); i++) {\n"), fputs(patchBuf, xobjectCfile);
			
			/* determine what sizeof function to call (regular or null-term)*/
			if (isTypeSizeNullTerminated(typeName))
            {	
				sprintf(patchBuf,"\t\tstatus = XOBJECT_sizeof_serialize_%s(arg[i],XOBJECT_NULLTERM_ARRAY,&temp);\n",sTypeTruName), fputs(patchBuf, xobjectCfile);
			}
			/*
			else if(isTypeSizeGlobal(typeName))
            {
                sprintf(patchBuf,"\t\tstatus = XOBJECT_sizeof_serialize_%s(arg[i],%s%s,&temp);\n",sTypeTruName,"sizeof_",typeName), fputs(patchBuf, xobjectCfile);					
			}
            */
            else /*default size 1*/
            {
                sprintf(patchBuf,"\t\tstatus = XOBJECT_sizeof_serialize_%s(arg[i],1,&temp);\n",sTypeTruName), fputs(patchBuf, xobjectCfile);
				
            }
			/*add size of element to the sum total*/
			sprintf(patchBuf,"\t\tresult+=temp;\n"), fputs(patchBuf, xobjectCfile);
            sprintf(patchBuf,"\t}\n\n"), fputs(patchBuf, xobjectCfile); /*end for */
			sprintf(patchBuf,"\t(*size) = result;\n") , fputs(patchBuf, xobjectCfile);
			sprintf(patchBuf,"\treturn(status);\n"), fputs(patchBuf, xobjectCfile);
			
			break;

        case DESERIALIZE_P:
			
			/* first read from buffer the number of args to deserialize*/
			
			sprintf(patchBuf,"\tlong i = 0;\n"), fputs(patchBuf, xobjectCfile);
			sprintf(patchBuf,"\tlong num_elems = 0;\n"), fputs(patchBuf, xobjectCfile);
			sprintf(patchBuf,"\tlong num_args = 0;\n"), fputs(patchBuf, xobjectCfile);
            sprintf(patchBuf,"\tXOBJECT_STATUS status = XOBJECT_OK;\n\n"), fputs(patchBuf, xobjectCfile);
			sprintf(patchBuf,"\tXOBJECT_decode_size(buf,&num_args,offset);\n\n"), fputs(patchBuf, xobjectCfile);
			
			/* case of no elements to deserialize, this means the pointer should
			   be set to null (contains no info) and we return*/
			sprintf(patchBuf,"\tif(num_args==0) {\n\t\targ=0;\n\t\treturn XOBJECT_OK;\n\n\t}\n\n"), fputs(patchBuf, xobjectCfile);
			

			/* deal with null pointer - this is an error, because we may not write on it*/
			sprintf(patchBuf,"\tif(!arg) {\n\t\treturn XOBJECT_NULL_POINTER_ERROR;\n\t}\n\n"), fputs(patchBuf, xobjectCfile);
			
			/* now loop through the sub-elements and deserialize them */
			sprintf(patchBuf,"\tfor (i=0; (i<num_args) && (status==XOBJECT_OK); i++) {\n\n"), fputs(patchBuf, xobjectCfile);
			
			/* in loop read size of sub-element to deserialize*/
			sprintf(patchBuf,"\t\tstatus = XOBJECT_num_deserialize_elements(buf,&num_elems,offset);\n"), fputs(patchBuf,xobjectCfile);
			sprintf(patchBuf,"\t\tif(status!=XOBJECT_OK) {\n\t\t\treturn status;\n\t\t}\n\n"), fputs(patchBuf, xobjectCfile);
			
			/* now deal with the sub-element: there are a few cases:*/

			/* (1) no elements to deserialize - set pointer arg[i] to null 
			       also read the size off the buffer to advance the offset*/
			sprintf(patchBuf,"\t\tif(num_elems==0) {\n\t\t\targ[i]=0;\n"), fputs(patchBuf, xobjectCfile);
			sprintf(patchBuf,"\t\t\tXOBJECT_decode_size(buf,&num_elems,offset);\n\t\t}\n"), fputs(patchBuf, xobjectCfile);
			
			/* (2) regular case, allocate memory for the pointer and call it's serialize function */
			sprintf(patchBuf,"\t\telse {\n\n"), fputs(patchBuf, xobjectCfile);
			sprintf(patchBuf,"\t\t\targ[i] = (%s*)calloc(num_elems,sizeof(%s));\n",sCastName,sCastName), fputs(patchBuf, xobjectCfile);
            /*check calloc was OK - if not, return error*/
			sprintf(patchBuf,"\t\t\tif(!arg[i]) {\n\t\t\t\treturn XOBJECT_MEMORY_ALLOCATION_ERROR;\n\t\t\t}\n\n"), fputs(patchBuf, xobjectCfile);
			
			/*calloc was OK - call deserialize function*/
			sprintf(patchBuf,"\t\t\tstatus = XOBJECT_deserialize_%s(buf, arg[i], offset);\n",sTypeTruName), fputs(patchBuf, xobjectCfile);
			sprintf(patchBuf,"\t\t}\n"), fputs(patchBuf, xobjectCfile); /* close 'else' parenthesis*/
			
			sprintf(patchBuf,"\t}\n\n"), fputs(patchBuf, xobjectCfile); /* close 'for' parenthesis*/
            sprintf(patchBuf,"\treturn(status);\n"), fputs(patchBuf, xobjectCfile);
            
			/* issue a warning for the calloc operation */
			ERRMSG("Warning: 'calloc' with no 'free' in function XOBJECT_deserialize_%s in file XOBJECT_structs.c\n",typeName);

			break;

		case FREE_P:

			sprintf(patchBuf,"\tXOBJECT_STATUS status = XOBJECT_OK;\n"), fputs(patchBuf, xobjectCfile);		
			sprintf(patchBuf,"\tlong i = 0;\n\n"), fputs(patchBuf, xobjectCfile);
			
			
			/* deal with null pointer - return without making recursive calls*/
			sprintf(patchBuf,"\tif(!arg) {\n\t\treturn status;\n\t}\n\n"), fputs(patchBuf, xobjectCfile);
			
			/* case of null terminated array -- compute size */
			sprintf(patchBuf,"\tif (num_args==XOBJECT_NULLTERM_ARRAY) {\n"), fputs(patchBuf, xobjectCfile);
			sprintf(patchBuf,"\t\tXOBJECT_num_nullterm_elements_void((void* const*)arg,&num_args);\n\t}\n\n"), fputs(patchBuf, xobjectCfile);

			/*We will now loop through all the 'sons' of this sub-element and free them */
			sprintf(patchBuf,"\tfor (i=0; i<num_args;i++) {\n"), fputs(patchBuf, xobjectCfile);
			/* case of non-basic subtypes*/
			if (!isBasicType(sTypeTruName)) { /*free sons of the subtype*/
				
				if (isTypeSizeNullTerminated(typeName)) {	
					sprintf(patchBuf,"\t\tstatus = XOBJECT_free_%s(XOBJECT_NULLTERM_ARRAY,arg[i]);\n\n",sTypeTruName), fputs(patchBuf,xobjectCfile);
				}
				/*
				else if (isTypeSizeGlobal(typeName)) {		
					sprintf(patchBuf,"\t\tstatus = XOBJECT_free_%s(%s%s,arg[i]);\n\n",sTypeTruName,"sizeof_",typeName), fputs(patchBuf, xobjectCfile);				
				}
				*/
				else { /*default size 1*/
					sprintf(patchBuf,"\t\tstatus = XOBJECT_free_%s(1,arg[i]);\n\n",sTypeTruName), fputs(patchBuf, xobjectCfile);
				}
				/*  still in for loop, check previous operation was successful*/
				sprintf(patchBuf,"\t\tif(status!=XOBJECT_OK) {\n\t\t\tbreak;\n\t\t}\n\n"), fputs(patchBuf, xobjectCfile);
				
			}
			else { 
				/* case of a basic subtype, no recursive call */
			}
			
			/*still in 'for' loop - now free the sub-element itself*/
			sprintf(patchBuf,"\t\tfree(arg[i]);\n"), fputs(patchBuf,xobjectCfile);
			/*end for*/
			sprintf(patchBuf,"\t}\n\n"), fputs(patchBuf, xobjectCfile);
			sprintf(patchBuf,"\treturn(status);\n"), fputs(patchBuf, xobjectCfile);
	
			break;

		case GET_SIZE_NULLTERM_P: /* we have a null terminated array of pointers: can call same function as void*. */
			sprintf(patchBuf,"\treturn XOBJECT_num_nullterm_elements_void((void* const*)arg,size);\n"), fputs(patchBuf, xobjectCfile); 			
			break;

		case TOSTRING_P:

			sprintf(patchBuf,"\tXOBJECT_STATUS status = XOBJECT_OK;\n"), fputs(patchBuf, xobjectCfile);
            sprintf(patchBuf,"\tlong i=0;\n"), fputs(patchBuf, xobjectCfile);
			sprintf(patchBuf,"\tint j=0;\n"), fputs(patchBuf, xobjectCfile);
			
			/* deal with null pointer - return without making recursive calls*/
			sprintf(patchBuf,"\tif(!arg) {\n"), fputs(patchBuf, xobjectCfile);
			sprintf(patchBuf,"\t\tsprintf(result_string, \"null\");\n"), fputs(patchBuf, xobjectCfile);
			sprintf(patchBuf,"\t\treturn status;\n\t}\n\n"), fputs(patchBuf, xobjectCfile);
			
			/* case of null terminated array -- compute size */
			sprintf(patchBuf,"\tif (num_args==XOBJECT_NULLTERM_ARRAY) {\n"), fputs(patchBuf, xobjectCfile);
			sprintf(patchBuf,"\t\tXOBJECT_num_nullterm_elements_void((void* const*)arg,&num_args);\n\t}\n\n"), fputs(patchBuf, xobjectCfile);


			/* find the size of each element */
			/* begin for loop which finds the size of each element */
			sprintf(patchBuf,"\tfor (i=0; (i<num_args) && (status==XOBJECT_OK); i++) {\n"), fputs(patchBuf, xobjectCfile);
			
			/* determine what to_string function to call (regular or null-term)*/
			if (isTypeSizeNullTerminated(typeName))
            {	
				sprintf(patchBuf,"\t\tstatus = XOBJECT_to_string_%s(arg[i],XOBJECT_NULLTERM_ARRAY,depth+1,result_string);\n",sTypeTruName), fputs(patchBuf, xobjectCfile);
			}
			/*
			else if(isTypeSizeGlobal(typeName))
            {TODO}
            */
            else /*default size 1*/
            {
                sprintf(patchBuf,"\t\tstatus = XOBJECT_to_string_%s(arg[i],1,depth+1,result_string);\n",sTypeTruName), fputs(patchBuf, xobjectCfile);
				
            }
			/* advance to end of string and type newline */
			/* advance pointer to end of string print newline and advance string */
			sprintf(patchBuf,"\n\t\twhile(*result_string) {result_string++;};\n"), fputs(patchBuf, xobjectCfile);
			sprintf(patchBuf,"\t\tsprintf(result_string,\"\\n\");\n\t\tresult_string++;\n\n"), fputs(patchBuf, xobjectCfile);
			
			/* print tabs preceding next element*/			
			sprintf(patchBuf,"\t\tfor(j=0;j<=depth;j++) {\n"), fputs(patchBuf, xobjectCfile);
			sprintf(patchBuf,"\t\t\tstrcpy(result_string,\"   \");\n\t\t\tresult_string+=3;\n\t\t}\n\n"), fputs(patchBuf, xobjectCfile);
		

			/* end 'for' and return status */
			sprintf(patchBuf,"\t}\n\n"), fputs(patchBuf, xobjectCfile);
			sprintf(patchBuf,"\treturn(status);\n"), fputs(patchBuf, xobjectCfile);
			
			break;

		default:

			break;
        }
    }
    
	/*case of a non-pointer typedef*/
	else 
    {
        /* we have to call the serialize function of the true type */
        switch(type)
        {
        case SERIALIZE_P:
            sprintf(patchBuf,"\treturn(XOBJECT_serialize_%s(buf, (const %s*)arg, num_args, offset));\n",sTypeTruName,sCastName), fputs(patchBuf, xobjectCfile);
            break;
        case SIZEOF_SERIALIZE_P:
            sprintf(patchBuf,"\treturn(XOBJECT_sizeof_serialize_%s((const %s*)arg, num_args, size));\n",sTypeTruName,sCastName), fputs(patchBuf, xobjectCfile);
            break;
        case DESERIALIZE_P:
            sprintf(patchBuf,"\treturn(XOBJECT_deserialize_%s(buf, (%s*)arg, offset));\n",sTypeTruName,sCastName), fputs(patchBuf, xobjectCfile);
            break;
        case FREE_P:
			if(!isBasicType(sTypeTruName)) {
				sprintf(patchBuf,"\treturn(XOBJECT_free_%s(num_args,(%s*)arg));\n",sTypeTruName,sCastName), fputs(patchBuf, xobjectCfile);
			}
			else {	
				sprintf(patchBuf,"\treturn XOBJECT_OK;\n"), fputs(patchBuf, xobjectCfile); 			
			}
			break;
		case GET_SIZE_NULLTERM_P:
			sprintf(patchBuf,"\treturn(XOBJECT_num_nullterm_elements_%s((const %s*)arg,size));\n",sTypeTruName,sCastName), fputs(patchBuf, xobjectCfile); 			
			break;
		case TOSTRING_P:
			sprintf(patchBuf,"\treturn(XOBJECT_to_string_%s((const %s*)arg, num_args, depth, result_string));\n",sTypeTruName,sCastName), fputs(patchBuf, xobjectCfile);
			break;
		default:
			break;
        }
    }

	return;
}


/*---------------------------------------------------------------------------*/
static void buildEnumXobject
(
 XOBJECTfuncType type /* Kind of serialize function to be built */
 )
 /*!<
  \Description: builds the serialize functions for enums.
\*---------------------------------------------------------------------------*/
{
	/* we have to call the functions of int */
	switch(type) {
		
		case SERIALIZE_P:
            sprintf(patchBuf,"\treturn(XOBJECT_serialize_int(buf, (const int*)arg, num_args, offset));\n"), fputs(patchBuf, xobjectCfile);
            break;
        case SIZEOF_SERIALIZE_P:
            sprintf(patchBuf,"\treturn(XOBJECT_sizeof_serialize_int((const int*)arg, num_args, size));\n"), fputs(patchBuf, xobjectCfile);
            break;
        case DESERIALIZE_P:
            sprintf(patchBuf,"\treturn(XOBJECT_deserialize_int(buf, (int*)arg, offset));\n"), fputs(patchBuf, xobjectCfile);
            break;
        case FREE_P:	
			sprintf(patchBuf,"\treturn XOBJECT_OK;\n"), fputs(patchBuf, xobjectCfile); 			
			break;
		case GET_SIZE_NULLTERM_P:
			sprintf(patchBuf,"\treturn XOBJECT_num_nullterm_elements_int((const int*)arg,size);\n"), fputs(patchBuf, xobjectCfile); 			
			break;
		case TOSTRING_P:
            sprintf(patchBuf,"\treturn(XOBJECT_to_string_int((const int*)arg, num_args, depth, result_string));\n"), fputs(patchBuf, xobjectCfile);
            break;

		default:
			break;
    
	}

	return;
}


/*---------------------------------------------------------------------------*/
static void buildStructXobject
(
 char* typeName, /* name of struct type */
 XOBJECTfuncType type /* type of serialize function */
 )
 /*!<
  \Description: Builds the required serialize function for a struct.
\*---------------------------------------------------------------------------*/
{
    
	G__TypeInfo sType(typeName); /* info about our struct's type*/
    G__ClassInfo cls(sType.TrueName()); /* info about our struct*/
	G__DataMemberInfo dat(cls);  /* info about our struct's data members*/
    

    TRACEMSG("buildStructXobject: typeName= %s\n", typeName);
    
	/* these two variables are common to all the serialize functions */
	sprintf(patchBuf,"\tXOBJECT_STATUS status = XOBJECT_OK;\n"), fputs(patchBuf, xobjectCfile);
	sprintf(patchBuf,"\tlong i;\n"), fputs(patchBuf, xobjectCfile);

	/* first add the basic instructions */
    switch(type) {

		case SERIALIZE_P:
			
			/* deal with null pointer - simply set num_args as 0 */
			sprintf(patchBuf,"\tif(!arg) {\n\t\tnum_args=0;\n\t}\n\n"), fputs(patchBuf, xobjectCfile);
			
			sprintf(patchBuf,"\tXOBJECT_encode_size(buf,&num_args,offset);\n\n"), fputs(patchBuf, xobjectCfile);		
			
			break;

		case SIZEOF_SERIALIZE_P:
			
			sprintf(patchBuf,"\tlong temp = 0;\n"), fputs(patchBuf, xobjectCfile);
			sprintf(patchBuf,"\t(*size) = sizeof(long);\n"), fputs(patchBuf, xobjectCfile);	
			
			/* deal with null pointer - return without making recursive calls*/
			sprintf(patchBuf,"\tif(!arg) {\n\t\treturn status;\n\t}\n\n"), fputs(patchBuf, xobjectCfile);
		
			break;
   
		case DESERIALIZE_P:

			sprintf(patchBuf,"\tlong num_args = 0;\n"), fputs(patchBuf, xobjectCfile);
			sprintf(patchBuf,"\tlong num_elems = 0;\n"), fputs(patchBuf, xobjectCfile);
			sprintf(patchBuf,"\tXOBJECT_decode_size(buf,&num_args,offset);\n\n"), fputs(patchBuf, xobjectCfile);
			
			/* case of no elements to deserialize, this means the pointer should
			   be set to null (contains no info) and we return*/
			sprintf(patchBuf,"\tif(num_args==0) {\n\t\targ=0;\n\t\treturn XOBJECT_OK;\n\t}\n\n"), fputs(patchBuf, xobjectCfile);
			
			/* deal with null pointer - this is an error, because we can not write on it*/
			sprintf(patchBuf,"\tif(!arg) {\n\t\treturn XOBJECT_NULL_POINTER_ERROR;\n\t}\n\n"), fputs(patchBuf, xobjectCfile);
			
			break;
	
		case FREE_P:

			/* deal with null pointer - return without making recursive calls*/
			sprintf(patchBuf,"\tif(!arg) {\n\t\treturn status;\n\t}\n\n"), fputs(patchBuf, xobjectCfile);	
		
			break;

		case TOSTRING_P:
			
			sprintf(patchBuf,"\tint j;\n\n"), fputs(patchBuf, xobjectCfile);

			/* deal with null pointer - return without making recursive calls*/
			sprintf(patchBuf,"\tif(!arg) {\n"), fputs(patchBuf, xobjectCfile);
			sprintf(patchBuf,"\t\tsprintf(result_string, \"null\");\n"), fputs(patchBuf, xobjectCfile);
			sprintf(patchBuf,"\t\treturn status;\n\t}\n\n"), fputs(patchBuf, xobjectCfile);
			
			/* regular case print struct header and advance to end of string */
			sprintf(patchBuf,"\tsprintf(result_string, \"struct %s {\\n\");\n",typeName), fputs(patchBuf, xobjectCfile);
			sprintf(patchBuf,"\twhile(*result_string) {result_string++;};\n\n"), fputs(patchBuf, xobjectCfile);

			break;

		default:

			break;
    }
	
	/* begin 'for' loop: iterate over the data members and create their proper code */
	sprintf(patchBuf,"\n\tfor (i=0; i<num_args; i++) {\n\n"), fputs(patchBuf, xobjectCfile);

    /* check each struct member and call its serialize function */
	while (dat.Next()) {
		buildDataMemberXobject(dat,type,typeName);
    }

	/* close the for loop */
	sprintf(patchBuf,"\t}\n"),fputs(patchBuf,xobjectCfile); /* end for loop*/
	
	/* add any finishing touches that may be needed */
	switch(type) {
		
		case TOSTRING_P:
			
			/* print the tabs and closing parentheses */
			sprintf(patchBuf,"\tfor(j=0;j<depth;j++) {\n"), fputs(patchBuf, xobjectCfile);
			sprintf(patchBuf,"\t\tstrcpy(result_string,\"   \");\n\t\tresult_string+=3;\n\t}\n\n"), fputs(patchBuf, xobjectCfile);
			sprintf(patchBuf,"\tsprintf(result_string, \"}\");\n"), fputs(patchBuf, xobjectCfile);

			break;
			
		default:
			break;
	}

	/* return */
	sprintf(patchBuf,"\treturn(status);\n"), fputs(patchBuf, xobjectCfile);
	
	return;
}


/*---------------------------------------------------------------------------*/
static void buildUnionXobject
(
 char* typeName, /* Name of the type to be serialized. */
 XOBJECTfuncType type /* Kind of serialize function to be built */
 )
/*!<
  \Description: builds the sepcified serialize function for the given union.
  \
  \Note:    Unions are not handled recursively, they are simply copied "as is"!
  \         In particular, this may cause problems if a union has a pointer
  \         as one of it's members, since the content it points to is lost.
\*---------------------------------------------------------------------------*/
{
	G__TypeInfo sType(typeName); /* info about our struct's type*/
    G__ClassInfo cls(sType.TrueName()); /* info about our struct*/
	G__DataMemberInfo dat(cls);  /* info about our struct's data members*/
    

    TRACEMSG("buildStructXobject: typeName= %s\n", typeName);
    
	/* these two variables are common to all the serialize functions */
	sprintf(patchBuf,"\tXOBJECT_STATUS status = XOBJECT_OK;\n"), fputs(patchBuf, xobjectCfile);
	sprintf(patchBuf,"\tlong i;\n"), fputs(patchBuf, xobjectCfile);

	/* first add the basic instructions */
    switch(type) {

		case SERIALIZE_P:
			
			/* deal with null pointer - simply set num_args as 0 */
			sprintf(patchBuf,"\tif(!arg) {\n\t\tnum_args=0;\n\t}\n\n"), fputs(patchBuf, xobjectCfile);
			
			sprintf(patchBuf,"\tXOBJECT_encode_size(buf,&num_args,offset);\n\n"), fputs(patchBuf, xobjectCfile);		
			
			break;

		case SIZEOF_SERIALIZE_P:
			
			sprintf(patchBuf,"\tlong temp = 0;\n"), fputs(patchBuf, xobjectCfile);
			sprintf(patchBuf,"\t(*size) = sizeof(long);\n"), fputs(patchBuf, xobjectCfile);	
			
			/* deal with null pointer - return without making recursive calls*/
			sprintf(patchBuf,"\tif(!arg) {\n\t\treturn status;\n\t}\n\n"), fputs(patchBuf, xobjectCfile);
		
			break;
   
		case DESERIALIZE_P:

			sprintf(patchBuf,"\tlong num_args = 0;\n"), fputs(patchBuf, xobjectCfile);
			sprintf(patchBuf,"\tlong num_elems = 0;\n"), fputs(patchBuf, xobjectCfile);
			sprintf(patchBuf,"\tXOBJECT_decode_size(buf,&num_args,offset);\n\n"), fputs(patchBuf, xobjectCfile);
			
			/* case of no elements to deserialize, this means the pointer should
			   be set to null (contains no info) and we return*/
			sprintf(patchBuf,"\tif(num_args==0) {\n\t\targ=0;\n\t\treturn XOBJECT_OK;\n\t}\n\n"), fputs(patchBuf, xobjectCfile);
			
			/* deal with null pointer - this is an error, because we can not write on it*/
			sprintf(patchBuf,"\tif(!arg) {\n\t\treturn XOBJECT_NULL_POINTER_ERROR;\n\t}\n\n"), fputs(patchBuf, xobjectCfile);
			
			break;
	
		case FREE_P:

			/* deal with null pointer - return without making recursive calls*/
			sprintf(patchBuf,"\tif(!arg) {\n\t\treturn status;\n\t}\n\n"), fputs(patchBuf, xobjectCfile);	
		
			break;

		case TOSTRING_P:
			
			sprintf(patchBuf,"\tint j;\n\n"), fputs(patchBuf, xobjectCfile);

			/* deal with null pointer - return without making recursive calls*/
			sprintf(patchBuf,"\tif(!arg) {\n"), fputs(patchBuf, xobjectCfile);
			sprintf(patchBuf,"\t\tsprintf(result_string, \"null\");\n"), fputs(patchBuf, xobjectCfile);
			sprintf(patchBuf,"\t\treturn status;\n\t}\n\n"), fputs(patchBuf, xobjectCfile);
			
			/* regular case print struct header and advance to end of string */
			sprintf(patchBuf,"\tsprintf(result_string, \"struct %s {\\n\");\n",typeName), fputs(patchBuf, xobjectCfile);
			sprintf(patchBuf,"\twhile(*result_string) {result_string++;};\n\n"), fputs(patchBuf, xobjectCfile);

			break;

		default:

			break;
    }
	
	/* begin 'for' loop: iterate over the data members and create their proper code */
	sprintf(patchBuf,"\n\tfor (i=0; i<num_args; i++) {\n\n"), fputs(patchBuf, xobjectCfile);

    /* in a switch-case statement check which union member is desired and call its serialize function */
	sprintf(patchBuf,"\t\tswitch(/* insert here the union ID parameter */) {\n\n"), fputs(patchBuf, xobjectCfile);
	int dataMemberID = 0;		/* an ID for each possible data member of the union */
	while (dat.Next()) {
		
		sprintf(patchBuf,"\t\tcase %i:\n\n",dataMemberID), fputs(patchBuf, xobjectCfile);
		
		/* handle the data member */
		buildDataMemberXobject(dat,type);	
		
		sprintf(patchBuf,"\t\tbreak;\n\n"), fputs(patchBuf, xobjectCfile);
		dataMemberID++;
    }
	/* close the switch statement */
	sprintf(patchBuf,"\t\tdefault:\n\n\t\tbreak;\n\n"), fputs(patchBuf, xobjectCfile);
	sprintf(patchBuf,"\t\t}\n\n"), fputs(patchBuf, xobjectCfile);

	/* close the for loop */
	sprintf(patchBuf,"\t}\n"),fputs(patchBuf,xobjectCfile); /* end for loop*/
	
	/* add any finishing touches that may be needed */
	switch(type) {
		
		case TOSTRING_P:
			
			/* print the tabs and closing parentheses */
			sprintf(patchBuf,"\tfor(j=0;j<depth;j++) {\n"), fputs(patchBuf, xobjectCfile);
			sprintf(patchBuf,"\t\t*strcpy(result_string,\"   \");\n\t\tresult_string+=3;\n\t}\n\n"), fputs(patchBuf, xobjectCfile);
			sprintf(patchBuf,"\tsprintf(result_string, \"}\");\n"), fputs(patchBuf, xobjectCfile);

			break;
			
		default:
			break;
	}

	/* return */
	sprintf(patchBuf,"\treturn(status);\n"), fputs(patchBuf, xobjectCfile);
	
	return;	
}


/*---------------------------------------------------------------------------*/
static void buildDataMemberXobject
(
 G__DataMemberInfo& dat, /* struct with info about the data member */
 XOBJECTfuncType type, /* type of serialize function */
 char *parentStructName /* name of type who's data member we are serializing */
 )
 /*!<
  \Description: Builds the required serialize function for a data-member of a struct or union.
\*---------------------------------------------------------------------------*/
{
	/*note: we are now in a for loop within the function which serializes a struct or union 
			and we wish to serialize it's data members. the struct is "arg[i]" */

	/* empty strings for writing delimiters */
	char delim[2] = {0,0}; /* used to add '&' before non pointers */
	char varDelim[10] = {0,0,0,0,0,0,0,0,0,0}; /* used to add 'arg[i].' before locals*/

	/*We now process various information about this data member */
	long property = dat.Property();
	
	/*get type of member*/
	char typeCallName[MAX_TYPE_NAME];
	sprintf(typeCallName,dat.Type()->Name()); 

	TRACEMSG("buildDataMemberXobject: Xobject: %s %s\n", typeCallName,dat.Name());
		
    /* remove const from type name */
    removeConst(typeCallName);
    		
	/* check if member is a pointer */
	int isVoidPointer = isTypeVoidPointer(typeCallName); /* member is a void pointer */
	int isPointer = (countStars(typeCallName) > 0);   /* member is a pointer */
	int isP2P = (countStars(typeCallName) == 2); 
	
	replaceStr(typeCallName,"*",""); /* truncate the '*' */		
	
	/* check if member is not explicitly a pointer, but user wishes it treated as such*/
	if (argHasComment(dat.Name(),"") && (dat.Property()&G__BIT_ISPOINTER)) {
			
		isPointer = TRUE;
		/* find parent type of the member, and set to that type. */
		G__TypeInfo memType(typeCallName);
		sprintf(typeCallName,memType.TrueName());
			
		/* clean type name */
		removeConst(typeCallName);
		replaceStr(typeCallName,"*","");
	}

	/* The type name as it will appear when casting to this type, e.g.: "unsigned long"*/
	char castName[MAX_TYPE_NAME];
	sprintf(castName,typeCallName);
	addPrefixToType(castName);

	/* Extract the true name of the member */
	char *argName = getArgName(dat.Name());
		
	/*remove spaces from the type's name - for consistancy of naming serialize functions, e.g.: "unsignedlong"*/
	removeWhiteSpace(typeCallName);

	/* replace '::' in typeCallName with '_' */
	replaceStr(typeCallName, "::","_");
	replaceStr(castName, "::","_");
		
	/* string for the size of the argument */
	char argSize[MAX_VAR_NAME];
	getArgSizeStr(dat.Name(),argSize);
		

    /*various info about the data member and it's type*/
	int isNullTerm = isArgSizeNullTerminated(dat.Name());  /* member is a null terminated array */
	int isVarName  = isArgSizeVarName(dat.Name());   /* member's size determined by a variable */
	int isArray = (property & G__BIT_ISARRAY);

	/* size-variable is local to the struct (not a global) */
	if(isVarName && !isArgSizeGlobal(dat.Name())) { 
		sprintf(varDelim,"arg[i].\0"); /* this prefix will be appended to size variable name */
	}
		
    /* if member is not a pointer we must append '&' to it's beginning when passing
		as argument to another serialize function. same for void pointers */
	if ((!isPointer && !isArray) || isVoidPointer) {
		sprintf(delim,"&");
    }
		
	/*  case of array, get the size of the array:
		size of array is obtained by multiplying the sizes of each each dimension of the array.
		thus, the array x[3][5][2] is of size 30 (=3*5*2)    */
	if (isArray) {
		int arraySize = 1;
		for(int k=0; k<dat.ArrayDim(); k++) {
			arraySize *= dat.MaxIndex(k);
		}
		sprintf(argSize,"%d",arraySize);
	}
    
	/* case of a handle - treat as void pointer.
	   Note pointer-to-pointer is also checked for, since it must be a handle or "void**" */
	if (isArgHandle(dat.Name()) || isP2P) {		
		
		isVoidPointer=TRUE;
		G__TypeInfo dmType(castName);
		
		/*note: there are 4 cases of dat's type:  (assume "myHandle" is a pointer-typedef, "otherType" is not) 
				(I)   myHandle  t1;  -->  t1  is the handle
				(II)  myHandle  *t2; -->  *t2  is the handle
				(III) otherType *c1; -->  c1 is the handle
				(IV)  otherType **c2 -->  *c2  is the handle

			in cases (I) and (III) we need to add an '&' before argument name when calling serialize function
			
		*/		
		if (isP2P) { /* case (IV) */
			sprintf(delim,"");
		}
		else if (!isPointer)  { /* case (I) */ 
			sprintf(delim,"&");
		}
		else if (isPointer && !(dmType.Property()&G__BIT_ISPOINTER)) {/* case (III) */
			sprintf(delim,"&");
		}
		else {
			sprintf(delim,""); /*case (II)*/
		}
	}

	/* now write the code that deals with this member of the struct */
	switch(type) 
	{
	case SERIALIZE_P:
			
		if (isVoidPointer) {
			sprintf(patchBuf,"\t\tstatus = XOBJECT_serialize_void(buf, (void**)%s(arg[i].%s),%s,offset);\n",delim,argName,argSize), fputs(patchBuf, xobjectCfile);	
		}
		else if (isNullTerm) {
			sprintf(patchBuf,"\t\tstatus = XOBJECT_serialize_%s(buf, (const %s*)(arg[i].%s),XOBJECT_NULLTERM_ARRAY,offset);\n",typeCallName, castName, argName), fputs(patchBuf, xobjectCfile);	
		}
		else if (isVarName) { /* size of param is denoted by another variable in the struct*/		
			sprintf(patchBuf,"\t\tstatus = XOBJECT_serialize_%s(buf, (const %s*)(arg[i].%s), (long)(%s%s), offset);\n",typeCallName, castName, argName,varDelim ,argSize), fputs(patchBuf, xobjectCfile);
		}
		else { /* default: arg size is known - basic types, structs, arrays... */
			sprintf(patchBuf,"\t\tstatus = XOBJECT_serialize_%s(buf, (const %s*)%s(arg[i].%s), %s, offset);\n",typeCallName, castName, delim, argName ,argSize), fputs(patchBuf, xobjectCfile);
        }
		sprintf(patchBuf,"\t\tif(status!=XOBJECT_OK) {\n\t\t\treturn status;\n\t\t}\n\n"), fputs(patchBuf, xobjectCfile);
		
		break;
        
	case SIZEOF_SERIALIZE_P:
			
		if (isVoidPointer) {
			sprintf(patchBuf,"\t\tstatus = XOBJECT_sizeof_serialize_void((void**)%s(arg[i].%s),%s,&temp);\n", delim, argName, argSize), fputs(patchBuf, xobjectCfile);		
		}
		else if (isNullTerm) {
			sprintf(patchBuf,"\t\tstatus = XOBJECT_sizeof_serialize_%s((const %s*)(arg[i].%s),XOBJECT_NULLTERM_ARRAY,&temp);\n",typeCallName, castName, argName), fputs(patchBuf, xobjectCfile);
		}
		else if (isVarName){
			sprintf(patchBuf,"\t\tstatus = XOBJECT_sizeof_serialize_%s((const %s*)(arg[i].%s),(long)(%s%s),&temp);\n",typeCallName, castName, argName, varDelim ,argSize), fputs(patchBuf, xobjectCfile);
        }
		else {
			sprintf(patchBuf,"\t\tstatus = XOBJECT_sizeof_serialize_%s((const %s*)%s(arg[i].%s),%s,&temp);\n",typeCallName, castName, delim, argName ,argSize), fputs(patchBuf, xobjectCfile);
        }
		sprintf(patchBuf,"\t\t(*size)+=temp;\n"), fputs(patchBuf, xobjectCfile);
		sprintf(patchBuf,"\t\tif(status!=XOBJECT_OK) {\n\t\t\treturn status;\n\t\t}\n\n"), fputs(patchBuf, xobjectCfile);
            
		break;

	case DESERIALIZE_P:

		if (isVoidPointer) { /* void pointer */
			sprintf(patchBuf,"\t\tstatus = XOBJECT_deserialize_void(buf, (void**)%s(arg[i].%s), offset);\n", delim, argName), fputs(patchBuf, xobjectCfile);
			sprintf(patchBuf,"\t\tif(status!=XOBJECT_OK) {\n\t\t\treturn status;\n\t\t}\n\n"), fputs(patchBuf, xobjectCfile);
		}
		else if(isPointer) { /* sub element of struct is a pointer.  need to allocate memory*/

			sprintf(patchBuf,"\t\tstatus = XOBJECT_num_deserialize_elements(buf,&num_elems,offset);\n"), fputs(patchBuf,xobjectCfile);
			sprintf(patchBuf,"\t\tif(status!=XOBJECT_OK) {\n\t\t\treturn status;\n\t\t}\n\n"), fputs(patchBuf, xobjectCfile);
				
			/* now deal with the sub-element: there are two cases:*/

			/* (1) no elements to deserialize -  set pointer to null and read the '0' off buffer to advance offset*/
			sprintf(patchBuf,"\t\tif(num_elems==0) {\n\t\t\t(arg[i].%s)=0;\n",argName), fputs(patchBuf, xobjectCfile);		      
			sprintf(patchBuf,"\t\t\tXOBJECT_decode_size(buf,&num_elems,offset);\n\t\t}\n"), fputs(patchBuf, xobjectCfile);
			
			/* (2) regular case, allocate memory for the pointer and call it's deserialize function */
			sprintf(patchBuf,"\t\telse {\n\n"), fputs(patchBuf, xobjectCfile);
			sprintf(patchBuf,"\t\t\t(arg[i].%s) = (%s*)calloc(num_elems,sizeof(%s));\n",argName,castName,castName), fputs(patchBuf, xobjectCfile);
			/*check calloc was OK - if not, return error*/
			sprintf(patchBuf,"\t\t\tif(!(arg[i].%s)) {\n\t\t\t\treturn XOBJECT_MEMORY_ALLOCATION_ERROR;\n\t\t\t}\n\n",argName), fputs(patchBuf, xobjectCfile);
			
			/*calloc was OK - call deserialize function*/
			sprintf(patchBuf,"\t\t\tstatus = XOBJECT_deserialize_%s(buf, (%s*)(arg[i].%s), offset);\n",typeCallName, castName, argName), fputs(patchBuf, xobjectCfile);
			sprintf(patchBuf,"\t\t\tif(status!=XOBJECT_OK) {\n\t\t\t\treturn status;\n\t\t\t}\n\n"), fputs(patchBuf, xobjectCfile);
			sprintf(patchBuf,"\t\t}\n"), fputs(patchBuf, xobjectCfile); /* close 'else' parenthesis*/
				
			/* issue a warning for the calloc operation */
			ERRMSG("Warning: 'calloc' with no 'free' in function XOBJECT_deserialize_%s in file XOBJECT_structs.c\n",parentStructName);

		
		}
		else { /* basic types, structs, arrays */
			sprintf(patchBuf,"\t\tstatus = XOBJECT_deserialize_%s(buf, (%s*)%s(arg[i].%s), offset);\n",typeCallName,castName,delim,argName), fputs(patchBuf, xobjectCfile);
			sprintf(patchBuf,"\t\tif(status!=XOBJECT_OK) {\n\t\t\treturn status;\n\t\t}\n\n"), fputs(patchBuf, xobjectCfile);
		}

		break;

	case FREE_P:
			
		/* call the proper recursive free function */
		if (isBasicType(castName) || isVoidPointer) {
			/* no need to free a primitive - does nothing!*/
		}
		/* for a null terminated array call XOBJECT_free_nullterm*/
		else if (isNullTerm) {
			sprintf(patchBuf,"\t\tstatus = XOBJECT_free_%s(XOBJECT_NULLTERM_ARRAY,(%s*)(arg[i].%s));\n",typeCallName, castName, argName), fputs(patchBuf, xobjectCfile);	
			sprintf(patchBuf,"\t\tif(status!=XOBJECT_OK) {\n\t\t\treturn status;\n\t\t}\n\n"), fputs(patchBuf, xobjectCfile);
		}
		/* for a var name call XOBJECT_free*/
		else if (isVarName){ /* free a non basic type who's size is denoted by a variable */
			sprintf(patchBuf,"\t\tstatus = XOBJECT_free_%s((long)(%s%s),(%s*)(arg[i].%s));\n",typeCallName, varDelim, argSize, castName, argName), fputs(patchBuf, xobjectCfile);
			sprintf(patchBuf,"\t\tif(status!=XOBJECT_OK) {\n\t\t\treturn status;\n\t\t}\n\n"), fputs(patchBuf, xobjectCfile);
		}
		else { /* free a non basic type who's size is given */
			sprintf(patchBuf,"\t\tstatus = XOBJECT_free_%s(%s,(%s*)%s(arg[i].%s));\n",typeCallName, argSize, castName, delim, argName), fputs(patchBuf, xobjectCfile);
		}

		/* now that we have recursively freed the member's sons, free member itself*/
		if (isPointer && !isVoidPointer) { 
			sprintf(patchBuf,"\t\tfree(arg[i].%s);\n",argName),fputs(patchBuf,xobjectCfile);
		}

		break;

	case TOSTRING_P:
			
		/* print the tabs and 'dataMember = ' */
		sprintf(patchBuf,"\t\tfor(j=0;j<=depth;j++) {\n"), fputs(patchBuf, xobjectCfile);
		sprintf(patchBuf,"\t\t\tstrcpy(result_string,\"   \");\n\t\t\tresult_string+=3;\n\t\t}\n\n"), fputs(patchBuf, xobjectCfile);
		
		sprintf(patchBuf,"\t\tsprintf(result_string, \"%s = \");\n",argName), fputs(patchBuf, xobjectCfile);
		
		/* advance pointer to end of string */
		sprintf(patchBuf,"\t\twhile(*result_string) {result_string++;};\n\n"), fputs(patchBuf, xobjectCfile);
		

		/* call the data member's to_string function */
		if (isVoidPointer) {
			sprintf(patchBuf,"\t\tstatus = XOBJECT_to_string_void((void**)%s(arg[i].%s),%s,depth+1,result_string);\n", delim, argName, argSize), fputs(patchBuf, xobjectCfile);		
		}
		else if (isNullTerm) {
			sprintf(patchBuf,"\t\tstatus = XOBJECT_to_string_%s((const %s*)(arg[i].%s),XOBJECT_NULLTERM_ARRAY,depth+1,result_string);\n",typeCallName, castName, argName), fputs(patchBuf, xobjectCfile);
		}
		else if (isVarName){
			sprintf(patchBuf,"\t\tstatus = XOBJECT_to_string_%s((const %s*)(arg[i].%s),(int)(%s%s),depth+1,result_string);\n",typeCallName, castName, argName, varDelim ,argSize), fputs(patchBuf, xobjectCfile);
        }
		else {
			sprintf(patchBuf,"\t\tstatus = XOBJECT_to_string_%s((const %s*)%s(arg[i].%s),%s,depth+1,result_string);\n",typeCallName, castName, delim, argName ,argSize), fputs(patchBuf, xobjectCfile);
        }

		/* advance pointer to end of string print newline and advance string */
		sprintf(patchBuf,"\n\t\twhile(*result_string) {result_string++;};\n"), fputs(patchBuf, xobjectCfile);
		sprintf(patchBuf,"\t\tsprintf(result_string,\"\\n\");\n\t\tresult_string++;\n\n"), fputs(patchBuf, xobjectCfile);


		break;

	default:

		break;
	}

	return;
}

