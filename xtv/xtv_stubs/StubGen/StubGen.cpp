/*****************************************************************************\
  Copyright (c) NDS Limited 2007
  
  P R O P R I E T A R Y & C O N F I D E N T I A L
  
  The copyright of this code and related documentation together with
  any other associated intellectual property rights are vested in
  NDS Limited and may not be used except in accordance with the terms
  of the licence that you have entered into with NDS Limited.
  Use of this material without an express licence from NDS Limited
  shall be an infringement of copyright and any other intellectual
  property rights that may be incorporated with this material.
  */
/*****************************************************************************\
  \Implementation details: 

  
\*****************************************************************************/


/*****************************************************************************\
  \Include files
\*****************************************************************************/
#include "stdafx.h"
#include <Windows.h>
#include <tchar.h> 
#include <stdio.h>
#include <stdlib.h>



/*****************************************************************************\
  \Definitions
\*****************************************************************************/

#define MAX_FUNC_PARM_STR	1024
#define MAX_FUNC_BODY		80 

typedef struct _FUNC_INFO
{
	char func_name[MAX_FUNC_BODY];
	char func_body[MAX_FUNC_BODY];
	char parm_str[MAX_FUNC_PARM_STR];
	char return_type[MAX_FUNC_BODY];
} FUNC_INFO;


/*****************************************************************************\
  \Constants
\*****************************************************************************/

static char FileHeader[] = 
"/*****************************************************************************\\\n"
"  Copyright (c) NDS Limited 2007\n"
"  \n"
"  P R O P R I E T A R Y & C O N F I D E N T I A L\n"
"  \n"
"  The copyright of this code and related documentation together with\n"
"  any other associated intellectual property rights are vested in\n"
"  NDS Limited and may not be used except in accordance with the terms\n"
"  of the licence that you have entered into with NDS Limited\n"
"  Use of this material without an express licence from NDS Limited\n"
"  shall be an infringement of copyright and any other intellectual\n"
"  property rights that may be incorporated with this material.\n"
"  */\n"
"/*****************************************************************************\\\n"
"  \\Implementation details: Stub\n"
"  \n"
"  \n"
"\\*****************************************************************************/\n"
"  \n";

static char FileHeaderInclude[] = 
"/*****************************************************************************\\\n"
"  \\Include files\n"
"\\*****************************************************************************/\n"
"/* system include files */\n"
"#include <stdio.h>\n"
"#include <string.h>\n"
"#include \"xtvtypes.h\"\n"
"#include \"xdebug_ng.h\"\n"
"\n"
"/* project include files */\n"
"#include \"xtv_stubs.h\"\n"
"#include \"xtvser_common.h\"\n"
"#include \"x37_ctlg.h\"\n"
"#include \"xinfo.h\"\n"
"#include \"meta_def.h\"\n"
"#include \"stubs_def.h\"\n"
"#include \"pscca.h\"\n"
"#include \"xtvfsapi.h\"\n"
"#include \"ctlg.h\"\n";

static char FileHeaderFunctionsBodies[] = "\n"
"/*****************************************************************************\\\n"
"  \\Definitions\n"
"\\*****************************************************************************/\n"
"\n"
"XDEBUG_DEFINE_FILE(__FILE__, STUB)\n"
"\n"
"/*****************************************************************************\\\n"
"  \\Constants\n"
"\\*****************************************************************************/\n"
"\n"
"/*****************************************************************************\\\n"
"  \\Variables\n"
"\\*****************************************************************************/\n"
"\n"
"static XTV_STUBS_TYPE StubType = E_XTV_STUBS_TYPE_ASSERT;\n"
"\n"
"/*****************************************************************************\\\n"
"  \\Functions prototypes\n"
"\\*****************************************************************************/\n"
"\n"
"/*****************************************************************************\\\n"
"  \\Functions bodies\n"
"\\*****************************************************************************/\n"
"\n";


/*****************************************************************************\
  \Variables
\*****************************************************************************/

static FUNC_INFO FancInfo;
static int LastDef = 0;

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

int BuildStubName(char* infile,char* outfile);
void WriteSourceFile(int cnt,char* filename,char* outdir);
void WriteHeaderFile(int cnt,char* filename,char* outdir);
int CreateStub(char* outdir,char* file,char* indir);

void WriteStubHeader(FILE* outf, char* file_name);

void CleanCppComments(char* iline);
void RemoveCommentsFromFile(char* outfile, char* infile);
bool StartsWithDefine(FILE* outf, char* iline, int *continues, int *is_first);

