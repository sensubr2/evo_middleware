/***************************************************************************
 *     Copyright (c) 2003-2009, Broadcom Corporation
 *     All Rights Reserved
 *     Confidential Property of Broadcom Corporation
 *
 *  THIS SOFTWARE MAY ONLY BE USED SUBJECT TO AN EXECUTED SOFTWARE LICENSE
 *  AGREEMENT  BETWEEN THE USER AND BROADCOM.  YOU HAVE NO RIGHT TO USE OR
 *  EXPLOIT THIS MATERIAL EXCEPT SUBJECT TO THE TERMS OF SUCH AN AGREEMENT.
 *
 * $brcm_Workfile: bsvp_hdi_util.c $
 * $brcm_Revision: M3_NDS_HDI4/2 $
 * $brcm_Date: 6/16/09 7:39a $
 *
 * Module Description: 			                    
 *
 * Revision History:
 *
 * $brcm_Log: /HDI/Hdi_4/test/simple_av/svptest/misc/bsvp_hdi_util.c $
 * 
 * M3_NDS_HDI4/2   6/16/09 7:39a agadre
 * CSP237016: Update server side components to match version M.
 * 
 * M3_NDS_HDI4/1   4/10/09 8:51a agadre
 * CSP208604: Added first version of misc. files for SVP testing.
 * 
 * yonglu_97454_NDS_HDI4/2   12/18/07 9:38a yonglu
 * CSP142245: clean up compiling warnings
 * 
 * yonglu_97454_NDS_HDI4/1   12/7/07 8:25p yonglu
 * CSP142245:
 * 
 *
 ***************************************************************************/
#include <stdio.h>  
#include <stdlib.h>  
#include <string.h>      /* for memset */

#include "bsvp_hdi_util.h"
#include "bsvp_hdi_io.h"
#include "nskhal.h"
#include "nskldi.h"

extern unsigned short Wrapper_ExecuteCmd (unsigned long instance, NSK_CMD_BLOCK *nsk_cmd);

unsigned char SignedHCertificate[256];
unsigned char SignedICertificate[256];
unsigned char SignedCCertificate[256];
unsigned char TmpBuffer[256];
unsigned char OverBuffer2[356];

NSK_INFO_REGS NSKstat;

BDBG_MODULE(BSVP);

/*#define BDBG_MSG(x) printf x*/

/************************************************************ 
Function Name: BSVP_ReadInfoNSKTest
Description:
Parameters:
Returns:
Note:
***********************************************************/    
unsigned short BSVP_ReadInfoNSKTest(
    unsigned short expcStat, 
    int * testNum, 
    unsigned long instance, 
    unsigned char info_type, 
    NSK_INFO_REGS *info_out
    );

/************************************************************ 
Function Name: BSVP_ExecuteCmdTest
Description:
Parameters:
Returns:
Note:
***********************************************************/    
unsigned short BSVP_ExecuteCmdTest(
    unsigned short expcStat, 
    int * testNum,
    unsigned long instance, 
    unsigned long command,
    unsigned long control, 
    unsigned char *data,
    int direction, 
    int data_length
    );

/************************************************************ 
Function Name: BSVP_SignedCertificate
Description:
Parameters:
Returns:
Note:
***********************************************************/    
void BSVP_SignedCertificate(
    void
    );

/************************************************************ 
Function Name: BSVP_InitPipeCmds
Description:
Parameters:
Returns:
Note:
***********************************************************/    
unsigned short BSVP_InitPipeCmds(
    NSK_CMD_BLOCK* nsk_cmd
    );

/************************************************************ 
Function Name: BSVP_AddCmdToPipe
Description:
Parameters:
Returns:
Note:
***********************************************************/    
unsigned short BSVP_AddCmdToPipe(
    int cmds_counter ,
    unsigned long Command ,
    unsigned long Control ,
    unsigned char *Data ,
    int Direction , 
    int DataLength,
    NSK_CMD_BLOCK* nsk_cmd
    );

/************************************************************ 
Function Name: BSVP_ResetPipeCmds
Description:
Parameters:
Returns:
Note:
***********************************************************/    
unsigned short BSVP_ResetPipeCmds(
    NSK_CMD_BLOCK* cmdBlock
    );

/************************************************************ 
Function Name: BSVP_ExecutePLCmd
Description:
Parameters:
Returns:
Note:
***********************************************************/    
unsigned short BSVP_ExecutePLCmd(
    int Instance, 
    NSK_CMD_BLOCK* cmdBlock, 
    int * num_of_stages
    );

/************************************************************ 
Function Name: BSVP_PipelineCmdsTest
Description:
Parameters:
Returns:
Note:
***********************************************************/    
unsigned int BSVP_PipelineCmdsTest(
    unsigned short expcStat, 
    int * testNum,
    unsigned long instance, 
    NSK_CMD_BLOCK* cmdBlock,
    int expc_num_of_stages ,
    int num_of_stages
    );

/************************************************************ 
Function Name: BSVP_CleanIO
Description:
Parameters:
Returns:
Note:
***********************************************************/    
void BSVP_CleanIO(
    void
    );

unsigned short BSVP_ReadInfoNSKTest(
    unsigned short expcStat, 
    int * testNum, 
    unsigned long instance, 
    unsigned char info_type, 
    NSK_INFO_REGS *info_out
    )
{
    unsigned short svp_status;
    unsigned long err[2];
    unsigned long warning;
    unsigned long ctrl;
    unsigned long status[7];
    int stat = 0;
    int sstat = 0;
    int i = 0;

    BDBG_MSG(("\nSVPHDI_ReadInfoNSK, test %d ", *testNum));

    svp_status = SVPHDI_ReadInfoNSK(instance,info_type,info_out);

    HDIHAL_ReadNSKReg(0,BCMD_NSK_ERROR1_REG_COMMAND_REG,2,err);
    HDIHAL_ReadNSKReg(0,BCMD_NSK_WARNING_REG_CLEAR_WARNING_REG,1,&warning);
    HDIHAL_ReadNSKReg(0,BCMD_NSK_CONTROL_REG_CONTROL_REG,1,&ctrl);
    HDIHAL_ReadNSKReg(0,BCMD_NSK_STATUS_REG_RESERVED_REG,7,status);
    
    if (svp_status != expcStat)
    {
        BDBG_MSG(("\n\tFailed - wrong returned status: 0x%4x", svp_status));
        stat = 1;
    }
    
    if(svp_status == NSK_STATUS_OK)
    {
        if((info_type == NSK_ERR_FLAG) && ((info_out->err[0] != err[0]) || (info_out->err[1] != err[1])) ) /*error in error register*/
        {
            BDBG_MSG(("\n\tfailure in error register, reg is: %x %x instead of %x %x",
            err[0],err[1],info_out->err[0],info_out->err[1]));
            stat = 1;
        }
        if((info_type == NSK_WARNING_FLAG) && (info_out->warning != warning)  ) /*error in warning register*/
        {
            BDBG_MSG(("\n\tfailure in warning register, reg is: %x instead of %x",
            warning,info_out->warning));
            stat = 1;
        }
        if((info_type == NSK_CTRL_FLAG) && ( info_out->ctrl_out != ctrl) ) /*error in control register*/
        {
            BDBG_MSG(("\n\tfailure in control register, reg is: %x instead of %x",
            ctrl,info_out->ctrl_out));
            stat = 1;
        }
        if(info_type == NSK_STATUS_FLAG) /*error in status register*/
        {
            for (i=0; i<8 ; i++)
            {
                if ( info_out->status[i] != status[i])
                    sstat = i;
            }
            if(sstat)
            {
                BDBG_MSG(("\n\tfailure in status register, reg %d is: %x instead of %x",
                sstat,status[sstat], info_out->status[sstat]));
                stat = 1;
            }
        }
    }
    
    if(!stat)
        BDBG_MSG(("success - Return with status 0x%x",svp_status));

    (*testNum)++;
    return 0;
}

unsigned short BSVP_ExecuteCmdTest(
    unsigned short expcStat, 
    int * testNum,
    unsigned long instance, 
    unsigned long command,
    unsigned long control, 
    unsigned char *data,
    int direction, 
    int data_length
    )
{
    NSK_CMD_BLOCK nsk_cmd;
    unsigned short svp_status;
    int stat = 0;

    BDBG_MSG(("\nSVPHDI_ExecuteCmd, test %d ", *testNum));

    nsk_cmd.command = command;
    nsk_cmd.control = control;
    nsk_cmd.data = data;
    nsk_cmd.data_length = data_length;
    nsk_cmd.direction =direction;

    svp_status = Wrapper_ExecuteCmd(instance, &nsk_cmd);

    SVPHDI_ReadInfoNSK(0,NSK_ERR_FLAG,&NSKstat);
    if (svp_status != expcStat)
    {
        BDBG_MSG(("\n\tFailed - wrong returned status: 0x%4x", 
        svp_status));
        stat = 1;
    }
    if ((unsigned long) NSKstat.err[0] & NSK_GENERAL_ERROR)
    {
        if (svp_status == NSK_STATUS_OK)
        {
            BDBG_MSG(("\n\tFailed - Result mismatch! \n\t\tLLD return SVP_STATUS_OK but general error is on in the ICAM register!!!"));
            BDBG_MSG(("\n\tError register: %x%x", 
            NSKstat.err[0],
            NSKstat.err[1]));
            stat = 1;
        }
        else if (expcStat == NSK_STATUS_OK)
        {
            if(svp_status == NSK_STATUS_FAILED)
            BDBG_MSG(("\n\tError register: %x%x", 
            NSKstat.err[0],
            NSKstat.err[1]));
            stat = 1;
        }
    }
    if(!stat)
        BDBG_MSG(("success - Return with status 0x%x",svp_status));

    (*testNum)++;

    return NSK_STATUS_OK;
}

void BSVP_SignedCertificate(
    void
    )
{
    NSK_CMD_BLOCK nsk_cmd;
    static unsigned char Ccertificate[256] =
    {
        0x61, 0x5a, 0x29, 0x57,
        0xde, 0x8a, 0x86, 0xe7,
        0x83, 0x8e, 0x08, 0x75,
        0x09, 0xd8, 0xca, 0x1d,
        0x43, 0xd1, 0x59, 0x83,
        0xe4, 0xf8, 0x7e, 0xbb,
        0x7c, 0x11, 0xe0, 0x3e,
        0xba, 0x8b, 0x08, 0xf5,
        0x47, 0x3c, 0x33, 0x40,
        0x3c, 0xb4, 0x73, 0x9c,
        0xc6, 0xe4, 0xdd, 0xfc,
        0xca, 0x4d, 0x8a, 0xe2,
        0xfc, 0x04, 0xcd, 0x20,
        0x12, 0x6c, 0xac, 0xba,
        0xf3, 0x8d, 0xa9, 0xe1,
        0x44, 0x3e, 0x4c, 0x23,
        0x0f, 0xd1, 0xe7, 0x0f,
        0xce, 0x22, 0xf7, 0x01,
        0xab, 0xee, 0xf0, 0x05,
        0x1f, 0x7b, 0x69, 0x7b,
        0xd3, 0x78, 0xa6, 0x8a,
        0x11, 0x3c, 0xae, 0x32,
        0x45, 0x8a, 0x53, 0x1c,
        0xc4, 0x74, 0xc4, 0x83,
        0x55, 0x04, 0xb1, 0x26,
        0xf8, 0x0e, 0xe4, 0xa6,
        0x5e, 0xe7, 0xc5, 0x8e,
        0x12, 0x84, 0x38, 0x72,
        0xe0, 0xa2, 0x9c, 0x3e,
        0x6c, 0x77, 0x4e, 0x1b,
        0xf3, 0x08, 0x94, 0x50,
        0x7c, 0xde, 0x55, 0xb0,
        0x15, 0x78, 0x71, 0x58,
        0xb7, 0x37, 0xf2, 0x7b,
        0x89, 0x85, 0x30, 0x80,
        0xcb, 0x9e, 0xc2, 0xac,
        0x23, 0x88, 0x50, 0x17,
        0xc5, 0xfa, 0x29, 0x55,
        0x71, 0xac, 0x43, 0x30,
        0x94, 0x29, 0x81, 0x05,
        0x21, 0x8d, 0x2c, 0xd1,
        0x2c, 0x49, 0xea, 0x95,
        0x79, 0x2b, 0x63, 0x9c,
        0x42, 0xe1, 0x17, 0xb7,
        0x51, 0x52, 0x4b, 0x03,
        0x6b, 0x4c, 0x15, 0x50,
        0x78, 0x2e, 0x92, 0x04,
        0xfb, 0xec, 0x0a, 0x65,
        0xd2, 0x7d, 0x4b, 0x16,
        0x77, 0x10, 0x27, 0xa4,
        0x22, 0x17, 0xfc, 0x0f,
        0x2f, 0xd2, 0xd7, 0xb5,
        0x5e, 0x50, 0x8a, 0xc5,
        0x84, 0xac, 0xc7, 0xcd,
        0x52, 0xaf, 0x36, 0xfa,
        0x12, 0xbe, 0x50, 0x34,
        0x9a, 0xf7, 0x15, 0x12,
        0x4f, 0xcb, 0xeb, 0x65,
        0x9a, 0x8f, 0x64, 0x8d,
        0xd2, 0xda, 0x4a, 0x02,
        0x61, 0x5c, 0x30, 0xb0,
        0x52, 0x34, 0xb6, 0xda,
        0x3f, 0x1d, 0xbd, 0x37,
        0x28, 0x77, 0xfb, 0xd1
    };

    /* Set Command Id. */                
    nsk_cmd.command = IMPORT_CERTIFICATE;
    nsk_cmd.control = 0x00004000;
    nsk_cmd.data = SignedHCertificate;
    nsk_cmd.data_length = 256;
    nsk_cmd.direction = NSK_WRITE_CMD;

    if (Wrapper_ExecuteCmd(0, &nsk_cmd))
    {
        SVPHDI_ReadInfoNSK(0,NSK_ERR_FLAG,&NSKstat);
        BDBG_MSG(("\nIMPORT_CERTIFICATE for signed certificate failed with error 0x%X 0x%X- exiting", NSKstat.err[0], NSKstat.err[1]));
        return;
    }
    else
        BDBG_MSG(("\nIMPORT_CERTIFICATE for signed certificate succeed"));

    HDIHAL_DumpFlags();

    /* Set Command Id. */                
    nsk_cmd.command = INPUT_ASYMMETRIC_CERTIFICATE;
    nsk_cmd.control = 0x00000010;
    nsk_cmd.data = Ccertificate;
    nsk_cmd.data_length = 256;
    nsk_cmd.direction = NSK_WRITE_CMD;
    if (Wrapper_ExecuteCmd(0, &nsk_cmd))
    {
        SVPHDI_ReadInfoNSK(0,NSK_ERR_FLAG,&NSKstat);
        BDBG_MSG(("\nINPUT_ASYMMETRIC_CERTIFICATE for signed certificate failed with error 0x%X 0x%X- exiting", NSKstat.err[0], NSKstat.err[1]));
        return;
    }
    else
        BDBG_MSG(("\nINPUT_ASYMMETRIC_CERTIFICATE for signed certificate succeed"));

    HDIHAL_DumpFlags();

    /* Set Command Id. */                
    nsk_cmd.command = EXPORT_CERTIFICATE;
    nsk_cmd.control = 0;
    nsk_cmd.data = SignedCCertificate;
    nsk_cmd.data_length = 256;
    nsk_cmd.direction = NSK_READ_CMD;
    if (Wrapper_ExecuteCmd(0, &nsk_cmd))
    {
        SVPHDI_ReadInfoNSK(0,NSK_ERR_FLAG,&NSKstat);
        BDBG_MSG(("\nEXPORT_CERTIFICATE for signed certificate failed with error 0x%X 0x%X- exiting", NSKstat.err[0], NSKstat.err[1]));
        return;
    }
    else
        BDBG_MSG(("\nEXPORT_CERTIFICATE for signed certificate succeed"));

    HDIHAL_DumpFlags();

    return;

}

unsigned short BSVP_InitPipeCmds(
    NSK_CMD_BLOCK* nsk_cmd
    )
{
    unsigned short i;
    for (i = 0; i < NSK_MAX_PIPELINE_CMDS; i++)
    {
        nsk_cmd[i].command = 0;
        nsk_cmd[i].control = 0;
        nsk_cmd[i].data = NULL;
        nsk_cmd[i].direction = 0;
        nsk_cmd[i].data_length = 0 ;
    }
    return 0;
}

unsigned short BSVP_AddCmdToPipe(
    int cmds_counter ,
    unsigned long Command ,
    unsigned long Control ,
    unsigned char *Data ,
    int Direction , 
    int DataLength,
    NSK_CMD_BLOCK* nsk_cmd
    )
{
    unsigned char * tData = NULL;

    if((Data) && (Direction == NSK_WRITE_CMD))
    {
        if( (tData = (unsigned char*) malloc(DataLength)) == NULL)
        return -1;
        memcpy(tData,Data,DataLength);
    }
    else
        tData = Data;

    nsk_cmd[cmds_counter].command = Command;
    nsk_cmd[cmds_counter].control = Control;
    nsk_cmd[cmds_counter].data = tData;
    nsk_cmd[cmds_counter].direction = Direction;
    nsk_cmd[cmds_counter].data_length = DataLength;

    return 0;
}

unsigned short BSVP_ResetPipeCmds(
    NSK_CMD_BLOCK* cmdBlock
    )
{
    unsigned short i;
    for (i = 0; i < NSK_MAX_PIPELINE_CMDS; i++)
    {
        cmdBlock[i].command = 0;
        cmdBlock[i].control = 0;
        if ((cmdBlock[i].data) && (cmdBlock[i].direction == NSK_WRITE_CMD))
        {
            free(cmdBlock[i].data);
        }
        cmdBlock[i].data = NULL;
        cmdBlock[i].direction = 0;
        cmdBlock[i].data_length = 0 ;
    }
    return 0;
}

