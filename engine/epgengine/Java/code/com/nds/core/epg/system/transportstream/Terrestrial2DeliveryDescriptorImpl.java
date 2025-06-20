/* ******************************************************************************
 *           Copyright (c) 2006       : NDS - News Digital Systems              *
 *                                                                              *
 *            P R O P R I E T A R Y       C O N F I D E N T I A L               *
 ********************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.        *
 * without whose prior written permission its contents must not be published,   *
 * adapted or reproduced in any form or disclosed or issued to any third party. *
 ********************************************************************************
 *                                                                              *
 *  Project Name        :  VMEngine                                             *
 *  Task/Module Name    :  com.nds.core.epg.system.TransportStream              *
 *  File Name           :  Terrestrial2DeliveryDescriptorImpl.java              *
 *  Author              :  Guruprasad Jois                                      *
 *  Originated          :                                                       *
 *                                                                              *
 *  Description         :  Class to deal with Terrestrial 2 tuning module       *
 *                      :                                                       *
 *                                                                              *
 ********************************************************************************
 *                                                                              *
 *                                                                              *
 *                                                                              *
 *                                                                              *
 ********************************************************************************/

package com.nds.core.epg.system.transportstream;

import com.nds.epg.system.transportstream.Terrestrial2DeliveryDescriptor;
import com.nds.epg.system.transportstream.ExtendedBandwidth;
import com.nds.epg.system.transportstream.ExtendedGuardInterval;
import com.nds.epg.system.transportstream.ExtendedTransmissionMode;
import com.nds.epg.system.transportstream.IOMode;
import com.nds.epg.system.transportstream.PlpId;

/**
 * <code>Terrestrial2DeliveryDescriptorImpl</code> provides an interface to the
 * application to control DVB T2 tuning parameters for a terrestrial tuner
 *
 */
