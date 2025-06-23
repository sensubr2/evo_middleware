/*****************************************************************************
*  Copyright (c) 1999  : NDS - News Digital Systems
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in News Digital Systems Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  IKONIC APPLICATION
*  Task/Module Name    :  
*  File Name           :  l2vligat.c
*  Author              :  
*  Originated          :  07/10/97 14:52:50
*
*  Description         :
*                      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.1  $$Author:   surendras  $$Date:   Aug 29 2006 18:21:42  $
*
******************************************************************************/

/* This file implements the algorithm for ligating. */
/* Ligation is when two consecutive character are combined */
/* into a 3 third character. */
/*  */
#include "type.h"
#include "apitype.h"
#include "textrev.h"
#include "language.h"
#include "l2v.h"
#include "ligtabs.h"




G_BYTE LigateChars(WORD c1, WORD c2, WORD nPrevCode);


void 
    LigateLine()
    {
        int nStart;
        int nEnd;
        WORD cPrevIfHA;
        WORD cPrevPrevLogArabicNonDiacritical;
        WORD cPrevLogArabicNonDiacritical;
        int i;
        int cLigResult;
        int cLog;

        nEnd   = GetLineEnd();
        nStart = GetLineStart();
        if (nStart > nEnd)
            return;

        
        /* cPrevIfHA = 0 if last char was not Hebrew/Arabic  */
        /*           = previous font char if last char was Hebrew/Arabic */
        cPrevIfHA = (IsHebrewOrArabic(nStart)) ? GetChar(nStart)
                                                   : 0;
        
        cPrevPrevLogArabicNonDiacritical = 0;/* logical (CodePage) char which */
                                                 /* is Arabic but not a Diacritical and is */
                                                 /* is before cPrevIfHA (that is why */
                                                 /* it is called "prev prev") */
        cPrevLogArabicNonDiacritical = GetLogChar(nStart);  /* same as above */
                                                /* but only Previous */
        for (i = nStart + 1; i <= nEnd; i++)
        {
            if (IsHebrewOrArabic(i))
            {
                if (cPrevIfHA)
                {
                    cLigResult = 
                        LigateChars(cPrevIfHA, (WORD)GetChar(i), cPrevPrevLogArabicNonDiacritical);
                    if (cLigResult)
                    {
                        SetChar(i, cLigResult); /* It is important that the ligature get put into */
                                                /* the current char so that next iteration it will */
                                                /* be the previous char */
                        DeleteChar(i - 1);
                    }
                }
                cPrevIfHA = GetChar(i);

                /* Set values for next iteration */
                if (cPrevLogArabicNonDiacritical)
                    cPrevPrevLogArabicNonDiacritical = cPrevLogArabicNonDiacritical;

                cLog = GetLogChar(i);
                if (!K_ISDIACRITIC_A(cLog))
                {
                    cPrevLogArabicNonDiacritical = cLog;
                }
            }
            else /* Current char is not Hebrew/Arabic */
            {
                cPrevIfHA = 0;
                cPrevPrevLogArabicNonDiacritical = 
                    cPrevLogArabicNonDiacritical = 0;
            }
        } /* end for loop */
    }
                



/*
 * LigateChars -- return the ligated result of the given characters.
 *    return NUL if no chars don't ligate.
 * c1 is the first char in the given font.  c2 is the next char in given font.
 * nPrevCode is the previous non-diacritical char in block of script with 
 * same script.  If no such char exists, it is 0.
 */
G_BYTE 
    LigateChars(WORD c1, WORD c2, 
        WORD nPrevCode)
    {
        G_BYTE *pLigTab;
        WORD *pLigList;
        int i;
        int iStart;
        G_BYTE cTxtResult = 0;
    
        pLigTab = LigatureTableSimpArabic;
        pLigList = LigatureListSimpArabic;
          
        iStart = pLigTab[c1];
        if (iStart > 0) {
            for (i = iStart; pLigList[i] != 0; i++) 
            {
                if (LOBYTE (pLigList[i]) == c2) 
                {
                    cTxtResult = HIBYTE (pLigList[i]);
                    break;
                }
            }
        }
    
        if (cTxtResult == NUL && 
            K_ISDIACRITIC_FONT(c2)&&
            K_ISDIACRITIC_FONT(c1) )
        {   /* 2 diacritics in a row, no ligature -  */
            /* try to switch the order of the diacritics */
            /* if no ligature found - ignore the second one. */
            iStart = pLigTab[c2];
            if (iStart > 0) 
            {
                for (i = iStart; pLigList[i] != 0; i++) 
                {
                    if (LOBYTE (pLigList[i]) == c1) 
                    {
                        cTxtResult = HIBYTE (pLigList[i]);
                        break;
                    }
                }
            }
            return cTxtResult ? cTxtResult : (G_BYTE) c1;
        }
    
        if (IS_SIMP_LAM_ALIF(cTxtResult)) {
            /* special case in simplified Arabic:
              Lam Alifs after 4 form letters take a different shape */
            /* find previous letter (code page): */
            if (ArabicForm[nPrevCode] == KCTYPE_4FORM)
                cTxtResult++;
        }

        return cTxtResult;
    }

