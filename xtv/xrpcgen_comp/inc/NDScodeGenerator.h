/*****************************************************************************
*  Copyright (c) 2004  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : XTV
*  Task/Module Name    : NDS Code Generator
*  File Name           :
*  Author              : Dooby Harvey & Avi Fruchter
*  Originated          :
*
*  \PURPOSE: Provides general services for C file generation.
*
*  Given a list of APIs, the NDScodeGenerator creates the code requested by 
*  user.
*
*  This module is a generic code generator; it does not actually create code 
*  itself, it calls the specific generator requested by user, and provides the 
*  auxiliary functions needed for code generation.
*
*  The generator uses CINT C Interpreter.
*
*  !!! NOTE: The input files must have proper RPC tags/comments.  These are 
*            defined In Wiki site of RPC generator:
*                     http://niki/twiki/bin/view/CDA/RpcGenTool
*			 They must first be manipulated by rpccomments.awk script. 
*
******************************************************************************/

#ifndef __NDS_CODE_GENERATOR_H__
#define __NDS_CODE_GENERATOR_H__


/*****************************************************************************\
  \Include files
\*****************************************************************************/

/* system include files */
#include <stdio.h>
#include <string.h>
#include <stdarg.h>
#include <stdlib.h>

/* C interpreter */
#ifdef __CINT__  
#include <ertti.h>
#else
#include <Api.h>
#endif


/*****************************************************************************\
  \Definitions
\*****************************************************************************/

/* version definitions for WHAT.COM */
static const char *FILE_NAME    =	"$Workfile: NDScodeGenerator.h $";
static const char *FILE_VERSION	=	"$Revision: 3 $";
/*#define BUILD_DATE __DATE__" " __TIME__*/

static const char *_ver_version_str = "@(#)NDScodeGenerator.h version 1.0";

/* general definitions */
#define TRACEMSG 	//printf /* debug traces of this program */
#define ERRMSG      printf   /* error output of this program */
#define OUTMSG	    printf   /* standard output of this program */


/*****************************************************************************\
  \Constants
\*****************************************************************************/

#define MAX_INC_FILES 100  /* max number of files in the input file list */
#define MAX_LINE 1024      /* max line in a file*/
#define MAX_FILE_NAME 256  /* max file name*/

#define MAX_VAR_NAME 100   /* max name of a variable, argument, parameter... */
#define MAX_PARAM_LEN 1024 /* max length of string of function's parameters */
#define MAX_TYPE_NAME 100

/* boolean values */
#define FALSE	0
#define TRUE	1

#define MAX_STRUCTS 1000  /* max number of types in type list */
#define MAX_CALLBACKS 100 /* max number of callbacks in callback list */

/* Default number of applications that can register a callback function. */
#define DEFAULT_CB_NUMCLIENTS 5


/*****************************************************************************\
  \Variables
\*****************************************************************************/

/* 
	list of input files -- these files are loaded.
	User of program supplies in command line argument a file with API list.
	main() function fills this array with content based on that input list
	and loads these files with CINT.
*/
char includeFiles[MAX_INC_FILES][MAX_FILE_NAME];
int numIncludeFiles; /* length of list */

/* 
	output directory -- all generated files are created here
	User of program supplies this value in command line argument.
	main() function fills this variable with content based on that.
*/
char outDirName[MAX_FILE_NAME]; 

/*  
	global list to hold names of types passed in the input APIs
	any user of this file may access this list. See functions for filling
	list with content below.
*/
char structList[MAX_STRUCTS][MAX_TYPE_NAME];
int  structLastIndex; /* length of list*/

/* 
	global list of callback functions used by the curent module 
	any user of this file may access this list. See functions for filling
	list with content below.
*/
char cbfList[MAX_CALLBACKS][MAX_TYPE_NAME];
int  cbfLastIndex; /* length of list *
				   
/* 
	for each callback in above list:
	the number of clients that can register it 
*/
int  cbfNumClients[MAX_CALLBACKS]; 

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/