unsigned short BSVP_ExecutePLCmd(
    int Instance, 
    NSK_CMD_BLOCK* cmdBlock, 
    int * num_of_stages
    )
{
    NSK_CMD_BLOCK* commands;
    unsigned short stat;
    int i;

    /*allocate memory for commands block*/
    if ((commands = (NSK_CMD_BLOCK*)malloc(sizeof(NSK_CMD_BLOCK)*(*num_of_stages))) == NULL)
    {
        BDBG_MSG(("failed memory allocation"));
        return 1;
    }

    for (i = 0; i < *num_of_stages; i++)
    {
        commands[i].command = cmdBlock[i].command;
        commands[i].control = cmdBlock[i].control;
        commands[i].data = cmdBlock[i].data;
        commands[i].data_length = cmdBlock[i].data_length;
        commands[i].direction = cmdBlock[i].direction;
    }

    /* call PipeLineCmds*/
    stat = SVPHDI_PipelineCmds(Instance, commands, num_of_stages);
    /* free allocations*/
    free(commands);

    /* init counter & struct*/
    BSVP_ResetPipeCmds(cmdBlock);

    return stat;
}

unsigned int BSVP_PipelineCmdsTest(
    unsigned short expcStat, 
    int * testNum,
    unsigned long instance, 
    NSK_CMD_BLOCK* cmdBlock,
    int expc_num_of_stages ,
    int num_of_stages
    )
{
    unsigned short svp_status;
    int stat = 0;

    BDBG_MSG(("\nSVPHDI_PipelineCmds, test %d ", *testNum));

    svp_status = BSVP_ExecutePLCmd(instance, cmdBlock, &num_of_stages);

    SVPHDI_ReadInfoNSK(0,NSK_ERR_FLAG,&NSKstat);
    /*check return status*/
    if (svp_status != expcStat)
    {
        BDBG_MSG(("\n\tFailed - wrong returned status: 0x%4x", svp_status));
        stat = 1;
    }
    if ((unsigned long) NSKstat.err[0] & NSK_GENERAL_ERROR)
    {
        if (svp_status == NSK_STATUS_OK)		/*there is an error but drivers return OK*/
        {
            BDBG_MSG(("\n\tFailed - Result mismatch! \n\t\tLLD return SVP_STATUS_OK but general error is on in the ICAM register!!!"));
            BDBG_MSG(("\n\tError register: %x%x",NSKstat.err[0],NSKstat.err[1]));
            stat = 1;
        }
        else if (expcStat == NSK_STATUS_OK)		/*there is an error and the drivers return if but we expect OK*/
        {
            if(svp_status == NSK_STATUS_FAILED)
            BDBG_MSG(("\n\tError register: 0x%x 0x%x", NSKstat.err[0],NSKstat.err[1]));
            stat = 1;
        }
    }
    else if (svp_status == NSK_STATUS_FAILED)		/*there is no error but the drivers return FAILED*/
    {
        BDBG_MSG(("\n\tFailed - Result mismatch! \n\t\tLLD return SVP_STATUS_FAILED but general error is off in the ICAM register!!!"));
        stat = 1;
    }
    /*check number of actual executed commands*/
    if (expc_num_of_stages != num_of_stages)
    {
        BDBG_MSG(("\n\tFailed - wrong returned num_of_stages: %d", num_of_stages));
        stat = 1;
    }
    if(!stat)
        BDBG_MSG(("success - Return with status 0x%x and num_of_stages %d",svp_status,num_of_stages));

    (*testNum)++;

    return 0;	
}

void BSVP_CleanIO(
    void
    )
{
    static unsigned char temp[MAX_SIZE];
    memset(temp,0,MAX_SIZE);
    HDIHAL_WriteNSKData(0, BCMD_NSK_IO_REG_IO_REG, MAX_SIZE, temp);
    
    return;
}

void BSVP_HarmInit(
    void
    )
{
    NSK_CMD_BLOCK nsk_cmd;


    unsigned char aRootV[4] = 
    {
        0x00, 0x30, 0x1f, 0x5e
    };
    unsigned char HeadendV[4] = 
    {
        0x00, 0x27, 0xa0, 0xcc
    };


    HDIHAL_DumpFlags();        

    /* Set Command Id. */                
    nsk_cmd.command = WRITE_HW_SIGNATURE;
    nsk_cmd.control = 0;
    nsk_cmd.data = HwCBCMAC__1;
    nsk_cmd.data_length = 16;
    nsk_cmd.direction = NSK_WRITE_CMD;
    Wrapper_ExecuteCmd(0, &nsk_cmd);

    HDIHAL_DumpFlags();

    /* Set Command Id. */                
    nsk_cmd.command = INPUT_HW_SIGNATURE;
    nsk_cmd.control = 0;
    nsk_cmd.data = HwSignature__1;
    nsk_cmd.data_length = 256;
    nsk_cmd.direction = NSK_WRITE_CMD;
    Wrapper_ExecuteCmd(0, &nsk_cmd);

    HDIHAL_DumpFlags();

    /* Set Command Id. */                
    nsk_cmd.command = INPUT_CONFIGURATION;
    nsk_cmd.control = 0;
    nsk_cmd.data = ConfigData__1;
    nsk_cmd.data_length = 256;
    nsk_cmd.direction = NSK_WRITE_CMD;
    Wrapper_ExecuteCmd(0, &nsk_cmd);

    HDIHAL_DumpFlags();

    /* Set Command Id. */                
    nsk_cmd.command = WRITE_HW_SIGNATURE;
    nsk_cmd.control = 0;
    nsk_cmd.data = HwCBCMAC__2;
    nsk_cmd.data_length = 16;
    nsk_cmd.direction = NSK_WRITE_CMD;
    Wrapper_ExecuteCmd(0, &nsk_cmd);

    HDIHAL_DumpFlags();

    /* Set Command Id. */                
    nsk_cmd.command = WRITE_V;
    nsk_cmd.control = 0;
    nsk_cmd.data = NdsV;
    nsk_cmd.data_length = 4;
    nsk_cmd.direction = NSK_WRITE_CMD;
    Wrapper_ExecuteCmd(0, &nsk_cmd);

    HDIHAL_DumpFlags();

    /* Set Command Id. */                
    nsk_cmd.command = INPUT_HW_SIGNATURE;
    nsk_cmd.control = 0;
    nsk_cmd.data = HwSignature__2;
    nsk_cmd.data_length = 256;
    nsk_cmd.direction = NSK_WRITE_CMD;
    Wrapper_ExecuteCmd(0, &nsk_cmd);

    HDIHAL_DumpFlags();

    /* Set Command Id. */                
    nsk_cmd.command = START_VERIFICATION_CHAIN;
    nsk_cmd.control = 0x20;
    nsk_cmd.data = RootModulus;
    nsk_cmd.data_length = 256;
    nsk_cmd.direction = NSK_WRITE_CMD;
    Wrapper_ExecuteCmd(0, &nsk_cmd);

    HDIHAL_DumpFlags();

    /* Set Command Id. */                
    nsk_cmd.command = WRITE_SVP_MODE;
    nsk_cmd.control = 0x0;
    nsk_cmd.data = NULL;
    nsk_cmd.data_length = 0;
    nsk_cmd.direction = NSK_NODATA_CMD;
    Wrapper_ExecuteCmd(0, &nsk_cmd);

    HDIHAL_DumpFlags();

    /* Set Command Id. */                
    nsk_cmd.command = WRITE_V;
    nsk_cmd.control = 0x0;
    nsk_cmd.data = aRootV;
    nsk_cmd.data_length = 4;
    nsk_cmd.direction = NSK_WRITE_CMD;
    Wrapper_ExecuteCmd(0, &nsk_cmd);

    HDIHAL_DumpFlags();

    /* Set Command Id. */                
    nsk_cmd.command = INPUT_ASYMMETRIC_CERTIFICATE;
    nsk_cmd.control = 0x10;
    nsk_cmd.data = Certificate__1;
    nsk_cmd.data_length = 256;
    nsk_cmd.direction = NSK_WRITE_CMD;
    Wrapper_ExecuteCmd(0, &nsk_cmd);

    HDIHAL_DumpFlags();

    /* Set Command Id. */                
    nsk_cmd.command = EXPORT_CERTIFICATE;
    nsk_cmd.control = 0x0;
    nsk_cmd.data = SignedHCertificate;
    nsk_cmd.data_length = 256;
    nsk_cmd.direction = NSK_READ_CMD;
    Wrapper_ExecuteCmd(0, &nsk_cmd);

    HDIHAL_DumpFlags();                    

    /* Set Command Id. */                
    nsk_cmd.command = WRITE_V;
    nsk_cmd.control = 0x0;
    nsk_cmd.data = HeadendV;
    nsk_cmd.data_length = 4;
    nsk_cmd.direction = NSK_WRITE_CMD;
    Wrapper_ExecuteCmd(0, &nsk_cmd);

    HDIHAL_DumpFlags();

    /* Set Command Id. */                
    nsk_cmd.command = INPUT_ASYMMETRIC_CERTIFICATE;
    nsk_cmd.control = 0x10;
    nsk_cmd.data = Certificate__2;
    nsk_cmd.data_length = 256;
    nsk_cmd.direction = NSK_WRITE_CMD;
    Wrapper_ExecuteCmd(0, &nsk_cmd);

    HDIHAL_DumpFlags();

    /* Set Command Id. */                
    nsk_cmd.command = EXPORT_CERTIFICATE;
    nsk_cmd.control = 0x0;
    nsk_cmd.data = SignedICertificate;
    nsk_cmd.data_length = 256;
    nsk_cmd.direction = NSK_READ_CMD;
    Wrapper_ExecuteCmd(0, &nsk_cmd);

    HDIHAL_DumpFlags();                    

    /* Set Command Id. */                
    nsk_cmd.command = VERIFY_SELF_CERTIFICATE;
    nsk_cmd.control = 0x0;
    nsk_cmd.data = NULL;
    nsk_cmd.data_length = 0;
    nsk_cmd.direction = NSK_NODATA_CMD;
    Wrapper_ExecuteCmd(0, &nsk_cmd);

    HDIHAL_DumpFlags();

    /* Set Command Id. */                
    nsk_cmd.command = WRITE_PRIVATE_KEY_SIGNATURE;
    nsk_cmd.control = 0x0;
    nsk_cmd.data = PkCBCMAC__1;
    nsk_cmd.data_length = 16;
    nsk_cmd.direction = NSK_WRITE_CMD;
    Wrapper_ExecuteCmd(0, &nsk_cmd);

    HDIHAL_DumpFlags();

    /* Set Command Id. */                
    nsk_cmd.command = INPUT_PRIVATE_KEY;
    nsk_cmd.control = 0x0;
    nsk_cmd.data = PrivateKey__1;
    nsk_cmd.data_length = 128;
    nsk_cmd.direction = NSK_WRITE_CMD;
    Wrapper_ExecuteCmd(0, &nsk_cmd);

    HDIHAL_DumpFlags();

    return;
}

void BSVP_HarmTest1(void)
{
    NSK_CMD_BLOCK nsk_cmd;
    unsigned long  controlBlock;
    unsigned char buffer[8];
//    NSK_CMD_BLOCK command;
    int testNum = 1;


    unsigned char DeviceID__2[8] = 
    {
        0x22, 0x23, 0x33, 0x22,
        0x23, 0x33, 0x22, 0x23
    };

    BDBG_MSG(("\nTest 1 - Wrapper_ExecuteCmd"));

    BSVP_SignedCertificate();

    controlBlock = 0x00000700;

    /*test 1: good*/
    BSVP_ExecuteCmdTest(NSK_STATUS_OK, &testNum, 0, WRITE_ID, controlBlock , DeviceID__2, NSK_WRITE_CMD, 8);
    /*test 2:  bad instance*/
    BSVP_ExecuteCmdTest(NSK_INVALID_INSTANCE, &testNum, 1, WRITE_ID, controlBlock , DeviceID__2, NSK_WRITE_CMD, 8);
    /*test 6: Null data*/
    BSVP_ExecuteCmdTest(NSK_STATUS_ERROR, &testNum, 0, WRITE_ID, controlBlock , NULL, NSK_WRITE_CMD, 8);
    /*test 11: Data_length smaller then expected*/
    BSVP_ExecuteCmdTest(NSK_STATUS_OK, &testNum, 0, WRITE_ID, controlBlock , DeviceID__2, NSK_WRITE_CMD, 7);
    /*test 12: Data_length = 0*/
    BSVP_ExecuteCmdTest(NSK_STATUS_ERROR, &testNum, 0, WRITE_ID, controlBlock , DeviceID__2, NSK_WRITE_CMD, 0);
    /*test 13: Max data_length*/
    BSVP_ExecuteCmdTest(NSK_STATUS_OK, &testNum, 0, IMPORT_CERTIFICATE, 0x00004000 , SignedCCertificate, NSK_WRITE_CMD, MAX_SIZE);
    memset(TmpBuffer,0,MAX_SIZE);
    /*test 14: Wrong Data_length*/
    memcpy(TmpBuffer,DeviceID__2,sizeof(DeviceID__2)); 	
    BSVP_ExecuteCmdTest(NSK_STATUS_OK, &testNum, 0, WRITE_ID, controlBlock , TmpBuffer, NSK_WRITE_CMD, MAX_SIZE);
    /*test 15: Data_length exceeded*/
    memcpy(OverBuffer2,DeviceID__2,sizeof(DeviceID__2)); 
    BSVP_ExecuteCmdTest(NSK_INVALID_LENGTH_REQUEST, &testNum, 0, WRITE_ID, controlBlock , OverBuffer2, NSK_WRITE_CMD, MAX_SIZE+21);

    controlBlock = 0x00000000;

    /*test 16: good*/
    BSVP_ExecuteCmdTest(NSK_STATUS_OK, &testNum, 0, READ_DEVICE_ID, controlBlock , (unsigned char *)buffer,NSK_READ_CMD, 8);
    /*test 17:  bad instance*/
    BSVP_ExecuteCmdTest(NSK_INVALID_INSTANCE, &testNum, 1, READ_DEVICE_ID, controlBlock , (unsigned char *)buffer,NSK_READ_CMD, 8);
    /*test 21: Null data_in*/
    BSVP_ExecuteCmdTest(NSK_STATUS_ERROR, &testNum, 0, READ_DEVICE_ID, controlBlock , NULL, NSK_READ_CMD, 8);
    /*test 25: Data_length smaller then expected*/
    BSVP_ExecuteCmdTest(NSK_STATUS_OK, &testNum, 0, READ_DEVICE_ID, controlBlock , (unsigned char *)buffer, NSK_READ_CMD, 7);
    /*test 26: Data_length = 0*/
    BSVP_ExecuteCmdTest(NSK_STATUS_ERROR, &testNum, 0, READ_DEVICE_ID, controlBlock , (unsigned char *)buffer, NSK_READ_CMD, 0);
    /*test 27: Max data_length
    pre-action: Import certificate into the IO register in order to read it*/
    nsk_cmd.command = IMPORT_CERTIFICATE;
    nsk_cmd.control = 0x00004000;
    nsk_cmd.data_length = 256;
    nsk_cmd.data = SignedCCertificate;
    nsk_cmd.direction = NSK_WRITE_CMD;
    if(Wrapper_ExecuteCmd(0,&nsk_cmd))
    {
        BDBG_MSG(("\n\tPre-action: IMPORT_CERTIFICATE failed"));
        return;
    }

    BSVP_ExecuteCmdTest(NSK_STATUS_OK, &testNum, 0, EXPORT_CERTIFICATE, 0 , TmpBuffer, NSK_READ_CMD, MAX_SIZE);
    memset(TmpBuffer,0,MAX_SIZE);

    /*test 28: Wrong Data_length*/
    BSVP_ExecuteCmdTest(NSK_STATUS_OK, &testNum, 0, READ_DEVICE_ID, controlBlock , TmpBuffer, NSK_READ_CMD, MAX_SIZE);
    /*test 29: Data_length exceeded*/
    BSVP_ExecuteCmdTest(NSK_INVALID_LENGTH_REQUEST, &testNum, 0, READ_DEVICE_ID, controlBlock , OverBuffer2, NSK_READ_CMD, MAX_SIZE+45);

    /*pre-condition to this section: insert a certificate in to InOut register*/
    nsk_cmd.command = IMPORT_CERTIFICATE;
    nsk_cmd.control = 0x00004000;
    nsk_cmd.data_length = 256;
    nsk_cmd.data = SignedICertificate;
    nsk_cmd.direction = NSK_WRITE_CMD;
    if(Wrapper_ExecuteCmd(0,&nsk_cmd))
    {
        BDBG_MSG(("Pre-action: IMPORT_CERTIFICATE failed"));
        return;
    }
    /*test 43: good*/
    BSVP_ExecuteCmdTest(NSK_STATUS_OK, &testNum, 0, VERIFY_SELF_CERTIFICATE, controlBlock , NULL, NSK_NODATA_CMD, 0);
    /*insert bad certificate*/
    nsk_cmd.command = IMPORT_CERTIFICATE;
    nsk_cmd.control = 0x00004000;
    nsk_cmd.data_length =256;
    nsk_cmd.data = SignedHCertificate;
    nsk_cmd.direction = NSK_WRITE_CMD;
    Wrapper_ExecuteCmd(0,&nsk_cmd);
    /*test 44: Bad data in IO register*/
    BSVP_ExecuteCmdTest(NSK_STATUS_FAILED, &testNum, 0, VERIFY_SELF_CERTIFICATE, controlBlock , NULL, NSK_NODATA_CMD, 0);
    /*redo the pre-condition for this section: insert a certificate in to InOut register*/
    nsk_cmd.command = IMPORT_CERTIFICATE;
    nsk_cmd.control = 0x00004000;
    nsk_cmd.data_length = 256;
    nsk_cmd.data = SignedICertificate;
    nsk_cmd.direction = NSK_WRITE_CMD;
    if(Wrapper_ExecuteCmd(0,&nsk_cmd))
    {
        BDBG_MSG(("Pre-action: IMPORT_CERTIFICATE failed"));
        return;
    }

    /*test 45: bad instance*/
    BSVP_ExecuteCmdTest(NSK_INVALID_INSTANCE, &testNum, 1, VERIFY_SELF_CERTIFICATE, controlBlock , NULL, NSK_NODATA_CMD, 0);
    /*test 46: Wrong Control*/
    BSVP_ExecuteCmdTest(NSK_STATUS_OK, &testNum, 0, VERIFY_SELF_CERTIFICATE, 0x50000004 , NULL, NSK_NODATA_CMD, 0);
    /*test 48: Empty buffer data*/
    BSVP_ExecuteCmdTest(NSK_STATUS_OK, &testNum, 0, VERIFY_SELF_CERTIFICATE, controlBlock , TmpBuffer, NSK_NODATA_CMD, 0);
    /*test 52: Wrong Data_length*/
    BSVP_ExecuteCmdTest(NSK_STATUS_OK, &testNum, 0, VERIFY_SELF_CERTIFICATE, controlBlock , NULL, NSK_NODATA_CMD, 10);
    /*test 53: Data_length exceeded*/
    BSVP_ExecuteCmdTest(NSK_INVALID_LENGTH_REQUEST, &testNum, 0, VERIFY_SELF_CERTIFICATE, controlBlock , NULL, NSK_NODATA_CMD, MAX_SIZE+51);

    memset(TmpBuffer,0,MAX_SIZE);

    /*test 55: Invalid command 1*/
    BSVP_ExecuteCmdTest(NSK_STATUS_FAILED, &testNum, 0, 0xFE, controlBlock , TmpBuffer, NSK_READ_CMD, 8);
    /*test 56: Invalid command 2*/
    BSVP_ExecuteCmdTest(NSK_STATUS_FAILED, &testNum, 0, 0x4D, controlBlock , TmpBuffer, NSK_RW_CMD, 16);
    /*test 57: Invalid command 1*/
    BSVP_ExecuteCmdTest(NSK_STATUS_FAILED, &testNum, 0, 0xFFFFFFFF, controlBlock , TmpBuffer, NSK_WRITE_CMD, 8);

    return;
}

