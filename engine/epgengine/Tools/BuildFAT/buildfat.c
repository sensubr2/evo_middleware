/*****************************************************************************
*  Copyright (c) 1997-2000  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  Core 3.0 File System Utils
*  Task/Module Name    :  BuildFAT
*  File Name           :  buildfat.c
*  Author              :  Steve Taylor
*  Originated          :  Peter Rogers
*
*  Description         :  Build a local file system using the files found in 
*                      :  argv[1] and output to the file in argv[2]
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.0  $$Author:   FINNM  $$Date:   02 Oct 2001 17:08:28  $
*
******************************************************************************/
#include <stdio.h>
#include <stdlib.h>
#ifndef WIN32
#include <sys/io.h>
#include <ctype.h>
#else
#include <io.h>
#endif
#include <time.h>
#include <string.h>

/*************************************************************************
BUILD FAT ARGUMENTS LIST
------------------------
argv[0] - buildfat.exe

argv[1] - path of 'flist' file

argv[2] - name of the output file(filelist.c)

argv[3] - to specify whether 'const' type is required for file structures 
            created in the output file (CONST/NONCONST)
            NONCONST - if the 'const' type is not required for file structure

argv[4] - to specify padding is required or not (PADDING/NOPADDING)
            PADDING - if structure padding is required.

argv[5] - to specify the filesplit is required or not. This value also gives 
            what is the size limit to split the file.

 Ex: Usage: BuildFAT [-r <drive>:\\<rootpath>\\] <filelist> <output_file> <NONCONST> <PADDING>
**************************************************************************/


/***********************************************************************/
/** NB: This value must be changed for each new revision of BuildFAT  **/
/***********************************************************************/
#define BUILDFAT_MINOR_VERSION_ID    (5)
#define BUILDFAT_MAJOR_VERSION_ID    (3)

#define MAX_FILES   (4000)
#define ONE_MB_IN_BYTES (1048576)
#define BYTES_TO_BE_WRITTEN_FOR_EACH_BYTE (4)

/* Ravi- I have n clue what the value should be.
Forgive me if it crashes. 
*/
#ifndef WIN32
#define _MAX_FNAME  (255)
#define _MAX_PATH   (1024)
#define _MAX_DIR    (1024)
#define _MAX_DRIVE  (255)
#define _MAX_EXT    (255)
#endif
static unsigned long filesplitcount=0;
static unsigned long adjustedFileSize[MAX_FILES];

static void WriteFilesysHeader(FILE *fout);
static void DisplayUsage(void);
#ifdef ENFORCE_8_3_FILENAMES
static int ValidateFilename(char *filename);
#endif
static void StripRootPath(char *rootpath, char *filename);

#ifndef WIN32

long filelength(int fhandle)
{
 long oldval;
 long retval;

 oldval=lseek(fhandle,0,SEEK_CUR);
 if (oldval==-1L) return -1L;
 retval=lseek(fhandle,0,SEEK_END);
 if (retval==-1L) return -1L;
 if (lseek(fhandle,oldval,SEEK_SET)==-1L) return -1L;
 return retval;
}


int stricmp(const char * cs,const char * ct)
{
  register signed char __res;

  while (1) {
    if ((__res = toupper( *cs ) - toupper( *ct++ )) != 0 || !*cs++)
      break;
  }

  return __res;
}

/** small helper function, copies only a part of a string into another
 * (we append a 0 in contrary to strncpy)
 */
static inline void strcpypart(char* dest, const char* src, size_t size)
{
    memcpy(dest, src, size);
    dest[size] = 0;
}

/** Unix version of the _splitpath functions which breaks a path into it's
 * components. (Warning: Don't use in your own code, you're asking for security
 * problems (buffer overflow)
 */
