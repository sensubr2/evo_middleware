/*
* EBS - RTFS (Real Time File Manager)
*
* Copyright Peter Van Oudenaren , 1993
* All rights reserved.
* This code may not be redistributed in source or linkable object form
* without the consent of its author.
*/
/*
*****************************************************************************
    MKROM.C   - Create a rom disk from an MS-DOS sudirectory

Summary

    MKROM subdir


 Description
    Traverses the subdirectory "subdir" and make an exact image of that
    subdirectory in a file named romdisk.dat. The file romdisk.dat
    can be placed directly into a rom and accessed via the rom disk
    device driver.



Example:

    mkrom c:\dev\romimage


*****************************************************************************
*/
#ifdef FAT_SUPPORT

#include <stdlib.h>
#include <stdio.h>
#include <fcntl.h>
#include <conio.h>
#include <dos.h>
#include <io.h>
#include <direct.h>
#include <string.h>
#include <mwpcdisk.h>

/* Write your own routines to create these. */
#define BIN_VOL_LABEL 0x12345678L
#define STR_VOL_LABEL "VOLUMELABE" /* 11 chars max */

#define SUPPORT_WIN95      1 /* leave this on if building in win95/nt. off in dos */

#if (SUPPORT_WIN95)
typedef struct _finddata_t statobj_t;
#else
typedef struct _find_t     statobj_t;
#endif

#ifndef MAX_PATH_LEN
    #if (SUPPORT_WIN95)
    #define MAX_PATH_LEN    260
    #else
    #define MAX_PATH_LEN    256
    #endif
#endif

word host_disk_size;

int traverse(char *name, int level);
int copy_files(char *name, int level);
int make_directories(char *name, int level);


void usage()                                         /*__fn__*/
{
    printf("Usage: mkrom path [extra_blocks]\n");
}

void bintoc(void);

void exit(int);

char imagepath[MAX_PATH_LEN];

int  n_files = 0;
int  n_subs = 0;
long n_dir_clusters  = 0;
long n_file_clusters = 0;
int  cluster_size = 1;
int  cluster_size_bytes = 512;
int  fat_size = 2;              /* bytes per fat entry */
int  root_path_len = 0;    /* remember how much of each path is the root */


int bytes_to_clusters(long bytes);
int bytes_to_blocks(long bytes);
int blocks_to_clusters(long blocks);
int dirents_to_clusters(int dirents);


int bytes_to_clusters(long bytes)
{
    return (blocks_to_clusters(bytes_to_blocks(bytes)));
}

int bytes_to_blocks(long bytes)
{
    return ((bytes+511)/512);
}

int blocks_to_clusters(long blocks)
{
    return ((blocks + cluster_size - 1) / cluster_size);
}

int dirents_to_clusters(int dirents)
{
    return (blocks_to_clusters((dirents + 15)/16));
}
void main(int argc, char **argv)                                     /*__fn__*/
{
long  n_fat_entries;
long  n_fat_clusters;
long  n_clusters;
int  extra_blocks;

    /* past 0 */
    argc--;
    argv++;

    if (!argc)
    {
        usage();
    }
    else /* Get the path */
        pc_str2upper(&imagepath[0],*argv); /* copy and to upper */
    argc--;
    argv++;
    if (argc)
        extra_blocks = atoi(*argv);
    else
        extra_blocks = 0;

printf("Extra blocks == %d\n", extra_blocks);
    /* How long is the path to the root.. We'll strip this off of the
       front of the strings when we build RTFS files in the file immage */
    root_path_len = tc_strlen(imagepath);

    traverse(imagepath, 0);
    printf("\n");
    printf("\n");
    printf("\n");
    printf("%10.10d Files\n", n_files);
    printf("%10.10d Subdirectories\n", n_subs);
    printf("%10.10ld Directory clusters\n", n_dir_clusters);
    printf("%10.10ld Bytes in file\n", n_file_clusters * cluster_size_bytes);

    n_file_clusters = n_file_clusters + extra_blocks/cluster_size;

    n_fat_entries = n_dir_clusters + n_file_clusters;
    n_fat_clusters = bytes_to_clusters(n_fat_entries * fat_size);
    n_clusters = (n_fat_clusters * cluster_size_bytes + fat_size*2-1)/fat_size;
    host_disk_size = (word) (n_clusters * cluster_size);

    printf("Total blocks required = %d\n",host_disk_size);

    if (!pc_format("A:"))
    {
        printf("Format failed \n");
        exit(-1);
    }

    pc_set_default_drive("A:");

    printf("Creating subdirectories\n");
    if (make_directories(imagepath, 0) < 0)
    {
        printf("Can't create subdirectories \n");
        exit(-1);
    }

    printf("Copying files\n");
    if (copy_files(imagepath, 0) < 0)
    {
        printf("Can't copy files\n");
        printf("Try adding extra blocks to the comand line\n");
        printf("Increment extra blocks untill it works\n");
        printf("For example: mkrom \\romdata 4\n");
        exit(-1);
    }

    printf("Creating romdisk.h from filedisk.dat\n");
    bintoc();
}

