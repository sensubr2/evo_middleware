/* ***************************************************************************
 *  Copyright (c) 2004  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  EPGEngine
 *  Task/Module Name    :  com.nds.epg.system.TransportStream
 *  File Name           :  SignalInformationListener.java
 *  Author              :  RavichandranR
 *  Originated          :
 *  Description         :
 *
 *
 ******************************************************************************
 *
 *  Last Modification  (Ref. PVCS for Modification History)
 *  -------------------------------------------------------
 *  $Revision:        $$Author:         $$Date:             $
 *
 ******************************************************************************/
package com.nds.epg.system.transportstream;

/**
 *<p>
 * The SignalInformationListener is responsible for signal quality notification
 * <p>
 * This interface must be installed using <CODE>TransportStreamManager</CODE>
 * </p>
 * <p>
 * The following sample code shows that how to use the
 * SignalInformationListener.
 * </p>
 * 
 * <pre>
 * import com.nds.core.*;
 * import com.nds.epg.system.transportstream.SignalInformationListener;
 * import com.nds.epg.system.transportstream.SignalInformationEvent;
 * import com.nds.epg.system.transportstream.TransportStreamException;
 * 
 * public class ExampleSignalInformationHandle extends CoreApp implements
 *              SignalInformationListener {
 * 
 * public void start(){
 *     TransportStreamManager::getInstance().addSignalInformationListener(
 *     StreamSignalQualityListener.STREAM_TYPE_LIVE,this);
 *     try{
 *         TransportStreamManager::getInstance().startLiveSignalQualityExMonitoring(
 *         StreamSignalQualityListener.STREAM_TYPE_LIVE);
 *     }
 *     catch(TransportStreamException obj){}
 *     }
 * 
 * public void stop(){
 *      try{
 *          TransportStreamManager::getInstance().stopLiveSignalQualityExMonitoring(
 *          StreamSignalQualityListener.STREAM_TYPE_LIVE);
 *      }
 *      catch(TransportStreamException obj){}
 *          TransportStreamManager::getInstance().removeStreamSignalQualityListener(
 *          StreamSignalQualityListener.STREAM_TYPE_LIVE,this);	
 *       }
 *
 *       public void signalQualityStatusChanged(SignalQualityStatusEvent event) {
 *
 *      System.out.print("SignalQualityStatus:bitErrorRate:"+ event.getBitErrorRate());
 *      System.out.print("SignalQualityStatus:tunerID:" + event.getTunerID);
 *      System.out.print("SignalQualityStatus:signalStrength:"+ event.getsignalStrength());
 *      System.out.print("SignalQualityStatus:signalQuality:"+ event.getSignalQuality());
 *      System.out.print("SignalQualityStatus:carrierNoiseRatio:"+ event.getCarrierNoiseRatio());
 *  }
 * }
 * </pre>
 * <p>
 * Listener for signalQualityStatus related notifications
 * </p>
 */

public interface SignalInformationListener {

    /* Mask Value for STREAM and tuner type*/
    public static final  int STREAM_TYPE_MASK   = 0x0F000000;
    public static final  int TUNER_TYPE_MASK    = 0x00F00000;
    public static final  int TUNER_ID_MASK      = 0x000F0000;

    /* Mask Value for Stream Type */

    public static final int STREAM_TYPE_LIVE    = 0x00000001|STREAM_TYPE_MASK;

    /* Mask Value for FrontEnd Type */
    public static final int FRONT_END_SATELLITE     = 0x00000000|TUNER_TYPE_MASK;
    public static final int FRONT_END_TERRESTRIAL   = 0x00000010|TUNER_TYPE_MASK;
    public static final int FRONT_END_CABLE         = 0x00000020|TUNER_TYPE_MASK;
    public static final int FRONT_END_IP            = 0x00000030|TUNER_TYPE_MASK;

    /* Mask Value for TunerID */
    public static final int TUNER_ID_1              = 0x00000000|TUNER_ID_MASK;
    public static final int TUNER_ID_2              = 0x00000001|TUNER_ID_MASK;
    public static final int TUNER_ID_3              = 0x00000002|TUNER_ID_MASK;
    
    /**
     * <p>
     * This listener method is called when signal quality monitoring is enabled.
     * Gives the values of the bit error rate, the signal strength, the signal
     * quality and the carrier noise ratio.
     * <p>
     * 
     * @see com.nds.epg.system.transportstream.SignalInformationEvent;
     */
    public void signalInfoStatusChanged(SignalInformationEvent event);
}
