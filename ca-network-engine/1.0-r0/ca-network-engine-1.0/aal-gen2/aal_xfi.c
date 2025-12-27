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
 * aal_xfi.c: Hardware Abstraction Layer for XFI driver
 *
 */
#include <soc/cortina/cortina-soc.h>
#include "osal_common.h"
#include "aal_common.h"
#include "aal_table.h"
#include "ca_aal_proc.h"
#include "aal_phy.h"
#include "aal_xfi.h"
#include "ca-scfg/scfg.h"
#include "aal_ni.h"
#include "aal_ni_l2.h"
#include "ca_mut.h"
#include "ca_serdes.h"

/******************************************************************************/
/*                             Import Variables and Functions                 */
/******************************************************************************/

/******************************************************************************/
/*                             Local MACROs                                   */
/******************************************************************************/
#define __SOC_REVISION_D   4 /* G3 SoC version D */

#define XFI_STRIDE            0x1000 /* APB0_XFI_STRIDE */
#define SXGMII_STRIDE         0x800  /* NI_HV_SXGMII_ register port stride */
#define XGE_MISC_STRIDE       0x100  /* NI_HV_XGE_MISC register port stride */
#define XFI_AUTONEG_TIMEOUT   200    /* 2 seconds, unit: 10ms */

#define XFI_REG_OP_DELAY      100    /* delay after XFI register accessing, unit: us */

#define __XFI_PCS_RESET_DELAY   1000 /* us */
#define __SXGMII_RESET_DELAY    30000 /* us */

#define XFI_NUM             1
#define XFI_MAC_PORT_START  AAL_NI_PORT_XGE1
#define XFI_BITMAP_DEFAULT  0x01
#define XFI_BITMAP_ALL      0x01

#define FOR_ALL_XFI_DO(port)  for((port)=0; (port)< XFI_NUM; ++(port))

#define XFI_IS_VALID(xfi)  (g_xfi_drv.xfi_bmp & (1 << xfi))

#define XFI_PHY_ADDR(xfi)  (g_xfi_drv.xfi_phy_addr[xfi])

/*
 * NI XFI registers read/write MACROs
 */
#define XFI_REG_READ(dev, xfi_idx, addr)        CA_NE_XFI_REG_READ((addr)+ (xfi_idx) * XFI_STRIDE)
#define XFI_REG_WRITE(dev, xfi_idx, addr, data) do { \
							CA_NE_XFI_REG_WRITE(data, (addr)+ (xfi_idx) * XFI_STRIDE); \
							ca_mdelay(1); \
						} while ( 0 )

#define CA_NE_XFI_REG_WRITE_WITH_DELAY(data, addr)  do {CA_NE_XFI_REG_WRITE(data, addr); ca_udelay(XFI_REG_OP_DELAY);}while(0)

#define AAL_XFI_IDX_CHK(xfi_idx)         do { \
                                            if ((xfi_idx) >= XFI_NUM) { \
                                                ca_printf("%s(): NOT support xfi_idx %d\r\n", __func__, (xfi_idx)); \
                                                return CA_E_PARAM; \
                                            } \
                                         }while(0)

#define AAL_XFI_SPEED_CHK(speed)         do { \
                                            if ((speed) > AAL_PHY_SPEED_MAX) {\
                                                ca_printf("%s(): NOT support speed %d\r\n", __func__, (speed)); \
                                                return CA_E_PARAM;\
                                            }\
                                         }while(0)

#define AAL_XFI_PHY_ADDR_CHK(phy_addr)   do { \
                                            if ((phy_addr) > 31 || phy_addr < 1) {\
                                                ca_printf("%s(): NOT support phy_addr %d\r\n", __func__, (phy_addr)); \
                                                return CA_E_PARAM;\
                                            }\
                                         }while(0)
//
// 20191201, Because the profile of xfi isn't a fine-tuned profile,
// use temproary profile.
//
static ca_uint32_t g_xfi_tmp_prof_use = 1;

/* Cortina XFI driver control block*/
struct
{
	ca_uint8_t  chip_version;
	ca_uint8_t  xfi_bmp;
	atomic_t    usxgmii_an_running[XFI_NUM];
	aal_usxgmii_an_tp_t usxgmii_an_tp[XFI_NUM];
	ca_uint8_t  xfi_speed[XFI_NUM];
	ca_uint8_t  xfi_intf_type[XFI_NUM];
	ca_uint8_t  xfi_phy_addr[XFI_NUM];
	ca_uint8_t  xfi_pcs_idx[XFI_NUM];
	ca_uint32_t fail_cnt[XFI_NUM];
} g_xfi_drv = {
	.chip_version = __SOC_REVISION_D,
	.xfi_bmp = XFI_BITMAP_DEFAULT,
	.usxgmii_an_tp    = { AAL_USXGMII_AN_TP_HW },
	.xfi_speed = { 0 },
	.xfi_intf_type = { 0 },
	.xfi_phy_addr = { 0 },
	 .xfi_pcs_idx = { 1 },
	.fail_cnt = { 0 }
};

#define  __XFI0_PCS_RST_REG(reg)  ((reg).bf.pcs_rst_p5)
#define  __XFI1_PCS_RST_REG(reg)  ((reg).bf.pcs_rst_p6)
#define  __XFI0_MAC_RST_REG(reg)  ((reg).bf.mac_rst_p5)
#define  __XFI1_MAC_RST_REG(reg)  ((reg).bf.mac_rst_p6)

static void __xfi_hw_auto_nego_set_cfg_words(ca_device_id_t device_id, aal_phy_sxgmii_pcs_control_index_t pcs_index, ca_uint8_t cfgwd_opcode);

/** __xfi_chk_hw_enable :
 * @brief: check XFI interface enable or not
 */
static ca_boolean_t
__xfi_chk_hw_enable(
	CA_IN  ca_device_id_t     device_id,
	CA_IN  ca_uint32_t        xfi)
{
	NI_HV_GLB_INTF_RST_CONFIG_t intf_rst_config;

	intf_rst_config.wrd = CA_DEV_NI_REG_READ(device_id,NI_HV_GLB_INTF_RST_CONFIG);

	if(g_xfi_drv.xfi_pcs_idx[ xfi ] == AAL_SXGMII_PCS_CONTROL_INDEX_0) {
		return (!__XFI0_PCS_RST_REG(intf_rst_config));
	}

	if(g_xfi_drv.xfi_pcs_idx[xfi] == AAL_SXGMII_PCS_CONTROL_INDEX_1) {
		return (!__XFI1_PCS_RST_REG(intf_rst_config));
	}

	return TRUE;
}

/** __xfi_chk_hw_clk_ready :
 * @brief: check XFI port clock
 */
static inline ca_boolean_t
__xfi_chk_hw_clk_ready(
	CA_IN  ca_device_id_t     device_id,
	CA_IN  ca_uint32_t        xfi_idx)
{
	XFI_RG4D_t  xfi_rg4d;

	if(!__xfi_chk_hw_enable(device_id,xfi_idx)) {
		ca_printf("%s: dev %d xfi %d interface is not out of reset!\n",__func__,device_id,xfi_idx);
		return FALSE;
	}

	xfi_rg4d.wrd = CA_NE_XFI_REG_READ(XFI_RG4D);

	ca_printf(
		"ca-ne: device %d xfi %d (XFI_RG4D=%#x), clk_rdy = %d, rxidle = %d, ber_notify = %d!\n",
		device_id,xfi_idx,
		xfi_rg4d.wrd,xfi_rg4d.bf.clk_rdy,xfi_rg4d.bf.rxidle,xfi_rg4d.bf.ber_notify);

	return (xfi_rg4d.bf.clk_rdy);
}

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
} qx_ability_t;

static inline void __qxgmii_covert_link_speed(ca_uint16_t value, aal_phy_speed_mode_t *speed)
{
	value = (value & 0x3) | ((value & 0x3000) >> 10);
	*speed = AAL_PHY_SPEED_10;
	switch (value) {
		case 0:
			*speed = AAL_PHY_SPEED_10;
			break;
		case 1:
			*speed = AAL_PHY_SPEED_100;
			break;
		case 2:
			*speed = AAL_PHY_SPEED_1000;
			break;
		case 5:
			*speed = AAL_PHY_SPEED_2500;
			break;
	}
}

static void __qxgmii_get_link_partner_ability(ca_uint8_t aal_port, aal_phy_speed_mode_t *speed)
{
	ca_uint16_t	lp_ability, lp_ability_1;
	qx_ability_t	ability_0, ability_1, ability_2, ability_3;

	/* read link partner ability for port 0-3 */
	/* WDIG_REG02=16 10 */
	CA_NE_QX_REG_WRITE(0x000a, QX_REG_DATAIN);
	CA_NE_QX_REG_WRITE(0xc00003e2, QX_REG_ACCESS);

	/* WDIG_REG02=16 53 */
	CA_NE_QX_REG_WRITE(0x0035, QX_REG_DATAIN);
	CA_NE_QX_REG_WRITE(0xc00003e3, QX_REG_ACCESS);

	/* WDIG_REG20 */
	CA_NE_QX_REG_WRITE(0x800003f4, QX_REG_ACCESS);
	lp_ability = CA_NE_QX_REG_READ(QX_REG_DATAOUT);
	if(ca_aal_debug & AAL_DBG_XFI) {
		printk("%s: WDIG_REG03=0x35, lp_ability=0x%x\n", __func__, lp_ability);
	}

	/* write link partner ability to CH0 */
	ability_0.wrd = CA_NE_QX_REG_READ(QX_CH0_ABILITY);
	ability_0.bf.spd_0 = lp_ability & BIT(0);
	ability_0.bf.spd_1 = (lp_ability & BIT(1)) >> 1;
	ability_0.bf.spd_2 = (lp_ability & BIT(12)) >> 12;
	ability_0.bf.spd_3 = (lp_ability & BIT(13)) >> 13;

	if (ca_aal_debug & AAL_DBG_XFI) {
		printk("%s: CH0 ability_0.wrd=0x%x\n", __func__, ability_0.wrd);
		return;
	}

	/* WDIG_REG21 */
	CA_NE_QX_REG_WRITE(0x800003f5, QX_REG_ACCESS);
	lp_ability_1 = CA_NE_QX_REG_READ(QX_REG_DATAOUT);
	if (ca_aal_debug & AAL_DBG_XFI) {
		printk("%s: WDIG_REG03=0x35, lp_ability_1=0x%x\n", __func__, lp_ability_1);
	}

	/* write link partner ability to CH1 */
	ability_1.wrd = CA_NE_QX_REG_READ(QX_CH1_ABILITY);
	ability_1.bf.spd_0 = (lp_ability & BIT(14)) >> 14;
	ability_1.bf.spd_1 = (lp_ability & BIT(15)) >> 15;
	ability_1.bf.spd_2 = (lp_ability_1 & BIT(10)) >> 10;
	ability_1.bf.spd_3 = (lp_ability_1 & BIT(11)) >> 11;

	if (ca_aal_debug & AAL_DBG_XFI) {
		printk("%s: CH1 ability_1.wrd=0x%x\n", __func__, ability_1.wrd);
		return;
	}

	/* WDIG_REG02=16 53 */
	CA_NE_QX_REG_WRITE(0x0034, QX_REG_DATAIN);
	CA_NE_QX_REG_WRITE(0xc00003e3, QX_REG_ACCESS);

	/* WDIG_REG20 */
	CA_NE_QX_REG_WRITE(0x800003f4, QX_REG_ACCESS);
	lp_ability = CA_NE_QX_REG_READ(QX_REG_DATAOUT);
	if (ca_aal_debug & AAL_DBG_XFI) {
		printk("%s: WDIG_REG03=0x34, lp_ability=0x%x\n", __func__, lp_ability);
	}

	/* write link partner ability to CH2 */
	ability_2.wrd = CA_NE_QX_REG_READ(QX_CH2_ABILITY);
	ability_2.bf.spd_0 = lp_ability & BIT(0);
	ability_2.bf.spd_1 = (lp_ability & BIT(1)) >> 1;
	ability_2.bf.spd_2 = (lp_ability & BIT(12)) >> 12;
	ability_2.bf.spd_3 = (lp_ability & BIT(13)) >> 13;

	if (ca_aal_debug & AAL_DBG_XFI) {
		printk("%s: CH2 ability_2.wrd=0x%x\n", __func__, ability_2.wrd);
	}

	/* WDIG_REG21 */
	CA_NE_QX_REG_WRITE(0x800003f5, QX_REG_ACCESS);
	lp_ability_1 = CA_NE_QX_REG_READ(QX_REG_DATAOUT);
	if (ca_aal_debug & AAL_DBG_XFI) {
		printk("%s: WDIG_REG03=0x34, lp_ability_1=0x%x\n", __func__, lp_ability_1);
	}

	/* write link partner ability to CH1 */
	ability_3.wrd = CA_NE_QX_REG_READ(QX_CH3_ABILITY);
	ability_3.bf.spd_0 = (lp_ability & BIT(14)) >> 14;
	ability_3.bf.spd_1 = (lp_ability & BIT(15)) >> 15;
	ability_3.bf.spd_2 = (lp_ability_1 & BIT(10)) >> 10;
	ability_3.bf.spd_3 = (lp_ability_1 & BIT(11)) >> 11;

	if (ca_aal_debug & AAL_DBG_XFI) {
		printk("%s: CH3 ability_3.wrd=0x%x\n", __func__, ability_3.wrd);
	}

	if (speed == NULL) {
		switch (aal_port) {
			case 0:
				CA_NE_QX_REG_WRITE(ability_0.wrd, QX_CH0_ABILITY);
				break;
			case 1:
				CA_NE_QX_REG_WRITE(ability_1.wrd, QX_CH1_ABILITY);
				break;
			case 2:
				CA_NE_QX_REG_WRITE(ability_2.wrd, QX_CH2_ABILITY);
				break;
			case 3:
				CA_NE_QX_REG_WRITE(ability_3.wrd, QX_CH3_ABILITY);
				break;

		}
	}
	else {
		switch (aal_port) {
			case 0:
				__qxgmii_covert_link_speed(ability_0.wrd, speed);
				break;
			case 1:
				__qxgmii_covert_link_speed(ability_1.wrd, speed);
				break;
			case 2:
				__qxgmii_covert_link_speed(ability_2.wrd, speed);
				break;
			case 3:
				__qxgmii_covert_link_speed(ability_3.wrd, speed);
				break;
		}
	}

	if (ca_aal_debug & AAL_DBG_XFI) {
		printk("%s: aal_port=%d, *speed=%d\n", __func__, aal_port, *speed);
	}
}

static ca_status_t __qxgmii_set_ch_speed(ca_uint8_t ch, aal_phy_speed_mode_t speed)
{
	ca_uint32_t reg_off;
	ca_uint32_t value;

	switch (ch) {
		case 0:
			reg_off = QX_CH0_ABILITY;
			break;
		case 1:
			reg_off = QX_CH1_ABILITY;
			break;
		case 2:
			reg_off = QX_CH2_ABILITY;
			break;
		case 3:
			reg_off = QX_CH3_ABILITY;
			break;
		default:
			printk("%s: ch %d is not supported!!\n", __func__, ch);
			return CA_E_ERROR;
	}

	switch (speed) {
		case AAL_PHY_SPEED_10:
			value = 0x00004cf4;
			break;
		case AAL_PHY_SPEED_100:
			value = 0x00004cf5;
			break;
		case AAL_PHY_SPEED_1000:
			value = 0x00004cf6;
			break;
		case AAL_PHY_SPEED_2500:
			value = 0x00005cf5;
			break;
		default:
			printk("%s: speed %d is not supported!!\n", __func__, speed);
			return CA_E_ERROR;
	}

	CA_NE_QX_REG_WRITE(value, reg_off);
	return CA_E_OK;
}

static ca_status_t __qxgmii_get_ch_speed(ca_uint8_t ch, aal_phy_speed_mode_t *speed)
{
        ca_uint32_t reg_off;
        ca_uint32_t value;

        switch (ch) {
                case 0:
                        reg_off = QX_CH0_ABILITY;
                        break;
                case 1:
                        reg_off = QX_CH1_ABILITY;
                        break;
                case 2:
                        reg_off = QX_CH2_ABILITY;
                        break;
                case 3:
                        reg_off = QX_CH3_ABILITY;
                        break;
                default:
                        printk("%s: ch %d is not supported!!\n", __func__, ch);
                        return CA_E_ERROR;
        }

        value = CA_NE_QX_REG_READ(reg_off);

	if (ca_aal_debug & AAL_DBG_XFI) {
		printk("%s: ch=%d, reg_off=0x%x, value=0x%x\n", __func__, ch, reg_off, value);
	}

	value = (value & 0x3) | ((value & 0x3000) >> 10);
	*speed = AAL_PHY_SPEED_10;
	switch (value) {
		case 0:
			*speed = AAL_PHY_SPEED_10;
			break;
		case 1:
			*speed = AAL_PHY_SPEED_100;
			break;
		case 2:
			*speed = AAL_PHY_SPEED_1000;
			break;
		case 5:
			*speed = AAL_PHY_SPEED_2500;
			break;
	}
	if (ca_aal_debug & AAL_DBG_XFI) {
		printk("%s: *speed = %d\n", __func__, *speed);
	}
        return CA_E_OK;
}


/** __qxgmii_init :
 * @brief: XFI connected QXGMII interface initialization
 */
static void __qxgmii_init(void)
{
	NI_HV_GLB_STATIC_CFG_t	static_cfg;
	ca_uint32_t	data;

	/* QX_RESET.dp_reset=0 */
	CA_NE_QX_REG_WRITE(0, QX_RESET);

	/* QX_MODE[11:10], use_wtg_dp, use_wtg */
	CA_NE_QX_REG_WRITE(0x00001c4d, QX_MODE); /* 10GQXGMII */

	/* NI QXGMII, NI_HV_GLB_STATIC_CFG.[15:12] */
	static_cfg.wrd = CA_NE_REG_READ(NI_HV_GLB_STATIC_CFG);
	static_cfg.bf.port0_qxgmii_sel = 1;
	static_cfg.bf.port1_qxgmii_sel = 1;
	static_cfg.bf.port2_qxgmii_sel = 1;
	static_cfg.bf.port3_qxgmii_sel = 1;
	CA_NE_REG_WRITE(static_cfg.wrd, NI_HV_GLB_STATIC_CFG);

	/* AM interval, TGR_PRO_0_REG18=0x00a4 */
	/* echo "AM interval=0xa4, for 2.5G mode */
	/* AM interval=0xa4, default for all speed modes */
	CA_NE_QX_REG_WRITE(0x00a4, QX_REG_DATAIN);
	CA_NE_QX_REG_WRITE(0xc00000d2, QX_REG_ACCESS);

	/* set port speed */
	__qxgmii_set_ch_speed(0, AAL_PHY_SPEED_2500);
	__qxgmii_set_ch_speed(1, AAL_PHY_SPEED_2500);
	__qxgmii_set_ch_speed(2, AAL_PHY_SPEED_2500);
	__qxgmii_set_ch_speed(3, AAL_PHY_SPEED_2500);

	/* {page, reg, data} = {0x06, 0x1F, 0x0000} */
	CA_NE_QX_REG_WRITE(0x0000, QX_REG_DATAIN);
	CA_NE_QX_REG_WRITE(0xc00000df, QX_REG_ACCESS);

	/* {page, reg, data} = {0x06, 0x0E, 0x055A} */
	CA_NE_QX_REG_WRITE(0x055a, QX_REG_DATAIN);
	CA_NE_QX_REG_WRITE(0xc00000ce, QX_REG_ACCESS);

	CA_NE_QX_REG_WRITE(0x800000ce, QX_REG_ACCESS);
	data = CA_NE_QX_REG_READ(QX_REG_DATAOUT);
	printk("%s: {0x06, 0x0e}=0x%x\n", __func__, data);

	/* {page, reg, data} = {0x07, 0x10, 0x6003} */
	CA_NE_QX_REG_WRITE(0x6003, QX_REG_DATAIN);
	CA_NE_QX_REG_WRITE(0xc00000f0, QX_REG_ACCESS);

	CA_NE_QX_REG_WRITE(0x800000f0, QX_REG_ACCESS);
	data = CA_NE_QX_REG_READ(QX_REG_DATAOUT);
	printk("%s: {0x07, 0x10}=0x%x\n", __func__, data);

	/* {page, reg, data} = {0x06, 0x1D, 0x0600} */
	CA_NE_QX_REG_WRITE(0x0600, QX_REG_DATAIN);
	CA_NE_QX_REG_WRITE(0xc00000dd, QX_REG_ACCESS);

	CA_NE_QX_REG_WRITE(0x800000dd, QX_REG_ACCESS);
	data = CA_NE_QX_REG_READ(QX_REG_DATAOUT);
	printk("%s: {0x06, 0x1D}=0x%x\n", __func__, data);

	/* {page, reg, data} = {0x06, 0x13, 0x68C1} */
	CA_NE_QX_REG_WRITE(0x68c1, QX_REG_DATAIN);
	CA_NE_QX_REG_WRITE(0xc00000d3, QX_REG_ACCESS);

	CA_NE_QX_REG_WRITE(0x800000d3, QX_REG_ACCESS);
	data = CA_NE_QX_REG_READ(QX_REG_DATAOUT);
	printk("%s: {0x06, 0x13}=0x%x\n", __func__, data);

	/* {page, reg, data} = {0x06, 0x14, 0xF021} */
	CA_NE_QX_REG_WRITE(0xf021, QX_REG_DATAIN);
	CA_NE_QX_REG_WRITE(0xc00000d4, QX_REG_ACCESS);

	CA_NE_QX_REG_WRITE(0x800000d4, QX_REG_ACCESS);
	data = CA_NE_QX_REG_READ(QX_REG_DATAOUT);
	printk("%s: {0x06, 0x14}=0x%x\n", __func__, data);

	/* {page, reg, data} = {0x07, 0x06, 0x1401} */
	CA_NE_QX_REG_WRITE(0x1401, QX_REG_DATAIN);
	CA_NE_QX_REG_WRITE(0xc00000e6, QX_REG_ACCESS);

	CA_NE_QX_REG_WRITE(0x800000e6, QX_REG_ACCESS);
	data = CA_NE_QX_REG_READ(QX_REG_DATAOUT);
	printk("%s: {0x07, 0x06}=0x%x\n", __func__, data);

	/* CH1/2/3 advertised ability */
	/* {page, reg, data} = {0x07, 0x08, 0x1401} */
	CA_NE_QX_REG_WRITE(0x1401, QX_REG_DATAIN);
	CA_NE_QX_REG_WRITE(0xc00000e8, QX_REG_ACCESS);
	/* {page, reg, data} = {0x07, 0x0a, 0x1401} */
	CA_NE_QX_REG_WRITE(0x1401, QX_REG_DATAIN);
	CA_NE_QX_REG_WRITE(0xc00000ea, QX_REG_ACCESS);
	/* {page, reg, data} = {0x07, 0x0c, 0x1401} */
	CA_NE_QX_REG_WRITE(0x1401, QX_REG_DATAIN);
	CA_NE_QX_REG_WRITE(0xc00000ec, QX_REG_ACCESS);

	/* TGR_PRO_0.REG01, CLKRD[9], CLKWR[8] inversion */
	CA_NE_QX_REG_WRITE(0xc900, QX_REG_DATAIN);	/* CLKWR */
	CA_NE_QX_REG_WRITE(0xc00000c1, QX_REG_ACCESS);

	CA_NE_QX_REG_WRITE(0x800000c1, QX_REG_ACCESS);
	data = CA_NE_QX_REG_READ(QX_REG_DATAOUT);
	printk("%s: TGR_PRO_0.REG01=0x%x\n", __func__, data);
}

/** __sxgmii_init :
 * @brief: XFI connected SXGMII interface initialization
 */
static  void __sxgmii_init(
	ca_device_id_t device_id,
	aal_phy_sxgmii_pcs_control_index_t xfi,
	ca_uint32_t speed)
{
	CA_DEV_NI_REG_WRITE(device_id, 0x00001800, NI_HV_SXGMII_SXGRA_PCSSDSMISCCTL);
	ca_mdelay(5);
	CA_DEV_NI_REG_WRITE(device_id, 0x00003800, NI_HV_SXGMII_SXGRA_PCSSDSMISCCTL);
	ca_mdelay(5);

	if(speed <= AAL_PHY_SPEED_1000) {
		CA_DEV_NI_REG_WRITE(device_id, 0x800000ff, NI_HV_XGE_MISC_CONFIG);
		CA_DEV_NI_REG_WRITE(device_id, 0x80000001, NI_HV_SXGMII_SXGRA_PCSCTL);
		ca_udelay(__SXGMII_RESET_DELAY);
		CA_DEV_NI_REG_WRITE(device_id, 0x00000001, NI_HV_SXGMII_SXGRA_PCSCTL);
		CA_DEV_NI_REG_WRITE(device_id, 0x00, NI_HV_SXGMII_SFP_PCS_DEBUG);
	} else if(speed == AAL_PHY_SPEED_2500 || speed == AAL_PHY_SPEED_2000) {
		CA_DEV_NI_REG_WRITE(device_id, 0x800000ff, NI_HV_XGE_MISC_CONFIG);
		CA_DEV_NI_REG_WRITE(device_id, 0x80000011, NI_HV_SXGMII_SXGRA_PCSCTL);
		ca_udelay(__SXGMII_RESET_DELAY);
		CA_DEV_NI_REG_WRITE(device_id, 0x00000011, NI_HV_SXGMII_SXGRA_PCSCTL);
		CA_DEV_NI_REG_WRITE(device_id, 0x14, NI_HV_SXGMII_SFP_PCS_DEBUG);
	} else if(speed == AAL_PHY_SPEED_10000 || speed == AAL_PHY_SPEED_5000) {
		CA_DEV_NI_REG_WRITE(device_id, 0x000000ff, NI_HV_XGE_MISC_CONFIG);
		CA_DEV_NI_REG_WRITE(device_id, 0x80000000, NI_HV_SXGMII_SXGRA_PCSCTL);
		ca_udelay(__SXGMII_RESET_DELAY);
		CA_DEV_NI_REG_WRITE(device_id, 0x00000000, NI_HV_SXGMII_SXGRA_PCSCTL);
	}
	ca_mdelay(10);
}

