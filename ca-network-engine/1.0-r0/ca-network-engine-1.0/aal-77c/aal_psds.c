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
 *
 * File   : aal_psds.c
 * Brief  : ASIC PON SERDES common driver
 * History:
 *          2017-07-10 initial
 *
 */
#include <soc/cortina/registers.h>
#include "util_misc.h"
#include "aal_table.h"
#include "ca_aal_proc.h"
#include "aal_pon.h"
#include "aal_psds.h"
#include "ca-scfg/scfg.h"
#include "ca_serdes.h"

//#define __SDS_DEBUG__  1

#define __SDS_CHK_TIMEOUT  1000 /* ms */
#define __SDS_CSR_NUM      512
#define __SDS_BYPASS_MSG_NUM 100 
ca_uint32_t g_psds_benout_state = 0;    /* save BENOUT state initialized by software */

typedef struct { /* Hardware register init table entry */
    ca_uint32_t  reg_addr;
    ca_uint32_t  value;
}__reg_cfg_t;

/* PON SerDes debug option:
 * 0: disable all debug
 * 1: enable debug for serdes profile loading from local table
 * 255: re-init serdes
 * others: reserved
 */
static ca_uint32_t  g_psds_debug = 0;
static ca_uint32_t  g_bypass_msg_cnt = __SDS_BYPASS_MSG_NUM;
/*
 * PON serdes Rx, Tx pins's polarity, used to connect with OPTIC Module/Transceiver
 */
static ca_uint8_t  g_psds_sds_mode     = 0xFF;
static ca_uint8_t  g_psds_rx_los_polarity = 0;
static ca_uint8_t  g_psds_tx_polarity_set     = 0;
static ca_uint8_t  g_psds_tx_polarity     = 0;
static void __psds_prof_reset(aal_psds_mode_t, ca_uint32_t);
static void __pon_polarity_set(ca_device_id_t);
static ca_status_t __pon_mode_to_sds_mode(ca_scfg_pon_mac_mode_t pon_mode, aal_psds_mode_t* sds_mode);
static ca_status_t __psds_burst_polarity_set(aal_psds_mode_t sds_mode, ca_uint32 polarity);
static ca_status_t __psds_burst_polarity_get(aal_psds_mode_t sds_mode, ca_uint32 *polarity);
static ca_status_t __psds_disable_gpon_los_rst(void);


/*
 * release PON serdes register interface reset
 */
static inline void __psds_csr_out_of_reset(void)
{
#ifndef CONFIG_CORTINA_BOARD_FPGA
    AAL_GLB_REG_FIELD_WRITE(GLOBAL_PON_CNTL, psds_reg_rst_n, 0);
    ca_mdelay(1);
    AAL_GLB_REG_FIELD_WRITE(GLOBAL_PON_CNTL, psds_reg_rst_n, 1);
    ca_mdelay(100);
#endif
}

/*
 * keep PON serdes analog and digital on reset
 */
static inline void
__psds_ad_reset(void)
{
#ifndef CONFIG_CORTINA_BOARD_FPGA
	AAL_GLB_REG_FIELD_WRITE(GLOBAL_PSDS_INIT_CNTL,POW_PCIX,0);
	ca_mdelay(1);
#endif
}

/*
 * bring PON serdes analog and digital logic out of reset
 */
static inline void 
__psds_ad_out_of_reset(void)
{
#ifndef CONFIG_CORTINA_BOARD_FPGA
	AAL_GLB_REG_FIELD_WRITE(GLOBAL_PSDS_INIT_CNTL,POW_PCIX,1);
	ca_mdelay(100);
#endif
}

/*
 * bring the PON serdes interface Gearbox and related logic out of reset
 */
static inline void 
__psds_gbox_out_of_reset(void)
{
#ifndef CONFIG_CORTINA_BOARD_FPGA
    AAL_GLB_REG_FIELD_WRITE(GLOBAL_PON_CNTL, pon_serdes_rst_n, 0);
    ca_mdelay(1);
    AAL_GLB_REG_FIELD_WRITE(GLOBAL_PON_CNTL, pon_serdes_rst_n, 1);
    ca_mdelay(100);
#endif
}

static inline void 
__psds_gbox_init(
	ca_uint32_t rx_bit_order, 
	ca_uint32_t tx_bit_order)
{
#ifndef CONFIG_CORTINA_BOARD_FPGA
    ca_printf("__psds_gbox_init  rx_bit_order %d, tx_bit_order %d\r\n", rx_bit_order, tx_bit_order);
    AAL_PON_REG_FIELD_WRITE(PSDS_GBOX_CTRL, rx_bit_ordering, rx_bit_order);
    AAL_PON_REG_FIELD_WRITE(PSDS_GBOX_CTRL, tx_bit_ordering, tx_bit_order);
    ca_mdelay(1);
#endif
}

static ca_uint32_t 
__soc_mode_get(
	ca_device_id_t device_id)
{
	ca_uint32_t  pon_mode = 0;

	pon_mode = aal_pon_mac_mode_get(device_id);
	if(pon_mode >= ONU_PON_MAC_MAX) {
		ca_printf("error: aal_pon_mac_mode_get FAIL, pon_mode = %d.\n", pon_mode);
		return epon_serdes_mode;
	}

	if ( CA_PON_MODE_IS_ETHERNET(pon_mode) ) {
		return active_ethernet_serdes_mode;
	} else if ( CA_PON_MODE_IS_GPON_FAMILY(pon_mode) ) {
		return gpon_serdes_mode;
	} else if ( CA_PON_MODE_IS_EPON_FAMILY(pon_mode) ) {
		return epon_serdes_mode;
	} else {
		return xfi_serdes_mode;
	}
}

/**__psds_prof_load_from_local
 * @brief: load PON SERDES parameters from local table like "_sds_revb_prof_table"
 */
static ca_status_t 
__psds_prof_load_from_local(
	aal_psds_mode_t sds_mode,
	ca_uint32_t     pon_chip_version)
{
#if 0 /*TBD for RTL8277C AAL*/    
    
#ifndef CONFIG_CORTINA_BOARD_FPGA
	ca_uint8_t  i     = 0;
	__reg_cfg_t *pcfg = &_sds_reva_prof_table[sds_mode][0];
	PSDS_RG24_t rg24;
	ca_uint32_t num   = sizeof(_sds_reva_prof_table[0]) /
		sizeof(_sds_reva_prof_table[0][0]);

	ca_printf("Load PON SerDes profile from local table of version:%s\n",
		"A");

	for(i = 0; i < num; i++){
		if ( 0 == pcfg[i].reg_addr ) {
			continue;
		}

		if(ca_aal_debug & AAL_DBG_PSDS) {
			ca_printf("load reg %#x, value %#x\n",pcfg[i].reg_addr,pcfg[i].value);
		}

		if ( (pcfg[i].reg_addr & 0xFFFF0000) == (PSDS_RG00 & 0xFFFF0000) ) { /* SERDES parameters */
			if ( PSDS_RG24 == pcfg[i].reg_addr ) {
				rg24.wrd = pcfg[i].value;
				rg24.bf.REG_BEN_POR_SEL = (g_psds_tx_polarity << 1);
				ca_printf("change PSDS_RG24 value from %#x to %#x\n",pcfg[i].value,rg24.wrd);
				pcfg[i].value = rg24.wrd;
			}
			AAL_PON_REG_WRITE((pcfg[i].value),(pcfg[i].reg_addr));
		} else {
			AAL_GLB_REG_WRITE((pcfg[i].value),(pcfg[i].reg_addr));
		}

		if ( i > 132 ) /* start serdes */ {
			ca_mdelay(100);
		} else if ( i > 121 ) /* enable features */ {
			ca_mdelay(1);
		} else {
			ca_udelay(10);
		}
	}

	__psds_prof_reset(sds_mode, pon_chip_version);
#endif

#endif
	return CA_E_OK;
}

/**__psds_prof_load_from_file
 * @brief: load PON SERDES parameters from files like serdes_gpon.txt/serdes_default_gpon.txt .etc
 */
