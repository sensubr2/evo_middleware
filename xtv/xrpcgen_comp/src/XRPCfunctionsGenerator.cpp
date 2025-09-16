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
*  Task/Module Name    : XTV Remote Procedure Call Functions Generator
*  File Name           :
*  Author              : Dooby Harvey & Avi Fruchter
*  Originated          :
*
*  \PURPOSE: XRPC bridge functions generator for creating XRPC server 
*                        and client from H files.
*                        Uses CINT C interpreter.
*
*  given a list of APIs, the generator creates the following files:
*
*  GENERAL FILES:
*  ==============================
*  XRPC_modules_def.h              list of modules (APIs with RPC wrappers)
*  xrpc_server_files.mk            list of C files generated for server side, for including in makefile.
*  xrpc_client_files.mk            list of C files generated for client side, for including in makefile.
*
*  FILES CREATED PER API: ('moduleName' is the API)
*  ==============================
*  XRPC_client_moduleName.c        RPC wrapper functions for client side, of this API.
*  XRPC_server_moduleName.c        RPC wrapper functions for server side, of this API.
*  XRPC_func_def_moduleName.h      list of this API's functions.
*  XRPC_callback_def_moduleName.h  list of this API's callback functions.
*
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
static const char *FILE_NAME    =	"$Workfile: XRPCfunctionsGenerator.cpp $";
static const char *FILE_VERSION	=	"$Revision: 5 $";
/*#define BUILD_DATE __DATE__" " __TIME__*/

static const char *_ver_version_str = "@(#)XRPCfunctionsGenerator.cpp version 1.0";

/* 
	position of a statement within generated function: 
	before or after remote function call)
*/
typedef enum _PosWithinFunc {
	AT_START = 0,
	AT_END
} PosWithinFunc;


/*****************************************************************************\
  \Constants
\*****************************************************************************/


/*****************************************************************************\
  \Variables
\*****************************************************************************/

/* generated files */
FILE *rclientCFile;   /* server and client files */
FILE *rserverCFile;
FILE *modulesDefFile; /* definition files: modules, functions, callbacks*/
FILE *funcDefFile; 
FILE *callbackDefFile; 
FILE *serverListFile; /* makefile helpers -- files with lists of generated code. */
FILE *clientListFile;
FILE *modulesDefinesFile;

char curModule[MAX_VAR_NAME]; /* current module being processed */
int  moduleHasFunc; /* does the current module have functions that were "RPC"ed */
char patchBuf[MAX_LINE+100]; /* patch string for fprintf crash (used as a buffer for fprintf)*/

long allocSizePlaceholder; /* position placeholder for 'allocSize' variable (see activateAllocSize()) */


/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

/* functions for general files */
static void  initListFiles();

/* functions for generating code to server/client files */
static void genXRPCFiles();
static void initModuleFiles();
static void printClientFileHeader();
static void printServerFileHeader();

/* functions for generating an RPC wrapper function */
static void addFuncToFiles(G__MethodInfo& func);
static void genFunc(G__MethodInfo& func);
static void genVarsDecl(G__MethodInfo& func);
static void genParamsArray(G__MethodInfo& func, FILE *serverFile, FILE *clientFile);
static void genReturnParams(G__MethodInfo& func, FILE *serverFile, FILE *clientFile);
static void genServerOutParamsAllocation(G__MethodInfo& func, FILE *serverFile);
static void genCallToFunc(G__MethodInfo& func);
static void genReturnValue(G__MethodInfo& func, FILE *serverFile, FILE *clientFile);
static void genFreeMemory(G__MethodInfo& func, FILE *serverFile);
static void genParamsDecl(G__MethodInfo& func, FILE *serverFile);
static void genPtrRefDecl(char *varName, char *typeName, FILE *serverFile);

/* functions for handling (serializing/deserializing) specific arguments within a function in server/client files*/
static void handleFund(char *varName, char *typeName, PosWithinFunc position, FILE *serverFile, FILE *clientFile);
static void handlePtr(char *varName, char *typeName, PosWithinFunc position, FILE *serverFile, FILE *clientFile);
static void handleArg(char *varName, char *typeName, PosWithinFunc position, G__MethodInfo& func, FILE *serverFile, FILE *clientFile);
static void handleCallback(char *varName, char *typeName, PosWithinFunc position, G__MethodInfo& func, FILE *serverFile, FILE *clientFile);
static void handleHandle(char *varName, char *typeName, PosWithinFunc position, G__MethodInfo& func, FILE *serverFile, FILE *clientFile);

/* functions for generating code for handling callback functions in server/client files */
static void genCBFdefFile();
static void genCBFDefs();
static void genCBFprocessDecl(G__MethodInfo& func);
static void genCBFreceiverDecls(G__MethodInfo& func, int numClients);
static void genCBFimplements();
static void genCBFreceiverImplements(G__MethodInfo& func, int numClients);
static void genCBFprocessImplement(G__MethodInfo& func);
static void genCBFvarsDecl(G__MethodInfo& func);
static void genCBFcallToFunc(G__MethodInfo& func);

/* utility */
static void activateAllocSize(FILE *serverFile);

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/*===========================================================================*/
void runGenerator() {
	
	TRACEMSG ("runXRPCfunctionsGenerator()\n");
	
	/* print start message */
	OUTMSG("%s\n",_ver_version_str);
	OUTMSG("Generating XRPC server and client files:\n\n");

	/* create common files for all modules */
	initListFiles();

	/* process include files */
	for (int i=0; i<numIncludeFiles; i++) {
		
		TRACEMSG("\nProcessing %s ...\n",includeFiles[i]);
		
		/* set current module being processed. Name is without ".h" and file path. */
		getModuleName(includeFiles[i], curModule);

		/* create a list of all callback functions for this module */
		createModuleCallbackList(curModule);
		
		/* generate XRPC files for this module */
		genXRPCFiles();
	}	
	
	/* in makefile helper files add newline */
	sprintf(patchBuf, "\n"), fputs(patchBuf,serverListFile);
	sprintf(patchBuf, "\n"), fputs(patchBuf,clientListFile);

	/* close the common files (created in initListFiles) */
	fclose(modulesDefFile);
	fclose(serverListFile); 
	fclose(clientListFile);
	fclose(modulesDefinesFile);
	
	return;
}


/*---------------------------------------------------------------------------*/
static void initListFiles()
/*!<
  \Description: Initialize the XRPC Modules Definition file. 
  \ Also initializes the makefile helper files.  These have a list of
  \ the generated modules for inclusion in a makefile.
\*---------------------------------------------------------------------------*/
{	
	
	char filePath[MAX_FILE_NAME];
	
	/* create modules definition file */
	sprintf(filePath, "%s\\XRPC_modules_def.h", outDirName);
	TRACEMSG ("Creating %s ...\n", filePath);
	if ( (modulesDefFile  =  fopen(filePath, "w")) == NULL )
	{
		ERRMSG("could not open file: '%s'\n", filePath);
		exitError();/*Wouldn't the sentence 'I want to put a hyphen between the words Fish and And and And and Chips in my Fish-And-Chip sign' have been clearer if quotation marks had been placed before Fish and between Fish and and and and and And and And and and and and and And and And and and and and and Chips as well as after Chips?*/
	}
	printFileHeader(modulesDefFile, "XRPC_modules_def.h", "List of modules for RPC.", _ver_version_str);

	/* create list files (makefile helpers) */

	/* create server list file */
	sprintf(filePath, "%s\\rpc_server_files.mk", outDirName);
	TRACEMSG ("Creating %s ...\n", filePath);
	if ( (serverListFile  =  fopen(filePath, "w")) == NULL )
	{
		ERRMSG("could not open file: '%s'\n", filePath);
		exitError();
	}
	
	/* create client list file */
	sprintf(filePath, "%s\\rpc_client_files.mk", outDirName);
	TRACEMSG ("Creating %s ...\n", filePath);
	if ( (clientListFile  =  fopen(filePath, "w")) == NULL )
	{
		ERRMSG("could not open file: '%s'\n", filePath);
		exitError();
	}

//JU@NDS
	sprintf(filePath, "%s\\XRPC_modules_defines.h", outDirName);
	TRACEMSG ("Creating %s ...\n", filePath);
	if ( (modulesDefinesFile  =  fopen(filePath, "w")) == NULL )
	{
		ERRMSG("could not open file: '%s'\n", filePath);
		exitError();
	}

	/* write into files the prefix */
	sprintf(patchBuf, "SERVER_FILE_NAMES :=") , fputs(patchBuf,serverListFile);
	sprintf(patchBuf, "CLIENT_FILE_NAMES :=") , fputs(patchBuf,clientListFile);

	return;
}


/*---------------------------------------------------------------------------*/
static void genXRPCFiles
()
/*!<
  \Description: For the current module, create server/client files with the right 
  \             function definitions. Also adds this module to modules definition file.
\*---------------------------------------------------------------------------*/
{
	TRACEMSG("genXRPCFiles: file name= %s\n", curModule); 
	
	char funcModule[MAX_FILE_NAME];
	moduleHasFunc = FALSE; /* was first function found? */
	
	/* get module name in lower case */
	char moduleNameLower[MAX_VAR_NAME];
	sprintf(moduleNameLower,curModule); 
	convertToLowerCase(moduleNameLower);
	

	/* iterate through all functions loaded into cint.  process those which belong
	   to the current module. */
	G__MethodInfo func;
	while(func.Next()) {
		
		/* get function's module name in lower-case */
		getModuleName(func.FileName(), funcModule);
		convertToLowerCase(funcModule);

		//TRACEMSG("Checking func.Name()= %s in func.FileName()= %s in %s\n", func.Name(), func.FileName(), curModule);

		/* check if this function belongs to the current module.
		   will cause a problem if one .h filename is included in another. */
		if (!strcmp(funcModule,moduleNameLower) && !isFuncCallbackDef(func.Name())) {
			
			/* first function was found for this module - initiate the RPC files */
			if (!moduleHasFunc) {
				moduleHasFunc=TRUE;
				initModuleFiles();
			}
			
			/* check function is legal */
			checkFunctionLegality(func);

			/* add this function to the generated files*/
			addFuncToFiles(func);

			TRACEMSG("\n>>>>>>>>                added Func: %s\n\n\n",func.Name());
		}
	}
	
	/* return - if no files were generated for this module (because it has no functions)*/
	if(!moduleHasFunc) {
		return;
	}

	/* generate the callback implementations */
	genCBFimplements();

	/* add module to def file */
	sprintf(patchBuf,"XRPC_DEF_MODULE(%s)\n", curModule), fputs(patchBuf, modulesDefFile);
	sprintf(patchBuf,"#define %s_module\n", curModule), fputs(patchBuf, modulesDefinesFile);


	/* close module files */
	fclose(rclientCFile);
	fclose(rserverCFile);
	fclose(funcDefFile);

	return;
}


/*---------------------------------------------------------------------------*/
static void initModuleFiles()
/*!<
  \Description: Create and initialize output files for the current module.
\*---------------------------------------------------------------------------*/
{
	char filePath[MAX_FILE_NAME];
	char description[MAX_LINE];

	/* add module's files to makefile helper list files */
	sprintf(patchBuf, " \\\n\t\tXRPC_server_%s", curModule) , fputs(patchBuf,serverListFile);
	sprintf(patchBuf, " \\\n\t\tXRPC_client_%s", curModule) , fputs(patchBuf,clientListFile);

	/*
		XRPC SERVER AND CLIENT FILES 
	*/

	/* open client C file */
	sprintf(filePath, "%s\\XRPC_client_%s.c", outDirName, curModule);
	TRACEMSG ("Creating %s ...\n", filePath);
	if ( (rclientCFile = fopen(filePath,"w")) == NULL )
	{
		ERRMSG("could not open file: '%s'\n", filePath);
		exitError();
	}

	/* open server C file */
	sprintf(filePath, "%s\\XRPC_server_%s.c", outDirName, curModule);
	TRACEMSG ("Creating %s ...\n", filePath);
	if ( (rserverCFile = fopen(filePath,"w")) == NULL )
	{
		ERRMSG("could not open file: '%s'\n", filePath);
		exitError();
	}

	/* print this module's headers */

	/* server/client files*/
	printClientFileHeader();
	printServerFileHeader();
	
	/* generate the callback definitions in server/client files*/
	genCBFDefs();
	
	/* header for functions */
	sprintf(description,"XRPC function definitions for %s",curModule);
	printSectionHeader(description,rserverCFile);
	printSectionHeader(description,rclientCFile);
	

	/*
		FUNCTIONS DEF FILE
	*/

	/* open function definitions file */
	sprintf(filePath, "%s\\XRPC_func_def_%s.h", outDirName, curModule);
	TRACEMSG ("Creating %s ...\n", filePath);
	if ( (funcDefFile = fopen(filePath, "w")) == NULL )
	{
		ERRMSG("could not open file: '%s'\n", filePath);
		exitError();
	}
	
	/* func def file header */
	sprintf(filePath, "XRPC_func_def_%s.h", curModule);
	sprintf(description, "List of the functions in module: %s  ", curModule);
	printFileHeader(funcDefFile, filePath, description, _ver_version_str);
	
	/*
		CALLBACK DEF FILE
	*/
	
	/* create the callback definitions file for this module */
	genCBFdefFile();

	return;	
}


