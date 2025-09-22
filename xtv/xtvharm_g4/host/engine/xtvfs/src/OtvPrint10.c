//#include "opentvx.h"
typedef void* V10[10];

int NDS_OS_Print10(char* format, V10 parm)
{
		return o_printf ( 
				format, 
				parm[0], parm[1], parm[2], parm[3], parm[4], 
				parm[5], parm[6], parm[7], parm[8], parm[9] );

}

static char a[2] = "a";
char* XDBG_gets(char* X)
{
	o_printf("\n no XDBG_gets implementation, return a");
	return a;
}