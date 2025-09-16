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
*  Task/Module Name    : NDS Code Generator
*  File Name           :
*  Author              : Dooby H & Avi F
*  Originated          :
*
*  \PURPOSE: Implementation of NDScodeGenerator.h, with main function invoking
*            a specific generator requested by user.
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
static const char *FILE_NAME    =	"$Workfile: NDScodeGenerator.cpp $";
static const char *FILE_VERSION	=	"$Revision: 3 $";
/*#define BUILD_DATE __DATE__" " __TIME__*/

static const char *_ver_version_str = "@(#)NDScodeGenerator.cpp version 1.0";


/*****************************************************************************\
  \Constants
\*****************************************************************************/


/*****************************************************************************\
  \Variables
\*****************************************************************************/

char patchBuf[MAX_LINE+100]; /* patch string for fprintf crash (used as a buffer for fprintf)*/


/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

static void  createInputFilesList(char *includeFilesList);


/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/*---------------------------------------------------------------------------*/
static int main
(
 int argc,   /* number of arguments in command line */
 char **argv /* program input: argv[1] - file listing all header files (each line is a file name.) 
                               argv[2] - output directory 
							   argv[3 and up] - names of specific generators to be invoked */
)
/*!<
  \Description: Main program: Invokes processing of input files.
  \							  Calls specified generators to create output files.
  \Returns: exit status - success (0).
\*---------------------------------------------------------------------------*/
{
	/* check input syntax*/
	if (argc < 2 || argv[2] == NULL || argv[2][0] == '\0')
	{
		ERRMSG("usage: %s  file_of_h_files  out_directory_name\n", argv[0]);
		exit(-1);
	}
	
	/* print start message */
	OUTMSG("*************************************************\n");
	OUTMSG("* %s\n",_ver_version_str);
	OUTMSG("* (C) 2005 NDS Ltd.\n");
	OUTMSG("*************************************************\n\n");
	
	/* set output directory */
	sprintf(outDirName,argv[2]);
	
	/* set input files */
	createInputFilesList(argv[1]);
	

	/* loop over names of generators and invoke them */
	for (int i=3; i<argc; i++) {
		G__loadfile(argv[i]);
		runGenerator();
		G__unloadfile(argv[i]);
	}

	
	/* print end message */
	OUTMSG("\n\nNDScodeGenerator has completed file generation!\n\n");
	OUTMSG("*************************************************\n\n");
	
	
	/* exit successfully */
	exit (EXIT_SUCCESS);
}

/*===========================================================================*/
void removeWhiteSpace(char *str)
{
	int readIndex=0;
	int writeIndex=0;

	while (str[readIndex]) {

		if( !(str[readIndex]==' '  ||
			  str[readIndex]=='\n' ||
			  str[readIndex]=='\t' ||
			  str[readIndex]=='\r' ||
			  str[readIndex]=='\f')) { /* case of NOT whitespace */
			str[writeIndex]=str[readIndex];
			writeIndex++;
		}
		
		readIndex++;
	}
	str[writeIndex] = '\0';

	return;
}


/*===========================================================================*/
void convertToLowerCase(char *str)
{
	while (*str=tolower(*str)) {
		str++;
	}

	return;
}


/*===========================================================================*/
int countStars(char *str)
{
	int res=0;
	
	while (*str) {	
		if (*str=='*') {
			res++;
		}
		*str++;
	}

	return res;	
}


/*===========================================================================*/
int startsWith(char *str, char *prefix)
{	
	return (strstr(str,prefix)==str);
}


int startsNotWith(char *str, char *prefix)
{	
   if(strstr(str,prefix)!=NULL){
   	//return TRUE if prefix is NOT in the beggining of str and 0 (FALSE) if str begins with prefix
      return (strncmp(strstr(str,prefix),str,strlen(prefix)));
   }
   // prefix isn't in str at all
   return 1;
}



/*===========================================================================*/
int endsWith(char *str, char *suffix)
{	
	char *begin = str + strlen(str) - strlen(suffix);	
	return ((begin<str) ? FALSE : (!strcmp(begin,suffix)));		
}


/*===========================================================================*/
void replaceStr(char *source, char *strReplace, char *newStr)
{
	char buf[MAX_LINE];
	int place=0;
	char *pArrow=strstr(source,strReplace);
    if (pArrow) {
		char *temp=source;
		while (pArrow) {
				strncpy(buf+place,temp,pArrow-temp);
				place+=(pArrow-temp);
				strncpy(buf+place,newStr,strlen(newStr));
				place+=strlen(newStr);
				temp=pArrow+strlen(strReplace);
				pArrow=strstr(temp,strReplace);
		}
		strcpy(buf+place,temp);
		strcpy(source,buf);
	}

	return;
}


/*===========================================================================*/
void getModuleName(const char *fullPath, char *res) 
{

	
	/* find beginning of file name: after last "/" or "\" */
	char *bStr = (char*)fullPath;
	for (int i=0; fullPath[i]; i++) {	
		if ((fullPath[i]=='\\')||(fullPath[i]=='/')) {
			bStr = fullPath+i+1;
		}
	}

	sprintf(res,bStr); /* copy file name */
	
	/*truncate the file suffix*/
	if(bStr=strstr(res,".")) {
		*bStr='\0';
	}
	
	return;
}