int traverse(char *name, int level)
{
statobj_t statobj;
char path[MAX_PATH_LEN];
char *pkind;
int  entries;
int  i;
#if (SUPPORT_WIN95)
long dd;
#endif

    entries = 0;

    for (i = 0; i < level; i++)
        printf(" ");
    printf("Processing directory %s\n", name);
    strcpy(path, name);
    strcat(path, "\\*.*");

    /* Print them all */
#if (SUPPORT_WIN95)
    if ((dd = _findfirst(path, &statobj)) < 0)
#else
    if (_dos_findfirst(path, _A_NORMAL|_A_SUBDIR, &statobj)!=0)
#endif
    {
        return(0);
    }
    else
    {
        do
        {
            entries += 1;
#if (VFAT)
            entries += (tc_strlen(statobj.name) + 12)/13; // Account for lfn data
#endif

            if ( (strcmp(".", statobj.name)==0) ||
                 (strcmp("..", statobj.name)==0)  )
                pkind = "d";
            else if( statobj.attrib & _A_SUBDIR )
            {
                n_subs += 1;
                pkind = "d";
            }
            else
            {
                n_files += 1;
                n_file_clusters += (long) bytes_to_clusters(statobj.size);
                pkind = "-";
            }
            // matches unix output.
            for (i = 0; i < level; i++)
                printf(" ");
            printf("%s  %8ld  %-12s\r", pkind, statobj.size,statobj.name);
#if (SUPPORT_WIN95)
        } while (_findnext(dd, &statobj) == 0);

        _findclose(dd);
#else
        } while (_dos_findnext(&statobj) == 0);
#endif
    }
    /* Track root entries and blocks used by dir ents */
    n_dir_clusters += dirents_to_clusters(entries);

    /* Now traverse */
#if (SUPPORT_WIN95)
    if ((dd=_findfirst(path, &statobj))<0)
#else
    if (_dos_findfirst(path, _A_SUBDIR, &statobj)!=0)
#endif
    {
        return(0);
    }
    else
    {
        do
        {
            if( statobj.attrib & _A_SUBDIR )
            {
                if ( (strcmp(".", statobj.name)!=0) &&
                     (strcmp("..", statobj.name)!=0)  )
                {
                    strcpy(path, name);
                    strcat(path, "\\");
                    strcat(path, statobj.name);
                    traverse(path, level+1);
                    strcpy(path, name);
                    strcat(path, "\\*.*");
                }
            }
#if (SUPPORT_WIN95)
        } while (_findnext(dd, &statobj) == 0);

        _findclose(dd);
#else
        } while (_dos_findnext(&statobj) == 0);
#endif
    }
    return(1);
}


int make_directories(char *name, int level)
{
statobj_t statobj;
char path[MAX_PATH_LEN];
char *p;
#if (SUPPORT_WIN95)
long dd;
#endif
#if (!VFAT)
char newpath[MAX_PATH_LEN];
#endif

    if (level)
    {
        p = name + root_path_len;

#if (!VFAT)
        // USE upper case for 8.3
        pc_str2upper(newpath, p);
        p = newpath;
#endif
        printf("Creating directory %s\n", p);
        if (!pc_mkdir(p) )
        {
            printf("Failed creating directory %s\n", p);
            return(-1);
        }
    }

    strcpy(path, name);
    strcat(path, "\\*.*");

#if (SUPPORT_WIN95)
    if ((dd = _findfirst(path, &statobj))<0)
#else
    if (_dos_findfirst(path, _A_SUBDIR, &statobj)!=0)
#endif
    {
        return(0);
    }
    else
    {
        do
        {
            if( statobj.attrib & _A_SUBDIR )
            {
                if ( (strcmp(".", statobj.name)!=0) &&
                     (strcmp("..", statobj.name)!=0)  )
                {
                    strcpy(path, name);
                    strcat(path, "\\");
                    strcat(path, statobj.name);
                    if (make_directories(path, level+1) != 0)
                        return(-1);
                    strcpy(path, name);
                    strcat(path, "\\*.*");
                }
            }
#if (SUPPORT_WIN95)
        } while (_findnext(dd, &statobj) == 0);

        _findclose(dd);
#else
        } while (_dos_findnext(&statobj) == 0);
#endif
    }
    return(0);
}

