/*****************************************************************************
*  Copyright (c) 2004  : NDS
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS . without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :    FUSION
*  Task/Module Name    :    CDI GLUE
*  File Name           :    CDI.H
*  Author              :    Julia Rabinovich
*  Creation Date       :    13/09/2004
*  Description         :    File containing definition of the common functions
*							used by CDI Glue components
*
******************************************************************************
*
*  Modification History
*  --------------------
*
*  $Revision:  $$Author:  $$Date:  $
*
******************************************************************************/

#ifndef CDI_H
#define CDI_H

/*  this function opens either pipe or fifo used for breaking the poll
depend on the project settings
*/
extern int CDI_OpenFifo(char *fifo_name, int *read_fd, int *write_fd);

/* Following functions initialize CDI Glue components */
extern int CDI_IcamInit(void);

extern int N3282_ScInit(void);
extern int N3282_EcmInit(void);
extern int N3282_EmmInit(void);
extern int N3282_DescInit(void);
extern int N3282_EcmCorruptionInit(void);
extern int N3282_SecondaryscramblingInit(void);
extern int CDI_IcamInit(void);


#ifdef CDI_FLOW_CONTROL
extern void CDI_Debug(char *);
extern void CDI_DebugTrace(char *, unsigned char *, int);
extern void CDI_DebugCmd(char *, int);
#endif

#endif