inline static void
__xfi_inte_rstr(
	ca_device_id_t device_id,
	aal_phy_sxgmii_pcs_control_index_t xfi)
{
	aal_ni_xge_sxgra_sxg_intr_cfg_mask_t mask;
	aal_ni_xge_sxgra_sxg_intr_cfg_t      cfg;

	memset(&mask,0x1,sizeof( aal_ni_xge_sxgra_sxg_intr_cfg_mask_t ));
	memset(&cfg,0x0,sizeof( aal_ni_xge_sxgra_sxg_intr_cfg_t ));

	aal_ni_xge_sxgra_sxg_intr_cfg_get(device_id,xfi,&cfg);
	cfg.linkup = 1;
	cfg.hwancomplete = 1;
	aal_ni_xge_sxgra_sxg_intr_cfg_set(device_id,xfi,mask,&cfg);

	return;
}

/** __xfi_pcs_reset :
 * @brief: XFI PCS interface reset
 */
static void
__xfi_pcs_rst_oper(
	ca_device_id_t device_id,
	aal_phy_sxgmii_pcs_control_index_t xfi,
	aal_phy_sxgmii_pcs_control_oper_t oper)
{
	ca_uint32_t i = 0;
	NI_HV_SXGMII_PCS_PCSCONTROL1_t sxgmii_pcsctrl;

	if(oper != AAL_SXGMII_PCS_CONTROL_OPER_RESET) {
		return;
	}

	sxgmii_pcsctrl.wrd = CA_NI_REG_READ(NI_HV_SXGMII_PCS_PCSCONTROL1);
	sxgmii_pcsctrl.bf.reset = 1;
	CA_NI_REG_WRITE(sxgmii_pcsctrl.wrd, NI_HV_SXGMII_PCS_PCSCONTROL1);

	do{
		sxgmii_pcsctrl.wrd = CA_NI_REG_READ( NI_HV_SXGMII_PCS_PCSCONTROL1 );
		if(ca_aal_debug & AAL_DBG_XFI) {
			ca_printf (
				"%s: times %u, PCS is in resetting, reset %u\n", __FUNCTION__,
				i, sxgmii_pcsctrl.bf.reset );
		}
		i++;
	} while(sxgmii_pcsctrl.bf.reset != 0);
	/*
	 *  Restore inte of xfi.
	 */
	__xfi_inte_rstr(device_id,xfi);
}

/** __xfi_speed_update :
 * @brief: Update the dynamic speed configuration to local speed variable
 * @note: it will impact the XFI parameters if change the speed
 */
static inline
ca_status_t
__xfi_speed_update(
	ca_device_id_t device_id,
	ca_uint32_t    pcs_idx,
	ca_uint32_t    speed)
{
	if(unlikely(speed >= AAL_PHY_SPEED_MAX)) {
		ca_printf("%s(): error: unkown speed %d, cannot support\r\n",__func__,speed);
		return  CA_E_PARAM;
	}

	g_xfi_drv.xfi_speed[pcs_idx] = speed;

	return CA_E_OK;
}

/** __xge_mac_reset :
 * @brief: Reset one of the two XGE MAC based on pcs_index
 */
static inline void
__xge_mac_reset(
	ca_device_id_t        device_id,
	ca_uint32_t           pcs_index,
	aal_xfi_xge_mac_cfg_t oper)
{
	if(AAL_XGE_MAC_CFG_RESET == oper) {
		CA_DEV_NI_REG_WRITE(device_id,0xc014,NI_HV_XGE_MAC_CFG_COM + XGE_MISC_STRIDE * pcs_index);
		ca_mdelay(1);
	} else if(AAL_XGE_MAC_CFG_NORMAL == oper) {
		CA_DEV_NI_REG_WRITE(device_id,0x0014,NI_HV_XGE_MAC_CFG_COM + XGE_MISC_STRIDE * pcs_index);
		ca_mdelay(1);
	}
}

/** __xfi_rx_data_enable:
 * @brief: Set XFI port Rx data enable/disable
 */
static inline void
__xfi_rx_data_en_cfg(
	ca_device_id_t  device_id,
	ca_uint32_t     pcs_index,
	ca_boolean_t    enable)
{
	XFI_RG46_t   rg46;

	rg46.wrd = XFI_REG_READ(device_id, 0, XFI_RG46);
	rg46.bf.RX_DATA_EN = (enable != 0);
	XFI_REG_WRITE(device_id, 0, XFI_RG46, rg46.wrd);
	ca_mdelay(1);
}

static inline void
__xfi_rx_en_cfg(
	ca_device_id_t  device_id,
	ca_uint32_t     pcs_index,
	ca_boolean_t    enable)
{
	XFI_RG46_t   rg46;

	rg46.wrd = XFI_REG_READ(device_id, 0, XFI_RG46);
	rg46.bf.RX_EN = (enable != 0);
	XFI_REG_WRITE(device_id, 0, XFI_RG46, rg46.wrd);
}

static void __xfi_check_ber_notify(ca_uint32_t pcs_index)
{
#define BER_NOTIFY_TIMEOUT     100
	int loop;
	XFI_RG4D_t rg4d;
	NI_HV_SXGMII_SXGRA_SXG_INTENABLE_t sxg_intr_enable;

	/* check ber_notify only when interrrupt is enabled */
	sxg_intr_enable.wrd = CA_DEV_NI_REG_READ(device_id, NI_HV_SXGMII_SXGRA_SXG_INTENABLE);
	if (!sxg_intr_enable.bf.linkup_intE)
		return;

	for (loop = 0; loop < BER_NOTIFY_TIMEOUT; loop++) {
		rg4d.wrd = XFI_REG_READ(device_id, 0, XFI_RG4D);
		if (rg4d.bf.ber_notify)
			break;
		mdelay(10);
	}
	if (loop == BER_NOTIFY_TIMEOUT) {
		printk("%s: RG4D=0x%x ber_notify failed!!\n", __func__, rg4d.wrd);
	}
}


/**aal_xfi_tx_amp_set
 * @brief: Set tx amp
 */
ca_status_t
aal_xfi_tx_amp_set(
	CA_IN ca_device_id_t        device_id,
	CA_IN ca_uint32_t           xfi_idx,
	CA_IN aal_xfi_tx_amp_mask_t txamp_mask,
	CA_IN aal_xfi_tx_amp_t*     txamp)
{
	XFI_RG00_t  reg00;
	XFI_RG01_t  reg01;
	XFI_RG02_t  reg02;
	ca_uint32_t reg00_wb = 0;
	ca_uint32_t reg01_wb = 0;
	ca_uint32_t reg02_wb = 0;

	CA_NULL_PTR_CHECK(txamp);

	if(ca_aal_debug & AAL_DBG_XFI) {
		ca_printf(
			"%s: L%u, xfi_idx %u, txamp_mask %#x, main_en %u main_amp %#x, pre_en %u pre_amp %#x, "
			"post_en %u, post_amp %#x\n",__FUNCTION__,__LINE__,
			xfi_idx,
			txamp_mask.u32,
			txamp->reg0_main_en,txamp->reg0_main_amp,
			txamp->reg0_pre_en,txamp->reg0_pre_amp,
			txamp->reg0_post_en,txamp->reg0_post_amp);
	}


	reg01.wrd = XFI_REG_READ(device_id, 0, XFI_RG01);
	if(txamp_mask.s.reg0_main_amp) {
		reg01.bf.REG0_MAIN_AMP = txamp->reg0_main_amp;
		reg01_wb = 1;
	}
	if(txamp_mask.s.reg0_pre_amp) {
		reg01.bf.REG0_PRE_AMP = txamp->reg0_pre_amp;
		reg01_wb = 1;
	}
	if(reg01_wb) {
		XFI_REG_WRITE(device_id, 0, XFI_RG01, reg01.wrd);
		ca_mdelay(1);
		reg01.wrd = XFI_REG_READ(device_id, 0, XFI_RG01);
	}

	reg02.wrd = XFI_REG_READ(device_id, 0, XFI_RG02);
	if(txamp_mask.s.reg0_post_amp) {
		reg02.bf.REG0_POST_AMP = txamp->reg0_post_amp;
		reg02_wb = 1;
	}
	if(reg02_wb) {
		XFI_REG_WRITE(device_id, 0, XFI_RG02, reg02.wrd);
		ca_mdelay(1);
		reg02.wrd = XFI_REG_READ(device_id, 0, XFI_RG02);
	}

	reg00.wrd = XFI_REG_READ(device_id, 0, XFI_RG00);
	if(txamp_mask.s.reg0_main_en) {
		reg00.bf.REG0_MAIN_EN = txamp->reg0_main_en;
		reg00_wb = 1;
	}
	if(txamp_mask.s.reg0_pre_en) {
		reg00.bf.REG0_PRE_EN = txamp->reg0_pre_en;
		reg00_wb = 1;
	}
	if(txamp_mask.s.reg0_post_en) {
		reg00.bf.REG0_POST_EN = txamp->reg0_post_en;
		reg00_wb = 1;
	}
	if(reg00_wb) {
		XFI_REG_WRITE(device_id, 0, XFI_RG00, reg00.wrd);
		ca_mdelay(1);
		reg00.wrd = XFI_REG_READ(device_id, 0, XFI_RG00);
	}

	if(ca_aal_debug & AAL_DBG_XFI) {
		ca_printf(
			"%s: L%u, xfi_idx %u Write main_en %u main_amp %#x, pre_en %u pre_amp %#x, "
			"post_en %u, post_amp %#x\n",__FUNCTION__,__LINE__,
			xfi_idx,
			reg00.bf.REG0_MAIN_EN,reg01.bf.REG0_MAIN_AMP,
			reg00.bf.REG0_PRE_EN,reg01.bf.REG0_PRE_AMP,
			reg00.bf.REG0_POST_EN,reg02.bf.REG0_POST_AMP);
	}

	return CA_E_OK;
}

/**aal_xfi_tx_amp_get
 * @brief: Get tx amp
 */
ca_status_t
aal_xfi_tx_amp_get(
	CA_IN ca_device_id_t    device_id,
	CA_IN ca_uint32_t       xfi_idx,
	CA_OUT aal_xfi_tx_amp_t* txamp)
{
	XFI_RG00_t reg00;
	XFI_RG01_t reg01;
	XFI_RG02_t reg02;

	CA_NULL_PTR_CHECK(txamp);

	reg00.wrd = XFI_REG_READ(device_id, 0, XFI_RG00);
	txamp->reg0_main_en = reg00.bf.REG0_MAIN_EN;
	txamp->reg0_pre_en  = reg00.bf.REG0_PRE_EN;
	txamp->reg0_post_en = reg00.bf.REG0_POST_EN;

	reg01.wrd = XFI_REG_READ(device_id, 0, XFI_RG01);
	txamp->reg0_main_amp = reg01.bf.REG0_MAIN_AMP;
	txamp->reg0_pre_amp = reg01.bf.REG0_PRE_AMP;

	reg02.wrd = XFI_REG_READ(device_id, 0, XFI_RG02);
	txamp->reg0_post_amp = reg02.bf.REG0_POST_AMP;

	if(ca_aal_debug & AAL_DBG_XFI) {
		ca_printf(
			"%s: L%u, xfi_idx %u Read main_en %u main_amp %#x, pre_en %u pre_amp %#x, "
			"post_en %u, post_amp %#x\n",__FUNCTION__,__LINE__,
			xfi_idx,
			reg00.bf.REG0_MAIN_EN,reg01.bf.REG0_MAIN_AMP,
			reg00.bf.REG0_PRE_EN,reg01.bf.REG0_PRE_AMP,
			reg00.bf.REG0_POST_EN,reg02.bf.REG0_POST_AMP);
	}

	return CA_E_OK;
}

/**aal_xfi_rx_eql_set
 * @brief: Set rx equalization
 */
ca_status_t
aal_xfi_rx_eql_set(
	CA_IN ca_device_id_t        device_id,
	CA_IN ca_uint32_t           xfi_idx,
	CA_IN aal_xfi_rx_eql_mask_t rxeql_mask,
	CA_IN aal_xfi_rx_eql_t*     rxeql)
{
	ca_status_t ret      = CA_E_OK;
	XFI_RG0C_t  reg0c;
	XFI_RG0D_t  reg0d;
	ca_uint32_t reg0c_wb = 0;
	ca_uint32_t reg0d_wb = 0;

	CA_NULL_PTR_CHECK(rxeql);
	if(ca_aal_debug & AAL_DBG_XFI) {
		ca_printf(
			"%s: L%u, xfi_idx %u, rxeql_mask %#x, eq_selreg %u, filter_out %#x\n",__FUNCTION__,__LINE__,
			xfi_idx,
			rxeql_mask.u32,
			rxeql->reg0_eq_selreg,rxeql->reg0_filter_out);
	}
	//
	// it should fill reg0_filter_out before reg0_eq_selreg is changed to manual.
	//
	reg0d.wrd = XFI_REG_READ(device_id, 0, XFI_RG0D);
	if(rxeql_mask.s.reg0_filter_out) {
		//
		// Only bit[6:2]: Manual LEQ value, 0 ~ 31
		//
		if(rxeql->reg0_filter_out < 32) {
			reg0d.bf.REG0_FILTER_OUT = (rxeql->reg0_filter_out << 2);
			reg0d_wb = 1;
		} else {
			ret = CA_E_PARAM;
			if(ca_aal_debug & AAL_DBG_XFI) {
				ca_printf(
					"%s: L%u, Error! rx_eql value %u, it must be 0~31\n",__FUNCTION__,__LINE__,
					rxeql->reg0_filter_out);
			}
			goto ERROR_AAL_XFI_RX_EQL_SET;
		}
	}

	if(reg0d_wb) {
		XFI_REG_WRITE(device_id, 0, XFI_RG0D, reg0d.wrd);
		ca_mdelay(1);
		reg0d.wrd = XFI_REG_READ(device_id, 0, XFI_RG0D);
	}

	reg0c.wrd = XFI_REG_READ(device_id, 0, XFI_RG0C);
	if(rxeql_mask.s.reg0_eq_selreg) {
		reg0c.bf.REG0_EQ_SELREG = rxeql->reg0_eq_selreg;
		reg0c_wb = 1;
	}
	if(reg0c_wb) {
		XFI_REG_WRITE(device_id, 0, XFI_RG0C, reg0c.wrd);
		ca_mdelay(1);
		reg0c.wrd = XFI_REG_READ(device_id, 0, XFI_RG0C);
	}

	if(ca_aal_debug & AAL_DBG_XFI) {
		ca_printf(
			"%s: L%u, xfi_idx %u Write rxeql_mask %#x, eq_selreg %u, filter_out %#x\n",__FUNCTION__,__LINE__,
			xfi_idx,
			reg0c.bf.REG0_EQ_SELREG,reg0d.bf.REG0_FILTER_OUT);
	}

ERROR_AAL_XFI_RX_EQL_SET:
	return ret;
}

/**aal_xfi_rx_eql_get
 * @brief: Get rx equalization
 */
ca_status_t
aal_xfi_rx_eql_get(
	CA_IN  ca_device_id_t    device_id,
	CA_IN ca_uint32_t        xfi_idx,
	CA_OUT aal_xfi_rx_eql_t* rxeql)
{
	XFI_RG0C_t reg0c;
	XFI_RG0D_t reg0d;

	CA_NULL_PTR_CHECK(rxeql);

	reg0c.wrd = XFI_REG_READ(device_id, 0, XFI_RG0C);
	rxeql->reg0_eq_selreg  = reg0c.bf.REG0_EQ_SELREG;
	reg0d.wrd = XFI_REG_READ(device_id, 0, XFI_RG0D);
	rxeql->reg0_filter_out = (reg0d.bf.REG0_FILTER_OUT >> 2);

	if(ca_aal_debug & AAL_DBG_XFI) {
		ca_printf(
			"%s: L%u, xfi_idx %u Read eq_selreg %u, filter_out %#x\n",__FUNCTION__,__LINE__,
			xfi_idx,
			reg0c.bf.REG0_EQ_SELREG,reg0d.bf.REG0_FILTER_OUT);
	}

	return CA_E_OK;
}

/**aal_xfi_link_toggle_rx_en
 *@brief: workaround for XFI link NOT stable when plug out/in fiber/module.
 *       toggle the XFI Rx_EN when XFI Rx link fail can prevent link fail
 *       when plug out/in fiber/module
 *@note: can only be invoked in kernel thread but NOT ISR/BH
 */
ca_status_t
aal_xfi_link_recov(
	CA_IN  ca_device_id_t    device_id,
	CA_IN  ca_uint32_t       xfi_idx)
{
	aal_xfi_speed_mode_t xfi_spd     = AAL_PHY_SPEED_10000;
	aal_xfi_speed_mode_t tmp_xfi_spd = g_xfi_drv.xfi_speed[xfi_idx];
	//aal_xfi_cfg_t        config;
	//aal_xfi_cfg_mask_t   mask;
	ca_boolean_t         link_sts    = FALSE;

	xfi_spd = ( g_xfi_drv.xfi_intf_type[xfi_idx] == AAL_NI_IF_MODE_AUTO_XFI ?
		   AAL_PHY_SPEED_10000 : tmp_xfi_spd );

	do{
		if(ca_aal_debug & AAL_DBG_XFI) {
			ca_printf(
				"%s: Recover Speed %u on xfi %u, intf type %#x, fail_cnt %u\n",
				__FUNCTION__,
				xfi_spd,xfi_idx,
				g_xfi_drv.xfi_intf_type[xfi_idx],
				g_xfi_drv.fail_cnt[xfi_idx]);
		}
		aal_xfi_speed_set(device_id,xfi_idx,xfi_spd);

		if(g_xfi_drv.xfi_intf_type[xfi_idx] != AAL_NI_IF_MODE_AUTO_XFI) {
			break;
		}

		aal_xfi_link_status_get(device_id,xfi_idx,&link_sts);
		g_xfi_drv.fail_cnt[xfi_idx]++;

		if(g_xfi_drv.fail_cnt[xfi_idx] < 2) {
			continue;
		}

		xfi_spd = (++xfi_spd == AAL_PHY_SPEED_MAX ? AAL_PHY_SPEED_1000 : xfi_spd);
		g_xfi_drv.fail_cnt[xfi_idx] = 0;
		if(xfi_spd == tmp_xfi_spd) {
			break;
		}
	} while(!!!link_sts);

	g_xfi_drv.fail_cnt[xfi_idx] = 0;

	return CA_E_OK;
}

/** aal_xfi_link_status_get :
 * @brief: Get XFI port link status
 */
ca_status_t
aal_xfi_link_status_get(
	CA_IN  ca_device_id_t    device_id,
	CA_IN  ca_uint32_t       xfi_idx,
	CA_OUT ca_boolean_t* link_up)
{
	NI_HV_SXGMII_SXGRA_PCSCTL_t pcs_ctl;

	AAL_XFI_IDX_CHK(xfi_idx);
	CA_NULL_PTR_CHECK(link_up);

	if(!__xfi_chk_hw_enable(device_id,xfi_idx)) {
		ca_printf("dev %d xfi %d interface is NOT ready.\n",device_id,xfi_idx);
		*link_up = FALSE;
		return CA_E_OK;
	}

	/* work-around: read twice to gurantee retriving the latest link status, clear old status */
	pcs_ctl.wrd = CA_DEV_NI_REG_READ(device_id,NI_HV_SXGMII_SXGRA_PCSCTL);
	if(pcs_ctl.bf.pcs1gen) {
		/* 1G, 2.5G link */
		NI_HV_SXGMII_SFP_PCS_STATUS_t  sfp_sts;
		sfp_sts.wrd = CA_DEV_NI_REG_READ(device_id, NI_HV_SXGMII_SFP_PCS_STATUS);
		sfp_sts.wrd = CA_DEV_NI_REG_READ(device_id, NI_HV_SXGMII_SFP_PCS_STATUS);
		*link_up = sfp_sts.bf.LinkStat;
	} else {
		/* XG link */
		NI_HV_SXGMII_PCS_PCSSTS1_t  pcs_sts;
		pcs_sts.wrd = CA_DEV_NI_REG_READ(device_id ,NI_HV_SXGMII_PCS_PCSSTS1);
		pcs_sts.wrd = CA_DEV_NI_REG_READ(device_id, NI_HV_SXGMII_PCS_PCSSTS1);
		*link_up = pcs_sts.bf.linkup;
	}

	return CA_E_OK;
}

/** aal_xfi_qxgmiilink_status_get :
 * @brief: Get XFI QXGMII port link status
 */
ca_status_t
aal_xfi_qxgmii_link_status_get(
		CA_IN  ca_device_id_t    device_id,
		CA_IN  ca_uint32_t       aal_port,
		CA_OUT aal_phy_link_status_t *link_status)
{
	ca_uint8_t link_up = 0;
	ca_uint32_t link00, link01, link1230, link1231, align00, align01;

	if (ca_aal_debug & AAL_DBG_XFI) {
		printk("%s: aal_port=%d\n", __func__, aal_port);
	}
	if (aal_port > AAL_LPORT_ETH_NI3) {
		printk("%s: aal_port %d exceed NI port 3!!\n", __func__, aal_port);
		return CA_E_ERROR;
	}
	/* bit[2], serdes get id 2 page 4 reg 1 */
	/* read TGR_STD_0.REG01[2] */
	CA_NE_QX_REG_WRITE(0x80000081, QX_REG_ACCESS);
	link00 = CA_NE_QX_REG_READ(QX_REG_DATAOUT);

	/* bit[14], [9], [4], serdes get id 2 page 7 reg 21 */
	/* read TGR_PRO_1.REG21 */
	CA_NE_QX_REG_WRITE(0x800000f5, QX_REG_ACCESS);
	link1230 = CA_NE_QX_REG_READ(QX_REG_DATAOUT);

	/* read TGR_PRO_1.REG22, per ch rx_fault, align_ok */
	CA_NE_QX_REG_WRITE(0x800000f6, QX_REG_ACCESS);
	align00 = CA_NE_QX_REG_READ(QX_REG_DATAOUT);

	mdelay(10);

	/* read again */
	CA_NE_QX_REG_WRITE(0x80000081, QX_REG_ACCESS);
	link01 = CA_NE_QX_REG_READ(QX_REG_DATAOUT);

	CA_NE_QX_REG_WRITE(0x800000f5, QX_REG_ACCESS);
	link1231 = CA_NE_QX_REG_READ(QX_REG_DATAOUT);

	CA_NE_QX_REG_WRITE(0x800000f6, QX_REG_ACCESS);
	align01 = CA_NE_QX_REG_READ(QX_REG_DATAOUT);

	if (ca_aal_debug & AAL_DBG_XFI) {
		printk("%s: link00=0x%x, link01=0x%x, link1230=0x%x, link1231=0x%x, align00=0x%x, align01=0x%x\n",
				__func__, link00, link01, link1230, link1231, align00, align01);
	}

	switch (aal_port) {
		case 0:
			if (link00 == 0x84 && link01 == 0x84) {
				if (ca_aal_debug & AAL_DBG_XFI) {
					printk("%s: QXGMII CH0 LINK OK\n", __func__);
				}
				link_up = 1;
			}
			else {
				if (ca_aal_debug & AAL_DBG_XFI) {
					printk("%s: QXGMII CH0 LINK FAIL\n", __func__);
				}
				link_up = 0;
			}
			break;
		case 1:
			if ((link1230 & 0x18) == 0x18 && (link1231 & 0x18) == 0x18) {
				if (ca_aal_debug & AAL_DBG_XFI) {
					printk("%s: QXGMII CH1 LINK OK\n", __func__);
				}
				link_up = 1;
			}
			else {
				if (ca_aal_debug & AAL_DBG_XFI) {
					printk("%s: QXGMII CH1 LINK FAIL\n", __func__);
				}
				link_up = 0;
			}
			break;
		case 2:
			if ((link1230 & 0x300) == 0x300 && (link1231 & 0x300) == 0x300) {
				if (ca_aal_debug & AAL_DBG_XFI) {
					printk("%s: QXGMII CH2 LINK OK\n", __func__);
				}
				link_up = 1;
			}
			else {
				if (ca_aal_debug & AAL_DBG_XFI) {
					printk("%s: QXGMII CH2 LINK FAIL\n", __func__);
				}
				link_up = 0;
			}
			break;
		case 3:
			if ((link1230 & 0x6000) == 0x6000 && (link1231 & 0x6000) == 0x6000) {
				if (ca_aal_debug & AAL_DBG_XFI) {
					printk("%s: QXGMII CH3 LINK OK\n", __func__);
				}
				link_up = 1;
			}
			else {
				if (ca_aal_debug & AAL_DBG_XFI) {
					printk("%s: QXGMII CH3 LINK FAIL\n", __func__);
				}
				link_up = 0;
			}
			break;
	}
	if (align00 == 0x6 && align01 == 0x6) {
		/* return link up only when CH0-3 link OK and align OK */
		link_up = 1;
		if (ca_aal_debug & AAL_DBG_XFI) {
			printk("%s: QXGMII ALIGN OK\n", __func__);
		}
	}
	else {
		/* return link down even when CH0-3 link OK but align NG */
		link_up = 0;
		if (ca_aal_debug & AAL_DBG_XFI) {
			printk("%s: QXGMII ALIGN FAIL!!\n", __func__);
		}
	}

	link_status->link_up = link_up;
	if (link_up) {
		if (g_xfi_drv.xfi_intf_type[0] == AAL_NI_IF_MODE_QXGMII) {
			__qxgmii_get_link_partner_ability(aal_port, NULL);
			__qxgmii_get_ch_speed(aal_port, &(link_status->speed));
		}
		else if (g_xfi_drv.xfi_intf_type[0] == AAL_NI_IF_MODE_QXGMII_RATE_ADAPT) {
			__qxgmii_get_link_partner_ability(aal_port, &(link_status->speed));
		}
		link_status->duplex = 1;
	}
	return CA_E_OK;
}