/*===========================================================================*/
int isFuncCallbackDef(char *funcName)
{
	return endsWith(funcName,"_CBFUNC");
}


/*===========================================================================*/
int isFuncRegisterCallback(G__MethodInfo& func)
{
	int res = FALSE;            /* Return value. */

	G__MethodArgInfo arg(func); /* Iterator over function's arguments. */
	
	/* 
		Iterate over function's arguments and return true if one of them is
		a callback.
	*/
	while (arg.Next()) {
		if (isArgCallback(arg.Name())) {
			res=TRUE;
			break;
		}
    }	

	return res;
}


/*===========================================================================*/
int getNumClients(char* argName)
{	
	/*
		explanation: argName is of the form "_CALLBACK_numClients_^arg".
		we wish to extract the "numClients" part, convert to int and return.
	*/

	char *begin;
	char *end;
	char argSizeStr[MAX_VAR_NAME]; /* string for result */
	sprintf(argSizeStr,argName);
	
	/*get the pointer to beginning of 'numClients', right after "^CALLBACK_"*/
	if (strstr(argSizeStr,"^CALLBACK^")) {
        return DEFAULT_CB_NUMCLIENTS;
	}
	else if (begin = strstr(argSizeStr,"^CALLBACK_")) {
        begin = begin + 10;
	}
    else { /* argument is not a callback! */
		ERRMSG("getNumClients: illegal argument: %s, is not specified as a callback\n",argSizeStr);
        return 0;
    }
    
	/* get pointer to end of writing */
	if(!(end = strstr(begin,"^"))) {
		ERRMSG("getNumClients: illegal tag: %s, CALLBACK comment not followed by '^'!\n",argSizeStr);
        return 0;
	}
	
	/* write the parameter value starting from beginning of this string*/
	int i=0;
	while (begin!=end) {
		
		argSizeStr[i] = (*begin);
		
		begin++;
		i++;
	}
	argSizeStr[i] = '\0'; /* null term*/

    return atoi(argSizeStr);
}


/*===========================================================================*/
char *getArgName(char *varName)
{
	/*
		Explanation: The arguments of functions from the input APIs are either of form:
		"arg" or "comment^^arg".  In either case we return 'arg' part.
	*/
	char *name = strstr(varName,"^^");
    
	return (name ? (name+2) : varName);
}


/*===========================================================================*/
void getCallbackName(char *funcName, char *res)
{
	/* Truncates the "_CBFUNC" suffix from the name of the function */
	sprintf(res, funcName);
	res[strlen(res)-7]='\0';

	return;
}


/*===========================================================================*/
int argHasComment(char *argName, char *comment)
{
	return (comment[0] ? strstr(argName,comment) : strstr(argName,"^"));	
}


/*===========================================================================*/
int isArgDirectionIN(char *varName)
{

	/* check if argument is explicitly IN  */
	if (argHasComment(varName,"^IN")) { 
		return TRUE;
	}
    
	/* not explicitly IN. return false only if explicitly OUT */
    return (!isArgDirectionOUT(varName));	
}


/*===========================================================================*/
int isArgDirectionOUT(char *varName)
{   
	return argHasComment(varName,"^OUT");
}


/*===========================================================================*/
int isArgSizeNullTerminated(char *varName)
{
	return argHasComment(varName,"^SIZENULL");
}


/*===========================================================================*/
int isArgSizeVarName(char *varName)
{
	return argHasComment(varName,"^SIZEPARAM");
}


/*===========================================================================*/
int isArgSizeConstant(char *varName)
{
    /* check if varName has SIZECONST comment in it */
	if (argHasComment(varName,"^SIZECONST")) {
        return TRUE;
	}
	
	/* size is not explicitly defined as constant. However, if it is neither
		null-terminated nor param-size, it is constant by default. */
	return (!isArgSizeVarName(varName) && !isArgSizeNullTerminated(varName));
}


/*===========================================================================*/
int isArgCallback(char *varName)
{	
	return argHasComment(varName,"^CALLBACK");
}


/*===========================================================================*/
int isArgHandle(char *varName)
{	
	return argHasComment(varName,"^HANDLE");
}