void BSVP_HarmTest2(void)
{
    NSK_CMD_BLOCK command;
    static NSK_CMD_BLOCK commandBlock[SVP_MAX_PIPELINE_CMDS];
    unsigned long controlBlock = 0x00000700;
    unsigned long CertControlBlock = 0x00004000;		/*a-symmertrice certificate*/
    unsigned long IdControlBlock = 0x00000500;		/*list index = 5*/
//    unsigned char tID[8];
    unsigned char buffer[16], bufferA[2][8];
    static unsigned char IDbuffer[8];
    static unsigned char LKGIbuffer[40];
    unsigned char Domainbuffer[8];
    static unsigned char CertBuffer[4][MAX_SIZE];
    NSK_INFO_REGS NSKstat;
    int testNum = 1;
    int cmd_index = 0;

    unsigned char  ID[8] = 
    {
        0x12,0x34,0x56,0x78,
        0x9a,0xbc,0xde,0xf0
    };

    unsigned char DomainID__1[8] = 
    {
        0x00, 0x00, 0xab, 0xcd, 
        0xef, 0x12, 0x34, 0x56
    };

    static unsigned char Ecertificate[256] = 
    {
        0x38, 0xb0, 0xbc, 0x24,
        0x7a, 0x45, 0xbf, 0xbc,
        0xa0, 0x11, 0x31, 0xc3,
        0x13, 0x03, 0x2d, 0x81,
        0x22, 0xae, 0x25, 0xc9,
        0xe8, 0x55, 0xd4, 0x22,
        0xce, 0x1b, 0x85, 0xbb,
        0x3b, 0x8e, 0x23, 0x48,
        0x45, 0x13, 0x2f, 0xf4,
        0xa5, 0x3f, 0xc8, 0x52,
        0x9d, 0xc2, 0xdf, 0xe3,
        0xee, 0xb6, 0x2c, 0xfb,
        0x8c, 0xda, 0x3e, 0x9a,
        0x9d, 0xb5, 0xb8, 0x5e,
        0xe4, 0x0b, 0xde, 0x40,
        0x6d, 0x11, 0xed, 0x32,
        0x0f, 0xfe, 0x90, 0x7f,
        0xbb, 0x39, 0x21, 0x21,
        0x6a, 0xec, 0x4e, 0xe7,
        0x4a, 0x4d, 0x87, 0x49,
        0x16, 0x98, 0x99, 0x29,
        0x64, 0xdd, 0xdc, 0x78,
        0xba, 0x98, 0xe3, 0x3e,
        0xb6, 0x45, 0xfc, 0x82,
        0xfc, 0x86, 0xfb, 0xda,
        0xd7, 0x01, 0xb8, 0x13,
        0xdd, 0x6e, 0xb5, 0xd3,
        0x8e, 0x47, 0x38, 0xd4,
        0x32, 0xed, 0xec, 0x45,
        0x0a, 0xd4, 0x44, 0x3e,
        0x39, 0x3a, 0x42, 0x83,
        0x19, 0x9c, 0xea, 0x2a,
        0x27, 0x09, 0xb5, 0x30,
        0x14, 0x5f, 0x78, 0x9e,
        0x90, 0x67, 0x71, 0x73,
        0x4e, 0xf3, 0x7f, 0x21,
        0xcc, 0x30, 0x91, 0x8d,
        0xc8, 0x96, 0xdb, 0xb3,
        0x05, 0xd0, 0xb6, 0x2a,
        0x0e, 0xec, 0xa0, 0xbb,
        0x75, 0xbc, 0xd0, 0xd1,
        0x1a, 0xec, 0x9a, 0xaa,
        0xce, 0x62, 0x09, 0x42,
        0x61, 0x95, 0xea, 0x51,
        0x8f, 0x1f, 0x7d, 0x12,
        0x24, 0x61, 0x11, 0xf9,
        0x39, 0x14, 0x81, 0x19,
        0x77, 0xab, 0xdd, 0x78,
        0xf9, 0xb3, 0xe1, 0x53,
        0x12, 0x11, 0x9b, 0x12,
        0x5c, 0xed, 0x6e, 0xb1,
        0xf6, 0x0d, 0x51, 0xe6,
        0x3a, 0xb9, 0x3f, 0xab,
        0xb1, 0x1b, 0x96, 0xd3,
        0xb5, 0x86, 0xe6, 0x83,
        0x31, 0xe2, 0x62, 0xdb,
        0xa9, 0x47, 0xd8, 0x80,
        0xff, 0x08, 0x7e, 0x99,
        0xc7, 0xe0, 0x61, 0xe6,
        0x83, 0x70, 0x1b, 0xd4,
        0x93, 0x1d, 0x0f, 0xec,
        0x71, 0x7c, 0x27, 0x1c,
        0x93, 0xb7, 0xc9, 0xa2,
        0x72, 0x1e, 0xb4, 0xce
    };

    static unsigned char csl[112]=
    {
        0x6D, 0x14, 0xE9, 0xC8,
        0xC5, 0x47, 0xD9, 0xD8,
        0xD3, 0x96, 0x36, 0xD5,
        0xF9, 0x2C, 0x12, 0x39,
        0xCE, 0xCB, 0x8C, 0x41,
        0x4D, 0xEA, 0x25, 0x7A,
        0x09, 0x01, 0x01, 0x00,
        0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00,
        0xCC, 0x10, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00,
        0xF0, 0x00, 0x00, 0x00,
        0xFF, 0xFF, 0xFF, 0x00,
        0x06, 0x06, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x08
    };
    BDBG_MSG(("\nTest 2 - SVPHDI_PipeLineCmds"));

    BSVP_SignedCertificate();

    BSVP_InitPipeCmds(commandBlock);

    /*test 1 - Proper data*/
    BSVP_AddCmdToPipe(cmd_index, WRITE_ID, controlBlock, ID, NSK_WRITE_CMD, 8, commandBlock);

    if(BSVP_PipelineCmdsTest(NSK_STATUS_OK, &testNum, 0, commandBlock, 0, 1))
        return;

    /*test 2 - Invalid instance*/
    BSVP_AddCmdToPipe(cmd_index, WRITE_ID, controlBlock, ID, NSK_WRITE_CMD, 8, commandBlock);
    if(BSVP_PipelineCmdsTest(NSK_INVALID_INSTANCE, &testNum, 1, commandBlock, 1, 1))
        return;
    /*test 3 - Null data_in*/
    BSVP_AddCmdToPipe(cmd_index, WRITE_ID, controlBlock, NULL, NSK_WRITE_CMD, 8, commandBlock);
    if(BSVP_PipelineCmdsTest(NSK_STATUS_ERROR, &testNum, 0, commandBlock, 1, 1))
        return;
    /*test 4 - Data_length smaller then expected*/
    BSVP_AddCmdToPipe(cmd_index, WRITE_ID, controlBlock,ID, NSK_WRITE_CMD, 7, commandBlock);
    if(BSVP_PipelineCmdsTest(NSK_STATUS_OK, &testNum, 0, commandBlock, 0, 1))
        return;
    /*test 5 - Data_length zero*/
    BSVP_AddCmdToPipe(cmd_index, WRITE_ID, controlBlock, ID, NSK_WRITE_CMD, 0, commandBlock);
    if(BSVP_PipelineCmdsTest(NSK_STATUS_ERROR, &testNum, 0, commandBlock, 1, 1))
        return;
    /*test 6 - Max data_length*/
    BSVP_AddCmdToPipe(cmd_index, IMPORT_CERTIFICATE, 0x00004000, SignedICertificate, NSK_WRITE_CMD, MAX_SIZE, commandBlock);
    if(BSVP_PipelineCmdsTest(NSK_STATUS_OK, &testNum, 0, commandBlock, 0, 1))
        return;
    /*test 7 - Wrong Data_length*/
    memcpy(TmpBuffer,ID,sizeof(ID)); 
    BSVP_AddCmdToPipe(cmd_index, WRITE_ID, controlBlock, TmpBuffer, NSK_WRITE_CMD, MAX_SIZE, commandBlock);
    if(BSVP_PipelineCmdsTest(NSK_STATUS_OK, &testNum, 0, commandBlock, 0, 1))
        return;
    /*test 8 - Data_length exceeded*/
    memcpy(OverBuffer2,ID,sizeof(ID)); 
    BSVP_AddCmdToPipe(cmd_index, WRITE_ID, controlBlock, OverBuffer2, NSK_WRITE_CMD, MAX_SIZE+57, commandBlock);
    if(BSVP_PipelineCmdsTest(NSK_INVALID_LENGTH_REQUEST, &testNum, 0, commandBlock, 1, 1))
        return;
    cmd_index = 0;
    controlBlock = 0x00004000;		/*asymmetric certificate*/
    BSVP_InitPipeCmds(commandBlock);
    /*test 9 - Proper data*/
    BSVP_AddCmdToPipe(cmd_index, IMPORT_CERTIFICATE, controlBlock, SignedCCertificate, NSK_WRITE_CMD, MAX_SIZE, commandBlock);
    BSVP_AddCmdToPipe(++cmd_index, WRITE_DOMAIN, 0x00, DomainID__1, NSK_WRITE_CMD, 8, commandBlock);
    if(BSVP_PipelineCmdsTest(NSK_STATUS_OK, &testNum, 0, commandBlock, 0, 2))
        return;
    cmd_index = 0;
    controlBlock = 0x00004000;
    BSVP_InitPipeCmds(commandBlock);
    /*test 10 - Invalid data*/
    BSVP_CleanIO();		/*clean the InOut register in the Icam*/
    BSVP_AddCmdToPipe(cmd_index, IMPORT_CERTIFICATE, controlBlock, Ecertificate, NSK_WRITE_CMD, MAX_SIZE, commandBlock);
    BSVP_AddCmdToPipe(++cmd_index, WRITE_DOMAIN, 0x00, DomainID__1, NSK_WRITE_CMD, 8, commandBlock);
    if(BSVP_PipelineCmdsTest(NSK_STATUS_FAILED, &testNum, 0, commandBlock, 1, 2))
        return;
    cmd_index = 0;
    /*test 11 - Null data*/
    BSVP_CleanIO();		/*clean the InOut register in the Icam*/
    BSVP_AddCmdToPipe(cmd_index, IMPORT_CERTIFICATE, controlBlock, NULL, NSK_WRITE_CMD, MAX_SIZE, commandBlock);
    BSVP_AddCmdToPipe(++cmd_index, WRITE_DOMAIN, 0x00, DomainID__1, NSK_WRITE_CMD, 8, commandBlock);
    if(BSVP_PipelineCmdsTest(NSK_STATUS_ERROR, &testNum, 0, commandBlock, 1, 2))
        return;
    cmd_index = 0;
    /*test 12 - Data_length zero*/
    BSVP_AddCmdToPipe(cmd_index, IMPORT_CERTIFICATE, controlBlock, SignedCCertificate, NSK_WRITE_CMD, 0, commandBlock);
    BSVP_AddCmdToPipe(++cmd_index, WRITE_DOMAIN, 0x00, DomainID__1, NSK_WRITE_CMD, 8, commandBlock);
    if(BSVP_PipelineCmdsTest(NSK_STATUS_ERROR, &testNum, 0, commandBlock, 1, 2))
        return;
    cmd_index = 0;
    /*test 13 - Data_length exceeded*/
    BSVP_AddCmdToPipe(cmd_index, IMPORT_CERTIFICATE, controlBlock, SignedCCertificate, NSK_RW_CMD, MAX_SIZE+23, commandBlock);
    BSVP_AddCmdToPipe(++cmd_index, WRITE_DOMAIN, 0x00, DomainID__1, NSK_WRITE_CMD, 8, commandBlock);
    if(BSVP_PipelineCmdsTest(NSK_INVALID_LENGTH_REQUEST, &testNum, 0, commandBlock, 1, 2))
        return;

    controlBlock = 0x00000700;		/*list index = 7*/
    BSVP_InitPipeCmds(commandBlock);

    BSVP_CleanIO();		/*clean the InOut register in the Icam*/
    cmd_index = 0;
    /*test 14 - Invalid data*/
    LKGI[20] = ~LKGI[20];		/*ruin the LKGI*/
    LKGI[2] = ~LKGI[2];
    BSVP_AddCmdToPipe(cmd_index, WRITE_ID, controlBlock, (unsigned char *)ID, NSK_WRITE_CMD, 8, commandBlock);
    BSVP_AddCmdToPipe(++cmd_index, IMPORT_LKGI, 0, LKGI, NSK_WRITE_CMD, 40, commandBlock);
    if(BSVP_PipelineCmdsTest(NSK_STATUS_FAILED, &testNum, 0, commandBlock, 2, 2))
        return;
    cmd_index = 0;
    /*test 15 - Null data*/
    BSVP_AddCmdToPipe(cmd_index, IMPORT_LKGI, 0, LKGI, NSK_WRITE_CMD, 40, commandBlock);
    BSVP_AddCmdToPipe(++cmd_index, WRITE_ID, controlBlock, NULL, NSK_WRITE_CMD, 8, commandBlock);
    if(BSVP_PipelineCmdsTest(NSK_STATUS_ERROR, &testNum, 0, commandBlock, 2, 2))
        return;
    cmd_index = 0;
    /*test 16 - Data_length zero*/
    BSVP_AddCmdToPipe(cmd_index, IMPORT_LKGI, 0, LKGI, NSK_WRITE_CMD, 40, commandBlock);
    BSVP_AddCmdToPipe(++cmd_index, WRITE_ID, controlBlock, (unsigned char *)ID, NSK_WRITE_CMD, 0, commandBlock);
    if(BSVP_PipelineCmdsTest(NSK_STATUS_ERROR, &testNum, 0, commandBlock, 2, 2))
        return;
    cmd_index = 0;
    /*test 17 - Data_length exceeded*/
    BSVP_AddCmdToPipe(cmd_index, IMPORT_LKGI, 0, LKGI, NSK_WRITE_CMD, 40, commandBlock);
    BSVP_AddCmdToPipe(++cmd_index, IMPORT_CERTIFICATE, controlBlock, SignedCCertificate, NSK_RW_CMD, MAX_SIZE+1, commandBlock);
    if(BSVP_PipelineCmdsTest(NSK_INVALID_LENGTH_REQUEST, &testNum, 0, commandBlock, 2, 2))
        return;

    BSVP_InitPipeCmds(commandBlock);
    cmd_index = 0;
    /*test 18 - Stages number lower then commands number*/
    BSVP_AddCmdToPipe(cmd_index, IMPORT_CERTIFICATE, CertControlBlock, SignedCCertificate, NSK_WRITE_CMD, MAX_SIZE, commandBlock);
    BSVP_AddCmdToPipe(++cmd_index, WRITE_ID, IdControlBlock, (unsigned char *)ID, NSK_WRITE_CMD, 8, commandBlock);
    if(BSVP_PipelineCmdsTest(NSK_STATUS_OK, &testNum, 0, commandBlock, 0, 1))
        return;
    cmd_index = 0;
    /*test 19 - Stages number greater then commands number*/
    BSVP_AddCmdToPipe(cmd_index, IMPORT_CERTIFICATE, CertControlBlock, SignedCCertificate, NSK_WRITE_CMD, MAX_SIZE, commandBlock);
    BSVP_AddCmdToPipe(++cmd_index, WRITE_ID, IdControlBlock, (unsigned char *)ID, NSK_WRITE_CMD, 8, commandBlock);
    /*commandBlock[2] is all zeros since last test clear it. */
    if(BSVP_PipelineCmdsTest(NSK_STATUS_ERROR, &testNum, 0, commandBlock, 3, 3))
        return;
    cmd_index = 0;
    /*test 20 - Invalid instance number*/
    BSVP_AddCmdToPipe(cmd_index, IMPORT_CERTIFICATE, CertControlBlock, SignedCCertificate, NSK_WRITE_CMD, MAX_SIZE, commandBlock);
    BSVP_AddCmdToPipe(++cmd_index, WRITE_ID, IdControlBlock, (unsigned char *)ID, NSK_WRITE_CMD, 8, commandBlock);
    if(BSVP_PipelineCmdsTest(NSK_INVALID_INSTANCE, &testNum, 1, commandBlock, 1, 2))
        return;

    controlBlock = 0x00004000;		/*asymmetric certificate*/
    BSVP_InitPipeCmds(commandBlock);
    cmd_index = 0;
    /*test 21 - Second command invalid*/
    BSVP_AddCmdToPipe(cmd_index, IMPORT_CERTIFICATE, controlBlock, SignedCCertificate, NSK_WRITE_CMD, MAX_SIZE, commandBlock);
    BSVP_AddCmdToPipe(++cmd_index, 0xFE, 0, (unsigned char *)ID, NSK_WRITE_CMD, 8, commandBlock);
    if(BSVP_PipelineCmdsTest(NSK_STATUS_FAILED, &testNum, 0, commandBlock, 2, 2))
        return;
    cmd_index = 0;
    /*test 22 - First command invalid*/
    BSVP_AddCmdToPipe(cmd_index, 0xFE, 0, (unsigned char *)ID, NSK_WRITE_CMD, 8, commandBlock);
    BSVP_AddCmdToPipe(++cmd_index, IMPORT_CERTIFICATE, controlBlock, SignedCCertificate, NSK_WRITE_CMD, MAX_SIZE, commandBlock);
    if(BSVP_PipelineCmdsTest(NSK_STATUS_FAILED, &testNum, 0, commandBlock, 1, 2))
        return;

    controlBlock = 0;
    /*pre-condition to this section: 1) Input LKGI (into InOut register) */
    command.command = IMPORT_LKGI;
    command.control = 0;
    command.data_length = 40;
    command.data = LKGI;
    command.direction = NSK_WRITE_CMD;
    if(Wrapper_ExecuteCmd(0,&command))
    {
        BDBG_MSG(("\nPre-action: IMPORT_LKGI failed"));
        return;
    }

    cmd_index = 0;
    BSVP_InitPipeCmds(commandBlock);
    /*test 23 - Proper data*/
    BSVP_AddCmdToPipe(cmd_index, EXPORT_LKGI, controlBlock, buffer, NSK_READ_CMD, 40, commandBlock);
    if(BSVP_PipelineCmdsTest(NSK_STATUS_OK, &testNum, 0, commandBlock, 0, 1))
        return;
    /*test 24 - Invalid instance*/
    BSVP_AddCmdToPipe(cmd_index, EXPORT_LKGI, controlBlock, buffer, NSK_READ_CMD, 40, commandBlock);
    if(BSVP_PipelineCmdsTest(NSK_INVALID_INSTANCE, &testNum, 1, commandBlock, 1, 1))
        return;
    /*test 25 - Null data_in*/
    BSVP_AddCmdToPipe(cmd_index, EXPORT_LKGI, controlBlock, NULL, NSK_READ_CMD, 40, commandBlock);
    if(BSVP_PipelineCmdsTest(NSK_STATUS_ERROR, &testNum, 0, commandBlock, 1, 1))
        return;
    /*test 26 - Data_length zero*/
    BSVP_AddCmdToPipe(cmd_index, EXPORT_LKGI, controlBlock, buffer, NSK_READ_CMD, 0, commandBlock);
    if(BSVP_PipelineCmdsTest(NSK_STATUS_ERROR, &testNum, 0, commandBlock, 1, 1))
        return;
    /*test 27 - Max data_length*/
    /*pre-condition to this test: insert a certificate in to InOut register*/
    command.command = IMPORT_CERTIFICATE;
    command.control = 0x00004000;
    command.data_length = 256;
    command.data = SignedICertificate;
    command.direction = NSK_WRITE_CMD;
    if(Wrapper_ExecuteCmd(0,&command))
    {
        BDBG_MSG(("\nPre-action: IMPORT_CERTIFICATE failed"));
        return;
    }

    cmd_index = 0;
    BSVP_InitPipeCmds(commandBlock);

    BSVP_AddCmdToPipe(cmd_index, EXPORT_CERTIFICATE, 0x00004000, TmpBuffer, NSK_READ_CMD, MAX_SIZE, commandBlock);
    if(BSVP_PipelineCmdsTest(NSK_STATUS_OK, &testNum, 0, commandBlock, 0, 1))
        return;

    /*test 28 - Wrong Data_length*/
    BSVP_AddCmdToPipe(cmd_index, EXPORT_LKGI, controlBlock, TmpBuffer, NSK_READ_CMD, MAX_SIZE, commandBlock);
    if(BSVP_PipelineCmdsTest(NSK_STATUS_OK, &testNum, 0, commandBlock, 0, 1))
        return;
    /*test 29 - Data_length exceeded*/
    BSVP_AddCmdToPipe(cmd_index, EXPORT_LKGI, controlBlock, OverBuffer2, NSK_READ_CMD, MAX_SIZE+11, commandBlock);
    if(BSVP_PipelineCmdsTest(NSK_INVALID_LENGTH_REQUEST, &testNum, 0, commandBlock, 1, 1))
        return;

    controlBlock = 0x00000000;
    cmd_index = 0;
    BSVP_InitPipeCmds(commandBlock);
    /*test 30 - Proper data*/
    BSVP_AddCmdToPipe(cmd_index, EXPORT_DOMAIN, controlBlock, bufferA[0], NSK_READ_CMD, 8, commandBlock);
    BSVP_AddCmdToPipe(++cmd_index, READ_DEVICE_ID, controlBlock, bufferA[1], NSK_READ_CMD, 8, commandBlock);
    if(BSVP_PipelineCmdsTest(NSK_STATUS_OK, &testNum, 0, commandBlock, 0, 2))
        return;

    controlBlock = 0x00000000;
    cmd_index = 0;
    BSVP_InitPipeCmds(commandBlock);

    /*test 31 - Null data*/
    BSVP_AddCmdToPipe(cmd_index, EXPORT_DOMAIN, controlBlock, NULL, NSK_READ_CMD, 8, commandBlock);
    BSVP_AddCmdToPipe(++cmd_index, READ_DEVICE_ID, controlBlock, bufferA[1], NSK_READ_CMD, 8, commandBlock);
    if(BSVP_PipelineCmdsTest(NSK_STATUS_ERROR, &testNum, 0, commandBlock, 1, 2))
        return;
    cmd_index = 0;
    /*test 32 - Data_length zero*/
    BSVP_AddCmdToPipe(cmd_index, EXPORT_DOMAIN, controlBlock, bufferA[0], NSK_READ_CMD, 0, commandBlock);
    BSVP_AddCmdToPipe(++cmd_index, READ_DEVICE_ID, controlBlock, bufferA[1], NSK_READ_CMD, 8, commandBlock);
    if(BSVP_PipelineCmdsTest(NSK_STATUS_ERROR, &testNum, 0, commandBlock, 1, 2))
        return;
    cmd_index = 0;
    /*test 33 - Data_length greater the expected*/
    BSVP_AddCmdToPipe(cmd_index, EXPORT_DOMAIN, controlBlock, OverBuffer2, NSK_READ_CMD, MAX_SIZE+44, commandBlock);
    BSVP_AddCmdToPipe(++cmd_index, READ_DEVICE_ID, controlBlock, bufferA[1], NSK_READ_CMD, 8, commandBlock);
    if(BSVP_PipelineCmdsTest(NSK_INVALID_LENGTH_REQUEST, &testNum, 0, commandBlock, 1, 2))
        return;

    controlBlock = 0x00000000;
    cmd_index = 0;

    BSVP_InitPipeCmds(commandBlock);

    /*test 34 - Null data*/
    BSVP_AddCmdToPipe(cmd_index, EXPORT_DOMAIN, controlBlock, bufferA[0], NSK_READ_CMD, 8, commandBlock);
    BSVP_AddCmdToPipe(++cmd_index, READ_DEVICE_ID, controlBlock, NULL, NSK_READ_CMD, 8, commandBlock);
    if(BSVP_PipelineCmdsTest(NSK_STATUS_ERROR, &testNum, 0, commandBlock, 2, 2))
        return;
    cmd_index = 0;
    /*test 35 - Data_length zero*/
    BSVP_AddCmdToPipe(cmd_index, EXPORT_DOMAIN, controlBlock, bufferA[0], NSK_READ_CMD, 8, commandBlock);
    BSVP_AddCmdToPipe(++cmd_index, READ_DEVICE_ID, controlBlock, bufferA[1], NSK_READ_CMD, 0, commandBlock);
    if(BSVP_PipelineCmdsTest(NSK_STATUS_ERROR, &testNum, 0, commandBlock, 2, 2))
        return;
    cmd_index = 0;
    /*test 36 - Data_length greater the expected*/
    BSVP_AddCmdToPipe(cmd_index, EXPORT_DOMAIN, controlBlock, bufferA[0], NSK_READ_CMD, 8, commandBlock);
    BSVP_AddCmdToPipe(++cmd_index, READ_DEVICE_ID, controlBlock, OverBuffer2, NSK_READ_CMD, MAX_SIZE+65, commandBlock);
    if(BSVP_PipelineCmdsTest(NSK_INVALID_LENGTH_REQUEST, &testNum, 0, commandBlock, 2, 2))
        return;

    controlBlock = 0x00000000;
    cmd_index = 0;

    command.command = IMPORT_LKGI;
    command.control = 0;
    command.data_length = 40;
    command.data = LKGI;
    command.direction = NSK_WRITE_CMD;
    if(Wrapper_ExecuteCmd(0,&command))
    {
        BDBG_MSG(("\nPre-action: IMPORT_LKGI failed"));
        return;
    }

    BSVP_InitPipeCmds(commandBlock);

    /*test 37 - Stages number lower then commands number*/
    BSVP_AddCmdToPipe(cmd_index, READ_DEVICE_ID, controlBlock, IDbuffer, NSK_READ_CMD, 8, commandBlock);
    BSVP_AddCmdToPipe(++cmd_index, EXPORT_LKGI, controlBlock, LKGIbuffer, NSK_READ_CMD, 40, commandBlock);
    if(BSVP_PipelineCmdsTest(NSK_STATUS_OK, &testNum, 0, commandBlock, 0, 1))
        return;
    cmd_index=0;
    /*test 38 - Stages number greater then commands number*/
    BSVP_AddCmdToPipe(cmd_index, READ_DEVICE_ID, controlBlock, IDbuffer, NSK_READ_CMD, 8, commandBlock);
    BSVP_AddCmdToPipe(++cmd_index, EXPORT_LKGI, controlBlock, LKGIbuffer, NSK_READ_CMD, 40, commandBlock);
    /*commandBlock[2] is all zeros since last test clear it. */
    if(BSVP_PipelineCmdsTest(NSK_STATUS_ERROR, &testNum, 0, commandBlock, 3, 3))
        return;
    cmd_index=0;
    /*test 39 - Invalid instance number*/
    BSVP_AddCmdToPipe(cmd_index, READ_DEVICE_ID, controlBlock, IDbuffer, NSK_READ_CMD, 8, commandBlock);
    BSVP_AddCmdToPipe(++cmd_index, EXPORT_LKGI, controlBlock, LKGIbuffer, NSK_READ_CMD, 40, commandBlock);
    if(BSVP_PipelineCmdsTest(NSK_INVALID_INSTANCE, &testNum, 1, commandBlock, 1, 2))
        return;

    controlBlock = 0x00000000;
    cmd_index = 0;

    command.command = IMPORT_LKGI;
    command.control = 0;
    command.data_length = 40;
    command.data = LKGI;
    command.direction = NSK_WRITE_CMD;
    if(Wrapper_ExecuteCmd(0,&command))
    {
        BDBG_MSG(("\nPre-action: IMPORT_LKGI failed"));
        return;
    }

    BSVP_InitPipeCmds(commandBlock);
    /*test 40 - First command invalid*/
    BSVP_AddCmdToPipe(cmd_index, EXPORT_LKGI, controlBlock, buffer, NSK_READ_CMD, 40, commandBlock);
    BSVP_AddCmdToPipe(++cmd_index, 0xFE, controlBlock, TmpBuffer, NSK_READ_CMD, 8, commandBlock);
    if(BSVP_PipelineCmdsTest(NSK_STATUS_FAILED, &testNum, 0, commandBlock, 2, 2))
        return;
    cmd_index = 0;
    /*test 41 - Second command invalid*/
    BSVP_AddCmdToPipe(cmd_index, 0xFE, controlBlock, TmpBuffer, NSK_READ_CMD, 8, commandBlock);
    BSVP_AddCmdToPipe(++cmd_index, EXPORT_LKGI, controlBlock, buffer, NSK_READ_CMD, 40, commandBlock);
    if(BSVP_PipelineCmdsTest(NSK_STATUS_FAILED, &testNum, 0, commandBlock, 1, 2))
        return;

    controlBlock = 0x00000000;
    cmd_index = 0;

    command.command = IMPORT_CERTIFICATE;
    command.control = 0x00004000;
    command.data_length = 256;
    command.data = SignedICertificate;
    command.direction = NSK_WRITE_CMD;
    if(Wrapper_ExecuteCmd(0,&command))
    {
        BDBG_MSG(("\nPre-action: IMPORT_CERTIFICATE failed"));
        return;
    }

    /*test 42: Proper data*/
    BSVP_AddCmdToPipe(cmd_index, VERIFY_SELF_CERTIFICATE, controlBlock, NULL, NSK_NODATA_CMD, 0, commandBlock);
    if(BSVP_PipelineCmdsTest(NSK_STATUS_OK, &testNum, 0, commandBlock, 0, 1))
        return;
    /*test 43: dataBad data in IO register*/
    /*write bad data into the InOut register*/
    command.command = IMPORT_CERTIFICATE;
    command.control = 0x00004000;
    command.data_length = 256;
    command.data = SignedHCertificate;
    command.direction = NSK_WRITE_CMD;
    Wrapper_ExecuteCmd(0,&command);		
    SVPHDI_ReadInfoNSK(0,NSK_ERR_FLAG,&NSKstat);

    BSVP_AddCmdToPipe(cmd_index, VERIFY_SELF_CERTIFICATE, controlBlock, NULL, NSK_NODATA_CMD, 0, commandBlock);
    if(BSVP_PipelineCmdsTest(NSK_STATUS_FAILED, &testNum, 0, commandBlock, 1, 1))
        return;
    /*re-insert good certificate into the InOut register*/
    command.command = IMPORT_CERTIFICATE;
    command.control = 0x00004000;
    command.data_length = 256;
    command.data = SignedICertificate;
    command.direction = NSK_WRITE_CMD;
    if(Wrapper_ExecuteCmd(0,&command))
    {
        BDBG_MSG(("\nCan't run tests of section 3.4.17 - pre-conditions problem"));
        return;
    }
    /*test 44: Invalid instance*/
    BSVP_AddCmdToPipe(cmd_index, VERIFY_SELF_CERTIFICATE, controlBlock, NULL, NSK_NODATA_CMD, 0, commandBlock);
    if(BSVP_PipelineCmdsTest(NSK_INVALID_INSTANCE, &testNum, 1, commandBlock, 1, 1))
        return;
    /*test 45: Data_length exceeded*/
    BSVP_AddCmdToPipe(cmd_index, VERIFY_SELF_CERTIFICATE, controlBlock, NULL, NSK_NODATA_CMD, MAX_SIZE+100, commandBlock);
    if(BSVP_PipelineCmdsTest(NSK_INVALID_LENGTH_REQUEST, &testNum, 0, commandBlock, 1, 1))
        return;

    controlBlock = 0x00004000;		/*asymmetrice certificate*/
    cmd_index = 0;

    /*test 46: Proper data*/
    BSVP_AddCmdToPipe(cmd_index, IMPORT_CERTIFICATE, controlBlock, SignedICertificate, NSK_WRITE_CMD, MAX_SIZE, commandBlock);
    BSVP_AddCmdToPipe(++cmd_index, VERIFY_SELF_CERTIFICATE, 0, NULL, NSK_NODATA_CMD, 0, commandBlock);
    if(BSVP_PipelineCmdsTest(NSK_STATUS_OK, &testNum, 0, commandBlock, 0, 2))
        return;
    cmd_index = 0;
    /*test 47: Bad data in IO register*/
    BSVP_AddCmdToPipe(cmd_index, IMPORT_CERTIFICATE, controlBlock, SignedHCertificate, NSK_WRITE_CMD, MAX_SIZE, commandBlock);
    BSVP_AddCmdToPipe(++cmd_index, VERIFY_SELF_CERTIFICATE, 0, NULL, NSK_NODATA_CMD, 0, commandBlock);
    if(BSVP_PipelineCmdsTest(NSK_STATUS_FAILED, &testNum, 0, commandBlock, 2, 2))
        return;
    cmd_index = 0;
    /*test 48: Data_length exceeded*/
    BSVP_AddCmdToPipe(cmd_index, IMPORT_CERTIFICATE, controlBlock, SignedICertificate, NSK_WRITE_CMD, MAX_SIZE, commandBlock);
    BSVP_AddCmdToPipe(++cmd_index, VERIFY_SELF_CERTIFICATE, 0, NULL, NSK_NODATA_CMD, MAX_SIZE+99, commandBlock);
    if(BSVP_PipelineCmdsTest(NSK_INVALID_LENGTH_REQUEST, &testNum, 0, commandBlock, 2, 2))
        return;

    controlBlock = 0x00004000;		/*asymmetric certificate*/
    cmd_index = 0;
    BSVP_InitPipeCmds(commandBlock);
    /*test 49: proper data*/
    BSVP_AddCmdToPipe(cmd_index, WRITE_ID, 0x00000700, (unsigned char *)ID, NSK_WRITE_CMD, 8, commandBlock);
    BSVP_AddCmdToPipe(++cmd_index, IMPORT_CERTIFICATE, 0x00004000, SignedCCertificate, NSK_WRITE_CMD, MAX_SIZE, commandBlock);
    BSVP_AddCmdToPipe(++cmd_index, IMPORT_LKGI, 0x00, LKGI, NSK_WRITE_CMD, 40, commandBlock);
    BSVP_AddCmdToPipe(++cmd_index, WRITE_DOMAIN, 0x00, DomainID__1, NSK_WRITE_CMD, 8, commandBlock);
    BSVP_AddCmdToPipe(++cmd_index, INPUT_IMPOSED_KEY_WITH_SECRET_KEY, 0x00, ImposedKey, NSK_WRITE_CMD, sizeof(ImposedKey)/2, commandBlock);
    BSVP_AddCmdToPipe(++cmd_index, INPUT_CSL, 0x601C8808, csl, NSK_WRITE_CMD, 112, commandBlock);

    if(BSVP_PipelineCmdsTest(NSK_STATUS_OK, &testNum, 0, commandBlock, 0, 6))
        return;

    controlBlock = 0x00608000 ;	/*control block: key type = 6 (session key), TSoutput = 1 */
    cmd_index = 0;

    command.command = IMPORT_LKGI;
    command.control = 0;
    command.data_length = 40;
    command.data = LKGI;
    command.direction = NSK_WRITE_CMD;
    if(Wrapper_ExecuteCmd(0,&command))
    {
        BDBG_MSG(("\nIMPORT_LKGI failed. Can't run section test 2 - pre-conditions problem - exiting"));
        return;
    }

    command.command = INPUT_IMPOSED_KEY_WITH_SECRET_KEY;
    command.control = 0;
    command.data_length = 40;
    command.data = ImposedKey;
    command.direction = NSK_WRITE_CMD;

    if (Wrapper_ExecuteCmd(0, &command))
    {
        BDBG_MSG(("\nINPUT_IMPOSED_KEY_WITH_SECRET_KEY failed. Can't run section test 2 - pre-conditions problem - exiting"));
        return;
    }

    command.command = INPUT_CSL ;
    command.control = 0x601C8808;			/*control block: length = 0x50, isOdd = 0, key type = 1 (Imposed key), don't use NSA but ESA */
    command.data_length = 112;
    command.data = csl;
    command.direction = NSK_WRITE_CMD;

    if (Wrapper_ExecuteCmd(0, &command))
    {
        BDBG_MSG(("\nINPUT_CSL failed. Can't run section test 2 - pre-conditions problem - exiting"));
        return;
    }

    /*test 50: proper data*/
    BSVP_AddCmdToPipe(cmd_index, EXPORT_CERTIFICATE, 0x00, TmpBuffer, NSK_READ_CMD, MAX_SIZE, commandBlock);
    BSVP_AddCmdToPipe(++cmd_index, EXPORT_DOMAIN, 0x00, Domainbuffer, NSK_READ_CMD, sizeof(Domainbuffer), commandBlock);
    BSVP_AddCmdToPipe(++cmd_index, READ_DEVICE_ID, 0x00, IDbuffer, NSK_READ_CMD, sizeof(IDbuffer), commandBlock);
    BSVP_AddCmdToPipe(++cmd_index, EXPORT_LKGI, 0x00, LKGIbuffer, NSK_READ_CMD, sizeof(LKGIbuffer), commandBlock);
    BSVP_AddCmdToPipe(++cmd_index, READ_DEVICE_ID, 0x00, IDbuffer, NSK_READ_CMD, sizeof(IDbuffer), commandBlock);
    BSVP_AddCmdToPipe(++cmd_index, EXPORT_LKGI, 0x00, LKGIbuffer, NSK_READ_CMD, sizeof(LKGIbuffer), commandBlock);

    if(BSVP_PipelineCmdsTest(NSK_STATUS_OK, &testNum, 0, commandBlock, 0, 6))
        return;

    cmd_index = 0;
    BSVP_InitPipeCmds(commandBlock);

    /*test 51: proper data*/
    /*import self-certificate*/
    BSVP_AddCmdToPipe(cmd_index, IMPORT_CERTIFICATE, 0x00004000, SignedICertificate, NSK_WRITE_CMD, MAX_SIZE, commandBlock);
    /*verify self-certificate*/
    BSVP_AddCmdToPipe(++cmd_index, VERIFY_SELF_CERTIFICATE, 0x00, NULL, NSK_NODATA_CMD, 0, commandBlock);
    /*import other-side certificate*/
    BSVP_AddCmdToPipe(++cmd_index, IMPORT_CERTIFICATE, 0x00004000, SignedCCertificate, NSK_WRITE_CMD, MAX_SIZE, commandBlock);
    BSVP_AddCmdToPipe(++cmd_index, READ_DEVICE_ID, 0x00, IDbuffer, NSK_READ_CMD, sizeof(IDbuffer), commandBlock);
    BSVP_AddCmdToPipe(++cmd_index, WRITE_DOMAIN, 0x00, DomainID__1, NSK_WRITE_CMD, 8, commandBlock);
    BSVP_AddCmdToPipe(++cmd_index, EXPORT_DOMAIN, 0x00, Domainbuffer, NSK_READ_CMD, sizeof(Domainbuffer), commandBlock);

    if(BSVP_PipelineCmdsTest(NSK_STATUS_OK, &testNum, 0, commandBlock, 0, 6))
        return;

    cmd_index = 0;
    /*test 52: Null data (in command 5)*/
    /*import self-certificate*/
    BSVP_AddCmdToPipe(cmd_index, IMPORT_CERTIFICATE, 0x00004000, SignedICertificate, NSK_WRITE_CMD, MAX_SIZE, commandBlock);
    /*verify self-certificate*/
    BSVP_AddCmdToPipe(++cmd_index, VERIFY_SELF_CERTIFICATE, 0x00, NULL, NSK_NODATA_CMD, 0, commandBlock);
    /*import other-side certificate*/
    BSVP_AddCmdToPipe(++cmd_index, IMPORT_CERTIFICATE, 0x00004000, SignedCCertificate, NSK_WRITE_CMD, MAX_SIZE, commandBlock);
    BSVP_AddCmdToPipe(++cmd_index, READ_DEVICE_ID, 0x00, IDbuffer, NSK_READ_CMD, sizeof(IDbuffer), commandBlock);
    BSVP_AddCmdToPipe(++cmd_index, WRITE_DOMAIN, 0x00, NULL, NSK_WRITE_CMD, 8, commandBlock);
    BSVP_AddCmdToPipe(++cmd_index, EXPORT_DOMAIN, 0x00, Domainbuffer, NSK_READ_CMD, sizeof(Domainbuffer), commandBlock);

    if(BSVP_PipelineCmdsTest(NSK_STATUS_ERROR, &testNum, 0, commandBlock, 5, 6))
        return;

    cmd_index = 0;
    /*test 53: Zero data length (in command 3)*/
    /*import self-certificate*/
    BSVP_AddCmdToPipe(cmd_index, IMPORT_CERTIFICATE, 0x00004000, SignedICertificate, NSK_WRITE_CMD, MAX_SIZE, commandBlock);
    /*verify self-certificate*/
    BSVP_AddCmdToPipe(++cmd_index, VERIFY_SELF_CERTIFICATE, 0x00, NULL, NSK_NODATA_CMD, 0, commandBlock);
    /*import other-side certificate*/
    BSVP_AddCmdToPipe(++cmd_index, IMPORT_CERTIFICATE, 0x00004000, SignedCCertificate, NSK_WRITE_CMD, 0, commandBlock);
    BSVP_AddCmdToPipe(++cmd_index, READ_DEVICE_ID, 0x00, IDbuffer, NSK_READ_CMD, sizeof(IDbuffer), commandBlock);
    BSVP_AddCmdToPipe(++cmd_index, WRITE_DOMAIN, 0x00, DomainID__1, NSK_WRITE_CMD, 8, commandBlock);
    BSVP_AddCmdToPipe(++cmd_index, EXPORT_DOMAIN, 0x00, Domainbuffer, NSK_READ_CMD, sizeof(Domainbuffer), commandBlock);

    if(BSVP_PipelineCmdsTest(NSK_STATUS_ERROR, &testNum, 0, commandBlock, 3, 6))
        return;

    cmd_index = 0;
    /*test 54: Data_length greater the expected (in command 6)*/
    /*import self-certificate*/
    BSVP_AddCmdToPipe(cmd_index, IMPORT_CERTIFICATE, 0x00004000, SignedICertificate, NSK_WRITE_CMD, MAX_SIZE, commandBlock);
    /*verify self-certificate*/
    BSVP_AddCmdToPipe(++cmd_index, VERIFY_SELF_CERTIFICATE, 0x00, NULL, NSK_NODATA_CMD, 0, commandBlock);
    /*import other-side certificate*/
    BSVP_AddCmdToPipe(++cmd_index, IMPORT_CERTIFICATE, 0x00004000, SignedCCertificate, NSK_WRITE_CMD, MAX_SIZE, commandBlock);
    BSVP_AddCmdToPipe(++cmd_index, READ_DEVICE_ID, 0x00, IDbuffer, NSK_READ_CMD, sizeof(IDbuffer), commandBlock);
    BSVP_AddCmdToPipe(++cmd_index, WRITE_DOMAIN, 0x00, DomainID__1, NSK_WRITE_CMD, 8, commandBlock);
    BSVP_AddCmdToPipe(++cmd_index, EXPORT_DOMAIN, 0x00, Domainbuffer, NSK_READ_CMD, 16, commandBlock);

    if(BSVP_PipelineCmdsTest(NSK_STATUS_OK, &testNum, 0, commandBlock, 0, 6))
        return;

    cmd_index = 0;
    BSVP_InitPipeCmds(commandBlock);
    /*test 55: Wrong command for third command of pipe*/
    /*import self-certificate*/
    BSVP_AddCmdToPipe(cmd_index, IMPORT_CERTIFICATE, 0x00004000, SignedICertificate, NSK_WRITE_CMD, MAX_SIZE, commandBlock);
    /*verify self-certificate*/
    BSVP_AddCmdToPipe(++cmd_index, VERIFY_SELF_CERTIFICATE, 0x00, NULL, NSK_NODATA_CMD, 0, commandBlock);
    /*import other-side certificate*/
    BSVP_AddCmdToPipe(++cmd_index, 0xFE, 0x00004000, SignedCCertificate, NSK_WRITE_CMD, MAX_SIZE, commandBlock);
    BSVP_AddCmdToPipe(++cmd_index, READ_DEVICE_ID, 0x00, IDbuffer, NSK_READ_CMD, sizeof(IDbuffer), commandBlock);
    BSVP_AddCmdToPipe(++cmd_index, WRITE_DOMAIN, 0x00, DomainID__1, NSK_WRITE_CMD, 8, commandBlock);
    BSVP_AddCmdToPipe(++cmd_index, EXPORT_DOMAIN, 0x00, Domainbuffer, NSK_READ_CMD, 16, commandBlock);

    if(BSVP_PipelineCmdsTest(NSK_STATUS_FAILED, &testNum, 0, commandBlock, 3, 6))
        return;


    cmd_index = 0;
    BSVP_InitPipeCmds(commandBlock);
    /*test 56: max data size*/
    BSVP_AddCmdToPipe(cmd_index, IMPORT_CERTIFICATE, 0x00004000, SignedHCertificate, NSK_WRITE_CMD, MAX_SIZE, commandBlock);
    /*Export the certificate*/
    BSVP_AddCmdToPipe(++cmd_index, EXPORT_CERTIFICATE, 0, CertBuffer[0], NSK_READ_CMD, MAX_SIZE, commandBlock);
    /*Re-import the certificate*/
    BSVP_AddCmdToPipe(++cmd_index, IMPORT_CERTIFICATE, 0x00004000, SignedICertificate, NSK_WRITE_CMD, MAX_SIZE, commandBlock);
    /*Re-export the certificate*/
    BSVP_AddCmdToPipe(++cmd_index, EXPORT_CERTIFICATE, 0, CertBuffer[1], NSK_READ_CMD, MAX_SIZE, commandBlock);
    /*Re-import the certificate*/
    BSVP_AddCmdToPipe(++cmd_index, IMPORT_CERTIFICATE, 0x00004000, SignedCCertificate, NSK_WRITE_CMD, MAX_SIZE, commandBlock);
    /*Re-export the certificate*/
    BSVP_AddCmdToPipe(++cmd_index, EXPORT_CERTIFICATE, 0, CertBuffer[3], NSK_READ_CMD, MAX_SIZE, commandBlock);

    if(BSVP_PipelineCmdsTest(NSK_STATUS_OK, &testNum, 0, commandBlock, 0, 6))
        return;

    /*check the results:*/
    if(memcmp(SignedHCertificate,CertBuffer[0],MAX_SIZE))
        BDBG_MSG(("\nExported certificate in command 2 different from original one!"));
    if(memcmp(SignedICertificate,CertBuffer[1],MAX_SIZE))
        BDBG_MSG(("\nExported certificate in command 4 different from original one!"));
    if(memcmp(SignedCCertificate,CertBuffer[3],MAX_SIZE))
        BDBG_MSG(("\nExported certificate in command 6 different from original one!"));

    cmd_index = 0;
    BSVP_InitPipeCmds(commandBlock);
    /*test 57: max pipeline exceeded with num_of_stages = 6*/
    /*import self-certificate*/
    BSVP_AddCmdToPipe(cmd_index, IMPORT_CERTIFICATE, 0x00004000, SignedICertificate, NSK_WRITE_CMD, MAX_SIZE, commandBlock);
    /*verify self-certificate*/
    BSVP_AddCmdToPipe(++cmd_index, VERIFY_SELF_CERTIFICATE, 0x00, NULL, NSK_NODATA_CMD, 0, commandBlock);
    /*import other-side certificate*/
    BSVP_AddCmdToPipe(++cmd_index, IMPORT_CERTIFICATE, 0x00004000, SignedCCertificate, NSK_WRITE_CMD, MAX_SIZE, commandBlock);
    /*Export the certificate*/
    BSVP_AddCmdToPipe(++cmd_index, EXPORT_CERTIFICATE, 0, CertBuffer[0], NSK_READ_CMD, MAX_SIZE, commandBlock);
    BSVP_AddCmdToPipe(++cmd_index, READ_DEVICE_ID, 0x00, IDbuffer, NSK_READ_CMD, sizeof(IDbuffer), commandBlock);
    BSVP_AddCmdToPipe(++cmd_index, WRITE_DOMAIN, 0x00, DomainID__1, NSK_WRITE_CMD, 8, commandBlock);
    BSVP_AddCmdToPipe(++cmd_index, EXPORT_DOMAIN, 0x00, Domainbuffer, NSK_READ_CMD, 16, commandBlock);

    if(BSVP_PipelineCmdsTest(NSK_STATUS_OK, &testNum, 0, commandBlock, 0, 6))
        return;

    cmd_index = 0;
    BSVP_InitPipeCmds(commandBlock);
    /*test 58: max pipeline exceeded with num_of_stages = 7*/
    /*import self-certificate*/
    BSVP_AddCmdToPipe(cmd_index, IMPORT_CERTIFICATE, 0x00004000, SignedICertificate, NSK_WRITE_CMD, MAX_SIZE, commandBlock);
    /*verify self-certificate*/
    BSVP_AddCmdToPipe(++cmd_index, VERIFY_SELF_CERTIFICATE, 0x00, NULL, NSK_NODATA_CMD, 0, commandBlock);
    /*import other-side certificate*/
    BSVP_AddCmdToPipe(++cmd_index, IMPORT_CERTIFICATE, 0x00004000, SignedCCertificate, NSK_WRITE_CMD, MAX_SIZE, commandBlock);
    /*Export the certificate*/
    BSVP_AddCmdToPipe(++cmd_index, EXPORT_CERTIFICATE, 0, CertBuffer[0], NSK_READ_CMD, MAX_SIZE, commandBlock);
    BSVP_AddCmdToPipe(++cmd_index, READ_DEVICE_ID, 0x00, IDbuffer, NSK_READ_CMD, sizeof(IDbuffer), commandBlock);
    BSVP_AddCmdToPipe(++cmd_index, WRITE_DOMAIN, 0x00, DomainID__1, NSK_WRITE_CMD, 8, commandBlock);
    BSVP_AddCmdToPipe(++cmd_index, EXPORT_DOMAIN, 0x00, Domainbuffer, NSK_READ_CMD, 16, commandBlock);

    if(BSVP_PipelineCmdsTest(NSK_MAX_PIPELINE_EXCEED, &testNum, 0, commandBlock, 1, 7))
        return;

    return;
}