/** aal_xfi_get_interrupy_status :
 * @brief: Get XFI interrupt status
 */
ca_uint32_t aal_xfi_get_interrupt_status(void)
{
	NI_HV_SXGMII_SXGRA_SXG_INTERRUPT_t sxg_intr;

	sxg_intr.wrd = CA_DEV_NI_REG_READ(0, NI_HV_SXGMII_SXGRA_SXG_INTERRUPT);
	CA_DEV_NI_REG_WRITE(0, sxg_intr.wrd, NI_HV_SXGMII_SXGRA_SXG_INTERRUPT);
	return sxg_intr.wrd;
}

/** aal_xfi_interrupt_enable :
 * @brief: Enable/disable XFI interrupt
 */
void aal_xfi_interrupt_enable(int enable)
{
	NI_HV_SXGMII_SXGRA_SXG_INTENABLE_t sxg_intr_enable;

	sxg_intr_enable.wrd = CA_DEV_NI_REG_READ(device_id, NI_HV_SXGMII_SXGRA_SXG_INTENABLE);
	sxg_intr_enable.bf.linkup_intE = enable;
	CA_DEV_NI_REG_WRITE(device_id, sxg_intr_enable.wrd, NI_HV_SXGMII_SXGRA_SXG_INTENABLE);

	__xfi_rx_en_cfg(0, 0, FALSE);
	__xfi_rx_en_cfg(0, 0, TRUE);
	__xfi_check_ber_notify(0);
}

/** aal_xfi_cfg_get :
 * @brief: Get XFI normal configurations like mode, enable
 */
ca_status_t aal_xfi_cfg_get(
	CA_IN  ca_device_id_t     device_id,
	CA_IN  ca_uint32_t        xfi_idx,
	CA_OUT aal_xfi_cfg_t* config)
{
	XFI_RG00_t                      rg00;
	XFI_RGNEW5_t                    rgnew5;
	XFI_RG31_t                      rg31;
	XFI_RG46_t                      rg46;
	NI_HV_SXGMII_SXGRA_SXGHWANCTL_t an_ctl;

	rg00.wrd   = XFI_REG_READ(device_id, 0, XFI_RG00);
	rgnew5.wrd = XFI_REG_READ(device_id, 0, XFI_RGNEW5);
	rg31.wrd   = XFI_REG_READ(device_id, 0, XFI_RG31);
	rg46.wrd   = XFI_REG_READ(device_id, 0, XFI_RG46);
	an_ctl.wrd = CA_DEV_NI_REG_READ(device_id,NI_HV_SXGMII_SXGRA_SXGHWANCTL);

	config->txdly      = rg00.bf.REG0_TXDLY;
	config->mode_125m  = rg00.bf.REG0_125M_MODE;
	config->spdsel     = rg00.bf.REG0_SPDSEL;
	config->dfe_en     = rgnew5.bf.DFE_EN;
	config->leq_en     = rgnew5.bf.LEQ_EN;
	config->ckref_sel  = rgnew5.bf.REG_CKREF_SEL;
	config->ckref_test_en = rgnew5.bf.REG_CKREF_TEST_EN;
	config->clkout_en     = rg31.bf.REG_CKOUT_EN;
	config->pdown      = rg46.bf.PDOWN;
	config->rx_en      = rg46.bf.RX_EN;
	config->pow_pcix   = rg46.bf.POW_PCIX;
	config->rx_data_en = rg46.bf.RX_DATA_EN;
	config->autoneg_link_timer = an_ctl.bf.linktmr;

	return CA_E_OK;
}

/** aal_xfi_cfg_set :
 * @brief: Set XFI normal configurations like mode, enable
 */
ca_status_t aal_xfi_cfg_set(
	CA_IN  ca_device_id_t     device_id,
	CA_IN  ca_uint32_t        xfi_idx,
	CA_IN  aal_xfi_cfg_mask_t mask,
	CA_IN aal_xfi_cfg_t*      config)
{
	XFI_RG00_t                      rg00;

	ca_uint32_t                     wr_rgnew5 = 0;
	XFI_RGNEW5_t                    rgnew5;
	ca_uint32_t                     wr_rg31 = 0;
	XFI_RG31_t                      rg31;
	XFI_RG46_t                      rg46,
					rg46_old;
	NI_HV_SXGMII_SXGRA_SXGHWANCTL_t an_ctl;

	AAL_XFI_IDX_CHK(xfi_idx);
	CA_NULL_PTR_CHECK(config);

	if(!mask.data32) {
		return CA_E_OK;
	}

	rg00.wrd   = XFI_REG_READ(device_id, 0, XFI_RG00);
	rgnew5.wrd = XFI_REG_READ(device_id, 0, XFI_RGNEW5);
	rg31.wrd   = XFI_REG_READ(device_id, 0, XFI_RG31);
	rg46.wrd   = XFI_REG_READ(device_id, 0, XFI_RG46);
	rg46_old.wrd = rg46.wrd;

	if(mask.s.autoneg_link_timer) {
		an_ctl.wrd = CA_DEV_NI_REG_READ(device_id, NI_HV_SXGMII_SXGRA_SXGHWANCTL);
		an_ctl.bf.linktmr = config->autoneg_link_timer;
		CA_DEV_NI_REG_WRITE(device_id,an_ctl.wrd, NI_HV_SXGMII_SXGRA_SXGHWANCTL);
		ca_printf("%s:%d: NI_HV_SXGMII_SXGRA_SXGHWANCTL[%d] = %#x\n",__func__,__LINE__,xfi_idx,
			CA_DEV_NI_REG_READ(device_id, NI_HV_SXGMII_SXGRA_SXGHWANCTL));
	}

	if(mask.s.txdly) {
		rg00.bf.REG0_TXDLY  = config->txdly;
	}
	if(mask.s.mode_125m) {
		rg00.bf.REG0_125M_MODE = config->mode_125m;
	}
	if(mask.s.spdsel) {
		rg00.bf.REG0_SPDSEL = config->spdsel;
	}
	if(mask.s.txdly || mask.s.mode_125m || mask.s.spdsel) {
		XFI_REG_WRITE(device_id, 0, XFI_RG00, rg00.wrd);
	}

	if(mask.s.dfe_en) {
		rgnew5.bf.DFE_EN = config->dfe_en;
	}
	if(mask.s.leq_en) {
		rgnew5.bf.LEQ_EN = config->leq_en;
		wr_rgnew5 = 1;
	}

	if(mask.s.ckref_sel) {
		rgnew5.bf.REG_CKREF_SEL = config->ckref_sel;
		wr_rgnew5 = 1;
	}
	if(mask.s.ckref_test_en) {
		rgnew5.bf.REG_CKREF_TEST_EN = config->ckref_test_en;
		wr_rgnew5 = 1;
	}
	if(wr_rgnew5) {
		XFI_REG_WRITE(device_id, 0, XFI_RGNEW5, rgnew5.wrd);
	}
	if(mask.s.clkout_en) {
		rg31.bf.REG_CKOUT_EN = config->clkout_en;
		wr_rg31 = 1;
	}
	if(wr_rg31) {
		XFI_REG_WRITE(device_id, 0, XFI_RG31,rg31.wrd);
	}

	if(mask.s.pdown) {
		rg46.bf.PDOWN = config->pdown;
	}
	if(mask.s.rx_en) {
		rg46.bf.RX_EN = config->rx_en;
	}
	if(mask.s.rx_data_en) {
		rg46.bf.RX_DATA_EN = config->rx_data_en;
	}
	if(mask.s.pow_pcix) {
		rg46.bf.POW_PCIX = config->pow_pcix;
	}

	if(!rg46.bf.PDOWN && rg46_old.bf.PDOWN) {
		__xfi_pcs_rst_oper(device_id, xfi_idx, AAL_SXGMII_PCS_CONTROL_OPER_NORMAL);
		__xge_mac_reset(device_id, xfi_idx, AAL_XGE_MAC_CFG_RESET);
		__xfi_rx_en_cfg(device_id,xfi_idx,FALSE);
		XFI_REG_WRITE(device_id, 0, XFI_RG46, rg46.wrd); /* apply new configuration */
		__xfi_rx_en_cfg(device_id,xfi_idx,TRUE);

		/* should wait for ber_notify=1 */
		__xfi_check_ber_notify(xfi_idx);

		__xfi_pcs_rst_oper(device_id, xfi_idx, AAL_SXGMII_PCS_CONTROL_OPER_RESET);
		__xfi_pcs_rst_oper(device_id,xfi_idx,AAL_SXGMII_PCS_CONTROL_OPER_NORMAL);
		__xge_mac_reset(device_id, xfi_idx, AAL_XGE_MAC_CFG_NORMAL);
	} else if(!rg46.bf.RX_EN && rg46_old.bf.RX_EN) {
		/* Reset PCS before CDR reset,
		 * so link status is updated as link-down before stop clock */
		__xfi_pcs_rst_oper(device_id, xfi_idx,
			AAL_SXGMII_PCS_CONTROL_OPER_RESET);
		XFI_REG_WRITE(device_id,xfi_idx,XFI_RG46,rg46.wrd);
		__xfi_pcs_rst_oper(device_id,xfi_idx,
			AAL_SXGMII_PCS_CONTROL_OPER_NORMAL);
	} else if(rg46.wrd != rg46_old.wrd) {
		/* change other configurations */
		XFI_REG_WRITE(device_id, 0, XFI_RG46, rg46.wrd);
	}

	return CA_E_OK;
}

/** aal_xfi_cfg_get :
 * @brief: Get XFI clock/link status
 */
ca_status_t
aal_xfi_status_get(
	CA_IN  ca_device_id_t    device_id,
	CA_IN  ca_uint32_t       xfi_idx,
	CA_OUT aal_xfi_status_t* status)
{
	XFI_RG4D_t                               rg4d;
	ca_uint32_t                              spd;
	NI_HV_SXGMII_SFP_PCS_RX_8B10B_DEC_ERR1_t err1;
	NI_HV_SXGMII_SFP_PCS_RX_8B10B_DEC_ERR0_t err0;

	AAL_XFI_IDX_CHK(xfi_idx);
	CA_NULL_PTR_CHECK(status);

	rg4d.wrd = XFI_REG_READ(device_id, 0, XFI_RG4D);
	status->ber_notify = rg4d.bf.ber_notify;
	status->rxidle     = rg4d.bf.rxidle;
	status->clk_rdy    = rg4d.bf.clk_rdy;

	aal_xfi_speed_get(device_id, xfi_idx, &spd);
	if(spd == AAL_PHY_SPEED_1000) {
		err0.wrd = CA_DEV_NI_REG_READ(device_id, NI_HV_SXGMII_SFP_PCS_RX_8B10B_DEC_ERR0);
		err1.wrd = CA_DEV_NI_REG_READ(device_id, NI_HV_SXGMII_SFP_PCS_RX_8B10B_DEC_ERR1);
	} else {
		err0.wrd = 0;
		err1.wrd = 0;
	}

	status->sfppcserrcnt = ((err1.bf.count << 16) | err0.bf.count);

	return CA_E_OK;
}

/** aal_xfi_pcs_sxgmii_reset :
 * @brief: XFI PCS & SXGMII interface reset
 */
void aal_xfi_pcs_sxgmii_reset(
	ca_device_id_t device_id,
	aal_phy_sxgmii_pcs_control_index_t xfi)
{
	NI_HV_GLB_INTF_RST_CONFIG_t intf_rst_config;

	CA_NI_REG_WRITE(0x00001800, NI_HV_SXGMII_SXGRA_PCSSDSMISCCTL);
	ca_udelay(2000);
	CA_NI_REG_WRITE(0x00003800 ,NI_HV_SXGMII_SXGRA_PCSSDSMISCCTL);

	intf_rst_config.wrd = CA_NI_REG_READ(NI_HV_GLB_INTF_RST_CONFIG);

	if(g_xfi_drv.xfi_pcs_idx [ xfi ] == AAL_SXGMII_PCS_CONTROL_INDEX_0) {
		intf_rst_config.bf.pcs_rst_p5 = 1;
	} else {
		intf_rst_config.bf.pcs_rst_p6 = 1;
	}
	CA_NI_REG_WRITE(intf_rst_config.wrd,NI_HV_GLB_INTF_RST_CONFIG);

	if(g_xfi_drv.xfi_pcs_idx [ xfi ] == AAL_SXGMII_PCS_CONTROL_INDEX_0) {
		intf_rst_config.bf.pcs_rst_p5 = 0;
	} else {
		intf_rst_config.bf.pcs_rst_p6 = 0;
	}
	CA_NI_REG_WRITE(intf_rst_config.wrd,NI_HV_GLB_INTF_RST_CONFIG);

	ca_udelay(__XFI_PCS_RESET_DELAY);

}

/** aal_xfi_reset :
 * @brief: XFI all interfaces reset
 */
void aal_xfi_reset(ca_device_id_t device_id, aal_phy_sxgmii_pcs_control_index_t xfi)
{
	aal_xfi_pcs_sxgmii_reset(device_id,xfi);

	aal_xfi_speed_set(device_id,xfi,g_xfi_drv.xfi_speed[xfi]);
}
//
// release ver - 20190221
//
ca_uint32_t g_xfi_reg_init_tbl_xg[][3] = {
	{ XFI_RG00,   0x000061F0, 0x000061F0 },
		{ XFI_RG01,   0x00004804, 0x00004804 },
		{ XFI_RG02,   0x0000540F, 0x0000340F },
		{ XFI_RG03,   0x0000C13D, 0x0000C13D },
		{ XFI_RG04,   0x00008006, 0x00008006 },
		{ XFI_RG05,   0x0000A093, 0x0000A093 },
		{ XFI_RG06,   0x00004C4C, 0x00004C4C },
		{ XFI_RG07,   0x0000FFFC, 0x0000FFFC },
		{ XFI_RG08,   0x0000202A, 0x0000202A },
		{ XFI_RG09,   0x00008540, 0x00008540 },
		{ XFI_RG0A,   0x00008180, 0x00008180 },
		{ XFI_RG0B,   0x00004002, 0x00004002 },
		{ XFI_RG0C,   0x000000FF, 0x000000FF },
		{ XFI_RG0D,   0x00000046, 0x00000046 },
		{ XFI_RG0E,   0x00008786, 0x00008786 },
		{ XFI_RG0F,   0x000003ED, 0x000003ED },
		{ XFI_RG10,   0x0000001C, 0x0000001C },
		{ XFI_RG11,   0x00000400, 0x00000400 },
		{ XFI_RG12,   0x00007D10, 0x00007D10 },
		{ XFI_RG13,   0x000000FF, 0x000000FF },
		{ XFI_RG14,   0x00000000, 0x00000000 },
		{ XFI_RG15,   0x00000111, 0x00000111 },
		{ XFI_RG16,   0x0000FFFF, 0x0000FFFF },
		{ XFI_RG17,   0x0000820F, 0x0000820F },
		{ XFI_RG18,   0x0000820F, 0x0000820F },
		{ XFI_RG19,   0x0000820F, 0x0000820F },
		{ XFI_RG1A,   0x000083D0, 0x000083D0 },
		{ XFI_RG1B,   0x000000C0, 0x000000C0 },
		{ XFI_RG1C,   0x00000062, 0x00000062 },
		{ XFI_RG1D,   0x00000430, 0x00000430 },
		{ XFI_RG1E,   0x00008000, 0x00008000 },
		{ XFI_RG1F,   0x00000000, 0x00000000 },
		{ XFI_RG20,   0x0000001F, 0x0000001F },
		{ XFI_RG21,   0x00001F04, 0x00001F04 },
		{ XFI_RG22,   0x0000F960, 0x0000F960 },
		{ XFI_RG23,   0x0000000F, 0x0000000F },
		{ XFI_RG24,   0x00001F93, 0x00001F93 },
		{ XFI_RG25,   0x0000F000, 0x0000F000 },
		{ XFI_RG26,   0x000003FF, 0x000003FF },
		{ XFI_RG27,   0x000027C0, 0x000027C0 },
		{ XFI_RG28,   0x0000000F, 0x0000000F },
		{ XFI_RG29,   0x0000FC9F, 0x0000FC9F },
		{ XFI_RG2A,   0x00000000, 0x00000000 },
		{ XFI_RG2B,   0x00003FF2, 0x00003FF2 },
		{ XFI_RG2C,   0x00007D80, 0x00007D80 },
		{ XFI_RG2D,   0x0000401E, 0x0000401E },
		{ XFI_RG2E,   0x0000E3FE, 0x0000E3FE },
		{ XFI_RG2F,   0x00000000, 0x00000000 },
		{ XFI_RG30,   0x0000C924, 0x0000C924 },
		{ XFI_RG31,   0x0000C190, 0x0000C190 },
		{ XFI_RG32,   0x0000827A, 0x0000827A },
		{ XFI_RG33,   0x0000A36A, 0x0000A36A },
		{ XFI_RG34,   0x000024BA, 0x000024BA },
		{ XFI_RG35,   0x00000001, 0x00000001 },
		{ XFI_RG36,   0x00000002, 0x00000002 },
		{ XFI_RG37,   0x00003299, 0x00003299 },
		{ XFI_RG38,   0x0000A510, 0x0000A510 },
		{ XFI_RG39,   0x0000A510, 0x0000A510 },
		{ XFI_RG3A,   0x0000000D, 0x0000000D },
		{ XFI_RG40,   0x0C001180, 0x0C001180 },
		{ XFI_RG41,   0x09FFFF81, 0x09FFFF81 },
		{ XFI_RG42,   0x00000000, 0x00000000 },
		{ XFI_RG43,   0x00000005, 0x00000005 },
		{ XFI_RG44,   0x000057DF, 0x000057DF },
		{ XFI_RG45,   0x00001000, 0x00001000 },
		{ XFI_RG46,   0x003708A7, 0x003708A7 }, // 0x003F08A7
		{ XFI_RG47,   0xBCA000DE, 0xBCA000DE },
		{ XFI_RGNEW0, 0x00000000, 0x00000000 },
		{ XFI_RGNEW1, 0x00000001, 0x00000001 },
//    {XFI_RGNEW2, 0x00000035, 0x00000035},
//    {XFI_RGNEW3, 0x0AC5402C, 0x0AC5402C},
//    {XFI_RGNEW4, 0x02380000, 0x02380000},
	{ XFI_RGNEW5, 0x03030D00, 0x03030D00 },
	{ XFI_RGNEW6, 0x00000000, 0x00000000 },
	{ 0x00000000, 0x00000000, 0 },
};
//
// version - 20190125
//
ca_uint32_t g_xfi_reg_init_tbl_1g[][3] = {
	{ XFI_RG00,   0x00000190, 0x00000190 },
		{ XFI_RG01,   0x00004800, 0x00004800 },
		{ XFI_RG02,   0x0000040F, 0x0000040F },
		{ XFI_RG03,   0x0000C13D, 0x0000C13D },
		{ XFI_RG04,   0x00008006, 0x00008006 },
		{ XFI_RG05,   0x0000A033, 0x0000A033 },
		{ XFI_RG06,   0x00004C4C, 0x00004C4C },
		{ XFI_RG07,   0x0000FFFC, 0x0000FFFC },
		{ XFI_RG08,   0x0000202A, 0x0000202A },
		{ XFI_RG09,   0x00008540, 0x00008540 },
		{ XFI_RG0A,   0x00008180, 0x00008180 },
		{ XFI_RG0B,   0x00004002, 0x00004002 },
		{ XFI_RG0C,   0x000001FF, 0x000001FF },
		{ XFI_RG0D,   0x0000007C, 0x0000007C },
		{ XFI_RG0E,   0x00008786, 0x00008786 },
		{ XFI_RG0F,   0x000003ED, 0x000003ED },
		{ XFI_RG10,   0x0000001C, 0x0000001C },
		{ XFI_RG11,   0x00000400, 0x00000400 },
		{ XFI_RG12,   0x00007D10, 0x00007D10 },
		{ XFI_RG13,   0x000000FF, 0x000000FF },
		{ XFI_RG14,   0x00000000, 0x00000000 },
		{ XFI_RG15,   0x00000111, 0x00000111 },
		{ XFI_RG16,   0x0000FFFF, 0x0000FFFF },
		{ XFI_RG17,   0x0000820F, 0x0000820F },
		{ XFI_RG18,   0x0000820F, 0x0000820F },
		{ XFI_RG19,   0x0000820F, 0x0000820F },
		{ XFI_RG1A,   0x000083D0, 0x000083D0 },
		{ XFI_RG1B,   0x000000C0, 0x000000C0 },
		{ XFI_RG1C,   0x00000062, 0x00000062 },
		{ XFI_RG1D,   0x00000430, 0x00000430 },
		{ XFI_RG1E,   0x00008000, 0x00008000 },
		{ XFI_RG1F,   0x00000000, 0x00000000 },
		{ XFI_RG20,   0x00003F1F, 0x00003F1F },
		{ XFI_RG21,   0x00000024, 0x00000024 },
		{ XFI_RG22,   0x0000F960, 0x0000F960 },
		{ XFI_RG23,   0x0000000F, 0x0000000F },
		{ XFI_RG24,   0x00001F93, 0x00001F93 },
		{ XFI_RG25,   0x0000F000, 0x0000F000 },
		{ XFI_RG26,   0x000003FF, 0x000003FF },
		{ XFI_RG27,   0x000027C0, 0x000027C0 },
		{ XFI_RG28,   0x0000000F, 0x0000000F },
		{ XFI_RG29,   0x0000FC9F, 0x0000FC9F },
		{ XFI_RG2A,   0x00000000, 0x00000000 },
		{ XFI_RG2B,   0x00003FF2, 0x00003FF2 },
		{ XFI_RG2C,   0x00007D80, 0x00007D80 },
		{ XFI_RG2D,   0x00004010, 0x00004010 },
		{ XFI_RG2E,   0x0000E3FE, 0x0000E3FE },
		{ XFI_RG2F,   0x00000000, 0x00000000 },
		{ XFI_RG30,   0x0000C924, 0x0000C924 },
		{ XFI_RG31,   0x0000C190, 0x0000C190 },
		{ XFI_RG32,   0x0000FFFA, 0x0000FFFA },
		{ XFI_RG33,   0x0000A36A, 0x0000A36A },
		{ XFI_RG34,   0x000024BA, 0x000024BA },
		{ XFI_RG35,   0x00000001, 0x00000001 },
		{ XFI_RG36,   0x00000002, 0x00000002 },
		{ XFI_RG37,   0x00003299, 0x00003299 },
		{ XFI_RG38,   0x0000A510, 0x0000A510 },
		{ XFI_RG39,   0x0000A510, 0x0000A510 },
		{ XFI_RG3A,   0x0000000D, 0x0000000D },
		{ XFI_RG40,   0x0C001180, 0x0C001180 },
		{ XFI_RG41,   0x09FFFF81, 0x09FFFF81 },
		{ XFI_RG42,   0x00000000, 0x00000000 },
		{ XFI_RG43,   0x00000005, 0x00000005 },
		{ XFI_RG44,   0x00005F00, 0x00005F00 },
		{ XFI_RG45,   0x00001200, 0x00001200 },
		{ XFI_RG46,   0x003F08A7, 0x003F08A7 },
		{ XFI_RG47,   0x9CA001DE, 0x9CA001DE },
		{ XFI_RGNEW0, 0x00000000, 0x00000000 },
		{ XFI_RGNEW1, 0x00000000, 0x00000000 },
//    {XFI_RGNEW2, 0x00000035, 0x00000035 },
//    {XFI_RGNEW3, 0x0AC5403C, 0x0AC5403C },
//    {XFI_RGNEW4, 0x03F80000, 0x03F80000 },
	{ XFI_RGNEW5, 0x03010D00, 0x03010D00 },
	{ XFI_RGNEW6, 0x00000000, 0x00000000 },
	{ 0x00000000, 0x00000000, 0 },
};