/*---------------------------------------------------------------------------*/
static void printClientFileHeader()
/*!<
  \Description: Print the header of the client file associated with the given module.
\*---------------------------------------------------------------------------*/
{
	char description[MAX_LINE];
	char temp[MAX_LINE];
	
	/* print header comment */
	sprintf(temp,"XRPC_client_%s.c", curModule);
	sprintf(description,"XRPC client module for: %s", curModule);
	printFileHeader(rclientCFile,temp,description,_ver_version_str);
	
	
	/* add include files and initialization code */
	sprintf(temp,"INCLUDE FILES");
	printSectionHeader(temp,rclientCFile);
	sprintf(patchBuf,"#define XRPC_CLIENT\n#include \"XRPC.h\"\n#include \"XRPCgen.h\"\n#include \"XOBJECT_structs.h\"\n"), fputs(patchBuf, rclientCFile);
	sprintf(patchBuf,"\n#include \"%s.h\"\n", curModule), fputs(patchBuf, rclientCFile);
	
	sprintf(patchBuf,"\n#include <stdio.h>\n"), fputs(patchBuf, rclientCFile);
	sprintf(patchBuf,"#include <string.h>\n"), fputs(patchBuf, rclientCFile);

	
	/* add global definitions and variables */

	/*
		note: some of the definitions use the following the following trick:
		
		enum {
			#include list.h
		}
		
		where list.h is a file containing a list of MACROS which get added to the enum
	*/

	sprintf(temp,"GLOBAL DEFINITIONS AND VARIABLES");
	printSectionHeader(temp,rclientCFile);

	/* create an enum of this module's functions' ids */
	sprintf(patchBuf, "\n/* use function names list to define XRPC unique function IDs for this module */\n"), fputs(patchBuf, rclientCFile);
	sprintf(patchBuf, "typedef enum _XRPC_FUNC_ID_%s\n{\n", curModule), fputs(patchBuf, rclientCFile);
	sprintf(patchBuf, "\tXRPC_FUNC_ID_RESERVED_%s = 0, /* reserved for XRPC internal use */\n", curModule), fputs(patchBuf, rclientCFile);
	sprintf(patchBuf, "\n#ifdef XRPC_DEF_FUNC\n#undef XRPC_DEF_FUNC\n#endif /*ifdef*/\n"), fputs(patchBuf, rclientCFile);
	sprintf(patchBuf, "#define XRPC_DEF_FUNC(name)        XRPC_FUNC_ID_##name,\n"), fputs(patchBuf, rclientCFile);
	sprintf(patchBuf, "#include \"XRPC_func_def_%s.h\"\n", curModule), fputs(patchBuf, rclientCFile);
	sprintf(patchBuf, "\n\tXRPC_FUNC_ID_MAX_%s\n", curModule), fputs(patchBuf, rclientCFile);
	sprintf(patchBuf, "} XRPC_FUNC_ID_%s;\n\n", curModule), fputs(patchBuf, rclientCFile);

	/* define XRPC calls macros: note they receive the module ID as the first parameter of function calls to XRPC.h */
	sprintf(patchBuf,"#ifdef XRPC_REMOTE_CALL\n#undef XRPC_REMOTE_CALL\n#endif /*XRPC_REMOTE_CALL*/\n"), fputs(patchBuf, rclientCFile);
	sprintf(patchBuf,"#define XRPC_REMOTE_CALL(funcID, argListLen, argList, replyArgListLen, replyArgList)        XRPC_CallRemoteFunction(XRPC_MODULE_ID_%s, funcID, argListLen, argList, replyArgListLen, replyArgList)\n\n", curModule), fputs(patchBuf, rclientCFile);

	sprintf(patchBuf,"#ifdef XRPC_REMOTE_EVENT\n#undef XRPC_REMOTE_EVENT\n#endif /*XRPC_REMOTE_EVENT*/\n"), fputs(patchBuf, rclientCFile);
	sprintf(patchBuf,"#define XRPC_REMOTE_EVENT(argListLen, argList)        XRPC_SendRemoteEvent(XRPC_MODULE_ID_%s, argListLen, argList)\n", curModule), fputs(patchBuf, rclientCFile);

/*JU@NDS When we run XRPC code with XAPP we want to see some XRPC prints via XAPP debug. Therefore we added this code */	
sprintf(patchBuf, "\n/*JU@NDS To allow prints XRPC debug in client (PC side). Now implemented only debug via XAPP log tool (use flag XAPP_DEBUG during generation)\n*/"), fputs(patchBuf, rclientCFile); 
#if defined (XAPP_DEBUG)
	sprintf(patchBuf, "\n#define PC_DEBUG(x,y) XAPP_Debug(x,y) \n#define PC_DEBUG_1(x,y,z) XAPP_Debug(x,y,z) \n#define PC_DEBUG_2(x,y,z,w) XAPP_Debug(x,y,z,w)"), fputs(patchBuf, rclientCFile); 
#else
	sprintf(patchBuf, "\n#define PC_DEBUG(x,y)\n#define PC_DEBUG_1(x,y,z) \n#define PC_DEBUG_2(x,y,z,w) "), fputs(patchBuf, rclientCFile); 
#endif
	
	/* create a default single-entry client function table for server events. */
	sprintf(patchBuf, "\n\n/* declare an empty 'single entry' client function table for registering of server events function */\n"), fputs(patchBuf, rclientCFile);
	sprintf(patchBuf, "static XRPC_FUNC_TYPE	* XRPC_FunctionTable_%s_client[1] =\n{\n", curModule), fputs(patchBuf, rclientCFile);
	sprintf(patchBuf, "\tNULL, /* reserved for XRPC internal use */\n\n"), fputs(patchBuf, rclientCFile);
	sprintf(patchBuf, "};\n"), fputs(patchBuf, rclientCFile);
	
#if defined  (XRPC_MEMORY_VIOLATION_WORKAROUND)
 if (!strcmp(curModule, "x37_client")||!strcmp(curModule, "x37_gen")){
 sprintf(patchBuf, " /*JU@NDS for workaround in function XRPC_%s_client_event_notify */\n" , curModule), fputs(patchBuf, rclientCFile);
sprintf(patchBuf, "\tint how_times =0;\n\n"), fputs(patchBuf, rclientCFile);
}
#endif

	
	/* add functions header */
	sprintf(temp,"FUNCTIONS");
	printSectionHeader(temp,rclientCFile);


	/* declare coming functions*/		
	sprintf(patchBuf, "\n\n/* function declarations */\n"), fputs(patchBuf, rclientCFile);
	sprintf(patchBuf, "XRPC_STATUS XRPC_%s_client_init( void );\n", curModule), fputs(patchBuf, rclientCFile);
	sprintf(patchBuf, "XRPC_STATUS XRPC_%s_client_shut( void );\n", curModule), fputs(patchBuf, rclientCFile);
	sprintf(patchBuf, "XRPC_STATUS XRPC_%s_client_event_notify(int paramsLen_, void *params_, int *replyParamsLen_, void *replyParams_);\n\n", curModule), fputs(patchBuf, rclientCFile);
	
	/* create module XRPC client init function */
		
	sprintf(patchBuf, "\n\n/*===========================================================================*/\n"), fputs(patchBuf, rclientCFile);
  
	sprintf(patchBuf, "XRPC_STATUS XRPC_%s_client_init( void )\n{\n", curModule), fputs(patchBuf, rclientCFile);
	sprintf(patchBuf, "\tint res;\n\n"), fputs(patchBuf, rclientCFile);
	/* register the functions table for server events */
	sprintf(patchBuf, "\t/* register an empty 'single entry' client function table for setting server events handling function */\n"), fputs(patchBuf, rclientCFile);
	sprintf(patchBuf, "\tres = XRPC_RegisterInterfaceFunctions(XRPC_MODULE_ID_%s, 1, XRPC_FunctionTable_%s_client);\n", curModule, curModule), fputs(patchBuf, rclientCFile);
	sprintf(patchBuf, "\tif (res != XRPC_STATUS_OK) return res;\n\n"), fputs(patchBuf, rclientCFile);
	/* sets the function  XRPC_%s_client_event_notify to receive all callbacks */
	sprintf(patchBuf, "\t/* set the events handling function for XRPC events for this module */\n"), fputs(patchBuf, rclientCFile);
	sprintf(patchBuf, "\tres = XRPC_SetEventNotifyFunction(XRPC_MODULE_ID_%s, XRPC_%s_client_event_notify);\n", curModule, curModule), fputs(patchBuf, rclientCFile);
	sprintf(patchBuf, "\tif (res != XRPC_STATUS_OK) return res;\n\n"), fputs(patchBuf, rclientCFile);

	sprintf(patchBuf, "\treturn XRPC_STATUS_OK;\n}\n"), fputs(patchBuf, rclientCFile);
	
	/* create module XRPC client shut function */
	sprintf(patchBuf, "\nXRPC_STATUS XRPC_%s_client_shut( void )\n{\n", curModule), fputs(patchBuf, rclientCFile);
	sprintf(patchBuf, "\tint res;\n\n"), fputs(patchBuf, rclientCFile);
	/*unregister the functions table */
	sprintf(patchBuf, "\tres = XRPC_UnregisterInterfaceFunctions(XRPC_MODULE_ID_%s);\n", curModule), fputs(patchBuf, rclientCFile);
	sprintf(patchBuf, "\tif (res != XRPC_STATUS_OK) return res;\n"), fputs(patchBuf, rclientCFile);
	sprintf(patchBuf, "\n\treturn XRPC_STATUS_OK;\n}\n\n\n"), fputs(patchBuf, rclientCFile);

	return;	
}


/*---------------------------------------------------------------------------*/
static void printServerFileHeader()
/*!<
  \Description: Print the header of the server file associated with the current module.
\*---------------------------------------------------------------------------*/
{	
	char description[MAX_LINE];
	char temp[MAX_LINE];
	
	/* print header comment */
	sprintf(temp,"XRPC_server_%s.c", curModule);
	sprintf(description,"XRPC server module for: %s", curModule);
	printFileHeader(rserverCFile,temp,description,_ver_version_str);
	
	/* add include files and initialization code */
	sprintf(temp,"INCLUDE FILES");
	printSectionHeader(temp,rserverCFile);

	sprintf(patchBuf,"#define XRPC_SERVER\n#include \"XRPC.h\"\n#include \"XRPCgen.h\"\n#include \"XOBJECT_structs.h\"\n"), fputs(patchBuf, rserverCFile);
	sprintf(patchBuf,"\n#include \"%s.h\"\n\n", curModule), fputs(patchBuf, rserverCFile);
	
	
	sprintf(patchBuf,"#include <stdio.h>\n"), fputs(patchBuf, rserverCFile);
	sprintf(patchBuf,"#include <string.h>\n"), fputs(patchBuf, rserverCFile);
	sprintf(patchBuf,"#include \"xmalloc.h\"\n"), fputs(patchBuf, rserverCFile); /* for memory allocation on IRD */

	/* add global definitions and variables */

	/*
		note: some of the definitions use the following the following trick:
		
		enum {
			#include list.h
		}
		
		where list.h is a file containing a list of MACROS which get added to the enum
	*/

	sprintf(temp,"GLOBAL DEFINITIONS AND VARIABLES");
	printSectionHeader(temp,rserverCFile);

	/* create an enum of this module's functions' ids */
	sprintf(patchBuf, "\n/* use function names list to define XRPC unique function IDs for this module */\n"), fputs(patchBuf, rserverCFile);
	sprintf(patchBuf, "typedef enum _XRPC_FUNC_ID_%s\n{\n", curModule), fputs(patchBuf, rserverCFile);
	sprintf(patchBuf, "\tXRPC_FUNC_ID_RESERVED_%s = 0, /* reserved for XRPC internal use */\n", curModule), fputs(patchBuf, rserverCFile);
	sprintf(patchBuf, "\n#ifdef XRPC_DEF_FUNC\n#undef XRPC_DEF_FUNC\n#endif /*ifdef*/\n"), fputs(patchBuf, rserverCFile);
	sprintf(patchBuf, "#define XRPC_DEF_FUNC(name)        XRPC_FUNC_ID_##name,\n"), fputs(patchBuf, rserverCFile);
	sprintf(patchBuf, "#include \"XRPC_func_def_%s.h\"\n", curModule), fputs(patchBuf, rserverCFile);
	sprintf(patchBuf, "\n\tXRPC_FUNC_ID_MAX_%s\n", curModule), fputs(patchBuf, rserverCFile);
	sprintf(patchBuf, "} XRPC_FUNC_ID_%s;\n\n", curModule), fputs(patchBuf, rserverCFile);

	/* a macro which adds module id as first parameter in XRPC calls */
	sprintf(patchBuf,"#ifdef XRPC_REMOTE_CALL\n#undef XRPC_REMOTE_CALL\n#endif /*XRPC_REMOTE_CALL*/\n"), fputs(patchBuf, rserverCFile);
	sprintf(patchBuf,"#define XRPC_REMOTE_CALL(funcID, argListLen, argList, replyArgListLen, replyArgList)        XRPC_CallRemoteFunction(XRPC_MODULE_ID_%s, funcID, argListLen, argList, replyArgListLen, replyArgList)\n\n", curModule), fputs(patchBuf, rserverCFile);
	
	sprintf(patchBuf,"#ifdef XRPC_REMOTE_EVENT\n#undef XRPC_REMOTE_EVENT\n#endif /*XRPC_REMOTE_EVENT*/\n"), fputs(patchBuf, rserverCFile);
	sprintf(patchBuf,"#define XRPC_REMOTE_EVENT(argListLen, argList)        XRPC_SendRemoteEvent(XRPC_MODULE_ID_%s, argListLen, argList)\n", curModule), fputs(patchBuf, rserverCFile);

	
	/* create server remote functions declarations for function table */		
	sprintf(patchBuf, "\n\n/* use function names list to define XRPC function prototypes for this module */\n"), fputs(patchBuf, rserverCFile);
	sprintf(patchBuf, "#ifdef XRPC_DEF_FUNC\n#undef XRPC_DEF_FUNC\n#endif /*ifdef*/\n"), fputs(patchBuf, rserverCFile);
	sprintf(patchBuf, "#define XRPC_DEF_FUNC(name)        XRPC_FUNC_TYPE        XRPC_##name;\n"), fputs(patchBuf, rserverCFile);
	sprintf(patchBuf, "#include \"XRPC_func_def_%s.h\"\n", curModule), fputs(patchBuf, rserverCFile);

	/* create server remote functions table for this module */
	sprintf(patchBuf, "\n\n/* use function names list to declare XRPC function pointers table for this module */\n"), fputs(patchBuf, rserverCFile);
	sprintf(patchBuf, "static XRPC_FUNC_TYPE	* XRPC_FunctionTable_%s_server[XRPC_FUNC_ID_MAX_%s] =\n{\n", curModule, curModule), fputs(patchBuf, rserverCFile);
	sprintf(patchBuf, "\tNULL, /* reserved for XRPC internal use */\n\n"), fputs(patchBuf, rserverCFile);
	sprintf(patchBuf, "#ifdef XRPC_DEF_FUNC\n#undef XRPC_DEF_FUNC\n#endif /*ifdef*/\n"), fputs(patchBuf, rserverCFile);
	sprintf(patchBuf, "#define XRPC_DEF_FUNC(name)        XRPC_##name,\n"), fputs(patchBuf, rserverCFile);
	sprintf(patchBuf, "#include \"XRPC_func_def_%s.h\"\n\n", curModule), fputs(patchBuf, rserverCFile);
	sprintf(patchBuf, "};\n"), fputs(patchBuf, rserverCFile);
	
	
	/* add functions header */
	sprintf(temp,"FUNCTIONS");
	printSectionHeader(temp,rserverCFile);


		
	sprintf(patchBuf, "\n\n/* function declarations */\n"), fputs(patchBuf, rserverCFile);
	sprintf(patchBuf, "XRPC_STATUS XRPC_%s_server_init( void );\n", curModule), fputs(patchBuf, rserverCFile);
	sprintf(patchBuf, "XRPC_STATUS XRPC_%s_server_shut( void );\n", curModule), fputs(patchBuf, rserverCFile);
	sprintf(patchBuf, "XRPC_STATUS XRPC_%s_server_event_notify(int paramsLen_, void *params_, int *replyParamsLen_, void *replyParams_);\n\n", curModule), fputs(patchBuf, rserverCFile);
	
	/* create module XRPC server init/shut functions */
		
	sprintf(patchBuf, "\n\n/*===========================================================================*/\n"), fputs(patchBuf, rserverCFile);
   
	sprintf(patchBuf, "XRPC_STATUS XRPC_%s_server_init( void )\n{\n", curModule), fputs(patchBuf, rserverCFile);
	sprintf(patchBuf, "\tint res;\n\n"), fputs(patchBuf, rserverCFile);

	sprintf(patchBuf, "\t/* register the server functions table for this module id in XRPC */\n"), fputs(patchBuf, rserverCFile);
	sprintf(patchBuf, "\tres = XRPC_RegisterInterfaceFunctions(XRPC_MODULE_ID_%s, XRPC_FUNC_ID_MAX_%s, XRPC_FunctionTable_%s_server);\n",
	curModule, curModule, curModule), fputs(patchBuf, rserverCFile);
	sprintf(patchBuf, "\tif (res != XRPC_STATUS_OK) return res;\n\n"), fputs(patchBuf, rserverCFile);

	sprintf(patchBuf, "\t/* set the events handling function for XRPC events for this module */\n"), fputs(patchBuf, rserverCFile);
	sprintf(patchBuf, "\tres = XRPC_SetEventNotifyFunction(XRPC_MODULE_ID_%s, XRPC_%s_server_event_notify);\n",
	curModule, curModule), fputs(patchBuf, rserverCFile);
	sprintf(patchBuf, "\tif (res != XRPC_STATUS_OK) return res;\n\n"), fputs(patchBuf, rserverCFile);

	sprintf(patchBuf, "\n\treturn XRPC_STATUS_OK;\n}\n"), fputs(patchBuf, rserverCFile);

	sprintf(patchBuf, "\nXRPC_STATUS XRPC_%s_server_shut( void )\n{\n", curModule), fputs(patchBuf, rserverCFile);
	sprintf(patchBuf, "\tint res;\n\n"), fputs(patchBuf, rserverCFile);
	sprintf(patchBuf, "\tres = XRPC_UnregisterInterfaceFunctions(XRPC_MODULE_ID_%s);\n", curModule), fputs(patchBuf, rserverCFile);
	sprintf(patchBuf, "\tif (res != XRPC_STATUS_OK) return res;\n"), fputs(patchBuf, rserverCFile);
	sprintf(patchBuf, "\n\treturn XRPC_STATUS_OK;\n}\n\n\n"), fputs(patchBuf, rserverCFile);
	
	return;		
}


