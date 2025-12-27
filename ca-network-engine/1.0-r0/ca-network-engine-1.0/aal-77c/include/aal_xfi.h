/*
 * Copyright (c) Cortina-Access Limited 2015.  All rights reserved.
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 2 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program; if not, write to the Free Software
 * Foundation, Inc., 59 Temple Place, Suite 330, Boston, MA  02111-1307  USA
 */

#ifndef __AAL_XFI_H__
#define __AAL_XFI_H__

#include "ca_types.h"
#include "aal_phy.h"

typedef aal_phy_speed_mode_t aal_xfi_speed_mode_t;

typedef enum {
    AAL_XGE_MAC_CFG_NORMAL = 0,   
    AAL_XGE_MAC_CFG_RESET  = 1,   
} aal_xfi_xge_mac_cfg_t;

typedef enum {
	AAL_USXGMII_AN_DISABLE = 0,
	AAL_USXGMII_AN_ENABLE,
	MAX_AAL_USXGMII_AN
} aal_usxgmii_an_t;

typedef enum {
	AAL_USXGMII_AN_TP_HW = 0,
	AAL_USXGMII_AN_TP_SW,
	MAX_AAL_USXGMII_AN_TP
} aal_usxgmii_an_tp_t;

typedef enum {
    AAL_SDS_CHAN_SPD_10M = 0,
    AAL_SDS_CHAN_SPD_100M,
    AAL_SDS_CHAN_SPD_1G,
    AAL_SDS_CHAN_SPD_500M,
    AAL_SDS_CHAN_SPD_10G,
    AAL_SDS_CHAN_SPD_2G5,
    AAL_SDS_CHAN_SPD_5G,
    MAX_AAL_SDS_CHAN_SPD_ABILITY
} aal_sds_chan_spd_ability_t;

typedef struct {
    ca_uint8_t ber_notify ;
    ca_uint8_t rxidle     ;
    ca_uint8_t clk_rdy    ;
}aal_xfi_status_t;

typedef struct {
    ca_uint8_t txdly           ;
    ca_uint8_t mode_125m       ;
    ca_uint8_t spdsel          ;
    ca_uint8_t dfe_en          ;
    ca_uint8_t leq_en          ;
    ca_uint8_t pdown           ;
    ca_uint8_t rx_en           ;
    ca_uint8_t rx_data_en      ;
    ca_uint8_t pow_pcix        ;
    ca_uint32_t autoneg_link_timer;
}aal_xfi_cfg_t;

typedef union {
  struct {
    ca_uint32_t txdly     : 1;
    ca_uint32_t mode_125m : 1;
    ca_uint32_t spdsel    : 1;
    ca_uint32_t dfe_en    : 1;
    ca_uint32_t leq_en    : 1;
    ca_uint32_t pdown     : 1;
    ca_uint32_t rx_en     : 1;
    ca_uint32_t rx_data_en: 1;
    ca_uint32_t pow_pcix  : 1;
    ca_uint32_t autoneg_link_timer  : 1;
    ca_uint32_t rsvd      : 22;
  } s ;
  ca_uint32_t     data32 ;

}aal_xfi_cfg_mask_t;

/*
######################################################################
# link partner ability, speed should be retrived from these registers
# then set to the per-port speed registers
######################################################################
WDIG_REG02=16 10,
wtg_sdsab_0_ablty[13:00]: WDIG_REG03=16 53, read WDIG_REG20[13:00],
wtg_sdsab_1_ablty[01:00]: WDIG_REG03=16 53, read WDIG_REG20[15:14],
wtg_sdsab_1_ablty[13:02]: WDIG_REG03=16 53, read WDIG_REG21[11:00],
wtg_sdsab_2_ablty[13:00]: WDIG_REG03=16 52, read WDIG_REG20[13:00],
wtg_sdsab_3_ablty[01:00]: WDIG_REG03=16 52, read WDIG_REG20[15:14],
wtg_sdsab_3_ablty[13:02]: WDIG_REG03=16 52, read WDIG_REG21[11:00],
SPD[3:0]=ablty{[13:12],[1:0]}
4'b0101:2.5G
4'b0010:1G
4'b0001:100M
4'b0000:10M

# page and reg definition
[9:5] : page
[4:0] : reg
TGR_PRO_0 : page 6
TGR_PRO_1 : page 7
WDIG : page 31
*/
typedef volatile union {
  struct {
    ca_uint16_t spd_0               : 1 ; /* bit 0 */
    ca_uint16_t spd_1               : 1 ; /* bit 1 */
    ca_uint16_t duplex              : 1 ; /* bit 2 */
    ca_uint16_t fiber_mode          : 1 ; /* bit 3 */
    ca_uint16_t link_ok             : 1 ; /* bit 4 */
    ca_uint16_t rx_fctrl_en         : 1 ; /* bit 5 */
    ca_uint16_t tx_fctrl_en         : 1 ; /* bit 6 */
    ca_uint16_t nway_en             : 1 ; /* bit 7 */
    ca_uint16_t mst_mode            : 1 ; /* bit 8 */
    ca_uint16_t nway_fault          : 1 ; /* bit 9 */
    ca_uint16_t eee_100m            : 1 ; /* bit 10 */
    ca_uint16_t eee_1g              : 1 ; /* bit 11 */
    ca_uint16_t spd_2               : 1 ; /* bit 12 */
    ca_uint16_t spd_3               : 1 ; /* bit 13 */
    ca_uint16_t eee                 : 1 ; /* bit 14 */
    ca_uint16_t reserved            : 1 ; /* bit 15 */
  } bf ;
  ca_uint16_t     wrd ;
} sds_chan_ability_t;