//
// release ver - 20190221
//
ca_uint32_t g_xfi_reg_init_tbl_xg_0off1on[][3] = {
	{ XFI_RG00,   0x00006190, 0x000061F0 },
	{ XFI_RG01,   0x00004800, 0x00004804 },
	{ XFI_RG02,   0x0000044F, 0x0000340F },
	{ XFI_RG03,   0x0000C12D, 0x0000C13D },
	{ XFI_RG04,   0x00008006, 0x00008006 },
	{ XFI_RG05,   0x0000A090, 0x0000A093 },
	{ XFI_RG06,   0x00004C4C, 0x00004C4C },
	{ XFI_RG07,   0x0000FFFC, 0x0000FFFC },
	{ XFI_RG08,   0x0000202A, 0x0000202A },
	{ XFI_RG09,   0x00008640, 0x00008540 },
	{ XFI_RG0A,   0x00008000, 0x00008180 },
	{ XFI_RG0B,   0x00004002, 0x00004002 },
	{ XFI_RG0C,   0x000001FF, 0x000000FF },
	{ XFI_RG0D,   0x00000046, 0x00000046 },
	{ XFI_RG0E,   0x00008786, 0x00008786 },
	{ XFI_RG0F,   0x000003ED, 0x000003ED },
	{ XFI_RG10,   0x0000001C, 0x0000001C },
	{ XFI_RG11,   0x00000400, 0x00000400 },
	{ XFI_RG12,   0x00007D10, 0x00007D10 },
	{ XFI_RG13,   0x000000FF, 0x000000FF },
	{ XFI_RG14,   0x00000000, 0x00000000 },
	{ XFI_RG15,   0x00000111, 0x00000111 },
	{ XFI_RG16,   0x0000FFFF, 0x0000FFFF },
	{ XFI_RG17,   0x0000000F, 0x0000820F },
	{ XFI_RG18,   0x000028AF, 0x0000820F },
	{ XFI_RG19,   0x000028AF, 0x0000820F },
	{ XFI_RG1A,   0x00002BD0, 0x000083D0 },
	{ XFI_RG1B,   0x000000C0, 0x000000C0 },
	{ XFI_RG1C,   0x00000062, 0x00000062 },
	{ XFI_RG1D,   0x00000430, 0x00000430 },
	{ XFI_RG1E,   0x00000001, 0x00008000 },
	{ XFI_RG1F,   0x00000000, 0x00000000 },
	{ XFI_RG20,   0x0000001F, 0x0000001F },
	{ XFI_RG21,   0x00001F04, 0x00001F04 },
	{ XFI_RG22,   0x0000F900, 0x0000F960 },
	{ XFI_RG23,   0x0000000F, 0x0000000F },
	{ XFI_RG24,   0x00001F93, 0x00001F93 },
	{ XFI_RG25,   0x0000F000, 0x0000F000 },
	{ XFI_RG26,   0x000003FF, 0x000003FF },
	{ XFI_RG27,   0x000027C0, 0x000027C0 },
	{ XFI_RG28,   0x0000000F, 0x0000000F },
	{ XFI_RG29,   0x0000FC9F, 0x0000FC9F },
	{ XFI_RG2A,   0x00000000, 0x00000000 },
	{ XFI_RG2B,   0x00003FF2, 0x00003FF2 },
	{ XFI_RG2C,   0x00007C00, 0x00007D80 },
	{ XFI_RG2D,   0x0000401E, 0x0000401E },
	{ XFI_RG2E,   0x0000E3FE, 0x0000E3FE },
	{ XFI_RG2F,   0x00000000, 0x00000000 },
	{ XFI_RG30,   0x0000C924, 0x0000C924 },
	{ XFI_RG31,   0x0000C190, 0x0000C190 },
	{ XFI_RG32,   0x0000827A, 0x0000827A },
	{ XFI_RG33,   0x0000A36A, 0x0000A36A },
	{ XFI_RG34,   0x000024BA, 0x000024BA },
	{ XFI_RG35,   0x00000001, 0x00000001 },
	{ XFI_RG36,   0x00000002, 0x00000002 },
	{ XFI_RG37,   0x00003299, 0x00003299 },
	{ XFI_RG38,   0x0000A510, 0x0000A510 },
	{ XFI_RG39,   0x0000A510, 0x0000A510 },
	{ XFI_RG3A,   0x0000000D, 0x0000000D },
	{ XFI_RG40,   0x0C001180, 0x0C001180 },
	{ XFI_RG41,   0x09C00001, 0x09FFFF81 },
	{ XFI_RG42,   0x00000000, 0x00000000 },
	{ XFI_RG43,   0x00000005, 0x00000005 },
	{ XFI_RG44,   0x000057DF, 0x000057DF },
	{ XFI_RG45,   0x00001000, 0x00001000 },
	{ XFI_RG46,   0x003188A7, 0x003F08A7 },
	{ XFI_RG47,   0xBCA000DE, 0xBCA000DE },
	{ XFI_RGNEW0, 0x00000000, 0x00000000 },
	{ XFI_RGNEW1, 0x00000000, 0x00000001 },
//    {XFI_RGNEW2, 0x00000035, 0x00000035 },
//    {XFI_RGNEW3, 0x0AC5402C, 0x0AC5402C },
//    {XFI_RGNEW4, 0x00380000, 0x02380000 },
	{ XFI_RGNEW5, 0x03030D00, 0x03030D00 },
	{ XFI_RGNEW6, 0x00000000, 0x00000000 },
	{0x00000000, 0x00000000, 0},
};
//
// release ver - 20190221
//
ca_uint32_t g_xfi_reg_init_tbl_xg_1off0on[][3] = {
	{ XFI_RG00,   0x000061F0, 0x00006190 },
	{ XFI_RG01,   0x00004804, 0x00004800 },
	{ XFI_RG02,   0x0000540F, 0x0000044F },
	{ XFI_RG03,   0x0000C13D, 0x0000C12D },
	{ XFI_RG04,   0x00008006, 0x00008006 },
	{ XFI_RG05,   0x0000A093, 0x0000A090 },
	{ XFI_RG06,   0x00004C4C, 0x00004C4C },
	{ XFI_RG07,   0x0000FFFC, 0x0000FFFC },
	{ XFI_RG08,   0x0000202A, 0x0000202A },
	{ XFI_RG09,   0x00008540, 0x00008640 },
	{ XFI_RG0A,   0x00008180, 0x00008000 },
	{ XFI_RG0B,   0x00004002, 0x00004002 },
	{ XFI_RG0C,   0x000000FF, 0x000001FF },
	{ XFI_RG0D,   0x00000046, 0x00000046 },
	{ XFI_RG0E,   0x00008786, 0x00008786 },
	{ XFI_RG0F,   0x000003ED, 0x000003ED },
	{ XFI_RG10,   0x0000001C, 0x0000001C },
	{ XFI_RG11,   0x00000400, 0x00000400 },
	{ XFI_RG12,   0x00007D10, 0x00007D10 },
	{ XFI_RG13,   0x000000FF, 0x000000FF },
	{ XFI_RG14,   0x00000000, 0x00000000 },
	{ XFI_RG15,   0x00000111, 0x00000111 },
	{ XFI_RG16,   0x0000FFFF, 0x0000FFFF },
	{ XFI_RG17,   0x0000820F, 0x0000000F },
	{ XFI_RG18,   0x0000820F, 0x000028AF },
	{ XFI_RG19,   0x0000820F, 0x000028AF },
	{ XFI_RG1A,   0x000083D0, 0x00002BD0 },
	{ XFI_RG1B,   0x000000C0, 0x000000C0 },
	{ XFI_RG1C,   0x00000062, 0x00000062 },
	{ XFI_RG1D,   0x00000430, 0x00000430 },
	{ XFI_RG1E,   0x00008000, 0x00000001 },
	{ XFI_RG1F,   0x00000000, 0x00000000 },
	{ XFI_RG20,   0x0000001F, 0x0000001F },
	{ XFI_RG21,   0x00001F04, 0x00001F04 },
	{ XFI_RG22,   0x0000F960, 0x0000F900 },
	{ XFI_RG23,   0x0000000F, 0x0000000F },
	{ XFI_RG24,   0x00001F93, 0x00001F93 },
	{ XFI_RG25,   0x0000F000, 0x0000F000 },
	{ XFI_RG26,   0x000003FF, 0x000003FF },
	{ XFI_RG27,   0x000027C0, 0x000027C0 },
	{ XFI_RG28,   0x0000000F, 0x0000000F },
	{ XFI_RG29,   0x0000FC9F, 0x0000FC9F },
	{ XFI_RG2A,   0x00000000, 0x00000000 },
	{ XFI_RG2B,   0x00003FF2, 0x00003FF2 },
	{ XFI_RG2C,   0x00007D80, 0x00007C00 },
	{ XFI_RG2D,   0x0000401E, 0x0000401E },
	{ XFI_RG2E,   0x0000E3FE, 0x0000E3FE },
	{ XFI_RG2F,   0x00000000, 0x00000000 },
	{ XFI_RG30,   0x0000C924, 0x0000C924 },
	{ XFI_RG31,   0x0000C190, 0x0000C190 },
	{ XFI_RG32,   0x0000827A, 0x0000827A },
	{ XFI_RG33,   0x0000A36A, 0x0000A36A },
	{ XFI_RG34,   0x000024BA, 0x000024BA },
	{ XFI_RG35,   0x00000001, 0x00000001 },
	{ XFI_RG36,   0x00000002, 0x00000002 },
	{ XFI_RG37,   0x00003299, 0x00003299 },
	{ XFI_RG38,   0x0000A510, 0x0000A510 },
	{ XFI_RG39,   0x0000A510, 0x0000A510 },
	{ XFI_RG3A,   0x0000000D, 0x0000000D },
	{ XFI_RG40,   0x0C001180, 0x0C001180 },
	{ XFI_RG41,   0x09FFFF81, 0x09C00001 },
	{ XFI_RG42,   0x00000000, 0x00000000 },
	{ XFI_RG43,   0x00000005, 0x00000005 },
	{ XFI_RG44,   0x000057DF, 0x000057DF },
	{ XFI_RG45,   0x00001000, 0x00001000 },
	{ XFI_RG46,   0x003F08A7, 0x003188A7 },
	{ XFI_RG47,   0xBCA000DE, 0xBCA000DE },
	{ XFI_RGNEW0, 0x00000000, 0x00000000 },
	{ XFI_RGNEW1, 0x00000001, 0x00000000 },
//    {XFI_RGNEW2, 0x00000035, 0x00000035 },
//    {XFI_RGNEW3, 0x0AC5402C, 0x0AC5402C },
//    {XFI_RGNEW4, 0x02380000, 0x02380000 },
	{ XFI_RGNEW5, 0x03030D00, 0x03030D00 },
	{ XFI_RGNEW6, 0x00000000, 0x00000000 },
	{0x00000000, 0x00000000, 0},
};
//
// release ver - 20190221
//
ca_uint32_t g_xfi_reg_init_tbl_xg0_1g1[][3] = {
	{ XFI_RG00,   0x000061F0, 0x00000190 },
	   { XFI_RG01,   0x00004804, 0x00004800 },
	   { XFI_RG02,   0x0000540F, 0x0000040F },
	   { XFI_RG03,   0x0000C13D, 0x0000C13D },
	   { XFI_RG04,   0x00008006, 0x00008006 },
	   { XFI_RG05,   0x0000A093, 0x0000A033 },
	   { XFI_RG06,   0x00004C4C, 0x00004C4C },
	   { XFI_RG07,   0x0000FFFC, 0x0000FFFC },
	   { XFI_RG08,   0x0000202A, 0x0000202A },
	   { XFI_RG09,   0x00008540, 0x00008540 },
	   { XFI_RG0A,   0x00008180, 0x00008180 },
	   { XFI_RG0B,   0x00004002, 0x00004002 },
	   { XFI_RG0C,   0x000000FF, 0x000001FF },
	   { XFI_RG0D,   0x00000046, 0x0000007C },
	   { XFI_RG0E,   0x00008786, 0x00008786 },
	   { XFI_RG0F,   0x000003ED, 0x000003ED },
	   { XFI_RG10,   0x0000001C, 0x0000001C },
	   { XFI_RG11,   0x00000400, 0x00000400 },
	   { XFI_RG12,   0x00007D10, 0x00007D10 },
	   { XFI_RG13,   0x000000FF, 0x000000FF },
	   { XFI_RG14,   0x00000000, 0x00000000 },
	   { XFI_RG15,   0x00000111, 0x00000111 },
	   { XFI_RG16,   0x0000FFFF, 0x0000FFFF },
	   { XFI_RG17,   0x0000820F, 0x0000820F },
	   { XFI_RG18,   0x0000820F, 0x0000820F },
	   { XFI_RG19,   0x0000820F, 0x0000820F },
	   { XFI_RG1A,   0x000083D0, 0x000083D0 },
	   { XFI_RG1B,   0x000000C0, 0x000000C0 },
	   { XFI_RG1C,   0x00000062, 0x00000062 },
	   { XFI_RG1D,   0x00000430, 0x00000430 },
	   { XFI_RG1E,   0x00008000, 0x00008000 },
	   { XFI_RG1F,   0x00000000, 0x00000000 },
	   { XFI_RG20,   0x0000001F, 0x00003F1F },
	   { XFI_RG21,   0x00001F04, 0x00000024 },
	   { XFI_RG22,   0x0000F960, 0x0000F960 },
	   { XFI_RG23,   0x0000000F, 0x0000000F },
	   { XFI_RG24,   0x00001F93, 0x00001F93 },
	   { XFI_RG25,   0x0000F000, 0x0000F000 },
	   { XFI_RG26,   0x000003FF, 0x000003FF },
	   { XFI_RG27,   0x000027C0, 0x000027C0 },
	   { XFI_RG28,   0x0000000F, 0x0000000F },
	   { XFI_RG29,   0x0000FC9F, 0x0000FC9F },
	   { XFI_RG2A,   0x00000000, 0x00000000 },
	   { XFI_RG2B,   0x00003FF2, 0x00003FF2 },
	   { XFI_RG2C,   0x00007D80, 0x00007D80 },
	   { XFI_RG2D,   0x0000401E, 0x00004010 },
	   { XFI_RG2E,   0x0000E3FE, 0x0000E3FE },
	   { XFI_RG2F,   0x00000000, 0x00000000 },
	   { XFI_RG30,   0x0000C924, 0x0000C924 },
	   { XFI_RG31,   0x0000C190, 0x0000C190 },
	   { XFI_RG32,   0x0000827A, 0x0000FFFA },
	   { XFI_RG33,   0x0000A36A, 0x0000A36A },
	   { XFI_RG34,   0x000024BA, 0x000024BA },
	   { XFI_RG35,   0x00000001, 0x00000001 },
	   { XFI_RG36,   0x00000002, 0x00000002 },
	   { XFI_RG37,   0x00003299, 0x00003299 },
	   { XFI_RG38,   0x0000A510, 0x0000A510 },
	   { XFI_RG39,   0x0000A510, 0x0000A510 },
	   { XFI_RG3A,   0x0000000D, 0x0000000D },
	   { XFI_RG40,   0x0C001180, 0x0C001180 },
	   { XFI_RG41,   0x09FFFF81, 0x09FFFF81 },
	   { XFI_RG42,   0x00000000, 0x00000000 },
	   { XFI_RG43,   0x00000005, 0x00000005 },
	   { XFI_RG44,   0x000057DF, 0x00005F00 },
	   { XFI_RG45,   0x00001000, 0x00001200 },
	   { XFI_RG46,   0x003F08A7, 0x003F08A7 },
	   { XFI_RG47,   0xBCA000DE, 0x9CA001DE },
	   { XFI_RGNEW0, 0x00000000, 0x00000000 },
	   { XFI_RGNEW1, 0x00000001, 0x00000000 },
//    {XFI_RGNEW2, 0x00000035, 0x00000035 },
//    {XFI_RGNEW3, 0x0AC5402C, 0x0AC5403C },
//    {XFI_RGNEW4, 0x02380000, 0x03F80000 },
	{ XFI_RGNEW5, 0x03030D00, 0x03010D00 },
	{ XFI_RGNEW6, 0x00000000, 0x00000000 },
	{ 0x00000000, 0x00000000, 0 },
};
//
// release ver - take 1g of xfi 0 and xg of xfi 1
//
ca_uint32_t g_xfi_reg_init_tbl_1g0_xg1[][3] = {
	{ XFI_RG00,    0x00000190, 0x000061F0 },
	   { XFI_RG01,    0x00004800, 0x00004804 },
	   { XFI_RG02,    0x0000040F, 0x0000340F },
	   { XFI_RG03,    0x0000C13D, 0x0000C13D },
	   { XFI_RG04,    0x00008006, 0x00008006 },
	   { XFI_RG05,    0x0000A033, 0x0000A093 },
	   { XFI_RG06,    0x00004C4C, 0x00004C4C },
	   { XFI_RG07,    0x0000FFFC, 0x0000FFFC },
	   { XFI_RG08,    0x0000202A, 0x0000202A },
	   { XFI_RG09,    0x00008540, 0x00008540 },
	   { XFI_RG0A,    0x00008180, 0x00008180 },
	   { XFI_RG0B,    0x00004002, 0x00004002 },
	   { XFI_RG0C,    0x000001FF, 0x000000FF },
	   { XFI_RG0D,    0x0000007C, 0x00000046 },
	   { XFI_RG0E,    0x00008786, 0x00008786 },
	   { XFI_RG0F,    0x000003ED, 0x000003ED },
	   { XFI_RG10,    0x0000001C, 0x0000001C },
	   { XFI_RG11,    0x00000400, 0x00000400 },
	   { XFI_RG12,    0x00007D10, 0x00007D10 },
	   { XFI_RG13,    0x000000FF, 0x000000FF },
	   { XFI_RG14,    0x00000000, 0x00000000 },
	   { XFI_RG15,    0x00000111, 0x00000111 },
	   { XFI_RG16,    0x0000FFFF, 0x0000FFFF },
	   { XFI_RG17,    0x0000820F, 0x0000820F },
	   { XFI_RG18,    0x0000820F, 0x0000820F },
	   { XFI_RG19,    0x0000820F, 0x0000820F },
	   { XFI_RG1A,    0x000083D0, 0x000083D0 },
	   { XFI_RG1B,    0x000000C0, 0x000000C0 },
	   { XFI_RG1C,    0x00000062, 0x00000062 },
	   { XFI_RG1D,    0x00000430, 0x00000430 },
	   { XFI_RG1E,    0x00008000, 0x00008000 },
	   { XFI_RG1F,    0x00000000, 0x00000000 },
	   { XFI_RG20,    0x00003F1F, 0x0000001F },
	   { XFI_RG21,    0x00000024, 0x00001F04 },
	   { XFI_RG22,    0x0000F960, 0x0000F960 },
	   { XFI_RG23,    0x0000000F, 0x0000000F },
	   { XFI_RG24,    0x00001F93, 0x00001F93 },
	   { XFI_RG25,    0x0000F000, 0x0000F000 },
	   { XFI_RG26,    0x000003FF, 0x000003FF },
	   { XFI_RG27,    0x000027C0, 0x000027C0 },
	   { XFI_RG28,    0x0000000F, 0x0000000F },
	   { XFI_RG29,    0x0000FC9F, 0x0000FC9F },
	   { XFI_RG2A,    0x00000000, 0x00000000 },
	   { XFI_RG2B,    0x00003FF2, 0x00003FF2 },
	   { XFI_RG2C,    0x00007D80, 0x00007D80 },
	   { XFI_RG2D,    0x00004010, 0x0000401E },
	   { XFI_RG2E,    0x0000E3FE, 0x0000E3FE },
	   { XFI_RG2F,    0x00000000, 0x00000000 },
	   { XFI_RG30,    0x0000C924, 0x0000C924 },
	   { XFI_RG31,    0x0000C190, 0x0000C190 },
	   { XFI_RG32,    0x0000FFFA, 0x0000827A },
	   { XFI_RG33,    0x0000A36A, 0x0000A36A },
	   { XFI_RG34,    0x000024BA, 0x000024BA },
	   { XFI_RG35,    0x00000001, 0x00000001 },
	   { XFI_RG36,    0x00000002, 0x00000002 },
	   { XFI_RG37,    0x00003299, 0x00003299 },
	   { XFI_RG38,    0x0000A510, 0x0000A510 },
	   { XFI_RG39,    0x0000A510, 0x0000A510 },
	   { XFI_RG3A,    0x0000000D, 0x0000000D },
	   { XFI_RG40,    0x0C001180, 0x0C001180 },
	   { XFI_RG41,    0x09FFFF81, 0x09FFFF81 },
	   { XFI_RG42,    0x00000000, 0x00000000 },
	   { XFI_RG43,    0x00000005, 0x00000005 },
	   { XFI_RG44,    0x00005F00, 0x000057DF },
	   { XFI_RG45,    0x00001200, 0x00001000 },
	   { XFI_RG46,    0x003F08A7, 0x003F08A7 },
	   { XFI_RG47,    0x9CA001DE, 0xBCA000DE },
	   { XFI_RGNEW0,  0x00000000, 0x00000000 },
	   { XFI_RGNEW1,  0x00000000, 0x00000001 },
//    {XFI_RGNEW2,  0x00000035, 0x00000035},
//    {XFI_RGNEW3,  0x0AC5403C, 0x0AC5402C},
//    {XFI_RGNEW4,  0x03F80000, 0x02380000},
	{ XFI_RGNEW5,  0x03010D00, 0x03030D00 },
	{ XFI_RGNEW6,  0x00000000, 0x00000000 },
	{ 0x00000000, 0x00000000, 0 },
};
//
// release ver - 20190221
//
ca_uint32_t g_xfi_reg_init_tbl_xg0_2d5g1[][3] = {
	{ XFI_RG00,   0x000061F0, 0x00002190 },
	 { XFI_RG01,   0x00004804, 0x00007800 },
	 { XFI_RG02,   0x0000540F, 0x0000040F },
	 { XFI_RG03,   0x0000C13D, 0x0000C13D },
	 { XFI_RG04,   0x00008006, 0x00008006 },
	 { XFI_RG05,   0x0000A093, 0x0000A093 },
	 { XFI_RG06,   0x00004C4C, 0x00004C4C },
	 { XFI_RG07,   0x0000FFFC, 0x0000FFFC },
	 { XFI_RG08,   0x0000202A, 0x0000202A },
	 { XFI_RG09,   0x00008540, 0x00008540 },
	 { XFI_RG0A,   0x00008180, 0x00008180 },
	 { XFI_RG0B,   0x00004002, 0x00004002 },
	 { XFI_RG0C,   0x000000FF, 0x000001FF },
	 { XFI_RG0D,   0x00000046, 0x00000060 },
	 { XFI_RG0E,   0x00008786, 0x00008786 },
	 { XFI_RG0F,   0x000003ED, 0x000003ED },
	 { XFI_RG10,   0x0000001C, 0x0000001C },
	 { XFI_RG11,   0x00000400, 0x00000400 },
	 { XFI_RG12,   0x00007D10, 0x00007D10 },
	 { XFI_RG13,   0x000000FF, 0x000000FF },
	 { XFI_RG14,   0x00000000, 0x00000000 },
	 { XFI_RG15,   0x00000111, 0x00000111 },
	 { XFI_RG16,   0x0000FFFF, 0x0000FFFF },
	 { XFI_RG17,   0x0000820F, 0x0000820F },
	 { XFI_RG18,   0x0000820F, 0x0000820F },
	 { XFI_RG19,   0x0000820F, 0x0000820F },
	 { XFI_RG1A,   0x000083D0, 0x000083D0 },
	 { XFI_RG1B,   0x000000C0, 0x000000C0 },
	 { XFI_RG1C,   0x00000062, 0x00000062 },
	 { XFI_RG1D,   0x00000430, 0x00000430 },
	 { XFI_RG1E,   0x00008000, 0x00008000 },
	 { XFI_RG1F,   0x00000000, 0x00000000 },
	 { XFI_RG20,   0x0000001F, 0x00003F1F },
	 { XFI_RG21,   0x00001F04, 0x00000024 },
	 { XFI_RG22,   0x0000F960, 0x0000F960 },
	 { XFI_RG23,   0x0000000F, 0x0000000F },
	 { XFI_RG24,   0x00001F93, 0x00001F93 },
	 { XFI_RG25,   0x0000F000, 0x0000F000 },
	 { XFI_RG26,   0x000003FF, 0x000003FF },
	 { XFI_RG27,   0x000027C0, 0x000027C0 },
	 { XFI_RG28,   0x0000000F, 0x0000000F },
	 { XFI_RG29,   0x0000FC9F, 0x0000FC9F },
	 { XFI_RG2A,   0x00000000, 0x00000000 },
	 { XFI_RG2B,   0x00003FF2, 0x00003FF2 },
	 { XFI_RG2C,   0x00007D80, 0x00007D80 },
	 { XFI_RG2D,   0x0000401E, 0x00004010 },
	 { XFI_RG2E,   0x0000E3FE, 0x0000E3FE },
	 { XFI_RG2F,   0x00000000, 0x00000000 },
	 { XFI_RG30,   0x0000C924, 0x0000C924 },
	 { XFI_RG31,   0x0000C190, 0x0000C190 },
	 { XFI_RG32,   0x0000827A, 0x0000FFFA },
	 { XFI_RG33,   0x0000A36A, 0x0000A36A },
	 { XFI_RG34,   0x000024BA, 0x000024BA },
	 { XFI_RG35,   0x00000001, 0x00000001 },
	 { XFI_RG36,   0x00000002, 0x00000002 },
	 { XFI_RG37,   0x00003299, 0x00003299 },
	 { XFI_RG38,   0x0000A510, 0x0000A510 },
	 { XFI_RG39,   0x0000A510, 0x0000A510 },
	 { XFI_RG3A,   0x0000000D, 0x0000000D },
	 { XFI_RG40,   0x0C001180, 0x0C001180 },
	 { XFI_RG41,   0x09FFFF81, 0x09FFFF81 },
	 { XFI_RG42,   0x00000000, 0x00000000 },
	 { XFI_RG43,   0x00000005, 0x00000405 },
	 { XFI_RG44,   0x000057DF, 0x000057DF },
	 { XFI_RG45,   0x00001000, 0x00001000 },
	 { XFI_RG46,   0x003F08A7, 0x003F08A7 },
	 { XFI_RG47,   0xBCA000DE, 0x9CA001DE },
	 { XFI_RGNEW0, 0x00000000, 0x00000000 },
	 { XFI_RGNEW1, 0x00000001, 0x00000000 },
//    {XFI_RGNEW2, 0x00000035, 0x00000035},
//    {XFI_RGNEW3, 0x0AC5402C, 0x0AF7403C},
//    {XFI_RGNEW4, 0x02380000, 0x07F80000},
	{ XFI_RGNEW5, 0x03030D00, 0x03010D00 },
	{ XFI_RGNEW6, 0x00000000, 0x00000000 },
	{ 0x00000000, 0x00000000, 0 },
};
//
// release ver - 20180718
//
ca_uint32_t g_xfi_reg_init_tbl_2d5g[][3] = {
	{ XFI_RG00,   0x00002190, 0x00002190 },
	      { XFI_RG01,   0x00007800, 0x00007800 },
	      { XFI_RG02,   0x0000040F, 0x0000040F },
	      { XFI_RG03,   0x0000C13D, 0x0000C13D },
	      { XFI_RG04,   0x00008006, 0x00008006 },
	      { XFI_RG05,   0x0000A093, 0x0000A093 },
	      { XFI_RG06,   0x00004C4C, 0x00004C4C },
	      { XFI_RG07,   0x0000FFFC, 0x0000FFFC },
	      { XFI_RG08,   0x0000202A, 0x0000202A },
	      { XFI_RG09,   0x00008540, 0x00008540 },
	      { XFI_RG0A,   0x00008180, 0x00008180 },

	      { XFI_RG0B,   0x00004002, 0x00004002 },
	      { XFI_RG0C,   0x000001FF, 0x000001FF },
	      { XFI_RG0D,   0x00000060, 0x00000060 },
	      { XFI_RG0E,   0x00008786, 0x00008786 },
	      { XFI_RG0F,   0x000003ED, 0x000003ED },
	      { XFI_RG10,   0x0000001C, 0x0000001C },
	      { XFI_RG11,   0x00000400, 0x00000400 },
	      { XFI_RG12,   0x00007D10, 0x00007D10 },
	      { XFI_RG13,   0x000000FF, 0x000000FF },
	      { XFI_RG14,   0x00000000, 0x00000000 },
	      { XFI_RG15,   0x00000111, 0x00000111 },
	      { XFI_RG16,   0x0000FFFF, 0x0000FFFF },
	      { XFI_RG17,   0x0000820F, 0x0000820F },
	      { XFI_RG18,   0x0000820F, 0x0000820F },
	      { XFI_RG19,   0x0000820F, 0x0000820F },
	      { XFI_RG1A,   0x000083D0, 0x000083D0 },
	      { XFI_RG1B,   0x000000C0, 0x000000C0 },
	      { XFI_RG1C,   0x00000062, 0x00000062 },
	      { XFI_RG1D,   0x00000430, 0x00000430 },
	      { XFI_RG1E,   0x00008000, 0x00008000 },
	      { XFI_RG1F,   0x00000000, 0x00000000 },
	      { XFI_RG20,   0x00003F1F, 0x00003F1F },
	      { XFI_RG21,   0x00000024, 0x00000024 },
	      { XFI_RG22,   0x0000F960, 0x0000F960 },
	      { XFI_RG23,   0x0000000F, 0x0000000F },
	      { XFI_RG24,   0x00001F93, 0x00001F93 },
	      { XFI_RG25,   0x0000F000, 0x0000F000 },
	      { XFI_RG26,   0x000003FF, 0x000003FF },
	      { XFI_RG27,   0x000027C0, 0x000027C0 },
	      { XFI_RG28,   0x0000000F, 0x0000000F },
	      { XFI_RG29,   0x0000FC9F, 0x0000FC9F },
	      { XFI_RG2A,   0x00000000, 0x00000000 },
	      { XFI_RG2B,   0x00003FF2, 0x00003FF2 },
	      { XFI_RG2C,   0x00007D80, 0x00007D80 },
	      { XFI_RG2D,   0x00004010, 0x00004010 },
	      { XFI_RG2E,   0x0000E3FE, 0x0000E3FE },
	      { XFI_RG2F,   0x00000000, 0x00000000 },
	      { XFI_RG30,   0x0000C924, 0x0000C924 },
	      { XFI_RG31,   0x0000C190, 0x0000C190 },
	      { XFI_RG32,   0x0000FFFA, 0x0000FFFA },
	      { XFI_RG33,   0x0000A36A, 0x0000A36A },
	      { XFI_RG34,   0x000024BA, 0x000024BA },
	      { XFI_RG35,   0x00000001, 0x00000001 },
	      { XFI_RG36,   0x00000002, 0x00000002 },
	      { XFI_RG37,   0x00003299, 0x00003299 },
	      { XFI_RG38,   0x0000A510, 0x0000A510 },
	      { XFI_RG39,   0x0000A510, 0x0000A510 },
	      { XFI_RG3A,   0x0000000D, 0x0000000D },
	      { XFI_RG40,   0x0C001180, 0x0C001180 },
	      { XFI_RG41,   0x09FFFF81, 0x09FFFF81 },
	      { XFI_RG42,   0x00000000, 0x00000000 },
	      { XFI_RG43,   0x00000405, 0x00000405 },
	      { XFI_RG44,   0x000057DF, 0x000057DF },
	      { XFI_RG45,   0x00001000, 0x00001000 },
	      { XFI_RG46,   0x003F08A7, 0x003F08A7 },
	      { XFI_RG47,   0x9CA001DE, 0x9CA001DE },
	      { XFI_RGNEW0, 0x00000000, 0x00000000 },
	      { XFI_RGNEW1, 0x00000000, 0x00000000 },
//    {XFI_RGNEW2, 0x00000035, 0x00000035},
//    {XFI_RGNEW3, 0x0AF7403C, 0x0AF7403C},
//    {XFI_RGNEW4, 0x07F80000, 0x07F80000},
	{ XFI_RGNEW5, 0x03010D00, 0x03010D00 },
	{ XFI_RGNEW6, 0x00000000, 0x00000000 },
	{ 0x00000000, 0x00000000, 0 },
};
//
// release ver - 20190125
//
ca_uint32_t g_xfi_reg_init_tbl_2g[][3]         = {
	{ XFI_RG00,   0x00004190, 0x00004190 },
	{ XFI_RG01,   0x00004800, 0x00004800 },
	{ XFI_RG02,   0x0000040F, 0x0000040F },
	{ XFI_RG03,   0x0000C13D, 0x0000C13D },
	{ XFI_RG04,   0x00008006, 0x00008006 },
	{ XFI_RG05,   0x0000A033, 0x0000A033 },
	{ XFI_RG06,   0x00004C4C, 0x00004C4C },
	{ XFI_RG07,   0x0000FFFC, 0x0000FFFC },
	{ XFI_RG08,   0x0000202A, 0x0000202A },
	{ XFI_RG09,   0x00008540, 0x00008540 },
	{ XFI_RG0A,   0x00008180, 0x00008180 },
	{ XFI_RG0B,   0x00004002, 0x00004002 },
	{ XFI_RG0C,   0x000001FF, 0x000001FF },
	{ XFI_RG0D,   0x0000007C, 0x0000007C },
	{ XFI_RG0E,   0x00008786, 0x00008786 },
	{ XFI_RG0F,   0x000003ED, 0x000003ED },
	{ XFI_RG10,   0x0000001C, 0x0000001C },
	{ XFI_RG11,   0x00000400, 0x00000400 },
	{ XFI_RG12,   0x00007D10, 0x00007D10 },
	{ XFI_RG13,   0x000000FF, 0x000000FF },
	{ XFI_RG14,   0x00000000, 0x00000000 },
	{ XFI_RG15,   0x00000111, 0x00000111 },
	{ XFI_RG16,   0x0000FFFF, 0x0000FFFF },
	{ XFI_RG17,   0x0000820F, 0x0000820F },
	{ XFI_RG18,   0x0000820F, 0x0000820F },
	{ XFI_RG19,   0x0000820F, 0x0000820F },
	{ XFI_RG1A,   0x000083D0, 0x000083D0 },
	{ XFI_RG1B,   0x000000C0, 0x000000C0 },
	{ XFI_RG1C,   0x00000062, 0x00000062 },
	{ XFI_RG1D,   0x00000430, 0x00000430 },
	{ XFI_RG1E,   0x00008000, 0x00008000 },
	{ XFI_RG1F,   0x00000000, 0x00000000 },
	{ XFI_RG20,   0x00003F1F, 0x00003F1F },
	{ XFI_RG21,   0x00000024, 0x00000024 },
	{ XFI_RG22,   0x0000F960, 0x0000F960 },
	{ XFI_RG23,   0x0000000F, 0x0000000F },
	{ XFI_RG24,   0x00001F93, 0x00001F93 },
	{ XFI_RG25,   0x0000F000, 0x0000F000 },
	{ XFI_RG26,   0x000003FF, 0x000003FF },
	{ XFI_RG27,   0x000027C0, 0x000027C0 },
	{ XFI_RG28,   0x0000000F, 0x0000000F },
	{ XFI_RG29,   0x0000FC9F, 0x0000FC9F },
	{ XFI_RG2A,   0x00000000, 0x00000000 },
	{ XFI_RG2B,   0x00003FF2, 0x00003FF2 },
	{ XFI_RG2C,   0x00007D80, 0x00007D80 },
	{ XFI_RG2D,   0x00004010, 0x00004010 },
	{ XFI_RG2E,   0x0000E3FE, 0x0000E3FE },
	{ XFI_RG2F,   0x00000000, 0x00000000 },
	{ XFI_RG30,   0x0000C924, 0x0000C924 },
	{ XFI_RG31,   0x0000C190, 0x0000C190 },
	{ XFI_RG32,   0x0000FFFA, 0x0000FFFA },
	{ XFI_RG33,   0x0000A36A, 0x0000A36A },
	{ XFI_RG34,   0x000024BA, 0x000024BA },
	{ XFI_RG35,   0x00000001, 0x00000001 },
	{ XFI_RG36,   0x00000002, 0x00000002 },
	{ XFI_RG37,   0x00003299, 0x00003299 },
	{ XFI_RG38,   0x0000A510, 0x0000A510 },
	{ XFI_RG39,   0x0000A510, 0x0000A510 },
	{ XFI_RG3A,   0x0000000D, 0x0000000D },
	{ XFI_RG40,   0x0C001180, 0x0C001180 },
	{ XFI_RG41,   0x09FFFF81, 0x09FFFF81 },
	{ XFI_RG42,   0x00000000, 0x00000000 },
	{ XFI_RG43,   0x00000005, 0x00000005 },
	{ XFI_RG44,   0x00005F00, 0x00005F00 },
	{ XFI_RG45,   0x00001200, 0x00001200 },
	{ XFI_RG46,   0x003F08A7, 0x003F08A7 },
	{ XFI_RG47,   0x9CA001DE, 0x9CA001DE },
	{ XFI_RGNEW0, 0x00000000, 0x00000000 },
	{ XFI_RGNEW1, 0x00000000, 0x00000000 },
//    {XFI_RGNEW2, 0x00000035, 0x00000035},
//    {XFI_RGNEW3, 0x0AC5403C, 0x0AC5403C},
//    {XFI_RGNEW4, 0x03F80000, 0x03F80000},
	{ XFI_RGNEW5, 0x03010D00, 0x03010D00 },
	{ XFI_RGNEW6, 0x00000000, 0x00000000 },
	{0x00000000, 0x00000000, 0},
};
//
// Version 20200211
//
ca_uint32_t g_xfi_reg_init_tbl_xg_tmp[][3] = {
	{ 0xF550C000, 0x00006390, 0 },
	{ 0xF550C004, 0x00004000, 0 },
	{ 0xF550C008, 0x00000047, 0 },
	{ 0xF550C00C, 0x0000C72A, 0 },
	{ 0xF550C010, 0x0000FFF8, 0 },
	{ 0xF550C014, 0x0000FF43, 0 },
	{ 0xF550C018, 0x00002403, 0 },
	{ 0xF550C01C, 0x0000FFFF, 0 },
	{ 0xF550C020, 0x0000242A, 0 },
	{ 0xF550C024, 0x00000200, 0 },
	{ 0xF550C028, 0x00000180, 0 },
	{ 0xF550C02C, 0x00002001, 0 },
	{ 0xF550C030, 0x000000FF, 0 },
	{ 0xF550C034, 0x00000044, 0 },
	{ 0xF550C038, 0x00008786, 0 },
	{ 0xF550C03C, 0x000003ED, 0 },
	{ 0xF550C040, 0x0000401C, 0 },
	{ 0xF550C044, 0x00000400, 0 },
	{ 0xF550C048, 0x00007D10, 0 },
	{ 0xF550C04C, 0x000000FF, 0 },
	{ 0xF550C050, 0x00000000, 0 },
	{ 0xF550C054, 0x00000111, 0 },
	{ 0xF550C058, 0x0000FFFF, 0 },
	{ 0xF550C05C, 0x0000820F, 0 },
	{ 0xF550C060, 0x0000820F, 0 },
	{ 0xF550C064, 0x0000820F, 0 },
	{ 0xF550C068, 0x000083D0, 0 },
	{ 0xF550C06C, 0x000000C0, 0 },
	{ 0xF550C070, 0x00000062, 0 },
	{ 0xF550C074, 0x00000430, 0 },
	{ 0xF550C078, 0x00008000, 0 },
	{ 0xF550C07C, 0x00000000, 0 },
	{ 0xF550C080, 0x0000001F, 0 },
	{ 0xF550C084, 0x00001F04, 0 },
	{ 0xF550C088, 0x0000F920, 0 },
	{ 0xF550C08C, 0x0000000F, 0 },
	{ 0xF550C090, 0x00001F93, 0 },
	{ 0xF550C094, 0x0000F000, 0 },
	{ 0xF550C098, 0x000003FF, 0 },
	{ 0xF550C09C, 0x000027C0, 0 },
	{ 0xF550C0A0, 0x0000000F, 0 },
	{ 0xF550C0A4, 0x0000FC9F, 0 },
	{ 0xF550C0A8, 0x00000000, 0 },
	{ 0xF550C0AC, 0x00003FF2, 0 },
	{ 0xF550C0B0, 0x00007D80, 0 },
	{ 0xF550C0B4, 0x0000401E, 0 },
	{ 0xF550C0B8, 0x0000E3FE, 0 },
	{ 0xF550C0BC, 0x00000000, 0 },
	{ 0xF550C0C0, 0x00008024, 0 },
	{ 0xF550C0C4, 0x0000C110, 0 },
	{ 0xF550C0C8, 0x0000820A, 0 },
	{ 0xF550C0CC, 0x0000A36A, 0 },
	{ 0xF550C0D0, 0x000008BA, 0 },
	{ 0xF550C0D4, 0x00000001, 0 },
	{ 0xF550C0D8, 0x00000002, 0 },
	{ 0xF550C0DC, 0x00004299, 0 },
	{ 0xF550C0E0, 0x00005290, 0 },
	{ 0xF550C0E4, 0x00005290, 0 },
	{ 0xF550C0E8, 0x0000000D, 0 },
	{ 0xF550C0EC, 0x0C001180, 0 },
	{ 0xF550C0F0, 0x09FFFFC1, 0 },
	{ 0xF550C0F4, 0x00000000, 0 },
	{ 0xF550C0F8, 0x00000005, 0 },
	{ 0xF550C0FC, 0x000057DF, 0 },
	{ 0xF550C100, 0x000010C0, 0 },
	{ 0xF550C104, 0x06FF0842, 0 },
	{ 0xF550C108, 0x0360078E, 0 },
	{ 0xF550C10C, 0x00037800, 0 },
	{ 0xF550C110, 0x00000160, 0 },
	{ 0xF550C114, 0x00000000, 0 },
	{ 0xF550C118, 0x00005054, 0 },
	{ 0xF550C11C, 0x00000005, 0 },
	{ 0xF550C120, 0x00000000, 0 },
	{ 0xF550C124, 0x00000001, 0 },
	{ 0xF550C128, 0x02022D00, 0 },
	{ 0xF550C12C, 0x00008000, 0 },
	{ 0xF550C130, 0x00000066, 0 },
	{ 0xF550C134, 0x0000F777, 0 },
	{ 0xf550c138, 0x598, 0 },
	{ 0x00000000, 0x00000000, 0 },
};