static ca_status_t 
__psds_prof_load_from_file(
	aal_psds_mode_t sds_mode,
	ca_uint32_t     pon_chip_version)
{
#ifndef CONFIG_CORTINA_BOARD_FPGA
	struct Serdes *serdes      = NULL;
	int i = 0, readback_idx = 0, delay_idx = 0;
	ca_uint32_t   *column      = NULL;
	ca_uint32_t   csr_addr     = 0;

	serdes = load_pon_serdes(sds_mode, pon_chip_version);
	if ( serdes == NULL ) {
		return CA_E_NOT_FOUND;
	}

	readback_idx = serdes->column_num;
	delay_idx = serdes->column_num + 1;

	column = serdes->cells;
	//ca_printf("SerDes Param : idx=%d, row=%d, column=%d, cells=%d \n", serdes->value_index, serdes->row_num, serdes->column_num, serdes->cells);

	for(i = 0; i < serdes->row_num && i < __SDS_CSR_NUM; ++i){
#ifdef __SDS_DEBUG__
		ca_printf("SerDes Param 0x%08X: 0x%08X 0x%08X 0x%08X\n",
			column[0],
			column[serdes->value_index],
			column[readback_idx],column[delay_idx]);
#endif
		csr_addr = (column[0] & 0x0000FFFF) | (PSDS_PON_PRBS_CONTROL & 0xFFFF0000); /* make register address from file */
		AAL_PON_REG_WRITE(column[serdes->value_index],csr_addr); /* write register */

		if ( column[delay_idx] ) { /* delay from files */
			ca_udelay(column[delay_idx]);
		} else { /* other registers */
			ca_udelay(10);
		}
		column += serdes->column_num + 2;
	}

	free_serdes(serdes);
#endif

	return CA_E_OK;
}


/**__psds_prof_load
 * @brief: load PON SERDES parameters
 */
static void 
__psds_prof_load(
	aal_psds_mode_t  sds_mode)
{
#ifndef CONFIG_CORTINA_BOARD_FPGA
	/* load from SerDes file, if failed, then load from local table */
	if (CA_E_OK != __psds_prof_load_from_file(sds_mode,
		g_pon_chip_version)) {
		ca_printf("ca-pon: load PON SerDes configuration from SerDes file failed\r\n");
	} else {
		ca_printf("ca-pon: load PON SerDes configuration from SerDes file successfully\r\n");
	}
#endif
}

/**__psds_cdr_reset
 * @brief: Disable&Enable rx_en of cdr and power down&up cdr.
 */
static void
__psds_cdr_reset(
	void)
{

#ifndef CONFIG_CORTINA_BOARD_FPGA
	/* RTL8277C SDS IP will control the cdr automatically, should RTL8277C AAL*/
	ca_uint8_t reg_page=0x20; //ANA_MISC_REG00
	ca_uint8_t reg_num=0; //ANA_MISC_REG00
	ca_uint32_t reg_data=0;

	AAL_PON_REG_WRITE((0x80000000 |(reg_page << 5) |(reg_num)), PSDS_REG_ACCESS);
	reg_data = AAL_PON_REG_READ(PSDS_REG_DATAOUT);
	reg_data = (reg_data & 0xFFFFFF0F) | 0x80; //set pdown=1, rx_en=0
	AAL_PON_REG_WRITE(reg_data, PSDS_REG_DATAIN);
	AAL_PON_REG_WRITE((0xC0000000 |(reg_page << 5) |(reg_num)), PSDS_REG_ACCESS);
	ca_mdelay(1);

	reg_data = (reg_data & 0xFFFFFF0F) | 0xD0; //enable pdown & rx_en
	AAL_PON_REG_WRITE(reg_data, PSDS_REG_DATAIN);
	AAL_PON_REG_WRITE((0xC0000000 |(reg_page << 5) |(reg_num)), PSDS_REG_ACCESS);
	ca_mdelay(1);

	reg_data = (reg_data & 0xFFFFFF0F) | 0x70; //set pdown=0, rx_en=1
	AAL_PON_REG_WRITE(reg_data, PSDS_REG_DATAIN);
	AAL_PON_REG_WRITE((0xC0000000 |(reg_page << 5) |(reg_num)), PSDS_REG_ACCESS);
	ca_mdelay(1);

	reg_data = (reg_data & 0xFFFFFF0F) | 0x00; //disable pdown & rx_en
	AAL_PON_REG_WRITE(reg_data, PSDS_REG_DATAIN);
	AAL_PON_REG_WRITE((0xC0000000 |(reg_page << 5) |(reg_num)), PSDS_REG_ACCESS);
	ca_mdelay(1);
#endif
}

static ca_status_t __psds_sync(aal_psds_mode_t sds_mode)
{
#ifndef CONFIG_CORTINA_BOARD_FPGA
	ca_uint32_t timeout1 = 0, status = 0;
	PSDS_RGB8_t mask = {
		.bf.RX_LOS = 1,
		.bf.rsrvd1 = 0,
		.bf.CKRDY_RX = 1,
		.bf.CKRDY_TX = 1,
		.bf.CKRDY_MPCP = 1,
		.bf.RXIDLE = 0,
		.bf.BER_NOTIFY = 1,
		.bf.rsrvd2 = 0};
	PSDS_RGB8_t goal = {
		.bf.RX_LOS = 0,
		.bf.rsrvd1 = 0,
		.bf.CKRDY_RX = 1,
		.bf.CKRDY_TX = 1,
		.bf.CKRDY_MPCP = 1,
		.bf.RXIDLE = 0,
		.bf.BER_NOTIFY = 1,
		.bf.rsrvd2 = 0};

	switch(sds_mode) {
	case AAL_PSDS_MODE_ETHERNET_10G:
	case AAL_PSDS_MODE_ETHERNET_1250M:
	case AAL_PSDS_MODE_ETHERNET_3125M:
		mask.bf.CKRDY_MPCP = 0;
		goal.bf.CKRDY_MPCP = 0;
		break;
	default:
		;
	}

	do{
		status = AAL_PON_REG_READ(PSDS_RGB8);
		if ((status & mask.wrd) == goal.wrd) {
			/* Recovering clock CLK_WR is active; */
			ca_printf("INFO: PON SERDES Rx clock locked OK, status = %#x.\n",status);
			return CA_E_OK;
		}
		ca_mdelay(1);
	}while(timeout1++ < __SDS_CHK_TIMEOUT);

	ca_printf("INFO: PON SERDES Rx clock status = %#x.\n",status);
#endif
	return CA_E_TIMEOUT;
}

static void __psds_eth_mode_reset(ca_uint32_t pon_mac_mode)
{
	AAL_GLB_REG_WRITE(0x30f, GLOBAL_PON_CNTL);
}

static void __psds_eth_csr_reset(ca_uint32_t pon_mac_mode)
{
	AAL_GLB_REG_WRITE(0x30000, GLOBAL_EPON_CNTL);
	ca_mdelay(100);
	AAL_GLB_REG_WRITE(0x30200, GLOBAL_EPON_CNTL);
	ca_mdelay(100);
}

static void __psds_eth_datapath_csr_reset(void)
{
	GLOBAL_PON_CNTL_t pon_cntl = {0};
	pon_cntl.wrd = AAL_GLB_REG_READ(GLOBAL_PON_CNTL);
	pon_cntl.bf.puc_reset = 1;
	pon_cntl.bf.pdc_reset = 1;
	pon_cntl.bf.psds_reg_rst_n = 1;
	pon_cntl.bf.pon_serdes_rst_n = 1;
	pon_cntl.bf.epon_mode = 1;
	AAL_GLB_REG_WRITE(pon_cntl.wrd, GLOBAL_PON_CNTL);
	ca_mdelay(100);
}

static void __psds_eth_xg_pcs_init(void)
{
	EPON_XGEPN_XGPCS_RX_RXCNTRL_t xgpcs_rxcntrl = {0};
	EPON_XGEPN_XGPCS_TX_TXCNTRL_t xgpcs_txcntrl = {0};

	/* xg pcs rx init */
	xgpcs_rxcntrl.wrd = 0;
	xgpcs_rxcntrl.bf.dontFilterFsig = 1;
	xgpcs_rxcntrl.bf.latchEach1e = 1;
	AAL_PON_REG_WRITE(xgpcs_rxcntrl.wrd, EPON_XGEPN_XGPCS_RX_RXCNTRL);
	ca_mdelay(1);

	/* xg pcs tx init */
	xgpcs_txcntrl.wrd = 0;
	xgpcs_txcntrl.bf.close_laser_advance_en = 1;
	xgpcs_txcntrl.bf.laserctrlpolarity = 1;
	xgpcs_txcntrl.bf.laserctrldelay = 2;
	AAL_PON_REG_WRITE(xgpcs_txcntrl.wrd, EPON_XGEPN_XGPCS_TX_TXCNTRL);
	ca_mdelay(1);
}

