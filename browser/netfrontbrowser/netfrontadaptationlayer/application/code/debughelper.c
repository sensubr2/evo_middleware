/*****************************************************************************
*  Copyright (c) 2000  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  Netfront Browser
*  Task/Module Name    :
*  File Name           :
*  Author              :
*
*  Description         :
*
******************************************************************************/

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "type.h"
#include "device.h"
#if API >= 40
#include "xtvtypes.h"
#endif
#include "apitype.h"

#include "nfengine_intf.h"
#include "nfengine_inc.h"
#include "netfrontdebug.h"
#include "netappdef.h"
#include "debughelper.h"


#ifdef HISTORY_DUMP
void NetFrontDumpHistory(void)
{
    slim_pix cur_pix = slim_nil;
    slim_pix tmp_pix = slim_nil;
    TBrowserHistory *self = slim_nil;
    sEBLPanel *ipanel = slim_nil;
    THistoryEntry *entry;
    slim_bool to_be_removed = slim_false;
    slim_char *str_url = slim_nil;
    slim_int count = 0;
    printf("-------------------------- HISTORY -------------------------------\n");

    ipanel = slim_handle_lock(NetfrontPanel_GetContentPanel());
    self = &ipanel->bw->fHistory;

    cur_pix = self->fHeadEntry;
    while (cur_pix != slim_pix_nil) 
    {
        entry = TBrowserHistory_LocateItem(self, cur_pix);
        count++;

        str_url = TURLString_Lock(entry->fURL);
        if (self->fCurrentEntry == cur_pix)
        {
            printf("**[%d] [%s] \n", count, str_url);
        }
        else
        {
            printf("  [%d] [%s] \n", count, str_url);
        }
        TURLString_Unlock(entry->fURL);

        tmp_pix = entry->fNext;
        TBrowserHistory_UnlocateItem(self, cur_pix);

        cur_pix = tmp_pix;
    }
    printf("------------------------------------------------------------------\n");


    slim_handle_unlock(NetfrontPanel_GetContentPanel());

}
#if 0

    slim_int count = 0;
    TURLString out_url;
    TString out_title, out_url_str;
    slim_int out_charset;
    TBrowser* Browser;
    sEBLPanel* iself;
    sEBL* iBrowser;

    iself = (sEBLPanel*)slim_handle_lock(NetfrontPanel_GetContentPanel());
    iBrowser = (sEBL*)slim_handle_lock((slim_handle)iself->ebl);

    printf("-------------------------- HISTORY -------------------------------\n");
    while (slim_true ==  EBLPanel_getHistoryItem(NetfrontPanel_GetContentPanel(),
        count, &out_url, &out_title, &out_charset))
    {
        slim_int mode = SLIM_URL_READABLE_DEFAULT_IDN;
        slim_int err = 0;
        slim_char *url = slim_nil;
        slim_char *title = slim_nil;


        Browser = EBL_getBrowser(nfc.engine_instance.appEzFront);

        mode = Browser->fPref.fUseIDN ? SLIM_URL_READABLE_DEFAULT_IDN : SLIM_URL_READABLE_DEFAULT_NOIDN ;
        err = TBrowser_PaneMakeURLReadableString(Browser, TBrowserWindow_RootPane(iself->bw),
            LangSetInfo_GetArchCharSet(Browser->fPref.fI18NArchLangSet), mode, &out_url_str);
        url = TString_Lock(out_url_str);
        title = TString_Lock(out_title);
            
        count++;
        printf("[%2d] - URL[%s]  Title[%s] \n", count - 1, url, title);

        TString_Unlock(out_url_str);
        TString_Unlock(out_title);

        out_title = slim_nil;
        out_url_str = slim_nil;
        url = slim_nil;
        title = slim_nil;
    }
    count = -1;
    while (slim_true ==  EBLPanel_getHistoryItem(NetfrontPanel_GetContentPanel(),
        count, &out_url, &out_title, &out_charset))
    {
        slim_int mode = SLIM_URL_READABLE_DEFAULT_IDN;
        slim_int err = 0;
        slim_char *url = slim_nil;
        slim_char *title = slim_nil;


        Browser = EBL_getBrowser(nfc.engine_instance.appEzFront);

        mode = Browser->fPref.fUseIDN ? SLIM_URL_READABLE_DEFAULT_IDN : SLIM_URL_READABLE_DEFAULT_NOIDN ;
        err = TBrowser_PaneMakeURLReadableString(Browser, TBrowserWindow_RootPane(iself->bw),
            LangSetInfo_GetArchCharSet(Browser->fPref.fI18NArchLangSet), mode, &out_url_str);
        url = TString_Lock(out_url_str);
        title = TString_Lock(out_title);
        count--;
        printf("[%2d] - URL[%s]  Title[%s] \n", count + 1, url, title);

        TString_Unlock(out_url_str);
        TString_Unlock(out_title);
        
        out_title = slim_nil;
        out_url_str = slim_nil;
        url = slim_nil;
        title = slim_nil;
        
    }

    printf("------------------------------------------------------------------\n");

    slim_handle_unlock((slim_handle)iself->ebl);
    slim_handle_unlock(NetfrontPanel_GetContentPanel());
}
#endif
#endif /* HISTORY_DUMP */

#ifdef FONT_DUMP
void NetFrontPrintText(UBYTE *func, UBYTE *in_text, ULONG in_len)
{
    int text_idx = 0;
    printf("%s :", func);
    for (text_idx = 0; text_idx < in_len; text_idx++)
    {
        printf(" %c", in_text[text_idx]);
    }
    printf("\n");
}

void NetFrontPrintHex(UBYTE *func, UBYTE *in_text, ULONG in_len)
{
    int text_idx = 0;
    printf("%s : HEX: ", func);
    for (text_idx = 0; text_idx < in_len; text_idx++)
    {
        printf(" %x", in_text[text_idx]);
    }
    printf("\n");
}
#endif

