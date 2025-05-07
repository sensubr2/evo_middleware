
#include <stdio.h>
#include "parambagtypes.h"
#include "parambagapi.h"


void main()

{

  int choice;

  char aggr_data[18]= "CHANDRU_AGGREGATE";

  PARAMBAG_PARAMETER_BAG param_bag;                                     /*param bag unique handle*/

  PARAMBAG_PARAMETER_BAG dest_parambag;

  PARAMBAG_API_STATUS status = PARAMBAG_STATUS_NOT_OK;

  PARAMBAG_BAG_PARAMETER set_parameter_int;                                  /*parameter to be set*/

  PARAMBAG_BAG_PARAMETER get_parameter_int;                                 /*parameter to get*/

  PARAMBAG_BAG_PARAMETER set_parameter_str;                                  /*parameter to be set*/

  PARAMBAG_BAG_PARAMETER get_parameter_str;                                 /*parameter to get*/

  PARAMBAG_BAG_PARAMETER set_parameter_aggr;                                  /*parameter to be set*/

  PARAMBAG_BAG_PARAMETER get_parameter_aggr;                                 /*parameter to get*/
  
  int no_of_params =0,i;
 
 char *aggr_ptr;

           printf (" \n************* TEST APP of PARAM BAG ************* \n\n");


           printf (" \n Please enter the choice routine to be tested \n\n");

           printf (" \n  1  ----->>>>   To create a param bag  \n\n\n");

           printf (" \n  2  ----->>>>   To set a integer parameter value  \n\n\n");

           printf (" \n  3  ----->>>>   To get the int parameter value  \n\n\n");

           printf (" \n  4  ----->>>>   To set a string parameter value  \n\n\n");

           printf (" \n  5  ----->>>>   To get the string parameter value  \n\n\n");           

           printf (" \n  6  ----->>>>   To set a aggregate parameter value  \n\n\n");

           printf (" \n  7  ----->>>>   To get the aggregate  parameter value  \n\n\n");           
           
           printf (" \n  8  ----->>>>   To get the parameter count  \n\n\n");

           printf (" \n  9  ----->>>>   To make a copy a param bag  \n\n\n");           

           printf (" \n  10  ----->>>>   To destroy a param bag  \n\n\n");                      

           printf (" \n  99 ----->>>>   EXIT  \n\n\n");

 
   do{




          printf("\n enter your choice\n");
           scanf("%d",&choice);   




    
            switch(choice)
            {
             case 1: 

                 printf (" \n  Inside the case PARAMBAG_API_ParameterBagCreate ..........  \n\n\n");       
                 status = PARAMBAG_API_ParameterBagCreate(&param_bag);
                 printf (" \n  PARAMBAG creation completed with status = %d and param_bag_id = 0X%X..........  \n\n\n",status,param_bag);       
                 break;

            case 2:
                     
                 printf (" \n  Inside the case integer PARAMBAG_API_SetParameter ..........  \n\n\n");

                 set_parameter_int.type = 1;
                 set_parameter_int.data_type = PARAMBAG_PARAM_DATATYPE_INT;
                 set_parameter_int.data.int_value= 48;
                 status = PARAMBAG_API_SetParameter(param_bag,&set_parameter_int,1);
                 printf (" \n  PARAMBAG set parameter completed with status = %d .......  \n\n\n",status);

                 break;

            case 3:
                     
                 printf (" \n  Inside the case integer PARAMBAG_API_GetParameter ..........  \n\n\n");

                 get_parameter_int.type = 1;
                 get_parameter_int.data.int_value=0;
                 status = PARAMBAG_API_GetParameter(param_bag, &get_parameter_int,1);
                 printf (" \n  PARAMBAG set parameter completed with status = %d  and param value is %d.......  \n\n\n",status,get_parameter_int.data.int_value);

                 break;

            case 4:
                     
                 printf (" \n  Inside the case string PARAMBAG_API_SetParameter ..........  \n\n\n");

                 set_parameter_str.type = 2;    /*This will be user defined value*/
                 set_parameter_str.data_type = PARAMBAG_PARAM_DATATYPE_STRING;
                 set_parameter_str.data.string_data.string_len = 7;
                 set_parameter_str.data.string_data.string ="CHANDRU";
                 status = PARAMBAG_API_SetParameter(param_bag,&set_parameter_str,1);
                 printf (" \n  PARAMBAG set parameter completed with status = %d .......  \n\n\n",status);

                 break;

            case 5:
                     
                 printf (" \n  Inside the case string PARAMBAG_API_GetParameter ..........  \n\n\n");

                 get_parameter_str.type = 2;
                 get_parameter_str.data.string_data.string = malloc(8);
                 status = PARAMBAG_API_GetParameter(param_bag, &get_parameter_str,1);
                 printf (" \n  PARAMBAG set parameter completed with status = %d  and string  is %s.......  \n\n\n",status,get_parameter_str.data.string_data.string);

                 break;                 

            case 6:
                     
                 printf (" \n  Inside the case Aggregate PARAMBAG_API_SetParameter ..........  \n\n\n");

                 set_parameter_aggr.type = 3;    /*This will be user defined value*/
                 set_parameter_aggr.data_type = PARAMBAG_PARAM_DATATYPE_AGGREGATE;
                 set_parameter_aggr.data.aggr_data.data_len = 18;
                 set_parameter_aggr.data.aggr_data.data =aggr_data;
                 status = PARAMBAG_API_SetParameter(param_bag,&set_parameter_aggr,1);
                 printf (" \n  PARAMBAG set parameter completed with status = %d .......  \n\n\n",status);

                 break;

            case 7:
                     
                 printf (" \n  Inside the case Aggregate PARAMBAG_API_GetParameter ..........  \n\n\n");

                 get_parameter_aggr.type = 3;
                 get_parameter_aggr.data.aggr_data.data = malloc(18);
                 status = PARAMBAG_API_GetParameter(param_bag, &get_parameter_aggr,1);

                 printf (" \n  PARAMBAG set parameter completed with status = %d  and aggregate data  len is %d......  \n\n\n",status,get_parameter_aggr.data.aggr_data.data_len);
                 aggr_ptr = (char*)get_parameter_aggr.data.aggr_data.data;
                 for (i=0;i<get_parameter_aggr.data.aggr_data.data_len;i++)
                    {
                         printf(" %c ",aggr_ptr[i]);
                    }

                 break;                         
            case 8:
                     
                 printf (" \n  Inside the case PARAMBAG_API_GetParameterCount ..........  \n\n\n");


                 status = PARAMBAG_API_GetParameterCount(param_bag, &no_of_params);
                 printf (" \n  GetParameterCount completed with status = %d  and number of params are  %d.......  \n\n\n",status,no_of_params);

                 break;                 

            case 9:
                     
                 printf (" \n  Inside the case PARAMBAG_API_CopyParamBag ..........  \n\n\n");


                 status = PARAMBAG_API_CopyParamBag(&dest_parambag,param_bag);
                 printf (" \n  PARAMBAG_API_CopyParamBag completed with status = %d  and destination handler is   0X%X.......  \n\n\n",status,dest_parambag);

                 break;      

            case 10:
                     
                 printf (" \n  Inside the case PARAMBAG_API_ParameterBagDestroy ..........  \n\n\n");


                 status = PARAMBAG_API_ParameterBagDestroy(param_bag);
                 printf (" \n  PARAMBAG_API_ParameterBagDestroy completed with status = %d   \n\n\n",status);

                 break;                       



             case 99:
                exit(0);
            }


      }  while (1);


}
