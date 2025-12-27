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
	XFI_RX_EQSEL_MODE_AUTO = 0,
	XFI_RX_EQSEL_MODE_MANUAL,
	MAX_XFI_RX_EQSEL_MODE,
} aal_xfi_rx_eqsel_mode_t;

typedef enum {
	XFI_TX_MAINAMP_MODE_DIS = 0,
	XFI_TX_MAINAMP_MODE_EN,
	MAX_XFI_TX_MAINAMP_MODE,
} aal_xfi_tx_mainamp_mode_t;

typedef enum {
	XFI_TX_PREAMP_MODE_DIS = 0,
	XFI_TX_PREAMP_MODE_EN,
	MAX_XFI_TX_PREAMP_MODE,
} aal_xfi_tx_preamp_mode_t;

typedef enum {
	XFI_TX_POSTAMP_MODE_DIS = 0,
	XFI_TX_POSTAMP_MODE_EN,
	MAX_XFI_TX_POSTAMP_MODE,
} aal_xfi_tx_postamp_mode_t;

typedef struct {
    ca_uint8_t  ber_notify;
    ca_uint8_t  rxidle;
    ca_uint8_t  clk_rdy;
    ca_uint32_t sfppcserrcnt;
}aal_xfi_status_t;

typedef struct {
    ca_uint8_t txdly;
    ca_uint8_t mode_125m;
    ca_uint8_t spdsel;
    ca_uint8_t dfe_en;
    ca_uint8_t leq_en;
    ca_uint8_t ckref_sel;
    ca_uint8_t clkout_en;
    ca_uint8_t ckref_test_en;
    ca_uint8_t pdown;
    ca_uint8_t rx_en;
    ca_uint8_t rx_data_en;
    ca_uint8_t pow_pcix;
    ca_uint32_t autoneg_link_timer;
}aal_xfi_cfg_t;

typedef union {
  struct {
    ca_uint32_t txdly     : 1;
    ca_uint32_t mode_125m : 1;
    ca_uint32_t spdsel    : 1;
    ca_uint32_t dfe_en    : 1;
    ca_uint32_t leq_en    : 1;
    ca_uint32_t ckref_sel : 1;
    ca_uint32_t clkout_en  : 1;
    ca_uint32_t ckref_test_en : 1;
    ca_uint32_t pdown     : 1;
    ca_uint32_t rx_en     : 1;
    ca_uint32_t rx_data_en: 1;
    ca_uint32_t pow_pcix  : 1;
    ca_uint32_t autoneg_link_timer  : 1;
    ca_uint32_t rsvd      : 22;
  } s ;
  ca_uint32_t     data32 ;

}aal_xfi_cfg_mask_t;

typedef union {
	struct {
		ca_uint32_t reg0_eq_selreg : 1;
		ca_uint32_t reg0_filter_out: 1;
		ca_uint32_t rsvd           : 30;
	} s;
	ca_uint32_t u32;
} aal_xfi_rx_eql_mask_t;

typedef struct {
	ca_uint8_t reg0_eq_selreg;
	ca_uint8_t reg0_filter_out;
} aal_xfi_rx_eql_t;

typedef union {
	struct {
		ca_uint32_t reg0_main_en : 1;
		ca_uint32_t reg0_main_amp: 1;
		ca_uint32_t reg0_pre_en  : 1;
		ca_uint32_t reg0_pre_amp : 1;
		ca_uint32_t reg0_post_en : 1;
		ca_uint32_t reg0_post_amp: 1;
		ca_uint32_t rsvd         : 26;
	} s;
	ca_uint32_t u32;
} aal_xfi_tx_amp_mask_t;

typedef struct {
	ca_uint32_t reg0_main_en ;
	ca_uint32_t reg0_main_amp;
	ca_uint32_t reg0_pre_en  ;
	ca_uint32_t reg0_pre_amp ;
	ca_uint32_t reg0_post_en ;
	ca_uint32_t reg0_post_amp;
} aal_xfi_tx_amp_t;

/* for PRBS patterns for link testing */
typedef enum {
	XFI_PRBS_7 = 0,
	XFI_PRBS_15 = 1,
	XFI_PRBS_23 = 2,
	XFI_PRBS_31 = 3,
} xfi_prbs_k_t;


extern ca_status_t aal_xfi_cfg_get(
    CA_IN  ca_device_id_t     device_id,
    CA_IN  ca_uint32_t        xfi_idx,
    CA_OUT aal_xfi_cfg_t     *config);

extern ca_status_t aal_xfi_link_status_get(
    CA_IN  ca_device_id_t     device_id,
    CA_IN  ca_uint32_t        xfi_idx,
    CA_OUT ca_boolean_t      *link_up);

extern ca_status_t aal_xfi_qxgmii_link_status_get(/*CODEGEN_IGNORE_TAG*/
        CA_IN  ca_device_id_t    device_id,
        CA_IN  ca_uint32_t       aal_port,
        CA_OUT aal_phy_link_status_t *link_status);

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

extern ca_status_t aal_xfi_link_recov (
	CA_IN  ca_device_id_t	 device_id,
	CA_IN  ca_uint32_t		  xfi_idx);
	
extern ca_status_t aal_xfi_rx_eql_set(
	CA_IN ca_device_id_t        device_id,
	CA_IN ca_uint32_t           xfi_idx,
	CA_IN aal_xfi_rx_eql_mask_t rxeql_mask,
	CA_IN aal_xfi_rx_eql_t*     rxeql);

extern ca_status_t aal_xfi_rx_eql_get(
	CA_IN  ca_device_id_t    device_id,
	CA_IN ca_uint32_t        xfi_idx,
	CA_OUT aal_xfi_rx_eql_t* rxeql);

extern ca_status_t aal_xfi_tx_amp_set(
	CA_IN ca_device_id_t        device_id,
	CA_IN ca_uint32_t           xfi_idx,
	CA_IN aal_xfi_tx_amp_mask_t txamp_mask,
	CA_IN aal_xfi_tx_amp_t*     txamp);

extern ca_status_t aal_xfi_tx_amp_get(
	CA_IN ca_device_id_t    device_id,
	CA_IN ca_uint32_t       xfi_idx,
	CA_OUT aal_xfi_tx_amp_t* txamp);


extern ca_status_t
aal_xfi_debug_set(
	CA_IN ca_device_id_t device_id,
	CA_IN ca_uint32_t    dbg_sel,
	CA_IN ca_uint32_t    opt);

extern ca_status_t
aal_xfi_debug_get(
	CA_IN ca_device_id_t device_id,
	CA_OUT ca_uint32_t*  dbg_sel,
	CA_OUT ca_uint32_t*  opt);

ca_status_t aal_xfi_serdes_prbs_generate( /*CODEGEN_IGNORE_TAG*/
	ca_device_id_t device_id,
        ca_boolean_t   polarity,
        xfi_prbs_k_t   xfi_prbs_k,
        ca_uint32_t    port_id);

ca_status_t aal_xfi_serdes_prbs_check( /*CODEGEN_IGNORE_TAG*/
	ca_device_id_t device_id,
	xfi_prbs_k_t   xfi_prbs_k,
	ca_uint32_t    port_id);

ca_status_t aal_xfi_serdes_prbs_counters_get( /*CODEGEN_IGNORE_TAG*/
	ca_uint32_t *prbs_error,
	ca_uint32_t    port_id);

ca_status_t aal_xfi_linkspdctl_set( /*CODEGEN_IGNORE_TAG*/
	ca_device_id_t dev_id,
	ca_uint32_t    pcs_idx,
	aal_xfi_speed_mode_t speed);

#endif /* __AAL_XFI_H__ */

