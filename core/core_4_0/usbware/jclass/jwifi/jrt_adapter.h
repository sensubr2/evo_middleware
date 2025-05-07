/* Jungo Confidential, Copyright (c) 2008 Jungo Ltd.  http://www.jungo.com */
#ifndef _JRT_ADAPTER_H_INCLUDED_
#define _JRT_ADAPTER_H_INCLUDED_

void jwifi_asic_switch_channel(jrt_softc_t *sc, uint8_t channel);
void jwifi_asic_set_bssid(jrt_softc_t *sc, uint8_t *bssid);
void jwifi_asic_set_slot_time(jrt_softc_t *sc, bool_t short_time);
void jwifi_asic_enable_bss_sync(jrt_softc_t *sc);
void jwifi_asic_disable_bss_sync(jrt_softc_t *sc);
void jwifi_set_led(jrt_softc_t *sc, uint8_t status);
void jwifi_adapter_cck_bbp_tuning(jrt_softc_t *sc, uint32_t tx_rate);
void jwifi_adapter_radio_on(jrt_softc_t *sc);
void jwifi_adapter_add_shared_key(jrt_softc_t *sc, uint8_t bss_index, 
    uint8_t key_idx, uint8_t cipher_alg, uint8_t *key, uint8_t *tx_mic, 
    uint8_t *rx_mic);
void jwifi_adapter_remove_shared_key(jrt_softc_t *sc, uint8_t bss_index, 
    uint8_t key_idx);
uint8_t jwifi_adapter_calc_rssi(jrt_softc_t *sc, uint8_t rssi);
void jwifi_adapter_set_mac_address(jrt_softc_t *sc);
void jwifi_adapter_set_phy_mode(jrt_softc_t *sc, uint8_t phy_mode);
void jwifi_adapter_set_desired_rates(jrt_softc_t *sc, int32_t rates);
void jwifi_adapter_bbp_tuning(jrt_softc_t *sc, uint8_t rssi);

#endif

