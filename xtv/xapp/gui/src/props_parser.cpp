
#include "props_parser.h"
#include <iostream>
#include <fstream>
#include <stdlib.h>
#include <stdio.h>
#include <string>

using namespace std;

#define MAX_LINE_LENGTH		512

PropsParser::PropsParser(){}

/*---------------------------------------------------------------------------*/
void PropsParser::Get37PropName(char* file_name, char* enum_name, char* prefix, char* enum_last, int index, char* name)
{		
	char buffer[MAX_LINE_LENGTH];	
	int wordNum = 0;
	int i=0;
	int j =0;

	ifstream readfile (file_name);

	memset(name, 0, sizeof(name));
	memset(buffer,0,sizeof(buffer));
	
	if (! readfile.is_open())
		return;
	
	while (! readfile.eof() ) 
	{		
		memset(buffer,0,sizeof(buffer));
		
		readfile.getline (buffer,MAX_LINE_LENGTH - 1 );	
		if ((strstr(buffer, enum_name) != NULL) && (strstr(buffer, "typedef") != NULL) && (strstr(buffer, "enum") != NULL))  /* the enum started here	*/
		{				
			for (i=0; i<=index; i++)		
			{						
				memset(buffer,0,sizeof(buffer));
				readfile.getline (buffer,MAX_LINE_LENGTH);
			}
				
			if (strstr(buffer, enum_last) != NULL)			
			{			
				strcpy_s(name,150, enum_last);
				return;						
			}
				
			if (strstr(buffer, prefix) == NULL)			
			{				
				strcpy_s(name,150,"NULL_STRING\0");
				return;		
			}	
			i = 0;
			j = 0;
			while(buffer[j] == ' ')
				j++;
			while (buffer[i] != ',')			
				i++;
					
			strncpy_s(name, 150,&buffer[j], i-j);
			name[i-j] = '\0' ;
			return;
		}
	}	
	strcpy_s(name,150,"NULL_STRING");
}
	

/*---------------------------------------------------------------------------*/
void PropsParser::Get37FuncName(char* full_path, char* file_name, char* prefix1, char* prefix2, char* last_char, int index, char* funcName)
{		
	char buffer[MAX_LINE_LENGTH] = {0};
	char ifdefName1[MAX_LINE_LENGTH] = {0};
	char ifdefName2[MAX_LINE_LENGTH] = {0};
	char ifdefName3[MAX_LINE_LENGTH] = {0};
	bool found = false;	
	int wordNum = 0;
	int i=0;
	int j =0;
	int ifdefProps = 0;
	int ifdefVal1 = 1;
	int ifdefVal2 = 1;
	int ifdefVal3 = 1;
	int count = 0;

	ifstream readfile (file_name);
  
	if (! readfile.is_open())
		exit(1);
	
	while (! readfile.eof() && !found )
	{
		readfile.getline (buffer,MAX_LINE_LENGTH);	
		if ( (strstr(buffer, prefix1) != NULL) && (strstr(buffer, prefix2) != NULL) )  /* the enum started here	*/
		{				
			if (count == index)
			{					
			
				/* empty line */
				if (strstr(buffer, prefix1) == NULL)			
				{
					strcpy(funcName,"NULL_STRING");
					return;		
				}	

				i = 0;
				j = 0;
			
				if (prefix1 != " ")
					j += strlen(prefix1);
				if (prefix2 != " ")
					j += strlen(prefix2);
				while (buffer[j] == ' ')			
					j++;

				while (buffer[i] != '(')			
					i++;
				
				strncpy(funcName, &buffer[j], i-j);
				return;
			}
			count++;
		}
	}	
	strcpy(funcName,"NULL_STRING");

}


/*---------------------------------------------------------------------------*/
bool PropsParser::isIfdef(char* name1, char* name2, char* name3, char* ifdefName)
{ 
	if ( (name1 == ifdefName) ||
	     (name2 == ifdefName) || 
		 (name3 == ifdefName) ) 	
	return true;
	else
		return false;
}