/*===========================================================================*\
  \specification of main function as implemented in NDScodeGenerator.cpp:
  
	static int main(
		int argc,   -- number of arguments in command line 
		char **argv -- input: argv[1] - file listing all header files 
										(each line is a file name). 
                              argv[2] - output directory 
							  argv[3 and up] - names of specific generators to 
											   be invoked.
	)
  \Description: Main program: invokes processing of input files. 
  \                          Calls specified generators to create output files.
  \Returns: exit status - success (0).
\*===========================================================================*/


/*****************************************************************************\
  \general file generation functions
\*****************************************************************************/

/*===========================================================================*/
void printFileHeader
(
 FILE *outFile,  /* output file */
 char *fileName, /* file name */
 char *description, /* A brief description of the file */
 char* generatorName /* Name of generator creating this file */
 );
/*!<
  \Description: Prints the header comment of a file.
  \Note: the header is as defined in CDA coding standards and MACROs.  Similar
  \      to the header at the very top of this very file.
\*===========================================================================*/

/*===========================================================================*/
void printSectionHeader
(
 char *message, /* message headline */
 FILE *outFile  /* output file */
 );
/*!<
  \Description: Prints the section header with given message to the file.
  \Note: the header is as defined in CDA coding standards and MACROs.  Similar
  \      to the section headers of this very file, e.g. Definitions, Variables.
\*===========================================================================*/

/*===========================================================================*/
void getModuleName
(
 const char *fullPath, /* full path of a file name */
 char *res       /* result: module name (sans path and suffix) */
 );
/*!<
  \Description: Extracts the module name, given a full file path:
					"d:\hello\shalom.h"   --->  "shalom"
\*===========================================================================*/

/*===========================================================================*/
void writeParamList
(
 G__MethodInfo& func, /* function */ 
 FILE *outFile,		/* output file */
 int writeType      /* TRUE iff type-name should be written 
						(before parameter name.) */
 );
/*!<
  \Description: writes the parameters of a function, given it's type name.
  \             params are seperated by comma. x, y, z,... 
  \                                            (or int x, int y, char z,...)
\*===========================================================================*/


/*****************************************************************************\
  \Functions for string manipulation
\*****************************************************************************/

/*===========================================================================*/
void replaceStr
(
 char *source, /* main source string */
 char *strReplace, /* substring of source to be replaced */
 char *newStr /* new string to replace old substring with */
 );
/*!<
  \Description: replace in 'source' string, all appearances of 'strReplace' 
  \		with 'newStr'.
  \Example: rpelaceStr("xerox","x","y") ===> "yeroy"
\*===========================================================================*/

/*===========================================================================*/
void removeWhiteSpace
(
 char *str /* input string */
 );
/*!<
  \Description: Removes the whitespace characters from the given string.
  \Note: Whitespace = {' ' ,  '\n', '\t',  '\f'}
\*===========================================================================*/

/*===========================================================================*/
void convertToLowerCase
(
 char *str /* input string */
 );
/*!<
  \Description: Converts given string to lower case.
\*===========================================================================*/

/*===========================================================================*/
int countStars
(
 char *str /*input string*/
 );
/*!<
  \Description: Counts number of '*' in string (don't ask...)
\*===========================================================================*/

/*===========================================================================*/
int startsWith
(
 char *str, /*input string*/
 char *prefix /* prefix string*/
 );
/*!<
  \Description: Checks if str begins with prefix.
  \Returns: true iff str begins with prefix.
\*===========================================================================*/

/*===========================================================================*/
int startsNotWith
(
 char *str, /*input string*/
 char *prefix /* prefix string*/
 );
/*!<
  \Description: Checks if str begins with prefix.
  \Returns: true iff str begins with prefix.
\*===========================================================================*/

/*===========================================================================*/
int endsWith
(
 char *str, /*input string*/
 char *suffix /* suffix string*/
 );
/*!<
  \Description: Checks if str ends with suffix.
  \Returns: true iff str ends with suffix.
\*===========================================================================*/


