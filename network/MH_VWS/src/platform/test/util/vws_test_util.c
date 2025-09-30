
#include <stdio.h>
#include <string.h>
/*#include "vws_test_util.h"*/

/*returns : 0 for success, -1 for error*/
int vws_test_util_overwrite_file(const char * name, char * buffer)
{

    int status = -1;

    if(name && buffer && strlen(buffer))
    {
        FILE *f = fopen(name,"w");

        if(f)
        {
            fprintf(f,"%s",buffer);
            fflush(f);
            status = fclose(f);
        }
    }
    printf("vws_test_util_overwrite_file status [%s][%d]\n",name,status);
    return status;
}

int vws_test_util_rename_file(const char *from,const char* to)
{
    int status = -1;
    FILE *f = NULL;
    if(from && to)
    {
        if(f= fopen(from,"r"))
        {
            if(!fclose(f))
            {
                remove(to);
                status = rename(from,to);
           }
        }
    }

    printf("vws_test_util_rename_file status [%s to %s][%d]\n",from,to,status);
    return status;
}