/*===========================================================================*/
int isArgPointerToHandle(char *varName, char *typeName)
{	
	/*
		Three cases where argument is a pointer to a handle
         (I)  someType** arg
		 (II) myHandle*  arg  (where 'myHandle' IS a pointer type)
		 (III) void**
	*/

	TRACEMSG("isArgPointerToHandle: arg=%s,type=%s\n",varName,typeName);
	
	int stars = countStars(typeName); /* count that in the true type there is only one '*' signifying a handle. */
	
	/*  
	check for void**. 
	since void* is treated as a handle, void** is always a pointer to a handle 
	*/
	char temp[MAX_TYPE_NAME];
	sprintf(temp,typeName);
	removeConst(temp);
	removeWhiteSpace(temp);
	if (!strcmp(temp,"void**")) {
		return TRUE;
	}

	
	/* check if an explicit handle */
	if(!isArgHandle(varName)) {	
		return FALSE;
	}	
	
	/* case (I) */
	if(stars==2) { 
		return TRUE;
	}
	
	/* check for case (II) */
	if(!myOwnFather(typeName)) {
		
		/* 
		  To the number of stars we counted we need to add the number of stars in the father type.
		  This is because CINT tells us the true type of "XSTRING*" is "char*" rather than the correct "char**"
		*/
		char t[MAX_TYPE_NAME];	
		sprintf(t,typeName);
		G__TypeInfo typeInfo(t);
		
		stars += countStars(typeInfo.TrueName());
	}

	return (stars==2);
}


/*===========================================================================*/
int isArgSizeGlobal(char *varName)
{
    return argHasComment(varName,"^GLOBAL");
}


/*===========================================================================*/
int isTypeSizeNullTerminated(char *typeName)
{
    char testType[MAX_TYPE_NAME];
	sprintf(testType,"%s%s","_SIZENULL_",typeName);
	
	G__TypeInfo ti((const char*)testType);

	return ti.IsValid();	
}


/*===========================================================================*/
int isTypeVoidPointer(char *typeName)
{
	char temp[MAX_TYPE_NAME];
	sprintf(temp,typeName);
	removeConst(temp);
	removeWhiteSpace(temp);
	
	return (!strcmp(temp,"void*"));
}


/*===========================================================================*/
void getArgSizeStr(char* varName, char* argSize)
{   
	/*
		Explanation, there are 4 cases:
		1) '^SIZEPARAM_size^^arg'  - set argSizeStr to 'size'
		2) '^SIZECONST_size^^arg'  - set argSizeStr to 'size'
		3) 'arg' and equivalents   - set argSizeStr to "1"
		4) other cases             - return -1
	*/

	char *begin;
	char *end;
	
	/*pointer to beginning of writing*/
    if (begin = strstr(varName,"^SIZEPARAM")) {
        begin = begin + 11;
	}
    else if (begin = strstr(varName,"^SIZECONST")) {
        begin = begin + 11;
	}
	else if (begin = strstr(varName,"^SIZENULL")) { /* no argument size in string name */
		sprintf(argSize,"XOBJECT_NULLTERM_ARRAY");
		return;
	}
    else
		{ /* constant size 1*/
		sprintf(argSize,"1");
        return;
    }
    
	/* get pointer to end of writing */
	if(!(end = strstr(begin,"^"))) {
		ERRMSG("Error: illegal tag: %s, no '^' after SIZECONST/SIZEPARAM!\n",varName);
		exitError();
	}

	if(end==begin) {
		ERRMSG("Error: illegal tag: %s, no size specified after SIZECONST/SIZEPARAM!\n",varName);
		exitError();
	}

	/* write the parameter value starting from beginning of this string*/
	int i=0;
	while (begin<end) {
		
		argSize[i] = (*begin);
		
		begin++;
		i++;
	}
	argSize[i] = '\0'; /* null term*/
	
    return;
}


/*===========================================================================*/
int isBasicType(char* typeName)
{
    TRACEMSG("\nisBasicType : check type %s \n",typeName);
    if (
		/*check basic types*/
		!strcmp(typeName,"char") || 
		!strcmp(typeName,"unsigned char") ||
        !strcmp(typeName,"short") ||
        !strcmp(typeName,"unsigned short") ||
        !strcmp(typeName,"long") ||
        !strcmp(typeName,"unsigned long") ||
        !strcmp(typeName,"int") ||
		!strcmp(typeName,"unsigned int") ||
		!strcmp(typeName,"void") ||
        
		/* we also check shortened versions of type names (which we use in some cases) */
		!strcmp(typeName,"unsignedchar") ||
        !strcmp(typeName,"unsignedshort") ||
        !strcmp(typeName,"unsignedlong") ||
		!strcmp(typeName,"unsignedint")
		) {
            return TRUE;
	}

    /* not a basic type */
	return FALSE;	
}


/*===========================================================================*/
int addTypeToList(char* typeName)
{	
	TRACEMSG("addTypeToList : request to add %s\n",typeName);


	char structFundName[MAX_TYPE_NAME]; /* a clean version of the type name */
	sprintf(structFundName, typeName); 
	
	/* clean type name */
    removeConst(structFundName);
	replaceStr(structFundName,"*","");
    
	/* no need to add basic types */
	if(isBasicType(structFundName)) {
		return FALSE;
	}
    
	/* check if struct list is full */
	if (structLastIndex >= MAX_STRUCTS) {
        ERRMSG("addTypeToList : type list full can't add type %s \n",structList[structLastIndex]);
        return -1;
    }
	
	/* check if the struct was already added to the list */
	int i=0;
    while ((strcmp(structList[i],structFundName)) && (i <= structLastIndex)) {
		i++;
	}
	if (strcmp(structList[i],structFundName)) {
        /* add struct */
		sprintf(structList[structLastIndex],structFundName);
        TRACEMSG("addTypeToList : added struct %s \n",structList[structLastIndex]);
        structLastIndex++;
		return TRUE;

    }

    return FALSE;
}