/* Copy Native file *from to dos path *to */
BOOLEAN copy_one_file(char *path, char *filename)            /* __fn__ */
{
static char dos_path[MAX_PATH_LEN];
static char buf[1024];
PCFD  fd;
short res,res2;
int fi;
BOOLEAN retval = TRUE;
char *to;
#if (!VFAT)
char newpath[MAX_PATH_LEN];
#endif

    strcpy(dos_path, path);
    strcat(dos_path, "\\");
    strcat(dos_path, filename);

    /* Strip the leading path when we go to rtfs */
    to = &dos_path[root_path_len];
#if (!VFAT)
// USE upper case for 8.3
        pc_str2upper(newpath, to);
        to = newpath;
#endif
    printf("Copying %s to %s\n", dos_path, to);

    if ( (fi = open(dos_path,O_RDONLY|O_BINARY)) < 0)    /* Open binary read */
    {
        printf("Cant open %s\n",dos_path);
        return (FALSE);
    }
    else
    {
        /* Open the PC disk file for write */
        if ((fd = po_open(to,(PO_BINARY|PO_RDWR|PO_CREAT|PO_TRUNC),
                             (PS_IWRITE | PS_IREAD) ) ) < 0)
        {
            printf("Cant open %s error = %i\n",to, -1);
             return (FALSE);
        }
        else
        {
            /* Read from host until EOF */
            while ( (res =(short) read(fi,&buf[0],1024)) > 0)
            {
                /* Put to the drive */
                if ( (res2 = po_write(fd,buf,res)) != res)
                {
                    printf("Cant write %x %x \n",res,res2);
                    retval = FALSE;
                    break;
                }
            }
            /* Close the pc file flush buffers &  and de-allocate structure */
            po_close(fd);

            /* close the native file */
            /* PORT-ME */
            close(fi);

            return (retval);
        }
    }
}


int copy_files(char *name, int level)
{
statobj_t statobj;
char path[MAX_PATH_LEN];
#if (SUPPORT_WIN95)
long dd;
#endif

    printf("Processing directory %s\n", name);
    strcpy(path, name);
    strcat(path, "\\*.*");

#if (SUPPORT_WIN95)
    if ((dd = _findfirst(path, &statobj))>=0)
#else
    if (_dos_findfirst(path, _A_NORMAL, &statobj)==0)
#endif
    {
        do
        {
            if(!(statobj.attrib & (_A_SUBDIR) ))
            {
                if (!copy_one_file(name, statobj.name))
                    return(-1);
            }
#if (SUPPORT_WIN95)
        } while (_findnext(dd, &statobj) == 0);

        _findclose(dd);
#else
        } while (_dos_findnext(&statobj) == 0);
#endif
    }

    /* Now traverse */
#if (SUPPORT_WIN95)
    if ((dd = _findfirst(path, &statobj)) < 0)
#else
    if (_dos_findfirst(path, _A_SUBDIR, &statobj) != 0)
#endif
    {
        return(0);
    }
    else
    {
        do
        {
            if( statobj.attrib & _A_SUBDIR )
            {
                if ( (strcmp(".", statobj.name)!=0) &&
                     (strcmp("..", statobj.name)!=0)  )
                {
                    strcpy(path, name);
                    strcat(path, "\\");
                    strcat(path, statobj.name);
                    if (copy_files(path, level+1) < 0)
                        return(-1);
                    strcpy(path, name);
                    strcat(path, "\\*.*");
                }
            }
#if (SUPPORT_WIN95)
        } while (_findnext(dd, &statobj) == 0);

        _findclose(dd);
#else
        } while (_dos_findnext(&statobj) == 0);
#endif
    }
    return(0);
}

void bintoc(void)
{
FILE *infile, *outc;
int c, linecount=0;
long count=0;

    infile = fopen("filedisk.dat", "rb");
    if (infile == NULL)
    {
        perror("filedisk.dat");
        exit(-1);
    }

    outc = fopen("romdisk.h", "wt");
    if (outc == NULL)
    {
        perror("romdisk.h");
        fclose(infile);
        exit(-1);
    }

    fprintf(outc, "/* %s */\n", "romdisk.h");
    fprintf(outc, "/* Automatically Created from %s using BINTOC.EXE */\n", "filedisk.dat");
    fprintf(outc, "\nunsigned char far %s[]=\n{\n", "romdisk_data");

    // write the C file
    while ((c=fgetc(infile)) != EOF)
    {
        if (linecount < 16)
        {
            fprintf(outc, " 0x%02x, ",c);
            linecount++;
        }
        else
        {
            fprintf(outc, " 0x%02x,\n", c);
            linecount=0;
        }

        count++;
    }

    fprintf(outc, "};\n");

    fclose(infile);
    fclose(outc);
}

#else
static unsigned char dummy = 0;
#endif /*FAT_SUPPORT*/
