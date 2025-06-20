/********************************************************************************
 *           Copyright (c) 2019 Synamedia. All rights reserved.                 *
 *                                                                              *
 *            P R O P R I E T A R Y       C O N F I D E N T I A L               *
 ********************************************************************************
 * The copyright of this document is vested in Synamedia.                       *
 * without whose prior written permission its contents must not be published,   *
 * adapted or reproduced in any form or disclosed or issued to any third party. *
 ********************************************************************************
 *                                                                              *
 *  Project Name        : AppEngine                                             *
 *  Task/Module Name    : Detect Distrupt Agent data                            *
 *  File Name           : ddadata.h                                             *
 *  Author              : Basavantakuma                                         *
 *  Originated          :                                                       *
 *                                                                              *
 *  Description         : Module to support the DDA data collection             *
 *                                                                              *
 ********************************************************************************/
#ifndef _DDADATA_H_
#define _DDADATA_H_

#ifndef _in_
#define _in_
#endif

#ifndef _out_
#define _out_
#endif

#ifndef _in_out_
#define _in_out_
#endif

typedef struct _DDA_DATA{
    UBYTE action_id;
    UBYTE act_of_change;
}DDA_DATA;

/*********************************************************************/
/* Function: ENGAPILogDdaData                                        */
/*                                                                   */
/* Description: To log dda data with AppEngine                       */
/*                                                                   */
/* Parameters:                                                       */
/*      _in_ dda_data : dda data values            .                 */
/*                                                                   */
/* Returns:  void                                                    */
/*********************************************************************/
void ENGAPILogDdaData(_in_ DDA_DATA *dda_data);

/*********************************************************************/
/* Function: ENGAPILogDdaData                                        */
/*                                                                   */
/* Description: Initialize function                                  */
/*                                                                   */
/* Parameters:    None                                               */
/*                                                                   */
/* Returns:  void                                                    */
/*********************************************************************/
void DDADATA_Init(void);

#endif /* _DDADATA_H_ */