/*===========================================================================*/
void addFuncsTypesToList(G__MethodInfo& func) {
	
	TRACEMSG("addFuncsTypesToList: func.Name()=%s\n",func.Name());
		
	char typeName[MAX_TYPE_NAME];
	
    G__MethodArgInfo arg(func);
	
	/* add function's parameter's types */
	while (arg.Next()) {
		
		sprintf(typeName,arg.Type()->Name());

		TRACEMSG("addFuncsTypesToList: typeName= %s\n", typeName);
        
		/* do not add callbacks and handles */
		if (isArgHandle(arg.Name()) || isArgCallback(arg.Name())) {
			continue;
		}
		
		/* add the type */
		addTypeToList(typeName);
		
    }
	
	/* add function return value type*/
	sprintf(typeName,func.Type()->Name());
	addTypeToList(typeName);

	return;
}


/*===========================================================================*/
int checkFunctionLegality(G__MethodInfo& func)
{
	int res = 1;
	char funcType[MAX_TYPE_NAME];
	char errorMessage[MAX_TYPE_NAME];
	char argName[MAX_VAR_NAME];
	char argType[MAX_TYPE_NAME];
	sprintf(funcType, func.Type()->Name());


	/* check return value is not a pointer (void pointers are OK though) */
	if (strstr(funcType,"*") && isTypeVoidPointer(funcType)) {
		ERRMSG("Warning: '%s %s' in %s - pointer return values not supported! May cause memory leak.\n", funcType, func.Name(), func.FileName());
		if (res) {res=-1;} /* change res to 'warning' only if it is not 'error' */
	}
	if(countStars(funcType)>=2) {
		ERRMSG("Error - function '%s' in %s: invalid return type %s - too many '*'\n",func.Name(),func.FileName(),funcType);
		exitError();
	}

	/* check legality of parameters */
	G__MethodArgInfo arg(func);

	while(arg.Next()) {
		
		sprintf(argName,arg.Name());
		sprintf(argType,arg.Type()->Name());
		
		if(!checkArgLegality(argName,argType,errorMessage)) {

			ERRMSG("Error - function '%s' in %s:\n",func.Name(),func.FileName());
			ERRMSG(errorMessage);
			exitError();
		}
		
	}

	return res;
}


/*===========================================================================*/
int checkStructLegality(G__ClassInfo& cls)
{
	
	TRACEMSG("checkStructLegality: Name=%s\n",cls.Name());
	int res = 1;
	
	char errorMessage[MAX_TYPE_NAME];
	char argName[MAX_VAR_NAME];
	char argType[MAX_TYPE_NAME];
	


	G__DataMemberInfo dat(cls);/* info about our struct's data members*/ 
	
	while(dat.Next()) {
		
		sprintf(argName,dat.Name());
		sprintf(argType,dat.Type()->Name());
		TRACEMSG("checkStructLegality: argument => argName=%s, argType=%s\n",argName,argType);
		
		/*check that the subtype has a tag.  i.e. "father::son" and not "father::" */
		char *st = argName;
		int indx = strlen(st);
		/* if it's an untagged subtype -- increase counter */
		if(st[indx-1]==':' && st[indx-2]==':') {		
			ERRMSG("Error - with type '%s' in %s:\n struct with an untagged sub-type!\n",cls.Fullname(),cls.FileName());
			ERRMSG(errorMessage);
			exitError();
		}

		if(!checkArgLegality(argName,argType,errorMessage)) {

			ERRMSG("Error - with type '%s' in %s:\n",cls.Fullname(),cls.FileName());
			ERRMSG(errorMessage);
			exitError();
		}

		if(isArgCallback(dat.Name())) {
			ERRMSG("Error - with type '%s' in %s:\n %s is a callback within a struct!\n",cls.Fullname(),cls.FileName(),dat.Name());
			exitError();
		}
		
	}

	return res;
}