void _splitpath(const char* path, char* drive, char* dir,
                char* fname, char* ext)
{
    const char* lastslash = 0;
    const char* lastdot = 0;
    const char* begin = 0;
    const char* p =0;
    // Step1: Fill in driver ("" on unix systems since we don't have drives)
    if(drive)
        strcpy(drive, "");

    // Step1: find the last slash in the path
    for(p = path; *p != '\0'; p++) {
        if(*p == '/')
            lastslash = p;
    }
    // now fill in directory
    if(dir) {
        if(lastslash == 0)
            strcpy(dir, "");
        else
            strcpypart(dir, path, lastslash - path + 1);
    }

    // Step2: Get the (last) dot in the filename
    begin = (lastslash != 0) ? lastslash+1 : path;
    for( p = begin; *p != '\0'; p++) {
        if(*p == '.')
            lastdot = p;
    }
    // now we can fill in filename and extension
    if(lastdot==0) {
        if(fname)
            strcpy(fname, begin);
        if(ext)
            strcpy(ext, "");
    } else {
        if(fname)
            strcpypart(fname, begin, lastdot - begin);
        if(ext)
            strcpy(ext, lastdot);
    }

    //printf ("Splitted Path : %s => %s - %s - %s - %s.\n", path,
    //      drive, dir, fname, ext);
}


#endif

static void WriteFilesysHeader(FILE *fout)
{
    time_t current_time;
    struct tm *tmCurrentTime;
    char *szTime;

    time(&current_time);
    tmCurrentTime = gmtime(&current_time);
    szTime = asctime(tmCurrentTime);
    szTime[strlen(szTime)-1]='\0'; /* remove the carriage return from the end of the time string */

    fprintf(fout, "/* generated by BuildFAT v%d.%d - %s GMT */\n", 
            BUILDFAT_MAJOR_VERSION_ID,
            BUILDFAT_MINOR_VERSION_ID,
            szTime);
    fprintf(fout, "#include \"type.h\"\n"); 
    fprintf(fout, "#include \"apitype.h\"\n");  
    fprintf(fout, "#if API >= 30\n");   
    fprintf(fout, "#include \"apiofs.h\"\n");   
    fprintf(fout, "#else\n");   
    fprintf(fout, "#include \"apiorb.h\"\n");   
    fprintf(fout, "#endif\n\n");    
}


static void DisplayUsage(void)
{
    fprintf(stderr,"\nUsage: BuildFAT [-r <drive>:\\<rootpath>\\] <filelist> <output_file>\n");
}

#ifdef ENFORCE_8_3_FILENAMES
static int ValidateFilename(char *filename)
{
    static char fname[_MAX_FNAME];   
    static char ext[_MAX_EXT];

    _splitpath( filename, NULL, NULL, fname, ext );

    return (((strlen(fname)>8) || (strlen(ext)>4)) ? 0 : 1);
}
#endif

static void StripRootPath(char *rootpath, char *filename)
{
    static char fname[_MAX_FNAME];   
    static char ext[_MAX_EXT];
    static char dir[_MAX_DIR];
    static char drive[_MAX_DRIVE];
    static char path[_MAX_PATH];

    _splitpath( filename, drive, dir, fname, ext );

    strcpy(path, drive);
    strcat(path, dir);

    if (strlen(path)>strlen(rootpath))
    {
        /* truncate the file path to the same length as the root path */
        path[strlen(rootpath)]='\0';
    }

    if (!stricmp(rootpath, path))
    {
        char tmpfilename[_MAX_PATH];
        /* strip the rootpath from the start of the filename */
        strcpy( tmpfilename, filename+strlen(rootpath));
        strcpy(filename, tmpfilename);
    }
}

static int IntFromString(char *filesize)
{
    int i = 0;
    int size = 0;
    while ((*(filesize + i)) != '\0')
    {
        size = (size * 10) + (*(filesize + i)) - '0';
        i++;
    }
    return size;
}