void BSVP_HarmTest3(void)
{
    NSK_CMD_BLOCK command;
    NSK_INFO_REGS info;
    int testNum = 1;

    static unsigned char csl[112]=
    {
        0x6D, 0x14, 0xE9, 0xC8,
        0xC5, 0x47, 0xD9, 0xD8,
        0xD3, 0x96, 0x36, 0xD5,
        0xF9, 0x2C, 0x12, 0x39,
        0xCE, 0xCB, 0x8C, 0x41,
        0x4D, 0xEA, 0x25, 0x7A,
        0x09, 0x01, 0x01, 0x00,
        0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00,
        0xCC, 0x10, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00,
        0xF0, 0x00, 0x00, 0x00,
        0xFF, 0xFF, 0xFF, 0x00,
        0x06, 0x06, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x08
    };

    static unsigned char invalid_csl[112] = 
    {
        0xba, 0x8a, 0x5d, 0x11,
        0x14, 0x44, 0xc6, 0x0a,
        0x81, 0x99, 0x20, 0xb6,
        0xfa, 0x5f, 0xd3, 0x71,
        0x24, 0x5d, 0xfe, 0x08,
        0x21, 0x4e, 0xf4, 0x4d,
        0x09, 0x01, 0x01, 0x00,
        0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00,
        0xcc, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00,
        0xf0, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00,
        0x06, 0x06, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x08
    };
    BDBG_MSG(("\nTest 3 - SVPHDI_ReadInfoNSK"));

    /* input IMPOSED_KEY*/
    command.command = INPUT_IMPOSED_KEY_WITH_SECRET_KEY;
    command.control = 0;
    command.data_length = 40;
    command.data = ImposedKey;
    command.direction = NSK_WRITE_CMD;

    if (Wrapper_ExecuteCmd(0, &command)) {
        BDBG_MSG(("\nCan't run tests number 1 - pre-conditions problem (1) - exiting"));
        return;
    }

    command.command = INPUT_CSL;
    command.control = 0x601C8808;			/*control block: length = 0x50, isOdd = 0, key type = 1 (Imposed key), don't use NSA but ESA */
    command.data_length = 112;
    command.data = csl;
    command.direction = NSK_WRITE_CMD;

    if (Wrapper_ExecuteCmd(0, &command)) {
        BDBG_MSG(("\nCan't run tests number 1 - pre-conditions problem (2) - exiting"));
        return;
    }

    /*read the status:*/
    /*test 1: Proper data*/
    BSVP_ReadInfoNSKTest(NSK_STATUS_OK,&testNum,0,NSK_ERR_FLAG | NSK_CTRL_FLAG,&info);
    /*test 2: Bad instance*/
    BSVP_ReadInfoNSKTest(NSK_INVALID_INSTANCE,&testNum,1,NSK_ERR_FLAG,&info);
    /*test 4: Bad info type*/
    BSVP_ReadInfoNSKTest(NSK_INVALID_INFO_TYPE,&testNum,0,0x10,&info);
    /*test 5: Bad info type*/
    BSVP_ReadInfoNSKTest(NSK_STATUS_OK,&testNum,0,0,&info);

    /*test 6: Proper data - error, warning, ctrl & status*/
    /*pre-action: input bad csl*/

    command.command = INPUT_CSL ;
    command.control = 0x601C8808;			/*control block: length = 0x50, isOdd = 0, key type = 1 (Imposed key), don't use NSA but ESA */
    command.data_length = 112;
    command.data = invalid_csl;
    command.direction = NSK_WRITE_CMD;
    if (Wrapper_ExecuteCmd(0,&command) == NSK_STATUS_ERROR)
    {
        BDBG_MSG(("\nCan't run tests number 6 - pre-conditions problem (3) - exiting"));
        return;
    }

    BSVP_ReadInfoNSKTest(NSK_STATUS_OK,&testNum,0,
    		NSK_ERR_FLAG | NSK_WARNING_FLAG | NSK_CTRL_FLAG | NSK_STATUS_FLAG,
    		&info);

    return;
}

