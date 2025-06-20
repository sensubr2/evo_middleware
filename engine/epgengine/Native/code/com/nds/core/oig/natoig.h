/*******************************************************************************
*           Copyright (c) 2007       : NDS - News Digital Systems               
*                                                                               
*            P R O P R I E T A R Y       C O N F I D E N T I A L                
********************************************************************************
* The copyright of this document is vested in News Digital Systems Ltd.         
* without whose prior written permission its contents must not be published,    
* adapted or reproduced in any form or disclosed or issued to any third party.  
********************************************************************************
*                                                                               
*  Project Name        :  epgengine                                             
*  Task/Module Name    :  Native part of OIG configuration Query                
*  File Name           :  natoig.h                                              
*  Author              :  Ashsih G                                              
*  Originated          :                                                        
*                                                                               
*  Description         :  Native part for OIG configuration of EPGE             
*                                                                               
*******************************************************************************/

#define CLASSIFICATION_KEY_MAX_LENGTH (1024)
#define POSTER_CLASSIFICATION_KEY_MAX_LENGTH (1024)


#define NATOIG_natGetClassificationKey \
        Java_com_nds_core_oig_OIGConfiguration_natGetClassificationKey

#define NATOIG_natGetPosterClassificationKey \
        Java_com_nds_core_oig_OIGConfiguration_natGetPosterClassificationKey

#define NATOIG_natGetCatalogIDPosition \
                Java_com_nds_core_oig_OIGConfiguration_natGetCatalogIDPosition