/*---------------------------------------------------------------------------*/
static void addFuncToFiles
(
 G__MethodInfo& func /* struct with information about the function */
 )
/*!<
  \Description: Adds the given function to the server, client and functions def files.
\*---------------------------------------------------------------------------*/
{
	TRACEMSG("addFuncToFiles: func.Name()= %s\n",func.Name());
	char paramString[MAX_PARAM_LEN];
	char oHeader[MAX_TYPE_NAME + MAX_VAR_NAME + 1];
	
	/* print header to server and client source files */

	/* generate server function header */
	sprintf(patchBuf, "/*===========================================================================*/\n"), fputs(patchBuf, rserverCFile);

//JU@NDS in XTV 6 we have new function XRCM_RegisterResolver with variable "params"
	 #if defined XAPP_PROJECT_XTV6	  	
	sprintf(patchBuf,"XRPC_STATUS XRPC_%s(int paramsLen, void *parameters, int *replyParamsLen, void *replyParams)\n{\n",func.Name()), fputs(patchBuf, rserverCFile);
       #else
    sprintf(patchBuf,"XRPC_STATUS XRPC_%s(int paramsLen, void *params, int *replyParamsLen, void *replyParams)\n{\n",func.Name()), fputs(patchBuf, rserverCFile);
	 #endif  

	/* generate client function header */
	sprintf(patchBuf, "/*===========================================================================*/\n"), fputs(patchBuf, rclientCFile);
	sprintf(patchBuf,"%s %s(",func.Type()->Name(),func.Name()), fputs(patchBuf, rclientCFile); /* return value followed by name*/
	writeParamList(func, rclientCFile, TRUE);
	sprintf(patchBuf,") {\n\n",oHeader,paramString), fputs(patchBuf, rclientCFile);
	

	/* generate body of function in both files */
	genFunc(func);
	
	/* close function parentheses in both files*/
	sprintf(patchBuf,"}\n\n\n"), fputs(patchBuf, rclientCFile);
	sprintf(patchBuf,"}\n\n\n"), fputs(patchBuf, rserverCFile);

	
	/* add to func def file */
	sprintf(patchBuf,"XRPC_DEF_FUNC(%s)\n",func.Name()), fputs(patchBuf, funcDefFile);
	
	return;	
}


/*---------------------------------------------------------------------------*/
static void genFunc
(
 G__MethodInfo& func /* struct containing function information */
 )
/*!<
  \Description: Generate the two RPC wrapper functions for the given function, 
  \             (a wrapper for each side: client and server)
\*---------------------------------------------------------------------------*/
{
	/*we simultaneously generate the RPC function for both server and client side.*/

	/* declare variables */
	genVarsDecl(func);
	
	/* client: serialize IN parameters. server: deserialize IN parameters */
	genParamsArray(func,rserverCFile,rclientCFile);		
	
	/* server: allocate memory for an OUT argument with parameter as size */
	genServerOutParamsAllocation(func,rserverCFile);

	/* client: call remote function.    server: call actual function */
	genCallToFunc(func);         
	
	/* server: serialize OUT parameters. client: deserialize OUT parameters */
	genReturnParams(func,rserverCFile,rclientCFile);       
	
	/* server: free memory allocated by calloc and deserialize calls*/
	genFreeMemory(func,rserverCFile);
	
	/* server: serialize return value. client: deserialize return value */
	genReturnValue(func,rserverCFile,rclientCFile);
	
	return;	
}


/*---------------------------------------------------------------------------*/
static void genVarsDecl
(
 G__MethodInfo& func /* function info struct */
 )
/*!<
  \Description: Generate variables declarations for this generated function.
\*---------------------------------------------------------------------------*/
{
	char typeName[MAX_TYPE_NAME];
	sprintf(typeName,func.Type()->Name());

	/* 
		declare general variables:
		these are the variables needed to call the various XRPC.h functions and XOBJECT functions.  
	*/
	
	/* CLIENT side */
	
	/* function info for XDEBUG */
	sprintf(patchBuf, "\tXDEBUG_DEFINE_FUNC_INFO(\"%s\");\n\n",func.Name()), fputs(patchBuf, rclientCFile);

	/*variables*/
	sprintf(patchBuf, "\t/*declare general variables*/\n"), fputs(patchBuf, rclientCFile);
	/* transport buffer  -- declare buffer here, initialize later with XRPC_GetMessageBuffer()*/
	sprintf(patchBuf, "\tchar *funArgs;\n"), fputs(patchBuf, rclientCFile); 
	/* return status of remote call */
	sprintf(patchBuf, "\tXRPC_STATUS res_;\n"), fputs(patchBuf, rclientCFile); 
	/* offset within buffer */
	sprintf(patchBuf, "\tlong offset_ = 0;\n"), fputs(patchBuf, rclientCFile);  
	/* to get offset within buffer after function call*/
	sprintf(patchBuf, "\tlong replyArgsLen;\n"), fputs(patchBuf, rclientCFile); 
	/* if one of the params is a callback, we will assign it an ID in this variable */
	if (isFuncRegisterCallback(func)) {
		sprintf(patchBuf, "\tint cb_client_id = -1;\n"), fputs(patchBuf, rclientCFile); 
	}	
	/* return status of XOBJECT calls */
	sprintf(patchBuf, "\tXOBJECT_STATUS xobject_status = XOBJECT_OK;\n\n"), fputs(patchBuf, rclientCFile);
	
	
	
	/* SERVER side (see comments above for more info)*/
	
	/* function info for XDEBUG */
	sprintf(patchBuf, "\tXDEBUG_DEFINE_FUNC_INFO(\"XRPC_%s\");\n\n",func.Name()), fputs(patchBuf, rserverCFile);

	/* variables */	
	sprintf(patchBuf, "\t/*declare general variables*/\n"), fputs(patchBuf, rserverCFile);
	/* declare a buffer only if function has arguments or return value to serialize */
	if ((func.NArg()>0) || strcmp(func.Type()->Name(),"void") ) {
		
	//JU@NDS in XTV 6 we have new function XRCM_RegisterResolver with variable "params"
	 #if defined XAPP_PROJECT_XTV6	
		sprintf(patchBuf, "\tchar *funArgs = (char *) parameters;\n"), fputs(patchBuf, rserverCFile);
	 #else
		sprintf(patchBuf, "\tchar *funArgs = (char *) params;\n"), fputs(patchBuf, rserverCFile);
	 #endif
	}
	/* transport buffer for returning values (this points to the same buffer used for input) 
		declare only if function has a return value or out-parameter.
	*/
	if (isCallbackSynchronous(func)) { /* check if func has return value or out-param */
		sprintf(patchBuf, "\tchar *replyArgs = (char *) replyParams;\n"), fputs(patchBuf, rserverCFile);
	}
	sprintf(patchBuf, "\tlong offset_ = 0;\n"), fputs(patchBuf, rserverCFile);
	/* 
		allocSize
		size variable - in case we need to make dynamic memory allocations 
		We still don't know if we need this variable so we save the position and
		put in a placeholder instead -- see activateAllocSize().
	*/
	allocSizePlaceholder=ftell(rserverCFile);
	sprintf(patchBuf, "\t/*  placeholder  */\n"), fputs(patchBuf, rserverCFile);
	/* 
		cb_client_id
		if one of the params is a callback, we will assign it an ID in this variable 
	*/
	if (isFuncRegisterCallback(func)) {
		sprintf(patchBuf, "\tint cb_client_id = -1;\n"), fputs(patchBuf, rserverCFile);
	}
	sprintf(patchBuf, "\tXOBJECT_STATUS xobject_status = XOBJECT_OK;\n\n"), fputs(patchBuf, rserverCFile);


	/* declare return value parameter */

	if (strcmp(func.Type()->Name(),"void")) /* if func returns not void */
	{
		sprintf(patchBuf, "\t/* function return value */\n"), fputs(patchBuf, rserverCFile);
		sprintf(patchBuf, "\t/* function return value */\n"), fputs(patchBuf, rclientCFile);
		


		/* 
			check if return value is a non-void pointer, if so allocate memory. 
			note: we strongly discourage pointers as return values, in fact we offically don't allow them,
				  since they force us to make a calloc call.  Also note that the default allocation size is 1,
				  as the user cannot specify a different size as he may with parameter pointers .
		*/
		if ((countStars(typeName) > 0) && !isTypeVoidPointer(typeName)) {/* type ends with '*' */
			
			sprintf(patchBuf,"\t%s remoteRes = (%s)calloc(1, sizeof(%s));\n\n",func.Type()->Name(),func.Type()->Name(),typeName), fputs(patchBuf, rclientCFile);
			sprintf(patchBuf,"\t%s remoteRes;\n\n",typeName), fputs(patchBuf, rserverCFile);
		

		}

		/* regular case of a return value*/
		else {
			sprintf(patchBuf,"\t%s remoteRes;\n\n",func.Type()->Name()), fputs(patchBuf, rclientCFile);
			sprintf(patchBuf,"\t%s remoteRes;\n\n",func.Type()->Name()), fputs(patchBuf, rserverCFile);
		}
	}

	/* in server file - we need to deserialize the parameters from the buffer and
	   therefore must declare them. (the client side, of course already receives them as it's params)*/
	genParamsDecl(func, rserverCFile);

	/* Client: initialize buffer */
	sprintf(patchBuf, "\t/* initialize call buffer */\n"), fputs(patchBuf, rclientCFile);
	sprintf(patchBuf, "\tXRPC_GetMessageBuffer(&funArgs);\n\n"), fputs(patchBuf, rclientCFile);
	
	return;
}


/*---------------------------------------------------------------------------*/
static void genParamsArray
(
 G__MethodInfo& func, /* Info about the function */
 FILE *serverFile, /* server file */
 FILE *clientFile  /* client file */
 )
/*!<
  \Description: Generate the code which 'unpacks' (i.e. deserializes) the arguments
                from the buffer in server.  And which packs (i.e. serializes) the
				arguments in client.  (in anticipation of function call)
\*---------------------------------------------------------------------------*/
{
    G__MethodArgInfo arg(func);
	char typeName[MAX_TYPE_NAME];
	
	/* Begin handling parameters */
	sprintf(patchBuf, "\t/* deserialize function parameters */\n"), fputs(patchBuf, serverFile);
	sprintf(patchBuf, "\t/* serialize function parameters */\n"), fputs(patchBuf, clientFile);
	
	/*handle each argument in turn: */
	while (arg.Next()) {
		
		sprintf(typeName,arg.Type()->Name());
		handleArg(arg.Name(),typeName,AT_START,func,serverFile,clientFile);
    }
	sprintf(patchBuf, "\n\n"), fputs(patchBuf, serverFile);
	sprintf(patchBuf, "\n\n"), fputs(patchBuf, clientFile);
	
	return;
}

	
/*---------------------------------------------------------------------------*/
static void genServerOutParamsAllocation
(
 G__MethodInfo& func, /* function info */
 FILE *serverFile /* server file */
 ) 
/*!<
  \Description: Generate code which allocates memory for OUT parameters whose
  \             size is denoted by another parameter, in the server file before
  \             calling function.
\*---------------------------------------------------------------------------*/	
{

	/*
		Explanation: 
		
		We are looking for a special case: OUT parameter with SIZEPARAM.
		Before making the function call, the server needs to allocate the memory, so that the function 
		will have a place to write the result.
		
		Note: OUT with SIZECONST - the pointer was already declared as an array with enough size.
		Note: OUT with SIZENULL  - we have a problem! We need to allocate but don't know how much!
		Note: "IN OUT" parameters don't require allocation here because they are allocated upon deserialize
	*/

	char sizeParam[MAX_VAR_NAME]; /* name of parameter denoting size of this argument */
	char castName[MAX_TYPE_NAME]; /*type of argument*/
	char typeName[MAX_TYPE_NAME];

	G__MethodArgInfo arg(func);
	int wroteAllocation=FALSE;
	while (arg.Next()) {
		
		sprintf(typeName, arg.Type()->Name());

		/* check for our special case.  If found - allocate memory. */
		if(isArgSizeVarName(arg.Name()) && !isArgDirectionIN(arg.Name())) {
			
			if(!wroteAllocation) {
				wroteAllocation=TRUE;
				sprintf(patchBuf, "\t/* allocate OUT parameter with param-size */\n"), fputs(patchBuf, serverFile);
			}
			
			int isPointer = (typeName[strlen(typeName)-1] == '*');

			/* Get parameters type (if param is not )*/
			if (!isPointer) { /* non-pointer treated as a pointer, revert to base type */
				G__TypeInfo ti(typeName);
				sprintf(castName, ti.TrueName());

			}
			else { /* regular case (pointer) */
				sprintf(castName, typeName);	
			}


			replaceStr(castName,"*", "");
			removeConst(castName);

			/*get size parameter's name */
			getArgSizeStr(arg.Name(),sizeParam);
			
			/*make allocation*/
			sprintf(patchBuf,"\t%s = (%s*) calloc(%s, sizeof(%s));\n",getArgName(arg.Name()) ,castName , sizeParam, castName), fputs(patchBuf, serverFile);
			
		}
		/* 
			Note: we have already checked for problem case: SIZENULL with OUT - and no additional SIZECONST provided 
			in checkFunctionLegality
		*/
		
    }

	if(wroteAllocation) {
		sprintf(patchBuf, "\n\n"), fputs(patchBuf, serverFile);
	}

	return;
}


/*---------------------------------------------------------------------------*/
static void genCallToFunc
(
 G__MethodInfo& func /* info about the function */
 )