ca_uint32_t g_xfi_reg_init_tbl_1g_tmp[][3] = {
	{ 0xF550C000,   0x00000390, 0 },
	{ 0xF550C004,   0x00004000, 0 },
	{ 0xF550C008,   0x00000047, 0 },
	{ 0xF550C00C,   0x0000C72A, 0 },
	{ 0xF550C010,   0x0000FFF8, 0 },
	{ 0xF550C014,   0x0000FF43, 0 },
	{ 0xF550C018,   0x00002403, 0 },
	{ 0xF550C01C,   0x0000FFFF, 0 },
	{ 0xF550C020,   0x0000242A, 0 },
	{ 0xF550C024,   0x00000200, 0 },
	{ 0xF550C028,   0x00000180, 0 },
	{ 0xF550C02C,   0x00002001, 0 },
	{ 0xF550C030,   0x000000FF, 0 },
	{ 0xF550C034,   0x00000044, 0 },
	{ 0xF550C038,   0x00008786, 0 },
	{ 0xF550C03C,   0x000003ED, 0 },
	{ 0xF550C040,   0x0000401C, 0 },
	{ 0xF550C044,   0x00000400, 0 },
	{ 0xF550C048,   0x00007D10, 0 },
	{ 0xF550C04C,   0x000000FF, 0 },
	{ 0xF550C050,   0x00000000, 0 },
	{ 0xF550C054,   0x00000111, 0 },
	{ 0xF550C058,   0x0000FFFF, 0 },
	{ 0xF550C05C,   0x0000820F, 0 },
	{ 0xF550C060,   0x0000820F, 0 },
	{ 0xF550C064,   0x0000820F, 0 },
	{ 0xF550C068,   0x000083D0, 0 },
	{ 0xF550C06C,   0x000000C0, 0 },
	{ 0xF550C070,   0x00000062, 0 },
	{ 0xF550C074,   0x00000430, 0 },
	{ 0xF550C078,   0x00008000, 0 },
	{ 0xF550C07C,   0x00000000, 0 },
	{ 0xF550C080,   0x0000001F, 0 },
	{ 0xF550C084,   0x00001F04, 0 },
	{ 0xF550C088,   0x0000F920, 0 },
	{ 0xF550C08C,   0x0000000F, 0 },
	{ 0xF550C090,   0x00001F93, 0 },
	{ 0xF550C094,   0x0000F000, 0 },
	{ 0xF550C098,   0x000003FF, 0 },
	{ 0xF550C09C,   0x000027C0, 0 },
	{ 0xF550C0A0,   0x0000000F, 0 },
	{ 0xF550C0A4,   0x0000FC9F, 0 },
	{ 0xF550C0A8,   0x00000000, 0 },
	{ 0xF550C0AC,   0x00003FF2, 0 },
	{ 0xF550C0B0,   0x00007D80, 0 },
	{ 0xF550C0B4,   0x0000401E, 0 },
	{ 0xF550C0B8,   0x0000E3FE, 0 },
	{ 0xF550C0BC,   0x00000000, 0 },
	{ 0xF550C0C0,   0x00008024, 0 },
	{ 0xF550C0C4,   0x0000C110, 0 },
	{ 0xF550C0C8,   0x0000820A, 0 },
	{ 0xF550C0CC,   0x00004E62, 0 },
	{ 0xF550C0D0,   0x000008BA, 0 },
	{ 0xF550C0D4,   0x00000001, 0 },
	{ 0xF550C0D8,   0x00000002, 0 },
	{ 0xF550C0DC,   0x00004299, 0 },
	{ 0xF550C0E0,   0x00005010, 0 },
	{ 0xF550C0E4,   0x00005010, 0 },
	{ 0xF550C0E8,   0x0000000D, 0 },
	{ 0xF550C0EC,   0x0C001180, 0 },
	{ 0xF550C0F0,   0x09FFFFC1, 0 },
	{ 0xF550C0F4,   0x00000000, 0 },
	{ 0xF550C0F8,   0x00000005, 0 },
	{ 0xF550C0FC,   0x000057DF, 0 },
	{ 0xF550C100,   0x000012C0, 0 },
	{ 0xF550C104,   0x06FF0842, 0 },
	{ 0xF550C108,   0x0360078E, 0 },
	{ 0xF550C10C,   0x00037800, 0 },
	{ 0xF550C110,   0x00000160, 0 },
	{ 0xF550C114,   0x00000000, 0 },
	{ 0xF550C118,   0x00005054, 0 },
	{ 0xF550C11C,   0x00000005, 0 },
	{ 0xF550C120,   0x00000000, 0 },
	{ 0xF550C124,   0x00000001, 0 },
	{ 0xF550C128,   0x02022D00, 0 },
	{ 0xF550C12C,   0x00008000, 0 },
	{ 0xF550C130,   0x00000066, 0 },
	{ 0xF550C134,   0x0000F777, 0 },
	{ 0xf550c138,   0x00000598, 0 },
	{ 0xF550C104,   0x6878842, 0 },
	{ 0xF550C104,   0x6f78842, 0 },
	{ 0xF550C104,   0x6ff0842, 0 },
	{ 0x00000000,   0x00000000, 0 },
};


static ca_scfg_eth_serdes_speed_t __xfi_cfg_get_speed(void)
{
        ca_scfg_eth_serdes_speed_t speed;

        speed = ONU_ETH_SERDES_SPEED_INVALID;
        if (g_xfi_drv.xfi_speed[0] == AAL_PHY_SPEED_2500) {
                speed = ONU_ETH_SERDES_SPEED_3DOT125G;
        }
        else if (g_xfi_drv.xfi_speed[0] == AAL_PHY_SPEED_10000) {
                speed = ONU_ETH_SERDES_SPEED_10DOT3125G;
        }
        else if (g_xfi_drv.xfi_speed[0] == AAL_PHY_SPEED_1000) {
                speed = ONU_ETH_SERDES_SPEED_1DOT25G;
        }
        else {
                ca_printf("ca-ne: ERROR, not support XFI scfg configurtion xfi0 speed %d\r\n", g_xfi_drv.xfi_speed[0]);
                return speed;
	}
	return speed;
}

/** __xfi_cfg_init_with_profile
 *@breif: initialize XFI withe the profile locate at /etc/serdes/serdes_default_venus_xfi.txt
 */
static ca_status_t
__xfi_cfg_init_with_profile(
	ca_device_id_t device_id,
	aal_phy_sxgmii_pcs_control_index_t pcs_index)
{
	int i, readback_idx, delay_idx;
	//ca_uint32_t idx = 0;
	ca_uint32_t *column;
	ca_uint32_t reg_off, value, readback, delay;
	struct Serdes  *serdes;
	static ca_scfg_eth_serdes_speed_t xfi0_speed, xfi1_speed;

	if (ca_aal_debug & AAL_DBG_XFI) {
		ca_printf("%s: L%u, bitmap of enabled XFI %#X\r\n", __FUNCTION__, __LINE__, g_xfi_drv.xfi_bmp);
	}

	/* Venus only has one XFI port */
	if (g_xfi_drv.xfi_bmp != 1) {
		/* both off */
		return CA_E_ERROR;
	}
	/* xfi0 off, xfi1 on */
	xfi0_speed = ONU_ETH_SERDES_SPEED_INVALID;
	xfi1_speed = __xfi_cfg_get_speed();

	if (ca_aal_debug & AAL_DBG_XFI) {
		ca_printf("%s: xfi0_speed=%d, xfi1_speed=%d\n", __func__, xfi0_speed, xfi1_speed);
	}
	serdes = load_xfi_serdes(xfi_serdes_mode, xfi0_speed, xfi1_speed);
	if (serdes == NULL)  {
		if (ca_aal_debug & AAL_DBG_XFI) {
			ca_printf("%s: there is no xfi serdes file found or parse error!!\n", __func__);
		}
		return CA_E_ERROR;
	}

	ca_printf("%s: use settings of /etc/serdes/serdes_default_venus_xfi.txt\n", __func__);

	readback_idx = serdes->column_num;
	delay_idx = serdes->column_num + 1;
	column = serdes->cells;
	for (i = 0; i < serdes->row_num; ++i) {
		reg_off = column[0];
		value = column[serdes->value_index];
		readback = column[serdes->column_num];
		delay = column[serdes->column_num + 1];

		pcs_index = 0;

		if (reg_off == XFI_RG46) {
			/* power on but disable RX_EN, to prevent pkt incoming */
			XFI_REG_WRITE(device_id, pcs_index, reg_off, value & 0xFFF7FFFF);
		}
		else {
			XFI_REG_WRITE(device_id, pcs_index, reg_off, value);
		}
		if (ca_aal_debug & AAL_DBG_XFI) {
			ca_printf("%s: %d 0x%08X 0x%08X\n", __func__, pcs_index, reg_off, value);
		}

		if (delay != 0) {
			if (ca_aal_debug & AAL_DBG_XFI) {
				ca_printf("%s: %d 0x%08X 0x%08X %d\n", __func__, pcs_index, reg_off, value, delay);
			}
			mdelay(delay);
		}
		column += serdes->column_num + 2;
	}
	return CA_E_OK;
}

