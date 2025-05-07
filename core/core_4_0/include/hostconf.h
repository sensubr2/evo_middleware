/*****************************************************************************
*  Copyright (c) 2007  : NDS Limited
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name         :   PDL
*  Task/Module Name     :   CORE
*  File Name            :   hostconf.h
*  Author               :   Abdul Shukur
*  Originated           :   20/03/2008
*
*  Description          :   Name to IP address resolution using host
*                           configuration EMM.
*
******************************************************************************
*
*  Modification History
*  ---------------------------------------------------------------------------
*  Date             Version     Author          Changes
*  ---------------------------------------------------------------------------
*  Mar 20, 2008     1.00        Abdul Shukur    Initial version
*
******************************************************************************/

#ifndef _HOSTCONF_H
#define _HOSTCONF_H

/****************************************************************************/
/*  FUNCTION    :   HandleDataToIrd()                                       */
/*  DESCRIPTION :   This function will handle the DATA TO IRD EMM           */
/*                                                                          */
/*  Parameters  : *data - INPUT -  a pointer to payload.                    */
/*                                                                          */
/*      length - INPUT - length of the payload.                             */
/*                                                                          */
/*  RETURNS     :   STATUS                                                  */
/*      OK - If HOSTS file and NVRAM updated with hosts entries successfully*/
/*      NOT_OK - If Not able to update the HOSTS file or NVRAM.             */
/*  NOTES       :   None    .                                               */
/****************************************************************************/
STATUS HandleNameResolutionEMM(UBYTE *data, LONG length);


/****************************************************************************/
/*  FUNCTION    :   InitialiseHostsEntry()                                  */
/*  DESCRIPTION :   This function will update the HOSTS file with the       */
/*  hosts_entries from the NVRAM at the time of initialisation.             */
/*                                                                          */
/*  Parameters  :   None                                                    */
/*                                                                          */
/*  RETURNS     :   None                                                    */
/*  NOTES       :   None                                                    */
/****************************************************************************/
void InitialiseHostsEntry(void);

#endif /* _HOSTCONF_H */

