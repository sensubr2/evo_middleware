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

/* Enable the below macro to pintf the text for draw text methods */
/*#define FONT_DUMP*/


/* Enable the below macro to dump the history */
/*#define HISTORY_DUMP*/


/******************************************************************************/

#ifdef FONT_DUMP
#define NF_PRINT_TEXT(x, y, z)  NetFrontPrintText(x, y, z)
#define NF_PRINT_HEX(x, y, z)   NetFrontPrintHex(x, y, z)
#else
#define NF_PRINT_TEXT(x, y, z)
#define NF_PRINT_HEX(x, y, z)
#endif

#ifdef HISTORY_DUMP
#define NF_DUMP_HISTORY(x) printf x;printf("\n");NetFrontDumpHistory();
#else
#define NF_DUMP_HISTORY(x)
#endif

/*******************************************************************************
* Function Name :   NetFrontDumpHistory
* Description   :   Dump the history Entries of Current Browser Window
*
* Parameters    :   None
*
* Returns       :   Void
*******************************************************************************/
void NetFrontDumpHistory(void);

/*******************************************************************************
* Function Name :   NetFrontPrintText
* Description   :   Print the given string till the given length in TEXT format
*
* Parameters    :   None
*
* Returns       :   Void
*******************************************************************************/
void NetFrontPrintText(UBYTE *func, UBYTE *in_text, ULONG in_len);

/*******************************************************************************
* Function Name :   NetFrontPrintText
* Description   :   Print the given string till the given length in HEX format
*
* Parameters    :   None
*
* Returns       :   Void
*******************************************************************************/
void NetFrontPrintHex(UBYTE *func, UBYTE *in_text, ULONG in_len);