void BSVP_HarmTest11a(void)
{
    NSK_CMD_BLOCK nsk_cmd;

    static unsigned char wrong_csl[112]=
    {
        0x8A, 0x73, 0xA5, 0x13,
        0xC0, 0x53, 0xBE, 0x92,
        0x04, 0xF9, 0xC4, 0x59,
        0x7E, 0xC1, 0x21, 0x43,
        0x95, 0x89, 0xAF, 0x57,
        0xDD, 0xFE, 0x5E, 0x87,
        0x09, 0x01, 0x01, 0x00,
        0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00,
        0xCC, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00,
        0xF0, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00,
        0x06, 0x08, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x08
    };

    static unsigned char blecm[48] = 
    {
        0xe6, 0x57, 0x10, 0x50,
        0x63, 0x56, 0x5c, 0x56,
        0x64, 0x8e, 0xc6, 0x0d,
        0x0e, 0x9e, 0xac, 0xca,
        0x20, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00,
        0xde, 0x49, 0x60, 0x76,
        0x21, 0x82, 0x9a, 0x04,
        0xb1, 0x75, 0x02, 0x5a,
        0x9f, 0xb8, 0xe0, 0xcb,
        0xfd, 0x75, 0x7a, 0x01,
        0x16, 0x4c, 0x91, 0xcf
    };

    /* Set Command Id. */                
    nsk_cmd.command = INPUT_IMPOSED_KEY_WITH_SECRET_KEY;
    nsk_cmd.control = 0x0;
    nsk_cmd.data = ImposedKey;
    nsk_cmd.data_length = 40;
    nsk_cmd.direction = NSK_WRITE_CMD;
    Wrapper_ExecuteCmd(0, &nsk_cmd);

    HDIHAL_DumpFlags();

    /* Set Command Id. */                
    nsk_cmd.command = INPUT_CSL;
    nsk_cmd.control = 0x601C8808;
    nsk_cmd.data = wrong_csl;
    nsk_cmd.data_length = 112;
    nsk_cmd.direction = NSK_WRITE_CMD;
    Wrapper_ExecuteCmd(0, &nsk_cmd);

    HDIHAL_DumpFlags();

    /* Set Command Id. */                
    nsk_cmd.command = INPUT_BLECM;
    nsk_cmd.control = 0x20000000;
    nsk_cmd.data = blecm;
    nsk_cmd.data_length = 48;
    nsk_cmd.direction = NSK_WRITE_CMD;
    Wrapper_ExecuteCmd(0, &nsk_cmd);

    HDIHAL_DumpFlags();

    /* Set Command Id. */                
    nsk_cmd.command = FORCE_KTE;
    nsk_cmd.control = 0;
    nsk_cmd.data = NULL;
    nsk_cmd.data_length = 0;
    nsk_cmd.direction = NSK_NODATA_CMD;
    Wrapper_ExecuteCmd(0, &nsk_cmd);

    HDIHAL_DumpFlags();
    return;
}

