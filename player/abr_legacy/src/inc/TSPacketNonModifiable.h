/*
 * Copyright (c) 2011: NDS Limited 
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
 * $Id: //depot/_Core/Latest/ABR/BPFGenerator/TSPacketNonModifiable.h#1 $
 */
#ifndef TSPACKETNONCOPIABLE_H
#define TSPACKETNONCOPIABLE_H

#include "TSPacket.h"

namespace legacy_iso13818_1 {
	class TSPacketNonModifiable : public TSPacket {
	public:
		TSPacketNonModifiable(const unsigned char *const data) : TSPacket(const_cast<unsigned char *>(data)) {
		}
	private:
		using TSPacket::setPID;
		using TSPacket::updateTEI;
		using TSPacket::updatePUSI;
		using TSPacket::updatePriority;
		using TSPacket::setTransportScramblingControl;
		using TSPacket::setAdaptationFieldControl;
		using TSPacket::setContinuityCounter;
		using TSPacket::setPcr;
		using TSPacket::setPcrDiscontinuity;
	};
}
#endif