/** __xfi_cfg_init_xg
 *@breif: initialize XFI & NI-MAC as 10G
 */
static void
__xfi_cfg_init_xg(
	ca_device_id_t device_id,
	aal_phy_sxgmii_pcs_control_index_t pcs_index)
{
	ca_uint32_t idx = 0;
	ca_uint32_t(*prof)[3] = NULL; /* XFI init profile pointer */
	ca_uint8_t xfi_bmp = 0;

	if(ca_aal_debug & AAL_DBG_XFI) {
		ca_printf("%s: L%u, bitmap of enabled XFI %#X\r\n",__FUNCTION__,__LINE__,g_xfi_drv.xfi_bmp);
	}

	if(g_xfi_tmp_prof_use) {
		//
		// When XFI BMP = 0xff, use temporary profile
		//
		xfi_bmp = 0xFF;
	} else {
		xfi_bmp = g_xfi_drv.xfi_bmp;
	}

	/* Venus only have xfi0, no xfi1 the xfi_bmp should always be 1 */
	if (xfi_bmp == 1) {
		prof = g_xfi_reg_init_tbl_xg_1off0on;
	}
	else if (xfi_bmp == 0xff) {
		prof = g_xfi_reg_init_tbl_xg_tmp;
	}
	else {
		printk("%s: xfi_bmp 0x%x is not supported!!\n", __func__, xfi_bmp);
		return;
	}

	for(idx = 0; ; idx++){
		if(prof[ idx ][ 0 ] == 0) {
			break;
		}

		if(XFI_RG46 == prof[idx][0]) {
			/* power on but disable RX_EN, to prevent pkt incoming */
			XFI_REG_WRITE(device_id, 0, prof[idx][0], prof[idx][pcs_index + 1] & 0xFFF7FFFF);
			ca_mdelay(30);
		} else if(XFI_RGNEW5 == prof[idx][0]) {
			XFI_REG_WRITE(device_id, 0, prof[idx][0], prof[idx][pcs_index + 1]);
			ca_mdelay(20);
		} else if(XFI_RG48 <= prof[idx][0] && XFI_RG4D >= prof[idx][0]) {
			/* read-only registers */
		} else {
			XFI_REG_WRITE(device_id, 0, prof[idx][0], prof[idx][pcs_index + 1]);
		}
	}
}

static void __xfi_cfg_init_1g(
	ca_device_id_t device_id,
	aal_phy_sxgmii_pcs_control_index_t pcs_index)
{
	ca_uint32_t idx = 0;
	ca_uint32_t(*prof)[3] = NULL; /* XFI init profile pointer */
	ca_uint8_t xfi_bmp = 0;

	if(g_xfi_tmp_prof_use) {
		//
		// When XFI BMP = 0xff, use temporary profile
		//
		xfi_bmp = 0xFF;
	} else {
		xfi_bmp = g_xfi_drv.xfi_bmp;
	}

	switch(xfi_bmp){

	case 0x01: /* xfi0 on, xfi1 off */
		prof = g_xfi_reg_init_tbl_1g;
		break;
	case 0x02: /* xfi0 off, xfi1 on */
		prof = g_xfi_reg_init_tbl_1g;
		break;
	case 0x03: /* xfi0 on, xfi1 on */
		if(g_xfi_drv.xfi_speed[pcs_index] <= AAL_PHY_SPEED_1000) {
			prof = g_xfi_reg_init_tbl_1g;
		} else if(g_xfi_drv.xfi_speed[pcs_index] == AAL_PHY_SPEED_10000) {
			prof = g_xfi_reg_init_tbl_xg0_1g1;
		} else if(g_xfi_drv.xfi_speed[pcs_index] == AAL_PHY_SPEED_1000) {
			prof = g_xfi_reg_init_tbl_1g0_xg1;
		} else if(g_xfi_drv.xfi_speed[pcs_index] <= AAL_PHY_SPEED_100) {
			prof = g_xfi_reg_init_tbl_1g0_xg1;
		} else if(g_xfi_drv.xfi_speed[pcs_index] == AAL_PHY_SPEED_10000) {
			prof = g_xfi_reg_init_tbl_xg0_1g1;
		} else {
			ca_printf("ca-ne: ERROR, not support XFI scfg configurtion xfi%d speed %d NOW!\r\n",
				pcs_index, g_xfi_drv.xfi_speed[pcs_index]);
			return;
		}
		break;
	case 0xFF:
	default  :
		/* both off */
		prof = g_xfi_reg_init_tbl_1g_tmp;
		break;
	}

	for(idx = 0; ; idx++){
		if(prof[ idx ][ 0 ] == 0) {
			break;
		}

		if(XFI_RG46 == prof[idx][0]) { /* power on but disable RX_DATA_EN, to prevent pkt incoming */
			XFI_REG_WRITE(device_id, 0, prof[idx][0], prof[idx][pcs_index + 1] & 0x3bFFFF);
			ca_mdelay(30);
		} else if(XFI_RGNEW5 == prof[idx][0]) {
			XFI_REG_WRITE(device_id, 0, prof[idx][0], prof[idx][pcs_index + 1]);
			ca_mdelay(10);
		} else if(XFI_RG48 <= prof[idx][0] && XFI_RG4D >= prof[idx][0]) { /* read-only registers */
			//ca_udelay(1);
		} else {
			XFI_REG_WRITE(device_id, 0, prof[idx][0], prof[idx][pcs_index + 1]);
			ca_udelay(10);
		}
	}
}


static void __xfi_cfg_init_2g(
	ca_device_id_t device_id,
	aal_phy_sxgmii_pcs_control_index_t pcs_index)
{
	ca_uint32_t idx = 0;
	ca_uint32_t (*prof)[3] = g_xfi_reg_init_tbl_2g; /* XFI init profile pointer */
	ca_uint8_t xfi_bmp = 0;

	if(g_xfi_tmp_prof_use) {
		//
		// When XFI BMP = 0xff, use temporary profile
		//
		xfi_bmp = 0xFF;
		return;
	} else {
		xfi_bmp = g_xfi_drv.xfi_bmp;
	}

	for(idx = 0; ; idx++){
		if(prof[ idx ][ 0 ] == 0) {
			break;
		}

		XFI_REG_WRITE (device_id, 0, prof[idx][0], prof[idx][pcs_index + 1]);
		if(XFI_RG46 == prof[idx][0] || XFI_RGNEW5 == prof[idx][0]) {
			ca_mdelay(20);
		} else {
			ca_udelay(10);
		}
	}
}

static void __xfi_cfg_init_2d5g(
	ca_device_id_t device_id,
	aal_phy_sxgmii_pcs_control_index_t pcs_index)
{
	ca_uint32_t idx = 0;
	ca_uint32_t (*prof)[3] = g_xfi_reg_init_tbl_2d5g;
	ca_uint8_t xfi_bmp = 0;

	if(g_xfi_tmp_prof_use) {
		//
		// When XFI BMP = 0xff, use temporary profile
		//
		xfi_bmp = 0xFF;
		return;
	} else {
		xfi_bmp = g_xfi_drv.xfi_bmp;
	}

	for(idx = 0; ; idx++){
		if(prof[ idx ][ 0 ] == 0) {
			break;
		}
		XFI_REG_WRITE(device_id, 0, prof[idx][0], prof[idx][pcs_index + 1]);
		if(XFI_RG46 == prof[idx][0] || XFI_RGNEW5 == prof[idx][0]) {
			ca_mdelay(20);
		} else {
			ca_udelay(10);
		}
	}
}


static ca_status_t
__xfi_leq_en_toggle(
	ca_device_id_t device_id,
	ca_uint32_t    xfi_idx)
{
	aal_xfi_cfg_mask_t mask;
	aal_xfi_cfg_t      cfg;

	mask.s.leq_en = 1;
	cfg.leq_en    = 0;
	aal_xfi_cfg_set( device_id, xfi_idx, mask, &cfg );

	mask.s.leq_en = 1;
	cfg.leq_en    = 1;
	aal_xfi_cfg_set( device_id, xfi_idx, mask, &cfg );

	return CA_E_OK;
}

/** __xfi_disable_clk_generation:
 *@brief: disable XFI clock generation output
 *@note: once XFI0/1_CLKN/P clock generation is disabled, the PINs CLKN, CLKP will output nothing
 */
static void
__xfi_disable_clk_generation(
	ca_device_id_t device_id,
	ca_uint32_t    pcs_index)
{
	XFI_RG0A_t  xfi_rg0a;

	xfi_rg0a.wrd = XFI_REG_READ(device_id, 0, XFI_RG0A);
	xfi_rg0a.bf.REG0_CK_LA_EN = 0;
	XFI_REG_WRITE(device_id, 0, XFI_RG0A, xfi_rg0a.wrd);
	ca_mdelay(1);
}

static inline
ca_status_t
__xfi_link_monitor(
	ca_device_id_t device_id,
	aal_phy_sxgmii_pcs_control_index_t pcs_index)
{
	ca_status_t                        ret           = CA_E_OK;
	NI_HV_SXGMII_SXGRA_SXG_INTERRUPT_t sxg_int;
	NI_HV_SXGMII_PCS_PCSSTS1_t         pcs_sts;
	ca_uint32_t                        i             = XFI_AUTONEG_TIMEOUT;

	do{
		sxg_int.wrd = CA_DEV_NI_REG_READ(device_id, NI_HV_SXGMII_SXGRA_SXG_INTERRUPT);
		if(sxg_int.bf.linkup_intI) {
			CA_DEV_NI_REG_WRITE(device_id, sxg_int.wrd, NI_HV_SXGMII_SXGRA_SXG_INTERRUPT);
			ca_printf("%s: Link up interrupt detected!!!\n",__func__);
			goto ERR_XFI_LINK_MONITOR;
		}
		ca_sleep(1);
	} while(--i != 0);

	pcs_sts.wrd = CA_DEV_NI_REG_READ(device_id, NI_HV_SXGMII_PCS_PCSSTS1);
	if(!!!pcs_sts.bf.linkup) {
		ret = CA_E_TIMEOUT;
	}

ERR_XFI_LINK_MONITOR:
	if(ret == CA_E_OK) {
		ca_printf("%s: Link up detected!!!\n",__func__);
	} else {
		ca_printf("%s: Can't detect Link!!!\n",__func__);
	}

	return ret;
}

/** aal_xfi_port2xfi:
 *@brief: translate AAL port index to XFI index
 *@return: XFI index if support, otherwise, return invalid u32
 */
ca_uint32_t aal_xfi_port2xfi(ca_port_id_t aal_port)
{
	if((aal_port < XFI_MAC_PORT_START) ||
	   aal_port >= (XFI_MAC_PORT_START + XFI_NUM)) {
		return CA_UINT32_INVALID;
	}

	return (aal_port - XFI_MAC_PORT_START);
}

/** aal_xfi_speed_get :
 * @brief: Get XFI link speed result
 */
ca_status_t
aal_xfi_speed_get(
	ca_device_id_t device_id,
	ca_uint32_t    pcs_index,
	ca_uint32_t* speed)
{
	NI_HV_SXGMII_SXGRA_PCSCTL_t       pcs_ctl;
	NI_HV_SXGMII_SXGRA_SXGHWANCTL_t   hwan_ctl;
	NI_HV_SXGMII_SXGRA_SXGHWANSTS_t   hwan_sts;
	NI_HV_SXGMII_SXGRA_LINKSPEEDCTL_t speed_ctl;

	AAL_XFI_IDX_CHK(pcs_index);
	CA_NULL_PTR_CHECK(speed);

	if(!__xfi_chk_hw_enable(device_id,pcs_index)) {
		ca_printf("%s: xfi %u isn't enabled\n",__FUNCTION__,pcs_index);
		return CA_E_UNAVAIL;
	}

	pcs_ctl.wrd = CA_DEV_NI_REG_READ(device_id, NI_HV_SXGMII_SXGRA_PCSCTL);
	/*
	 * 0 => XFI PCS
	 * 1 => 1000BASE-X PCS
	 */
	if(pcs_ctl.bf.pcs1gen == 0 && pcs_ctl.bf.hisgmiien == 0) {
		hwan_ctl.wrd = CA_DEV_NI_REG_READ(device_id, NI_HV_SXGMII_SXGRA_SXGHWANCTL);

		if(hwan_ctl.bf.hwanenable) {
			hwan_sts.wrd = CA_DEV_NI_REG_READ(device_id,NI_HV_SXGMII_SXGRA_SXGHWANSTS);
			*speed = hwan_sts.bf.hwanlinkspeed;
		} else {
			speed_ctl.wrd = CA_DEV_NI_REG_READ(device_id,NI_HV_SXGMII_SXGRA_LINKSPEEDCTL);
			*speed = speed_ctl.bf.linkspeed;
		}
	} else {
		*speed = pcs_ctl.bf.hisgmiien ? AAL_PHY_SPEED_2500 : AAL_PHY_SPEED_1000;
	}

	return CA_E_OK;
}

#ifdef XFI_LINK_DUMP
static void __xfi_link_dump(
	ca_device_id_t device_id,
	ca_uint32_t pcs_index,
	ca_uint32_t speed)
{
	NI_HV_SXGMII_PCS_PCSSTS1_t    pcs_sts;
	NI_HV_SXGMII_SFP_PCS_STATUS_t sfp_sts;
	NI_HV_SXGMII_SXGRA_PCSCTL_t   pcs_ctl;
	char*                         speed_str     =  NULL;

	pcs_ctl.wrd = CA_DEV_NI_REG_READ(device_id, NI_HV_SXGMII_SXGRA_PCSCTL);
	speed_str = aal_eth_phy_speed_str_get(device_id,(aal_phy_speed_mode_t)speed);
	if(pcs_ctl.bf.pcs1gen) { /* 1G, 2.5G link */
		sfp_sts.wrd = CA_NI_REG_READ(NI_HV_SXGMII_SFP_PCS_STATUS);
		ca_printf("%s: dev %d PCS %d %s Link status: sfp_sts.wrd=%#x, link %s\n",
			__func__,device_id,pcs_index,speed_str,sfp_sts.wrd,sfp_sts.bf.LinkStat ? "Up" : "Down");
	} else {
		pcs_sts.wrd = CA_NI_REG_READ(NI_HV_SXGMII_PCS_PCSSTS1);
		ca_printf("%s: dev %d PCS %d %s Link status: pcs_sts.wrd=%#x, link %s\n",
			__func__,device_id,pcs_index,speed_str,pcs_sts.wrd,pcs_sts.bf.linkup ? "Up" : "Down");
	}
}
#endif

ca_status_t
__xfi_pcs_linkspdctl_cfg(
	ca_device_id_t dev_id,
	ca_uint32_t    pcs_idx,
	aal_xfi_speed_mode_t speed)
{
	ca_status_t                       ret           = CA_E_OK;
	NI_HV_SXGMII_SXGRA_LINKSPEEDCTL_t sxgra_spd_cfg;

	if(speed >= AAL_PHY_SPEED_MAX) {
		ret = CA_E_PARAM;
		return ret;
	}

	/* set PCS mode: TODO: need to check whether set mode before pcs reset?? */
	if(speed == AAL_PHY_SPEED_10000 || speed == AAL_PHY_SPEED_5000) {
		CA_DEV_NI_REG_WRITE(dev_id,0x80000000,NI_HV_SXGMII_SXGRA_PCSCTL); /* XFI PCS */
	} else if(speed <= AAL_PHY_SPEED_1000) {
		CA_DEV_NI_REG_WRITE(dev_id,0x1,NI_HV_SXGMII_SXGRA_PCSCTL); /* 1000BASE-X PCS */
	} else {
		/* 2.5G, 2G */
		CA_DEV_NI_REG_WRITE(dev_id,0x11,NI_HV_SXGMII_SXGRA_PCSCTL); /* HISGMII  PCS */
	}

	if(speed == AAL_PHY_SPEED_2000) {
		return ret;
	}

	sxgra_spd_cfg.wrd = CA_DEV_NI_REG_READ(dev_id,NI_HV_SXGMII_SXGRA_LINKSPEEDCTL);
	sxgra_spd_cfg.bf.linkspeed = speed;

	sxgra_spd_cfg.bf.autoneg_complete = 0;
	CA_DEV_NI_REG_WRITE(dev_id,sxgra_spd_cfg.wrd,NI_HV_SXGMII_SXGRA_LINKSPEEDCTL);
	ca_mdelay(1);

	sxgra_spd_cfg.bf.autoneg_complete = 1;
	CA_DEV_NI_REG_WRITE(dev_id,sxgra_spd_cfg.wrd,NI_HV_SXGMII_SXGRA_LINKSPEEDCTL);
	ca_mdelay(1);

	return ret;
}

/** aal_xfi_speed_set :
 * @brief: Set XFI force link speed based on pcs_index
 * @note: this function will take about 100 miliseconds delay.
 */
ca_status_t
aal_xfi_speed_set(
	ca_device_id_t       device_id,
	ca_uint32_t    	     pcs_index,
	aal_xfi_speed_mode_t speed)
{
	typedef void (*prof_func)(ca_device_id_t, aal_phy_sxgmii_pcs_control_index_t);
	prof_func prof_func_list[] = {
		__xfi_cfg_init_1g,
		__xfi_cfg_init_1g,
		__xfi_cfg_init_1g,
		__xfi_cfg_init_xg,
		__xfi_cfg_init_2g,
		__xfi_cfg_init_2d5g,
		__xfi_cfg_init_xg,
		NULL};
	prof_func                     run_prof_func;
	NI_HV_SXGMII_PCS_PCSSTS1_t    pcs_sts;
	NI_HV_SXGMII_SFP_PCS_STATUS_t sfp_sts;
	NI_HV_SXGMII_SXGRA_PCSCTL_t   pcs_ctl;
	aal_ni_xge_pcs_status_t       xge_pcs_sts;
	int                           i              = 0;
	const char*                   speed_str[]      = { "10M", "100M", "1G", "10G", "2G", "2.5G", "5G" };
	ca_status_t     ret;

	AAL_XFI_IDX_CHK(pcs_index);
	AAL_XFI_SPEED_CHK(speed);

	run_prof_func = prof_func_list[speed];
	
	if(!run_prof_func) {
		return CA_E_OK;
	}
	/*
	** update speed configuration to local global variable
	*/
	if(CA_E_OK != __xfi_speed_update(device_id,pcs_index,speed)) {
		ca_printf("%s(): !error: __xfi_speed_update return fail!\r\n",__func__);
		return CA_E_PARAM;
	}

	/* make sure the XFI is released for S/W to configure */
	__xfi_pcs_rst_oper(device_id,pcs_index,AAL_SXGMII_PCS_CONTROL_OPER_NORMAL);
	__xge_mac_reset(device_id,pcs_index,AAL_XGE_MAC_CFG_RESET);
	__xfi_rx_en_cfg(device_id,pcs_index,FALSE);

	__sxgmii_init(device_id,pcs_index,speed);

	ret = __xfi_cfg_init_with_profile(device_id, pcs_index);
	if (ret != CA_E_OK) {
		if (ca_aal_debug & AAL_DBG_XFI) {
			ca_printf("%s: parse xfi profile error using default settings\n", __func__);
		}
		run_prof_func(device_id, pcs_index);
	}
	else {
		if (ca_aal_debug & AAL_DBG_XFI) {
			printk("%s: parse xfi profile OK...\n", __func__);
		}
	}

	__xfi_leq_en_toggle(device_id,pcs_index);

	__xfi_rx_en_cfg(device_id,pcs_index,TRUE);

	/* should wait for ber_notify=1 */
	__xfi_check_ber_notify(pcs_index);

	//
	// reset PCS
	//
	__xfi_pcs_rst_oper(device_id,pcs_index,AAL_SXGMII_PCS_CONTROL_OPER_RESET);
	__xfi_pcs_rst_oper(device_id,pcs_index,AAL_SXGMII_PCS_CONTROL_OPER_NORMAL);

	__xfi_pcs_linkspdctl_cfg(device_id,pcs_index,speed);

	__xfi_disable_clk_generation(device_id,pcs_index);
	//
	// Release reset of xge mac
	//
	__xge_mac_reset(device_id,pcs_index,AAL_XGE_MAC_CFG_NORMAL);
	//
	// clear rxfault
	//
	i = 0;
	do{
		aal_ni_xge_pcs_status_get(device_id,pcs_index,&xge_pcs_sts);
		if(ca_aal_debug & AAL_DBG_XFI) {
			ca_printf("%s: i %u rx_fault %u\n",__FUNCTION__, i, xge_pcs_sts.rxfault);
		}
		if (i ++ == 10) {
			break;
		}
	} while(xge_pcs_sts.rxfault);
	//
	// check PCS link status
	//
	i = 30;
	pcs_ctl.wrd = CA_DEV_NI_REG_READ(device_id,NI_HV_SXGMII_SXGRA_PCSCTL);
	do{
		ca_mdelay(1);
		/* check PCS link status */
		if(pcs_ctl.bf.pcs1gen) {
			/* 1G, 2.5G link */
			sfp_sts.wrd = CA_DEV_NI_REG_READ(device_id,NI_HV_SXGMII_SFP_PCS_STATUS);
			if(sfp_sts.bf.LinkStat && ( ca_aal_debug & AAL_DBG_XFI )) {
				ca_printf(
					"%s: dev %d PCS %d %s Link status: sfp_sts.wrd=%#x, wait_tim = %ums\n",
					__func__,
					device_id,
					pcs_index,
					speed_str[speed],
					sfp_sts.wrd,
					(30 - i));
				break;
			}
			continue;
		}

		/* check pcs link status */
		pcs_sts.wrd = CA_DEV_NI_REG_READ(device_id,NI_HV_SXGMII_PCS_PCSSTS1);

		if(pcs_sts.bf.linkup && ( ca_aal_debug & AAL_DBG_XFI )) {
			ca_printf(
				"%s: dev %d PCS %d %s Link status: pcs_sts.wrd=%#x, wait_tim = %ums\n",
				__func__,
				device_id,
				pcs_index,
				speed_str[speed],
				pcs_sts.wrd,
				(30 - i));
			break;
		}
	} while(--i != 0);

	return CA_E_OK;
}

/* special settings to change the auto-nego configure words for RTL8261i */
static void __xfi_hw_auto_nego_set_cfg_words(ca_device_id_t device_id, aal_phy_sxgmii_pcs_control_index_t pcs_index, ca_uint8_t cfgwd_opcode)
{
	ca_uint32_t                         sxgmii_offset;
	NI_HV_SXGMII_SXGRA_ANRXCFGWDCTL_t   anrx_cfgwd;
	NI_HV_SXGMII_SXGRA_ANTXCFGWD_t      antx_cfgwd;
	NI_HV_SXGMII_SXGRA_ANTXCFGWD2_t     antx_cfgwd2;
	NI_HV_SXGMII_SXGRA_ANTXCFGWD3_t     antx_cfgwd3;

	sxgmii_offset = pcs_index * SXGMII_STRIDE;

	/* change autonego. configure words for RTL8261I */
	anrx_cfgwd.wrd = CA_DEV_NI_REG_READ(device_id, NI_HV_SXGMII_SXGRA_ANRXCFGWDCTL + sxgmii_offset);
	anrx_cfgwd.bf.rxcfgwd_opcode = cfgwd_opcode;
	ca_printf("%s: anrx_cfgwd.wrd=0x%x\n", __func__, anrx_cfgwd.wrd);
	CA_DEV_NI_REG_WRITE(device_id, anrx_cfgwd.wrd, NI_HV_SXGMII_SXGRA_ANRXCFGWDCTL + sxgmii_offset);

	antx_cfgwd.wrd = CA_DEV_NI_REG_READ(device_id, NI_HV_SXGMII_SXGRA_ANTXCFGWD + sxgmii_offset);
	antx_cfgwd.wrd = (antx_cfgwd.wrd & 0xffffff00) + cfgwd_opcode;
	ca_printf("%s: antx_cfgwd.wrd = 0x%x\n", __func__, antx_cfgwd.wrd);
	CA_DEV_NI_REG_WRITE(device_id, antx_cfgwd.wrd, NI_HV_SXGMII_SXGRA_ANTXCFGWD + sxgmii_offset);

	antx_cfgwd2.wrd = CA_DEV_NI_REG_READ(device_id, NI_HV_SXGMII_SXGRA_ANTXCFGWD2 + sxgmii_offset);
	antx_cfgwd2.wrd = (antx_cfgwd2.wrd & 0xffffff00) + cfgwd_opcode;
	ca_printf("%s: antx_cfgwd2.wrd = 0x%x\n", __func__, antx_cfgwd2.wrd);
	CA_DEV_NI_REG_WRITE(device_id, antx_cfgwd2.wrd, NI_HV_SXGMII_SXGRA_ANTXCFGWD2 + sxgmii_offset);

	antx_cfgwd3.wrd = CA_DEV_NI_REG_READ(device_id, NI_HV_SXGMII_SXGRA_ANTXCFGWD3 + sxgmii_offset);
	antx_cfgwd3.wrd = (antx_cfgwd3.wrd & 0xffffff00) + cfgwd_opcode;
	ca_printf("%s: antx_cfgwd3.wrd = 0x%x\n", __func__, antx_cfgwd3.wrd);
	CA_DEV_NI_REG_WRITE(device_id, antx_cfgwd3.wrd, NI_HV_SXGMII_SXGRA_ANTXCFGWD3 + sxgmii_offset);
}