void BSVP_HarmTest11b(void)
{
    NSK_CMD_BLOCK nsk_cmd;

    static unsigned char csl[112] = 
    {
        0x6D, 0x14, 0xE9, 0xC8,
        0xC5, 0x47, 0xD9, 0xD8,
        0xD3, 0x96, 0x36, 0xD5,
        0xF9, 0x2C, 0x12, 0x39,
        0xCE, 0xCB, 0x8C, 0x41,
        0x4D, 0xEA, 0x25, 0x7A,
        0x09, 0x01, 0x01, 0x00,
        0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00,
        0xCC, 0x10, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00,
        0xF0, 0x00, 0x00, 0x00,
        0xFF, 0xFF, 0xFF, 0x00,
        0x06, 0x06, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x08
    };
    static unsigned char blecm[48] = 
    {
        0xe6, 0x57, 0x10, 0x50,
        0x63, 0x56, 0x5c, 0x56,
        0x64, 0x8e, 0xc6, 0x0d,
        0x0e, 0x9e, 0xac, 0xca,
        0x20, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00,
        0xde, 0x49, 0x60, 0x76,
        0x21, 0x82, 0x9a, 0x04,
        0xb1, 0x75, 0x02, 0x5a,
        0x9f, 0xb8, 0xe0, 0xcb,
        0xfd, 0x75, 0x7a, 0x01,
        0x16, 0x4c, 0x91, 0xcf
    };

    /* Set Command Id. */                
    nsk_cmd.command = INPUT_CSL;
    nsk_cmd.control = 0x601C8808;
    nsk_cmd.data = csl;
    nsk_cmd.data_length = 112;
    nsk_cmd.direction = NSK_WRITE_CMD;
    Wrapper_ExecuteCmd(0, &nsk_cmd);

    HDIHAL_DumpFlags();

    /* Set Command Id. */                
    nsk_cmd.command = INPUT_BLECM;
    nsk_cmd.control = 0x20000000;
    nsk_cmd.data = blecm;
    nsk_cmd.data_length = 48;
    nsk_cmd.direction = NSK_WRITE_CMD;
    Wrapper_ExecuteCmd(0, &nsk_cmd);

    HDIHAL_DumpFlags();

    /* Set Command Id. */                
    nsk_cmd.command = FORCE_KTE;
    nsk_cmd.control = 0;
    nsk_cmd.data = NULL;
    nsk_cmd.data_length = 0;
    nsk_cmd.direction = NSK_NODATA_CMD;
    Wrapper_ExecuteCmd(0, &nsk_cmd);

    HDIHAL_DumpFlags();
    return;
}

void BSVP_HarmTest12a(void)
{
    NSK_CMD_BLOCK nsk_cmd;

    static unsigned char csl[112] = 
    {
        0x6D, 0x14, 0xE9, 0xC8,
        0xC5, 0x47, 0xD9, 0xD8,
        0xD3, 0x96, 0x36, 0xD5,
        0xF9, 0x2C, 0x12, 0x39,
        0xCE, 0xCB, 0x8C, 0x41,
        0x4D, 0xEA, 0x25, 0x7A,
        0x09, 0x01, 0x01, 0x00,
        0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00,
        0xCC, 0x10, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00,
        0xF0, 0x00, 0x00, 0x00,
        0xFF, 0xFF, 0xFF, 0x00,
        0x06, 0x06, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x08
    };

    static unsigned char wrong_blecm[48] = 
    {
        0x04, 0xF9, 0xEF, 0xC3,
        0x5B, 0xD8, 0xA2, 0x51,
        0x9E, 0x3F, 0x95, 0x6C,
        0x57, 0xAA, 0x17, 0x47,
        0x20, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00,
        0xD5, 0x25, 0xFD, 0x5C,
        0x5C, 0x36, 0xBD, 0xF9,
        0xBB, 0x52, 0xD1, 0x3E,
        0x8C, 0x2E, 0x37, 0x15,
        0x3C, 0x3E, 0x06, 0x18,
        0xFE, 0x27, 0x34, 0x77
    };

    /* Set Command Id. */                
    nsk_cmd.command = INPUT_IMPOSED_KEY_WITH_SECRET_KEY;
    nsk_cmd.control = 0x0;
    nsk_cmd.data = ImposedKey;
    nsk_cmd.data_length = 40;
    nsk_cmd.direction = NSK_WRITE_CMD;
    Wrapper_ExecuteCmd(0, &nsk_cmd);

    HDIHAL_DumpFlags();

    /* Set Command Id. */                
    nsk_cmd.command = INPUT_CSL;
    nsk_cmd.control = 0x601C8808;
    nsk_cmd.data = csl;
    nsk_cmd.data_length = 112;
    nsk_cmd.direction = NSK_WRITE_CMD;
    Wrapper_ExecuteCmd(0, &nsk_cmd);

    HDIHAL_DumpFlags();

    /* Set Command Id. */                
    nsk_cmd.command = INPUT_BLECM;
    nsk_cmd.control = 0x20000000;
    nsk_cmd.data = wrong_blecm;
    nsk_cmd.data_length = 48;
    nsk_cmd.direction = NSK_WRITE_CMD;
    Wrapper_ExecuteCmd(0, &nsk_cmd);

    HDIHAL_DumpFlags();

    /* Set Command Id. */                
    nsk_cmd.command = FORCE_KTE;
    nsk_cmd.control = 0;
    nsk_cmd.data = NULL;
    nsk_cmd.data_length = 0;
    nsk_cmd.direction = NSK_NODATA_CMD;
    Wrapper_ExecuteCmd(0, &nsk_cmd);

    HDIHAL_DumpFlags();
    return;
}

void BSVP_HarmTest12b(void)
{
    NSK_CMD_BLOCK nsk_cmd;
#if 0
    static unsigned char csl[112] = 
    {
        0x6D, 0x14, 0xE9, 0xC8,
        0xC5, 0x47, 0xD9, 0xD8,
        0xD3, 0x96, 0x36, 0xD5,
        0xF9, 0x2C, 0x12, 0x39,
        0xCE, 0xCB, 0x8C, 0x41,
        0x4D, 0xEA, 0x25, 0x7A,
        0x09, 0x01, 0x01, 0x00,
        0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00,
        0xCC, 0x10, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00,
        0xF0, 0x00, 0x00, 0x00,
        0xFF, 0xFF, 0xFF, 0x00,
        0x06, 0x06, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x08
    };
#endif
    static unsigned char blecm[48] = 
    {
        0xe6, 0x57, 0x10, 0x50,
        0x63, 0x56, 0x5c, 0x56,
        0x64, 0x8e, 0xc6, 0x0d,
        0x0e, 0x9e, 0xac, 0xca,
        0x20, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00,
        0xde, 0x49, 0x60, 0x76,
        0x21, 0x82, 0x9a, 0x04,
        0xb1, 0x75, 0x02, 0x5a,
        0x9f, 0xb8, 0xe0, 0xcb,
        0xfd, 0x75, 0x7a, 0x01,
        0x16, 0x4c, 0x91, 0xcf
    };

    /* Set Command Id. */                
    nsk_cmd.command = INPUT_BLECM;
    nsk_cmd.control = 0x20000000;
    nsk_cmd.data = blecm;
    nsk_cmd.data_length = 48;
    nsk_cmd.direction = NSK_WRITE_CMD;
    Wrapper_ExecuteCmd(0, &nsk_cmd);

    HDIHAL_DumpFlags();

    /* Set Command Id. */                
    nsk_cmd.command = FORCE_KTE;
    nsk_cmd.control = 0;
    nsk_cmd.data = NULL;
    nsk_cmd.data_length = 0;
    nsk_cmd.direction = NSK_NODATA_CMD;
    Wrapper_ExecuteCmd(0, &nsk_cmd);

    HDIHAL_DumpFlags();
    return;
}

void BSVP_HarmTest14(void)
{
    NSK_CMD_BLOCK command;
    NSK_INFO_REGS NSKstat;

    static unsigned char invalid_csl[112] = 
    {
        0xba, 0x8a, 0x5d, 0x11,
        0x14, 0x44, 0xc6, 0x0a,
        0x81, 0x99, 0x20, 0xb6,
        0xfa, 0x5f, 0xd3, 0x71,
        0x24, 0x5d, 0xfe, 0x08,
        0x21, 0x4e, 0xf4, 0x4d,
        0x09, 0x01, 0x01, 0x00,
        0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00,
        0xcc, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00,
        0xf0, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00,
        0x06, 0x06, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x08
    };    
    BDBG_MSG(("\nTest 14 - Invalid CSL"));

    /* input IMPOSED_KEY*/
    command.command = INPUT_IMPOSED_KEY_WITH_SECRET_KEY;
    command.control = 0;
    command.data_length = 40;
    command.data = ImposedKey;
    command.direction = NSK_WRITE_CMD;

    if (Wrapper_ExecuteCmd(0, &command))
    {
        SVPHDI_ReadInfoNSK(0,NSK_ERR_FLAG,&NSKstat);

        BDBG_MSG(("\nINPUT_IMPOSED_KEY_WITH_SECRET_KEY failed - exiting"));
        return;
    }
    else
    {
        BDBG_MSG(("\nINPUT_IMPOSED_KEY_WITH_SECRET_KEY succeed"));
    }
    /*send invalid CSL*/
    command.command = INPUT_CSL ;
    command.control = 0x601C8808;			/*control block: length = 0x50, isOdd = 0, key type = 1 (Imposed key), don't use NSA but ESA */
    command.data_length = 112;
    command.data = invalid_csl;
    command.direction = NSK_WRITE_CMD;

    if (Wrapper_ExecuteCmd(0, &command))
    {
        SVPHDI_ReadInfoNSK(0,NSK_ERR_FLAG,&NSKstat);
        BDBG_MSG(("\nINPUT_CSL failed - test passed"));
    }
    else
    {
        BDBG_MSG(("\nINPUT_CSL succeed - test failed"));
        return;
    }

    return;
}


void BSVP_HarmTest15(void)
{
    NSK_CMD_BLOCK command;
    NSK_INFO_REGS NSKstat;

    static unsigned char csl[112]=
    {
        0x6D, 0x14, 0xE9, 0xC8,
        0xC5, 0x47, 0xD9, 0xD8,
        0xD3, 0x96, 0x36, 0xD5,
        0xF9, 0x2C, 0x12, 0x39,
        0xCE, 0xCB, 0x8C, 0x41,
        0x4D, 0xEA, 0x25, 0x7A,
        0x09, 0x01, 0x01, 0x00,
        0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00,
        0xCC, 0x10, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00,
        0xF0, 0x00, 0x00, 0x00,
        0xFF, 0xFF, 0xFF, 0x00,
        0x06, 0x06, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x08
    };	
    static unsigned char invalid_blecm[112]=
    {
        0xe6, 0x57, 0x10, 0x50,
        0x63, 0x34, 0x45, 0x56,
        0x64, 0x8e, 0xc6, 0x0d,
        0x0e, 0x9e, 0xac, 0xca,
        0x20, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00,
        0xde, 0x49, 0x60, 0x76,
        0x21, 0x82, 0x9a, 0x04,
        0xb1, 0x75, 0x02, 0x5a,
        0x9f, 0xb8, 0xe0, 0xcb,
        0xfd, 0x75, 0x7a, 0x01,
        0x16, 0x4c, 0x91, 0xcf
    };
    BDBG_MSG(("\nTest 15 - Invalid BLECM"));

    /* input IMPOSED_KEY*/
    command.command = INPUT_IMPOSED_KEY_WITH_SECRET_KEY;
    command.control = 0;
    command.data_length = 40;
    command.data = ImposedKey;
    command.direction = NSK_WRITE_CMD;

    if (Wrapper_ExecuteCmd(0, &command))
    {
        SVPHDI_ReadInfoNSK(0,NSK_ERR_FLAG,&NSKstat);

        BDBG_MSG(("\nINPUT_IMPOSED_KEY_WITH_SECRET_KEY failed - exiting"));
        return;
    }
    else
    {
        BDBG_MSG(("\nINPUT_IMPOSED_KEY_WITH_SECRET_KEY succeed"));
    }
    /*send CSL*/
    command.command = INPUT_CSL ;
    command.control = 0x601C8808;			/*control block: length = 0x50, isOdd = 0, key type = 1 (Imposed key), don't use NSA but ESA */
    command.data_length = 112;
    command.data = csl;
    command.direction = NSK_WRITE_CMD;

    if (Wrapper_ExecuteCmd(0, &command))
    {
        SVPHDI_ReadInfoNSK(0,NSK_ERR_FLAG,&NSKstat);

        BDBG_MSG(("\nINPUT_CSL failed - exiting"));
        return;
    }
    else
    {
        BDBG_MSG(("\nINPUT_CSL succeed"));
    }

    /*send blecm*/
    command.command = INPUT_BLECM ;
    command.control = 0x20000000;		/*lengt = 32 (0x20), isOdd = 0.*/
    command.data_length = 48;		/*32- blecm+16 cbcmac*/
    command.data = invalid_blecm;
    command.direction = NSK_WRITE_CMD;

    if (Wrapper_ExecuteCmd(0, &command))
    {
        SVPHDI_ReadInfoNSK(0,NSK_ERR_FLAG,&NSKstat);
        SVPHDI_ReadInfoNSK(0,NSK_WARNING_FLAG,&NSKstat);
        BDBG_MSG(("\nINPUT_BLECM failed - test passed"));
    }
    else
    {
        BDBG_MSG(("\nINPUT_BLECM succeed"));
        return;
    }

    return;
}