/*===========================================================================*/
int checkArgLegality(char *argName, char *argType, char *errorMessage)
{
	
	TRACEMSG("checkArgLegality: argName=%s, argType=%s\n",argName,argType);

	/* check if argument's type has too many '*' in type name */
	int numStars = countStars(argType);
	if(numStars > 2) { /* check if '***' and up!!!  */
		sprintf(errorMessage,"'%s %s' - too many '*' in type name!\n", argType, getArgName(argName));
		return FALSE;
		
	}
	else if (numStars==2) {
		if (!isArgPointerToHandle(argName,argType)) { /* if it's a void or handle: "**" is OK. */
			
			/*ALL OTHER CASES POINTER TO POINTER forbidden*/
			sprintf(errorMessage,"'%s %s' - pointer to pointer forbidden! (unless it's a handle)\n", argType, getArgName(argName));
			return FALSE;
		}
	}		
	
	/* get type's property */
	char t[MAX_TYPE_NAME];
	sprintf(t,argType);
	G__TypeInfo typeInfo(t);	
	long property = typeInfo.Property();

	/* commented parameters */
	if (argHasComment(argName,"")) {

		/* must be pointer - or typedef to a pointer */
		if(!((property&G__BIT_ISPOINTER) || strstr(argType,"*"))) {
			sprintf(errorMessage,"'%s %s' a parameter which is not a pointer cannot have an RPC comment!\n", argType, getArgName(argName));
			return FALSE;
		}

		/* OUT parameter may not be SIZENULL without also being SIZECONST */
		if (isArgDirectionOUT(argName) && isArgSizeNullTerminated(argName) && !isArgSizeConstant(argName)) {
			sprintf(errorMessage,"'%s' is OUT SIZENULL, must have SIZECONST as well!\n", getArgName(argName));
			return FALSE;
		}

		/* parameter may not be SIZEPARAM and SIZECONST */
		if (isArgSizeVarName(argName) && isArgSizeConstant(argName)) {
			sprintf(errorMessage,"'%s' is both SIZECONST and SIZEPARAM, choose one of the two!\n", getArgName(argName));
			return FALSE;
		}

		/* parameter may not be SIZEPARAM and SIZENULL */
		if (isArgSizeNullTerminated(argName) && isArgSizeVarName(argName)) {
			sprintf(errorMessage,"'%s' is both SIZEPARAM and SIZENULL, choose one of the two!\n", getArgName(argName));
			return FALSE;
		}

		/* OUT parameter may not be "void*" */
		if (isArgDirectionOUT(argName) && isTypeVoidPointer(argType)) {
			sprintf(errorMessage,"'%s %s' a 'void*' is not a valid type for an OUT parameter!\n", argType,getArgName(argName));
			return FALSE;
		}

		/* a handle may not be SIZECONST, OUT, SIZEPARAM or SIZENULL (only a pointer to a handle may be)*/
		//TRACEMSG("argName= %s, argType= %s, badType= %s, stars= %d, OUT= %d, CONST= %d, NULL = %d, PARAM=%d\n", argName,arg.Type()->Name(),badType,countStars(badType),isArgDirectionOUT(argName),argHasComment(argName,"^SIZECONST"),isArgSizeNullTerminated(argName),isArgSizeVarName(argName));
		if((isArgHandle(argName) && (!isArgPointerToHandle(argName,argType))) && /* check that it's a handle and not a handle-pointer */
			(isArgDirectionOUT(argName) || argHasComment(argName,"^SIZECONST") || isArgSizeNullTerminated(argName) || isArgSizeVarName(argName))) {
			sprintf(errorMessage,"'%s %s' a HANDLE may NOT be: OUT,SIZENULL,SIZECONST nor SIZEPARAM! (unless it's a pointer to handle)\n", argType,getArgName(argName));
			return FALSE;
		}
	}

	/* pointer with no comment whatsoever - error */
	if(strstr(argType,"*") && (!argHasComment(argName,"")) && !isTypeVoidPointer(argType)) {
		sprintf(errorMessage,"'%s %s' is a pointer without any RPC comment!\n", argType, getArgName(argName));
		return FALSE;		
	}

	return TRUE;

}


/*===========================================================================*/
void printFileHeader(FILE *outFile,  char *fileName, char *description, char* generatorName)
{
	
	sprintf(patchBuf,"/*****************************************************************************\\\n"), fputs(patchBuf, outFile);
	sprintf(patchBuf,"  Copyright (C) 2005  : NDS Ltd.\n\n"), fputs(patchBuf, outFile);
	sprintf(patchBuf,"  P R O P R I E T A R Y        C O N F I D E N T I A L\n\n"), fputs(patchBuf, outFile);
	sprintf(patchBuf,"  The copyright of this document is vested in NDS Ltd. without whose prior\n"), fputs(patchBuf, outFile);
	sprintf(patchBuf,"  written permission its contents must not be published,adapted\n"), fputs(patchBuf, outFile);
	sprintf(patchBuf,"  or reproduced in any form or disclosed or issued to any third party.\n\n"), fputs(patchBuf, outFile);
	sprintf(patchBuf,"  ===========================================================================\n"), fputs(patchBuf, outFile);
	sprintf(patchBuf,"  \Implementation details:\n"), fputs(patchBuf, outFile); 
	sprintf(patchBuf,"    %s\n",description), fputs(patchBuf, outFile); 
	sprintf(patchBuf,"  ===========================================================================\n\n"), fputs(patchBuf, outFile);
	sprintf(patchBuf,"  File name:\n"), fputs(patchBuf, outFile); 
	sprintf(patchBuf,"	  %s\n\n",fileName), fputs(patchBuf, outFile);
	sprintf(patchBuf,"  This file was generated by:\n"), fputs(patchBuf, outFile); 
	sprintf(patchBuf,"    %s\n\n",generatorName), fputs(patchBuf, outFile);
	sprintf(patchBuf,"\\*****************************************************************************/\n\n\n"), fputs(patchBuf, outFile);
	
	return;
}