static ca_status_t __psds_eth_mac_disable(
	ca_device_id_t device_id,
	ca_port_id_t port_id)
{
	aal_epon_mac_ctrl_msk_t mac_ctrl_mask = {0};
	aal_epon_mac_ctrl_t mac_ctrl = {0};

	/* Disable xmac, rxmac, txmac. Enable them after puc/pdc init */
	memset(&mac_ctrl, 0, sizeof(mac_ctrl));
	mac_ctrl.rx_xg_ena= CA_FALSE;
	mac_ctrl.tx_xg_ena= CA_FALSE;
	mac_ctrl.rx_xg_psize_max= AAL_MTU_DEFAULT;
	mac_ctrl.rx_xg_flowctrl_en= 1;
	mac_ctrl.tx_xg_ipg= 12;
	mac_ctrl.rx_1g_ena= CA_FALSE;
	mac_ctrl.tx_1g_ena= CA_FALSE;
	mac_ctrl.tx_1g_ipg= 12;
	mac_ctrl.tx_1g_psize_max_ena= 0;
	mac_ctrl.tx_1g_psize_max= AAL_MTU_DEFAULT;
	mac_ctrl.tx_1g_8b_preamble_ena= 0;
	mac_ctrl.tx_1g_crc8_order= AAL_PON_CRC8_MODE_NORMAL;
	mac_ctrl.tx_1g_crc32_regen_en= 1;
	mac_ctrl.tx_1g_drain_ena= 0;

	memset(&mac_ctrl_mask,  0, sizeof(mac_ctrl_mask));
	mac_ctrl_mask.u32= 0;
	mac_ctrl_mask.s.rx_xg_ena= 1;
	mac_ctrl_mask.s.tx_xg_ena= 1;
	mac_ctrl_mask.s.tx_xg_ipg= 1;
	mac_ctrl_mask.s.rx_xg_psize_max= 1;
	mac_ctrl_mask.s.rx_xg_flowctrl_en= 1;
	mac_ctrl_mask.s.rx_1g_ena= 1;
	mac_ctrl_mask.s.tx_1g_ena= 1;
	mac_ctrl_mask.s.tx_1g_ipg= 1;
	mac_ctrl_mask.s.tx_1g_psize_max_ena= 1;
	mac_ctrl_mask.s.tx_1g_psize_max= 1;
	mac_ctrl_mask.s.tx_1g_8b_preamble_ena= 1;
	mac_ctrl_mask.s.tx_1g_crc8_order= 1;
	mac_ctrl_mask.s.tx_1g_crc32_regen_en= 1;
	mac_ctrl_mask.s.tx_1g_drain_ena= 1;
	return aal_epon_mac_cfg_set(device_id, port_id, mac_ctrl_mask,
		&mac_ctrl);
}

ca_status_t aal_psds_rx_polarity_set(
	CA_IN ca_device_id_t device_id,
	CA_IN ca_uint32_t    polarity)
{
#ifndef CONFIG_CORTINA_BOARD_FPGA
	/* Select the polarity of RX_LOS: 0: original, 1: inverted */
		AAL_GLB_REG_FIELD_WRITE(GLOBAL_IO_DRIVE_CONTROL,nu_ds,polarity);
#endif
	return CA_E_OK;
}

ca_status_t 
aal_psds_rx_polarity_get(
	CA_IN	ca_device_id_t	device_id,
	CA_OUT	ca_uint32_t*	polarity)
{
#ifndef CONFIG_CORTINA_BOARD_FPGA
	GLOBAL_IO_DRIVE_CONTROL_t cfg;

	CA_NULL_PTR_CHECK(polarity);
	cfg.wrd = AAL_GLB_REG_READ(GLOBAL_IO_DRIVE_CONTROL);
	*polarity = cfg.bf.nu_ds;
#endif
	return CA_E_OK;
}

ca_status_t aal_psds_tx_polarity_set(
	CA_IN ca_device_id_t device_id,
	CA_IN ca_uint32_t    polarity)
{
#ifndef CONFIG_CORTINA_BOARD_FPGA
	if((polarity != 0) &&(polarity != 1))
		return CA_E_PARAM;
	else {
		g_psds_tx_polarity = polarity;
		g_psds_tx_polarity_set = 1;	//burst polarity might be set before psds init, set to 1 to avoid reading from SCFG again
		return (__psds_burst_polarity_set(g_psds_sds_mode, g_psds_tx_polarity));
	}
#endif
	return CA_E_OK;
}

ca_status_t 
aal_psds_tx_polarity_get(
	CA_IN	ca_device_id_t	device_id,
	CA_OUT	ca_uint32_t*	polarity)
{
#ifndef CONFIG_CORTINA_BOARD_FPGA
	ca_status_t tx_polarity = 0;

	CA_NULL_PTR_CHECK(polarity);

	if(CA_E_OK !=__psds_burst_polarity_get(g_psds_sds_mode, &tx_polarity))
		return CA_E_ERROR;

	*polarity = tx_polarity;
#endif
	return CA_E_OK;
}

/**aal_psds_gbox_ctrl_set
 * @brief: Set PON SERDES GearBox configuration
 */
ca_status_t aal_psds_gbox_ctrl_set(
	CA_IN ca_device_id_t		device_id,
	CA_IN aal_psds_gbox_ctrl_mask_t	ctrl_mask,
	CA_IN aal_psds_gbox_ctrl_t*	ctrl)
{
#ifndef CONFIG_CORTINA_BOARD_FPGA
	PSDS_GBOX_CTRL_t  reg_data;

	CA_NULL_PTR_CHECK(ctrl);

	if(!ctrl_mask.data32) {
		return CA_E_OK;
	}

	reg_data.wrd = AAL_PON_REG_READ(PSDS_GBOX_CTRL);

	if(ctrl_mask.s.rx_bit_ordering)
		reg_data.bf.rx_bit_ordering             = ctrl->rx_bit_ordering;
	if(ctrl_mask.s.tx_bit_ordering)
		reg_data.bf.tx_bit_ordering             = ctrl->tx_bit_ordering;
	if(ctrl_mask.s.rx_elst_ff_rsync)
		reg_data.bf.rx_elst_ff_rsync            = ctrl->rx_elst_ff_rsync;
	if(ctrl_mask.s.tx_elst_ff_rsync)
		reg_data.bf.tx_elst_ff_rsync            = ctrl->tx_elst_ff_rsync;
	if(ctrl_mask.s.rx_1gepn_turbo_bit_ordering)
		reg_data.bf.rx_1gepn_turbo_bit_ordering = ctrl->rx_1gepn_turbo_bit_ordering;
	if(ctrl_mask.s.lpbk_rx_tx_near_en)
		reg_data.bf.lpbk_rx_tx_near_en          = ctrl->lpbk_rx_tx_near_en;
	if(ctrl_mask.s.lpbk_tx_rx_en)
		reg_data.bf.lpbk_tx_rx_en               = ctrl->lpbk_tx_rx_en;
	if(ctrl_mask.s.lao_en)
		reg_data.bf.lao_en                      = ctrl->lao_en;
	if(ctrl_mask.s.prbs_rx_en) {
		reg_data.bf.prbs_rx_en = ctrl->prbs_rx_en;
	}
	if(ctrl_mask.s.prbs_tx_en) {
		reg_data.bf.prbs_tx_en = ctrl->prbs_tx_en;
	}
	if(ctrl_mask.s.rxd_inv_en)
	{
		reg_data.bf.rxd_inv_en = ctrl->rxd_inv_en;
	}
	if(ctrl_mask.s.txd_inv_en)
	{
		reg_data.bf.txd_inv_en = ctrl->txd_inv_en;
	}

	AAL_PON_REG_WRITE(reg_data.wrd,PSDS_GBOX_CTRL);
#endif
	return CA_E_OK;
}

/**aal_psds_gbox_ctrl_get
 * @brief: Get PON SERDES GearBox configuration
 */