int GetFunctionNameAndType(FUNC_INFO *fanc_info);
int GetFunction(FUNC_INFO *fanc_info, FILE* in_file, char *iline);
void WriteStubFunction(FILE* outf, FUNC_INFO *fanc_info);

void PutReturnType(FILE* outf, FUNC_INFO *fanc_info);
int WriteStubFile(char* outfile,char* infile,char* filename);

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/


/*===========================================================================*/
int main(int argc, _TCHAR* argv[])
{
   WIN32_FIND_DATA ffd;
   LARGE_INTEGER filesize;
   char szDir[MAX_PATH];
   size_t length_of_arg;
   HANDLE hFind = INVALID_HANDLE_VALUE;
   DWORD dwError=0;
   int cntFile = 0;
   
   // If the directory is not specified as a command-line argument,
   // print usage.

   if(argc != 3)
   {
      _tprintf(TEXT("\nUsage: %s <directory name>  <outdir name>\n"), argv[0]);
      return (-1);
   }

   // Check that the input path plus 2 is not longer than MAX_PATH.

   length_of_arg = strlen(argv[1]);

   if (length_of_arg > (MAX_PATH - 2))
   {
      _tprintf(TEXT("\nDirectory path is too long.\n"));
      return (-1);
   }

   _tprintf(TEXT("\nTarget directory is %s\n\n"), argv[1]);

   // Prepare string for use with FindFile functions.  First, copy the
   // string to a buffer, then append '\*' to the directory name.

   strncpy(szDir, argv[1],MAX_PATH);
   strncat(szDir, TEXT("\\*"), MAX_PATH);

   // Find the first file in the directory.

   hFind = FindFirstFile(szDir, &ffd);

   if (INVALID_HANDLE_VALUE == hFind) 
   {
      printf("\nError: no first file");
      return dwError;
   } 
   
   // List all the files in the directory with some info about them.

   do
   {
      if (ffd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY)
      {
         _tprintf(TEXT("  %s   <DIR>\n"), ffd.cFileName);
      }
      else
      {
		 cntFile++;
         filesize.LowPart = ffd.nFileSizeLow;
         filesize.HighPart = ffd.nFileSizeHigh;
         _tprintf(TEXT("  %s   %ld bytes\n"), ffd.cFileName, filesize.QuadPart);
		 WriteHeaderFile(cntFile,ffd.cFileName,argv[2]);
		 if(CreateStub(argv[2],ffd.cFileName,argv[1])!=0) 
			 WriteSourceFile(cntFile,ffd.cFileName,argv[2]);
      }
   }
   while (FindNextFile(hFind, &ffd) != 0);
 
   dwError = GetLastError();
   if (dwError != ERROR_NO_MORE_FILES) 
   {
		printf("Some error\n");
   }

   FindClose(hFind);
   WriteSourceFile(0,NULL,0);
   WriteHeaderFile(0,NULL,0);


   return dwError;
}

/*---------------------------------------------------------------------------*/
int BuildStubName(char* infile,char* outfile) {
   int last;

   strcpy(outfile,infile);
   last = strlen(outfile);
  
   if(strcmp(".h",outfile+last-2)!=0)
	   return 0;

   strcpy(outfile+last-2,"_stubs.c");

   return 1;
}

/*---------------------------------------------------------------------------*/
void WriteSourceFile(int cnt,char* filename,char* outdir) {
	static FILE* fsrc = NULL;
    char outfile[MAX_PATH];  
	char srcfile[MAX_PATH]; 

	if(outdir!=NULL) {
		strcpy(srcfile,outdir);
		strcat(srcfile,"\\stubs.mk");
	}

	if(fsrc==NULL)
		fsrc=fopen(srcfile,"w");

	if(filename==NULL) {
		fclose(fsrc);
		fsrc=NULL;
	}

	if(fsrc!=NULL) {
		if(BuildStubName(filename,outfile)==0)
			return;
		fprintf(fsrc,"\nCOMPONENT_C_FILES += src/stubs/%s",outfile);
	}
}

/*---------------------------------------------------------------------------*/
void WriteHeaderFile(int cnt,char* filename,char* outdir) {
	static FILE* fsrc = NULL;
	char srcfile[MAX_PATH]; 

	if(outdir!=NULL) {
		strcpy(srcfile,outdir);
		strcat(srcfile,"\\headers.txt");
	}

	if(fsrc==NULL)
		fsrc=fopen(srcfile,"w");

	if(filename==NULL) {
		fclose(fsrc);
		fsrc=NULL;
	}

	if(fsrc!=NULL) {
		fprintf(fsrc,"\"%s\",\n",filename);
	}
}