/*===========================================================================*/
void printSectionHeader(char *message, FILE *outFile)
{
	sprintf(patchBuf, "\n\n/*****************************************************************************\\\n"), fputs(patchBuf, outFile);
    sprintf(patchBuf, "\\%s\n",message), fputs(patchBuf, outFile);
    sprintf(patchBuf, "\\*****************************************************************************/\n\n"), fputs(patchBuf, outFile);
	
	return;
}


/*===========================================================================*/
void createModuleCallbackList(char *moduleName)
{	
	TRACEMSG("createModuleCallbackList: moduleName= %s\n",moduleName);
	
	G__MethodInfo func;
	char moduleNameLower[MAX_VAR_NAME];
	char argName[MAX_VAR_NAME];
	char typeName[MAX_TYPE_NAME];
	char funcModule[MAX_FILE_NAME];
	cbfLastIndex = 0; /* initialize number of callbacks */
	
	sprintf(moduleNameLower,moduleName);
	convertToLowerCase(moduleNameLower);
					  
	/* 
		iterate over all functions.  If a function receives a callback as a parameter, add
		that callback to the list.
		Also: if and when the first callback is found for this module - create the callback def file.
	*/
	while(func.Next()) {
		
		/* get function's module name in lower-case */
		getModuleName(func.FileName(), funcModule);
		convertToLowerCase(funcModule);

		/* check if this function belongs to the current module. */
		if (!strcmp(funcModule,moduleNameLower)) {
		
			/*iterate through function's parameters*/
			G__MethodArgInfo arg(func);

			while(arg.Next()) {
								
				sprintf(argName,arg.Name());
				
				if(isArgCallback(argName)) {
					
					int numClients = getNumClients(argName);

					/* add this callback to the list */
					sprintf(typeName,arg.Type()->Name());
					addCallbackToList(typeName,numClients);
				}
			}
		}
	}
	
	return;
}


/*===========================================================================*/
int addCallbackToList(char* typeName, int numClients)
{	
	TRACEMSG("addCallbackToList : request to add %s \n",typeName);
    int i=0;
    char typeFundName[MAX_TYPE_NAME];

    sprintf(typeFundName, typeName);
    
	removeConst(typeFundName);

    
	/* check if list is full */
	if (cbfLastIndex >= MAX_CALLBACKS) {
        ERRMSG("addCallbackToList : out of memory cant add callback %s \n",typeName);
        return -1;
    }
	
	/* check that callback has an info-function (has a typedef) */
	G__MethodInfo func;
	getCallbackInfo(func, typeName);
	checkFunctionLegality(func);

	/* check if the callback was already added to the list */
    while ((strcmp(cbfList[i],typeFundName)) && (i <= cbfLastIndex)) { 
		i++;
	}
    if (strcmp(cbfList[i],typeFundName)) {

		/* add callback to lists */
        sprintf(cbfList[cbfLastIndex],typeFundName);
		cbfNumClients[cbfLastIndex] = numClients;


        TRACEMSG("addCallbackToList : added callback %s \n",cbfList[cbfLastIndex]);
        cbfLastIndex++;

		return TRUE;

    }

    return FALSE;
}


/*===========================================================================*/
void writeParamList(G__MethodInfo& func, FILE *outFile,	int writeType)
{	

	/* TRACEMSG("writeParamList: func.Name()= %s\n", func.Name()); */
	
	
	/* helper strings to add additional delimiters if needed: */
	char comma[] = {0,0,0};
	char* paramType;
	
	/* write down function parameters */
	G__MethodArgInfo arg(func);		
	while(arg.Next()) { /* parameter list was found */

		/* sets paramType to either proper type name or empty string */
		paramType = writeType ? arg.Type()->Name() : "";
		
		/* now print the parameter */
		sprintf(patchBuf, "%s%s %s", comma, paramType, getArgName(arg.Name())), fputs(patchBuf,outFile);
		
		/* reset helper strings */
		sprintf(comma,", ");				
	}
	
	/* default: no parameters*/
	return;
}


/*===========================================================================*/
void getCallbackInfo(G__MethodInfo& func, char *cbfName)
{
	char tempName[MAX_VAR_NAME];
	int foundFunc=FALSE;
	
	sprintf(tempName,"%s_CBFUNC",cbfName);
	replaceStr(tempName,"*","");

	while(func.Next()) {
	
		/* check that we have found this callback info function */
		if (!strcmp(func.Name(),tempName)) {
			foundFunc=TRUE;
			break;
		}
	}
	if(!foundFunc) {
		ERRMSG("Error: unidentified callback - %s, (make sure typedef has proper RPC comments)\n",cbfName);
		exitError();
	}

	return;
}


