/*
 * Copyright (c) 2015: NDS Limited 
 *
 * P R O P R I E T A R Y  &  C O N F I D E N T I A L
 *
 * The copyright of this code and related documentation together with any 
 * other associated intellectual property rights are vested in NDS Limited and
 * may not be used except in accordance with the terms of the licence that you
 * have entered into with NDS Limited. Use of this material without an express
 * licence from NDS Limited shall be an infringement of copyright and any other
 * intellectual property rights that may be incorporated with this material.
 *
 * $Id: $
 */

#ifndef DASHDESCRIPTOR_H
#define DASHDESCRIPTOR_H

#include "DashCommon.h"
#include "AbrCommon.h"


namespace abr {

namespace dash {

// Forward declarations
class DashAdaptationSet;


/**** A class to wrap DashDescriptor in the AdaptationSet */

class DashDescriptor : public DashCommon, public Allocatable {

public:
        
        
        /**
         * Construct from the associated xml node
         * @param dashAdaptation - parent node of the descriptor 
         * @param nodeDescriptor - the associated xml node
         */
        DashDescriptor(const DashAdaptationSet * const dashAdaptation, const porting::XMLNode &nodeDescriptor);

        /**
         * Return a "schemeIdUri" string associated with node
         * @return any schemeIdUri string.
         */
        const porting::string &getSchemeIdUri  () const;

        /**
         * Return a "value" string associated with node
         * @return "value" string.
         */
        const porting::string &getValue  () const; 


        /**
         * Return the optional "id" associated with the string
         * @return "id" string
         */
        const porting::string& getId() const;


        /**
         * Return media selection flag value associated with this descriptor
         * @return media selection flag value associated with this descriptor
         */
        porting::uint32_t getMediaSelectionFlag() const;
        
        /**
         * Construct the base url at this element
         * @return The base url
         */
        virtual porting::string getFullBaseURL() const;
        

        bool isValid() const;
          
private:
        // My parent adaptation set
        const DashAdaptationSet *const m_dashAdaptationSet;

        /// The value of schemeIdUri   
        porting::string  m_schemeIdUri;

        // The value of value
        porting::string  m_value;
    
        // Optional member attribute
        porting::string m_id;
    
};

}  //namespace dash

}// namespace abr
#endif