/*---------------------------------------------------------------------------*/
int CreateStub(char* outdir,char* file,char* indir) {
   char outfile[MAX_PATH];  
   char infile[MAX_PATH];
   char name[MAX_PATH];
   int last;

   strcpy(outfile,outdir);
   strcat(outfile,"\\");
	
   strcpy(name,file);
   last = strlen(name);
  
   if(strcmp(".h",name+last-2)!=0)
	   return 0;

   strcpy(name+last-2,"_stubs.c");
   strcat(outfile,name);

   strcpy(infile,indir);
   strcat(infile,"\\");
   strcat(infile,file);

   return WriteStubFile(outfile, infile, file);
}

/*---------------------------------------------------------------------------*/
void WriteStubHeader(FILE* outf, char* file_name)
{
	
	fputs(FileHeader, outf);
	fputs(FileHeaderInclude, outf);
	fprintf(outf,"#include \"%s\"\n", file_name);

	fputs(FileHeaderFunctionsBodies, outf);

}

/*---------------------------------------------------------------------------*/
void CleanCppComments(char* iline) {
	char* pcomment = 0;

	pcomment=strstr(iline,"//");

	if(pcomment!=NULL) {
		*pcomment = ' ';
		*(pcomment+1) = '\0';
	}
	
}

/*---------------------------------------------------------------------------*/
void RemoveCommentsFromFile(char* outfile, char* infile)
{
	FILE* inf;
	FILE* outf;
	char  iline[256];
	char  oline[256];
	char* line;
	char* pcomment = 0;
	int   is_open_comment = 0;


	inf = fopen(infile,"r");
	outf = fopen(outfile,"w+");
	if( (inf == NULL) || (outf == NULL) )
		return;

	while(fgets(iline,254,inf) != NULL) 
	{
		line = iline;
		if (is_open_comment == 1)
		{
			pcomment=strstr(line,"*/");
			if (pcomment == NULL) 
			{
				continue;
			}
			else
			{
				line = pcomment + 2;
				is_open_comment = 0;
			}
		}

		CleanCppComments(line);

		strcpy(oline, line);

		pcomment=strstr(line,"/*");
		while(pcomment != NULL) 
		{
			*pcomment = '\0';
			pcomment++;
			strcpy(oline, line);

			pcomment=strstr(pcomment,"*/");
			if (pcomment != NULL) 
			{
				pcomment += 2;
				strcat(oline, pcomment);
				strcpy(line, oline);
				pcomment=strstr(line,"/*");
			}
			else
			{
				is_open_comment = 1;
			}
		}
	
		fputs(oline, outf);
	}

	fclose(inf);
	fclose(outf);
}

/*---------------------------------------------------------------------------*/
bool StartsWithDefine(FILE* outf, char* iline, int *continues, int *is_first) 
{
	static int to_include = 0;		/* #define and #include will be discarded */
	char* p = iline;
	char* pc1 = iline;
	char* pc = NULL;
	int has_continues = 0;
	int i=0;
	
	if(*continues == 0) 
	{
		to_include = 0;

		for (p=iline; (*p==' ') || (*p=='\t'); p++){};
		if (*p !='#')
		{	/* Not starts with # */
			return false;
		}
		
		for (p=p+1; (*p==' ') || (*p=='\t'); p++){};

		if ( (strncmp(p, "define", 6) != 0) &&
			 (strncmp(p, "include", 7) != 0) )

		{
			if (*is_first == 1)
			{
				*is_first = 0;
				to_include = 0;
			}
			else
			{
				to_include = 1;
			}
		}
	}

	do {
		if(i>1)
			printf("Here\n");
		pc = pc1;
		pc1 = strstr(pc1,"\\");
		i++;
	} while(pc1!=NULL && pc!=pc1);
	
	if(pc!=iline) {
		has_continues = 1;
		pc++;
		while(*pc!='\0') {
			if(*pc!=' ' && *pc!='\t' && *pc!='\n' )
				has_continues = 0;
			pc++;
		}
	}

	if (to_include == 1)
	{
		fputs(iline, outf);
		LastDef = strlen(iline);
	}

	if( (*continues == 0) && (has_continues != 0) )
		*continues = 1;

	if(*continues != 0) {
		if(has_continues == 0)
			*continues = 0;
	}

	return true;
}