ca_status_t aal_psds_gbox_ctrl_get(
	CA_IN  ca_device_id_t                device_id,
	CA_OUT aal_psds_gbox_ctrl_t      *ctrl)
{
#ifndef CONFIG_CORTINA_BOARD_FPGA
	PSDS_GBOX_CTRL_t  reg_data;

	CA_NULL_PTR_CHECK(ctrl);

	reg_data.wrd = AAL_PON_REG_READ(PSDS_GBOX_CTRL);

	ctrl->prbs_rx_en                  =  reg_data.bf.prbs_rx_en;
	ctrl->prbs_tx_en                  =  reg_data.bf.prbs_tx_en;
	ctrl->rx_bit_ordering             =  reg_data.bf.rx_bit_ordering;
	ctrl->tx_bit_ordering             =  reg_data.bf.tx_bit_ordering;
	ctrl->rx_elst_ff_rsync            =  reg_data.bf.rx_elst_ff_rsync;
	ctrl->tx_elst_ff_rsync            =  reg_data.bf.tx_elst_ff_rsync;
	ctrl->rx_1gepn_turbo_bit_ordering =  reg_data.bf.rx_1gepn_turbo_bit_ordering;
	ctrl->lpbk_rx_tx_near_en          =  reg_data.bf.lpbk_rx_tx_near_en;
	ctrl->lpbk_tx_rx_en               =  reg_data.bf.lpbk_tx_rx_en;
	ctrl->lao_en                      =  reg_data.bf.lao_en;
	ctrl->rxd_inv_en                      =  reg_data.bf.rxd_inv_en;
	ctrl->txd_inv_en                      =  reg_data.bf.txd_inv_en;
#endif
	return CA_E_OK;
}
/** aal_psds_prbs_ctrl_set
 * @brief: Set PRBS configuration of PON SERDES
 */
ca_status_t
aal_psds_prbs_ctrl_set(
	CA_IN ca_device_id_t             device_id,
	CA_IN aal_psds_prbs_ctrl_mask_t  ctrl_mask,
	CA_IN aal_psds_prbs_ctrl_t      *ctrl)
{
#ifndef CONFIG_CORTINA_BOARD_FPGA
	PSDS_PRBS_CTRL_t  reg_data;

	CA_NULL_PTR_CHECK(ctrl);

	if ( !ctrl_mask.data32 ) {
		return CA_E_OK;
	}

	reg_data.wrd = AAL_PON_REG_READ(PSDS_PRBS_CTRL);
	if ( ctrl_mask.s.tx_prbs_mode ) {
		reg_data.bf.tx_prbs_mode = ctrl->tx_prbs_mode;
	}

	if ( ctrl_mask.s.tx_insrt_one_bit_err_once ) {
		reg_data.bf.tx_insertOneBitErrorOnce = ctrl->tx_insrt_one_bit_err_once;
	}

	if ( ctrl_mask.s.tx_insrt_one_bit_err ) {
		reg_data.bf.tx_insertOneBitError = ctrl->tx_insrt_one_bit_err;
	}

	if ( ctrl_mask.s.tx_invrt_prbs ) {
		reg_data.bf.tx_invertPrbs = ctrl->tx_invrt_prbs;
	}

	if ( ctrl_mask.s.tx_insrt_err_once ) {
		reg_data.bf.tx_insertErrorOnce = ctrl->tx_insrt_err_once;
	}

	if ( ctrl_mask.s.tx_insrt_err ) {
		reg_data.bf.tx_insertError = ctrl->tx_insrt_err;
	}

	if ( ctrl_mask.s.rx_prbs_mode ) {
		reg_data.bf.rx_prbs_mode = ctrl->rx_prbs_mode;
	}

	if ( ctrl_mask.s.rx_invrt_prbs ) {
		reg_data.bf.rx_invertPrbs = ctrl->rx_invrt_prbs;
	}

	if ( ctrl_mask.s.rx_clr_cnt ) {
		reg_data.bf.rx_clrCnt = ctrl->rx_clr_cnt;
	}

	if ( ctrl_mask.s.rx_prbs_enbl ) {
		reg_data.bf.rx_prbsEnabled = ctrl->rx_prbs_enbl;
	}

	if ( ctrl_mask.s.rx_ld_prbs_state ) {
		reg_data.bf.rx_loadPrbsState = ctrl->rx_ld_prbs_state;
	}

	AAL_PON_REG_WRITE(reg_data.wrd,PSDS_PRBS_CTRL);
	ca_mdelay(1);
#endif
	return CA_E_OK;
}
/** aal_psds_prbs_ctrl_get
 * @brief: Get PRBS configuration of PON SERDES
 */
ca_status_t
aal_psds_prbs_ctrl_get(
	CA_IN  ca_device_id_t            device_id,
	CA_OUT aal_psds_prbs_ctrl_t      *ctrl)
{
#ifndef CONFIG_CORTINA_BOARD_FPGA
	PSDS_PRBS_CTRL_t  reg_data;

	CA_NULL_PTR_CHECK(ctrl);

	reg_data.wrd = AAL_PON_REG_READ(PSDS_PRBS_CTRL);
	ctrl->tx_prbs_mode                 =  reg_data.bf.tx_prbs_mode;
	ctrl->tx_insrt_one_bit_err_once    =  reg_data.bf.tx_insertOneBitErrorOnce;
	ctrl->tx_insrt_one_bit_err         =  reg_data.bf.tx_insertOneBitError;
	ctrl->tx_invrt_prbs                =  reg_data.bf.tx_invertPrbs;
	ctrl->tx_insrt_err_once            =  reg_data.bf.tx_insertErrorOnce;
	ctrl->tx_insrt_err                 =  reg_data.bf.tx_insertError;
	ctrl->rx_prbs_mode                 =  reg_data.bf.rx_prbs_mode;
	ctrl->rx_invrt_prbs                =  reg_data.bf.rx_invertPrbs;
	ctrl->rx_clr_cnt                   =  reg_data.bf.rx_clrCnt;
	ctrl->rx_prbs_enbl                 =  reg_data.bf.rx_prbsEnabled;
	ctrl->rx_ld_prbs_state             =  reg_data.bf.rx_loadPrbsState;
#endif
	return CA_E_OK;
}

/**aal_psds_status_get
 * @brief: Get PON SERDES status
 */
ca_status_t aal_psds_status_get(
	CA_IN ca_device_id_t         device_id,
	CA_IN aal_psds_status_t*     sts)
{
#ifndef CONFIG_CORTINA_BOARD_FPGA
	PSDS_RGB8_t  reg_b8;
	PSDS_PRBS_ERR_CNT_H_t prbs_err_h;
	PSDS_PRBS_ERR_CNT_L_t prbs_err_l;

	CA_NULL_PTR_CHECK(sts);

	reg_b8.wrd = AAL_PON_REG_READ(PSDS_RGB8);
	prbs_err_h.wrd = AAL_PON_REG_READ(PSDS_PRBS_ERR_CNT_H);
	prbs_err_l.wrd = AAL_PON_REG_READ(PSDS_PRBS_ERR_CNT_L);

	sts->rx_los         = reg_b8.bf.RX_LOS;
	sts->ckrdy_rx       = reg_b8.bf.CKRDY_RX;
	sts->ckrdy_tx       = reg_b8.bf.CKRDY_TX;
	sts->ckrdy_mpcp     = reg_b8.bf.CKRDY_MPCP;
	sts->rxidle         = reg_b8.bf.RXIDLE;
	sts->ber_notify     = reg_b8.bf.BER_NOTIFY;
	sts->prbs_err_cnt   = (( prbs_err_h.bf.prbsErrCnt_h << 16 ) | prbs_err_l.bf.prbsErrCnt_l);

	if(ca_aal_debug & AAL_DBG_PSDS) {
		ca_printf(
			"%s: L%u, PON SERDES status = %#x, prbs_err_h %#x, prbs_err_l %#x\r\n",
			__FUNCTION__, __LINE__,
			reg_b8.wrd, prbs_err_h.bf.prbsErrCnt_h, prbs_err_l.bf.prbsErrCnt_l);
	}
#endif

	return CA_E_OK;
}

/** aal_psds_cfg_set :
 * @brief: Set PSDS configurations 
 */
ca_status_t
aal_psds_cfg_set(
	CA_IN ca_device_id_t		device_id,
	CA_IN aal_psds_cfg_mask_t	mask,
	CA_IN aal_psds_cfg_t*		config)
{
	ca_status_t	ret	=	CA_E_OK;
#if 0 /*TBD for RTL8277C AAL*/
#ifndef CONFIG_CORTINA_BOARD_FPGA
	ca_uint32_t	wr_rg9f = 0;
	aal_psds_rg9f_mask_t	rg9f_mask;
	aal_psds_rg9f_t		rg9f;

	if(mask.s.ckgphy_sel) {
		rg9f_mask.s.reg_ckgphy_sel = 1;
		rg9f.reg_ckgphy_sel = config->ckgphy_sel;
		wr_rg9f = 1;
	}

	if(wr_rg9f) {
		aal_psds_rg9f_set(device_id,rg9f_mask,&rg9f);
	}
#endif
#endif
	return ret;
}

