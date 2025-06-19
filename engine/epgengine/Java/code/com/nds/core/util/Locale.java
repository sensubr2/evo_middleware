/* ***************************************************************************
 *  Copyright (c) 2006  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  NDS Core EPG Engine
 *  Task/Module Name    :  com.nds.core.util
 *  File Name           :  Locale.java
 *  Author              :  Tuttu Sunny
 *  Originated          :
 *
 ******************************************************************************/

package com.nds.core.util;

/**
 *
 * <p>
 * <code>Locale</code> interface provides the commmon interfaces and utilities related to dvb standard.
 * </p>
 *
 */
public class Locale {

    private Locale()
    {
    }

    /**
     * Method used to get country name from country code.<br>
     * 
     * @param - String [in] country code 
     *
     * @return - string - [out] country name
     *
     * @throws IllegalArgumentException- if country code string is null
     *               if country code not found in the client list, then output country name string will be null.
     */

    public static String getCountryName(String countryCode) {
        if(countryCode == null){
            throw new IllegalArgumentException();
        }

        final String CountryName = natGetCountryName(countryCode);

        return CountryName;
    }

    /* Native methods */

    private static native String natGetCountryName(String countryCode);

}