int main(int argc, char *argv[])
{
    FILE *fin, *fout, *f, *fsout, *ftemp;
#ifdef _DEBUG
    FILE *fdbgout;
#endif
    size_t filesize;
    unsigned char *buf;
    int filecount;
    unsigned int i,j;
	
    char filename[_MAX_PATH];
	char splitfilename[_MAX_PATH];
    char printfilename[_MAX_PATH];
	char fileext[_MAX_EXT];
	char newsrcmk[_MAX_PATH];
#ifdef _DEBUG
    char dbgfilename[_MAX_PATH];
#endif
    char rootpath[_MAX_PATH];
    char *ptr;
    int flist_argc=1;
    int ofile_argc=2;
    int const_argc=3;
    int padding_argc=4;
    int bInJSComment=0;
    int bLastWasCRLF=0;
    int bInHTMLComment=0;
	int splitfile=0;
    unsigned long totalChars=0;
    unsigned long totalZappedChars=0;
    unsigned long fileChars=0;
    unsigned long fileZappedChars=0;
    int bFileIsHTML=0;
    int bFileIsJS=0;
    int bInJSScript=0;   /* Flags whether we are in a JS script i.e. within an HTML file */
    unsigned int    extra_padding_bytes = 0;
    int             padding_required    = 0; /* By default padding is not required */
    int fileListSizeLimit = 0;
    int isFileSplitReq = 0;

    printf("BuildFAT v%d.%d\n", BUILDFAT_MAJOR_VERSION_ID, BUILDFAT_MINOR_VERSION_ID);

    if(argc < 2)
    {
        DisplayUsage();
        exit(1);
    }

    rootpath[0]='\0';

#ifndef WIN32
    if (argv[1][0]=='-') /* for Linux "/r" option should not be used as it can be a part of the path name */
#else
    if ((argv[1][0]=='-') || (argv[1][0]=='/')) 
#endif
    {
        if (argv[1][1]=='r')
        {
            strcpy(rootpath,argv[2]);
            if ((argc < 4) || rootpath[strlen(rootpath)-1]!='\\')
            {
                DisplayUsage();
                exit(1);
            }
            else
            {
                flist_argc=3;
                ofile_argc=4;
                const_argc=5;
                padding_argc=6;
                printf("\nrootpath=%s\n\n", rootpath);
            }
        }
        else
        {
            DisplayUsage();
            exit(1);
        }
    }

    if (argc > 5)
    {
        fileListSizeLimit = IntFromString(argv[5]);
        if (fileListSizeLimit)
            isFileSplitReq = 1;
    }
    
    if((fin = fopen(argv[flist_argc], "r")) == NULL)
    {
        printf("\nCan't open %s", argv[flist_argc]);
        exit(1);
    }           

    if((fout = fopen(argv[ofile_argc], "wb")) == NULL)
    {
        printf("\nCan't open %s", argv[ofile_argc]);
        exit(1);
    }           

    /* Validating the fourth parameter */
    if((argc > 4 && argv[padding_argc] != NULL) && (strcmp(argv[padding_argc], "PADDING") == 0))
    {
        padding_required = 1;
        printf("\nStructure padding is required \n");
    }

    WriteFilesysHeader(fout);
    /* write file data */
    filecount = 0;
	fsout = fout;
    while(filecount<MAX_FILES)
    {
        if(fscanf(fin, "%s", filename) != EOF)
        {
            /* Make a copy of the filename without the root path */
            strcpy(printfilename, filename);
            StripRootPath(rootpath, printfilename);

#ifdef ENFORCE_8_3_FILENAMES
            /* validate that filename is 8.3 compliant */
            if (!ValidateFilename(filename))
            {
                printf("\nInvalid filename %s (not 8.3)\n", printfilename);
                exit(1);
            }
#endif

            /* Ignore file and directory names which begin with an underscore */
            if (strstr(filename,"\\_"))
            {
                printf("\nFile/Directory name begins with '_' - Ignoring %s", printfilename);
                continue; /* the next loop of the while loop */
            }
            /* Ignore file and directory names which contain a hash(#) */
            if (strchr(filename,'#'))
            {
                printf("\nFile/Directory name contains an illegal '#' - Ignoring %s", printfilename);
                continue; /* the next loop of the while loop */
            }

            /* Ignore flist - used my mkflist.bat */
            if (strstr(filename,"\\flist"))
            {
                printf("\nFile called flist found - Ignoring %s", printfilename);
                continue; /* the next loop of the while loop */
            }

            bFileIsHTML=0;
            bFileIsJS=0;
            if (strstr(filename,".htm") || strstr(filename,".HTM"))
            {
                bFileIsHTML=1;
            }
            else if (strstr(filename,".js") || strstr(filename,".JS"))
            {
                bFileIsJS=1;
            }

#ifdef _DEBUG
            if (bFileIsHTML || bFileIsJS)
            {
                strcpy(dbgfilename, filename);
                strcat(dbgfilename, ".DBG");
                fdbgout = fopen(dbgfilename, "wb");
            }
            else
            {
                fdbgout = NULL;
            }
#endif

            if((f = fopen(filename, "rb")) != NULL)
            {
                filesize = (size_t)filelength(fileno(f));

                if (isFileSplitReq)
                {
                    /* 1. If the current file size + the file size to be written if bigger than fileListSizeLimit
                          Then go for new file.
                       2. Filelist.c has to be created eventhough the first file size is more than 
                          fileListSizeLimit.*/
    				if(((((size_t)filelength(fileno(fsout))) + (filesize * BYTES_TO_BE_WRITTEN_FOR_EACH_BYTE)) > 
    				                        (fileListSizeLimit * ONE_MB_IN_BYTES)) &&
    				                        (filecount))
    				{
    					 strcpy(splitfilename, argv[ofile_argc]);
    					 strcpy(fileext, "");
						 filesplitcount++;
    					 sprintf(fileext,"%02d.c", filesplitcount);
    					 splitfilename[(strlen(argv[ofile_argc])) - 2]  =fileext[0];
    					 splitfilename[(strlen(argv[ofile_argc])) - 1]  =fileext[1];
    					 splitfilename[strlen(argv[ofile_argc])]        =fileext[2];
    					 splitfilename[strlen(argv[ofile_argc]) + 1]    =fileext[3];
    					 splitfilename[strlen(argv[ofile_argc]) + 2]    = '\0';
    					if((ftemp = fopen(splitfilename, "wb")) == NULL)
    					{
    						splitfile=0;
    						fsout = fout;
    					} 
    					else
    					{
    					    /* Should not close the file descriptor for the actual file */
                            if (fsout != fout) 
    						    fclose(fsout);
    						    
    						fsout = NULL;
    						fsout = ftemp;
    						splitfile=1;
    					}
    				}
				}
				if((buf = malloc(filesize)) == NULL)
                {
                    fclose(f);
                }
                fread(buf, filesize, 1, f);
                fclose(f);
                
                if((argv[const_argc] != NULL)&&(strcmp(argv[const_argc], "NONCONST") == 0))
                {
					if( splitfile )
					{
						fprintf(fout, "extern  const unsigned char file%d[] ; \n", filecount);
						fprintf(fsout, "unsigned char file%d[] = {\n", filecount);
					}
					else
					{
						fprintf(fout, "static unsigned char file%d[] = {\n", filecount);
					}

                }
                else
                {
					if( splitfile )
					{
						fprintf(fout, "extern  const unsigned char file%d[] ; \n", filecount);
						fprintf(fsout, "const unsigned char file%d[] = {\n", filecount);
					}
					else
					{
						fprintf(fout, "static const unsigned char file%d[] = {\n", filecount);
					}
                }
                
                bInJSComment=0;
                bLastWasCRLF=0;
                bInHTMLComment=0;
                bInJSScript=0;
                fileChars=0;
                fileZappedChars=0;

                for(i=0; i<filesize; i++)
                {
                    fileChars++;

                    /* Filter characters within HTML and JS files */
                    if (bFileIsHTML || bFileIsJS)
                    {
                        /* If we are currently within some JS code i.e. we are in a
                           JS script within an HTML file or we are in a JS file */
                        if ((bFileIsHTML && bInJSScript) || bFileIsJS)
                        {
                            /* Check for JS comment (//) but allow scheme names e.g http:// */
                            if ((i>0) && (i<(filesize-1)) && (buf[i]=='/') && (buf[i+1]=='/') && (buf[i-1]!=':'))
                            {
                                bInJSComment = 1;
                            }

                            /* Check for the end of a JS // comment i.e. newline or carriage return */
                            if (bInJSComment && ((buf[i]=='\n') || (buf[i]=='\r')))
                            {
                                bInJSComment = 0;
                            }
                        }

                        /* Filter HTML comments */
                        if (bFileIsHTML)
                        {
                            /* If we are within an HTML comment */
                            if (bInHTMLComment)
                            {
                                /* Check for the end comment tag --> and flag if found */
                                if ((i < (filesize - 3)) &&
                                    (buf[i] == '-') &&
                                    (buf[i + 1] == '-') &&
                                    (buf[i + 2] == '>'))
                                {
                                    bInHTMLComment = 0;
                                    i += 3;    /* Move past tag */
                                }
                            }
                            /* Otherwise we must be outside of a comment */
                            else
                            {
                                /* Check for the start comment tag <!-- and flag if found */
                                if ((i < (filesize - 4)) &&
                                    (buf[i] == '<') &&
                                    (buf[i + 1] == '!') &&
                                    (buf[i + 2] == '-') &&
                                    (buf[i + 3] == '-'))
                                {
                                    bInHTMLComment = 1;
                                    i += 4;    /* Move past tag */
                                }
                            }

                            /* If we are currently within a JS script */
                            if (bInJSScript)
                            {
                                /* Check for the end of script tag </SCRIPT */
                                if (( i < (filesize - 8)) &&
                                    (buf[i] == '<') &&
                                    (buf[i + 1] == '/') &&
                                    ((buf[i + 2] == 's') || (buf[i + 2] == 'S')) &&
                                    ((buf[i + 3] == 'c') || (buf[i + 3] == 'C')) &&
                                    ((buf[i + 4] == 'r') || (buf[i + 4] == 'R')) &&
                                    ((buf[i + 5] == 'i') || (buf[i + 5] == 'I')) &&
                                    ((buf[i + 6] == 'p') || (buf[i + 6] == 'P')) &&
                                    ((buf[i + 7] == 't') || (buf[i + 7] == 'T')))
                                {
                                    bInJSScript = 0;
                                }
                            }
                            /* Otherwise not... */
                            else
                            {
                                /* So check for the start of a script tag <SCRIPT */
                                if ((i < (filesize - 7)) &&
                                    (buf[i] == '<') &&
                                    ((buf[i + 1] == 's') || (buf[i + 1] == 'S')) &&
                                    ((buf[i + 2] == 'c') || (buf[i + 2] == 'C')) &&
                                    ((buf[i + 3] == 'r') || (buf[i + 3] == 'R')) &&
                                    ((buf[i + 4] == 'i') || (buf[i + 4] == 'I')) &&
                                    ((buf[i + 5] == 'p') || (buf[i + 5] == 'P')) &&
                                    ((buf[i + 6] == 't') || (buf[i + 6] == 'T')))
                                {
                                    bInJSScript = 1;
                                }
                            }
                        }

                        /* Write the current character to the output file if required */
                        if (!(bLastWasCRLF && ((buf[i]=='\r') || (buf[i]=='\n')))
                            && !((i>0) && (buf[i]==' ') 
                            && (buf[i-1]==' ')) && !bInJSComment &&
                            ((bInHTMLComment && bInJSScript) || !bInHTMLComment))
                        {

							fprintf(fsout, "%d,", (unsigned int)buf[i]);
                            if(!((fileChars - fileZappedChars)%16)) 
                            {
								fprintf(fsout, "\n");
                            }
#ifdef _DEBUG
                            if (fdbgout)
                            {
                                fprintf(fdbgout, "%c", (char)buf[i]);
                            }
#endif
                        }
                        /* Otherwise zap the character */
                        else
                        {
                            fileZappedChars++;
                        }

                        /* Flag whether we have just passed a carriage return line feed */
                        if (!bLastWasCRLF)
                        {
                            if  (((i>0) && (buf[i]=='\n') && (buf[i-1]=='\r')) 
                                || ((i>0) && (buf[i]=='\r') && (buf[i-1]=='\n')))
                            {
                                bLastWasCRLF=1;
                            }
                        }
                        else if ((buf[i]!='\n') && (buf[i]!='\r'))
                        {
                            bLastWasCRLF=0;
                        }
                    }
                    else /* Don't filter non-HTML and non-JS files */
                    {

						fprintf(fsout, "%d,", (unsigned int)buf[i]);
                        if(!(i%16)) 
                        {
							fprintf(fsout, "\n");
                        }
                    }
                }/* End for loop */
                
                /* For each file, check if structure padding is required */
                if(padding_required != 0 && (fileChars != 0) && (fileChars%4) != 0)
                {
                    /* Padding is required for this file */
                    extra_padding_bytes = 4 - (fileChars%4);
                    
                    for(j = 0; j < extra_padding_bytes; j++,i++)
                    {
						fprintf(fsout, "0,");
                        if(!(i%16)) 
                        {
							fprintf(fsout, "\n");
                        }
                    }
                        
                } /* end if(padding_required !=0 ) */
                
                if (fileZappedChars>0)
                {
                    printf(" (%ld characters zapped out of %ld = %d%%)", fileZappedChars, fileChars, (int)(((fileZappedChars*100)/fileChars)));
                }
                /* Monitor Filtering of HTML and JS files */
                if (strstr(filename,".htm") || strstr(filename,".HTM") || strstr(filename,".js") || strstr(filename,".JS")) 
                {
                    totalChars+=fileChars;
                    totalZappedChars+=fileZappedChars;
                }
				fprintf(fsout, "\n};\n\n");
                free(buf);

				
		
                adjustedFileSize[filecount]=fileChars-fileZappedChars;
                filecount++;
#ifdef _DEBUG
                if (fdbgout)
                {
                    fclose(fdbgout);
                }
#endif
            }           
            else
            {
                /* file not found */
                printf("\nCan't open %s", filename);
                exit(1);
            }
        }       
        else
        {
            break;
        }
        
    }/* end while filecount<MAX_FILES */

	if ((fsout != NULL) && (fsout != fout) && splitfile)
		fclose(fsout);
        
    /* write FAT directory */
    rewind(fin);
    filecount = 0;  
    fprintf(fout, "\n\nconst FAT filesys[] = {");
    while(1)                                             
    {
        if(fscanf(fin, "%s", filename) != EOF)
        {
            /* Ignore file and directory names which begin with an underscore */
            if (strstr(filename,"\\_"))
            {
                continue; /* the next loop of the while loop */
            }
            /* Ignore file and directory names which begin with a # */
            if (strchr(filename,'#'))
            {
                continue; /* the next loop of the while loop */
            }

            /* Ignore flist - used my mkflist.bat */
            if (strstr(filename,"\\flist"))
            {
                continue; /* the next loop of the while loop */
            }

            if((f = fopen(filename, "r")) != NULL)
            {
                /* Strip the root path from the filename */
                if (rootpath[0])
                {
                    StripRootPath(rootpath,filename);
                }

                ptr = filename;
                do /* replace all back slashes with forward slashes */
                {
                    if(*ptr=='\\') 
                    {
                        *ptr = '/';
                    }
                } while(*(++ptr));
                
                filesize = (size_t)adjustedFileSize[filecount];
                fclose(f);
                
                fprintf(fout, "\n{ (unsigned char *)\"/%s\", file%d, %d},", filename, filecount, filesize);             
                filecount++;
            }           
        }       
        else
        {
            break;
        }       
    }   
    fprintf(fout, "\n{0}};\n\n");       
    fclose(fout);
    fclose(fin);

    if (totalZappedChars)
    {
        printf("\n\n%ld characters zapped out of %ld = %d%% in HTML and JS files\n", totalZappedChars, totalChars, (int)(((totalZappedChars*100)/totalChars)));
    }
    printf("\n\nBuildFAT v%d.%d FINISHED\n", BUILDFAT_MAJOR_VERSION_ID, BUILDFAT_MINOR_VERSION_ID);
    return(0);
}

