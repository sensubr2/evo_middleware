#include "stdio.h"
#include "bstd.h"
#include "catest.h"

char *NextArgString(ARG *arg_list)
{
    char *arg = NULL ;

    /* obtain next argument from argument line (if any) */

    /* find start of argument */

    while (**(char**)arg_list == ' ' || **(char**)arg_list == '\t')
    {
        *(char**)arg_list += 1 ;
    }

    if (**(char**)arg_list != '\0')
    {
        arg = *(char**)arg_list ;

        /* find end of argument */

        while (**(char**)arg_list != '\0' && **(char**)arg_list != ' ' &&
               **(char**)arg_list != '\t')
        {
            *(char**)arg_list += 1 ;
        }

        /* terminate this argument and prepare for next (if any) */

        if (**(char**)arg_list != '\0')
        {
            **(char**)arg_list = '\0' ;

            *(char**)arg_list += 1 ;
        }

    } /* else no more arguments */

    return arg ;
}