/*===========================================================================*/
int isCallbackSynchronous(G__MethodInfo& func)
{
	
	/* EXPLICITLY DEFINED */
	
	char testType[MAX_TYPE_NAME];	
	
	/* (1) check if function is explicitly asynchronous */
	sprintf(testType,"%s%s","_ASYNC_",func.Name());
	getCallbackName(testType,testType);
	G__TypeInfo ti1((const char*)testType);
	if (ti1.IsValid()) {
		return FALSE;
	}
	
	/* (2) check if function is explicitly synchronous */
	sprintf(testType,"%s%s","_SYNC_",func.Name());
	getCallbackName(testType,testType);
	G__TypeInfo ti2((const char*)testType);
	if (ti2.IsValid()) {
		return TRUE;
	}
		

	/* IMPLICITLY DEFINED */

	/* (1) function has a return value (synchronous) */
	if (strcmp(func.Type()->Name(),"void")) {
		return TRUE;
	}
	
	/* (2) function has an out parameter (synchronous) */
	G__MethodArgInfo arg(func);
	
	while(arg.Next()) {
		if(isArgDirectionOUT(arg.Name())) {
			return TRUE;
		}
	}	
	
	/* function returns no values -> asynchronous */
	return FALSE;
}


/*===========================================================================*/
int myOwnFather
(
 const char* typeName
)
{
	
	char trueName[MAX_TYPE_NAME];
	sprintf(trueName,typeName);
	TRACEMSG("myOwnFather: %s\n",typeName);
	
	G__TypeInfo ti(trueName);
	
	/*create two typenames: father and son, where son is original, and father is the TrueName() of son*/
	char son[MAX_TYPE_NAME];
	char father[MAX_TYPE_NAME];

	
	sprintf(son,typeName);
	

	sprintf(father,ti.TrueName());

	replaceStr(son,"*","");
	removeConst(son);
	
	replaceStr(father,"*","");
	removeConst(father);
	
	/* return whether son equals father */
	return (!strcmp(son,father));

}


/*===========================================================================*/
char* removeConst(char *typeName)
{	
	char temp[MAX_TYPE_NAME];
	int len=strlen[typeName];
	
	/* if string is too short to include "const" and a space and a type name*/
	if(len<7) {
		return;
	}
	
	int tokenBegin=TRUE;
	int began = FALSE;
	int i=0;
	int j=0;
	while (typeName[i]) {
		
		/* found "const" */
		if( tokenBegin && (i<=(len-5)) &&
			startsWith((typeName+i),"const") &&
			(typeName[i+5]==0 || typeName[i+5]=='*' || typeName[i+5]==' ')) {
			
			i=i+5; /* skip the word const */
			continue;
		}
		
		/* don't copy whitespace at beginning of string*/
		if(!began && typeName[i]==' ') {
			i++;
			continue;
		}

		temp[j]=typeName[i];
		began=TRUE;
		tokenBegin = (typeName[i]=='*' || typeName[i]==' '); 
		i++;
		j++;
	}
	temp[j]=0;
	
	/*remove trailing whitespace at end of type name*/
	char *endptr = temp + (strlen(temp)-1);
	while (*endptr==' ' && endptr!=temp) {
		*endptr=0;
		endptr--;
	}
	

	sprintf(typeName,temp);

	return typeName;

}


/*===========================================================================*/
void addPrefixToType(char *typeName)
{	
	char trueName[MAX_TYPE_NAME];
	sprintf(trueName,typeName);
	G__TypeInfo ti(trueName);
	long property = ti.Property();
	
	TRACEMSG("addPrefixToType: typeName= %s, property=0x%x\n", typeName, property);	
	

	if(myOwnFather(typeName)) {
	
		/* allthough typedefs are not basic structs, we add the prefix 
			since we assume that if a type is it's own father, it's not a typedef*/
	
		if(property & G__BIT_ISTYPEDEF) {
			ERRMSG("Warning: assuming %s is an original type and not a typedef!\n",typeName);
		}
		
		char temp[MAX_TYPE_NAME];
		sprintf(temp,typeName);

		if (property & G__BIT_ISENUM) {
			sprintf(typeName, "%s %s","enum",temp);

		#if defined XAPP_PROJECT_XTV6	  
			if (!startsNotWith(temp, "_")){
			    strcpy(typeName,(temp+1));
			}
		#endif
			
		}
		else if (property & G__BIT_ISSTRUCT) {
			sprintf(typeName, "%s %s","struct",temp);
			
		#if defined XAPP_PROJECT_XTV6	  
			if (!startsNotWith(temp, "_")){
			    strcpy(typeName,(temp+1));
			}
		#endif
		
		}
		else if (property & G__BIT_ISUNION) {
		 sprintf(typeName, "%s %s","union",temp);
		}	
	}

	return;
}