/*---------------------------------------------------------------------------*/
bool PropsParser::writeFile(char* full_path, char* file_name, char* prefix1, char* prefix2, char* last_char)
{
	char buffer[MAX_LINE_LENGTH] = {0};
	char funcName[MAX_LINE_LENGTH] = {0};
	int wordNum = 0;
	int i=0;
	int j =0;

	ifstream readFile (full_path);
 	ifstream writeFile (file_name);
	FILE *fl;

	if (! readFile.is_open())
		return false;
	
	if ((fopen_s(&fl, file_name, "wt"))!=0)
		return false;

	/* writing to the file */
	while (! readFile.eof() )
	{
		memset(buffer,0,sizeof(buffer));
		readFile.getline (buffer,MAX_LINE_LENGTH);	
		if ( (strstr(buffer, prefix1) != NULL) && (strstr(buffer, prefix2) != NULL) )  /* this is a function name */
		{	
			i = j = 0;
			
			if (prefix1 != " ")						
				j += strlen(prefix1) + 1;   /* adds 1 for the space afetr the prefix1 */
			
			if (prefix2 != " ")
				j += strlen(prefix2) + 1;
				
			while (buffer[j] == ' ')			
				j++;

			while (buffer[i] != '(')			
				i++;
				
			memset(funcName,0,sizeof(funcName));
			strncpy_s(funcName,sizeof(funcName) ,&buffer[j], i-j);
			
			fprintf(fl,"%s \n",funcName);

		}
	}

	fclose(fl);
	return true;
}


/*---------------------------------------------------------------------------*/
bool PropsParser::writeProps(char* full_path, char* file_name, char* prefix1, char* prefix2, char * lastProp, char* last_char)
{
	char buffer[MAX_LINE_LENGTH] = {0};
	char funcName[MAX_LINE_LENGTH] = {0};
	int wordNum = 0;
	int i = 0;
	int j =0;
	int ch;

	ifstream readFile (full_path);
 	ifstream writeFile (file_name);
	FILE *fl;

	if (! readFile.is_open())
		return false;
	
	if (( fopen_s(&fl, file_name, "wt"))!=0)
		return false;

	/* writing to the file */
	while (! readFile.eof() )
	{
		memset(buffer,0,sizeof(buffer));
		readFile.getline (buffer,MAX_LINE_LENGTH);	
		if ((strstr(buffer, prefix1) != NULL) /*&& (strstr(buffer, prefix2) != NULL)*/ )  /* this is a function name */
		{
			/* read first line after enum start */
			memset(buffer,0,sizeof(buffer));			
			readFile.getline (buffer,MAX_LINE_LENGTH);	
			
			while ( strstr(buffer, lastProp) == NULL)
			{			
				if ( strstr(buffer, prefix2) == NULL )
				{
					memset(buffer,0,sizeof(buffer));					
					readFile.getline (buffer,MAX_LINE_LENGTH);	
					continue;
				}
				
				i = j = 0;			
				while (buffer[j] == ' ')			
					j++;

				ch = buffer[i];
				while ( ch != ',')	
				{
					i++;
					ch = buffer[i];
				}
								
				memset(funcName,0,sizeof(funcName));
				strncpy_s(funcName, sizeof(funcName),&buffer[j], i-j);
			
				fprintf(fl,"%s \n",funcName);

				memset(buffer,0,sizeof(buffer));
				readFile.getline (buffer,MAX_LINE_LENGTH);						
			}
		}
	}

	fclose(fl);
	return true;
}

