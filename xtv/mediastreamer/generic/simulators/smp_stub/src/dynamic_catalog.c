#include <string.h>
#include <sys/types.h>
#include <dirent.h>
#include <errno.h>
#include <unistd.h> /* also for _SC_PAGE_SIZE */
#include <stdlib.h>
#include <stdio.h>
#include "llist.h"
#include "catalog.h"


/* int main(int argc, char** argv) */
/* { */
/*     catalog_entry *p_catalog; */

/*     if (argc != 2) */
/*     { */
/* 	printf("usage: list_stream_files <DIRNAME>\n"); */
/* 	return 1; */
/*     } */

/*     p_catalog = create_catalog(argv[1]); */
        
/*     print_catalog(p_catalog); */

/*     release_catalog(p_catalog); */
    
/*     return 0; */
/* } */

/* variables */
/* this global variable is used by catalog_common.c also */
llist *p_catalog = NULL;

/* function declaration */
int dir_contains_stream_file(char *path);
/* find file in given directory */
struct dirent *findfile(DIR *p_dir, const char *file_name);
/* this function is only needed until we stop calling posix directly
   and instead call XTVFS calls */
static char *ForwardSlashify(char *path);

static char *SMPSTUB_ErrnumToString(int errnum);


/* implementations */
int create_catalog(const char *basedir)
{
    int res = 0;
    DIR *p_basedir;
    struct dirent *p_dirent;
    char path[MAX_PATH] = {0};
    catalog_entry *p_entry;

    /* we need to forwardslashify until we stop calling posix directly
       and instead call XTVFS calls */ 
    strcpy (path, basedir);
    ForwardSlashify(basedir);


    printf("creating catalog: basedir = %s\n", basedir);
    if (! (p_basedir = opendir(basedir)))
    {
	printf("error opening basedir: %s", SMPSTUB_ErrnumToString(errno));
	return -1;
    }

    while ((p_dirent = readdir(p_basedir)) != NULL)
    {
	/* ignore `.' and `..' */
	if (p_dirent->d_name[0] == '.')
	{
	    continue;
	}
	/* setup full path to subdir */
	strcpy(path, basedir); /* initialize path */
	/* add trailing `/' if needed */
	if (path[strlen(path)-1] != '/')
	{
	    strcat(path, "/");
	}
	strcat(path, p_dirent->d_name);
	
	/* check if subdir contains a.ts file or a TC.CFG file */
	if (dir_contains_stream_file(path))
	{
	    /* add it to catalog entry */
	    p_entry = (catalog_entry*)malloc(sizeof(catalog_entry));
	    if (p_entry == NULL)
	    {
		res = -1;
		break;
	    }
	    /* allcate space for file name*/
	    p_entry->p_name = (char*)malloc(strlen(path)+1);
	    if (p_entry->p_name == NULL)
	    {
		printf("failed to allocate space for file_name\n");
		free(p_entry);
		res = -1;
		break;
	    }
	    printf("adding %s to catalog\n", path);
	    /* copy file name into catalog entry */
	    strcpy(p_entry->p_name, path);
	    /* change all path separators to backslashes */
	    BackSlashify(p_entry->p_name);
	    /* add it to linked list */
	    p_catalog = llist_add_before(p_catalog, p_entry);
	}
    }
    
    if (res == -1)
    {
	printf("failed to create catalog\n");
	release_catalog();
    }
    /* close base directory */
    closedir(p_basedir);
    
    return res;
}

int dir_contains_stream_file (char *path)
{    
    struct dirent *p_dirent;
    DIR *p_subdir;
    int found_file = 0;

    printf("searching for stream file in %s ...\n", path);

    /* open the subdir */
    if ((p_subdir = opendir(path)) == NULL)
    {
	if (errno != ENOTDIR)
	{
	    printf("failed to open dir %s, error = %s\n",
		   path, SMPSTUB_ErrnumToString(errno));
	}
	return 0;
    }
/*     printf("opened dir %s\n", path); */
    
    /* look for TC.CFG file */
    p_dirent = findfile(p_subdir, "TC.CFG");
    
    /* did not find TC.CFG, look for mstcrec.str stream file */
    if (p_dirent == NULL)
    {
	p_dirent = findfile(p_subdir, "mstcrec.str");
    }

    if (p_dirent != NULL)
    {
	strcat(strcat(path, "/"), p_dirent->d_name);
	found_file = 1;
    }
    
    /* close subdir */
    closedir(p_subdir);
    
    return found_file;
}

struct dirent *findfile(DIR *p_dir, const char *file_name)
{
    struct dirent *p_dirent;
    
    /* go back to beginning of dir */
    rewinddir(p_dir);
    
    /* search all files */
    while ((p_dirent = readdir(p_dir)) != NULL)
    {
	if (strcmp(p_dirent->d_name, file_name) == 0)
	{
/* 	    printf("FOUND stream file %s\n", p_dirent->d_name); */
	    /* exit loop */
	    break;
	}
    }
    return p_dirent;
}

char *BackSlashify(char *path)
{
    char *p_iter = path;
    
    while (*p_iter != '\0')
    {
	if (*p_iter == '/')
	{
	    *p_iter = '\\';
	}
	p_iter++;
    }
    return path;
}


static char *ForwardSlashify(char *path)
{
    char *p_iter = path;
    
    while (*p_iter != '\0')
    {
	if (*p_iter == '\\')
	{
	    *p_iter = '/';
	}
	p_iter++;
    }
    return path;
}


static char *SMPSTUB_ErrnumToString(int errnum)
{
#ifndef _SC_PAGE_SIZE
    return strerror(errnum);
#else
    static char err_msg[256];

    if (strerror_r(errnum, err_msg, 256) != 0)
    {
        strcpy(err_msg, "Could not convert errno.");
    }
    return err_msg;
#endif
}