void BSVP_HarmTest16(void)
{

    NSK_CMD_BLOCK command;
    NSK_INFO_REGS NSKstat;

    static unsigned char InvalidPrivateKey[128] = 
    {
        0xa0, 0xc1, 0x89, 0xbc,
        0x56, 0x91, 0xfb, 0x7d,
        0x5e, 0xb3, 0x90, 0xe1,
        0xdb, 0x5e, 0x9c, 0x27,
        0x98, 0xbe, 0xda, 0xb1,
        0x41, 0x4f, 0x7a, 0xad,
        0x5e, 0x0f, 0xee, 0x0e,
        0x7a, 0x1e, 0x1f, 0x6b,
        0x4d, 0xf8, 0x06, 0x90,
        0xb1, 0x9a, 0x81, 0x2b,
        0x17, 0x48, 0x72, 0x7c,
        0x4c, 0x0e, 0xd7, 0x8d,
        0x86, 0xac, 0x49, 0xb5,
        0x40, 0xa5, 0xde, 0xcf,
        0xb9, 0x74, 0x08, 0xc9,
        0x44, 0xe5, 0x82, 0x30,
        0xf3, 0x48, 0x30, 0x24,
        0x5e, 0xb9, 0xc0, 0x67,
        0xee, 0x2f, 0xf1, 0x74,
        0xe0, 0x4e, 0xb2, 0xbf,
        0x67, 0xa3, 0x4e, 0xeb,
        0xa1, 0xdd, 0x2f, 0x6d,
        0x01, 0x9b, 0xcd, 0xb1,
        0x1c, 0x03, 0x5b, 0x5d,
        0xd5, 0xd1, 0x5a, 0x5f,
        0xbd, 0x7f, 0x05, 0x22,
        0x60, 0xf2, 0x80, 0xa0,
        0xf5, 0xb0, 0xfd, 0xa7,
        0x5d, 0x21, 0x22, 0x74,
        0xdd, 0x79, 0x4b, 0x90,
        0x72, 0xb1, 0x08, 0xbc,
        0x4f, 0x4d, 0x86, 0x8c	
    };
    BDBG_MSG(("\nTest 16 - Invalid private key"));

    /*input invalid private key*/
    command.command = WRITE_PRIVATE_KEY_SIGNATURE;
    command.control = 0;
    command.data_length = 16;
    command.data = PkCBCMAC__1;
    command.direction = NSK_WRITE_CMD;

    if (Wrapper_ExecuteCmd(0, &command))
    {
        SVPHDI_ReadInfoNSK(0,NSK_ERR_FLAG,&NSKstat);
        BDBG_MSG(("\nWRITE_PRIVATE_KEY_SIGNATURE failed with error 0x%X 0x%X- exiting", NSKstat.err[0], NSKstat.err[1]));
        return;
    }
    else
    {
        BDBG_MSG(("\nWRITE_PRIVATE_KEY_SIGNATURE succeed"));
    }

    command.command = INPUT_PRIVATE_KEY;
    command.control = 0;
    command.data_length =128;
    command.data = InvalidPrivateKey;
    command.direction = NSK_WRITE_CMD;

    if (Wrapper_ExecuteCmd(0, &command))
    {
        BDBG_MSG(("\nINPUT_PRIVATE_KEY failed - test passed"));
    }
    else
    {
        BDBG_MSG(("\nINPUT_PRIVATE_KEY succeed - test failed"));
        return;
    }

    /*input private key*/
    command.command = WRITE_PRIVATE_KEY_SIGNATURE;
    command.control = 0;
    command.data_length = 16;
    command.data = PkCBCMAC__1;
    command.direction = NSK_WRITE_CMD;

    if (Wrapper_ExecuteCmd(0, &command))
    {
        SVPHDI_ReadInfoNSK(0,NSK_ERR_FLAG,&NSKstat);
        BDBG_MSG(("\nWRITE_PRIVATE_KEY_SIGNATURE failed with error 0x%X 0x%X- exiting", NSKstat.err[0], NSKstat.err[1]));
        return;
    }
    else
    {
        BDBG_MSG(("\nWRITE_PRIVATE_KEY_SIGNATURE succeed"));
    }

    command.command = INPUT_PRIVATE_KEY;
    command.control = 0;
    command.data_length = 128;
    command.data = PrivateKey__1;
    command.direction = NSK_WRITE_CMD;

    if (Wrapper_ExecuteCmd(0, &command))
    {
        SVPHDI_ReadInfoNSK(0,NSK_ERR_FLAG,&NSKstat);
        BDBG_MSG(("\nINPUT_PRIVATE_KEY failed with error 0x%X 0x%X- exiting", NSKstat.err[0], NSKstat.err[1]));
        return;
    }
    else
    {
        BDBG_MSG(("\nINPUT_PRIVATE_KEY succeed"));
    }

    return;
}

void BSVP_HarmTest21(void)
{
    NSK_CMD_BLOCK nsk_cmd;

    static unsigned char csl[112] = 
    {
        0x6D, 0x14, 0xE9, 0xC8,
        0xC5, 0x47, 0xD9, 0xD8,
        0xD3, 0x96, 0x36, 0xD5,
        0xF9, 0x2C, 0x12, 0x39,
        0xCE, 0xCB, 0x8C, 0x41,
        0x4D, 0xEA, 0x25, 0x7A,
        0x09, 0x01, 0x01, 0x00,
        0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00,
        0xCC, 0x10, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00,
        0xF0, 0x00, 0x00, 0x00,
        0xFF, 0xFF, 0xFF, 0x00,
        0x06, 0x06, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x08
    };
    static unsigned char blecm[48] = 
    {

/*    
0x8E, 0x25, 0x6E, 0x1A,
0x7B, 0xF6, 0xA3, 0xF9,
0x6A, 0x0F, 0x89, 0x2A,
0xBC, 0x37, 0x12, 0xD8,
0x20, 0x00, 0x00, 0x00,
0x00, 0x00, 0x00, 0x00,
0xCE, 0xD1, 0xDD, 0x56,
0x86, 0x02, 0x34, 0x4C,
0xBD, 0x25, 0xDB, 0x0D,
0xB9, 0x02, 0x19, 0xAA,
0x6A, 0xC3, 0xED, 0x74,
0x11, 0x23, 0x04, 0xF2
*/
    
        0xe6, 0x57, 0x10, 0x50,
        0x63, 0x56, 0x5c, 0x56,
        0x64, 0x8e, 0xc6, 0x0d,
        0x0e, 0x9e, 0xac, 0xca,
        0x20, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00,
        0xde, 0x49, 0x60, 0x76,
        0x21, 0x82, 0x9a, 0x04,
        0xb1, 0x75, 0x02, 0x5a,
        0x9f, 0xb8, 0xe0, 0xcb,
        0xfd, 0x75, 0x7a, 0x01,
        0x16, 0x4c, 0x91, 0xcf        
        
    };

    /* Set Command Id. */                
    nsk_cmd.command = INPUT_IMPOSED_KEY_WITH_SECRET_KEY;
    nsk_cmd.control = 0x0;
    nsk_cmd.data = ImposedKey;
    nsk_cmd.data_length = 40;
    nsk_cmd.direction = NSK_WRITE_CMD;
    Wrapper_ExecuteCmd(0, &nsk_cmd);

    HDIHAL_DumpFlags();

    /* Set Command Id. */                
    nsk_cmd.command = INPUT_CSL;
    nsk_cmd.control = 0x601C8808;
    nsk_cmd.data = csl;
    nsk_cmd.data_length = 112;
    nsk_cmd.direction = NSK_WRITE_CMD;
    Wrapper_ExecuteCmd(0, &nsk_cmd);

    HDIHAL_DumpFlags();

    /* Set Command Id. */                
    nsk_cmd.command = INPUT_BLECM;
    nsk_cmd.control = 0x20000000;
    nsk_cmd.data = blecm;
    nsk_cmd.data_length = 48;
    nsk_cmd.direction = NSK_WRITE_CMD;
    Wrapper_ExecuteCmd(0, &nsk_cmd);

    HDIHAL_DumpFlags();

    /* Set Command Id. */                
    nsk_cmd.command = FORCE_KTE;
    nsk_cmd.control = 0;
    nsk_cmd.data = NULL;
    nsk_cmd.data_length = 0;
    nsk_cmd.direction = NSK_NODATA_CMD;
    Wrapper_ExecuteCmd(0, &nsk_cmd);

    HDIHAL_DumpFlags();
    return;
}

void BSVP_HarmTestEcmInit(void)
{
    NSK_CMD_BLOCK nsk_cmd;


    unsigned char aRootV[4] = {0x00, 0x30, 0x1f, 0x5e};
    unsigned char HeadendV[4] = {0x00, 0x27, 0xa0, 0xcc};
#if 0
    static unsigned char csl[112] = 
    {
        0x6D, 0x14, 0xE9, 0xC8,
        0xC5, 0x47, 0xD9, 0xD8,
        0xD3, 0x96, 0x36, 0xD5,
        0xF9, 0x2C, 0x12, 0x39,
        0xCE, 0xCB, 0x8C, 0x41,
        0x4D, 0xEA, 0x25, 0x7A,
        0x09, 0x01, 0x01, 0x00,
        0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00,
        0xCC, 0x10, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00,
        0xF0, 0x00, 0x00, 0x00,
        0xFF, 0xFF, 0xFF, 0x00,
        0x06, 0x06, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x08
    };
#endif
    static unsigned char blecm[48] = 
    {
        0xe6, 0x57, 0x10, 0x50,
        0x63, 0x56, 0x5c, 0x56,
        0x64, 0x8e, 0xc6, 0x0d,
        0x0e, 0x9e, 0xac, 0xca,
        0x20, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00,
        0xde, 0x49, 0x60, 0x76,
        0x21, 0x82, 0x9a, 0x04,
        0xb1, 0x75, 0x02, 0x5a,
        0x9f, 0xb8, 0xe0, 0xcb,
        0xfd, 0x75, 0x7a, 0x01,
        0x16, 0x4c, 0x91, 0xcf
    };
    HDIHAL_DumpFlags();        

    /* Set Command Id. */                
    nsk_cmd.command = WRITE_HW_SIGNATURE;
    nsk_cmd.control = 0;
    nsk_cmd.data = HwCBCMAC__1;
    nsk_cmd.data_length = 16;
    nsk_cmd.direction = NSK_WRITE_CMD;
    Wrapper_ExecuteCmd(0, &nsk_cmd);

    HDIHAL_DumpFlags();

    /* Set Command Id. */                
    nsk_cmd.command = INPUT_HW_SIGNATURE;
    nsk_cmd.control = 0;
    nsk_cmd.data = HwSignature__1;
    nsk_cmd.data_length = 256;
    nsk_cmd.direction = NSK_WRITE_CMD;
    Wrapper_ExecuteCmd(0, &nsk_cmd);

    HDIHAL_DumpFlags();

    /* Set Command Id. */                
    nsk_cmd.command = INPUT_CONFIGURATION;
    nsk_cmd.control = 0;
    nsk_cmd.data = ConfigData__1;
    nsk_cmd.data_length = 256;
    nsk_cmd.direction = NSK_WRITE_CMD;
    Wrapper_ExecuteCmd(0, &nsk_cmd);

    HDIHAL_DumpFlags();

    /* Set Command Id. */                
    nsk_cmd.command = WRITE_HW_SIGNATURE;
    nsk_cmd.control = 0;
    nsk_cmd.data = HwCBCMAC__2;
    nsk_cmd.data_length = 16;
    nsk_cmd.direction = NSK_WRITE_CMD;
    Wrapper_ExecuteCmd(0, &nsk_cmd);

    HDIHAL_DumpFlags();

    /* Set Command Id. */                
    nsk_cmd.command = WRITE_V;
    nsk_cmd.control = 0;
    nsk_cmd.data = NdsV;
    nsk_cmd.data_length = 4;
    nsk_cmd.direction = NSK_WRITE_CMD;
    Wrapper_ExecuteCmd(0, &nsk_cmd);

    HDIHAL_DumpFlags();

    /* Set Command Id. */                
    nsk_cmd.command = INPUT_HW_SIGNATURE;
    nsk_cmd.control = 0;
    nsk_cmd.data = HwSignature__2;
    nsk_cmd.data_length = 256;
    nsk_cmd.direction = NSK_WRITE_CMD;
    Wrapper_ExecuteCmd(0, &nsk_cmd);

    HDIHAL_DumpFlags();

    /* Set Command Id. */                
    nsk_cmd.command = START_VERIFICATION_CHAIN;
    nsk_cmd.control = 0x20;
    nsk_cmd.data = RootModulus;
    nsk_cmd.data_length = 256;
    nsk_cmd.direction = NSK_WRITE_CMD;
    Wrapper_ExecuteCmd(0, &nsk_cmd);

    HDIHAL_DumpFlags();

    /* Set Command Id. */                
    nsk_cmd.command = WRITE_SVP_MODE;
    nsk_cmd.control = 0x0;
    nsk_cmd.data = NULL;
    nsk_cmd.data_length = 0;
    nsk_cmd.direction = NSK_NODATA_CMD;
    Wrapper_ExecuteCmd(0, &nsk_cmd);

    HDIHAL_DumpFlags();

    /* Set Command Id. */                
    nsk_cmd.command = WRITE_V;
    nsk_cmd.control = 0x0;
    nsk_cmd.data = aRootV;
    nsk_cmd.data_length = 4;
    nsk_cmd.direction = NSK_WRITE_CMD;
    Wrapper_ExecuteCmd(0, &nsk_cmd);

    HDIHAL_DumpFlags();

    /* Set Command Id. */                
    nsk_cmd.command = INPUT_ASYMMETRIC_CERTIFICATE;
    nsk_cmd.control = 0x10;
    nsk_cmd.data = Certificate__1;
    nsk_cmd.data_length = 256;
    nsk_cmd.direction = NSK_WRITE_CMD;
    Wrapper_ExecuteCmd(0, &nsk_cmd);

    HDIHAL_DumpFlags();

    /* Set Command Id. */                
    nsk_cmd.command = WRITE_V;
    nsk_cmd.control = 0x0;
    nsk_cmd.data = HeadendV;
    nsk_cmd.data_length = 4;
    nsk_cmd.direction = NSK_WRITE_CMD;
    Wrapper_ExecuteCmd(0, &nsk_cmd);

    HDIHAL_DumpFlags();

    /* Set Command Id. */                
    nsk_cmd.command = INPUT_ASYMMETRIC_CERTIFICATE;
    nsk_cmd.control = 0x10;
    nsk_cmd.data = Certificate__2;
    nsk_cmd.data_length = 256;
    nsk_cmd.direction = NSK_WRITE_CMD;
    Wrapper_ExecuteCmd(0, &nsk_cmd);

    HDIHAL_DumpFlags();

    /* Set Command Id. */                
    nsk_cmd.command = VERIFY_SELF_CERTIFICATE;
    nsk_cmd.control = 0x0;
    nsk_cmd.data = NULL;
    nsk_cmd.data_length = 0;
    nsk_cmd.direction = NSK_NODATA_CMD;
    Wrapper_ExecuteCmd(0, &nsk_cmd);

    HDIHAL_DumpFlags();

    /* Set Command Id. */                
    nsk_cmd.command = WRITE_PRIVATE_KEY_SIGNATURE;
    nsk_cmd.control = 0x0;
    nsk_cmd.data = PkCBCMAC__1;
    nsk_cmd.data_length = 16;
    nsk_cmd.direction = NSK_WRITE_CMD;
    Wrapper_ExecuteCmd(0, &nsk_cmd);

    HDIHAL_DumpFlags();

    /* Set Command Id. */                
    nsk_cmd.command = INPUT_PRIVATE_KEY;
    nsk_cmd.control = 0x0;
    nsk_cmd.data = PrivateKey__1;
    nsk_cmd.data_length = 128;
    nsk_cmd.direction = NSK_WRITE_CMD;
    Wrapper_ExecuteCmd(0, &nsk_cmd);

    HDIHAL_DumpFlags();

    /* Set Command Id. */                
    nsk_cmd.command = INPUT_IMPOSED_KEY_WITH_SECRET_KEY;
    nsk_cmd.control = 0x0;
    nsk_cmd.data = ImposedKey;
    nsk_cmd.data_length = 40;
    nsk_cmd.direction = NSK_WRITE_CMD;
    Wrapper_ExecuteCmd(0, &nsk_cmd);

    HDIHAL_DumpFlags();

    /* Set Command Id. */                
    nsk_cmd.command = INPUT_BLECM;
    nsk_cmd.control = 0x20000000;
    nsk_cmd.data = blecm;
    nsk_cmd.data_length = 48;
    nsk_cmd.direction = NSK_WRITE_CMD;
    Wrapper_ExecuteCmd(0, &nsk_cmd);

    HDIHAL_DumpFlags();

    /* Set Command Id. */                
    nsk_cmd.command = FORCE_KTE;
    nsk_cmd.control = 0;
    nsk_cmd.data = NULL;
    nsk_cmd.data_length = 0;
    nsk_cmd.direction = NSK_NODATA_CMD;
    Wrapper_ExecuteCmd(0, &nsk_cmd);

    HDIHAL_DumpFlags();

    return;
}