/*---------------------------------------------------------------------------*/
int GetFunctionNameAndType(FUNC_INFO *fanc_info)
{
	int asterisk_num;
	int i,j,k;
	int len;

	len = strlen(fanc_info->func_body);
	if (len >= MAX_FUNC_BODY)
	{
		printf("\n!!! ASSERT - [Line: %d] parm_str exceeds - %d\n", __LINE__, MAX_FUNC_BODY);
	}

	/* fine func name */
	for (i=len-1; (i>=0) && ((fanc_info->func_body[i] == ' ') || (fanc_info->func_body[i] == '\t')); i--){}
	if (i <= 0)
		return(0); /* not a Function*/
	
	for (j=i; (j>0) && (fanc_info->func_body[j] != ' ') && (fanc_info->func_body[j] != '\t'); j--){}
	if (j <= 0)
		return(0); /* not a Function*/
	
	j++;
	for (k=j; k <= i; k++)
	{
		fanc_info->func_name[k-j] = fanc_info->func_body[k];
	}
	fanc_info->func_name[k-j] = '\0';

	/* fine Type name */
	asterisk_num = 0;
	i=j-1;
	while (  (i>=0) && 
		     ( (fanc_info->func_body[i] == ' ') || 
			   (fanc_info->func_body[i] == '\t') ||
			   (fanc_info->func_body[i] == '*') )  )
	{
		if (fanc_info->func_body[i] == '*')
			asterisk_num++;
		i--;
	}

	if (i <= 0)
		return(0); /* not a Function*/

	for (j=i; (j>0) && (fanc_info->func_body[j] != ' ') && (fanc_info->func_body[j] != '\t'); j--){}
	j = ((fanc_info->func_body[j] == ' ') || (fanc_info->func_body[j] == '\t')) ? j+1 : j;

	for (k=j; k <= i; k++)
	{
		fanc_info->return_type[k-j] = fanc_info->func_body[k];
	}
	for (i=0; i < asterisk_num; i++)
	{
		fanc_info->return_type[k-j+i] = '*';
	}
	fanc_info->return_type[k-j+i] = '\0';

	if (fanc_info->func_name[0] == '*')
	{
		len = strlen(fanc_info->return_type);
		fanc_info->return_type[len]		= '*';
		fanc_info->return_type[len+1]	= '\0';
		
		len = strlen(fanc_info->func_name);
		for (i=0; i < len; i++)
		{
			fanc_info->func_name[i] = fanc_info->func_name[i+1];
		}
	}

	return(1);
}

/*---------------------------------------------------------------------------*/
int GetFunction(FUNC_INFO *fanc_info, FILE* in_file, char *iline)
{
	char *open_par;
	char temp;
	int is_func = 0;
	int par_count=0;
	int i;

	for (i=0; (iline[i] == ' ') || (iline[i] == '\t'); i++){}
	if (strncmp(iline, "typedef", 7) == 0)
		return(0); /* not a Function*/

	open_par = strstr(iline, "(");
	if (open_par == NULL)
		return(0); /* not a Function*/

	open_par[0] = '\0';
	strcpy(fanc_info->func_body, iline);
	open_par[0] = '(';

	is_func = GetFunctionNameAndType(fanc_info);
	if (is_func == 0)
		return(0); /* not a Function*/

	/* Calculate the pars balance */
	open_par++;
	par_count=1;
	fanc_info->parm_str[0] = '(';
	fanc_info->parm_str[1] = '\0';
	while (par_count>0)
	{
		i = 0;
		while ( (par_count>0) && (open_par[i] != '\0') )
		{
			if (open_par[i]=='(')
			{
				par_count++;
			}
			if (open_par[i]==')') 
			{
				par_count--;	
			}
			i++;
		}

		temp = open_par[i];
		open_par[i] = '\0';
		strcat(fanc_info->parm_str, open_par);
		if (strlen(fanc_info->parm_str) >= MAX_FUNC_PARM_STR)
		{
			printf("\n!!! ASSERT - [Line: %d] parm_str exceeds - %d\n", __LINE__, MAX_FUNC_PARM_STR);
		}

		open_par[i] = temp;

		if (par_count>0)
		{
		//	strcat(fanc_info->parm_str, "\n");
			if (fgets(iline, 254, in_file)==NULL) 
			{
				return(0); /* EOF */
			}
			open_par = iline;
		}
	}

	for (; (open_par[i] == ' ') || (open_par[i] == '\t'); i++){} 
	is_func = (open_par[i] == ';') ? 1 : 0;
	return (is_func);
}

