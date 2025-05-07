/* file: ststoutl.h */                                           
/****************************************************************************
*  Copyright (c) 1995  : DMV - DigiMedia Vision
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in DigiMedia Vision Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
*****************************************************************************
*
*  Project Name        :
*  Task/Module Name    :  %qEnter Task/Module name:$
*  File Name           :  %-r%%-e%
*  Author              :  %qEnter Author / company:$
*  Originated          :  %date%ml2%dc2%ml6%dc3%mr3%date%ml5%dc3%mr2 %time
*
*  Description         :  ststoutl.h
*                      :
*
*
* Changes:-
*
* |DATE    |Modified By      |Mods and Reference
* ---------------------------------------------------------------
* |18/03/96|K Weatherhead SSL|OBS7516 tidy headers etc.
* |02/04/96|K Weatherhead SSL|OBS7548 remove segement storage buffer usage.
* |09/04/96|K Weatherhead SSL|OBS7555 Allow bitmaps bigger then 8192 bytes.
*
*****************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.1  $$Author:   ROSSB  $$Date:   Mar 24 1997 12:27:08  $
*
****************************************************************************/

#ifndef STSTOUTL_INCLUDED
#define STSTOUTL_INCLUDED

void StreamExtract08(UBYTE  bits_req,
                     UBYTE  *data);

void StreamExtract16(UBYTE   bits_req,
                     USHORT  *data);

STATUS StreamRemainingData(ULONG *ob_data_length);

BOOLEAN StreamNotExhausted(void);

BOOLEAN StreamOverrun(void);

void StreamInitialise(UBYTE          *first_segment_address,
                      SEGMENT_LENGTH first_segment_length,
                      UBYTE          *second_segment_address,
                      SEGMENT_LENGTH total_segment_length);

/* USHORT RequestSubtlTransferOut(BUFFER_OBJ *destination); */

void StreamAlign(void);

ULONG StreamProcessedSoFar(void);

void StreamCopyData(UBYTE  *target,
                    ULONG block_size);

#endif /* endif not defined STSTOUTL_H */