/*!<
  \Description: Within generated function, creates the call to "other" function:
  \             Client - makes remote call to Server.  Server calls actual function.
\*---------------------------------------------------------------------------*/
{
	G__MethodArgInfo arg(func);
	int wroteFirst = FALSE; /*has first argument been printed?*/
	char sizeStr[MAX_VAR_NAME];

	/*  does function have a return value */
	int isVoid = ! strcmp(func.Type()->Name(), "void");
 
	
	sprintf(patchBuf, "\t/*call remote function*/\n"), fputs(patchBuf, rclientCFile);
	
	
	/* CLIENT ---  make remote call. Note we print to log before and after call */
	sprintf(patchBuf,"\n\tXDEBUG_TRACE1_1(\"client calling function: %s, args len= %%d\\r\\n\", offset_);\n", func.Name()), fputs (patchBuf, rclientCFile);	
	sprintf(patchBuf,"\n\tres_ = XRPC_REMOTE_CALL(XRPC_FUNC_ID_%s, (int)offset_, funArgs, (int*)&replyArgsLen, funArgs);\n", func.Name()), fputs(patchBuf, rclientCFile);
	sprintf(patchBuf,"\n\tXDEBUG_TRACE1_2(\"client after calling function: %s, res_= %%d, replyArgsLen= %%d\\r\\n\", res_, replyArgsLen);\n", func.Name()), fputs (patchBuf, rclientCFile);
	sprintf(patchBuf,"\n\tif (res_ != XRPC_STATUS_OK) return %s;\n", isVoid ? "" : "res_"), fputs(patchBuf, rclientCFile);


	
	/* SERVER -- call function itself. Note we print to log before and after call */ 
	
	sprintf(patchBuf, "\t/*call the function itself*/\n"), fputs(patchBuf, rserverCFile);
	
	sprintf(patchBuf,"\n\tXDEBUG_TRACE1_0(\"server calling function: %s\\r\\n\");\n\n", func.Name()), fputs (patchBuf, rserverCFile);
	
	
	/* write return value (if function has one) */
	sprintf(patchBuf,"\t"), fputs(patchBuf, rserverCFile);
	if (! isVoid) {
		sprintf(patchBuf,"remoteRes = "), fputs(patchBuf, rserverCFile);
	}

	/*write function name*/
	sprintf(patchBuf,"%s(",func.Name()), fputs(patchBuf, rserverCFile);
	
	/* write the parameter names*/
	writeParamList(func,rserverCFile,FALSE);

	/*close parentheses after param list*/
    sprintf(patchBuf,");\n"), fputs(patchBuf, rserverCFile);
	
	/*print log */
	if (!isVoid) { /* if function returns a value we print to the log the "remoteRes" */
		sprintf(patchBuf,"\n\tXDEBUG_TRACE1_1(\"server after calling function: %s, remoteRes= 0x%%x\\r\\n\", remoteRes);\n", func.Name()), fputs (patchBuf, rserverCFile);
	}
	else {
		sprintf(patchBuf,"\n\tXDEBUG_TRACE1_0(\"server after calling function: %s\\r\\n\");\n", func.Name()), fputs (patchBuf, rserverCFile);
	}

	return;
}


/*---------------------------------------------------------------------------*/
static void genReturnParams
(
 G__MethodInfo& func, /* Information about the function */
 FILE *serverFile, /* server file */
 FILE *clientFile  /* client file */
 )
/*!<
  \Description: Generate code handling the return parameters of the function
                after the call to the function was made.
				(This is the evil twin function of genParamsArray.)
\*---------------------------------------------------------------------------*/
{
	G__MethodArgInfo	arg(func);
	char typeName[MAX_TYPE_NAME];
	/*sprintf(patchBuf,"\n\tfunArgs = (char *) replyParams;\n"), fputs(patchBuf, rserverCFile);*/

	/* we reset offset to 0, so we begin writing from beginning of buffer */
	sprintf(patchBuf,"\toffset_ = 0;\n\n"), fputs(patchBuf, clientFile);
	sprintf(patchBuf,"\toffset_ = 0;\n\n"), fputs(patchBuf, serverFile);
	
	sprintf(patchBuf, "\t/* serialize return parameters on buffer */\n"), fputs(patchBuf, serverFile);
	sprintf(patchBuf, "\t/* deserialize return parameters from buffer */\n"), fputs(patchBuf, clientFile);
	
	/* go over all arguments */
	while (arg.Next()) {
		sprintf(typeName,arg.Type()->Name());
		handleArg(arg.Name(),typeName,AT_END,func,serverFile,clientFile);
	}

	return;
}


/*---------------------------------------------------------------------------*/
static void genFreeMemory
(
 G__MethodInfo& func, /* info about function */
 FILE *serverFile  /* server file */
 )
/*!<
  \Description: Generate the code which frees the memory allocated in the current generated function.
\*---------------------------------------------------------------------------*/
{
    TRACEMSG("genFreeMemory: function=%s\n",func.Name());

	/* 

		Notice there are 2 kinds of free operations:
		
		(1)XOBJECT_free - For non primitives (including structs and pointers.)
                       This recursively frees all the "sons" of the given type.

		(2)free (standard library) - for all pointers allocated by malloc/calloc.
		
		Notice that a pointer to a non-primitive will need both kinds of free.
		
		what needs to be freed?

		In the server file: Anything that was deserialized: IN params
		                    Other callocs: out params with param-size.
		
		In client file: It seems we need to free nothing, because data must return to user.
		                (The problem is the client side allocates memory upon commiting "deserialize".)
		
	*/
	
	
	G__MethodArgInfo arg(func);
	
	/*print new line*/
	sprintf(patchBuf,"\n\n"),fputs(patchBuf, serverFile);

	/* iterate through all arguments and free them where needed */
	sprintf(patchBuf, "\t/*free memory allocated by deserialize calls, or calloc calls*/\n"), fputs(patchBuf, serverFile);
	while (arg.Next()) {
		
		/* get name and size of argument*/
		char *argName = getArgName(arg.Name()); /* name of current argument*/
		char *varName = arg.Name(); /* full name of current argument*/
		char sizeVarName[MAX_VAR_NAME]; /*string for size of current argument*/
		getArgSizeStr(arg.Name(),sizeVarName);
		

		/* get type of argument */
		char typeName[MAX_TYPE_NAME]; /*type of current argument - as it appears in function call*/
		char castName[MAX_TYPE_NAME]; /*type of current argument - as it appears when casting to the type*/
		char typeTrueName[MAX_TYPE_NAME]; /* parent type of the argument's type */
		sprintf(typeName,arg.Type()->Name());
		G__TypeInfo typeInfo(typeName);
		long property = typeInfo.Property();
		sprintf(typeTrueName,typeInfo.TrueName());
		
		
		/* cleaning the type name - remove 'const'*/
		removeConst(typeName);


		/* case of a callback parameter, no need to free anything. same applies for void pointers */
		if(isArgCallback(varName) || isTypeVoidPointer(typeName)) {
			continue;
		}
		

		/* check if pointer */
		int isPointer = (countStars(typeName) > 0);   /* member is a pointer */;
		int isP2P = (countStars(typeName) == 2);
		
		/*  
			detect and handle special case of a non-pointer which was treated as a pointer (see handleArg())
			in this case, we set it's type name as it's original parent type (which IS a pointer) 
		*/
		if (!isPointer && argHasComment(varName,"") && (property&G__BIT_ISPOINTER)) {
			isPointer = TRUE;
			sprintf(typeName,typeTrueName); /* set type as parent type */
				
		}

		/*resume cleaning typeName*/
		replaceStr(typeName,"*","");
		replaceStr(typeName,"::","_");
		
		sprintf(castName, typeName); /* set castName*/
		
		removeWhiteSpace(typeName);
		
		
		int isBasic = isBasicType(typeName);

		
		/* case of pointer*/
		if (isPointer) {
			
			/*in params are freed in server file*/
			if (isArgDirectionIN(varName)) {
				
				/* non-primitives: need to call XOBJECT free
				    note: we do not call XOBJECT free for a handle or pointer-to-pointer 
				          (which must also be handle) because they were not serialized recursively. */
				if(!(isBasic || isArgHandle(varName) || isP2P)) { 
					
					if (isArgSizeNullTerminated(varName)) {			
						sprintf(patchBuf,"\tXOBJECT_free_%s(XOBJECT_NULLTERM_ARRAY,(%s*)%s);\n",typeName,castName,argName), fputs(patchBuf, serverFile);			
					}
					else if (isArgSizeConstant(varName)) {
						
						sprintf(patchBuf,"\tXOBJECT_free_%s(%s,(%s*)%s);\n",typeName,sizeVarName,castName,argName), fputs(patchBuf, serverFile);
					}

					else if (isArgSizeVarName(varName)) {
					
						sprintf(patchBuf,"\tXOBJECT_free_%s((long)%s,(%s*)%s);\n",typeName,sizeVarName,castName,argName), fputs(patchBuf, serverFile);
					}
				
				}

				/* after freeing the 'sons' of the pointer, now free pointer itself
				   Note this only happens when argument size is dynamic 
					(otherwise it was allocated on stack */
				if( isArgSizeVarName(varName) || 
					(isArgSizeNullTerminated(varName) && !isArgSizeConstant(varName))  ){
					sprintf(patchBuf,"\tfree(%s);\n",argName), fputs(patchBuf, serverFile);
				}
			}
			else if (isArgSizeVarName(varName)) { /* out parameter with param-size*/

				sprintf(patchBuf,"\tfree(%s);\n",argName), fputs(patchBuf, serverFile);

			}
		}
		else { /*case of non-pointers (structs or primitives)*/
			
			if ( (!isBasic) && (isArgDirectionIN(varName)) ) {
				sprintf(patchBuf,"\tXOBJECT_free_%s(1,&%s);\n",typeName,argName), fputs(patchBuf, serverFile);		
			}	
		}

    }
	/* a little whitespace nevers hurts */
	sprintf(patchBuf,"\n\n"),fputs(patchBuf, serverFile);

	return;
}


/*---------------------------------------------------------------------------*/
static void genReturnValue
(
 G__MethodInfo& func, /* Information about the function */
 FILE *serverFile, /* server file */
 FILE *clientFile  /* client file */
 )
/*!<
  \Description: Generate code handling the return value of the function.
\*---------------------------------------------------------------------------*/
{
	
	/*
		Explanation:

		SERVER - Needs to serialize actual return value if it exists.
				 Returns proper XRPC_STATUS.
		CLIENT - Needs to deserialize actual return value and return it.  
				 If something went wrong - returns XRPC status (this may cause type mismatches!)
				 If function has no return value - simply return.
	*/
	
	/* get function's return type*/
	char typeName[MAX_TYPE_NAME];
	sprintf(typeName,func.Type()->Name());
	
	/* checking if function is an asynchronous callback (in which case we do not handle the return value)*/
	int isAsyncCBF = (isFuncCallbackDef(func.Name()) && !isCallbackSynchronous(func));
	
	/* case of non-void function. handle function's return value */
	if (strcmp(typeName,"void")) { 
		
		/*
		in server: serialize result on buffer
		in client: deserialize result from buffer.

		remote result is currently handled as any "out" argument.
		
		special case: remoteRes is a pointer.
		   in this version of the generator we do not allow the user to define the result pointer's size with comments.
		   notice by default we specify it's size as 1

		Note: we do not handle return values of asynchronous callbacks
		*/
		if (!isAsyncCBF) {
			sprintf(patchBuf, "\n\n\t/* serialize return value on buffer */\n"), fputs(patchBuf, serverFile);
			sprintf(patchBuf, "\n\n\t/* deserialize return value from buffer */\n"), fputs(patchBuf, clientFile);
			handleArg("^OUT^SIZECONST_1^^remoteRes",typeName,AT_END,func,serverFile,clientFile);
		}
		
		/* client - at this point we check that nothing went wrong along the way with the serializing. */
		sprintf(patchBuf,"\n\tif(xobject_status!=XOBJECT_OK){\n\t\treturn XRPC_STATUS_ERROR;\n\t}\n"), fputs(patchBuf, clientFile);
		
		/* client - free the call-buffer */
		sprintf(patchBuf,"\t/* free the call buffer */\n"), fputs(patchBuf, clientFile);
		sprintf(patchBuf,"\tXRPC_ReleaseMessageBuffer(funArgs);\n\n"), fputs(patchBuf, clientFile);

		/* things are OK so far - return the value */
		sprintf(patchBuf,"\treturn remoteRes;\n"), fputs(patchBuf, clientFile);
	} 
	/* function returns nothing - the client side may return. */
	else {
		
		/* client - free the call-buffer */
		sprintf(patchBuf,"\t/* free the call buffer */\n"), fputs(patchBuf, clientFile);
		sprintf(patchBuf,"\tXRPC_ReleaseMessageBuffer(funArgs);\n\n"), fputs(patchBuf, clientFile);
		
		/* return */
		sprintf(patchBuf,"\treturn;\n"), fputs(patchBuf, clientFile);
	}


	/* SERVER - return the proper XRPC status */
	
	/* set the offset out parameter to the return buffer's length (note 2 possibilities) */
	if(!isFuncCallbackDef(func.Name())) { /* next line irrelevant for a callback processing function */
		sprintf(patchBuf,"\n\t*replyParamsLen = (int)offset_;\n"), fputs(patchBuf, serverFile); /* set length of args on buffer*/
	}
	else { /* this line is relevant only in callback processing function*/
		sprintf(patchBuf,"\n\t *offset_p = offset_;\n"), fputs(patchBuf, serverFile); /* set offset pointer to content of offset */
	}
	
	/* server - at this point we check that nothing went wrong along the way with the serializing. */
	sprintf(patchBuf,"\n\tif(xobject_status!=XOBJECT_OK){\n\t\treturn XRPC_STATUS_ERROR;\n\t}\n"), fputs(patchBuf, serverFile);
	
	/* no problems detected - return OK status */
	sprintf(patchBuf,"\treturn XRPC_STATUS_OK;\n"), fputs(patchBuf, serverFile);

	return;
}


/*---------------------------------------------------------------------------*/
static void genParamsDecl
(
 G__MethodInfo& func, /* function info struct */
 FILE *serverFile /* server file */
 )
/*!<
  \Description: Generate function parameters declarations in beginning of
  \             function, to the output file.
\*---------------------------------------------------------------------------*/
{	
	sprintf(patchBuf, "\t/* declare function parameters */\n"), fputs(patchBuf, serverFile);
	
	G__MethodArgInfo arg(func); /* info about the function argument*/
	char typeName[MAX_TYPE_NAME];
	char typeTrueName[MAX_TYPE_NAME];
	
	while(arg.Next())
	{	

		int property = arg.Property();
		sprintf(typeName, arg.Type()->Name()); /* type of the argument */
		

		TRACEMSG("genParamsDecl: adding varName= %s, typeName= %s\n", arg.Name(),typeName);	

		/* remove const from type name */
        removeConst(typeName);
		
		int isPointer = (countStars(typeName) > 0);   /* member is a pointer */
		int isP2P = (countStars(typeName) == 2); /* pointer to pointer */
		
		
		replaceStr(typeName,"*",""); /* truncate the '*' */
		G__TypeInfo ti(typeName);
		
		/* declare according to each case */
		if (isArgCallback(arg.Name())) { /* callbacks are declared as they are*/
			sprintf(patchBuf,"\t%s%s %s;\n", typeName, (isPointer ? "*":""),getArgName(arg.Name())), fputs(patchBuf, serverFile);	
		}
		/* Case of a "**" pointer to pointer, this is only legal for "void**" or handles */
		else if (isP2P) {
			strcat(typeName,"*");
			genPtrRefDecl(arg.Name(), typeName, serverFile);
		}
		/* Case of a handle (note that p2p handles were already declared above)*/
		else if (isArgHandle(arg.Name())) {
			/* Since handles require no memory mangement they are declared as they are.
				Unless we have a pointer to a handle, in which case it is declared using genPtrRefDecl */
			if (!isPointer || /*argument is a typedef to a pointer. */ 
				(isPointer && !(ti.Property()&G__BIT_ISPOINTER))) {/*argument is a pointer to a non-pointer type.*/
				/* declare the argument without change. */
				sprintf(patchBuf,"\t%s%s %s;\n", typeName, (isPointer ? "*":""),getArgName(arg.Name())), fputs(patchBuf, serverFile);
			}
			else { /* argument is a pointer to a handle */		
				genPtrRefDecl(arg.Name(), typeName, serverFile);
			}
		}
		/* Case of '*' pointer - call function which declares a pointer. */
        else if (isPointer) {
            genPtrRefDecl(arg.Name(), typeName, serverFile);
		}
		/* case of non-pointers which wish to be treated as pointers (must be pointer-typedefs)*/
		else if (argHasComment(arg.Name(),"") && (property&G__BIT_ISPOINTER)) {
			sprintf(typeName,ti.TrueName()); /* set type as parent type */
			replaceStr(typeName,"*","");
			genPtrRefDecl(arg.Name(), typeName, serverFile);	
		}
        else { /* all other cases declare the argument as it is */
		
			sprintf(patchBuf,"\t%s %s;\n", typeName, getArgName(arg.Name())), fputs(patchBuf, serverFile);
		}
	}
	
	sprintf(patchBuf, "\n"), fputs(patchBuf, serverFile);

	return;
}