/*---------------------------------------------------------------------------*/
void WriteStubFunction(FILE* outf, FUNC_INFO *fanc_info)
{
	int is_void;

	is_void = (strcmp(fanc_info->return_type, "void") == 0) ? 1 : 0;
	
	fputs("\n/*===========================================================================*/\n",outf);
	fputs(fanc_info->func_body, outf);
	fputs(fanc_info->parm_str, outf);
	fputs("\n{\n",outf);
	fprintf(outf,"\tXDEBUG_DEFINE_FUNC(%s)\n", fanc_info->func_name);
	
	if (is_void == 0)
	{
		fprintf(outf,"\t%s ret;\n", fanc_info->return_type);
		fputs("\n",outf);
		fputs("\tmemset(&ret, 0, sizeof(ret));\n",outf);
	}
	fputs("\n",outf);
	fputs("\tXDEBUG_HIGH_REPORT_0(0u, \"Stub function, start\");\n",outf);

	fputs("\tswitch (StubType)\n\t{\n",outf);
	fputs("\t\tcase E_XTV_STUBS_TYPE_ASSERT:\n",outf);
	fputs("\t\t\tXDEBUG_ASSERT(0);\n",outf);
	fputs("\t\t\tbreak;\n\n",outf);
	fputs("\t\tdefault :\n",outf);
	fputs("\t\t\tXDEBUG_ERROR_1(0u, \"Unknown Stub type %%d\", StubType);\n",outf);
	fputs("\t\t\tXDEBUG_ASSERT(0);\n",outf);
	fputs("\t\t\tbreak;\n",outf);
	fputs("\t}\n",outf);


	if (is_void == 1)
	{
		fputs("\n\treturn;\n",outf);
	}
	else
	{
		fputs("\n\treturn ret;\n",outf);
	}
//	PutReturnType(outf, fanc_info) ;
	fputs("}\n",outf);

}

/*---------------------------------------------------------------------------*/
void PutReturnType(FILE* outf, FUNC_INFO *fanc_info) 
{
	int len;

	len = strlen(fanc_info->return_type);
	if (fanc_info->return_type[len-1] == '*')
	{
		fputs("\n\treturn NULL;\n",outf);
	}
	else
	{
		if (strcmp(fanc_info->return_type, "void") == 0)
		{
			fputs("\n\treturn;\n",outf);
		}
		else if (strcmp(fanc_info->return_type, "BOOL") == 0)
		{
			fputs("\n\treturn XTRUE;\n",outf);
		}
		else if (strcmp(fanc_info->return_type, "XBOOL") == 0)
		{
			fputs("\n\treturn XTRUE;\n",outf);
		}
		else if (strcmp(fanc_info->return_type, "XSTATUS") == 0)
		{
			fputs("\n\treturn XSTATUS_OK;\n",outf);
		}
		else
		{
			fputs("\n\treturn 0;\n",outf);
		}
	}
}

/*---------------------------------------------------------------------------*/
int WriteStubFile(char* outfile,char* infile,char* filename) 
{
	FILE* inf;
	FILE* outf;
	char iline[256];
	char temp_file[255];
	int stbcnt=0;
	int continues = 0;
	int is_first = 1;

	strcpy(temp_file, outfile);
	strcat(temp_file, ".temp");
	RemoveCommentsFromFile(temp_file, infile);
	infile = temp_file;

	inf = fopen(infile,"r");
	outf = fopen(outfile,"w+");

	if( (inf==NULL) || (outf==NULL) )
		return 0;

	WriteStubHeader(outf, filename);

	while(fgets(iline,254,inf)!=NULL) 
	{
		if(strstr(iline,"FSM_TRANS_CB"))
			printf("Found!\n");
		
		if (StartsWithDefine(outf, iline, &continues, &is_first) == true)
			continue;


		if (GetFunction(&FancInfo, inf, iline) == 1)
		{
			stbcnt++;
			WriteStubFunction(outf, &FancInfo);
		}
	}


	LastDef = (LastDef * (-1)) - 1;
	if (fseek(outf, LastDef, SEEK_END) == 0)
	{
		fputs("\n                                                                \n", outf);
	}

	fclose(inf);
	fclose(outf);

	DeleteFileA(temp_file);
	if (stbcnt == 0)
		DeleteFileA(outfile);

	return stbcnt;
}