/*===========================================================================*/
void createTypesList()	
{
	
	TRACEMSG("\n\ncreateTypesList: begin creating list of types\n");
	char funcModule[MAX_VAR_NAME];
	char moduleNameLower[MAX_VAR_NAME];
	structLastIndex = 0; /* initialize number of structs */
	G__MethodInfo func;
	
	/* iterate through all functions loaded into cint.  process those which belong
		to one of our modules. */
	while(func.Next()) {
		
		/* get function's module name in lower-case */
		getModuleName(func.FileName(), funcModule);
		convertToLowerCase(funcModule);

		/* check if this function belongs to one of our modules */
		for (int i=0; i<numIncludeFiles; i++) {
		
			/* get module name in lower case */
			getModuleName(includeFiles[i],moduleNameLower);
			convertToLowerCase(moduleNameLower);


			/* check if function belongs to module */
			if (!strcmp(funcModule,moduleNameLower)) {
				
				/* found a match: add function's types to list. */
				addFuncsTypesToList(func);
				break; /* from for loop */			
			}		
		}
	}

	/* 
	now for each type added to the list - add it's sons. 
	Note: "structLastIndex" grows during the iteration.
	Note: sons are added in a "breadth" first manner (not "depth" first), 
			to avoid many levels of recursion and consequential CINT crash.
	*/
	for (int i=0; i<structLastIndex; i++) {
		
		char typeName[MAX_TYPE_NAME];
		char typeTrueName[MAX_TYPE_NAME];
		char sonType[MAX_TYPE_NAME];
		
		sprintf(typeName,structList[i]);

		G__TypeInfo ti(typeName);
		long property = ti.Property();
		sprintf(typeTrueName,ti.TrueName());

		TRACEMSG("createTypeList: about to check if struct or typedef -> type= %s property= 0x%x\n",typeName,property); 

		/* case of typedef - add original (father type) */
		if (property & G__BIT_ISTYPEDEF && !myOwnFather(typeName)) {
			TRACEMSG("createTypesList: %s typedef to a different type\n",typeName);
			if (countStars(typeTrueName) >=2) {
				ERRMSG("Error: '%s' - too many '*' in type name!\n",typeTrueName);
				exitError();
			}
			addTypeToList(typeTrueName);
		}
	
		/* case of a struct: add it's members to the list */
		else if (property & G__BIT_ISSTRUCT) {
			
			TRACEMSG("createTypesList: %s is a struct\n",typeName);
			
			/* get class info about our struct*/
			G__ClassInfo cls(typeTrueName); 
			
			/* check the struct is legal */
			checkStructLegality(cls);
			
			G__DataMemberInfo dat(cls);  /* info about our struct's data members*/
			
			/* iterate over all the sons of the struct */
			while (dat.Next()) {

				sprintf(sonType,dat.Type()->Name());
	
				TRACEMSG("createTypesList: requesting to add son of %s -> %s\n",typeName,sonType);
				
				/* do not add a handle */
				if(isArgHandle(dat.Name())) {
					continue;
				}

				/* add member's son type to list */
				addTypeToList(sonType);
			}
		}
		else if (property & G__BIT_ISUNION) { /* at this point we do not add a union's sons */
			
			ERRMSG("Warning: '%s' - unions not fully supported! (unexpected results if the union has pointers)\n",typeName);
		}
	}

	return;
}


/*===========================================================================*/
int exitError()
{
	/* print exit message */
	ERRMSG("Error: NDScodeGenerator is exiting without completing generation!!!\n\n");

	/* exit with failure */
	exit (EXIT_FAILURE);
}


/*---------------------------------------------------------------------------*/
static void createInputFilesList
(
 char *includeFileList /* name of file with list of include files*/
 )
/*!<
  \Description: Fills the struct "includeFiles" with the files listed in the input. 
\*---------------------------------------------------------------------------*/
{
	FILE *incFile;
	char line[MAX_LINE];
	char name[MAX_FILE_NAME];

	/* read include files names */
	if ( (incFile  =  fopen(includeFileList,"r")) == NULL )
	{
		ERRMSG("could not open file: '%s'\n", includeFileList);
		exitError();
	}

	/* iterate over all the file names */
	numIncludeFiles=0;
	while (!feof(incFile)) {

		if (fgets(line, MAX_LINE, incFile) == NULL) {
			break;
		}
		
		/* remove whitespace from line */
		removeWhiteSpace(line);

		if(strlen(line)==0) { /* ignore empty lines */
			continue;
		}

		/*load file in cint*/
		TRACEMSG("Loading %s ...\n", line);
		int loadStatus = G__loadfile(line);
		
		/*error loading file*/

		switch (loadStatus) { 
			
			case 0: /* G__LOADFILE_SUCCESS */
				
				/* Add file to list and increase file count */
				sprintf(includeFiles[numIncludeFiles],line);
				numIncludeFiles++;
				
				TRACEMSG("file '%s' loaded successfully\n",line);
				break;	
			
			case 1: /* G__LOADFILE_DUPLICATE */
				ERRMSG("file '%s' already loaded\n",line);
				break;
			case -1: /* G__LOADFILE_FAILURE */
				ERRMSG("failure loading file '%s'\n",line);
				exitError();
			case -2: /* G__LOADFILE_FATAL */
				ERRMSG("fatal error loading file '%s'\n",line);
				exitError();
			default:
				ERRMSG("unknown failure loading file '%s'\n",line);
				break;
		}
	}
	
	TRACEMSG("Files list has %d files ...\n", numIncludeFiles);

	return;
}