/** aal_xfi_do_hw_autoneg :
 * @brief: Hardware autoneg implement
 */
static ca_status_t
__usxgmii_do_hw_an(
	ca_device_id_t device_id,
	aal_phy_sxgmii_pcs_control_index_t pcs_index)
{
	ca_uint32_t                        i;
	NI_HV_SXGMII_SXGRA_SXGHWANCTL_t    sxg_hw_an_ctl;
	NI_HV_SXGMII_SXGRA_SXGMISCCTL_t    sxg_misc_ctl;
	NI_HV_SXGMII_SXGRA_LINKSPEEDCTL_t  link_speed;
	NI_HV_SXGMII_SXGRA_SXG_INTERRUPT_t sxg_int;
	aal_ni_xge_cmn_cfg_t               xge_cmn_cfg;
	aal_ni_xge_cmn_cfg_mask_t          xge_cmn_msk;
	ca_status_t                        ret           = CA_E_OK;

	memset(&xge_cmn_msk,0x00,sizeof( aal_ni_xge_cmn_cfg_mask_t ));
	xge_cmn_msk.s.tx_rst = 1;
	xge_cmn_msk.s.rx_rst = 1;

	/* set up XFI to 10G first */
	aal_xfi_speed_set(device_id,pcs_index,AAL_PHY_SPEED_10000);

	/* change autonego. configure words for RTL8261I */
	if (aal_eth_phy_is_rtl8261i(0, XFI_PHY_ADDR(pcs_index)) == CA_E_OK) {
		__xfi_hw_auto_nego_set_cfg_words(device_id, pcs_index, 0xaa);
	}

	ret = __xfi_link_monitor(device_id,pcs_index);
	if(ret != CA_E_OK) {
		return ret;
	}

	//ca_printf("%s: Check Auto nego. request..\n", __func__);
	i = XFI_AUTONEG_TIMEOUT;
	do{
		sxg_int.wrd = CA_DEV_NI_REG_READ(device_id,NI_HV_SXGMII_SXGRA_SXG_INTERRUPT);
		if(!sxg_int.bf.ancfgwddet_intI) {
			ca_mdelay(1);
			continue;
		}

		CA_DEV_NI_REG_WRITE(device_id,sxg_int.wrd,NI_HV_SXGMII_SXGRA_SXG_INTERRUPT);
		ca_printf("%s: Received Auto nego. request!!!\n",__func__);
		break;
	} while(--i != 0);

#if 0 /* Interrupt can't work properly for now */
	if(i == 0) {
		ca_printf("%s: There is no Auto nego. request received!!!\n",__func__);
	}
#endif

	/* disable data path */
	xge_cmn_cfg.tx_rst   = 1;
	xge_cmn_cfg.rx_rst   = 1;
	aal_ni_xge_cmn_config_set(device_id,pcs_index,xge_cmn_msk,&xge_cmn_cfg);

	ca_printf("%s: Do HW Auto nego...\n",__func__);

	sxg_hw_an_ctl.wrd = CA_DEV_NI_REG_READ(device_id,NI_HV_SXGMII_SXGRA_SXGHWANCTL);
	sxg_hw_an_ctl.bf.linktmr    = 0x3D090;
	sxg_hw_an_ctl.bf.hwanstart  = 1;
	sxg_hw_an_ctl.bf.hwanenable = AAL_USXGMII_AN_ENABLE;
	CA_DEV_NI_REG_WRITE(device_id,sxg_hw_an_ctl.wrd,NI_HV_SXGMII_SXGRA_SXGHWANCTL);

	i = XFI_AUTONEG_TIMEOUT;
	do{
		sxg_int.wrd = CA_DEV_NI_REG_READ(device_id,NI_HV_SXGMII_SXGRA_SXG_INTERRUPT);
		if(!sxg_int.bf.hwancomplete_intI) {
			ca_mdelay(10);
			continue;
		}

		CA_DEV_NI_REG_WRITE(device_id,sxg_int.wrd,NI_HV_SXGMII_SXGRA_SXG_INTERRUPT);
		ca_mdelay(100);
		sxg_int.wrd = CA_DEV_NI_REG_READ(device_id,NI_HV_SXGMII_SXGRA_SXG_INTERRUPT);
		//ca_printf("%s: after write sxg_int.wrd=0x%x\n", __func__, sxg_int.wrd);

		/* keep HW auto nego. enabled always */
		//sxg_hw_an_ctl.wrd = CA_DEV_NI_REG_READ(device_id, NI_HV_SXGMII_SXGRA_SXGHWANCTL);
		//sxg_hw_an_ctl.bf.hwanenable = 0;
		//CA_DEV_NI_REG_WRITE(device_id, sxg_hw_an_ctl.wrd, NI_HV_SXGMII_SXGRA_SXGHWANCTL);

		/* read link speed */
		link_speed.wrd = CA_DEV_NI_REG_READ(device_id,NI_HV_SXGMII_SXGRA_LINKSPEEDCTL);
		ca_printf("%s: auto neg complete=%d, link speed=%d\n",__func__,
			link_speed.bf.autoneg_complete,link_speed.bf.linkspeed);

		/* recenter the USXGMII elastic buffers */
		sxg_misc_ctl.wrd = CA_DEV_NI_REG_READ(device_id,NI_HV_SXGMII_SXGRA_SXGMISCCTL);
		sxg_misc_ctl.bf.txgmfreinit = 1;
		sxg_misc_ctl.bf.txxgmfreinit = 1;
		sxg_misc_ctl.bf.rxgmfreinit = 1;
		sxg_misc_ctl.bf.rxxgmfreinit = 1;
		CA_DEV_NI_REG_WRITE(device_id,sxg_misc_ctl.wrd,NI_HV_SXGMII_SXGRA_SXGMISCCTL);
		ca_udelay(100);

		if(link_speed.bf.linkspeed <= AAL_PHY_SPEED_1000) {
			NI_HV_XGE_MISC_CONFIG_t  xge_misc;
			xge_misc.wrd = CA_DEV_NI_REG_READ(device_id,NI_HV_XGE_MISC_CONFIG + XGE_MISC_STRIDE * pcs_index);
			xge_misc.bf.gige_mode = 1;
			CA_DEV_NI_REG_WRITE(device_id,xge_misc.wrd,NI_HV_XGE_MISC_CONFIG + XGE_MISC_STRIDE * pcs_index);
			ca_printf("%s: Sync PHY speed %d to MAC!\n",__func__,link_speed.bf.linkspeed);
		}

		goto __restore_datapath;
	} while(--i != 0);

	ca_printf("%s: HW Auto nego. no completed!!!\n",__func__);
	ret = CA_E_ERROR;

__restore_datapath:
	/* enable data path */
	xge_cmn_cfg.tx_rst   = 0;
	xge_cmn_cfg.rx_rst   = 0;
	aal_ni_xge_cmn_config_set(device_id,pcs_index,xge_cmn_msk,&xge_cmn_cfg);

	return ret;
}

/** __usxgmii_do_sw_an:
 * @brief: usxgmii software autoneg implement for mvl88x3310 10g PHY
 */
#define USXGMII_LINK_TIMER     (1600) //1.6ms = 1600us
#define CPU_NEED_INT_ENABLE    (1)
static ca_status_t
__usxgmii_do_sw_an(
	ca_device_id_t device_id,
	aal_phy_sxgmii_pcs_control_index_t pcs_index)
{
	ca_status_t                        ret                  = CA_E_OK;
	//NI_HV_XGE_MAC_CFG_COM_t            mac_cfg_com;
	NI_HV_SXGMII_SXGRA_SXGHWANCTL_t    sxg_hw_an_ctl;
	//NI_HV_SXGMII_SXGRA_SXGRST_t        sxg_rst;
	NI_HV_SXGMII_SXGRA_SXGMISCCTL_t    sxg_misc_ctl;
	NI_HV_SXGMII_SXGRA_LINKSPEEDCTL_t  link_speed;
	NI_HV_SXGMII_SXGRA_SXG_INTENABLE_t sxg_int_en;
	NI_HV_SXGMII_SXGRA_ANTXCTL_t       sxg_an_txctl;
	NI_HV_SXGMII_SXGRA_ANRXCTL_t       sxg_an_rxctl;
	//NI_HV_SXGMII_SXGRA_ANRXCFGWDAB_t   sxg_an_rxcfgwdab;
	//NI_HV_SXGMII_SXGRA_ANRXCFGWD_t     sxg_an_rxcfgwd;
	//NI_HV_SXGMII_SXGRA_ANRXCFGWDAB_t   sxg_an_rxcfgwdab_ack;
	//NI_HV_SXGMII_SXGRA_ANMISCCTL_t     sxg_an_miscctl;
	NI_HV_SXGMII_SXGRA_SXG_INTERRUPT_t sxg_int;
	aal_ni_xge_cmn_cfg_t               xge_cmn_cfg;
	aal_ni_xge_cmn_cfg_mask_t          xge_cmn_msk;
	ca_uint32_t                        speed                = 0;
	ca_uint32_t                        i,
					   retry                = 6;

	memset(&xge_cmn_msk,0x00,sizeof( aal_ni_xge_cmn_cfg_mask_t ));
	xge_cmn_msk.s.tx_rst = 1;
	xge_cmn_msk.s.rx_rst = 1;

	/* set up XFI to 10G first */
	aal_xfi_speed_set(device_id,pcs_index,AAL_PHY_SPEED_10000);

	ret = __xfi_link_monitor(device_id,pcs_index);
	if(ret != CA_E_OK) {
		return ret;
	}

	/* disable data path */
	xge_cmn_cfg.tx_rst   = 1;
	xge_cmn_cfg.rx_rst   = 1;
	aal_ni_xge_cmn_config_set(device_id,pcs_index,xge_cmn_msk,&xge_cmn_cfg);

	ca_printf("%s: Do SW Auto nego...\n",__func__);

	do{
		ca_uint16_t mvl_an_base_page = 0x00;

		/* Restart mv88x3310 PHY USXGMII Auto-Nego */
		ret = aal_mdio_write(device_id,0,16,4,0xF0A0,0x168);
		//ca_printf("%s: Restart and Disable mvl88x3310 USXGMII Auto-Nego Mode!!!\n", __func__);
		mdelay(100);

		if(ca_aal_debug & AAL_DBG_XFI) {
			ca_uint16_t phy_usxgmii_an_ctl = 0x00;
			ca_uint16_t mac_speed = 0x00;
			aal_mdio_read(device_id,0,16,4,0xF0A0,&phy_usxgmii_an_ctl);
			ca_printf("%s: mvl88x3310 4.F0A0 = 0x%x\n",__func__,phy_usxgmii_an_ctl);
			aal_mdio_read(device_id,0,16,4,0xF0A2,&mac_speed);
			ca_printf("%s: mvl88x3310 4.F0A2 = 0x%x\n",__func__,mac_speed);
		}

		/* Read mvl88x3310 usxgmii speed register */
		aal_mdio_read(device_id,0,16,4,0xF0A6,&mvl_an_base_page);
		//ca_printf("%s: mvl88x3310 4.F0A6 = 0x%x\n", __func__, mvl_an_base_page);

		/* Ref : Figure 37-6 of IEEE Std. 802.3 - AN_ENABLE state */
		sxg_hw_an_ctl.wrd = CA_DEV_NI_REG_READ(device_id,NI_HV_SXGMII_SXGRA_SXGHWANCTL);
		sxg_hw_an_ctl.bf.hwanenable = 0;
		sxg_hw_an_ctl.bf.hwancopyrcvdspd = 0;
		CA_DEV_NI_REG_WRITE(device_id,sxg_hw_an_ctl.wrd,NI_HV_SXGMII_SXGRA_SXGHWANCTL);
		sxg_an_txctl.wrd = CA_DEV_NI_REG_READ(device_id,NI_HV_SXGMII_SXGRA_ANTXCTL);
		sxg_an_txctl.bf.txcfgwden = 1;
		CA_DEV_NI_REG_WRITE(device_id,sxg_an_txctl.wrd,NI_HV_SXGMII_SXGRA_ANTXCTL);
		//ca_printf("%s: <AN_RESTART>: CA8271 transmits breaklink (0x9c000003).\n", __func__);

		/* Ref : Figure 37-6 of IEEE Std. 802.3 - AN_RESTART state */
		/* CA8271 transmits breaklink for linker_timer = 1.6 ms */
		ca_udelay(USXGMII_LINK_TIMER);

		sxg_an_txctl.wrd = CA_DEV_NI_REG_READ(device_id,NI_HV_SXGMII_SXGRA_ANTXCTL);
		sxg_an_txctl.bf.txcfgwden = 0;
		CA_DEV_NI_REG_WRITE(device_id,sxg_an_txctl.wrd,NI_HV_SXGMII_SXGRA_ANTXCTL);
		//ca_printf("%s: <AN_RESTART>: CA8271 stop transmits breaklink.(0x9c000003).\n", __func__);
		if(mvl_an_base_page != 0 && mvl_an_base_page != 0xffff) { /* mvl88x3310 usxgmii AN path */
			speed = (mvl_an_base_page >> 9) & 0x7;
			break;
		}
	} while(--retry != 0);

	/* Ref : Figure 37-6 of IEEE Std. 802.3 - IDLE_DETECT state */
	sxg_an_txctl.wrd = CA_DEV_NI_REG_READ(device_id,NI_HV_SXGMII_SXGRA_ANTXCTL);
	sxg_an_txctl.bf.txidlecfgwden = 1;
	sxg_an_txctl.bf.txcfgwd3en = 0;
	sxg_an_txctl.bf.txcfgwd2en = 0;
	sxg_an_txctl.bf.txcfgwden = 0;
	CA_DEV_NI_REG_WRITE(device_id,sxg_an_txctl.wrd,NI_HV_SXGMII_SXGRA_ANTXCTL);
	//ca_printf("%s: <IDLE_DETECT>: CA8271 transmits IDLEs.(0x07070707).\n", __func__);
#if CPU_NEED_INT_ENABLE
	/* Enable anidledett Interrupt */
	sxg_int_en.wrd = CA_DEV_NI_REG_READ(device_id,NI_HV_SXGMII_SXGRA_SXG_INTENABLE);
	sxg_int_en.bf.ancfgwdabdet_intE = 0;
	sxg_int_en.bf.ancfgwddet_intE = 0;
	sxg_int_en.bf.anidledet_intE = 1;
	CA_DEV_NI_REG_WRITE(device_id,sxg_int_en.wrd,NI_HV_SXGMII_SXGRA_SXG_INTENABLE);
#endif
	sxg_an_rxctl.wrd = CA_DEV_NI_REG_READ(device_id,NI_HV_SXGMII_SXGRA_ANRXCTL);
	sxg_an_rxctl.bf.rxcfgwdabdeten = 0;
	sxg_an_rxctl.bf.rxcfgwddeten = 0;
	sxg_an_rxctl.bf.rxidledeten = 1;
	CA_DEV_NI_REG_WRITE(device_id,sxg_an_rxctl.wrd,NI_HV_SXGMII_SXGRA_ANRXCTL);

	i = XFI_AUTONEG_TIMEOUT;
	do{
		sxg_int.wrd = CA_DEV_NI_REG_READ(device_id,NI_HV_SXGMII_SXGRA_SXG_INTERRUPT);
		if(!sxg_int.bf.anidledet_intI) {
			ca_udelay(10);
			continue;
		}
		CA_DEV_NI_REG_WRITE(device_id,sxg_int.wrd,NI_HV_SXGMII_SXGRA_SXG_INTERRUPT);
		ca_printf("%s: <IDLE_DETECT>: CA8271 detected 3 consecutive IDLE words.\n",__func__);

		/* Programs the link speed and negotiation complete fields */
		link_speed.wrd = CA_DEV_NI_REG_READ(device_id,NI_HV_SXGMII_SXGRA_LINKSPEEDCTL);
		link_speed.bf.linkspeed = speed;
		link_speed.bf.autoneg_complete = 0;
		CA_DEV_NI_REG_WRITE(device_id,link_speed.wrd,NI_HV_SXGMII_SXGRA_LINKSPEEDCTL);
		link_speed.bf.autoneg_complete = 1;
		CA_DEV_NI_REG_WRITE(device_id,link_speed.wrd,NI_HV_SXGMII_SXGRA_LINKSPEEDCTL);
		break;
	} while(--i != 0);

	if(i == 0) {
		ca_printf("%s: <IDLE_DETECT>: CA8271 detect Idle timeout 300 us!!!\n",__func__);
		ret = CA_E_ERROR;
	}

	sxg_an_txctl.bf.txidlecfgwden = 0;
	CA_DEV_NI_REG_WRITE(device_id,sxg_an_txctl.wrd,NI_HV_SXGMII_SXGRA_ANTXCTL);
#if CPU_NEED_INT_ENABLE
	sxg_int_en.bf.anidledet_intE = 0;
	CA_DEV_NI_REG_WRITE(device_id,sxg_int_en.wrd,NI_HV_SXGMII_SXGRA_SXG_INTENABLE);
#endif
	sxg_an_rxctl.bf.rxidledeten = 0;
	CA_DEV_NI_REG_WRITE(device_id,sxg_an_rxctl.wrd,NI_HV_SXGMII_SXGRA_ANRXCTL);

	/* read link speed */
	link_speed.wrd = CA_DEV_NI_REG_READ(device_id,NI_HV_SXGMII_SXGRA_LINKSPEEDCTL);
	ca_printf("%s: <LINK_OK>: CA8271 auto neg complete=%d, link speed=%d\n",__func__,
		link_speed.bf.autoneg_complete,link_speed.bf.linkspeed);

	/* Ref : Figure 37-6 of IEEE Std. 802.3 - LINK_OK state */
	/* recenter the USXGMII elastic buffers */
	sxg_misc_ctl.wrd = CA_DEV_NI_REG_READ(device_id,NI_HV_SXGMII_SXGRA_SXGMISCCTL);
	sxg_misc_ctl.bf.txgmfreinit = 1;
	sxg_misc_ctl.bf.txxgmfreinit = 1;
	sxg_misc_ctl.bf.rxgmfreinit = 1;
	sxg_misc_ctl.bf.rxxgmfreinit = 1;
	CA_DEV_NI_REG_WRITE(device_id,sxg_misc_ctl.wrd,NI_HV_SXGMII_SXGRA_SXGMISCCTL);
	ca_udelay(100);

	if(link_speed.bf.linkspeed <= AAL_PHY_SPEED_1000) {
		NI_HV_XGE_MISC_CONFIG_t  xge_misc;
		xge_misc.wrd = CA_DEV_NI_REG_READ(device_id,NI_HV_XGE_MISC_CONFIG + XGE_MISC_STRIDE * pcs_index);
		xge_misc.bf.gige_mode = 1;
		CA_DEV_NI_REG_WRITE(device_id,xge_misc.wrd,NI_HV_XGE_MISC_CONFIG + XGE_MISC_STRIDE * pcs_index);
		ca_printf("%s: Sync PHY speed %d to MAC!\n",__func__,link_speed.bf.linkspeed);
	}

	if(ret == CA_E_OK) {
		ca_printf("%s: Do SW Auto nego has completed!!!\n",__func__);
	} else {
		ca_printf("%s: Do SW Auto nego no completed!!!\n",__func__);
		ret = CA_E_ERROR;
	}

//__relese_datapath:
	/* enable data path */
	xge_cmn_cfg.tx_rst   = 0;
	xge_cmn_cfg.rx_rst   = 0;
	aal_ni_xge_cmn_config_set(device_id,pcs_index,xge_cmn_msk,&xge_cmn_cfg);

	return ret;
}

/**____usxgmii_do_an
 *@breif: run the H/W autoneg progress
 *@note: the progress may use about 100ms ~300ms
 */
static void __usxgmii_do_an(void* xfi_id)
{
	typedef ca_status_t (*usxgmii_an_func)(ca_device_id_t, aal_phy_sxgmii_pcs_control_index_t);
	ca_uint32_t     pcs_index;
	usxgmii_an_func run_an;
	usxgmii_an_func an_func_list[] = {
		__usxgmii_do_hw_an,
		__usxgmii_do_sw_an,
		NULL
	};

	if(!xfi_id) {
		goto ERROR_USXGMII_DO_AN;
	}

	pcs_index = *((ca_uint32_t*)xfi_id);
	run_an = an_func_list[g_xfi_drv.usxgmii_an_tp[pcs_index]];

	atomic_set(&g_xfi_drv.usxgmii_an_running[pcs_index],1);
	if(run_an) {
		run_an(0,pcs_index);
	}
	atomic_set(&g_xfi_drv.usxgmii_an_running[pcs_index],0);

ERROR_USXGMII_DO_AN:
	ca_free_trace(xfi_id);
	xfi_id = NULL;
}

/**aal_xfi_usxgmii_an_tp_get
*@breif: get an type of usxgmii
*/
ca_status_t aal_xfi_usxgmii_an_tp_get(
	ca_device_id_t device_id,
	ca_uint32_t    pcs_index,
	ca_uint32_t* an_tp)
{
	ca_status_t ret = CA_E_OK;

	CA_NULL_PTR_CHECK(an_tp);
	AAL_XFI_IDX_CHK(pcs_index);

	*an_tp = g_xfi_drv.usxgmii_an_tp[pcs_index];

//ERROR_AAL_XFI_USXGMII_AN_TP_GET:
	return ret;
}

/**aal_xfi_usxgmii_an_tp_set
*@breif: set an type of usxgmii
*/
ca_status_t aal_xfi_usxgmii_an_tp_set(
	ca_device_id_t device_id,
	ca_uint32_t    pcs_index,
	ca_uint32_t    an_tp)
{
	ca_status_t ret = CA_E_OK;

	AAL_XFI_IDX_CHK(pcs_index);

	if(an_tp >= MAX_AAL_USXGMII_AN_TP) {
		ret = CA_E_ERROR;
		goto ERROR_AAL_XFI_USXGMII_AN_TP_SET;
	}

	g_xfi_drv.usxgmii_an_tp[pcs_index] = an_tp;

ERROR_AAL_XFI_USXGMII_AN_TP_SET:
	return ret;
}

/**aal_xfi_autoneg_get
*@breif: get the H/W autoneg state
*/
ca_status_t aal_xfi_autoneg_get(
	ca_device_id_t device_id,
	ca_uint32_t pcs_index,
	ca_boolean_t* autoneg_enable)
{
	NI_HV_SXGMII_SXGRA_SXGHWANCTL_t  sxghwanctl;

	CA_NULL_PTR_CHECK(autoneg_enable);
	AAL_XFI_IDX_CHK(pcs_index);

	sxghwanctl.wrd = CA_DEV_NI_REG_READ(device_id,NI_HV_SXGMII_SXGRA_SXGHWANCTL + pcs_index * SXGMII_STRIDE);

	*autoneg_enable = sxghwanctl.bf.hwanenable;

	return CA_E_OK;
}


/**aal_xfi_autoneg_set
 *@breif: enable/disable XFI port autoneg
 *@note: the progress will start a 10ms interval timer, and timer function will run only once
 */
ca_status_t aal_xfi_autoneg_set(
	ca_device_id_t device_id,
	ca_uint32_t    pcs_index,
	ca_boolean_t   autoneg_enable)
{
	ca_status_t                     ret        = CA_E_OK;
	NI_HV_SXGMII_SXGRA_SXGHWANCTL_t sxghwanctl;
	ca_uint32_t*                    pcs_idx    = NULL;

	AAL_XFI_IDX_CHK(pcs_index);


	if(g_xfi_drv.xfi_intf_type[pcs_index] != AAL_NI_IF_MODE_USXGMII) {
		ca_printf("Warning!!! port %u isnt USXGMII and can't do AN\n",pcs_index + XFI_MAC_PORT_START);
		goto ERROR_AAL_XFI_AUTONEG_SET;
	}

	sxghwanctl.wrd = CA_DEV_NI_REG_READ(device_id,NI_HV_SXGMII_SXGRA_SXGHWANCTL + pcs_index * SXGMII_STRIDE);

	if(AAL_USXGMII_AN_DISABLE == autoneg_enable) {
		sxghwanctl.bf.hwanenable = autoneg_enable;
		CA_DEV_NI_REG_WRITE(device_id,sxghwanctl.wrd,NI_HV_SXGMII_SXGRA_SXGHWANCTL + pcs_index * SXGMII_STRIDE);
		goto ERROR_AAL_XFI_AUTONEG_SET;
	}

	if(!!atomic_read(&g_xfi_drv.usxgmii_an_running[pcs_index])) {
		ret = CA_E_BUSY;
		goto ERROR_AAL_XFI_AUTONEG_SET;
	}

	pcs_idx = ca_malloc_trace(sizeof( ca_uint32_t ),GFP_KERNEL, true);
	if(!pcs_idx) {
		ret = CA_E_RESOURCE;
		goto ERROR_AAL_XFI_AUTONEG_SET;
	}

	*pcs_idx = pcs_index;
	/* start the autneg progress */
	ca_timer_add(30,__usxgmii_do_an,(void*)pcs_idx);

ERROR_AAL_XFI_AUTONEG_SET:
	return ret;
}