/*---------------------------------------------------------------------------*/
static void genPtrRefDecl
(
 char *varName, /*name of variable */
 char *typeName, /*type of pointer -- without the '*' (though a pointer to pointer will still have one '*')*/
 FILE *serverFile /* server file */
 )
/*!<
  \Description: Generate variable declaration for a pointer.  In the beginning
  \		of the generated function, the server side needs to declare the functions params.
\*---------------------------------------------------------------------------*/
{
	char *refName = getArgName(varName); /* name of argument as it will appear in target file*/
	
	char sizeStr[MAX_VAR_NAME]; /* string with size of argument */
	getArgSizeStr(varName,sizeStr);

	TRACEMSG("genPtrRefDecl: varName=%s, refName=%s, typeName=%s\n", varName, refName, typeName);
	
	/* We now declare the pointer.  If we can get it's size we allocate it on stack (as an array).
	   otherwise we'll have to allocate memory on the heap later (using calloc).*/
	
	/*void pointer, declare it with no allocation*/
	if(!strcmp(typeName,"void")) { 
		sprintf(patchBuf,"\tvoid* %s;\n", refName), fputs(patchBuf, serverFile);
	}
	
	/* pointers to callbacks are declared as pointers, not as arrays! */
	else if (isArgCallback(varName)) {
		sprintf(patchBuf,"\t%s* %s;\n", typeName, refName), fputs(patchBuf, serverFile);
	}

	/* size is a constant, declare an array of specified size and a pointer to the array */
	else if (isArgSizeConstant(varName)) {

        sprintf(patchBuf,"\t%s %s_array[%s];\n", typeName, refName, sizeStr), fputs(patchBuf, serverFile);
		sprintf(patchBuf,"\t%s* %s = %s_array;\n", typeName, refName,refName), fputs(patchBuf, serverFile);
    }
	
	/*  either null-terminated or param size.
		declare as a pointer, which will be dynamicly allocated later. */
    else {
        
		sprintf(patchBuf,"\t%s* %s;\n", typeName, refName), fputs(patchBuf, serverFile);
    }

    return;
	
}


/*---------------------------------------------------------------------------*/
static void handleArg
(
 char *varName,  /* name of argument*/
 char *typeName, /* type of argument*/
 PosWithinFunc position,    /* before or after function call in generated 'h' file*/
 G__MethodInfo& func, /* function info struct */
 FILE *serverFile,  /* server file */
 FILE *clientFile /* client file */
 )
/*!<
  \Description: Generate code for serializing/deserializing a general argument.
                Direct the variable to the right function for handling it.
\*---------------------------------------------------------------------------*/
{
	/*
		reminder: we are now in the midst of generating an RPC function.
				Our task is to make sure we properly serialize the parameters
				on the buffer before making the remote call and then deserialize them
				afterwards.
	*/
	
	char typeTrueName[MAX_TYPE_NAME]; /* father type of argument's type*/
	

	G__TypeInfo typeInfo(typeName);
    long property = typeInfo.Property();
	
	sprintf(typeTrueName,typeInfo.TrueName());
	
	removeConst(typeName);
	removeConst(typeTrueName);

    TRACEMSG("handleArg: varName= %s, typeName= %s, position= %d\n", varName, typeName, position);
	
	/*check type is supported */
	char badType[MAX_TYPE_NAME];
	
	/* check if argument is a pointer */
	int isPointer = (typeName[strlen(typeName)-1] == '*');
	int isVoidPointer = isTypeVoidPointer(typeName); /* void pointer */

	/* different types are handled differently.  check the type and call the proper handleXxx function.*/
	
	/* arg is a handle */
	if (isArgHandle(varName)) {
		handleHandle(varName,typeName,position,func,serverFile,clientFile);
	}
	else if (isArgCallback(varName)) {/* arg is a callback*/
		handleCallback(varName,typeName,position,func,serverFile,clientFile);
	}
	/* case of void pointer: handle as fundamental. 
		unlike other pointers we don't copy it's content, we copy the pointer itself. */
	else if (isVoidPointer) { 
		handleFund(varName,"void",position,serverFile,clientFile);
	}
	/* pointer */
	else if (isPointer) { 
        handlePtr(varName,typeName,position,serverFile,clientFile);
	}
	/* an argument which is not a "*" pointer, but the user wants it treated as such
	   such as an XSTRING passed as an OUT parameter.  Such an argument must be a typedef for a pointer */
	else if (argHasComment(varName,"") && (property&G__BIT_ISPOINTER)) { 
		handlePtr(varName,typeTrueName,position,serverFile,clientFile);
	}
	/* other types: struct, union, enum, primitives... */
	else { 
		handleFund(varName,typeName,position,serverFile,clientFile);
	}

	return;
}


/*---------------------------------------------------------------------------*/
static void handleHandle
(
 char *varName,  /* name of argument */
 char *typeName, /* handle's type name */
 PosWithinFunc position,   /* before or after function call in new 'c' file*/
 G__MethodInfo& func, /* info struct describing the function */
 FILE *serverFile, /* server file */
 FILE *clientFile  /* client file */
 )
/*!<
  \Description: Deal with a handle passed as parameter. 
				The address must be serialized, not the content
  \Note: Gotta love the name "handleHandle" :-D (C) 2004 Dooby Harvey
\*---------------------------------------------------------------------------*/
{
char baseType[MAX_TYPE_NAME];     /* argument's type sans '*' */
		
	sprintf(baseType,typeName);
	replaceStr(baseType,"*","");
	G__TypeInfo baseInfo(baseType);
	
	/* check if argument is a pointer or pointer to pointer */
	int isPointer = (countStars(typeName) > 0);
	int isP2P = (countStars(typeName) == 2);

		
	/* handles are treated as void pointers. */	
	if (!isPointer) { /* argument is a typedef to a pointer. */ 
		handleFund(varName,"void",position,serverFile,clientFile);
	}
	else if (isP2P) { /* argument is a pointer to pointer (pointer to a handle) */
		handlePtr(varName,"void**",position,serverFile,clientFile);
	}
	else if(!(baseInfo.Property()&G__BIT_ISPOINTER)) {/*argument is a handle (pointer to a non-pointer type) */
		handleFund(varName,"void",position,serverFile,clientFile);
	}
	else { /* argument is a pointer to a handle-typedef */		
		handlePtr(varName,"void**",position,serverFile,clientFile);
	}

	return;
}


/*---------------------------------------------------------------------------*/
static void handleCallback
(
 char *varName,  /* name of argument */
 char *typeName, /* callback's type name */
 PosWithinFunc position,   /* before or after function call in new 'c' file*/
 G__MethodInfo& func, /* info struct describing the function */
 FILE *serverFile, /* server file */
 FILE *clientFile  /* client file */
 )
/*!<
  \Description: Deal with a callback function passed as parameter.  When generating an RPC function
  \ Mainly - the client side must assign the function with a client ID
  \        - the server side must register in the application a receiving function for that client.
\*---------------------------------------------------------------------------*/
{
	
	/*
		Explanation:
		Client side wishes to pass to the server side a callback function pointer.
		However, pointers, have no meaning between platforms.  Rather than transfering
		the function pointer, the client assigns it with an ID and transfers the ID instead.
		it keeps the original pointer in it's client table at index ID.
		
		Now the server side receives the ID, but it needs to pass a pointer to the module. 
		For this purpose the server has a clientTable with pointers to preset callback receiving functions, 
		and it simply passes the pointer from that table, whixh is at index ID.
		
		Note: the ID assigned to a null pointer is -1.

	*/

	TRACEMSG("handleCallback: varName= %s, typeName= %s, position= %d\n", varName, typeName, position);
	
	/*typeCallName is a clean version of typeName (the type of the callback) */
	char typeCallName[MAX_TYPE_NAME];
	sprintf(typeCallName,typeName);
	removeConst(typeCallName);
	replaceStr(typeCallName,"*","");
	removeWhiteSpace(typeCallName);
	replaceStr(typeCallName,"::","_");
	
	/* does the function we are generating return void? 
	(we need to know this, to see if we can return an error status)*/
	int isVoid = (!strcmp(func.Type()->Name(),"void"));

	if (position == AT_START)
	{
		
        if (isArgDirectionIN(varName))
        {
            /* CLIENT SIDE - assign pointer with an ID by placing it in the clientTable*/
			
			/* add function pointer in clientTable */
			sprintf(patchBuf,"\t/* add function pointer in clientTable */\n"), fputs(patchBuf, clientFile);
			sprintf(patchBuf,"\tif(%s) {\n",getArgName(varName)), fputs(patchBuf, clientFile);
			sprintf(patchBuf,"\t\tcb_client_id = %s_addClientToTable((void*)%s , (void**)%s_%s_clientTable, XRPC_CALLBACK_ID_%s_%s);\n",curModule,getArgName(varName),curModule,typeCallName,curModule,typeCallName), fputs(patchBuf, clientFile);
			sprintf(patchBuf,"\t\tif (cb_client_id==-1) {\n\t\t\treturn%s;\n\t\t}\n\t}\n",(isVoid ? ""," XRPC_STATUS_ERROR")), fputs(patchBuf, clientFile);
			sprintf(patchBuf,"\telse {\n\t\tcb_client_id=-1;\n\t}\n\n"), fputs(patchBuf, clientFile);

			/* serialize client_ID on buffer */
			sprintf(patchBuf,"\t/* serialize client_ID from buffer */\n"), fputs(patchBuf, clientFile);
			sprintf(patchBuf,"\tif(xobject_status==XOBJECT_OK) {\n"), fputs(patchBuf, clientFile);/* we make this check before calling any XOBJECT function */
			sprintf(patchBuf,"\t\txobject_status=XOBJECT_serialize_int(funArgs, &cb_client_id, 1, &offset_);\n"), fputs(patchBuf, clientFile);
			sprintf(patchBuf,"\t}\n"), fputs(patchBuf, clientFile); /* close if */	


			/* SERVER SIDE - read ID from buffer and set the callback to the receiver function with that ID */
			
			/* deserialize client id from buffer */
			sprintf(patchBuf,"\t/* deserialize client ID from buffer */\n"), fputs(patchBuf, serverFile);
			sprintf(patchBuf,"\tif(xobject_status==XOBJECT_OK) {\n"), fputs(patchBuf, serverFile);
			sprintf(patchBuf,"\t\txobject_status=XOBJECT_deserialize_int(funArgs, &cb_client_id, &offset_);\n"), fputs(patchBuf, serverFile);
			sprintf(patchBuf,"\t}\n"), fputs(patchBuf, serverFile); /* close if */
			
			/* now set previous callback to be the proper receiver function from the clientTable*/
			sprintf(patchBuf,"\t/* set callback to be the proper receiver function (or null if id is -1) */\n"), fputs(patchBuf, serverFile);
			sprintf(patchBuf,"\t%s = (cb_client_id==-1) ? 0 : %s_%s_clientTable[cb_client_id];\n\n",getArgName(varName),curModule,typeCallName), fputs(patchBuf, serverFile);
					
        
		}
	}
	
	return;
}


/*---------------------------------------------------------------------------*/
static void handleFund
(
 char *varName,  /* name of argument */
 char *typeName, /* name of fundamental type or struct*/
 PosWithinFunc position,   /* before or after function call in new 'c' file*/
 FILE *serverFile, /* server file */
 FILE *clientFile /* client file */
 )
/*!<
  \Description: Call proper serialize/deserialize function for fundamental types or structs,
  \             passed as parameters in the function we are currnetly generating.
  \             
\*---------------------------------------------------------------------------*/
{
	/*
		Explanation:
		client side - serializes in parameters before function call, and deserializes out parameters after.
		server side - deserializes in parameters before function call, and serializes out parameters after.
	*/

	TRACEMSG("handleFund: varName= %s, typeName= %s, position= %d\n", varName, typeName, position);
	
	/*clean typeName*/
	char typeCallName[MAX_TYPE_NAME];
	sprintf(typeCallName,typeName);

	removeConst(typeCallName);
	removeWhiteSpace(typeCallName);
	replaceStr(typeCallName,"::","_");
	
	/* make sure handles are cast as "void**" */
	char cast[10];
	if (isArgHandle(varName)) {
		sprintf(cast,"(void**)");
	}
	else {
		cast[0]='\0';
	}
	

	/* now handle the Arg*/
	if (position == AT_START)
	{
		/* in client */
        if (isArgDirectionIN(varName))
        {
            /* in client */
			sprintf(patchBuf,"\tif(xobject_status==XOBJECT_OK) {\n"), fputs(patchBuf, clientFile);/* we make this check before calling any XOBJECT function */
			sprintf(patchBuf,"\t\txobject_status=XOBJECT_serialize_%s(funArgs, %s&%s, 1, &offset_);\n", typeCallName, cast, getArgName(varName)), fputs(patchBuf, clientFile);
            sprintf(patchBuf,"\t}\n"), fputs(patchBuf, clientFile); /* close if */
			
			/* in server */
            sprintf(patchBuf,"\tif(xobject_status==XOBJECT_OK) {\n"), fputs(patchBuf, serverFile);
			sprintf(patchBuf,"\t\txobject_status=XOBJECT_deserialize_%s(funArgs, %s&%s, &offset_);\n", typeCallName, cast, getArgName(varName)), fputs(patchBuf, serverFile);
			sprintf(patchBuf,"\t}\n"), fputs(patchBuf, serverFile); /* close if*/				
        
		}
	}
	else /* at call end. note that the only non-pointer which can be an out-parameter is the function's return value (remoteRes) */
	{

        if (isArgDirectionOUT(varName))
        {
            /* in client */
			sprintf(patchBuf,"\tif(xobject_status==XOBJECT_OK) {\n"), fputs(patchBuf, clientFile);
            sprintf(patchBuf,"\t\txobject_status=XOBJECT_deserialize_%s(funArgs, &%s, &offset_);\n", typeCallName, getArgName(varName)), fputs(patchBuf, clientFile);
            sprintf(patchBuf,"\t}\n"), fputs(patchBuf, clientFile); /* close if */
			
			/* in server */
			sprintf(patchBuf,"\tif(xobject_status==XOBJECT_OK) {\n"), fputs(patchBuf, serverFile);
			sprintf(patchBuf,"\t\txobject_status=XOBJECT_serialize_%s(replyArgs, &%s, 1, &offset_);\n", typeCallName, getArgName(varName)), fputs(patchBuf, serverFile);
			sprintf(patchBuf,"\t}\n"), fputs(patchBuf, serverFile); /* close if*/
			
		}
    }

	return;
}


/*---------------------------------------------------------------------------*/
static void handlePtr
(
 char *varName, /* name of argument*/
 char *typeName, /* type of argument (a non-void pointer) */
 PosWithinFunc position,  /* before or after function call in generated 'h' file*/
 FILE *serverFile, /* server file */
 FILE *clientFile /* client file */
 )