ca_status_t
aal_psds_cfg_get(
	CA_IN	ca_device_id_t	device_id,
	CA_OUT	aal_psds_cfg_t*	config)
{
	ca_status_t	ret	=	CA_E_OK;
#if 0 /*TBD for RTL8277C AAL*/
#ifndef CONFIG_CORTINA_BOARD_FPGA
	aal_psds_rg9f_t	rg9f;

	CA_NULL_PTR_CHECK(config);

	aal_psds_rg9f_get(device_id,&rg9f);

	config->ckgphy_sel	=	rg9f.reg_ckgphy_sel;
#endif
#endif
	return	ret;
}

/*
 * initialize PON serdes mode
 */
static void __psds_mode_init(aal_psds_mode_t  sds_mode)
{
#ifndef CONFIG_CORTINA_BOARD_FPGA
    ca_uint8_t sd=1;
    ca_uint8_t sds=0;
    ca_uint8_t usx=0;

    switch(sds_mode) {
    case AAL_PSDS_MODE_XGEPON_SYM:
        sds = 0xC;
        usx = 0x3;
    break;
    case AAL_PSDS_MODE_XGEPON_ASYM:
        sds = 0xC;
        usx = 0x2;
    break;
    case AAL_PSDS_MODE_EPON:
        sds = 0xC;
        usx = 0x0;
    break;
    case AAL_PSDS_MODE_XGPON_SYM_25M:
        sds = 0x8;
        usx = 0x1;
    break;
    case AAL_PSDS_MODE_XGPON_ASYM_25M:
        sds = 0x8;
        usx = 0x2;
    break;
    case AAL_PSDS_MODE_GPON:
        sds = 0x8;
        usx = 0x0;
    break;
    case AAL_PSDS_MODE_ETHERNET_10G:
        sds = 0x1A;
        usx = 0x2;
        sd = 0;
    break;
    case AAL_PSDS_MODE_SGMII_1G:
        sds = 0x2;
        usx = 0x2;
        sd = 0;
    break;
    case AAL_PSDS_MODE_SGMII_2G5:
        sds = 0x12;
        usx = 0x2;
        sd = 0;
    break;
    case AAL_PSDS_MODE_FIBER_100M:
        sds = 0x5;
        usx = 0x2;
        sd = 0;
    break;
    case AAL_PSDS_MODE_FIBER_1G:
        sds = 0x4;
        usx = 0x2;
        sd = 0;
    break;
    case AAL_PSDS_MODE_USXGMII_10G:
        sds = 0xD;
        usx = 0x0;
        sd = 0;
    break;
    case AAL_PSDS_MODE_ETHERNET_1250M:
    case AAL_PSDS_MODE_ETHERNET_3125M:
    case AAL_PSDS_MODE_TUBO_EPON:
    default:
       ca_printf("%s: unknown PSDS mode:%d\n",__FUNCTION__, sds_mode);
	return;
    break;
    }

    AAL_PON_REG_FIELD_WRITE(PSDS_MODE, sd_s0, sd);
    AAL_PON_REG_FIELD_WRITE(PSDS_MODE, sds_mode_s0, sds);
    AAL_PON_REG_FIELD_WRITE(PSDS_MODE, usx_sub_mx_s0, usx);
    ca_udelay(10);

    // more PSDS setting for Ethernet modes
    switch(sds_mode) {
    case AAL_PSDS_MODE_ETHERNET_10G:
    case AAL_PSDS_MODE_USXGMII_10G:
        AAL_PON_REG_FIELD_WRITE(PSDS_MISC_CNTL_1, cfg_fb_on, 1);
        AAL_PON_REG_WRITE(0x00005cf4, PSDS_CH0_ABILITY);
        AAL_PON_REG_WRITE(0x00000000, PSDS_RESET);
        break;
    case AAL_PSDS_MODE_SGMII_1G:
    case AAL_PSDS_MODE_FIBER_1G:
        AAL_PON_REG_WRITE(0x00004cf6, PSDS_CH0_ABILITY);
        AAL_PON_REG_WRITE(0x00000000, PSDS_RESET);
        break;
    case AAL_PSDS_MODE_SGMII_2G5:
        AAL_PON_REG_WRITE(0x00005cf5, PSDS_CH0_ABILITY);
        AAL_PON_REG_WRITE(0x00000000, PSDS_RESET);
        break;
    case AAL_PSDS_MODE_FIBER_100M:
        AAL_PON_REG_WRITE(0x00004cf5, PSDS_CH0_ABILITY);
        AAL_PON_REG_WRITE(0x00000000, PSDS_RESET);
        break;
    default:
        break;
        ;
    }

#endif
}

/*
 * set PON serdes burst polarity. Each PON mode's page is different, please reference to the PSDS register table.
 */
static ca_status_t __psds_burst_polarity_set(aal_psds_mode_t sds_mode, ca_uint32 polarity)
{
#ifndef CONFIG_CORTINA_BOARD_FPGA
    ca_uint8_t reg_page=0; //SPD_EXT2PAGE_S0_REG22
    ca_uint8_t reg_num=22; //SPD_EXT2PAGE_S0_REG22
    ca_uint32_t reg_data=0;

    switch(sds_mode) {
    case AAL_PSDS_MODE_XGEPON_SYM:
    case AAL_PSDS_MODE_XGEPON_ASYM:
        reg_page = 60;
    break;
    case AAL_PSDS_MODE_EPON:
        reg_page = 62;
    break;
    case AAL_PSDS_MODE_XGPON_SYM_25M:
    case AAL_PSDS_MODE_XGPON_ASYM_25M:
        reg_page = 45;
    break;
    case AAL_PSDS_MODE_GPON:
        reg_page = 61;
    break;
    case AAL_PSDS_MODE_ETHERNET_10G:
    case AAL_PSDS_MODE_USXGMII_10G:
        reg_page = 60;
    break;
    case AAL_PSDS_MODE_SGMII_1G:
    case AAL_PSDS_MODE_FIBER_100M:
    case AAL_PSDS_MODE_FIBER_1G:
        reg_page = 57;
    break;
    case AAL_PSDS_MODE_SGMII_2G5:
        reg_page = 58;
    break;
    case AAL_PSDS_MODE_ETHERNET_1250M:
    case AAL_PSDS_MODE_ETHERNET_3125M:
    case AAL_PSDS_MODE_TUBO_EPON:
    default:
        ca_printf("%s: unknown PSDS mode:%d\n",__FUNCTION__, sds_mode);
        return CA_E_ERROR;
        break;
    }

    AAL_PON_REG_WRITE((0x80000000 |(reg_page << 5) |(reg_num)), PSDS_REG_ACCESS);
    reg_data = AAL_PON_REG_READ(PSDS_REG_DATAOUT);
    reg_data = (reg_data & 0xFFFFFCFF) | (polarity << 9);  //SPD_EXT2PAGE_S0_REG22, bit#9
    AAL_PON_REG_WRITE(reg_data, PSDS_REG_DATAIN);
    AAL_PON_REG_WRITE((0xC0000000 |(reg_page << 5) |(reg_num)), PSDS_REG_ACCESS);
#endif
    return CA_E_OK;
}

/*
 * get PON serdes burst polarity. Each PON mode's page is different, please reference to the PSDS register table.
 */