/*****************************************************************************\
  \Functions dealing with parameter names
  \These parameters are either function arguments, or struct data-members,
  \found in the input file APIs.  They should have proper RPC comments.
\*****************************************************************************/

/*===========================================================================*/
int getNumClients
(
 char *argName /* full argument name. */
 );
/*!<
  \Description: gets the number of client applications that may register the
  \             given callback, as defined by user with his comments to the 
  \             API.
  \Returns: number of clients, if found successfully, 0 if not.
  \Note: default value is 1.
\*===========================================================================*/

/*===========================================================================*/
char *getArgName
(
 char *varName /* full name of an argument (may include "comments")*/
 );
/*!<
  \Description: parses the name of the parameter to extract actual name.
  \Returns: a pointer to the actual parameter name (within the input string).
\*===========================================================================*/

/*===========================================================================*/
int argHasComment
(
 char *argName, 
 char *comment
 );
/*!<
  \Description: Checks if argument has a given comment concatenated to it's 
  \				name.
  \Returns: True if argument has the comment concatenated to it's name.  If 
  \			comment is an empty string - returns true if there is any comment.
\*===========================================================================*/

/*===========================================================================*/
int isArgDirectionIN
(
 char *varName /* full name of argument */
 );
/*!<
  \Description: Checks if argument is of 'in' direction (value must be passed)
  \Returns: True if argument is of 'in' direction
  \Note: by default arguments are 'in'.
\*===========================================================================*/

/*===========================================================================*/
int isArgDirectionOUT
(
 char *varName  /* full name of argument */
 );
/*!<
  \Description: Checks if argument is of 'out' direction (return value.)
  \Returns: True if argument is 'out' direction 
\*===========================================================================*/

/*===========================================================================*/
int isArgSizeNullTerminated
(
 char *varName /* full name of argument */
 );
/*!<
  \Description: Checks if size of argument is determined by finding a null 
  \				terminator
  \Returns: True if argument size is determined by finding a null terminator. 
\*===========================================================================*/

/*===========================================================================*/
int isArgSizeVarName
(
 char *varName /* full name of argument */
 );
/*!<
  \Description: Checks if size of argument is determined by finding a variable.
  \Returns: True if argument size is determined by a variable. 
\*===========================================================================*/

/*===========================================================================*/
int isArgSizeConstant
(
 char *varName /* full name of argument */
 );
/*!<
  \Description: Checks if size of argument is constant (number or identifier).
  \Returns: True if argument size is constant. 
  \Note: By default the argument's size is constant.
\*===========================================================================*/

/*===========================================================================*/
int isArgCallback
(
 char *varName /* full name of argument */
 );
/*!<
  \Description: Checks if argument is a pointer to a callback function.
  \Returns: True iff argument is a callback function pointer. 
\*===========================================================================*/

/*===========================================================================*/
int isArgHandle
(
 char *varName /* full name of argument */
 );
/*!<
  \Description: Checks if argument is a handle: 
  \             A pointer whose value is important and not its content.
  \Returns: True iff argument is a handle. 
\*===========================================================================*/

/*===========================================================================*/
int isArgPointerToHandle
(
 char *varName, /* full name of argument */
 char *typeName /* type of argument*/
 );
/*!<
  \Description: Checks if argument is a pointer to a handle. 
  \         A handle is a pointer whose value is important and not its content.
  \Returns: True iff argument is a pointer to a handle.
  \Note: Three cases where argument is a pointer to a handle
         (I)  someType** arg
		 (II) myHandle*  arg  (where 'myHandle' IS a pointer type)
		 (III) void**
  \Note: CINT cannot recognize "typedef int** handlePointer;" so we
  \      do not support this case.
\*===========================================================================*/

/*===========================================================================*/
int isArgSizeGlobal
(
 char *varName /* full name of argument */
 );
/*!<
  \Description: Checks if size of argument is determined by finding a Global 
  \				variable.
  \             The only case where this is important is if both the
  \				the argument and it's size variable are members of the same struct
  \Returns: True iff argument size is determined by a Global variable. 
\*===========================================================================*/