/**aal_xfi_autoneg_restart
 *@breif: restart XFI port autoneg
 *@note: the progress will run with an 10ms interval timer
 */
ca_status_t aal_xfi_autoneg_restart(
	ca_device_id_t device_id,
	ca_uint32_t    pcs_index)
{
	ca_status_t  ret      = CA_E_ERROR;
	ca_uint32_t  timer_id = 0;
	ca_uint32_t* pcs_idx  = NULL;

	AAL_XFI_IDX_CHK(pcs_index);

	if(g_xfi_drv.xfi_intf_type[pcs_index] != AAL_NI_IF_MODE_USXGMII) {
		ca_printf("Warning!!! port %u isnt USXGMII and can't do AN\n",pcs_index + XFI_MAC_PORT_START);
		ret = CA_E_OK;
		goto ERROR_AAL_XFI_AUTONEG_RESTART;
	}

	if(!!atomic_read(&g_xfi_drv.usxgmii_an_running[pcs_index])) {
		ret = CA_E_OK;
		goto ERROR_AAL_XFI_AUTONEG_RESTART;
	}

	pcs_idx = ca_malloc_trace(sizeof( ca_uint32_t ),GFP_KERNEL, true);
	if(!pcs_idx) {
		ret = CA_E_RESOURCE;
		goto ERROR_AAL_XFI_AUTONEG_RESTART;
	}

	*pcs_idx = pcs_index;

	/* start the autneg progress */
	timer_id = ca_timer_add(10,__usxgmii_do_an,(void*)pcs_idx);
	if(timer_id == 0) {
		ca_printf("%s(): ca_timer_add fail for autneg restart",__func__);
		ret = CA_E_BUSY;
	}

ERROR_AAL_XFI_AUTONEG_RESTART:
	return CA_E_OK;
}


/** __xfi_scfg_load :
* @brief: XFI startup configuration loading
*/
static ca_status_t
__xfi_scfg_load(
	ca_device_id_t  device_id)
{
	ca_uint8_t         intf_type[CFG_ID_PHY_INTERFACE_LEN + 1]     = { 0 };
	ca_uint8_t         intf_phy_addr[CFG_ID_PHY_INTERFACE_LEN + 1] = { 0 };
	struct ca_soc_data soc_data;
	ca_uint32_t        xfi           = 0;
	ca_uint32_t        xe_start      = XFI_MAC_PORT_START;
	ca_uint32_t        bmp           = 0;
	ca_uint32_t        scfg_xfi_bmp  = 0;
	ca_status_t        ret           = CA_E_OK;

	memset(&soc_data,0,sizeof(soc_data));
	ca_soc_data_get(&soc_data);
	g_xfi_drv.chip_version = soc_data.chip_revision;

	ca_printf("ca-ne: load XFI ports scfg on chip (verndor-id: %#x, version : %#x (%c)...\n",
		soc_data.vendor_id,soc_data.chip_revision,soc_data.chip_revision);

	ret = ca_scfg_read(device_id,CFG_ID_XGE_PORT_BIT_MAP,
		sizeof(scfg_xfi_bmp),&scfg_xfi_bmp);
	g_xfi_drv.xfi_bmp = (ca_uint8_t)scfg_xfi_bmp;
	ret |= ca_scfg_read(device_id,CFG_ID_GE_PORT_BIT_MAP,
		sizeof(bmp),&bmp);
	if(CA_E_OK != ret) {
		g_xfi_drv.xfi_bmp = XFI_BITMAP_DEFAULT; /* default support two XFIs */
		ca_printf("ca-ne: load XFI scfg %s fail, error %d\r\n",CFG_ID_XGE_PORT_BIT_MAP,ret);
	} else {
		g_xfi_drv.xfi_bmp |= bmp;
		g_xfi_drv.xfi_bmp >>= XFI_MAC_PORT_START; /* translate to XFI bitmap */
		g_xfi_drv.xfi_bmp &= XFI_BITMAP_ALL;
		ca_printf("ca-ne: load scfg %s OK, bitmap=%#x\r\n",CFG_ID_XGE_PORT_BIT_MAP,g_xfi_drv.xfi_bmp);
	}

	ret = ca_scfg_read(device_id,CFG_ID_PHY_INTERFACE,
		CFG_ID_PHY_INTERFACE_LEN,intf_type);
	if(CA_E_OK != ret) {
		ca_printf("ca-ne: XFI scfg load %s fail, error %d\r\n",CFG_ID_PHY_INTERFACE,ret);
		FOR_ALL_XFI_DO(xfi) {
			g_xfi_drv.xfi_speed[xfi] = AAL_PHY_SPEED_10000;
		}
	} else {
		FOR_ALL_XFI_DO(xfi) {
			g_xfi_drv.xfi_intf_type[xfi] = intf_type[xe_start + xfi];
			if(intf_type[xe_start + xfi] == AAL_NI_IF_MODE_SXGMII ||
				intf_type[xe_start + xfi] == AAL_NI_IF_MODE_USXGMII) {

				g_xfi_drv.xfi_speed[xfi] = AAL_PHY_SPEED_10000;
			} else if(intf_type[xe_start + xfi] == AAL_NI_IF_MODE_XFI_XG) {

				g_xfi_drv.xfi_speed[xfi] = AAL_PHY_SPEED_10000;
			} else if(intf_type[xe_start + xfi] == AAL_NI_IF_MODE_HISGMII) {

				g_xfi_drv.xfi_speed[xfi] = AAL_PHY_SPEED_2500;
			} else if(intf_type[xe_start + xfi] == AAL_NI_IF_MODE_AUTO_XFI) {

				g_xfi_drv.xfi_speed[xfi] = AAL_PHY_SPEED_10000;
			} else if(intf_type[xe_start + xfi] == AAL_NI_IF_MODE_XFI_1G) {

				g_xfi_drv.xfi_speed[xfi] = AAL_PHY_SPEED_1000;
			} else if (intf_type[xe_start + xfi] == AAL_NI_IF_MODE_QXGMII || intf_type[xe_start + xfi] == AAL_NI_IF_MODE_QXGMII_RATE_ADAPT) {

				g_xfi_drv.xfi_speed[xfi] = AAL_PHY_SPEED_10000;
			} else {
				g_xfi_drv.xfi_speed[xfi] = AAL_PHY_SPEED_1000;
			}
		}
	}
	ret = ca_scfg_read(device_id,
		CFG_ID_PHY_BASE_ADDR,CFG_ID_PHY_INTERFACE_LEN,intf_phy_addr);

	if(CA_E_OK != ret) {
		ca_printf("ca-ne: XFI scfg load %s fail, error %d\r\n",CFG_ID_PHY_BASE_ADDR,ret);
		FOR_ALL_XFI_DO(xfi) {
			g_xfi_drv.xfi_phy_addr[xfi] = 0x10;
		}
	} else {
		FOR_ALL_XFI_DO(xfi) {
			g_xfi_drv.xfi_phy_addr[xfi] = intf_phy_addr[xe_start + xfi];
			if((0x01 << xfi) & g_xfi_drv.xfi_bmp) {
				ca_printf("ca-ne: load %s OK, XFI %d is connected to phy_addr(%d)\r\n",
					CFG_ID_PHY_BASE_ADDR,xfi,intf_phy_addr[xe_start + xfi]);
			}
		}
	}

	return CA_E_OK;
}


/** aal_xfi_init:
 *@brief: initialize XFI interface according to startup config
 *@return: CA_E_OK if successfully
 */
ca_status_t
aal_xfi_init(
	ca_device_id_t  device_id)
{
	ca_status_t                        ret = CA_E_OK;
	ca_uint32_t                        oui = 0;
	aal_phy_sxgmii_pcs_control_index_t xfi = 0;

	ret = __xfi_scfg_load(device_id);
	if(CA_E_OK != ret) {
		ca_printf("ca-ne : load XFI scfg fail (return code : %#x)",ret);
	}

	/* init XFI to 10Gbps and enable */
	FOR_ALL_XFI_DO(xfi) {
		if (!XFI_IS_VALID(xfi)) {
			continue;
		}

		ret = aal_xfi_speed_set(device_id,xfi,g_xfi_drv.xfi_speed[xfi]);
		if(CA_E_OK != ret) {
			ca_printf("ca-ne: init XFI %d fail (error code = 0x%x)\n",xfi,ret);
		} else {
			ca_printf(
				"ca-ne: init XFI %d OK, speed %u\n",
				xfi,
				g_xfi_drv.xfi_speed[xfi]);
		}
	}

	FOR_ALL_XFI_DO(xfi) {
		if (!XFI_IS_VALID(xfi)) {
			continue;
		}

		if (g_xfi_drv.xfi_intf_type[xfi] == AAL_NI_IF_MODE_USXGMII) {

			aal_eth_phy_oui_get(device_id,xfi + XFI_MAC_PORT_START,&oui);

			if(oui == PHY_OUI_MVL) {
				g_xfi_drv.usxgmii_an_tp[xfi] = AAL_USXGMII_AN_TP_SW;
			}

			aal_xfi_autoneg_set(device_id,xfi,AAL_USXGMII_AN_ENABLE);
		}
		else if (g_xfi_drv.xfi_intf_type[xfi] == AAL_NI_IF_MODE_QXGMII || g_xfi_drv.xfi_intf_type[xfi] == AAL_NI_IF_MODE_QXGMII_RATE_ADAPT) {
			__qxgmii_init();
		}
	}
	//
	// Reference xfi_bmp and turn off the unused xfi port.
	//
	FOR_ALL_XFI_DO(xfi) {
		aal_xfi_cfg_mask_t mask;
		aal_xfi_cfg_t      cfg;

		/* initialize mask and cfg */
		memset(&mask, 0, sizeof(aal_xfi_cfg_mask_t));
		memset(&cfg, 0, sizeof(aal_xfi_cfg_t));

		if(!XFI_IS_VALID(xfi)) {

			mask.s.pdown = 1;
			cfg.pdown    = 1;
		}
		//
		// Reference the xtal clock by default.
		// Only Sync-E is enabled, ckref_sef is switched to sync clock.
		//
		mask.s.ckref_sel = 1;
		cfg.ckref_sel    = 0xB;

		aal_xfi_cfg_set(device_id,xfi,mask,&cfg);
	}
//ERR_AAL_XFI_INIT:
	return CA_E_OK;
}

ca_status_t
aal_xfi_debug_set(
	CA_IN ca_device_id_t device_id,
	CA_IN ca_uint32_t   dbg_sel,
	CA_IN ca_uint32_t   opt)
{
	if(dbg_sel == 0) {
		g_xfi_tmp_prof_use = (opt ? 1: 0);
		ca_printf (
			"%s: L%u, Set g_xfi_tmp_prof_use=%u\n", __FUNCTION__, __LINE__,
			g_xfi_tmp_prof_use );
	} else if(dbg_sel == 1) {
		__xfi_rx_en_cfg (device_id, 0, opt);
	}

	return CA_E_OK;
}

ca_status_t
aal_xfi_debug_get(
	CA_IN ca_device_id_t device_id,
	CA_OUT ca_uint32_t*  dbg_sel,
	CA_OUT ca_uint32_t*  opt)
{
	return CA_E_OK;
}

#define PRBS_DELAY	100
ca_status_t aal_xfi_serdes_prbs_generate(
	ca_device_id_t device_id,
	ca_boolean_t   polarity,
	xfi_prbs_k_t   xfi_prbs_k,
	ca_uint32_t    port_id)
{
	XFI_RG46_t	rg46;
	NI_HV_SXGMII_PCS_PCSCONTROL1_t  pcscontrol1;
	NI_HV_SXGMII_PCS_PCSREG32768_t pcsreg32768;
	NI_HV_SXGMII_PCS_PCSTSTPTRNCTL_t pcststptrnctl;

	/* disable port_scan */
	//ca_eth_port_link_scan_set(device_id, port_id, 0);

	/* RG46 power down */
	rg46.wrd = 0;
	rg46.bf.REG0_Z0_RXADJ = 2;
	rg46.bf.REG0_Z0_TXADJ = 2;
	rg46.bf.S0_RSTB_EQ    = 1;
	rg46.bf.PDOWN	      = 1;
	rg46.bf.RX_DATA_EN    = 1;
	rg46.bf.RX_CLKWR_EN   = 1;
	rg46.bf.RX50_LINK     = 1;
	rg46.bf.REG0_CAL_RX   = 2;
	rg46.bf.REG0_CAL_TX   = 3;
	ca_printf("%s: rg46.wrd=0x%x\n", __func__, rg46.wrd);
	CA_NE_XFI_REG_WRITE(rg46.wrd, XFI_RG46);
	mdelay(PRBS_DELAY);

	/* RG46 POW_PCIX=1, RXIDLE_D=1, RSTB_EQ=1 */
	rg46.bf.POW_PCIX    = 1;
	rg46.bf.RXIDLE_D    = 1;
	rg46.bf.S0_RSTB_EQ  = 1;
	rg46.bf.REG0_CAL_RX = 3;
	ca_printf("%s: rg46.wrd=0x%x\n", __func__, rg46.wrd);
	CA_NE_XFI_REG_WRITE(rg46.wrd, XFI_RG46);
	mdelay(PRBS_DELAY);

	/* RG46 RX_EN/RX_DATA_EN=1, PDOWN=0 */
	rg46.bf.RX_EN      = 1;
	rg46.bf.RX_DATA_EN = 1;
	rg46.bf.PDOWN      = 0;
	ca_printf("%s: rg46.wrd=0x%x\n", __func__, rg46.wrd);
	CA_NE_XFI_REG_WRITE(rg46.wrd, XFI_RG46);
	mdelay(PRBS_DELAY);

	/* reset PCS */
	pcscontrol1.wrd = 0;
	pcscontrol1.bf.reset = 1;
	ca_printf("%s: pcscontrol1.wrd=0x%x\n", __func__, pcscontrol1.wrd);
	CA_NI_REG_WRITE(pcscontrol1.wrd, NI_HV_SXGMII_PCS_PCSCONTROL1);
        mdelay(PRBS_DELAY);

	/* enable PRBS */
	pcsreg32768.wrd = 0;
	pcsreg32768.bf.cfg_sel_ber_notify = 1;
	pcsreg32768.bf.cfg_rx_tm = 1;
	pcsreg32768.bf.cfg_tx_tm = 1;
	ca_printf("%s: pcsreg32768.wrd=0x%x\n", __func__, pcsreg32768.wrd);
	CA_NI_REG_WRITE(pcsreg32768.wrd, NI_HV_SXGMII_PCS_PCSREG32768);
	mdelay(PRBS_DELAY);

	pcststptrnctl.wrd = 0;
	switch (xfi_prbs_k) {
		case XFI_PRBS_7:
			pcststptrnctl.bf.txprbs7tstptrnen = 1;
			pcststptrnctl.bf.rxprbs7tstptrnen = 1;
			break;
		case XFI_PRBS_15:
			pcststptrnctl.bf.txprbs15tstptrnen = 1;
			pcststptrnctl.bf.rxprbs15tstptrnen = 1;
			break;
		case XFI_PRBS_23:
			pcststptrnctl.bf.txprbs23tstptrnen = 1;
			pcststptrnctl.bf.rxprbs23tstptrnen = 1;
			break;
		case XFI_PRBS_31:
			pcststptrnctl.bf.txprbs31tstptrnen = 1;
			pcststptrnctl.bf.rxprbs31tstptrnen = 1;
			break;
		default:
			if (ca_aal_debug & AAL_DBG_XFI) {
				ca_printf("%s: xfi_prbs_k=%d is out of range (0-3)!!\n", __func__, xfi_prbs_k);
			}
			return CA_E_PARAM;
	}
	pcststptrnctl.bf.txtstptrnen = 1;
	pcststptrnctl.bf.rxtstptrnen = 1;
	ca_printf("%s: xfi_prbs_k=%d, pcststptrnctl.wrd=0x%x\n", __func__, xfi_prbs_k, pcststptrnctl.wrd);
	CA_NI_REG_WRITE(pcststptrnctl.wrd, NI_HV_SXGMII_PCS_PCSTSTPTRNCTL);
	pcststptrnctl.wrd = CA_DEV_NI_REG_READ(0, NI_HV_SXGMII_PCS_PCSTSTPTRNCTL);
	ca_printf("%s: read back, pcststptrnctl.wrd=0x%x\n", __func__, pcststptrnctl.wrd);
	mdelay(PRBS_DELAY);
	return CA_E_OK;
}

ca_status_t aal_xfi_serdes_prbs_check(
		ca_device_id_t device_id,
		xfi_prbs_k_t   xfi_prbs_k,
		ca_uint32_t    port_id)
{
	XFI_RG46_t      rg46;
	NI_HV_SXGMII_PCS_PCSCONTROL1_t  pcscontrol1;
	NI_HV_SXGMII_PCS_PCSREG32768_t pcsreg32768;
	NI_HV_SXGMII_PCS_PCSTSTPTRNCTL_t pcststptrnctl;

	/* disable port_scan */
	//ca_eth_port_link_scan_set(device_id, port_id, 0);

        /* RG46 power down */
        rg46.wrd = 0;
        rg46.bf.REG0_Z0_RXADJ = 2;
        rg46.bf.REG0_Z0_TXADJ = 2;
        rg46.bf.S0_RSTB_EQ    = 1;
        rg46.bf.PDOWN         = 1;
        rg46.bf.RX_DATA_EN    = 1;
        rg46.bf.RX_CLKWR_EN   = 1;
        rg46.bf.RX50_LINK     = 1;
        rg46.bf.REG0_CAL_RX   = 1;
        rg46.bf.REG0_CAL_TX   = 3;
        ca_printf("%s: rg46.wrd=0x%x\n", __func__, rg46.wrd);
        CA_NE_XFI_REG_WRITE(rg46.wrd, XFI_RG46);
        mdelay(PRBS_DELAY);

        /* RG46 POW_PCIX=1, RXIDLE_D=1, RSTB_EQ=1 */
        rg46.bf.POW_PCIX = 1;
        rg46.bf.RXIDLE_D = 1;
        rg46.bf.S0_RSTB_EQ  = 1;
        ca_printf("%s: rg46.wrd=0x%x\n", __func__, rg46.wrd);
        CA_NE_XFI_REG_WRITE(rg46.wrd, XFI_RG46);
        mdelay(PRBS_DELAY);

        /* RG46 RX_EN/RX_DATA_EN=1, PDOWN=0 */
        rg46.bf.RX_EN = 1;
        rg46.bf.RX_DATA_EN = 1;
        rg46.bf.PDOWN = 0;
        ca_printf("%s: rg46.wrd=0x%x\n", __func__, rg46.wrd);
        CA_NE_XFI_REG_WRITE(rg46.wrd, XFI_RG46);
        mdelay(PRBS_DELAY);

        /* reset PCS */
        pcscontrol1.wrd = 0;
        pcscontrol1.bf.reset = 1;
        //pcscontrol1.bf.loopback = 1;
        ca_printf("%s: pcscontrol1.wrd=0x%x\n", __func__, pcscontrol1.wrd);
        CA_NI_REG_WRITE(pcscontrol1.wrd, NI_HV_SXGMII_PCS_PCSCONTROL1);
        mdelay(PRBS_DELAY);

        /* enable PRBS */
        pcsreg32768.wrd = 0;
        pcsreg32768.bf.cfg_sel_ber_notify = 1;
        pcsreg32768.bf.cfg_rx_tm = 1;
        //pcsreg32768.bf.cfg_tx_tm = 1;
        ca_printf("%s: pcsreg32768.wrd=0x%x\n", __func__, pcsreg32768.wrd);
        CA_NI_REG_WRITE(pcsreg32768.wrd, NI_HV_SXGMII_PCS_PCSREG32768);
        mdelay(PRBS_DELAY);

	pcststptrnctl.wrd = 0;
	switch (xfi_prbs_k) {
		case XFI_PRBS_7:
			//pcststptrnctl.bf.txprbs7tstptrnen = 1;
			pcststptrnctl.bf.rxprbs7tstptrnen = 1;
			break;
		case XFI_PRBS_15:
			//pcststptrnctl.bf.txprbs15tstptrnen = 1;
			pcststptrnctl.bf.rxprbs15tstptrnen = 1;
			break;
		case XFI_PRBS_23:
			//pcststptrnctl.bf.txprbs23tstptrnen = 1;
			pcststptrnctl.bf.rxprbs23tstptrnen = 1;
			break;
		case XFI_PRBS_31:
			//pcststptrnctl.bf.txprbs31tstptrnen = 1;
			pcststptrnctl.bf.rxprbs31tstptrnen = 1;
			break;
		default:
			if (ca_aal_debug & AAL_DBG_XFI) {
				ca_printf("%s: xfi_prbs_k=%d is out of range (0-3)!!\n", __func__, xfi_prbs_k);
			}
			return CA_E_PARAM;
	}
	//pcststptrnctl.bf.txtstptrnen = 1;
	pcststptrnctl.bf.rxtstptrnen = 1;
	ca_printf("%s: xfi_prbs_k=%d, pcststptrnctl.wrd=0x%x\n", __func__, xfi_prbs_k, pcststptrnctl.wrd);
	CA_NI_REG_WRITE(pcststptrnctl.wrd, NI_HV_SXGMII_PCS_PCSTSTPTRNCTL);
        mdelay(PRBS_DELAY);
	return CA_E_OK;
}

ca_status_t aal_xfi_serdes_prbs_counters_get(ca_uint32_t *prbs_error, ca_uint32_t port_id)
{
	NI_HV_SXGMII_PCS_PCSTSTPTRNERRCNTR_t	pcststptrnerrcntr;
	NI_HV_SXGMII_PCS_PCSREG32768_t pcsreg32768;

	pcststptrnerrcntr.wrd = CA_DEV_NI_REG_READ(0, NI_HV_SXGMII_PCS_PCSTSTPTRNERRCNTR);
	ca_printf("%s: pcststptrnerrcntr.wrd=0x%x\n", __func__, pcststptrnerrcntr.wrd);
	*prbs_error = pcststptrnerrcntr.wrd;

	/* disable PRBS */
	pcsreg32768.wrd = 0;
	pcsreg32768.bf.cfg_sel_ber_notify = 1;
	pcsreg32768.bf.cfg_rx_tm = 0;
	pcsreg32768.bf.cfg_tx_tm = 0;
	ca_printf("%s: pcsreg32768.wrd=0x%x\n", __func__, pcsreg32768.wrd);
	CA_NI_REG_WRITE(pcsreg32768.wrd, NI_HV_SXGMII_PCS_PCSREG32768);

	return CA_E_OK;
}

ca_status_t aal_xfi_linkspdctl_set(
	ca_device_id_t dev_id,
	ca_uint32_t    pcs_idx,
	aal_xfi_speed_mode_t speed)
{
	NI_HV_SXGMII_SXGRA_LINKSPEEDCTL_t  link_speed;
	ca_uint32_t sxgmii_offset = pcs_idx * SXGMII_STRIDE;

	link_speed.wrd = CA_DEV_NI_REG_READ(dev_id,NI_HV_SXGMII_SXGRA_LINKSPEEDCTL + sxgmii_offset);
	link_speed.bf.linkspeed = speed;

	link_speed.bf.autoneg_complete = 0;
	CA_DEV_NI_REG_WRITE(dev_id,link_speed.wrd,NI_HV_SXGMII_SXGRA_LINKSPEEDCTL + sxgmii_offset);
	ca_mdelay(1);

	return CA_E_OK;
}


#ifdef __KERNEL__
EXPORT_SYMBOL(aal_xfi_rx_eql_set);
EXPORT_SYMBOL(aal_xfi_rx_eql_get);
EXPORT_SYMBOL(aal_xfi_tx_amp_set);
EXPORT_SYMBOL(aal_xfi_tx_amp_get);
EXPORT_SYMBOL(aal_xfi_usxgmii_an_tp_set);
EXPORT_SYMBOL(aal_xfi_usxgmii_an_tp_get);
EXPORT_SYMBOL(aal_xfi_autoneg_set);
EXPORT_SYMBOL(aal_xfi_autoneg_get);
EXPORT_SYMBOL(aal_xfi_autoneg_restart);
EXPORT_SYMBOL(aal_xfi_speed_set);
EXPORT_SYMBOL(aal_xfi_speed_get);
EXPORT_SYMBOL(aal_xfi_status_get);
EXPORT_SYMBOL(aal_xfi_cfg_set);
EXPORT_SYMBOL(aal_xfi_cfg_get);
EXPORT_SYMBOL(aal_xfi_link_status_get);
EXPORT_SYMBOL(aal_xfi_qxgmii_link_status_get);
EXPORT_SYMBOL(aal_xfi_init);
EXPORT_SYMBOL(aal_xfi_reset);
EXPORT_SYMBOL(aal_xfi_port2xfi);
EXPORT_SYMBOL(aal_xfi_link_recov);
EXPORT_SYMBOL( aal_xfi_debug_set );
EXPORT_SYMBOL( aal_xfi_debug_get );
EXPORT_SYMBOL(aal_xfi_linkspdctl_set);

#endif /* __KERNEL__ */