static ca_status_t __psds_burst_polarity_get(aal_psds_mode_t sds_mode, ca_uint32 *polarity)
{
    ca_uint32_t reg_data=0;
#ifndef CONFIG_CORTINA_BOARD_FPGA
    ca_uint8_t reg_page=0; //SPD_EXT2PAGE_S0_REG22
    ca_uint8_t reg_num=22; //SPD_EXT2PAGE_S0_REG22

    CA_NULL_PTR_CHECK(polarity);

    switch(sds_mode) {
    case AAL_PSDS_MODE_XGEPON_SYM:
    case AAL_PSDS_MODE_XGEPON_ASYM:
        reg_page = 60;
    break;
    case AAL_PSDS_MODE_EPON:
        reg_page = 62;
    break;
    case AAL_PSDS_MODE_XGPON_SYM_25M:
    case AAL_PSDS_MODE_XGPON_ASYM_25M:
        reg_page = 45;
    break;
    case AAL_PSDS_MODE_GPON:
        reg_page = 61;
    break;
    case AAL_PSDS_MODE_ETHERNET_10G:
    case AAL_PSDS_MODE_ETHERNET_1250M:
    case AAL_PSDS_MODE_ETHERNET_3125M:
        reg_page = 60;
    break;
    case AAL_PSDS_MODE_TUBO_EPON:
    default:
        ca_printf("%s: unknown PSDS mode:%d\n",__FUNCTION__, sds_mode);
        return CA_E_ERROR;
        break;
    }

    AAL_PON_REG_WRITE((0x80000000 |(reg_page << 5) |(reg_num)), PSDS_REG_ACCESS);
    reg_data = AAL_PON_REG_READ(PSDS_REG_DATAOUT);
    *polarity = ((reg_data & 0x200) >> 9);  //SPD_EXT2PAGE_S0_REG22, bit#9
#endif
    return CA_E_OK;
}

/*
 * disable GPON los reset function, only for GPON serial modes
 */
static ca_status_t __psds_disable_gpon_los_rst(void)
{
	ca_uint32_t reg_data=0;

	AAL_GLB_REG_FIELD_WRITE(GLOBAL_EPON_CNTL, epon_rst_n, 1);
	ca_printf("%s: EPON_GLB_SPARE_CFG:0x%08x\n",__FUNCTION__, AAL_PON_REG_READ(EPON_EPON_GLB_SPARE_CFG));
	reg_data = (AAL_PON_REG_READ(EPON_EPON_GLB_SPARE_CFG) | 0x80000000);
	ca_printf("%s: EPON_GLB_SPARE_CFG:0x%08x\n",__FUNCTION__, reg_data);
	AAL_PON_REG_WRITE(reg_data, EPON_EPON_GLB_SPARE_CFG);
	//AAL_GLB_REG_FIELD_WRITE(GLOBAL_EPON_CNTL, epon_rst_n, 0);
	ca_printf("%s: EPON_GLB_SPARE_CFG:0x%08x\n",__FUNCTION__, AAL_PON_REG_READ(EPON_EPON_GLB_SPARE_CFG));

	return CA_E_OK;
}

/**aal_psds_out_of_reset
 * @brief: release PON SERDES and acitve it
 */
ca_status_t
aal_psds_out_of_reset(
	CA_IN ca_device_id_t  device_id,
	CA_IN aal_psds_mode_t sds_mode)
{
	ca_status_t  ret = CA_E_OK;
#ifndef CONFIG_CORTINA_BOARD_FPGA
	__psds_ad_reset();
	__psds_csr_out_of_reset();
	__psds_mode_init(sds_mode);
	__psds_prof_load(sds_mode);
	__psds_burst_polarity_set(sds_mode, g_psds_tx_polarity);

	switch(sds_mode) {
	case AAL_PSDS_MODE_XGPON_SYM_25M:
	case AAL_PSDS_MODE_XGPON_ASYM_25M:
	case AAL_PSDS_MODE_GPON:
		__psds_disable_gpon_los_rst(); //GPON Serieal only
		break;
	default:
		break;
	}

	__psds_ad_out_of_reset();
	ret = __psds_sync(sds_mode);
	if ( ret != CA_E_OK ) {
		ca_printf("%s: Failed to do psds_sync\n",__FUNCTION__);
	}
	else {
		switch(sds_mode) {
		case AAL_PSDS_MODE_XGPON_SYM_25M:
		case AAL_PSDS_MODE_XGPON_ASYM_25M:
		case AAL_PSDS_MODE_GPON:
			AAL_GLB_REG_FIELD_WRITE(GLOBAL_EPON_CNTL, epon_rst_n, 0);
			break;
		default:
			break;
		}
	}
	__psds_gbox_out_of_reset();

#endif
	return ret;
}

/**aal_psds_eth_link_status_get
 * @brief: Get Link status of PON port under Active etherent mode
 */
ca_status_t aal_psds_eth_link_status_get(
	CA_IN ca_device_id_t device_id,
	CA_OUT ca_boolean_t  *link_up
	)
{
#ifndef CONFIG_CORTINA_BOARD_FPGA
	ca_boolean_t eth_mode = 0;
	ca_uint32_t speed = 0;

	CA_NULL_PTR_CHECK(link_up);

	AAL_GLB_REG_FIELD_READ(GLOBAL_PON_CNTL,epon_mode,eth_mode);

	if ( !eth_mode ) {
		ca_printf ( "%s: it's not active-Ethernet mode\n", __FUNCTION__ );
		return CA_E_CONFLICT;
	}

	AAL_GLB_REG_FIELD_READ(GLOBAL_EPON_CNTL,epon_onu_mode,speed);
	switch(speed) {
	case AAL_ONU_TYPE_10G_10G:
		AAL_PON_REG_FIELD_READ(PSDS_IF_STATUS, link_ok_tgxr0, *link_up);
		break;
	case AAL_ONU_TYPE_1G_1G:
	case AAL_ONU_TYPE_2_5G_2_5G:
		AAL_PON_REG_FIELD_READ(PSDS_IF_STATUS, sds01_sds_link_ok, *link_up);
		break;
	default:
		;
	}

	if(ca_aal_debug & AAL_DBG_PSDS) {
		ca_printf ( "%s: link status of active-Ethernet port is %u\n", __FUNCTION__, *link_up );
	}
#endif
	return CA_E_OK;
}

/**aal_psds_eth_reset
 * @brief: Reset PON SERDES under Active etherent mode,
 *         and set the Tx laser always ON
 * @note:  only works for Active etherent mode, and will cause more than 200ms delay
 */
ca_status_t aal_psds_eth_reset(
	CA_IN ca_device_id_t device_id,
	CA_IN ca_uint32_t pon_mac_mode)
{
	aal_psds_mode_t sds_mode = AAL_PSDS_MODE_ETHERNET_10G;
	aal_psds_status_t status = {0};
	ca_port_id_t port_id = 0;
	ca_status_t ret =  CA_E_OK;
#ifndef CONFIG_CORTINA_BOARD_FPGA
	__psds_ad_reset();
	__pon_polarity_set(device_id);
	__psds_eth_mode_reset(pon_mac_mode);
	__psds_csr_out_of_reset();
	__pon_mode_to_sds_mode(pon_mac_mode, &sds_mode);
	g_psds_sds_mode = sds_mode;
	__psds_mode_init(sds_mode);
	__psds_prof_load(sds_mode);
	__psds_burst_polarity_set(sds_mode, g_psds_tx_polarity);
	__psds_ad_out_of_reset();
	ret = __psds_sync(sds_mode);
	if (ret != CA_E_OK)
		ca_printf("%s: Warning, failed to do psds_sync\n", __func__);

	aal_psds_status_get(device_id, &status);
	if (status.ckrdy_rx != 1 || status.ckrdy_tx != 1)
		ca_printf("%s: serdes clock is not ready. ckrdy_rx = %d, "
			"ckrdy_tx = %d\n", __func__, status.ckrdy_rx,
			status.ckrdy_tx);

	__psds_eth_csr_reset(pon_mac_mode);

#endif
	return CA_E_OK;

}


/** aal_psds_burst_enable:
 *     burst mode enable signal output enable.
 */
void aal_psds_burst_enable(
	CA_IN ca_device_id_t  device_id,
	CA_IN ca_boolean_t enable)
{
#ifndef CONFIG_CORTINA_BOARD_FPGA
	AAL_GLB_REG_FIELD_WRITE(GLOBAL_PSDS_INIT_CNTL,ben_oen,enable);
#endif
}


void aal_psds_burst_enable_get(
	CA_IN  ca_device_id_t  device_id,
	CA_OUT ca_boolean_t   *enable)
{
#ifndef CONFIG_CORTINA_BOARD_FPGA
	AAL_GLB_REG_FIELD_READ(GLOBAL_PSDS_INIT_CNTL, ben_oen, *enable);
#endif
}


/**
 * @__pon_mode_to_sds_mode
 * @brief: translate PON mode to SERDES working mode
 * @note:  PON SERDES support rate upto 10.3125Gbps, so support all below modes:
 *          - XGSPON: RX 9.95328G TX 9.95328G
  *         - XGPON1: RX 9.95328G TX 2.48832G
  *         - GPON: RX 2.48832G TX 1.24416G
  *         - 10G symmetric EPON: RX 10.3125G TX 10.3125G
  *         - 10g Asymmetric RX 10.3125G TX 1.25G
  *         - Tubo GEPON: RX 2.5G TX 1.25G
  *         - GEPON : RX 1.25G TX 1.25G
  *         - Active Ethernet : RX 10.3125G TX 10.3125G"
  */
