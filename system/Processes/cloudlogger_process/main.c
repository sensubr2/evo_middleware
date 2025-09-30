/*****************************************************************************
*  Copyright(c) 2023  : Synamedia Limited
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in Synamedia Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : Processes
*  Task/Module Name    : cloud logger
*  File Name           : main.c
*  Author              : vnagamai
*  Originated          : 24-Jun-2023
*
*  Description         : Pushing logs to AWS S3 bucket
*
******************************************************************************/
#include "CloudLogger.h"

int main(int argc, char* argv[])
{
    return CloudLogger_Init();
}
