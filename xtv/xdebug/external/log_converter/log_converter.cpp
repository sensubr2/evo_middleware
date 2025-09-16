// test.cpp : Defines the entry point for the DLL application.
//
#include "stdafx.h"
#include <EXTERN.h>															 /* from the Perl distribution     */
#include <perl.h>																 /* from the Perl distribution     */

HANDLE          hInst;

static PerlInterpreter *my_perl;	/***    The Perl interpreter    ***/
/* The XDebug build script should copy the batch file containing the perl code here */
/* This is the only thing that might need to be changed! */
char           *my_argv[] = { "", "w:\\build_artifacts\\compressed_log_converter.bat" };

/* ASPECT data type encoding */
#define ASP_STRING    0
#define ASP_INTEGER   1
#define ASP_LONG      2
#define ASP_FLOAT     3

/* Maximum length of an ASPECT string */
#define ASPSTRSIZE    256

/**********************************************************************/
/* Function Argument Reference Macros                                 */
/**********************************************************************/

#define P_ASP_ARG(type, index)  ((type *)vdatptr[index])
#define ASP_ARG(type, index)    (*P_ASP_ARG(type, index))

/* Obtain value of various argument type */
#define STR_ARG(index)       ((LPSTR)vdatptr[index])
#define INT_ARG(index)       ASP_ARG(int, index)
#define LONG_ARG(index)      ASP_ARG(long, index)
#define FLOAT_ARG(index)     ASP_ARG(double, index)

/* Obtain pointer to various argument type */
#define P_INT_ARG(index)     P_ASP_ARG(int, index)
#define P_LONG_ARG(index)    P_ASP_ARG(long, index)
#define P_FLOAT_ARG(index)   P_ASP_ARG(double, index)

/* Examples of extending functionality to other common Windows types */
#define UINT_ARG(index)      ASP_ARG(unsigned int, index)
#define ULONG_ARG(index)     ASP_ARG(unsigned long, index)
#define DWORD_ARG(index)     ASP_ARG(DWORD, index)
#define BYTE_ARG(index)      ASP_ARG(BYTE, index)
#define LPBYTE_ARG(index)    ASP_ARG(LPBYTE, index)
#define HANDLE_ARG(index)    ASP_ARG(HANDLE, index)
#define HINST_ARG(index)     ASP_ARG(HINSTANCE, index)
#define HWND_ARG(index)      ASP_ARG(HWND, index)

extern          "C" __declspec(dllexport)
		 int __stdcall ConvertWithFilter(HWND hWnd, HANDLE hPWInst, LPVOID FAR * vdatptr, LPBYTE vtypeptr, int argcnt);

#ifdef _MANAGED
#pragma managed(push, off)
#endif

		 BOOL APIENTRY DllMain(HMODULE hModule, DWORD ul_reason_for_call, LPVOID lpReserved)
{
	int             stat;
	switch (ul_reason_for_call) {
	case DLL_PROCESS_ATTACH:
		hInst = hModule;

		my_perl = perl_alloc();
		perl_construct(my_perl);
		if (perl_parse(my_perl, NULL, 2, my_argv, (char **) NULL))
			return FALSE;
		/* Global variables are not initialized (not sure why), so we concentrate them into a function */
		stat = perl_call_pv("load_globals", G_DISCARD | G_NOARGS);
		
		/* Run these as G_EVAL since they contain "die" statements, and we don't want the DLL to exit (taking ProComm with it...) */
		/* Load the component names (from the default  location, as set in the script */
		stat = perl_call_pv("load_comps", G_NOARGS | G_ARRAY | G_EVAL);
		if (!stat)
			return FALSE;
		/* Load the string mappings */
		stat = perl_call_pv("get_strings", G_NOARGS | G_ARRAY | G_EVAL);
		if (!stat)
			return FALSE;
		break;
	case DLL_THREAD_ATTACH:
		break;
	case DLL_THREAD_DETACH:
		break;
	case DLL_PROCESS_DETACH:
		perl_destruct(my_perl);
		perl_free(my_perl);
		break;
	}
	return TRUE;
}

#ifdef _MANAGED
#pragma managed(pop)
#endif

/**********************************************************************/
/* Local Functions                                                    */
/**********************************************************************/
static bool CheckArgTypes(int argcnt, LPBYTE vtypeptr, int argsreqd, ...)
{
	va_list         arglist;
	int             i;

	if (argcnt < argsreqd)
		return (false);
	va_start(arglist, argsreqd);
	for (i = 0; i < argsreqd; ++i) {
		if (vtypeptr[i] != va_arg(arglist, int))
			                return (false);
	}
	return (true);
}

/* This function is called for each line */
__declspec(dllexport) int __stdcall   ConvertRoutine(HWND hWnd, HANDLE hPWInst, LPVOID FAR * vdatptr, LPBYTE vtypeptr, int argcnt)
{
	if (!CheckArgTypes(argcnt, vtypeptr, 2, ASP_STRING, ASP_STRING)) {
		MessageBox(hWnd, "Bad arguments", "ERROR", MB_OK);
		return 0;
	}

	char           *output_str = (char *) STR_ARG(1);

	/* Perl stack code; copied from the examples */
	dSP;																					 // initialize stack pointer
	ENTER;																				 // everything created after here
	SAVETMPS;																			 // ...is a temporary variable.
	PUSHMARK(SP);																	 // remember the stack pointer
	XPUSHs(sv_2mortal(newSVpv(STR_ARG(0), 0)));		 // push the base onto the stack
	PUTBACK;																			 // make local stack pointer global
	perl_call_pv("LogConverter", G_SCALAR);				 // call the function
	SPAGAIN;																			 // refresh stack pointer
	strcpy(output_str, POPpx);										 // pop the return value from stack
	PUTBACK;
	FREETMPS;																			 // free that return value 
	LEAVE;																				 // ...and the XPUSHed "mortal" args.
	return 1;
}