static ca_status_t
__pon_mode_to_sds_mode(
	ca_scfg_pon_mac_mode_t pon_mode,
	aal_psds_mode_t*       sds_mode)
{
	switch(pon_mode){
	case ONU_PON_MAC_EPON_1G :
		*sds_mode = AAL_PSDS_MODE_EPON;
		break;
	case ONU_PON_MAC_EPON_D10G :
		*sds_mode = AAL_PSDS_MODE_XGEPON_ASYM;
		break;
	case ONU_PON_MAC_EPON_BI10G:
		*sds_mode = AAL_PSDS_MODE_XGEPON_SYM;
		break;
	case ONU_PON_MAC_GPON       :
		*sds_mode = AAL_PSDS_MODE_GPON;
		break;
	case ONU_PON_MAC_XGPON1    :
	case ONU_PON_MAC_NGPON2_D10G   :
		*sds_mode = AAL_PSDS_MODE_XGPON_ASYM_25M;
		break;
	case ONU_PON_MAC_XGSPON    :
	case ONU_PON_MAC_NGPON2    :
		*sds_mode = AAL_PSDS_MODE_XGPON_SYM_25M;
		break;
	case ONU_PON_MAC_ETHERNET_10G  :
		*sds_mode = AAL_PSDS_MODE_ETHERNET_10G;
		break;
	case ONU_PON_MAC_ETHERNET_1250M :
		*sds_mode = AAL_PSDS_MODE_ETHERNET_1250M;
		break;
	case ONU_PON_MAC_ETHERNET_3125M :
		*sds_mode = AAL_PSDS_MODE_ETHERNET_3125M;
		break;
	case ONU_PON_MAC_TURBO_EPON:
		*sds_mode = AAL_PSDS_MODE_TUBO_EPON;
		break;
	case ONU_PON_MAC_ETHERNET_SGMII_1G:
		*sds_mode = AAL_PSDS_MODE_SGMII_1G;
		break;
	case ONU_PON_MAC_ETHERNET_SGMII_2G5:
		*sds_mode = AAL_PSDS_MODE_SGMII_2G5;
		break;
	case ONU_PON_MAC_ETHERNET_FIBER_100M:
		*sds_mode = AAL_PSDS_MODE_FIBER_100M;
		break;
	case ONU_PON_MAC_ETHERNET_FIBER_1G:
		*sds_mode = AAL_PSDS_MODE_FIBER_1G;
		break;
	case ONU_PON_MAC_ETHERNET_USXGMII_10G:
		*sds_mode = AAL_PSDS_MODE_USXGMII_10G;
		break;
	default:
		return CA_E_PARAM;
	}

	return CA_E_OK;
}

/** __pon_rx_polarity_init:
 *@brief: PON support inverting RX_LOS polarity, here init the configuration
 *@note:  the RX_LOS inverting will impact SERDES RX locking, should configure correctly
 */
static void __pon_rx_polarity_init(ca_device_id_t device_id)
{
	ca_uint8_t  rx_los_invert = 0;
	ca_status_t ret           = CA_E_OK;

	ret = ca_scfg_read(device_id,CFG_ID_PON_RX_LOS_POLARITY_INVERT,
		sizeof(rx_los_invert),&rx_los_invert);
	if ( CA_E_OK != ret ) {
		g_psds_rx_los_polarity = 0;
		ca_printf("ca-pon: read CFG_ID_PON_RX_LOS_POLARITY_INVERT fail, use default value 0.\r\n");
	} else {
		g_psds_rx_los_polarity = rx_los_invert;
	}

#ifndef CONFIG_CORTINA_BOARD_FPGA
    AAL_GLB_REG_FIELD_WRITE(GLOBAL_OPT_MODULE_CNTL, los_invert, g_psds_rx_los_polarity);
    ca_printf("ca-pon: init PON_RX_LOS_POLARITY_INVERT as %d.\r\n", g_psds_rx_los_polarity);
#endif
}

/** __pon_polarity_set
 *@brief: PON support inverting RX_LOS and LASER_BURST polarity, init here.
 *@note: RX_LOS polarity is set, and LASER_BURST polarity is stored
 */
static void __pon_polarity_set(ca_device_id_t device_id)
{
	ca_status_t ret = CA_E_OK;

	/* set pon RX_LOS polarity */
	__pon_rx_polarity_init(device_id);

	/* set pon laser burst tx polarity */
	if(g_psds_tx_polarity_set) /* already set, skip reading from scfg */
		return;

	ret = scfg_read(device_id, CFG_ID_PON_LASER_BURST_POLARITY,
		sizeof(g_psds_tx_polarity), (ca_uint8_t *)&g_psds_tx_polarity);
	if(ret != CA_E_OK){
		g_psds_tx_polarity = 0;
	}
}

/** aal_psds_init:
Steps:
1)    GLOBAL_PON_CNTL.psds_reg_rst_n = 1'b1
a.    This register release PON serdes register interface reset
2)    Based on PON working mode, need load the corresponding PON mode profile to registers
a.    The set of registers related to the PON mode described in chapter 2.3: PON serdes mode profile registers
3)    CLKGEN_PSDS_INIT_CNTL.POW_PCIX = 1'b1
a.    This register bring PON serdes analog and digital logic out of reset
4)    Load the PON serdes initialization sequence
a.    The PON serdes initialization sequence described in chapter 2.4: PON serdes initialization sequence
5)    GLOBAL_PON_CNTL.pon_serdes_reset_n = 1'b1
a.    This register bring the PON serdes interface Gearbox and related logic out of reset
*/
ca_status_t
aal_psds_init(
	CA_IN ca_device_id_t device_id,
	CA_IN ca_scfg_pon_mac_mode_t pon_mode)
{
#ifndef CONFIG_CORTINA_BOARD_FPGA
	static ca_uint32_t sds_init_done = 0;
	aal_psds_mode_t    sds_mode      = AAL_PSDS_MODE_NUM;
	const char         *mode_str[]     = {
		"XGEPON_SYM",
		"XGPON_SYM_25M",
		"XGPON_ASYM_25M",
		"GPON",
		"XGEPON_ASYM",
		"ETHERNET_10G",
		"EPON",
		"Tubo EPON",
		"ETHERNET_1250M",
		"ETHERNET_3125M",
		"SGMII_1G",
		"SGMII_2G5",
		"FIBER_100M",
		"FIBER_1G",
		"USXGMII_10G"
	};

	if(pon_mode >= ONU_PON_MAC_MAX) {
		return CA_E_CONFIG;
	}

	if(!sds_init_done) {
		__pon_polarity_set(device_id);
		ca_printf("ca-pon: init PON Tx laser polarity as %d\n",g_psds_tx_polarity);
	}

	__pon_mode_to_sds_mode(pon_mode,&sds_mode);

	if(sds_mode >= AAL_PSDS_MODE_NUM) {
		ca_printf("ca-psds: wrong SerDes mode : %d\n",sds_mode);
		return CA_E_NOT_SUPPORT;
	}
	g_psds_sds_mode = sds_mode;

	ca_printf("ca-pon: %s PON SerDes (mode: %s, reversion %c)\n",
		sds_init_done ? "re-init" : "init",mode_str[sds_mode],g_pon_chip_version);

	/* set PON mode */
	if(CA_PON_MODE_IS_EPON_FAMILY(pon_mode) || CA_PON_MODE_IS_ETHERNET(pon_mode)) {
		//ca_printf("EPON-SDS: being initialized ... ");
		AAL_GLB_REG_FIELD_WRITE(GLOBAL_PON_CNTL,epon_mode,0x1); /* EPON */
	} else {
		//ca_printf("GPON-SDS: being initialized ... ");
		AAL_GLB_REG_FIELD_WRITE(GLOBAL_PON_CNTL,epon_mode,0x0); /* GPON */
	}

	if(pon_mode == ONU_PON_MAC_EPON_BI10G) {
		AAL_GLB_REG_FIELD_WRITE(GLOBAL_EPON_CNTL,epon_onu_mode,0x3); /* 10G EPON mode */
	} else if(pon_mode == ONU_PON_MAC_EPON_D10G) {
		AAL_GLB_REG_FIELD_WRITE(GLOBAL_EPON_CNTL,epon_onu_mode,0x2); /* 10G-1G EPON mode */
	} else if(pon_mode == ONU_PON_MAC_EPON_1G) {
		AAL_GLB_REG_FIELD_WRITE(GLOBAL_EPON_CNTL,epon_onu_mode,0x1);/* 1G-1G EPON mode */
	} else if(pon_mode == ONU_PON_MAC_XGSPON) {
		AAL_GLB_REG_FIELD_WRITE(GLOBAL_GPON_CNTL,nxgs_mode,0x1); /* 10G-10G downstream*/
		AAL_GLB_REG_FIELD_WRITE(GLOBAL_GPON_CNTL,us10g_mode,0x1); /* 10G-10G upstream*/
	}

	/* configuration profile load and set */
	aal_psds_out_of_reset(device_id,sds_mode);

	/* gbox init */
	if(pon_mode == ONU_PON_MAC_EPON_D10G) {
		__psds_gbox_init(1,1);
	} else if (pon_mode == ONU_PON_MAC_EPON_1G) {
		__psds_gbox_init(1,1);
	} else {
		__psds_gbox_init(1,1);
	}

	if(!sds_init_done) {
		ca_printf("ca-pon: init PON SerDes OK\n");
	}

	sds_init_done = 1;
#endif 

	return CA_E_OK;
}