void BSVP_HarmTestEcmKeys(int ecm)
{
    NSK_CMD_BLOCK nsk_cmd;

    static unsigned char blecm[12][48] = 
    {
        {
            0xC8, 0xA0, 0x10, 0x0D,
            0xF6, 0xB0, 0x42, 0x61,
            0x43, 0x09, 0x60, 0x48,
            0xE4, 0x8F, 0x62, 0x7C,
            0x20, 0x00, 0x00, 0x00,
            0x00, 0x00, 0x00, 0x00,
            0xF0, 0xB4, 0x3B, 0x5A,
            0x93, 0xC4, 0x04, 0xB6,
            0xC5, 0xB8, 0xFC, 0x2E,
            0xD8, 0xCF, 0x2B, 0x8A,
            0x27, 0x9D, 0xA2, 0x37,
            0x5A, 0x9B, 0x24, 0xAE
        },
        {
            0x5D, 0x63, 0xF9, 0xCB,
            0xBC, 0x60, 0xA4, 0x5D,
            0x0E, 0xEC, 0x7C, 0x6D,
            0x61, 0xE8, 0xE8, 0x49,
            0x20, 0x00, 0x00, 0x00,
            0x00, 0x00, 0x00, 0x00,
            0x0A, 0x93, 0xA7, 0x5E,
            0x49, 0xE3, 0x68, 0x6D,
            0x01, 0x13, 0x1A, 0xBD,
            0x9A, 0xCF, 0xBB, 0x30,
            0x6E, 0xC7, 0xE0, 0x0A,
            0x7C, 0xE0, 0xD0, 0xE8
        },
        {
            0x88, 0x9E, 0xA7, 0xC5,
            0xF2, 0x7D, 0x21, 0x1A,
            0x05, 0x00, 0x10, 0x13,
            0xFF, 0x40, 0x4A, 0xF4,
            0x20, 0x00, 0x00, 0x00,
            0x00, 0x00, 0x00, 0x00,
            0x6C, 0xA5, 0x57, 0xFB,
            0x2D, 0x2C, 0x39, 0x9C,
            0x4B, 0xE7, 0x10, 0xC3,
            0xC2, 0xDE, 0x49, 0xFB,
            0xD0, 0xB1, 0x49, 0x92,
            0xBF, 0xD4, 0x5A, 0x46
        },
        {
            0x55, 0x4F, 0xFA, 0xDF,
            0xBA, 0x3A, 0x66, 0x18,
            0x98, 0xD2, 0x41, 0x87,
            0xDE, 0xD7, 0x44, 0x27,
            0x20, 0x00, 0x00, 0x00,
            0x00, 0x00, 0x00, 0x00,
            0x67, 0xCB, 0x50, 0x47,
            0xB5, 0x28, 0x7B, 0xDD,
            0x98, 0xCF, 0xAE, 0xA9,
            0xBF, 0xFF, 0x50, 0xFA,
            0x3C, 0x7B, 0x38, 0x03,
            0x8F, 0x1A, 0x74, 0x3F
        },

        /* For test 627 and 628 */
        {
            0xFE, 0x2E, 0x72, 0x7E,
            0x77, 0xC7, 0x09, 0xAF,
            0x17, 0x9E, 0xBF, 0x5E,
            0x80, 0x63, 0x51, 0x08,
            0x20, 0x00, 0x00, 0x00,
            0x00, 0x00, 0x00, 0x00,
            0x44, 0x0D, 0xDC, 0x53,
            0xF8, 0xFB, 0xE2, 0xCA,
            0x17, 0xEF, 0x47, 0x29,
            0x73, 0x7D, 0x02, 0x77,
            0xFE, 0x99, 0x41, 0x2D,
            0xDA, 0x81, 0xBC, 0x32
        },
        {
            0xF4, 0xBF, 0x52, 0xD4,
            0x4C, 0x2A, 0x98, 0xE7,
            0x5E, 0x36, 0x20, 0x8C,
            0xD2, 0x75, 0xCA, 0xE1,
            0x20, 0x00, 0x00, 0x00,
            0x00, 0x00, 0x00, 0x00,
            0x0B, 0x37, 0x5C, 0x88,
            0x0E, 0x7B, 0xB2, 0xAE,
            0x5A, 0x9C, 0x90, 0x54,
            0xF7, 0x0B, 0x44, 0xFF,
            0x93, 0xD5, 0x00, 0xFC,
            0x82, 0xBD, 0x03, 0x80
        },
        {
            0xE6, 0x57, 0x10, 0x50,
            0x63, 0x56, 0x5C, 0x56,
            0x64, 0x8E, 0xC6, 0x0D,
            0x0E, 0x9E, 0xAC, 0xCA,
            0x20, 0x00, 0x00, 0x00,
            0x00, 0x00, 0x00, 0x00,
            0xDE, 0x49, 0x60, 0x76,
            0x21, 0x82, 0x9A, 0x04,
            0xB1, 0x75, 0x02, 0x5A,
            0x9F, 0xB8, 0xE0, 0xCB,
            0xFD, 0x75, 0x7A, 0x01,
            0x16, 0x4C, 0x91, 0xCF
        },
        {
            0xAB, 0xAC, 0x12, 0xF9,
            0xFD, 0x18, 0xD4, 0x11,
            0x7A, 0x94, 0xA0, 0xF3,
            0xD4, 0xBA, 0xD4, 0x7E,
            0x20, 0x00, 0x00, 0x00,
            0x00, 0x00, 0x00, 0x00,
            0x35, 0xC1, 0xD7, 0x53,
            0x52, 0x2A, 0x35, 0x75,
            0xAB, 0x74, 0x57, 0x04,
            0x30, 0x98, 0x86, 0x0F,
            0x21, 0x75, 0xB9, 0x1D,
            0x6E, 0x25, 0xC2, 0x6C
        },
        {
            0xFE, 0x2E, 0x72, 0x7E,
            0x77, 0xC7, 0x09, 0xAF,
            0x17, 0x9E, 0xBF, 0x5E,
            0x80, 0x63, 0x51, 0x08,
            0x20, 0x00, 0x00, 0x00,
            0x00, 0x00, 0x00, 0x00,
            0x44, 0x0D, 0xDC, 0x53,
            0xF8, 0xFB, 0xE2, 0xCA,
            0x17, 0xEF, 0x47, 0x29,
            0x73, 0x7D, 0x02, 0x77,
            0xFE, 0x99, 0x41, 0x2D,
            0xDA, 0x81, 0xBC, 0x32
        },
        {
            0xF4, 0xBF, 0x52, 0xD4,
            0x4C, 0x2A, 0x98, 0xE7,
            0x5E, 0x36, 0x20, 0x8C,
            0xD2, 0x75, 0xCA, 0xE1,
            0x20, 0x00, 0x00, 0x00,
            0x00, 0x00, 0x00, 0x00,
            0x0B, 0x37, 0x5C, 0x88,
            0x0E, 0x7B, 0xB2, 0xAE,
            0x5A, 0x9C, 0x90, 0x54,
            0xF7, 0x0B, 0x44, 0xFF,
            0x93, 0xD5, 0x00, 0xFC,
            0x82, 0xBD, 0x03, 0x80
        },
        {
            0xE6, 0x57, 0x10, 0x50,
            0x63, 0x56, 0x5C, 0x56,
            0x64, 0x8E, 0xC6, 0x0D,
            0x0E, 0x9E, 0xAC, 0xCA,
            0x20, 0x00, 0x00, 0x00,
            0x00, 0x00, 0x00, 0x00,
            0xDE, 0x49, 0x60, 0x76,
            0x21, 0x82, 0x9A, 0x04,
            0xB1, 0x75, 0x02, 0x5A,
            0x9F, 0xB8, 0xE0, 0xCB,
            0xFD, 0x75, 0x7A, 0x01,
            0x16, 0x4C, 0x91, 0xCF
        },
        {
            0xAB, 0xAC, 0x12, 0xF9,
            0xFD, 0x18, 0xD4, 0x11,
            0x7A, 0x94, 0xA0, 0xF3,
            0xD4, 0xBA, 0xD4, 0x7E,
            0x20, 0x00, 0x00, 0x00,
            0x00, 0x00, 0x00, 0x00,
            0x35, 0xC1, 0xD7, 0x53,
            0x52, 0x2A, 0x35, 0x75,
            0xAB, 0x74, 0x57, 0x04,
            0x30, 0x98, 0x86, 0x0F,
            0x21, 0x75, 0xB9, 0x1D,
            0x6E, 0x25, 0xC2, 0x6C
        }

    };

    static unsigned char csl[112] = 
    {
/*    
        0x6D, 0x14, 0xE9, 0xC8,
        0xC5, 0x47, 0xD9, 0xD8,
        0xD3, 0x96, 0x36, 0xD5,
        0xF9, 0x2C, 0x12, 0x39,
        0xCE, 0xCB, 0x8C, 0x41,
        0x4D, 0xEA, 0x25, 0x7A,
        0x09, 0x01, 0x01, 0x00,
        0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00,
        0xCC, 0x10, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00,
        0xF0, 0x00, 0x00, 0x00,
        0xFF, 0xFF, 0xFF, 0x00,
        0x06, 0x06, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x08
*/
        0x36, 0xDB, 0xEE, 0x0B,
        0xF0, 0x3C, 0x34, 0xFE,
        0x61, 0xC2, 0x86, 0xAE,
        0xA4, 0xFA, 0xEC, 0x3F,
        0x7B, 0xB9, 0xD8, 0x68,
        0xD8, 0x4B, 0x0E, 0x16,
        0x09, 0x01, 0x01, 0x00,
        0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00,
        0xCC, 0xF0, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00,
        0xF0, 0x00, 0x00, 0x00,
        0xFF, 0xFF, 0xFE, 0x00,
        0x06, 0x06, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x08
    };

    /* Set Command Id. */          

    nsk_cmd.command = INPUT_CSL;
    nsk_cmd.control = 0x601C8808;
    nsk_cmd.data = csl;
    nsk_cmd.data_length = 112;
    nsk_cmd.direction = NSK_WRITE_CMD;
    Wrapper_ExecuteCmd(0, &nsk_cmd);

    HDIHAL_DumpFlags();

    /* Set Command Id. */                
    nsk_cmd.command = INPUT_BLECM;
    nsk_cmd.control = 0x20000000;
    nsk_cmd.data = blecm[ecm];
    nsk_cmd.data_length = 48;
    nsk_cmd.direction = NSK_WRITE_CMD;
    Wrapper_ExecuteCmd(0, &nsk_cmd);

    HDIHAL_DumpFlags();

    /* Set Command Id. */                
    nsk_cmd.command = FORCE_KTE;
    nsk_cmd.control = 0;
    nsk_cmd.data = NULL;
    nsk_cmd.data_length = 0;
    nsk_cmd.direction = NSK_NODATA_CMD;
    Wrapper_ExecuteCmd(0, &nsk_cmd);

    HDIHAL_DumpFlags();
    return;
}

void BSVP_HarmTest31(void)
{
    NSK_CMD_BLOCK nsk_cmd;

    static unsigned char csl4ms[112]= 
    {
        0xC5, 0xDB, 0xCC, 0xEE,
        0x5E, 0xC0, 0x87, 0x61,
        0x35, 0xF6, 0x52, 0xE2,
        0x3C, 0xAF, 0xA2, 0x67,
        0xA2, 0x04, 0x04, 0xD5,
        0xA6, 0x96, 0x7A, 0x66,
        0x09, 0x01, 0x01, 0x00,
        0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00,
        0xCC, 0xF0, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00,
        0xF0, 0x00, 0x00, 0x00,
        0xFF, 0xFF, 0xFF, 0x00,
        0x06, 0x06, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x08
    };
    static unsigned char blecm4ms[56]=
    {
        0xA2, 0x48, 0x15, 0x8B,
        0xE2, 0x8B, 0x76, 0xD0,
        0x1B, 0xC7, 0x83, 0x61,
        0x43, 0x1B, 0x44, 0xDA,
        0x28, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00,
        0xF3, 0x30, 0xE6, 0x0F,
        0x13, 0xE1, 0xB6, 0x44,
        0xCB, 0x9B, 0x64, 0x26,
        0xC2, 0x25, 0x0C, 0xE7,
        0xF4, 0xC1, 0xDB, 0x8B,
        0xBB, 0xB9, 0xF3, 0xE9,
        0x8E, 0xEA, 0xA6, 0x61,
        0xCA, 0x59, 0x37, 0xE5
    };


    /* Set Command Id. */                
    nsk_cmd.command = INPUT_IMPOSED_KEY_WITH_SECRET_KEY;
    nsk_cmd.control = 0x0;
    nsk_cmd.data = ImposedKey;
    nsk_cmd.data_length = 40;
    nsk_cmd.direction = NSK_WRITE_CMD;
    Wrapper_ExecuteCmd(0, &nsk_cmd);

    HDIHAL_DumpFlags();

    /* Set Command Id. */                
    nsk_cmd.command = INPUT_CSL;
    nsk_cmd.control = 0x601C8808;
    nsk_cmd.data = csl4ms;
    nsk_cmd.data_length = 112;
    nsk_cmd.direction = NSK_WRITE_CMD;
    Wrapper_ExecuteCmd(0, &nsk_cmd);

    HDIHAL_DumpFlags();

    /* Set Command Id. */                
    nsk_cmd.command = INPUT_BLECM;
    nsk_cmd.control = 0x28000000;
    nsk_cmd.data = blecm4ms;
    nsk_cmd.data_length = 56;
    nsk_cmd.direction = NSK_WRITE_CMD;
    Wrapper_ExecuteCmd(0, &nsk_cmd);

    HDIHAL_DumpFlags();

    /* Set Command Id. */                
    nsk_cmd.command = FORCE_KTE;
    nsk_cmd.control = 0;
    nsk_cmd.data = NULL;
    nsk_cmd.data_length = 0;
    nsk_cmd.direction = NSK_NODATA_CMD;
    Wrapper_ExecuteCmd(0, &nsk_cmd);

    HDIHAL_DumpFlags();
    return;
}

void BSVP_HarmTest43(
    void
    )
{	
    unsigned long	interrupt_set;
    unsigned long  warning_out;
//	unsigned long controlBlock = 0x00000000;
    unsigned long status_out[NSK_STATUS_SIZE];
    unsigned long cmd = READ_DEVICE_ID;
    static char DevId[8], data_out[NSK_MAX_DATA], temp[MAX_SIZE], Sign[8];
//    int testNum = 1;
    char DVer;
    unsigned char DeviceIDFromFile[16] = "\x12\x34\x56\x78\x9a\xbc\xde\xf0";
    unsigned char SignatureFromFile[16] = "\x41\x93\xBF\x7B\x82\x39\x10\xED";
    unsigned char DeviceVersionFromFile[2] = "\x85";

    BDBG_MSG(("\nTest 43 - OTP"));

	interrupt_set = NSK_INTERRUPT_MASKING | NSK_INTERRUPT_BAD_REG_ACC_FLAG |
					NSK_INTERRUPT_TIMER_FLAG | NSK_INTERRUPT_NSK_SECTION_FLAG;

	HDIHAL_WriteNSKReg ( 0, BCMD_NSK_INTERRUPT_REG_CLEAR_INTERRUPT_REG, NSK_INTERRUPT_SIZE, 
							&interrupt_set );

    /* 2.	Wait until Busy signal of the NSK (bit 31 from address 0x02) is cleared to 0*/
    do {
        HDIHAL_ReadNSKReg(0, BCMD_NSK_WARNING_REG_CLEAR_WARNING_REG, NSK_WARNING_SIZE, &warning_out);
    } while(warning_out & BCMD_NSK_BUSY);

    /* 3.	Read data from address 0x80 and 0x81 and compare it with DeviceID; error if mismatch*/
    /* 4.	Read data from address 0x82 and compare it with the expected test value that we will give you; error if mismatch*/
    HDIHAL_WriteNSKReg(0, BCMD_NSK_ERROR1_REG_COMMAND_REG, NSK_CMD_SIZE, &cmd);	 
    
    HDIHAL_ReadNSKData(0, BCMD_NSK_IO_REG_IO_REG, NSK_MAX_DATA, (unsigned char *)data_out);		

    memcpy(DevId, (char*)data_out, 8);
    
    BDBG_MSG(("\n^&^&^&^&Device ID = %x%x%x%x%x%x%x%x", 
        (unsigned char)DevId[0], (unsigned char)DevId[1],
        (unsigned char)DevId[2],(unsigned char)DevId[3],
        (unsigned char)DevId[4],(unsigned char)DevId[5],
        (unsigned char)DevId[6],(unsigned char)DevId[7]));

    if(memcmp(DevId, (char *)DeviceIDFromFile, 8)) {
        BDBG_MSG(("\n^&^&^&Device ID mismatch"));

        return;
    } 
    else
        BDBG_MSG(("\nDevice ID success"));

    memcpy(Sign, (char*)(data_out+8), 8);

    BDBG_MSG(("\nSignature = %x%x%x%x%x%x%x%x", 
        (unsigned char)Sign[0], (unsigned char)Sign[1],
        (unsigned char)Sign[2],(unsigned char)Sign[3],
        (unsigned char)Sign[4],(unsigned char)Sign[5],
        (unsigned char)Sign[6],(unsigned char)Sign[7]));
    
    if(memcmp(Sign, (char*)SignatureFromFile, 8)) {
        BDBG_MSG(("\nSignature mismatch"));

        return ;
    } 
    else
        BDBG_MSG(("\nSignature success"));
    
    memset(temp,0,MAX_SIZE);
    HDIHAL_WriteNSKData(0, BCMD_NSK_IO_REG_IO_REG, MAX_SIZE, (unsigned char *)temp);

    /* 5.	Read data from address 0x08 and compare 8 least significant bits with design version that I will give you; error if mismatch*/
    HDIHAL_ReadNSKReg(0, BCMD_NSK_STATUS_REG_RESERVED_REG, NSK_STATUS_SIZE, status_out);	
    DVer = *((char*)(&status_out[4]) + 3);


	interrupt_set = NSK_INTERRUPT_MASKING | NSK_INTERRUPT_BAD_REG_ACC_FLAG |
					NSK_INTERRUPT_TIMER_FLAG | NSK_INTERRUPT_NSK_SECTION_FLAG |
					NSK_INTERRUPT_CMD_COMPLETE_FLAG;

	HDIHAL_WriteNSKReg ( 0, BCMD_NSK_INTERRUPT_REG_CLEAR_INTERRUPT_REG, NSK_INTERRUPT_SIZE, 
							&interrupt_set );

    BDBG_MSG(("\nDevice Version = %x", (unsigned char)DVer));

    if(memcmp(&DVer, (char*)DeviceVersionFromFile, 1)) {
        BDBG_MSG(("\nDevice version  mismatch"));

        return ;
    } 
    else
        BDBG_MSG(("\nDevice version success"));

    return;
}

void BSVP_HarmTestDss1Cwp(void)
{
    NSK_CMD_BLOCK nsk_cmd;

    static unsigned char csl[112] = 
    {
        0x6D, 0x14, 0xE9, 0xC8,
        0xC5, 0x47, 0xD9, 0xD8,
        0xD3, 0x96, 0x36, 0xD5,
        0xF9, 0x2C, 0x12, 0x39,
        0xCE, 0xCB, 0x8C, 0x41,
        0x4D, 0xEA, 0x25, 0x7A,
        0x09, 0x01, 0x01, 0x00,
        0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00,
        0xCC, 0x10, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00,
        0xF0, 0x00, 0x00, 0x00,
        0xFF, 0xFF, 0xFF, 0x00,
        0x06, 0x06, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x08
    };
    static unsigned char blecm[48] = 
    {
        0xe6, 0x57, 0x10, 0x50,
        0x63, 0x56, 0x5c, 0x56,
        0x64, 0x8e, 0xc6, 0x0d,
        0x0e, 0x9e, 0xac, 0xca,
        0x20, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00,
        0xde, 0x49, 0x60, 0x76,
        0x21, 0x82, 0x9a, 0x04,
        0xb1, 0x75, 0x02, 0x5a,
        0x9f, 0xb8, 0xe0, 0xcb,
        0xfd, 0x75, 0x7a, 0x01,
        0x16, 0x4c, 0x91, 0xcf
    };

    /* Set Command Id. */                
    nsk_cmd.command = INPUT_IMPOSED_KEY_WITH_SECRET_KEY;
    nsk_cmd.control = 0x0;
    nsk_cmd.data = ImposedKey;
    nsk_cmd.data_length = 40;
    nsk_cmd.direction = NSK_WRITE_CMD;
    Wrapper_ExecuteCmd(0, &nsk_cmd);

    HDIHAL_DumpFlags();

    /* Set Command Id. */                
    nsk_cmd.command = INPUT_CSL;
    nsk_cmd.control = 0x601C8808;
    nsk_cmd.data = csl;
    nsk_cmd.data_length = 112;
    nsk_cmd.direction = NSK_WRITE_CMD;
    Wrapper_ExecuteCmd(0, &nsk_cmd);

    HDIHAL_DumpFlags();

    /* Set Command Id. */                
    nsk_cmd.command = INPUT_BLECM;
    nsk_cmd.control = 0x20000000;
    nsk_cmd.data = blecm;
    nsk_cmd.data_length = 48;
    nsk_cmd.direction = NSK_WRITE_CMD;
    Wrapper_ExecuteCmd(0, &nsk_cmd);

    HDIHAL_DumpFlags();

    /* Set Command Id. */                
    nsk_cmd.command = FORCE_KTE;
    nsk_cmd.control = 0;
    nsk_cmd.data = NULL;
    nsk_cmd.data_length = 0;
    nsk_cmd.direction = NSK_NODATA_CMD;
    Wrapper_ExecuteCmd(0, &nsk_cmd);

    HDIHAL_DumpFlags();
    return;
}
