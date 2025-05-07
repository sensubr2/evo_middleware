#include "osenv.h"
#include "ostype.h"  /* IPW */
#include "type.h"
#include "ucos.h"
#include <string.h>
#include "xnconf.h"  /* IPW */
#include "ebs.h"     /* IPW */
#include "terminal.h" 


/* ********************************************************************   */
/* HISTORY LOG                                                            */
/* ********************************************************************   */
#define NUM_HISTORY 10      /* number of entries in command history buffer */

char history_log[NUM_HISTORY][80];
int  curr_hist_add = 0;
int  curr_hist_disp = 0;
int  hist_entries = 0;
int  num_left_disp = 0;

void add_hist_log(PFCHAR str)
{
    tc_strcpy(&(history_log[curr_hist_add][0]), str);
    curr_hist_add++;
    if (curr_hist_add >= NUM_HISTORY)
        curr_hist_add = 0;
    curr_hist_disp = curr_hist_add;
    hist_entries++;
    num_left_disp++;
    if (hist_entries > NUM_HISTORY)
        hist_entries = NUM_HISTORY;
    num_left_disp = hist_entries;
    curr_hist_disp = curr_hist_add;
}

PFCHAR get_prev_hist(void)
{
    if ( (hist_entries == 0) || (num_left_disp <= 0) )
        return(0);

    curr_hist_disp--;
    num_left_disp--;
    if (curr_hist_disp < 0)
        curr_hist_disp = NUM_HISTORY-1;

    return(&(history_log[curr_hist_disp][0]));
}

PFCHAR get_next_hist(void)
{
    if ( (hist_entries == 0) || (num_left_disp >= (hist_entries-1)) )
        return(0);

    curr_hist_disp++;
    num_left_disp++;
    if (curr_hist_disp >= NUM_HISTORY)
        curr_hist_disp = 0;

    return(&(history_log[curr_hist_disp][0]));
}

/* promptedit allows the user to edit the string contained in           */
/* the variable "string".  They can erase it with backspace and type in */
/* a new one, or just press enter and leave it as it is.                */
void promptedit(PFCCHAR prompt, PFCHAR string)
{
    tm_cputs(prompt);
    tm_promptstring(string,FALSE);
}

/* promptstring allows the user to type something in to string, but it   */
/* does not allow them to edit what's already there.  In other words,    */
/* string is always overwritten with whatever the user types.            */
void promptstring(PFCCHAR prompt, PFCHAR string)
{
    tm_cputs(prompt);
    tm_gets(string);
}

void request_int(char *prompt, int *val)
{
char io_buf[80];

    tc_ltoa(*val, io_buf, 10);
/*  io_buf[0] = '\0';   */
    promptedit((PFCHAR)prompt, (PFCHAR)io_buf);
    *val = tc_atoi(io_buf);
}
