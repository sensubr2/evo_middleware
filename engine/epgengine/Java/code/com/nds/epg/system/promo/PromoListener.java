/* ***************************************************************************
 *  Copyright (c) 2005  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  NDS Core EPG Engine
 *  Task/Module Name    :  com.nds.epg.system.promo
 *  File Name           :  PromoListener
 *  Author              :  Mohan T
 *  Originated          :
 * 
 ******************************************************************************/

package com.nds.epg.system.promo;

/**
 * <p>
 * <code>PromoListener</code> Listener object used to notify application for
 * various updates regarding promotional information obtained in STB.
 * 
 * @see com.nds.epg.system.promo.PromoManager#addPromoListener(PromoListener)
 * @see com.nds.epg.system.promo.PromoManager#removePromoListener(PromoListener)
 *  </p>
 */

public interface PromoListener {

	/**
	 * This is the callback method through which application will be notified
	 * whenever there is a change in promotional information in STB.
	 * 
	 * @params can be {@link com.nds.epg.system.promo.PromoEvent#PROMO_UPDATED}
	 * @see com.nds.epg.system.promo.PromoEvent for possible events.
	 * 
	 */
	public void promoChanged(PromoEvent event);
}