/** aal_psds_reset:
 * @brief: reset PON SERDES and wait the clock ready
 * @note: it is normally used for reset PON SERDES when Rx optic, before PON MAC enable
 */
ca_status_t
aal_psds_reset(
	CA_IN ca_device_id_t device_id,
	CA_IN ca_scfg_pon_mac_mode_t pon_mode)
{
#ifndef CONFIG_CORTINA_BOARD_FPGA
	aal_psds_gbox_ctrl_t psds_gbox_ctrl;
	PSDS_RGB8_t          rgb8;
	ca_uint32_t          wait_ms        = 0;

	rgb8.wrd = 0;
	memset(&psds_gbox_ctrl,0,sizeof( aal_psds_gbox_ctrl_t ));
	//
	// if tx/rx of prbs is enabled, don't reset psds.
	//
	aal_psds_gbox_ctrl_get(device_id,&psds_gbox_ctrl);
	if(unlikely(psds_gbox_ctrl.prbs_rx_en || psds_gbox_ctrl.prbs_tx_en)) {
		if(g_bypass_msg_cnt == __SDS_BYPASS_MSG_NUM && ( ca_aal_debug & AAL_DBG_PSDS )) {
			ca_printf(
				"%s: prbs is enabled, tx[%u], rx[%u]\n",
				__FUNCTION__,
				psds_gbox_ctrl.prbs_tx_en,
				psds_gbox_ctrl.prbs_rx_en);
		}
		g_bypass_msg_cnt = ((g_bypass_msg_cnt == 0) ?
			__SDS_BYPASS_MSG_NUM : (g_bypass_msg_cnt - 1));
		return CA_E_OK;
	}
	//
	// Reset  CDR
	//
	__psds_cdr_reset();

	AAL_PON_REG_FIELD_WRITE(PSDS_DEBUG_MONITOR_CTRL,dbg_CLK156_EN,1);
	//
	// wait for ber_notify=1 and rx_los=0 and ckrdy_tx=1 and ckrdy_rx=1
	//
	while(wait_ms++ < __SDS_CHK_TIMEOUT){
		ca_mdelay(1);

		rgb8.wrd = AAL_PON_REG_READ(PSDS_RGB8);

		if((rgb8.wrd & 0x8c01) != 0x8c00) {
			continue;
		}

		if(ca_aal_debug & AAL_DBG_PSDS) {
			ca_printf("ca-psds: re-initialization was completed in %d ms - status(%#x)\n",
				wait_ms,AAL_PON_REG_READ(PSDS_RGB8));
		}
		goto ERR_AAL_PSDS_RESET;
	}

	if(wait_ms > __SDS_CHK_TIMEOUT) {
		ca_printf("ca-psds: failed to re-initialize SERDES - status(%#x)\n",AAL_PON_REG_READ(PSDS_RGB8));
	}

ERR_AAL_PSDS_RESET:
#endif

	return CA_E_OK;
}

/*
 * debug CLI for re-init PON serdes
 */
ca_status_t
aal_psds_debug_set(
	CA_IN ca_device_id_t device_id,
	CA_IN ca_uint32_t debug_selection,
	CA_IN ca_uint32_t opt)
{
	ca_uint32_t pon_mac_mode = 0;
	char *help_str = "Usage: debug <parameter>\n\
            255 : re-init PON SerDes\n\
            254 : reset PON SerDes\n\
            253 : reset PON Active ethernet\n\
            1~0 : enable/disable SerDes debug mode, load SerDes configuration from default values or from SerDes files\n";

	ca_printf("%s\r\n",help_str);
	pon_mac_mode = aal_pon_mac_mode_get(device_id);

	if ( 255 == debug_selection ) {
		ca_printf("re-init PON SerDes ......\r\n");
		aal_psds_init(device_id,pon_mac_mode);
        aal_psds_burst_enable(device_id, TRUE);
	} else if ( 254 == debug_selection ) {
		ca_printf("reset PON SerDes ......\r\n");
		(void)aal_psds_reset(device_id,pon_mac_mode);
	} else if ( 253 == debug_selection ) {
		if (ONU_PON_MAC_ETHERNET_10G == pon_mac_mode) {
			ca_printf("reset 10G Active ethernet port ......\r\n");
			aal_psds_eth_reset(device_id, ONU_PON_MAC_ETHERNET_10G);
		} else if (ONU_PON_MAC_ETHERNET_1250M == pon_mac_mode) {
			ca_printf("reset 1G Active ethernet port ......\r\n");
			aal_psds_eth_reset(device_id, ONU_PON_MAC_ETHERNET_1250M);
		} else if (ONU_PON_MAC_ETHERNET_3125M == pon_mac_mode) {
			ca_printf("reset 2.5G Active ethernet port ......\r\n");
			aal_psds_eth_reset(device_id, ONU_PON_MAC_ETHERNET_3125M);
		} else {
			ca_printf("NOT support! Current PON mode is NOT Active ethernet!\r\n");
		}
	} else if(( 252 == debug_selection )) {
		aal_psds_init(device_id, opt);
	} else if(( 251 == debug_selection )) {
		aal_psds_eth_reset(device_id, pon_mac_mode);
	} else if ( debug_selection <= 1 ) {
		g_psds_debug = debug_selection;
		ca_printf("Set PON SerDes debug: %u\r\n",debug_selection);
	}

	return CA_E_OK;
}

/*
 * debug CLI for PON serdes init, fake function for CLI auto-generating
 */
ca_status_t aal_psds_debug_get(
	CA_IN ca_device_id_t device_id,
	CA_OUT ca_uint32_t*  debug_selection,
	CA_OUT ca_uint32_t*  opt)
{
	if ( NULL == debug_selection )
		return CA_E_PARAM;
	*debug_selection = g_psds_debug;

	return CA_E_OK;
}

#ifdef __KERNEL__

EXPORT_SYMBOL(aal_psds_reset);
EXPORT_SYMBOL(aal_psds_rx_polarity_get);
EXPORT_SYMBOL(aal_psds_rx_polarity_set);
EXPORT_SYMBOL(aal_psds_tx_polarity_get);
EXPORT_SYMBOL(aal_psds_tx_polarity_set);
EXPORT_SYMBOL(aal_psds_gbox_ctrl_set);
EXPORT_SYMBOL(aal_psds_gbox_ctrl_get);
EXPORT_SYMBOL(aal_psds_prbs_ctrl_set);
EXPORT_SYMBOL(aal_psds_prbs_ctrl_get);
EXPORT_SYMBOL(aal_psds_status_get);
EXPORT_SYMBOL(aal_psds_out_of_reset);
EXPORT_SYMBOL(aal_psds_burst_enable);
EXPORT_SYMBOL(aal_psds_burst_enable_get);
EXPORT_SYMBOL(aal_psds_eth_link_status_get);
EXPORT_SYMBOL(aal_psds_init);
EXPORT_SYMBOL(aal_psds_debug_set);
EXPORT_SYMBOL(aal_psds_debug_get);
EXPORT_SYMBOL(aal_psds_cfg_set);
EXPORT_SYMBOL(aal_psds_cfg_get);
#endif