/*===========================================================================*/
void getArgSizeStr
(
 char *varName, /* Pointer to the string with the full argument name. */
 char *argSize /* String into which result size is written. */
 );
/*!<
  \Description: Get the size of the argument, as a string.
  \             Result is written to argSize.
\*===========================================================================*/


/*****************************************************************************\
  \Functions that deal with type names.
\*****************************************************************************/

/*===========================================================================*/
int isTypeSizeNullTerminated
(
 char *typeName /* full name of type */
 );
/*!<
  \Description: Checks if size of type is determined by finding a null 
  \				terminator
  \Returns: True iff type size is determined by finding a null terminator. 
\*===========================================================================*/

/*===========================================================================*/
int isTypeVoidPointer
(
 char *typeName
 );
/*!<
  \Description: Checks if a type is "void*"
  \Returns: True iff type is void*.
  \Note: A typedef to a void pointer will return false.
\*===========================================================================*/

/*===========================================================================*/
int isBasicType
(
 char *typeName /* Name of type */
 );
/*!<
  \Description: Checks whether given type is a 'basic' type.
  \Returns: True if type is one of following primitives: 
  \			int, short, char, long (all including unsigned), void.
  \Note: "float" and "double" will return false!!! This is because these types
  \		 are generally not found in NDS APIs.
\*===========================================================================*/


/*===========================================================================*/
int myOwnFather
(
 const char *typeName /* type name */
);
/*!<
  \Description: checks whether a type is it's own father (and not a typedef to 
  \				a different type.)
  \Returns: true if the type is it's own father.
  \Remark: by "father" we mean: "typedef father son;".  
  \		   If a type is it's own father, that means it's an original type 
  \			(not a typedef.)
\*===========================================================================*/


/*===========================================================================*/
char *removeConst
(
 char *typeName /* type name */
 );
/*!<
  \Description: removes "const" keyword from type name.
  \returns: typeName
\*===========================================================================*/

/*===========================================================================*/
void addPrefixToType
(
 char *typeName /* type name */
 );
 /*!<
  \Description: if relevant adds "union" "struct" or "enum" before type name.
  \             this is relevant for types that are originals, and not typedefs.
  \             Such types must have this prefix added before their name.
\*===========================================================================*/


/*****************************************************************************\
  \Functions that deal with callback functions.
\*****************************************************************************/

/*===========================================================================*/
void createModuleCallbackList
(
 char *moduleName /* module name */
 );
/*!<
  \Description: creates a list of all callback functions that may be registered
  \in the given module.
  \Note: The list of callback names is stored in global variable: cbfList.
  \      An additional list is filled with contents: cbfNumClients
  \      The size (of both lists) is stored in: cbfLastIndex;
\*===========================================================================*/

/*===========================================================================*/
int addCallbackToList
(
 char *typeName, /* type of cbf */
 int numClients  /* number of clients which may register this callback */
 );
/*!<
  \Description: Adds given callback function type to list of callbacks.
  \Returns: 1 in case of success, 0 in case of failure, -1 in case of error.
  \Note: Updates these global variables: cbfList, cbfNumClients, cbfLastIndex.
\*===========================================================================*/

/*===========================================================================*/
void getCallbackInfo
(
 G__MethodInfo& func, /* Method Info struct - for result */
 char *cbfName        /* name of callback on which we want info*/
 );
/*!<
  \Description: get function-info on a callback, given the callback's name.
\*===========================================================================*/ 

/*===========================================================================*/
int isCallbackSynchronous
(
 G__MethodInfo& func /* callback function info */
 );
/*!<
  \Description: Says if a callback function is synchronous or asynchronous.
  \Returns: true if callback is synchronous. 
  \Note: Callback is synchronous if it is explicitly defined by user.
  \		 Callback is asynchronous if it is explicitly defined by user.
  \      If user doesn't explicitly define the "synchronicity" of the function:
  \			 if it returns a value, or has "out parameters" --> synchronous
  \			 all other functions -----------------------------> asynchronous
  \
  \Note: This function may be used on non-callback functions as well, to 
  \		determine whether they have an out parameter or return value.
\*===========================================================================*/