/*!<
  \Description: Generate the code that calls the proper serialize/deserialize
  \             functions for a given pointer (before or after function call.)
  \             the pointer is, of course, a parameter of the function being generated.
\*---------------------------------------------------------------------------*/
{
	
	TRACEMSG("handlePtr: varName= %s, typeName= %s, position= %d\n",varName, typeName, position);

    char *argName = getArgName(varName); /* the name of the argument (cleaned from 'comments')*/
	char sizeVarName[MAX_VAR_NAME]; /* the number of successive elements pointed to by the argument */
	
	getArgSizeStr(varName,sizeVarName);
	
	char castName[MAX_TYPE_NAME];     /* name of pointer's type as it appears when casting */
	char typeCallName[MAX_TYPE_NAME]; /* name of pointer's type as it appears in function name */
	sprintf(typeCallName,typeName);
	
	removeConst(typeCallName); /* clean type name */
    replaceStr(typeCallName,"*","");
	replaceStr(typeCallName,"::","_");
	
	sprintf(castName,typeCallName); /* set cast name */
	

	/* a pointer to a handle is like a "void**" so castName is "void*" */
	if (isArgHandle(varName) || (countStars(typeName)==2)) { 
		sprintf(castName,"void*");
		sprintf(typeCallName,"void");
	}
   
	removeWhiteSpace(typeCallName); /* resume cleaning type name */


	/*
	   before function call:
		 client -- serializes in parameters.
		 server -- deserializes in parameters (note: in some cases server needs to allocate memory)
	*/
	if (position == AT_START) {
		
		/* as a general rule 'in parameters' are handled before function call */
        if (isArgDirectionIN(varName)) {
			
			/*
				Before the action, Activate allocSize variable, which we will need.	
			*/
			activateAllocSize(serverFile);

			/* server: get number of elements this pointer points to - important because it might be 0 */
			sprintf(patchBuf,"\n\tXOBJECT_num_deserialize_elements(funArgs,&allocSize,&offset_);\n"), fputs(patchBuf, serverFile);
			/* if 0, this indicates a null pointer, so we assign the pointer to 0 */
			sprintf(patchBuf,"\t/* before serializing check if null pointer */\n"), fputs(patchBuf, serverFile);
			sprintf(patchBuf,"\tif(allocSize==0) {\n"), fputs(patchBuf, serverFile);
			sprintf(patchBuf,"\t\t%s = 0; /*set pointer to 0, and advance the offset*/\n",argName), fputs(patchBuf, serverFile);
			sprintf(patchBuf,"\t\tXOBJECT_decode_size(funArgs,&allocSize,&offset_);\n"), fputs(patchBuf, serverFile);
			sprintf(patchBuf,"\t}\n"), fputs(patchBuf, serverFile);
			/* we make this check before calling any XOBJECT function */
			/* client */
			sprintf(patchBuf,"\tif(xobject_status==XOBJECT_OK) {\n"), fputs(patchBuf, clientFile);
			/* server 'else if' because first we checked if it was a null pointer*/
			sprintf(patchBuf,"\telse if(xobject_status==XOBJECT_OK) {\n"), fputs(patchBuf, serverFile);

			/*
				we now call the proper serialize/deserialize function according to the different cases. 
				note: in the cases of null-terminated pointers, or param-size, we need to allocate memory,
				on server side, so we have room to deserialize the content.
			*/
			
			/* pointer to a null terminated array of elements, which has a max size */
			if (isArgSizeConstant(varName) && isArgSizeNullTerminated(varName)) {
				/* special case suggested by Avi Fruchter:
				   consider an argument which is a string that is null terminated AND has a max length
						client only needs to serialize until the nullterm.
						server does not need to call calloc! (because it was already declared as MAX SIZE)
				
				*/
				/* in client */
				sprintf(patchBuf,"\t\txobject_status=XOBJECT_serialize_%s(funArgs, (%s*)%s, XOBJECT_NULLTERM_ARRAY, &offset_);\n", typeCallName, castName, argName), fputs(patchBuf, clientFile);
                
				/* in server */
                sprintf(patchBuf,"\t\txobject_status=XOBJECT_deserialize_%s(funArgs, (%s*)%s, &offset_);\n", typeCallName, castName, argName), fputs(patchBuf, serverFile);
			
			}
			
			/* pointer to a constant number of elements */
			else if (isArgSizeConstant(varName)) { 
               
				/* in client, since we know the size we pass it to the serialize function */
                sprintf(patchBuf,"\t\txobject_status=XOBJECT_serialize_%s(funArgs, (%s*)%s, %s, &offset_);\n", typeCallName, castName, argName, sizeVarName), fputs(patchBuf, clientFile);
                    
				/* in server */
                sprintf(patchBuf,"\t\txobject_status=XOBJECT_deserialize_%s(funArgs, (%s*)%s, &offset_);\n", typeCallName, castName, argName), fputs(patchBuf, serverFile);
			}      
			
			/* pointer to a null-terminated number of elements */
			else if (isArgSizeNullTerminated(varName)) {

				/* in client */
				sprintf(patchBuf,"\t\txobject_status=XOBJECT_serialize_%s(funArgs, (%s*)%s, XOBJECT_NULLTERM_ARRAY, &offset_);\n", typeCallName, castName, argName), fputs(patchBuf, clientFile);
                    
				/* in server -- need to allocate memory into which the content will be deserialized*/
				sprintf(patchBuf,"\t\t%s = (%s*)calloc(allocSize, sizeof(%s));\n",argName ,castName , castName), fputs(patchBuf, serverFile);
				sprintf(patchBuf,"\t\txobject_status=XOBJECT_deserialize_%s(funArgs, (%s*)%s, &offset_);\n", typeCallName, castName, argName), fputs(patchBuf, serverFile);
			}
            
            /* pointer to a number of elements signified by a dynamic parameter*/
			else if (isArgSizeVarName(varName)) {
                
				/* in client */ 
                sprintf(patchBuf,"\t\txobject_status=XOBJECT_serialize_%s(funArgs, (%s*)%s, (long)%s, &offset_);\n", typeCallName, castName, argName,sizeVarName), fputs(patchBuf, clientFile);
                    
				/* in server - we dynamicly allocate memory into which the content will be deserialized*/
				sprintf(patchBuf,"\t\t%s = (%s*)calloc(allocSize, sizeof(%s));\n",argName ,castName , castName), fputs(patchBuf, serverFile);
				sprintf(patchBuf,"\t\txobject_status=XOBJECT_deserialize_%s(funArgs, (%s*)%s, &offset_);\n", typeCallName, castName, argName), fputs(patchBuf, serverFile);
            }
            
			sprintf(patchBuf,"\t}\n"), fputs(patchBuf, serverFile); /* close if (in both files)*/
			sprintf(patchBuf,"\t}\n"), fputs(patchBuf, clientFile);
        }
    }
	/*
	   end of function call:
		 server -- serializes out parameters.
		 client -- deserializes out parameters
	*/
    
	else { 
        /* out parameters are handled after function call.*/
		 
		if (isArgDirectionOUT(varName)) {
			/* we make this check before calling any XOBJECT function */
			sprintf(patchBuf,"\tif(xobject_status==XOBJECT_OK) {\n"), fputs(patchBuf, clientFile);
			sprintf(patchBuf,"\tif(xobject_status==XOBJECT_OK) {\n"), fputs(patchBuf, serverFile);
			

			/* 
				The different cases are analagous to the case of 'in paramaters'.
				note, however that we do not make any dynamic memory allocations, this is because
				the pointers into which we deserialize on the client side, are provided by the
			    caller to the function, and it is assumed they are the right size.
			*/
			if (isArgSizeNullTerminated(varName)) {

				/* in client */
				sprintf(patchBuf,"\t\txobject_status=XOBJECT_deserialize_%s(funArgs, (%s*)%s, &offset_);\n", typeCallName, castName, argName), fputs(patchBuf, clientFile);
				
				/* in server */
				sprintf(patchBuf,"\t\txobject_status=XOBJECT_serialize_%s(replyArgs, (%s*)%s, XOBJECT_NULLTERM_ARRAY, &offset_);\n", typeCallName, castName, argName), fputs(patchBuf, serverFile);
            }
			else if (isArgSizeConstant(varName)) {
				
				/* in client */
				sprintf(patchBuf,"\t\txobject_status=XOBJECT_deserialize_%s(funArgs, (%s*)%s, &offset_);\n", typeCallName, castName, argName), fputs(patchBuf, clientFile);
				
				/* in server */
				sprintf(patchBuf,"\t\txobject_status=XOBJECT_serialize_%s(replyArgs, (%s*)%s, %s, &offset_);\n", typeCallName, castName, argName, sizeVarName), fputs(patchBuf, serverFile);
            }
			
			else if (isArgSizeVarName(varName)) {

				/* in client */
				sprintf(patchBuf,"\t\txobject_status=XOBJECT_deserialize_%s(funArgs, (%s*)%s, &offset_);\n", typeCallName, castName, argName), fputs(patchBuf, clientFile);
				
				/* in server */
				sprintf(patchBuf,"\t\txobject_status=XOBJECT_serialize_%s(replyArgs, (%s*)%s, (long)%s, &offset_);\n", typeCallName, castName, argName,sizeVarName), fputs(patchBuf, serverFile);

            }
            
			sprintf(patchBuf,"\t}\n"), fputs(patchBuf, serverFile); /* close if in both files*/
			sprintf(patchBuf,"\t}\n"), fputs(patchBuf, clientFile);
        }
    }

	return;
}


/*---------------------------------------------------------------------------*/
static void genCBFdefFile()
/*!<
  \Description: Creates and fills with content the Callbeck definitions file
  \		for the current module.
\*---------------------------------------------------------------------------*/
{
	
	/* no callbacks */					
	if(cbfLastIndex==0) {
		return;
	}
	
	/* create the callback def file */
							
	char filePath[MAX_FILE_NAME];
	char description[MAX_LINE];
							
	/* open callback definitions H file */
	sprintf(filePath, "%s\\XRPC_callback_def_%s.h", outDirName, curModule);
	TRACEMSG ("Creating %s ...\n", filePath);
	if ( (callbackDefFile = fopen(filePath, "w")) == NULL ) {
		ERRMSG("could not open file: '%s'\n", filePath);
		exitError();
	}
	/* callback def file*/
	sprintf(filePath, "XRPC_callback_def_%s.h", curModule);
	sprintf(description, "List of the callback functions in module: %s", curModule);
	printFileHeader(callbackDefFile, filePath, description,_ver_version_str);
	
	/* add the callbacks to the file */
	char tempName[MAX_VAR_NAME];
	for (int i=0; i<cbfLastIndex; i++) {
		sprintf(tempName, cbfList[i]);
		replaceStr(tempName,"*","");
		sprintf(patchBuf,"XRPC_CALLBACK_DEF(%s)\n", tempName), fputs(patchBuf, callbackDefFile);
	}
	
	/* close file */
	fclose(callbackDefFile);

	return;
}