extern ca_status_t aal_xfi_cfg_get(
    CA_IN  ca_device_id_t     device_id,
    CA_IN  ca_uint32_t        xfi_idx,
    CA_OUT aal_xfi_cfg_t     *config);

extern ca_status_t aal_xfi_link_status_get(
    CA_IN  ca_device_id_t     device_id,
    CA_IN  ca_uint32_t        xfi_idx,
    CA_OUT ca_boolean_t      *link_up);

extern ca_status_t aal_xfi_cfg_set(
    CA_IN  ca_device_id_t        device_id,
    CA_IN  ca_uint32_t        xfi_idx,
    CA_IN  aal_xfi_cfg_mask_t mask,
    CA_IN aal_xfi_cfg_t     *config);

extern ca_status_t aal_xfi_status_get(
    CA_IN  ca_device_id_t        device_id,
    CA_IN  ca_uint32_t        xfi_idx,
    CA_OUT aal_xfi_status_t  *status);

extern ca_status_t aal_xfi_init(/*CODEGEN_IGNORE_TAG*/
    CA_IN  ca_device_id_t  device_id);

extern ca_status_t aal_xfi_speed_set(
    CA_IN  ca_device_id_t device_id,
    CA_IN  ca_uint32_t pcs_index,
    CA_IN  ca_uint32_t speed);

extern ca_status_t aal_xfi_speed_get(
    CA_IN  ca_device_id_t device_id,
    CA_IN  ca_uint32_t pcs_index,
    CA_OUT ca_uint32_t *speed);

extern ca_status_t aal_xfi_usxgmii_an_tp_get(
	CA_IN  ca_device_id_t device_id,
	CA_IN  ca_uint32_t    pcs_index,
	CA_OUT ca_uint32_t    *an_tp);
	
extern ca_status_t aal_xfi_usxgmii_an_tp_set(
	ca_device_id_t device_id,
	ca_uint32_t    pcs_index,
	ca_uint32_t    an_tp);
	
extern ca_status_t aal_xfi_autoneg_set(
    CA_IN ca_device_id_t device_id,
    CA_IN ca_uint32_t    pcs_index,
    CA_IN ca_boolean_t   autoneg_enable);

extern ca_status_t aal_xfi_autoneg_get(
    CA_IN  ca_device_id_t device_id,
    CA_IN  ca_uint32_t  pcs_index,
    CA_OUT ca_boolean_t  *autoneg_enable);

extern ca_status_t aal_xfi_autoneg_restart(/*CODEGEN_IGNORE_TAG*/
    CA_IN  ca_device_id_t device_id,
    CA_IN  ca_uint32_t    pcs_index);

extern void aal_xfi_reset(/*CODEGEN_IGNORE_TAG*/
    CA_IN  ca_device_id_t device_id,
    CA_IN  aal_phy_sxgmii_pcs_control_index_t xfi);

extern  ca_uint32_t aal_xfi_port2xfi(/*CODEGEN_IGNORE_TAG*/
    CA_IN  ca_port_id_t aal_port);

extern ca_status_t aal_xfi_link_toggle_rx_en(
	CA_IN  ca_device_id_t	 device_id,
	CA_IN  ca_uint32_t		  xfi_idx);
	
#endif /* __AAL_XFI_H__ */