/*===========================================================================*/
void getCallbackName
(
 char *funcName, /* function describing a callback (must end with "_CBFUNC") */
 char *res       /* string into which result is copied. */
 );
/*!<
  \Description: Gets the real name of a callback, given it's describing 
  \				function.
\*===========================================================================*/

/*===========================================================================*/
int isFuncCallbackDef
(
 char *funcName  /* name of function */
 );
/*!<
  \Description: Returns true if this function is a callback "definition",
  \             i.e. a function decleration, whose only purpose is to provide 
  \				info on the callback.
  \             It is assumed that for every typedef to a callback in the input 
  \				file, there exists such a callback definition function.
  \Returns: True if this function is a callback "definition".
\*===========================================================================*/

/*===========================================================================*/
int isFuncRegisterCallback
(
 G__MethodInfo& func /* function info struct */
 );
/*!<
  \Description: Checks if this function registers a callback (i.e. one of it's
  \				arguments is a pointer to callback function.
  \Returns: true if this function registers a callback.
\*===========================================================================*/


/*****************************************************************************\
  \Error handling and checking.
\*****************************************************************************/

/*===========================================================================*/
int exitError();
/*!<
  \Description: Terminates the run of the program. 
  \Returns: exit status - error (1).
\*===========================================================================*/

/*===========================================================================*/
int checkFunctionLegality
(
 G__MethodInfo& func /* struct with information about the function */
 );
/*!<
  \Description: Checks whether the given function is RPC compatable.
  \Returns:     1 if OK, exits progam if not, -1 if warning.
\*===========================================================================*/

/*===========================================================================*/
int checkStructLegality
(
 G__ClassInfo& cls /*  struct info */
 );
/*!<
  \Description: Checks whether the given struct is RPC compatable (it is 
  \				properly commented.)
  \Returns:     1 if OK, exits progam if not, -1 if warning.
\*===========================================================================*/

/*===========================================================================*/
int checkArgLegality
(
 char *argName, /* name of variable */
 char *argType, /* type of variable */
 char *errorMessage /* buffer to write in error messages */
 ) ;
/*!<
  \Description: Checks whether the given variable is RPC compatable (it is 
  \				properly commented).
  \             Writes error messages to char *errorMessage.
  \Returns:     1 if OK, 0 if not.
\*===========================================================================*/


/*****************************************************************************\
  \Types list maintainance.
\*****************************************************************************/

/*===========================================================================*/
void createTypesList();
/*!<
  \Description: creates a list of all the types that are passed in the input 
  \				API's functions.
  \Note: The list of type names is stored in global variable: structList.
  \      The size is stored in: structLastIndex;
\*===========================================================================*/	

/*===========================================================================*/
int addTypeToList
(
 char *typeName /*name of struct*/
 );
/*!<
  \Description: Adds given struct to list of structs which need serialize
  \             functions.
  \Returns: 1 if added,0 if not, -1 in case of error.
  \Note: updates following global variables: structList, structLastIndex 
\*===========================================================================*/

/*===========================================================================*/
void addFuncsTypesToList
(
 G__MethodInfo& func /* Info about the function */
 );
/*!<
  \Description: Given a function, add it's argument's types to the struct list
  \             of types which need serialize functions.
  \             Needless to say we should also add the type of the return 
  \				value.
  \Note: updates the following global variables: structList, structLastIndex 
\*===========================================================================*/


/*****************************************************************************\
  \Call other generators.
\*****************************************************************************/

/*===========================================================================*/
void runGenerator();
/*!<
  \Description: Entrance function to a specific code generator, to be called in
  \             the main() function of NDScodeGenerator.cpp.
  \Note:        Any code generator using NDScodeGenerator API has to implement 
  \				this function.
\*===========================================================================*/

#endif /*__NDS_CODE_GENERATOR_H__*/