/*---------------------------------------------------------------------------*/
static void genCBFDefs()
/*!<
  \Description: writes in the server and client files the various definitions
  \             needed for callback function handling.
\*---------------------------------------------------------------------------*/
{

	TRACEMSG("genCBFDefs: curModule= %s\n",curModule);	
	
	char tempName[MAX_VAR_NAME];
	char funcModule[MAX_FILE_NAME];
	int j;

	printSectionHeader("Callback Function Definitions",rserverCFile);
	printSectionHeader("Callback Function Definitions",rclientCFile);

	/*SERVER SIDE*/
	
	sprintf(patchBuf,"\n\n/* CALLBACK FUNCTION HANDLING DEFINITIONS */\n\n"), fputs(patchBuf,rserverCFile);
	
	/* declare the server send event function */
	sprintf(patchBuf, "XRPC_STATUS XRPC_%s_server_send_event(int paramsLen_, void *params_, int *replyParamsLen_, void *replyParams_, int sync);\n\n", curModule), fputs(patchBuf, rserverCFile);
	

	/* create a default XRPC events handling function for this module */
	sprintf(patchBuf, "\n\n/*===========================================================================*/\n"), fputs(patchBuf, rserverCFile);
	sprintf(patchBuf, "XRPC_STATUS XRPC_%s_server_event_notify(int paramsLen_, void *params_, int *replyParamsLen_, void *replyParams_)\n{\n", curModule), fputs(patchBuf, rserverCFile);
	sprintf(patchBuf, "\treturn XRPC_STATUS_OK;\n}\n\n"), fputs(patchBuf, rserverCFile);


	/* create a default XRPC events handling function for this module */
	sprintf(patchBuf, "\n\n/*===========================================================================*/\n"), fputs(patchBuf, rserverCFile);
	sprintf(patchBuf, "XRPC_STATUS XRPC_%s_server_send_event(int paramsLen_, void *params_, int *replyParamsLen_, void *replyParams_, int sync)\n{\n", curModule), fputs(patchBuf, rserverCFile);
	sprintf(patchBuf, "\tif(sync) {\n"), fputs(patchBuf, rserverCFile);
	sprintf(patchBuf, "\t\treturn XRPC_REMOTE_CALL(XRPC_FUNC_ID_RESERVED_%s ,paramsLen_, params_,replyParamsLen_, replyParams_);\n\t}\n", curModule), fputs(patchBuf, rserverCFile);
	sprintf(patchBuf, "\telse {\n"), fputs(patchBuf, rserverCFile);
	sprintf(patchBuf, "\t\treturn XRPC_REMOTE_EVENT(paramsLen_, params_);\n\t}\n", curModule), fputs(patchBuf, rserverCFile);
	sprintf(patchBuf, "\n}\n\n"), fputs(patchBuf, rserverCFile);

	/* Create an enumeration of the callback functions */
	
	sprintf(patchBuf,"/* use function names list to define XRPC unique function IDs for this module's callback functions */\n"), fputs(patchBuf,rserverCFile);
	sprintf(patchBuf,"typedef enum _XRPC_CALLBACK_ID_%s\n", curModule), fputs(patchBuf,rserverCFile);
	sprintf(patchBuf,"{\n"), fputs(patchBuf,rserverCFile);
	if (cbfLastIndex) {
		sprintf(patchBuf,"#ifdef XRPC_CALLBACK_DEF\n"), fputs(patchBuf,rserverCFile);
		sprintf(patchBuf,"#undef XRPC_CALLBACK_DEF\n"), fputs(patchBuf,rserverCFile);
		sprintf(patchBuf,"#endif /*ifdef*/\n"), fputs(patchBuf,rserverCFile);
		sprintf(patchBuf,"#define XRPC_CALLBACK_DEF(name)  XRPC_CALLBACK_ID_%s_##name,\n", curModule), fputs(patchBuf,rserverCFile);
		sprintf(patchBuf,"#include \"XRPC_callback_def_%s.h\"\n", curModule), fputs(patchBuf,rserverCFile);
	}
	sprintf(patchBuf,"XRPC_MAX_CALLBACK_FUNC_ID_%s\n", curModule), fputs(patchBuf,rserverCFile);
	sprintf(patchBuf,"} XRPC_CALLBACK_ID_%s;\n\n",curModule), fputs(patchBuf,rserverCFile);
	

	/* declare the callback processing functions */
	for (int i=0; i<cbfLastIndex; i++) {
		
		/* get the proper MethodInfo struct*/
		G__MethodInfo func;
		getCallbackInfo(func, cbfList[i]);
		
		/* declare processing function */
		sprintf(patchBuf,"/* callback processing function */\n"), fputs(patchBuf,rserverCFile);
		genCBFprocessDecl(func);
		
		sprintf(patchBuf,"\n"), fputs(patchBuf,rserverCFile);

		/* for each callback type, for each one of that type's clients: declare the callback receiver functions*/
		sprintf(patchBuf,"/* callback receiver declerations */\n"), fputs(patchBuf,rserverCFile);
		genCBFreceiverDecls(func, cbfNumClients[i]);
	}

	/* create a callback function table */
	sprintf(patchBuf,"\n\n/* create a callback function table */\n"), fputs(patchBuf,rserverCFile);
	sprintf(patchBuf,"static void* %s_callbackTable[] = {\n",curModule), fputs(patchBuf,rserverCFile);
	if (cbfLastIndex) {
		sprintf(patchBuf,"#undef XRPC_CALLBACK_DEF\n"), fputs(patchBuf,rserverCFile);
		sprintf(patchBuf,"#define XRPC_CALLBACK_DEF(name)  (void*)XRPC_PROCESS_CALLBACK_%s_##name,\n", curModule), fputs(patchBuf,rserverCFile);
		sprintf(patchBuf,"#include \"XRPC_callback_def_%s.h\"\n", curModule), fputs(patchBuf,rserverCFile);
	}
	sprintf(patchBuf,"NULL};\n\n"), fputs(patchBuf,rserverCFile);
	
	
	/* for each callback type create the client callback receiver functions table, 
	initialized to the addresses of the above defined callback receivers */
	sprintf(patchBuf,"/* Tables with the addresses of callback receiving functions */\n"), fputs(patchBuf,rserverCFile);
	
	for (int i=0; i<cbfLastIndex; i++) {
		sprintf(tempName, cbfList[i]);
		replaceStr(tempName,"*","");
		sprintf(patchBuf,"static %s %s_%s_clientTable[] = {\n", cbfList[i], curModule, tempName), fputs(patchBuf,rserverCFile);
        for (j=0; j<cbfNumClients[i]; j++) {
			sprintf(patchBuf,"\tXRPC_CALLBACK_RECEIVER_%s_%s_%d,\n", curModule, tempName,j), fputs(patchBuf,rserverCFile);
		}
        sprintf(patchBuf,"\tNULL\n};\n\n"), fputs(patchBuf,rserverCFile);
	}



	/* CLIENT SIDE */
	
	sprintf(patchBuf,"\n\n/* CALLBACK FUNCTION HANDLING DEFINITIONS */\n\n"), fputs(patchBuf,rclientCFile);
	
	/* Create an enumeration of the callback functions */
	sprintf(patchBuf,"/* use function names list to define XRPC unique function IDs for this module's callback functions */\n"), fputs(patchBuf,rclientCFile);
	sprintf(patchBuf,"typedef enum _XRPC_CALLBACK_ID_%s\n", curModule), fputs(patchBuf,rclientCFile);
	sprintf(patchBuf,"{\n"), fputs(patchBuf,rclientCFile);
	if (cbfLastIndex) {
		sprintf(patchBuf,"#ifdef XRPC_CALLBACK_DEF\n"), fputs(patchBuf,rclientCFile);
		sprintf(patchBuf,"#undef XRPC_CALLBACK_DEF\n"), fputs(patchBuf,rclientCFile);
		sprintf(patchBuf,"#endif /*ifdef*/\n"), fputs(patchBuf,rclientCFile);
		sprintf(patchBuf,"#define XRPC_CALLBACK_DEF(name)  XRPC_CALLBACK_ID_%s_##name,\n", curModule), fputs(patchBuf,rclientCFile);
		sprintf(patchBuf,"#include \"XRPC_callback_def_%s.h\"\n", curModule), fputs(patchBuf,rclientCFile);
	}
	sprintf(patchBuf,"XRPC_MAX_CALLBACK_FUNC_ID_%s\n", curModule), fputs(patchBuf,rclientCFile);
	sprintf(patchBuf,"} XRPC_CALLBACK_ID_%s;\n\n", curModule), fputs(patchBuf,rclientCFile);
	
	/* TODO: move this XRPC.h file ?? */
	/* typedef for callback processing functions */
	sprintf(patchBuf,"/* typedef for callback processing functions */\n", curModule), fputs(patchBuf,rclientCFile);
	sprintf(patchBuf,"typedef XRPC_STATUS (*%s_processCBF) (char* funArgs, long *offset_p);\n\n", curModule), fputs(patchBuf,rclientCFile);


	/* declare the callback processing functions */
	sprintf(patchBuf,"/* declare callback processing functions */\n"), fputs(patchBuf,rclientCFile);
	for (int i=0; i<cbfLastIndex; i++) {
		sprintf(tempName,cbfList[i]);
		replaceStr(tempName,"*","");
		sprintf(patchBuf,"XRPC_STATUS XRPC_PROCESS_CALLBACK_%s_%s(char* funArgs, long *offset_p);\n",curModule, tempName), fputs(patchBuf,rclientCFile);
	}

	/* create a callback function table */
	sprintf(patchBuf,"\n\n/* create a callback function table */\n"), fputs(patchBuf,rclientCFile);
	sprintf(patchBuf,"static %s_processCBF %s_callbackTable[] = {\n",curModule,curModule), fputs(patchBuf,rclientCFile);
	if (cbfLastIndex) {
		sprintf(patchBuf,"#undef XRPC_CALLBACK_DEF\n"), fputs(patchBuf,rclientCFile);
		sprintf(patchBuf,"#define XRPC_CALLBACK_DEF(name)  XRPC_PROCESS_CALLBACK_%s_##name,\n", curModule), fputs(patchBuf,rclientCFile);
		sprintf(patchBuf,"#include \"XRPC_callback_def_%s.h\"\n", curModule), fputs(patchBuf,rclientCFile);
	}
	sprintf(patchBuf,"NULL};\n\n"), fputs(patchBuf,rclientCFile);


	/* for each callback type create the client lookup table, initialized to NULL */
	sprintf(patchBuf,"/* for each callback type create the client lookup table, initialized to NULL */\n"), fputs(patchBuf,rclientCFile);
	sprintf(patchBuf,"/* Tables with the addresses of callback receiving functions */\n"), fputs(patchBuf,rclientCFile);
	
	for (int i=0; i<cbfLastIndex; i++) {
		sprintf(tempName,cbfList[i]);
		replaceStr(tempName,"*","");
		sprintf(patchBuf,"%s %s_%s_clientTable[%d];\n", cbfList[i], curModule, tempName, cbfNumClients[i]), fputs(patchBuf,rclientCFile);    
	}
	sprintf(patchBuf,"\n\n"), fputs(patchBuf,rclientCFile);
	

	/* create an array that contains the max clients for each callback type */
	sprintf(patchBuf,"/* max clients for each callback type */\n"), fputs(patchBuf,rclientCFile);
	sprintf(patchBuf,"static int %s_max_clients[] = { ", curModule), fputs(patchBuf,rclientCFile);
	for (int i=0; i<cbfLastIndex; i++) {
		sprintf(patchBuf,"%d, ", cbfNumClients[i]), fputs(patchBuf,rclientCFile);
	}
	sprintf(patchBuf,"0};\n\n"), fputs(patchBuf,rclientCFile);

	/* define the function which adds a new client to the table */
	sprintf(patchBuf,"/* adds a new callback-client to the given function table */\n"), fputs(patchBuf,rclientCFile);
	sprintf(patchBuf,"int %s_addClientToTable(void *clientFunc, void* *table, int callbackTypeIndex);\n\n",curModule), fputs(patchBuf,rclientCFile);

	/* create a default XRPC events handling function for this module */
	sprintf(patchBuf, "\n\n/*===========================================================================*/\n"), fputs(patchBuf, rclientCFile);
	sprintf(patchBuf, "XRPC_STATUS XRPC_%s_client_event_notify(int paramsLen_, void *params_, int *replyParamsLen_, void *replyParams_)\n{\n", curModule), fputs(patchBuf, rclientCFile);
	sprintf(patchBuf, "\tXRPC_CALLBACK_ID_%s callbackType;\n", curModule), fputs(patchBuf, rclientCFile);
	sprintf(patchBuf, "\tchar* funcBuffer = (char*) params_;\n"), fputs(patchBuf, rclientCFile);
	sprintf(patchBuf, "\tXRPC_STATUS res = XRPC_STATUS_OK;\n"), fputs(patchBuf, rclientCFile);
	sprintf(patchBuf, "\tXSTATUS status = X_OK;\n"), fputs(patchBuf, rclientCFile);
	sprintf(patchBuf, "\tlong offset = 0;\n\n"), fputs(patchBuf, rclientCFile);
	sprintf(patchBuf, "\t/* get the callback function type */\n"), fputs(patchBuf, rclientCFile);
	sprintf(patchBuf, "\tstatus = XOBJECT_deserialize_int(funcBuffer, (int*)&callbackType, &offset);\n\n"), fputs(patchBuf, rclientCFile);

	/*JU@NDS During running of XRPC client with XAPP we have a problem that sometimes STB returns callbackType >=  XRPC_MAX_CALLBACK_FUNC_ID_x37_gen  that causes memory violation in the next line of code
         	(x37_gen_callbackTable[callbackType])(funcBuffer,&offset);
We don't know why it happens (that allbackType >=  XRPC_MAX_CALLBACK_FUNC_ID_x37_gen ) and this issues under investigation. But meanwhile this problem disturbs our work with XAPP. We have workaround for this problem and we were adding this workaround  in the code that was generated. Now we decided to create the code of this workaround during generation.
This workaround should be generated only on XAPP project. I added define.
Till now we faced this problem only in XRPC_client_x37_gen.c (XTV up 1.0.6) and in XRPC_client_x37_client.c (XTV 1.0.7 and next).
 We don't know may be it will be actaull for other also.
      */
              
	 sprintf(patchBuf, "\t\n/*JU@NDS we faced a problem that sometimes STB returns callbackType >=  XRPC_MAX_CALLBACK_FUNC_ID_x37_gen that causes memory violation in the next line of code. \n\tIf you have the same problem you can get workaround that we added to generation of all client files.\n\tAdd XRPC_MEMORY_VIOLATION_WORKAROUND flags that you use for generation of your code */\n\n"), fputs(patchBuf, rclientCFile);
	 
 #if defined  (XRPC_MEMORY_VIOLATION_WORKAROUND)
 /* JU@NDS we need to generate this workaround only for x37_gen (XTV up 1.0.6) and for x37_client (XTV 1.0.7 and next) */
 if (!strcmp(curModule, "x37_client")||!strcmp(curModule, "x37_gen")){
 sprintf(patchBuf, "\t\n/*JU@NDS start workaround */\n\n"), fputs(patchBuf, rclientCFile);
	sprintf(patchBuf, "\tif (status == XOBJECT_OK && callbackType >=XRPC_MAX_CALLBACK_FUNC_ID_%s){\n", curModule), fputs(patchBuf, rclientCFile);
	sprintf(patchBuf, "\t\thow_times++;\n"), fputs(patchBuf, rclientCFile);
	sprintf(patchBuf, "\t\tPC_DEBUG_2(X_ERROR, \"XRPC_client_%s: returned wrong callbackType = [%%d], it happens [%%d] times during this running \", callbackType, how_times);\n", curModule), fputs(patchBuf, rclientCFile);
	sprintf(patchBuf, "\t\treturn X_ERROR;\n\t}\n"), fputs(patchBuf, rclientCFile);
	 sprintf(patchBuf, "\t\n/*JU@NDS stop workaround */\n\n"), fputs(patchBuf, rclientCFile);
}
#endif 
	
	sprintf(patchBuf, "\t/* calls proper XRPC_PROCESS_CALLBACK function */\n"), fputs(patchBuf, rclientCFile);
	sprintf(patchBuf, "\t(%s_callbackTable[callbackType])(funcBuffer,&offset);\n\n",curModule), fputs(patchBuf, rclientCFile);
	sprintf(patchBuf, "\t/* now funcBuffer has the return values */\n"), fputs(patchBuf, rclientCFile);
	sprintf(patchBuf, "\treplyParams_=(void*)funcBuffer;\n"), fputs(patchBuf, rclientCFile);
	sprintf(patchBuf, "\t*replyParamsLen_=(int)offset;\n"), fputs(patchBuf, rclientCFile);
	sprintf(patchBuf, "\n\treturn res;\n}\n"), fputs(patchBuf, rclientCFile);
	
	return;
}


/*---------------------------------------------------------------------------*/
static void genCBFprocessDecl
(
 G__MethodInfo& func /* callback function info */
 )
/*!<
  \Description: writes declaration of the callback receiving functions on server side,
\*---------------------------------------------------------------------------*/
{
			
	/* get function's name*/
	char cbfName[MAX_VAR_NAME];
	getCallbackName(func.Name(),cbfName);
	char comma[] = {0,0,0}; 
		
	/* write return value and function name */	
	sprintf(patchBuf, "%s XRPC_PROCESS_CALLBACK_%s_%s(", func.Type()->Name(), curModule, cbfName), fputs(patchBuf,rserverCFile);
			
	/* If function has parameters, write them down and set comma on */ 
	if (func.NArg()>0) {
	writeParamList(func,rserverCFile,TRUE);
		sprintf(comma,", ");
	}

	/* write down the additional callback ID parameter */
	sprintf(patchBuf, "%sint cb_client_id);\n",comma), fputs(patchBuf,rserverCFile);
	
	return;
}


/*---------------------------------------------------------------------------*/
static void genCBFreceiverDecls
(
 G__MethodInfo& func, /* callback function info */
 int numClients /* number of clients who may register to the callback function */
 )
/*!<
  \Description: writes declaration of the callback receiving functions on server side,
\*---------------------------------------------------------------------------*/
{
	/* get function's name*/
	char cbfName[MAX_VAR_NAME];
	getCallbackName(func.Name(),cbfName);

	for (int i=0; i<numClients; i++) {
		
		/* write return value and function name */	
		sprintf(patchBuf, "%s XRPC_CALLBACK_RECEIVER_%s_%s_%d(", func.Type()->Name(), curModule, cbfName, i), fputs(patchBuf,rserverCFile);
			
		/* write down function parameters */
		writeParamList(func,rserverCFile,TRUE);
		
		sprintf(patchBuf, ");\n"), fputs(patchBuf,rserverCFile);
			
	}
	sprintf(patchBuf, "\n"), fputs(patchBuf,rserverCFile);

	return;
}


/*---------------------------------------------------------------------------*/
static void genCBFimplements()
/*!<
  \Description: Implements the various functions that handle callback functions.
\*---------------------------------------------------------------------------*/
{
	
	printSectionHeader("Callback Function Implementations",rserverCFile);
	printSectionHeader("Callback Function Implementations",rclientCFile);

	
	/* for each callback function type: implement it's process function and receiver functions */
	for (int i=0; i<cbfLastIndex; i++) {

		/* get the proper MethodInfo struct*/
		G__MethodInfo func;
		getCallbackInfo(func, cbfList[i]);

		genCBFprocessImplement(func);
		genCBFreceiverImplements(func,cbfNumClients[i]);
	}

	
	/* on client side: print function that adds client to function table*/
	sprintf(patchBuf,"int %s_addClientToTable(void *clientFunc, void* *table, int callbackTypeIndex) {\n\n",curModule), fputs(patchBuf,rclientCFile);	
	sprintf(patchBuf,"\tint i;\n\tint maxIndex = %s_max_clients[callbackTypeIndex];\n\n",curModule), fputs(patchBuf,rclientCFile);
	sprintf(patchBuf,"\t/* if client is  already in table - return the index */\n"), fputs(patchBuf,rclientCFile);
	sprintf(patchBuf,"\tfor (i=0; i<maxIndex; i++) {\n\n"), fputs(patchBuf,rclientCFile);
	sprintf(patchBuf,"\t\tif(table[i]==clientFunc) {\n\t\t\treturn i;\n\t\t}\n\t}\n\n"), fputs(patchBuf,rclientCFile);
	sprintf(patchBuf,"\t/* if empty slot is found - add client */\n"), fputs(patchBuf,rclientCFile);
	sprintf(patchBuf,"\tfor (i=0; i<maxIndex; i++) {\n\n"), fputs(patchBuf,rclientCFile);
	sprintf(patchBuf,"\t\tif(table[i]==0) {\n\t\t\ttable[i]=clientFunc;\n\t\t\treturn i;\n\t\t}\n\t}\n\n"), fputs(patchBuf,rclientCFile);
	sprintf(patchBuf,"\treturn -1;\n}\n\n"), fputs(patchBuf,rclientCFile);
	
	return;	
}


