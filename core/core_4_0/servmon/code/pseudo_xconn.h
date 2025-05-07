/*****************************************************************************
*  Copyright (c) 2014  : Cisco
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  XTV
*  Task/Module Name    :  Service Monitor (Core) (Servmon)
*  File Name           :  pseudo_xconn.h
*  Author              :  Madhusudhan N
*  Originated          :
*
*  Description         :  Structures, prototypes, etc, related to Pseudo Xconnection.
******************************************************************************/
#ifndef PSEUDO_XCONN
#define PSEUDO_XCONN

STATUS ActionCreatePseudoXconn(void *payload);
STATUS ActionRunPseudoXConn(void *payload);
STATUS ActionPseudoXconnCaRun(XCONNECTION xconnection);

#endif
