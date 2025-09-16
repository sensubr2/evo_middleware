#include <stdio.h> /* for NULL */
#include <assert.h> /* for assert */
#include <string.h>
#include "llist.h"
#include "catalog.h"

/* variables */
static char *file_names[] = 
{
    {"24hours\\TC.CFG"},
    {"scrambled_P1_iceage\\mstcrec.str"},
    {"sales\\TC.CFG"},
    {"PDL\\SRC_D1"},
    {"PDL\\SRC_D2"},
    {"C_2S_1\\REC.STR"},
    {"C_2S_2\\REC.STR"},
    {"PDL\\DST_S1.STR"}
};

/* this global variable is used by catalog_common.c also */
extern llist *p_catalog = NULL;


/* implementations */
int create_catalog(const char *basedir)
{
    int res = 0;
    char path[MAX_PATH];
    catalog_entry *p_entry;
    int i;

    printf("creating catalog: basedir = %s\n", basedir);
    strcpy (path, basedir);

    for (i=0; i<(sizeof(file_names)/sizeof(file_names[0])); ++i)
    {
	/* setup full path to subdir */
	strcpy(path, basedir); /* initialize path */
	/* add trailing `/' if needed */
	if (path[strlen(path)-1] != '\\')
	{
	    strcat(path, "\\");
	}
	strcat(path, file_names[i]);
	/* add it to catalog entry */
	p_entry = (catalog_entry*)malloc(sizeof(catalog_entry));
	if (p_entry == NULL)
	{
	    res = -1;
	    break;
	}
	/* allocate space for file name*/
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
	/* add it to linked list */
	p_catalog = llist_add_before(p_catalog, p_entry);
    }

    if (res == -1)
    {
	printf("failed to create catalog\n");
	release_catalog();
    }

    return res;
}