public class Terrestrial2DeliveryDescriptorImpl implements
        Terrestrial2DeliveryDescriptor {

        private long frequency;

        private int bandwidth;

        private int guardInterval;

        private int transMode;

        private int otherFreqFlag;

        private int inputMode;

        private int plpId;

        private static final int MAX_VALID_PLP = 255;

        /* default constructor */
        public Terrestrial2DeliveryDescriptorImpl() {
            this.frequency = 0;
            this.bandwidth = 0;
            this.guardInterval = 0;
            this.transMode = 0;
            this.otherFreqFlag = 0;
            this.inputMode = 0;
            this.plpId = 0;
    }
    /**
   * Method to set the frequency to which appilcation wants to tune to
   *
   * @param frequency
   *            Frequency of the terrestrial transmission
   *
   * @throws IllegalArgumentException
   *             This exception will be raised if the input frequency is < 0
   */
       public void setFrequency(long frequency) throws IllegalArgumentException {
              if (frequency <= 0)
                     throw new IllegalArgumentException("Invalid frequency value");
              this.frequency = frequency;
       }

    /**
   * Method to get the frequency of the terrestrial transmission
   *
   * @return Returns frequency of the terrestrial transmission
   */
       public long getFrequency() {
              return this.frequency;
       }

    /**
   * Method to set the bandwidth of the terrestrial transmission
   *
   * @param bandwidth
   *            Bandwidth of the terrestrial transmission
   *
   * @throws IllegalArgumentException
   *             This exception will be raised if the input bandwidth is not
   *             in the range of ExtendedBandwidth.BANDWIDTH_5MHZ to
   *             ExtendedBandwidth.BANDWIDTH_1_712MHZ
   * see com.nds.epg.system.transportstream.ExtendedBandwidth for possible values
   */
       public void setBandwidth(int bandwidth) throws IllegalArgumentException {
              if( (bandwidth < ExtendedBandwidth.BANDWIDTH_5MHZ) ||
                   (bandwidth > ExtendedBandwidth.BANDWIDTH_1_712MHZ) ) {
                     throw new IllegalArgumentException("Invalid bandwidth value");
              }
              this.bandwidth = bandwidth;
       }

    /**
   * Method to get the bandwidth of the terrestrial transmission
   *
   * @return Returns bandwidth of the terrestrial transmission
   */
       public int getBandwidth() {
              return this.bandwidth;
       }

    /**
   * Method to set the guard interval of the terrestrial transmission
   *
   * @param guardInterval
   *            Guard Interval value of the terrestrial transmission
   *
   * @throws IllegalArgumentException
   *             This exception will be raised if the input guard interval is
   *             not in the range of ExtendedGuardInterval.GUARD_INTERVAL_1_32 to
   *             ExtendedGuardInterval.GUARD_INTERVAL_19_256
   * see com.nds.epg.system.transportstream.ExtendedGuardInterval for possible values
   */
       public void setGuardInterval(int guardInterval)
                     throws IllegalArgumentException {
              if( (guardInterval < ExtendedGuardInterval.GUARD_INTERVAL_1_32) ||
                   (guardInterval > ExtendedGuardInterval.GUARD_INTERVAL_19_256) ) {
                     throw new IllegalArgumentException("Invalid guard interval value");
              }
              this.guardInterval = guardInterval;
       }

    /**
   * Method to get the guard Interval of the terrestrial transmission
   *
   * @return Returns guard Interval value of the terrestrial transmission
   */
       public int getGuardInterval() {
              return this.guardInterval;
       }

    /**
   * Method to set the transmission mode of the terrestrial transmission
   *
   * @param mode
   *            Transmission Mode indicates the number of carriers in an OFDM
   *            frame
   *
   * @throws IllegalArgumentException
   *             This exception will be raised if the input transmission mode
   *             is not in the range of ExtendedTransmissionMode.TRANSMISSION_MODE_2K
   *             to ExtendedTransmissionMode.TRANSMISSION_MODE_32K
   * see com.nds.epg.system.transportstream.ExtendedTransmissionMode for possible values
   */
       public void setTransmissionMode(int mode) throws IllegalArgumentException {
              if( (mode < ExtendedTransmissionMode.TRANSMISSION_MODE_2K) ||
                   (mode > ExtendedTransmissionMode.TRANSMISSION_MODE_32K) ) {
                     throw new IllegalArgumentException("Invalid transmission mode value");
              }
              this.transMode = mode;
       }

    /**
   * Method to get the transmission mode
   *
   * @return Returns transmission mode i.e. number of carriers in an OFDM frame
   */
       public int getTransmissionMode() {
              return this.transMode;
       }

    /**
   * Method to set the other frequency flag
   *
   * @param flag
   *            This Other Frequency flag indicates whether other frequencies
   *            are in use
   *
   * @throws IllegalArgumentException
   *             This exception will be raised if the input other frequency
   *             flag is < 0
   */
       public void setOtherFrequencyFlag(int flag)
               throws IllegalArgumentException {
           if (flag < 0)
               throw new IllegalArgumentException("Invalid other frequency flag value");
           this.otherFreqFlag = flag;
       }

    /**
   * Method to get the other frequency flag
   *
   * @return Returns other frequency flag which indicates whether other frequencies
   * are in use
   */
       public int getOtherFrequencyFlag() {
               return this.otherFreqFlag;
        }

    /**
   * Method to set the input mode for terrestrial delivery
   *
   * @param mode
   *            Currently there are two types of input modes SISO and MISO
   *
   * @throws IllegalArgumentException
   *             This exception will be raised if the mode is not in the range
   *             of IOMode.IO_MODE_SISO to IOMode.IO_MODE_AUTO
   * see com.nds.epg.system.transportstream.IOMode for possible values
   */
       public void setIOMode(int mode)
                     throws IllegalArgumentException {
              if( (mode < IOMode.IO_MODE_SISO) ||
                   (mode > IOMode.IO_MODE_AUTO) ) {
                     throw new IllegalArgumentException("Invalid mode value");
              }
              this.inputMode = mode;
       }

    /**
   * Method to get input mode for terrestrial delivery
   *
   * @return Returns input mode for terrestrial delivery
   */
        public int getIOMode() {
               return this.inputMode;
        }

    /**
   * Method to set the PLP ID - Physical Layer Pipe ID
   *
   * @param plpId
   *             PLP ID - Physical Layer Pipe ID
   *
   * @throws IllegalArgumentException
   *             This exception will be raised if the PLP ID
   *             is not in the range of 0 to 255 or it is not equal to
   *             PlpId.PLP_ID_AUTO
   * see com.nds.epg.system.transportstream.PlpId for PLP_ID_AUTO value
   */
       public void setPlpId(int plpId)
                     throws IllegalArgumentException {
              if ( ( (plpId < 0) || (plpId > MAX_VALID_PLP)) && (plpId != PlpId.PLP_ID_AUTO) ){
                     throw new IllegalArgumentException("Invalid PLP ID");
              }
              this.plpId = plpId;
       }

    /**
   * Method to get the PLP ID - Physical Layer Pipe ID
   *
   * @return Returns PLP ID - Physical Layer Pipe ID
   */
       public int getPlpId() {
              return this.plpId;
       }
}