/*---------------------------------------------------------------------------*/
bool PropsParser::writeDefineProps(char* file_name, char* prefix1)
{
	char buffer[MAX_LINE_LENGTH] = {0};
	char funcName[MAX_LINE_LENGTH] = {0};
	char *str1;
	char *str2;
	char defineStr[]="#define";
	int i = 0;

	ifstream readFileGen ("x37_gen.h");
	ifstream readFileProj ("x37_proj.h");
 	ifstream writeFile (file_name);
	FILE *fl;

	if (! readFileGen.is_open())
		return false;
	if (! readFileProj.is_open())
		return false;
	
	if (( fopen_s(&fl, file_name, "wt"))!=0)
		return false;

	// writing to the file from x37_gen.h
	memset(buffer,0,sizeof(buffer));
	readFileGen.getline (buffer,MAX_LINE_LENGTH);
	
	while (! readFileGen.eof() )
	{
		str1 = strstr (buffer, defineStr);
		if (str1 != NULL)
		{
			str1+=7; //after the #define
			i=0;
			while ((str1[i] == ' ') || (str1[i] == 9)) //remove space and tab
			{
				i++;
			}
			str1 += i;
			str2 = strstr (str1, prefix1);
			if (str1 == str2)
			{
				i=0;
				while ((str1[i] != ' ')  && (str1[i] != 9)) //get the prop name
				{
					i++;
				}
				memset(funcName,0,sizeof(funcName));
				strncpy_s(funcName,sizeof(funcName), str1, i);
			
				fprintf(fl,"%s \n",funcName);
			}
		}
		memset(buffer,0,sizeof(buffer));
		readFileGen.getline (buffer,MAX_LINE_LENGTH);
	}

	// writing to the file from x37_proj.h
	memset(buffer,0,sizeof(buffer));
	readFileProj.getline (buffer,MAX_LINE_LENGTH);
	
	while (! readFileProj.eof() )
	{
		str1 = strstr (buffer, defineStr);
		if (str1 != NULL)
		{
			str1+=7; //after the #define
			i=0;
			while ((str1[i] == ' ') || (str1[i] == 9)) //remove space and tab
			{
				i++;
			}
			str1 += i;
			str2 = strstr (str1, prefix1);
			if (str1 == str2)
			{
				i=0;
				while ((str1[i] != ' ')  && (str1[i] != 9)) //get the prop name
				{
					i++;
				}
				memset(funcName,0,sizeof(funcName));
				strncpy_s(funcName, sizeof(funcName),str1, i);
			
				fprintf(fl,"%s \n",funcName);
			}
		}
		memset(buffer,0,sizeof(buffer));
		readFileProj.getline (buffer,MAX_LINE_LENGTH);
	}


	fclose(fl);
	return true;

}




/*---------------------------------------------------------------------------*/
bool PropsParser::writePropsFile(char* full_path, char* file_name, char * enum_name, char* prefix, char* last_char, char * last_prop)
{
	char buffer[MAX_LINE_LENGTH] = {0};
	char propName[MAX_LINE_LENGTH] = {0};
	int wordNum = 0;
	int i=0;
	int j =0;

	ifstream readFile (full_path);
 	ifstream writeFile (file_name);
	FILE *fl;

	if (! readFile.is_open())
		return false;
	
	if ((fopen_s(&fl,file_name, "wt"))!=0)
		return false;

	memset(buffer,0,sizeof(buffer));
	readFile.getline (buffer,MAX_LINE_LENGTH);	

	/* writing to the file */
	while (! readFile.eof() )
	{
		memset(buffer,0,sizeof(buffer));
		readFile.getline (buffer,MAX_LINE_LENGTH);

		if ( (strstr(buffer, last_prop) != NULL) && (strstr(buffer, ",") == NULL) )
			 break;
		
		/* do not write the enum name */
		if ( strstr(buffer, enum_name) != NULL)   
			continue;
	
		if ( strstr(buffer, prefix) != NULL)   /* this is a property name */
		{	
			i = j = 0;
			while (buffer[j] == ' ')			
				j++;

			while (buffer[i] != ',')			
				i++;
				
			memset(propName,0,sizeof(propName));
			strncpy_s(propName,sizeof(propName), &buffer[j], i-j);
			
			fprintf(fl,"%s \n",propName);
		}		
	}

	fclose(fl);
	return true;
}

