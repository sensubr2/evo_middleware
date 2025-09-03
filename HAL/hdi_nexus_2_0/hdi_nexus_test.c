
/****************************************************************************
    File Inclusions
****************************************************************************/

#include "stdio.h"
#include "type.h"
#include "hditype.h"
#include "hdifront.h"

/****************************************************************************
    Debug Defines
****************************************************************************/

/****************************************************************************
    Defines
****************************************************************************/

/****************************************************************************
    Enumerations
****************************************************************************/

/****************************************************************************
    Structures
****************************************************************************/

/* Interface to check the polarization as both the vertical & horizontal */
int setlnbconfigurations ( DEVICE_NO device_no )
{
    if ( OK != BCMFRONT_Sat_SetLnbPolarisationXt( device_no, VERTICAL ) )
    {
        printf("%s %d > KO: Vertical Pol\n", __FILE__, __LINE__);

        return -1;
    }

    if ( OK != BCMFRONT_Sat_SetLnbPolarisationXt( device_no, HORIZONTAL ) )
    {
        printf("%s %d > KO: Horizontal Pol\n", __FILE__, __LINE__);

        return -1;
    }

    return 0;
}

/* Interface to check the high band and low band */
int set22khzstate( DEVICE_NO device_no )
{
    if ( OK != BCMFRONT_Sat_ActivateLnb22KHzToneXt( device_no, 1 ) )
    {
        printf("%s %d > KO: high band\n", __FILE__, __LINE__);

        return -1;
    }

    if ( OK != BCMFRONT_Sat_ActivateLnb22KHzToneXt( device_no, 0 ) )
    {
        printf("%s %d > KO: low band\n", __FILE__, __LINE__);

        return -1;
    }

    return 0;
}

/* Interface to check the diseqc switching between different LNBs */
int diseqccommandsend( DEVICE_NO tuner_id )
{
    if ( OK != SendDiseqcCommand( tuner_id, 0, 1, VERTICAL ) )
    {
        printf("%s %d > KO: Routing to LNB 1 \n", __FILE__, __LINE__);

        return -1;
    }

    if ( OK != SendDiseqcCommand( tuner_id, 1, 0, HORIZONTAL ) )
    {
        printf("%s %d > KO: Routing to LNB 2 \n", __FILE__, __LINE__);

        return -1;
    }

    if ( OK != SendDiseqcCommand( tuner_id, 2, 1, VERTICAL ) )
    {
        printf("%s %d > KO: Routing to LNB 3 \n", __FILE__, __LINE__);

        return -1;
    }

    if ( OK != SendDiseqcCommand( tuner_id, 3, 0, HORIZONTAL ) )
    {
        printf("%s %d > KO: Routing to LNB 4 \n", __FILE__, __LINE__);

        return -1;
    }

    return 0;
}

void start_pes_filtering_test(void)
{
    HDIAllocatePesFilterXt(0, 1);
    HDIConfigurePesFilterXt(0, 1, 0, 596);
}