/*---------------------------------------------------------------------------*/
static void genCBFprocessImplement
(
 G__MethodInfo& func /* callback function info */
 )
/*!<
  \Description: writes declaration of the callback receiving functions on server side,
\*---------------------------------------------------------------------------*/
{	
	TRACEMSG("genCBFprocessImplement: func.Name()=%s\n",func.Name());	

	/* get function's name*/
	char cbfName[MAX_VAR_NAME];
	getCallbackName(func.Name(),cbfName);
	char comma[] = {0,0,0};
	
	/* print function header -- SERVER SIDE */
	sprintf(patchBuf,"%s XRPC_PROCESS_CALLBACK_%s_%s(", func.Type()->Name(), curModule, cbfName), fputs(patchBuf,rserverCFile);
	
	/* Write down function parameters (if any) and turn on comma. */
	if (func.NArg()>0) {
	writeParamList(func,rserverCFile,TRUE);
		sprintf(comma,", ");
	}
	
	sprintf(patchBuf,"%sint cb_client_id) {\n\n",comma), fputs(patchBuf,rserverCFile);
	
	/* print function header -- CLIENT SIDE */
	sprintf(patchBuf,"XRPC_STATUS XRPC_PROCESS_CALLBACK_%s_%s(char* funArgs, long *offset_p) {\n\n", curModule, cbfName), fputs(patchBuf,rclientCFile); 

	/* start of function body - declare the variables */
	genCBFvarsDecl(func);
	
	/* server serializes callback type and client ID, client deserializes client ID*/
	
	
	/* server - serialize callback type on buffer */
	sprintf(patchBuf,"\t/* serialize callback type on buffer */\n"), fputs(patchBuf, rserverCFile);
	sprintf(patchBuf,"\tif(xobject_status==XOBJECT_OK) {\n"), fputs(patchBuf, rserverCFile);/* we make this check before calling any XOBJECT function */
	sprintf(patchBuf,"\t\txobject_status=XOBJECT_serialize_int(funArgs, (int*)&cbfType, 1, &offset_);\n"), fputs(patchBuf, rserverCFile);
	sprintf(patchBuf,"\t}\n\n"), fputs(patchBuf, rserverCFile); /* close if */
	
	
	/* server - serialize client_ID on buffer */
	sprintf(patchBuf,"\t/* serialize client ID on buffer */\n"), fputs(patchBuf, rserverCFile);
	sprintf(patchBuf,"\tif(xobject_status==XOBJECT_OK) {\n"), fputs(patchBuf, rserverCFile);
	sprintf(patchBuf,"\t\txobject_status=XOBJECT_serialize_int(funArgs, &cb_client_id, 1, &offset_);\n"), fputs(patchBuf, rserverCFile);
	sprintf(patchBuf,"\t}\n\n"), fputs(patchBuf, rserverCFile); /* close if */
			
	/* in server */
			
	/* deserialize client id from buffer */
	sprintf(patchBuf,"\t/* deserialize client ID from buffer */\n"), fputs(patchBuf, rclientCFile);
	sprintf(patchBuf,"\tif(xobject_status==XOBJECT_OK) {\n"), fputs(patchBuf, rclientCFile);
	sprintf(patchBuf,"\t\txobject_status=XOBJECT_deserialize_int(funArgs, &cb_client_id, &offset_);\n"), fputs(patchBuf, rclientCFile);
	sprintf(patchBuf,"\t}\n\n"), fputs(patchBuf, rclientCFile); /* close if */

	
	/* generate the function "in" parameters*/
	genParamsArray(func,rclientCFile,rserverCFile);
	
	/* client allocate memory for an OUT argument with parameter as size.*/
	genServerOutParamsAllocation(func,rclientCFile);

	/* generate function call */
	genCBFcallToFunc(func); 
	
	/* generate the function "out" parameters (only for synchronous calls)*/
	if (isCallbackSynchronous(func)) {
		genReturnParams(func,rclientCFile,rserverCFile);       
	}

	/* free memory caused by deserialize calls */
	genFreeMemory(func,rclientCFile);

	/* generate return value (note that asynchronous callbacks are treated differently) */
	genReturnValue(func,rclientCFile,rserverCFile);

	/* close function parentheses*/
	sprintf(patchBuf,"\n}\n\n\n"), fputs(patchBuf,rserverCFile);
	sprintf(patchBuf,"\n}\n\n\n"), fputs(patchBuf,rclientCFile);
   
	return;
}


/*---------------------------------------------------------------------------*/
static void genCBFvarsDecl
(
 G__MethodInfo& func /* callback function info */
 )
/*!<
  \Description: Generate variables declarations in beginning of server and client
  \             callback processing functions.
\*---------------------------------------------------------------------------*/
{
	
	/* get function's name*/
	char cbfName[MAX_VAR_NAME];
	getCallbackName(func.Name(),cbfName);
	
	char typeName[MAX_TYPE_NAME];
	sprintf(typeName,func.Type()->Name());

	/* declare general variables */
	
	
	/* SERVER */
	
	/* function info for XDEBUG */
	sprintf(patchBuf, "\tXDEBUG_DEFINE_FUNC_INFO(\"XRPC_PROCESS_CALLBACK_%s_%s\");\n\n",curModule,cbfName), fputs(patchBuf, rserverCFile);

	/* variables*/
	sprintf(patchBuf, "\t/*declare general variables*/\n"), fputs(patchBuf, rserverCFile);
	sprintf(patchBuf, "\tchar *funArgs;\n"), fputs(patchBuf, rserverCFile); /* must initialize later with XRPC_GetMessageBuffer()*/
	sprintf(patchBuf, "\tXRPC_STATUS res_;\n"), fputs(patchBuf, rserverCFile);
	sprintf(patchBuf, "\tlong offset_ = 0;\n"), fputs(patchBuf, rserverCFile);
	sprintf(patchBuf, "\tlong replyArgsLen;\n"), fputs(patchBuf, rserverCFile);
	sprintf(patchBuf, "\tXOBJECT_STATUS xobject_status = XOBJECT_OK;\n\n"), fputs(patchBuf, rserverCFile);

	/* CLIENT */
	
	/* function info for XDEBUG */
	sprintf(patchBuf, "\tXDEBUG_DEFINE_FUNC_INFO(\"XRPC_PROCESS_CALLBACK_%s_%s\");\n\n",curModule,cbfName), fputs(patchBuf, rclientCFile);

	/* variables */
	sprintf(patchBuf, "\t/*declare general variables*/\n"), fputs(patchBuf, rclientCFile);
	if (isCallbackSynchronous(func)) {
		sprintf(patchBuf, "\tchar *replyArgs = funArgs;\n"), fputs(patchBuf, rclientCFile);
	}
	allocSizePlaceholder=ftell(rclientCFile);
	sprintf(patchBuf, "\t/*  placeholder  */\n"), fputs(patchBuf, rclientCFile);
	sprintf(patchBuf, "\tXOBJECT_STATUS xobject_status = XOBJECT_OK;\n"), fputs(patchBuf, rclientCFile);
	sprintf(patchBuf, "\tlong offset_ = *offset_p;\n\n"), fputs(patchBuf, rclientCFile);
	

	/* declare callback-related params */

	/* SERVER declare callback function type */
	sprintf(patchBuf, "\t/* callback type */\n"), fputs(patchBuf, rserverCFile);
	sprintf(patchBuf, "\tXRPC_CALLBACK_ID_%s cbfType = XRPC_CALLBACK_ID_%s_%s;\n\n",curModule,curModule,cbfName), fputs(patchBuf, rserverCFile);

	/* CLIENT declare client number */
	sprintf(patchBuf, "\t/* callback client number */\n"), fputs(patchBuf, rclientCFile);
	sprintf(patchBuf, "\tint cb_client_id;\n\n"), fputs(patchBuf, rclientCFile);

	/* declare return value parameter */

	if (strcmp(func.Type()->Name(),"void")) /* if func returns not void */
	{
		
		sprintf(patchBuf, "\t/* function return value */\n"), fputs(patchBuf, rserverCFile);
		sprintf(patchBuf, "\t/* function return value */\n"), fputs(patchBuf, rclientCFile);

		/* check if return value is a non-void pointer, if so allocate memory */
		if ((countStars(typeName) > 0) && !isTypeVoidPointer(typeName)) {/* type ends with '*' */
    		
			sprintf(patchBuf,"\t%s remoteRes = (%s)calloc(1, sizeof(%s));\n\n",func.Type()->Name(),func.Type()->Name(),typeName), fputs(patchBuf, rserverCFile);
			sprintf(patchBuf,"\t%s remoteRes;\n\n",typeName), fputs(patchBuf, rclientCFile);

		}
		else {
			sprintf(patchBuf,"\t%s remoteRes;\n\n",func.Type()->Name()), fputs(patchBuf, rclientCFile);
			sprintf(patchBuf,"\t%s remoteRes;\n\n",func.Type()->Name()), fputs(patchBuf, rserverCFile);
		}
	}

	/* in client file - we need to deserialize the parameters from the buffer and
	   therefore must declare them.*/
	genParamsDecl(func,rclientCFile);

	/* server: initialize buffer */
	sprintf(patchBuf, "\t/* initialize call buffer */\n"), fputs(patchBuf, rserverCFile);
	sprintf(patchBuf, "\tXRPC_GetMessageBuffer(&funArgs);\n\n"), fputs(patchBuf, rserverCFile);
	
	return;
}


/*---------------------------------------------------------------------------*/
static void genCBFreceiverImplements
(
 G__MethodInfo& func, /* callback function info */ 
 int numClients       /* number of clients who may register this callback */
 )
/*!<
  \Description: writes implementation of the callback receiving functions on server side,
\*---------------------------------------------------------------------------*/
{	
	/* get function's name*/
	char cbfName[MAX_VAR_NAME];
	getCallbackName(func.Name(),cbfName);
	int isVoid = !strcmp(func.Type()->Name(),"void");
	char comma[] = {0,0,0};

	sprintf(patchBuf,"/* callback function receiving functions. */\n"), fputs(patchBuf, rserverCFile);
	for (int i=0; i<numClients; i++) {
		
		
		/* write return value and function name */	
		sprintf(patchBuf, "%s XRPC_CALLBACK_RECEIVER_%s_%s_%d(", func.Type()->Name(), curModule, cbfName, i), fputs(patchBuf,rserverCFile);
			
		/* write down function parameters */
		writeParamList(func,rserverCFile,TRUE);

		
		sprintf(patchBuf, ") {\n"), fputs(patchBuf,rserverCFile);
		
		/* write call to processing function */
		sprintf(patchBuf,"\t%sXRPC_PROCESS_CALLBACK_%s_%s(",(isVoid ? "" : "return " ),curModule, cbfName), fputs(patchBuf,rserverCFile);
		
		/* write parameters of processing function (if any) and enable comma */
		if (func.NArg()>0) {
			writeParamList(func,rserverCFile,FALSE);
			sprintf(comma,", ");
		}
		
		/* write the additional parameter: client ID */
		sprintf(patchBuf,"%s%d);\n}\n",comma,i), fputs(patchBuf,rserverCFile);	

	}
	sprintf(patchBuf, "\n"), fputs(patchBuf,rserverCFile);
	
	return;
}


/*---------------------------------------------------------------------------*/
static void genCBFcallToFunc
(
 G__MethodInfo& func /* callback function info */
 )
/*!<
  \Description: Writes actual call to callback function (within the callback processing function)
\*---------------------------------------------------------------------------*/
{

	TRACEMSG("genCBFcallToFunc: func.Name()= %s\n",func.Name());	

	int isVoid = !strcmp(func.Type()->Name(),"void");
	int sync = isCallbackSynchronous(func);

	/* get function's name*/
	char cbfName[MAX_VAR_NAME];
	getCallbackName(func.Name(),cbfName);
	
	/* string for result */
	char resString[16];
	if (!isVoid) {
		sprintf(resString,"remoteRes = ");
	}
	else {
		resString[0]='\0';
	}
	
	/* CLIENT SIDE*/

	/* write to log before call*/
	sprintf(patchBuf,"\n\tXDEBUG_TRACE1_0(\"client calling function: %s\\r\\n\");\n\n", cbfName), fputs (patchBuf, rclientCFile);

	/* call actual function */
	sprintf(patchBuf,"\t/* call actual function */\n"), fputs(patchBuf, rclientCFile);
	sprintf(patchBuf,"\t%s(%s_%s_clientTable[cb_client_id])(",resString,curModule,cbfName), fputs(patchBuf, rclientCFile);
	writeParamList(func,rclientCFile,FALSE);	
	sprintf(patchBuf,");\n\n"), fputs(patchBuf, rclientCFile);

	/* write to log after call*/
	if (!isVoid) { /* if function returns a value we print to the log the "remoteRes" */
		sprintf(patchBuf,"\n\tXDEBUG_TRACE1_1(\"client after calling function: %s, remoteRes= 0x%%x\\r\\n\", remoteRes);\n", cbfName), fputs (patchBuf, rclientCFile);
	}
	else {
		sprintf(patchBuf,"\n\tXDEBUG_TRACE1_0(\"client after calling function: %s\\r\\n\");\n", cbfName), fputs (patchBuf, rclientCFile);
	}

	/* SERVER SIDE */
	
	/* write to log before call*/
	sprintf(patchBuf,"\n\tXDEBUG_TRACE1_1(\"server calling function: %s, args len= %%d\\r\\n\", offset_);\n\n", cbfName), fputs (patchBuf, rserverCFile);
	
	/* call remote function via this module's server_send_event function */
	sprintf(patchBuf,"\t/* call remote function via server_send_event() */\n"), fputs(patchBuf, rserverCFile);
	sprintf(patchBuf,"\tres_ = XRPC_%s_server_send_event((int)offset_, funArgs, (int*)&replyArgsLen, funArgs, %d);\n\n",curModule, sync), fputs(patchBuf, rserverCFile);

	/* write to log after call*/
	if (sync) { /* synchronous callbacks, print replyArgsLen */
		sprintf(patchBuf,"\n\tXDEBUG_TRACE1_2(\"server after calling function: %s, res_= %%d, replyArgsLen= %%d\\r\\n\", res_, replyArgsLen);\n", cbfName), fputs (patchBuf, rserverCFile);
	}
	else {
		sprintf(patchBuf,"\n\tXDEBUG_TRACE1_1(\"server after calling function: %s, res_= %%d\\r\\n\", res_);\n", cbfName), fputs (patchBuf, rserverCFile);

	}
	sprintf(patchBuf,"\n\tif (res_ != XRPC_STATUS_OK) return %s;\n\n", (isVoid ? "" : "res_")), fputs(patchBuf, rserverCFile);
	
	return;
}


/*---------------------------------------------------------------------------*/
static void activateAllocSize
(
 FILE *serverFile /* The file in which we write */
 )
/*!<
  \Description: Activates the allocSize variable declaration.
  \	In genVarsDecl() function we still didn't know if we need this variable,
  \	so we left a comment as a placeholder and remembered the position.
  \ now we return to that position to activate allocSize!
  \
  \Note: the existing line at the placeholder must be longer than the string
  \	we write here, And any difference between the two must be whitespace!
  \	otherwise, we will end up getting junk...
\*---------------------------------------------------------------------------*/
{

	long cur; /* for current position */
	
	/* save current position and jump to placeholder */
	cur=ftell(serverFile);
	fseek(serverFile,allocSizePlaceholder,0);
	
	/* Declare allocSize in place of the placeholder */
	sprintf(patchBuf, "\tlong allocSize = 0;"), fputs(patchBuf, serverFile);
	
	/* restore current position */
	fseek(serverFile,cur,0);					
	
	return;
}

