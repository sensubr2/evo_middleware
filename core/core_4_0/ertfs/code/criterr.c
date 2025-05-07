
#ifdef FAT_SUPPORT

#include <mwpcdisk.h>


char *med_st[] =
{
    "", "BAD_FORMAT",
    "CRERR_NO_CARD", "CRERR_BAD_CARD", "CRERR_CHANGED_CARD",
    "CRERR_CARD_FAILURE", "CRERR_ID_ERROR" ,"CRERR_ECC_ERROR"
};

#define tstshow(X) tm_printf_2("%s\n", X)


static void tstshow2(PFCHAR str1, PFCHAR str2)
{
char buf[80];
    tc_strcpy(buf, str1);
    tc_strcat(buf, str2);
    tstshow(buf);
}



int  critical_error_handler(int driveno, int media_status, dword sector)
{

// If you don't have console input you may return abort unconditionally
//  return (CRITICAL_ERROR_ABORT);

char inbuf[20];
DDRIVE *pdr;
BOOLEAN needs_flush;
// dword ltemp;

    pdr = mem_drives_structures+driveno;
    if (pdr->fat_is_dirty || pc_test_all_fil(pdr))
        needs_flush = TRUE;
    else
        needs_flush = FALSE;

    tstshow2("Media status == ", med_st[media_status]);
    tstshow2("Volume == ", (PFCHAR)(pdr->volume_label));
/*   ltemp = pdr->volume_serialno;
    printf("Serial # == %X-%X\n", ltemp >> 16, ltemp & 0xffff);
*/
    if (needs_flush)
        tstshow("Volume is dirty");
    else
        tstshow("Volume is clean");
    tstshow2("Serial number :", (PFCHAR)(pdr->drv_serial_number));
    while(1)
    {
#if (USE_PCMCIA || USE_TRUE_IDE)
        if (media_status == CRERR_BAD_FORMAT)
        {
            tm_printf("Type A to abort F to Format");
            tm_gets((PFCHAR)inbuf);
        }
        else if (media_status == CRERR_ID_ERROR ||
                media_status == CRERR_ECC_ERROR)
        {
            if (media_status == CRERR_ID_ERROR)
                tstshow("ID not found on sector"); /* , sector); */
            else if (media_status == CRERR_ECC_ERROR)
                tstshow("ECC error on sector"); /* , sector); */
            tstshow("Type W to clear the bad sector with a write and retry");
            tstshow("Type A to Abort the read call");
            tm_printf("Type R to retry read call");
            tm_gets((PFCHAR)inbuf);
        }
        else
#endif

        tm_printf( "Type A to abort R to Retry");
        tm_gets( (PFCHAR)inbuf);
        pc_str2upper(inbuf, inbuf);
        if (inbuf[0] == 'A')
            return (CRITICAL_ERROR_ABORT);
        else if (inbuf[0] == 'R')
            return (CRITICAL_ERROR_RETRY);
#if (USE_PCMCIA || USE_TRUE_IDE)
        else if (inbuf[0] == 'F')
            return (CRITICAL_ERROR_FORMAT);
        else if (inbuf[0] == 'W')
            return (CRITICAL_ERROR_CLEARECC);
#endif
    }
}

#else
static unsigned char dummy = 0;
#endif /*FAT_SUPPORT*/
