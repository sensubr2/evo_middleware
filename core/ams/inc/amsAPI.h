/*****************************************************************************
*  Copyright (c) 2009  : NDS
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :
*  Task/Module Name    :  Additional AMS interface for substitutions.
*  File Name           :  amsAPI.h
*  Author              :  Leonid Rosin
*  Originated          :  21-02-2009
*
*  Description         :  AMS ...
*                      :
******************************************************************************/

#ifndef AMS_API_H
#define AMS_API_H

#ifdef __cplusplus
extern "C" {
#endif
/*******************************************************************************
 *
 *  Function Name : AMS_ReportPlaySubstitution
 *  Description   : Report play substitution.
 *
 *  Parameters    : AdID - substitution ID
 *
 *  Returns       : None
 *
 ******************************************************************************/
extern void AMS_ReportPlaySubstitution(unsigned long AdID);
/*******************************************************************************
 *
 *  Function Name : AMS_ReportSubstitutionFailure
 *  Description   : Report substitution failure.
 *
 *  Parameters    : AdID - substitution ID
 *					  : FailureReason - reason
 *  Returns       : None
 *
 ******************************************************************************/
extern void AMS_ReportSubstitutionFailure(unsigned long AdID, unsigned char FailureReason);
/*******************************************************************************
 *
 *  Function Name : AMS_SpliceFailure
 *  Description   : Report splice failure.
 *
 *  Parameters    : None
 *  Returns       : None
 *
 ******************************************************************************/
extern void AMS_SpliceFailure(void);
/*******************************************************************************
 *
 *  Function Name : AMS_EvaluationFailure
 *  Description   : Report evaluation failure.
 *
 *  Parameters    : ADT_Version - adt version
 *	  				  : AttributeID - attribute ID
 *  Returns       : None
 *
 ******************************************************************************/
extern void AMS_EvaluationFailure( unsigned char ADT_Version, unsigned short AttributeID );
/*******************************************************************************
 *
 *  Function Name : AMS_ADT_Update
 *  Description   : Report ADT update.
 *
 *  Parameters    : ADT_Version - adt version
 *  Returns       : None
 *
 ******************************************************************************/
extern void AMS_ADT_Update( unsigned char ADT_Version );
/*******************************************************************************
 *
 *  Function Name : AMS_AttributeUpdate
 *  Description   : Report attribute update.
 *
 *  Parameters    : ADT_Version - adt version
 *	  				  : AttributeID - attribute ID
 *  Returns       : None
 *
 ******************************************************************************/
extern void AMS_AttributeUpdate( unsigned char ADT_Version, unsigned short AttributeID );
/*******************************************************************************
 *
 *  Function Name : AMS_ReportSubstitutionRecorded
 *  Description   : Report substitution recorded.
 *
 *  Parameters    : AdInstanceID - ad instance ID
 *
 *  Returns       : None
 *
 ******************************************************************************/
extern void AMS_ReportSubstitutionRecorded(unsigned long AdInstanceID);
/*******************************************************************************
*
*  Function Name : AMS_ReportSubstitutionDeleted
*  Description   : Report substitution Deleted.
*
*  Parameters    : AdInstanceID - ad instance ID
*
*  Returns       : None
*
******************************************************************************/
extern void AMS_ReportSubstitutionDeleted(unsigned long AdInstanceID);
/*******************************************************************************
*
*  Function Name : AMS_LogAdnData
*  Description   : Report ADN Data from IPL in Directv project.
*
*  Parameters    : ADNLen  - Length of the ADN data
*				 : ADNdata - ADN data
*
*  Returns       : None
*******************************************************************************/
extern void AMS_LogAdnData(unsigned short ADNLen, unsigned char* ADNdata);
/*******************************************************************************/

#ifdef __cplusplus
}
#endif

#endif /* AMS_API_H */
