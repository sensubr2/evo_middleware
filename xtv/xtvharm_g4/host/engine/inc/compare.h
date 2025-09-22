/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.
  
  P R O P R I E T A R Y        C O N F I D E N T I A L
  
  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.
  
  ===========================================================================
  \Purpose: 
  1. Compares two binaries files.
  2. Compares events file from the IRD with a PC simulated file.
  3. Checks the ticks intervals for events file created on the IRD.

  ===========================================================================
  VSS file:    $Workfile: compare.h $    $Revision: 1 $
  VSS last change:    $Author: Obental $    $Date: 7/20/05 8:34p $    $Modtime: 2/08/05 11:21a $
  $ History: $
  
\*****************************************************************************/




#ifndef _COMPARE
#define _COMPARE

/*******************************************************************   
 * This function is responsible to compare the events (ticks non
 * included) between two files, one of the files is the reference.
 * The time is not checked. The invalid events are returned in a 
 * pointer to a list of packet numbers.
 *	
 *  INPUT:	RefElU      -- path of the reference ELU.
 *          ElU         -- path of the ELU to be checked
 *	OUTPUT  InvalidEvent-- pointer to the packet number of the 
 *						   invalid events.
 */
XSTATUS CompEvent(		char   *leftELUfilePath,
						char   *rightELUfilePath,
						char   *logfilePath,
						XUCHAR *(InvalidEvents[4]));

/*******************************************************************   
 * This function is responsable to compare the events (ticks non
 * included) between two files, one of the files is the reference.
 * The time is not checked. The invalid events are returned in a 
 * pointer to a list of packet numbers.
 *	
 *  INPUT:	ElU             -- path of the ELU to be checked
 *          PacketError     -- number of packets accepted to be the 
 *						       error in the calculus of the Time.
 *			BitRate         -- bit rate of the system.
 *	OUTPUT  InvalidTickEvent-- pointer to the packet number of the 
 *						       invalid events.
 *			TickAv			-- returns the tick rate in ms.
 */
XSTATUS CheckTick(	char   *leftELUfilePath,
							char   *logfilePath,
							XUCHAR PacketError,
							double BitRate,
							XUCHAR *(InvalidTickEvents[4]),
							XULONG TickAv);

/*******************************************************************   
 * This function is responsible to compare the events (ticks non
 * included) between two files, one of the files is the reference.
 * The time is not checked. The invalid events are returned in a 
 * pointer to a list of packet numbers.
 *	
 *  INPUT:	leftfilePath      -- path of the left file.
 *          righttfilePath    -- path of the right file.
 *          logfilePath       -- path of the log file.
 *	OUTPUT  boolean-- true if the files are identic.
 */
XSTATUS BinaryComparing(		char   *leftfilePath,
								char   *rightfilePath,
								char   *logfilePath);

/*---------------------------------------------------------------------------*/
XSTATUS COMPARE_CheckTicksInterval(	char   *target_elu_file_path,
							char   *log_file_path,
							XULONG timer_units_per_second,
							XUSHORT minTimeBetweenRaspEvents,
							XUSHORT maxTimeBetweenRaspEvents,
							XBOOL just_ticks);
/*!<
  \Description: checks if the delta between two events/tick-events is valid
  \Parameters: 
      \- target_elu_file_path :		path to the events file.
      \- log_file_path :			path to the log file.
      \- timer_units_per_second :	get from the user timer units per second (from within RASPLDI_GetCapabilities) for the specific IRD.
      \- minTimeBetweenRaspEvents : minimum time allowed to be between two ticks.
      \- maxTimeBetweenRaspEvents : maximum time allowed to be between two events/ticks
      \- just_ticks :				identifies whether to check max time between any two events
									or only between two ticks.
  \Returns: 
\*---------------------------------------------------------------------------*/

/*---------------------------------------------------------------------------*/
XSTATUS PLUVerification(char   *pluFilePath,
						char   *f2pFilePath,
						char   *logFilePath);
/*!<
  \Description: Verifies that the payload events in the plu file match the f2p stream
  \Parameters: 
      \- pluFilePath : path to the plu file.
      \- f2pFilePath : path to the f2p file.
      \- logFilePath : path to the log file.
  \Returns: 
\*---------------------------------------------------------------------------*/

#endif /*_COMPARE*/