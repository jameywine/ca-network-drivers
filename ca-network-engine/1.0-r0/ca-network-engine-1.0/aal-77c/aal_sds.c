/*
 * Copyright (C) 2021 Realtek Semiconductor Corp.
 * All Rights Reserved.
 *
 * This program is the proprietary software of Realtek Semiconductor
 * Corporation and/or its licensors, and only be used, duplicated,
 * modified or distributed under the authorized license from Realtek.
 *
 * ANY USE OF THE SOFTWARE OTHER THAN AS AUTHORIZED UNDER
 * THIS LICENSE OR COPYRIGHT LAW IS PROHIBITED.
 *
 * Purpose : Definition 
 *
 * Feature : The file have include the following module and sub-modules
 *           (1) Hardware abstract layer of Serdes
 */

#include <soc/cortina/cortina-soc.h>
#include "osal_common.h"
#include "aal_common.h"
#include "aal_sds.h"
#include "aal_pon.h"
#include "ca_serdes.h"
#include "ca_event.h"
#include "eth_port.h"

#define __SDS_CSR_NUM      512

typedef struct sds_patch_s {
    ca_uint32   reg;
    ca_uint32   data;
} sds_patch_t;

#define __P5_SDS_LINK_RECOVERY_INTERVAL (1000)

static ca_uint16 p4_sds_mode, p5_sds_mode, p6_sds_mode;
static ca_uint16 p4_sds_speed, p5_sds_speed, p6_sds_speed;
static ca_uint8 p5_link_recovery_stop = 1;
static ca_uint8 p5_last_link_state;
static sds_patch_t p5_rxaui_patch_revA[] = {
    0xF4333064, 0xF15A,
    0xF433306C, 0x0010,
    0xF4333164, 0xF15A,
    0xF433316C, 0x0010,
    0xF4333014, 0x07B2,
    0xF4333014, 0x07BA,
    0xF4333004, 0xA846,
    0xF4333018, 0x000F,
    0xF4333028, 0xB650,
    0xF4333080, 0x9477,
    0xF4333044, 0x4C00,
    0xF4333114, 0x07B2,
    0xF4333114, 0x07BA,
    0xF4333104, 0xA846,
    0xF4333118, 0x000F,
    0xF4333128, 0xB650,
    0xF4333180, 0x9477,
    0xF4333184, 0x88AA,
    0xF4333188, 0x0063,
    0xF433318C, 0x0B66,
    0xF4334064, 0xF15A,
    0xF433406C, 0x0010,
    0xF4334164, 0xF15A,
    0xF433416C, 0x0010,
    0xF4334014, 0x07B2,
    0xF4334014, 0x07BA,
    0xF4334004, 0xA846,
    0xF4334018, 0x000F,
    0xF4334028, 0xB650,
    0xF4334080, 0x9477,
    0xF4334044, 0x4C00,
    0xF4334114, 0x07B2,
    0xF4334114, 0x07BA,
    0xF4334104, 0xA846,
    0xF4334118, 0x000F,
    0xF4334128, 0xB650,
    0xF4334180, 0x9477,
    0xF4334184, 0x88AA,
    0xF4334188, 0x0063,
    0xF433418C, 0x0B66
};

static sds_patch_t p5_rxaui_patch_revB[] = {
    0xF4333064, 0xF15A,
    0xF433306C, 0x0010,
    0xF4333164, 0xF15A,
    0xF433316C, 0x0010,
    0xF4333014, 0x07B2,
    0xF4333014, 0x07BA,
    0xF4333004, 0xA846,
    0xF4333018, 0x001F,
    0xF4333028, 0xF650,
    0xF4333080, 0x9477,
    0xF4333044, 0x4C00,
    0xF4333114, 0x07B2,
    0xF4333114, 0x07BA,
    0xF4333104, 0xA846,
    0xF4333118, 0x001F,
    0xF4333128, 0xF650,
    0xF4333180, 0x9477,
    0xF4333184, 0x88AA,
    0xF4333188, 0x0063,
    0xF433318C, 0x0B66,
    0xF4334064, 0xF15A,
    0xF433406C, 0x0010,
    0xF4334164, 0xF15A,
    0xF433416C, 0x0010,
    0xF4334014, 0x07B2,
    0xF4334014, 0x07BA,
    0xF4334004, 0xA846,
    0xF4334018, 0x001F,
    0xF4334028, 0xF650,
    0xF4334080, 0x9477,
    0xF4334044, 0x4C00,
    0xF4334114, 0x07B2,
    0xF4334114, 0x07BA,
    0xF4334104, 0xA846,
    0xF4334118, 0x001F,
    0xF4334128, 0xF650,
    0xF4334180, 0x9477,
    0xF4334184, 0x88AA,
    0xF4334188, 0x0063,
    0xF433418C, 0x0B66
};
unsigned int p5_rxaui_iccs[4];

#define AAL_CHIP_REVISION_A  'A'
#define AAL_CHIP_REVISION_B  'B'
static ca_uint32_t __get_chip_revision(void)
{
        struct ca_soc_data      data;

        ca_soc_data_get(&data);
        return data.chip_revision;
}

static ca_status_t __p4_sds_mode_set(
    aal_sds_mode_t mode,
    aal_sds_speed_t speed)
{
    GLOBAL_PHY_CONTROL_t glb_phy_ctrl;
    GLOBAL_DPHY_RESET_t glb_dphy_reset;
    GLOBAL_PHY_SGMII_PCS_CONTROL_t glb_sgmii_pcs_ctrl;

    switch(mode)
    {
    case AAL_SDS_MODE_NONE:
        /* SDS mode */
        glb_dphy_reset.wrd = AAL_GLB_REG_READ(GLOBAL_DPHY_RESET);
        glb_dphy_reset.bf.reset_dphy_s3_sgmii = 1;
        glb_dphy_reset.bf.reset_sgmii = 1;
        AAL_GLB_REG_WRITE(glb_dphy_reset.wrd, GLOBAL_DPHY_RESET);

        glb_phy_ctrl.wrd = AAL_GLB_REG_READ(GLOBAL_PHY_CONTROL);
        glb_phy_ctrl.bf.s2_pcie_usb3_sel = 0;
        glb_phy_ctrl.bf.s3_pcie_usb3_sgmii_sel = 0;
        AAL_GLB_REG_WRITE(glb_phy_ctrl.wrd, GLOBAL_PHY_CONTROL);
        break;
    case AAL_SDS_MODE_SGMII:
        switch(speed)
        {
        case AAL_SDS_SPEED_DEFAULT:
        case AAL_SDS_SPEED_1G:
            glb_dphy_reset.wrd = AAL_GLB_REG_READ(GLOBAL_DPHY_RESET);
            glb_dphy_reset.bf.reset_dphy_s3_sgmii = 0;
            glb_dphy_reset.bf.reset_sgmii = 0;
            AAL_GLB_REG_WRITE(glb_dphy_reset.wrd, GLOBAL_DPHY_RESET);

            glb_phy_ctrl.wrd = AAL_GLB_REG_READ(GLOBAL_PHY_CONTROL);
            glb_phy_ctrl.bf.s2_pcie_usb3_sel = 1;
            glb_phy_ctrl.bf.s3_pcie_usb3_sgmii_sel = 1;
            AAL_GLB_REG_WRITE(glb_phy_ctrl.wrd, GLOBAL_PHY_CONTROL);

            glb_sgmii_pcs_ctrl.wrd = AAL_GLB_REG_READ(GLOBAL_PHY_SGMII_PCS_CONTROL);
            glb_sgmii_pcs_ctrl.bf.sgmii_sds_mode0 = 0x2;
            glb_sgmii_pcs_ctrl.bf.sgmii_sds0_ablty = 0x14002;
            AAL_GLB_REG_WRITE(glb_sgmii_pcs_ctrl.wrd, GLOBAL_PHY_SGMII_PCS_CONTROL);
            break;
        case AAL_SDS_SPEED_100M:
            glb_dphy_reset.wrd = AAL_GLB_REG_READ(GLOBAL_DPHY_RESET);
            glb_dphy_reset.bf.reset_dphy_s3_sgmii = 0;
            glb_dphy_reset.bf.reset_sgmii = 0;
            AAL_GLB_REG_WRITE(glb_dphy_reset.wrd, GLOBAL_DPHY_RESET);

            glb_phy_ctrl.wrd = AAL_GLB_REG_READ(GLOBAL_PHY_CONTROL);
            glb_phy_ctrl.bf.s2_pcie_usb3_sel = 1;
            glb_phy_ctrl.bf.s3_pcie_usb3_sgmii_sel = 1;
            AAL_GLB_REG_WRITE(glb_phy_ctrl.wrd, GLOBAL_PHY_CONTROL);

            glb_sgmii_pcs_ctrl.wrd = AAL_GLB_REG_READ(GLOBAL_PHY_SGMII_PCS_CONTROL);
            glb_sgmii_pcs_ctrl.bf.sgmii_sds_mode0 = 0x2;
            glb_sgmii_pcs_ctrl.bf.sgmii_sds0_ablty = 0x14001;
            AAL_GLB_REG_WRITE(glb_sgmii_pcs_ctrl.wrd, GLOBAL_PHY_SGMII_PCS_CONTROL);
            break;
        case AAL_SDS_SPEED_10M:
            glb_dphy_reset.wrd = AAL_GLB_REG_READ(GLOBAL_DPHY_RESET);
            glb_dphy_reset.bf.reset_dphy_s3_sgmii = 0;
            glb_dphy_reset.bf.reset_sgmii = 0;
            AAL_GLB_REG_WRITE(glb_dphy_reset.wrd, GLOBAL_DPHY_RESET);

            glb_phy_ctrl.wrd = AAL_GLB_REG_READ(GLOBAL_PHY_CONTROL);
            glb_phy_ctrl.bf.s2_pcie_usb3_sel = 1;
            glb_phy_ctrl.bf.s3_pcie_usb3_sgmii_sel = 1;
            AAL_GLB_REG_WRITE(glb_phy_ctrl.wrd, GLOBAL_PHY_CONTROL);

            glb_sgmii_pcs_ctrl.wrd = AAL_GLB_REG_READ(GLOBAL_PHY_SGMII_PCS_CONTROL);
            glb_sgmii_pcs_ctrl.bf.sgmii_sds_mode0 = 0x2;
            glb_sgmii_pcs_ctrl.bf.sgmii_sds0_ablty = 0x14000;
            AAL_GLB_REG_WRITE(glb_sgmii_pcs_ctrl.wrd, GLOBAL_PHY_SGMII_PCS_CONTROL);
            break;
        case AAL_SDS_SPEED_2G5:
            glb_dphy_reset.wrd = AAL_GLB_REG_READ(GLOBAL_DPHY_RESET);
            glb_dphy_reset.bf.reset_dphy_s3_sgmii = 0;
            glb_dphy_reset.bf.reset_sgmii = 0;
            AAL_GLB_REG_WRITE(glb_dphy_reset.wrd, GLOBAL_DPHY_RESET);

            glb_phy_ctrl.wrd = AAL_GLB_REG_READ(GLOBAL_PHY_CONTROL);
            glb_phy_ctrl.bf.s2_pcie_usb3_sel = 1;
            glb_phy_ctrl.bf.s3_pcie_usb3_sgmii_sel = 2;
            AAL_GLB_REG_WRITE(glb_phy_ctrl.wrd, GLOBAL_PHY_CONTROL);

            glb_sgmii_pcs_ctrl.wrd = AAL_GLB_REG_READ(GLOBAL_PHY_SGMII_PCS_CONTROL);
            glb_sgmii_pcs_ctrl.bf.sgmii_sds_mode0 = 0x12;
            glb_sgmii_pcs_ctrl.bf.sgmii_sds0_ablty = 0x01001;
            glb_sgmii_pcs_ctrl.bf.sgmii_cf_spd0x = 0x5;
            glb_sgmii_pcs_ctrl.bf.sgmii_spdup_ini = 1;
            AAL_GLB_REG_WRITE(glb_sgmii_pcs_ctrl.wrd, GLOBAL_PHY_SGMII_PCS_CONTROL);
            break;
        default:
            return CA_E_PARAM;
        }
        break;
    default:
        return CA_E_PARAM;
    }

    return CA_E_OK;
}

void __p4_sds_status_get(
    aal_sds_status_t *status)
{
    ca_uint32_t status_reg;
    
    status_reg = CA_NE_SGMII_LP_REG_READ(0xf433a0f4);
    status->signal_ok = (status_reg & 0x100) ? 1 : 0;
    status->sync_ok = (status_reg & 0x001) ? 1 : 0;
    status->link_ok = (status_reg & 0x010) ? 1 : 0;

    return;
}

static void __p5_rxaui_ni_init(void)
{
	NI_HV_GLB_STATIC_CFG_t glb_static_cfg;
	NI_HV_XAUI_XAUI_MAC_CTRL_XAUI_TX_CTL_t xaui_tx_cfg;
	NI_HV_XAUI_XAUI_MAC_TXMAC_TX_CONFIG_t xaui_mactx_cfg;
	NI_HV_XAUI_XAUI_MAC_RXMAC_RX_CONFIG_t xaui_macrx_cfg;

	glb_static_cfg.wrd = CA_NI_REG_READ(NI_HV_GLB_STATIC_CFG);
	glb_static_cfg.bf.venus_p5_tx_crc32_add = 1;
	CA_NI_REG_WRITE(glb_static_cfg.wrd, NI_HV_GLB_STATIC_CFG);

	xaui_tx_cfg.wrd = CA_NI_REG_READ(NI_HV_XAUI_XAUI_MAC_CTRL_XAUI_TX_CTL);
	xaui_tx_cfg.bf.rx_pausereq_sel = 1;
	CA_NI_REG_WRITE(xaui_tx_cfg.wrd, NI_HV_XAUI_XAUI_MAC_CTRL_XAUI_TX_CTL);

	xaui_mactx_cfg.wrd = CA_NI_REG_READ(NI_HV_XAUI_XAUI_MAC_TXMAC_TX_CONFIG);
	xaui_mactx_cfg.bf.mac_en = 1;
	CA_NI_REG_WRITE(xaui_mactx_cfg.wrd, NI_HV_XAUI_XAUI_MAC_TXMAC_TX_CONFIG);

	xaui_macrx_cfg.wrd = CA_NI_REG_READ(NI_HV_XAUI_XAUI_MAC_RXMAC_RX_CONFIG);
	xaui_macrx_cfg.bf.mac_en = 1;
	CA_NI_REG_WRITE(xaui_macrx_cfg.wrd, NI_HV_XAUI_XAUI_MAC_RXMAC_RX_CONFIG);
}

static int __p5_sds_rxaui_link(void)
{
    NI_HV_XAUI_XGXS_TOP_XGXS_TX_ICC0_t xaui_tx_icc0;
    NI_HV_XAUI_XGXS_TOP_XGXS_TX_ICC1_t xaui_tx_icc1;
    NI_HV_XAUI_XGXS_TOP_XGXS_TX_ICC2_t xaui_tx_icc2;
    NI_HV_XAUI_XGXS_TOP_XGXS_TX_ICC3_t xaui_tx_icc3;
    NI_HV_XAUI_XGXS_TOP_XGXS_TX_TX_INTSTAT_t xaui_tx_inst;
    NI_HV_XAUI_XAUI_MAC_RXMAC_RX_CONFIG_t xaui_macrx_cfg;
    int ret = 0;

    /* Check if value match - do it twice */
    xaui_tx_inst.wrd = CA_NI_REG_READ(NI_HV_XAUI_XGXS_TOP_XGXS_TX_TX_INTSTAT);
    if(xaui_tx_inst.wrd != 0xdfa0)
    {
        return ret;
    }
    xaui_tx_inst.wrd = CA_NI_REG_READ(NI_HV_XAUI_XGXS_TOP_XGXS_TX_TX_INTSTAT);
    if(xaui_tx_inst.wrd != 0xdfa0)
    {
        return ret;
    }

    xaui_tx_icc0.wrd = CA_NI_REG_READ(NI_HV_XAUI_XGXS_TOP_XGXS_TX_ICC0);
    xaui_tx_icc1.wrd = CA_NI_REG_READ(NI_HV_XAUI_XGXS_TOP_XGXS_TX_ICC1);
    xaui_tx_icc2.wrd = CA_NI_REG_READ(NI_HV_XAUI_XGXS_TOP_XGXS_TX_ICC2);
    xaui_tx_icc3.wrd = CA_NI_REG_READ(NI_HV_XAUI_XGXS_TOP_XGXS_TX_ICC3);

    /* There is no link for RGMII, only support RXAUI link */

    /* Check if all counters are zero */
    if(unlikely((xaui_tx_icc0.wrd | xaui_tx_icc1.wrd | xaui_tx_icc2.wrd | xaui_tx_icc3.wrd) != 0))
    {
		p5_rxaui_iccs[0] += xaui_tx_icc0.wrd;
		p5_rxaui_iccs[1] += xaui_tx_icc1.wrd;
		p5_rxaui_iccs[2] += xaui_tx_icc2.wrd;
		p5_rxaui_iccs[3] += xaui_tx_icc3.wrd;
        return ret;
    }

    ret = 1;

    xaui_macrx_cfg.wrd = CA_NI_REG_READ(NI_HV_XAUI_XAUI_MAC_RXMAC_RX_CONFIG);
    if (xaui_macrx_cfg.bf.mac_en == 0) {
        xaui_macrx_cfg.bf.mac_en = 1;
        CA_NI_REG_WRITE(xaui_macrx_cfg.wrd, NI_HV_XAUI_XAUI_MAC_RXMAC_RX_CONFIG);
        ca_printf("%s: set mac_en %x\n",__func__,CA_NI_REG_READ(NI_HV_XAUI_XAUI_MAC_RXMAC_RX_CONFIG));
	}

    return ret;
}

static void __p5_sds_reset(void) {
    NI_HV_GLB_INTF_RST_CONFIG_t intf_rst_cfg;
    GLOBAL_DPHY_RESET_t glb_dphy_reset;

    intf_rst_cfg.wrd = 	CA_NI_REG_READ(NI_HV_GLB_INTF_RST_CONFIG);
    intf_rst_cfg.bf.port_rst_p5 = 1;
    intf_rst_cfg.bf.pcs_rst_p5 = 1;
    intf_rst_cfg.bf.mac_rst_p5 = 1;
    CA_NI_REG_WRITE(intf_rst_cfg.wrd, NI_HV_GLB_INTF_RST_CONFIG);

    glb_dphy_reset.wrd = AAL_GLB_REG_READ(GLOBAL_DPHY_RESET);
    glb_dphy_reset.bf.reset_dphy_s0_pcie = 1;
    AAL_GLB_REG_WRITE(glb_dphy_reset.wrd, GLOBAL_DPHY_RESET);

    mdelay(1);

    glb_dphy_reset.wrd = AAL_GLB_REG_READ(GLOBAL_DPHY_RESET);
    glb_dphy_reset.bf.reset_dphy_s0_pcie = 0;
    AAL_GLB_REG_WRITE(glb_dphy_reset.wrd, GLOBAL_DPHY_RESET);

    mdelay(1);

    intf_rst_cfg.wrd = 	CA_NI_REG_READ(NI_HV_GLB_INTF_RST_CONFIG);
    intf_rst_cfg.bf.port_rst_p5 = 0;
    intf_rst_cfg.bf.pcs_rst_p5 = 0;
    intf_rst_cfg.bf.mac_rst_p5 = 0;
    CA_NI_REG_WRITE(intf_rst_cfg.wrd, NI_HV_GLB_INTF_RST_CONFIG);

    mdelay(1);
}

static void 
__p5_sds_link_recovery(void)
{
	int link = __p5_sds_rxaui_link();

    if (!link) {
        __p5_sds_reset();
        __p5_rxaui_ni_init();
    }

	link = __p5_sds_rxaui_link();
	
	if (unlikely(link != p5_last_link_state)) {
		ca_event_port_link_t link_event;
		ca_status_t          ret = CA_E_OK;

		p5_last_link_state = (u8)link;

		memset(&link_event, 0, sizeof(ca_event_port_link_t));
		link_event.port_id = CA_PORT_ID(CA_PORT_TYPE_ETHERNET, CA_PORT_ID_NI5);
		link_event.status  = link ? CA_PORT_LINK_UP : CA_PORT_LINK_DOWN ;
		ret = (ca_status_t)ca_event_send(0, CA_EVENT_ETH_PORT_LINK,
			(void *)&link_event, sizeof(ca_event_port_link_t));
	}

    return;
}

static void __p5_sds_link_recovery_timer_func(void *cookie)
{
    printk("aal-sds: p5 link recovery thread create successfully.\n");

    while(!p5_link_recovery_stop) {
        ca_sleep(__P5_SDS_LINK_RECOVERY_INTERVAL);
        __p5_sds_link_recovery();
    }

    printk("aal-sds: p5 link recovery thread exit successfully.\n");
}

static ca_status_t __p5_sds_scan_start(void)
{
    ca_uint  tid = 0;
    ca_int   ret = 0;

	p5_last_link_state = 0;

    ret = ca_thread_create(&tid, "p5_sds_scan", __p5_sds_link_recovery_timer_func, NULL, 10240, 15, 0);
    if (CA_E_OK != ret) {
        printk("error: create p5_sds_scan thread fail %d.\n", ret);
        return ret;
    }

    return CA_E_OK;
}

static ca_status_t __p5_sds_mode_set(
    aal_sds_mode_t mode,
    aal_sds_speed_t speed)
{
    ca_uint16 i, patchSize;
    ca_uint32 rev;
    sds_patch_t *sdsPatch;
    NI_HV_PT_PORT_STATIC_CFG_t port_static_cfg;
    NI_HV_GLB_STATIC_CFG_t glb_static_cfg;
    GLOBAL_GPIO_MUX_3_t gpio_mux_3;
    GLOBAL_IO_DRIVE_CONTROL_t io_drv_ctrl;
    NI_HV_GLB_INTF_RST_CONFIG_t intf_rst_cfg;
    GLOBAL_DPHY_RESET_t glb_dphy_reset;
    GLOBAL_PHY_ISO_POWER_CTRL_t phy_pwr_ctrl;
    GLOBAL_PHY_CONTROL_t glb_phy_ctrl;
    GLOBAL_RXAUI_SERDES_CONTROL_t rxaui_sds_ctrl;

    rev = __get_chip_revision();

    switch(mode)
    {
    case AAL_SDS_MODE_NONE:
        /* Stop link recovery scan if any */
        p5_link_recovery_stop = 1;

        /* Restore default value */
        port_static_cfg.wrd = CA_NI_REG_READ(NI_HV_PT_PORT_STATIC_CFG + APB0_NI_HV_PT_STRIDE * 5);
        port_static_cfg.bf.int_cfg = 0x3 ;
        CA_NI_REG_WRITE(port_static_cfg.wrd, NI_HV_PT_PORT_STATIC_CFG + APB0_NI_HV_PT_STRIDE * 5);

        glb_static_cfg.wrd = CA_NI_REG_READ(NI_HV_GLB_STATIC_CFG);
        glb_static_cfg.bf.txmib_mode = 0;
        glb_static_cfg.bf.rxmib_mode = 0;
        glb_static_cfg.bf.p5_ge_sel = 0;
        CA_NI_REG_WRITE(glb_static_cfg.wrd, NI_HV_GLB_STATIC_CFG);

        gpio_mux_3.wrd = AAL_GLB_REG_READ(GLOBAL_GPIO_MUX_3);
        gpio_mux_3.bf.gpio3en &= ~((1<<7) | (1<<3));
        AAL_GLB_REG_WRITE(gpio_mux_3.wrd, GLOBAL_GPIO_MUX_3);

        io_drv_ctrl.wrd = AAL_GLB_REG_READ(GLOBAL_IO_DRIVE_CONTROL);
        io_drv_ctrl.bf.gmac_mode = 0;
        AAL_GLB_REG_WRITE(io_drv_ctrl.wrd, GLOBAL_IO_DRIVE_CONTROL);

        intf_rst_cfg.wrd = 	CA_NI_REG_READ(NI_HV_GLB_INTF_RST_CONFIG);
        intf_rst_cfg.bf.port_rst_p5 = 1;
        intf_rst_cfg.bf.pcs_rst_p5 = 1;
        intf_rst_cfg.bf.mac_rst_p5 = 1;
        CA_NI_REG_WRITE(intf_rst_cfg.wrd, NI_HV_GLB_INTF_RST_CONFIG);

        glb_dphy_reset.wrd = AAL_GLB_REG_READ(GLOBAL_DPHY_RESET);
        glb_dphy_reset.bf.reset_dphy_s0_pcie = 1;
        AAL_GLB_REG_WRITE(glb_dphy_reset.wrd, GLOBAL_DPHY_RESET);

        phy_pwr_ctrl.wrd = AAL_GLB_REG_READ(GLOBAL_PHY_ISO_POWER_CTRL);
        phy_pwr_ctrl.bf.s0_POW_PCIE2_1 = 0;
        phy_pwr_ctrl.bf.s0_POW_PCIE2_0 = 0;
        AAL_GLB_REG_WRITE(phy_pwr_ctrl.wrd, GLOBAL_PHY_ISO_POWER_CTRL);

        glb_phy_ctrl.wrd = AAL_GLB_REG_READ(GLOBAL_PHY_CONTROL);
        glb_phy_ctrl.bf.s0_rxaui_mode = 0;
        AAL_GLB_REG_WRITE(glb_phy_ctrl.wrd, GLOBAL_PHY_CONTROL);

        break;
    case AAL_SDS_MODE_RGMII:
        /* Stop link recovery scan if any */
        p5_link_recovery_stop = 1;

        switch(speed)
        {
        case AAL_SDS_SPEED_DEFAULT:
        case AAL_SDS_SPEED_1G:
            port_static_cfg.wrd = CA_NI_REG_READ(NI_HV_PT_PORT_STATIC_CFG + APB0_NI_HV_PT_STRIDE * 5);
            port_static_cfg.bf.int_cfg = 0x2 ;
            CA_NI_REG_WRITE(port_static_cfg.wrd, NI_HV_PT_PORT_STATIC_CFG + APB0_NI_HV_PT_STRIDE * 5);

            glb_static_cfg.wrd = CA_NI_REG_READ(NI_HV_GLB_STATIC_CFG);
            glb_static_cfg.bf.txmib_mode = 1;
            glb_static_cfg.bf.rxmib_mode = 1;
            glb_static_cfg.bf.p5_ge_sel = 1;
            CA_NI_REG_WRITE(glb_static_cfg.wrd, NI_HV_GLB_STATIC_CFG);

            gpio_mux_3.wrd = AAL_GLB_REG_READ(GLOBAL_GPIO_MUX_3);
            gpio_mux_3.bf.gpio3en |= ((1<<7) | (1<<3));
            AAL_GLB_REG_WRITE(gpio_mux_3.wrd, GLOBAL_GPIO_MUX_3);

            io_drv_ctrl.wrd = AAL_GLB_REG_READ(GLOBAL_IO_DRIVE_CONTROL);
            io_drv_ctrl.bf.gmac_mode = 0x3;
            AAL_GLB_REG_WRITE(io_drv_ctrl.wrd, GLOBAL_IO_DRIVE_CONTROL);
            break;
        case AAL_SDS_SPEED_100M:
            port_static_cfg.wrd = CA_NI_REG_READ(NI_HV_PT_PORT_STATIC_CFG + APB0_NI_HV_PT_STRIDE * 5);
            port_static_cfg.bf.int_cfg = 0x3 ;
            CA_NI_REG_WRITE(port_static_cfg.wrd, NI_HV_PT_PORT_STATIC_CFG + APB0_NI_HV_PT_STRIDE * 5);

            glb_static_cfg.wrd = CA_NI_REG_READ(NI_HV_GLB_STATIC_CFG);
            glb_static_cfg.bf.txmib_mode = 1;
            glb_static_cfg.bf.rxmib_mode = 1;
            glb_static_cfg.bf.p5_ge_sel = 1;
            CA_NI_REG_WRITE(glb_static_cfg.wrd, NI_HV_GLB_STATIC_CFG);

            gpio_mux_3.wrd = AAL_GLB_REG_READ(GLOBAL_GPIO_MUX_3);
            gpio_mux_3.bf.gpio3en |= ((1<<7) | (1<<3));
            AAL_GLB_REG_WRITE(gpio_mux_3.wrd, GLOBAL_GPIO_MUX_3);

            io_drv_ctrl.wrd = AAL_GLB_REG_READ(GLOBAL_IO_DRIVE_CONTROL);
            io_drv_ctrl.bf.gmac_mode = 0x3;
            AAL_GLB_REG_WRITE(io_drv_ctrl.wrd, GLOBAL_IO_DRIVE_CONTROL);
            break;
        default:
            return CA_E_PARAM;
        }
        break;
    case AAL_SDS_MODE_RXAUI:
        switch(speed)
        {
        case AAL_SDS_SPEED_DEFAULT:
        case AAL_SDS_SPEED_10G:
            intf_rst_cfg.wrd = 	CA_NI_REG_READ(NI_HV_GLB_INTF_RST_CONFIG);
            intf_rst_cfg.bf.port_rst_p5 = 1;
            intf_rst_cfg.bf.pcs_rst_p5 = 1;
            intf_rst_cfg.bf.mac_rst_p5 = 1;
            CA_NI_REG_WRITE(intf_rst_cfg.wrd, NI_HV_GLB_INTF_RST_CONFIG);

            glb_dphy_reset.wrd = AAL_GLB_REG_READ(GLOBAL_DPHY_RESET);
            glb_dphy_reset.bf.reset_dphy_s0_pcie = 1;
            AAL_GLB_REG_WRITE(glb_dphy_reset.wrd, GLOBAL_DPHY_RESET);

            phy_pwr_ctrl.wrd = AAL_GLB_REG_READ(GLOBAL_PHY_ISO_POWER_CTRL);
            phy_pwr_ctrl.bf.s0_POW_PCIE2_1 = 0;
            phy_pwr_ctrl.bf.s0_POW_PCIE2_0 = 0;
            AAL_GLB_REG_WRITE(phy_pwr_ctrl.wrd, GLOBAL_PHY_ISO_POWER_CTRL);

            glb_phy_ctrl.wrd = AAL_GLB_REG_READ(GLOBAL_PHY_CONTROL);
            glb_phy_ctrl.bf.s0_rxaui_mode = 0;
            AAL_GLB_REG_WRITE(glb_phy_ctrl.wrd, GLOBAL_PHY_CONTROL);

            /* Analog SDS patch */
            /* TBD: add load from file */
            switch(rev)
            {
            case AAL_CHIP_REVISION_A:
                sdsPatch = p5_rxaui_patch_revA;
                patchSize = sizeof(p5_rxaui_patch_revA)/sizeof(sds_patch_t);
                break;
            case AAL_CHIP_REVISION_B:
            default:
                sdsPatch = p5_rxaui_patch_revB;
                patchSize = sizeof(p5_rxaui_patch_revB)/sizeof(sds_patch_t);
                break;
            }

            for(i = 0 ; i < patchSize; i ++)
            {
                CA_NE_S0_SDS_REG_WRITE(sdsPatch->data, sdsPatch->reg);
                sdsPatch ++;
            }

            glb_phy_ctrl.wrd = AAL_GLB_REG_READ(GLOBAL_PHY_CONTROL);
            glb_phy_ctrl.bf.s0_rxaui_mode = 1;
            AAL_GLB_REG_WRITE(glb_phy_ctrl.wrd, GLOBAL_PHY_CONTROL);

            phy_pwr_ctrl.wrd = AAL_GLB_REG_READ(GLOBAL_PHY_ISO_POWER_CTRL);
            phy_pwr_ctrl.bf.s0_POW_PCIE2_1 = 1;
            phy_pwr_ctrl.bf.s0_POW_PCIE2_0 = 1;
            AAL_GLB_REG_WRITE(phy_pwr_ctrl.wrd, GLOBAL_PHY_ISO_POWER_CTRL);

            mdelay(1);

            glb_dphy_reset.wrd = AAL_GLB_REG_READ(GLOBAL_DPHY_RESET);
            glb_dphy_reset.bf.reset_dphy_s0_pcie = 0;
            AAL_GLB_REG_WRITE(glb_dphy_reset.wrd, GLOBAL_DPHY_RESET);

            mdelay(1);

            intf_rst_cfg.wrd = 	CA_NI_REG_READ(NI_HV_GLB_INTF_RST_CONFIG);
            intf_rst_cfg.bf.port_rst_p5 = 0;
            intf_rst_cfg.bf.pcs_rst_p5 = 0;
            intf_rst_cfg.bf.mac_rst_p5 = 0;
            CA_NI_REG_WRITE(intf_rst_cfg.wrd, NI_HV_GLB_INTF_RST_CONFIG);

            mdelay(1);

            rxaui_sds_ctrl.wrd = AAL_GLB_REG_READ(GLOBAL_RXAUI_SERDES_CONTROL);
            rxaui_sds_ctrl.bf.aphy_txdata_en = 3;
            AAL_GLB_REG_WRITE(rxaui_sds_ctrl.wrd, GLOBAL_RXAUI_SERDES_CONTROL);

            __p5_rxaui_ni_init();
            break;
        default:
            return CA_E_PARAM;
        }

        /* Enabe link recovery scan */
        p5_link_recovery_stop = 0;
        __p5_sds_scan_start();

        break;
    default:
        return CA_E_PARAM;
    }

    return CA_E_OK;
}

void __p5_sds_status_get(
    aal_sds_status_t *status)
{
    if (AAL_SDS_MODE_RXAUI == p5_sds_mode) {
        if (__p5_sds_rxaui_link()) {
            status->link_ok_rxaui = 1;
            return;
        }

        __p5_sds_reset();
        __p5_rxaui_ni_init();

        if (__p5_sds_rxaui_link()) {
            status->link_ok_rxaui = 1;
            return;
        }
	}
    status->link_ok_rxaui = 0;
}

/**__p6_prof_load_from_file
 * @brief: load port 6 SERDES parameters from files
 */
static ca_status_t 
__p6_prof_load_from_file(
    aal_sds_name_t sds_name,
    ca_uint32_t     pon_chip_version)
{
#ifndef CONFIG_CORTINA_BOARD_FPGA
    struct Serdes *serdes      = NULL;
    int i = 0, readback_idx = 0, delay_idx = 0;
    ca_uint32_t   *column      = NULL;
    ca_uint32_t   csr_addr     = 0;

    serdes = load_p6_serdes(sds_name, pon_chip_version);
    if ( serdes == NULL ) {
        return CA_E_NOT_FOUND;
    }

    readback_idx = serdes->column_num;
    delay_idx = serdes->column_num + 1;

    column = serdes->cells;
    //ca_printf("SerDes Param : idx=%d, row=%d, column=%d, cells=%d \n", serdes->value_index, serdes->row_num, serdes->column_num, serdes->cells);

    for(i = 0; i < serdes->row_num && i < __SDS_CSR_NUM; ++i){
#if 0
        ca_printf("SerDes Param 0x%08X: 0x%08X 0x%08X 0x%08X\n",
            column[0],
            column[serdes->value_index],
            column[readback_idx],column[delay_idx]);
#endif
        csr_addr = (column[0] & 0x0000FFFF) | (PSDS_PON_PRBS_CONTROL & 0xFFFF0000); /* make register address from file */
        CA_NE_QX_REG_WRITE(column[serdes->value_index],csr_addr); /* write register */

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

ca_status_t __p6_serdes_ind_read(rtl8277c_sds_acc_t sds_acc, ca_uint16_t *pData)
{
    QX_REG_ACCESS_t sds_access;
    QX_REG_DATAOUT_t sds_dataout;

    if(!pData)
    {
        return CA_E_PARAM;
    }

    sds_access.wrd = CA_NE_QX_REG_READ(QX_REG_ACCESS);
    sds_access.bf.sds_a = ((sds_acc.page << 5) | (sds_acc.regaddr));
    sds_access.bf.sds_we = 0;
    sds_access.bf.sds_access = 1;
    CA_NE_QX_REG_WRITE(sds_access.wrd, QX_REG_ACCESS);

    /* Wait at least 100ns */
    ca_udelay(1);
    
    sds_dataout.wrd = CA_NE_QX_REG_READ(QX_REG_DATAOUT);
    *pData = sds_dataout.bf.sds_d_out;

    return CA_E_OK;
}

int __p6_serdes_ind_write(rtl8277c_sds_acc_t sds_acc, ca_uint16_t data)
{
    QX_REG_ACCESS_t sds_access;
    QX_REG_DATAIN_t sds_datain;

    if(!data)
    {
        return CA_E_PARAM;
    }
    sds_datain.wrd = CA_NE_QX_REG_READ(QX_REG_DATAIN);
    sds_datain.bf.sds_d_in = data;
    CA_NE_QX_REG_WRITE(sds_datain.wrd, QX_REG_DATAIN);

    sds_access.wrd = CA_NE_QX_REG_READ(QX_REG_ACCESS);
    sds_access.bf.sds_a = ((sds_acc.page << 5) | (sds_acc.regaddr));
    sds_access.bf.sds_we = 1;
    sds_access.bf.sds_access = 1;
    CA_NE_QX_REG_WRITE(sds_access.wrd, QX_REG_ACCESS);

    /* Wait at least 100ns */
    ca_udelay(1);

    return CA_E_OK;
}

/* 
 * Port 6 MAC can be selected from 10G or 1G signal 
 * If the SDS speed is <= 2.5G, using 1G settings,
 * otherwise using 10G settings
 */
static void __p6_mac_1g_config(void)
{
    NI_HV_XGE_MISC_CONFIG_t xge_misc_cfg;
    NI_HV_XGE_MAC_CFG_COM_t xge_mac_cfg;
    NI_HV_XGE_MAC_CFG_TX_t xge_tx_cfg;
    NI_HV_XGE_MAC_CFG_TX_2_t xge_tx2_cfg;
    NI_HV_XGE_MAC_CFG_RX_t xge_rx_cfg;
    L2TM_L2TM_ES_CTRL_t tm_es_ctrl;
    QM_QM_ES_CTRL_t qm_es_ctrl;
    NI_HV_GLB_NITX_MISC_CFG_t nitx_misc_cfg;

    /* Stop traffic */
    tm_es_ctrl.wrd = CA_NI_REG_READ(L2TM_L2TM_ES_CTRL);
    tm_es_ctrl.bf.tx_port6_en = 0;
    CA_NI_REG_WRITE(tm_es_ctrl.wrd, L2TM_L2TM_ES_CTRL);
    qm_es_ctrl.wrd = CA_NI_REG_READ(QM_QM_ES_CTRL);
    qm_es_ctrl.bf.ni_en &= ~(1<<6);
    CA_NI_REG_WRITE(qm_es_ctrl.wrd, QM_QM_ES_CTRL);

    /* Drain out packets */
    nitx_misc_cfg.wrd = CA_NI_REG_READ(NI_HV_GLB_NITX_MISC_CFG);
    nitx_misc_cfg.bf.xge6_tx_drain = 1;
    CA_NI_REG_WRITE(nitx_misc_cfg.wrd, NI_HV_GLB_NITX_MISC_CFG);

    ca_mdelay(10);

    /* interface select to 1G */
    xge_misc_cfg.wrd = CA_NI_REG_READ(NI_HV_XGE_MISC_CONFIG);
    xge_misc_cfg.bf.gige_mode = 1;
    xge_misc_cfg.bf.inf_sel = 0x0;
    CA_NI_REG_WRITE(xge_misc_cfg.wrd, NI_HV_XGE_MISC_CONFIG);
    xge_misc_cfg.bf.gige_mode = 1;
    xge_misc_cfg.bf.inf_sel = 0x1;
    CA_NI_REG_WRITE(xge_misc_cfg.wrd, NI_HV_XGE_MISC_CONFIG);
    /* Tx IPG */
    xge_tx_cfg.wrd = CA_NI_REG_READ(NI_HV_XGE_MAC_CFG_TX);
    xge_tx_cfg.bf.IFG_mode_tx = 0x1;
    CA_NI_REG_WRITE(xge_tx_cfg.wrd, NI_HV_XGE_MAC_CFG_TX);
    /* Read thr */
    xge_tx2_cfg.wrd = CA_NI_REG_READ(NI_HV_XGE_MAC_CFG_TX_2);
    xge_tx2_cfg.bf.fifo1_read_thr = 0xa;
    xge_tx2_cfg.bf.fifo1_thr_afull = 0xa;
    CA_NI_REG_WRITE(xge_tx2_cfg.wrd, NI_HV_XGE_MAC_CFG_TX_2);
    #if 0
    /* Rx */
    xge_rx_cfg.wrd = CA_NI_REG_READ(NI_HV_XGE_MAC_CFG_RX);
    xge_rx_cfg.wrd = 0xbc1;
    CA_NI_REG_WRITE(xge_rx_cfg.wrd, NI_HV_XGE_MAC_CFG_RX);
    #endif
    /* Set MAC Tx/Rx resets */
    xge_mac_cfg.wrd = CA_NI_REG_READ(NI_HV_XGE_MAC_CFG_COM);
    xge_mac_cfg.bf.tx_rst = 0x1;
    xge_mac_cfg.bf.rx_rst = 0x1;
    xge_mac_cfg.bf.cntr_rst = 0x0;
    xge_mac_cfg.bf.stats_err_order = 0x0;
    CA_NI_REG_WRITE(xge_mac_cfg.wrd, NI_HV_XGE_MAC_CFG_COM);
    ca_udelay(1);
    /* Release MAC resets */
    xge_mac_cfg.wrd = CA_NI_REG_READ(NI_HV_XGE_MAC_CFG_COM);
    xge_mac_cfg.bf.tx_rst = 0x0;
    xge_mac_cfg.bf.rx_rst = 0x0;
    xge_mac_cfg.bf.cntr_rst = 0x0;
    xge_mac_cfg.bf.stats_err_order = 0x0;
    CA_NI_REG_WRITE(xge_mac_cfg.wrd, NI_HV_XGE_MAC_CFG_COM);

    /* Stop drain out */
    nitx_misc_cfg.wrd = CA_NI_REG_READ(NI_HV_GLB_NITX_MISC_CFG);
    nitx_misc_cfg.bf.xge6_tx_drain = 0;
    CA_NI_REG_WRITE(nitx_misc_cfg.wrd, NI_HV_GLB_NITX_MISC_CFG);

    /* Resume traffic */
    tm_es_ctrl.wrd = CA_NI_REG_READ(L2TM_L2TM_ES_CTRL);
    tm_es_ctrl.bf.tx_port6_en = 1;
    CA_NI_REG_WRITE(tm_es_ctrl.wrd, L2TM_L2TM_ES_CTRL);
    qm_es_ctrl.wrd = CA_NI_REG_READ(QM_QM_ES_CTRL);
    qm_es_ctrl.bf.ni_en |= (1<<6);
    CA_NI_REG_WRITE(qm_es_ctrl.wrd, QM_QM_ES_CTRL);

    return ;
}

static void __p6_mac_10g_config(void)
{
    NI_HV_XGE_MISC_CONFIG_t xge_misc_cfg;
    NI_HV_XGE_MAC_CFG_COM_t xge_mac_cfg;
    NI_HV_XGE_MAC_CFG_TX_t xge_tx_cfg;
    NI_HV_XGE_MAC_CFG_TX_2_t xge_tx2_cfg;
    NI_HV_XGE_MAC_CFG_RX_t xge_rx_cfg;
    L2TM_L2TM_ES_CTRL_t tm_es_ctrl;
    QM_QM_ES_CTRL_t qm_es_ctrl;
    NI_HV_GLB_NITX_MISC_CFG_t nitx_misc_cfg;

    /* Stop traffic */
    tm_es_ctrl.wrd = CA_NI_REG_READ(L2TM_L2TM_ES_CTRL);
    tm_es_ctrl.bf.tx_port6_en = 0;
    CA_NI_REG_WRITE(tm_es_ctrl.wrd, L2TM_L2TM_ES_CTRL);
    qm_es_ctrl.wrd = CA_NI_REG_READ(QM_QM_ES_CTRL);
    qm_es_ctrl.bf.ni_en &= ~(1<<6);
    CA_NI_REG_WRITE(qm_es_ctrl.wrd, QM_QM_ES_CTRL);

    /* Drain out packets */
    nitx_misc_cfg.wrd = CA_NI_REG_READ(NI_HV_GLB_NITX_MISC_CFG);
    nitx_misc_cfg.bf.xge6_tx_drain = 1;
    CA_NI_REG_WRITE(nitx_misc_cfg.wrd, NI_HV_GLB_NITX_MISC_CFG);

    ca_mdelay(10);

    /* interface select to 10G */
    xge_misc_cfg.wrd = CA_NI_REG_READ(NI_HV_XGE_MISC_CONFIG);
    xge_misc_cfg.bf.gige_mode = 0;
    xge_misc_cfg.bf.inf_sel = 0x0;
    CA_NI_REG_WRITE(xge_misc_cfg.wrd, NI_HV_XGE_MISC_CONFIG);
    xge_misc_cfg.bf.gige_mode = 0;
    xge_misc_cfg.bf.inf_sel = 0x2;
    CA_NI_REG_WRITE(xge_misc_cfg.wrd, NI_HV_XGE_MISC_CONFIG);
    /* Tx IPG */
    xge_tx_cfg.wrd = CA_NI_REG_READ(NI_HV_XGE_MAC_CFG_TX);
    xge_tx_cfg.bf.IFG_mode_tx = 0x1;
    CA_NI_REG_WRITE(xge_tx_cfg.wrd, NI_HV_XGE_MAC_CFG_TX);
    /* Read thr */
    xge_tx2_cfg.wrd = CA_NI_REG_READ(NI_HV_XGE_MAC_CFG_TX_2);
    xge_tx2_cfg.bf.fifo1_read_thr = 0xc;
    xge_tx2_cfg.bf.fifo1_thr_afull = 0xe;
    CA_NI_REG_WRITE(xge_tx2_cfg.wrd, NI_HV_XGE_MAC_CFG_TX_2);
    #if 0
    /* Rx */
    xge_rx_cfg.wrd = CA_NI_REG_READ(NI_HV_XGE_MAC_CFG_RX);
    xge_rx_cfg.wrd = 0xbc1;
    CA_NI_REG_WRITE(xge_rx_cfg.wrd, NI_HV_XGE_MAC_CFG_RX);
    #endif
    /* Set MAC Tx/Rx resets */
    xge_mac_cfg.wrd = CA_NI_REG_READ(NI_HV_XGE_MAC_CFG_COM);
    xge_mac_cfg.bf.tx_rst = 0x1;
    xge_mac_cfg.bf.rx_rst = 0x1;
    xge_mac_cfg.bf.cntr_rst = 0x0;
    xge_mac_cfg.bf.stats_err_order = 0x0;
    CA_NI_REG_WRITE(xge_mac_cfg.wrd, NI_HV_XGE_MAC_CFG_COM);
    ca_udelay(1);
    /* Release MAC resets */
    xge_mac_cfg.wrd = CA_NI_REG_READ(NI_HV_XGE_MAC_CFG_COM);
    xge_mac_cfg.bf.tx_rst = 0x0;
    xge_mac_cfg.bf.rx_rst = 0x0;
    xge_mac_cfg.bf.cntr_rst = 0x0;
    xge_mac_cfg.bf.stats_err_order = 0x0;
    CA_NI_REG_WRITE(xge_mac_cfg.wrd, NI_HV_XGE_MAC_CFG_COM);

    /* Stop drain out */
    nitx_misc_cfg.wrd = CA_NI_REG_READ(NI_HV_GLB_NITX_MISC_CFG);
    nitx_misc_cfg.bf.xge6_tx_drain = 0;
    CA_NI_REG_WRITE(nitx_misc_cfg.wrd, NI_HV_GLB_NITX_MISC_CFG);

    /* Resume traffic */
    tm_es_ctrl.wrd = CA_NI_REG_READ(L2TM_L2TM_ES_CTRL);
    tm_es_ctrl.bf.tx_port6_en = 1;
    CA_NI_REG_WRITE(tm_es_ctrl.wrd, L2TM_L2TM_ES_CTRL);
    qm_es_ctrl.wrd = CA_NI_REG_READ(QM_QM_ES_CTRL);
    qm_es_ctrl.bf.ni_en |= (1<<6);
    CA_NI_REG_WRITE(qm_es_ctrl.wrd, QM_QM_ES_CTRL);

    return;
}

static ca_status_t __p6_sds_mode_set(
    aal_sds_mode_t mode,
    aal_sds_speed_t speed)
{
    ca_status_t ret;
    ca_uint16_t data;
    ca_uint32_t rev;
    GLOBAL_BLOCK_RESET_t gb_reset;
    QX_MODE_t qx_mode;
    QX_CH0_ABILITY_t qx_ability0;
    QX_CH0_ABILITY_t qx_ability1;
    QX_CH0_ABILITY_t qx_ability2;
    QX_CH0_ABILITY_t qx_ability3;
    QX_MISC_CNTL_1_t  qx_misc;
    QX_RESET_t qx_reset;
    rtl8277c_sds_acc_t sds_acc;

    rev =__get_chip_revision();

    switch(mode)
    {
    case AAL_SDS_MODE_NONE:
        /* SDS mode */
        qx_mode.wrd = CA_NE_QX_REG_READ(QX_MODE);
        qx_mode.bf.sds_mode_s0 = 0x1f;
        CA_NE_QX_REG_WRITE(qx_mode.wrd, QX_MODE);
        break;
    case AAL_SDS_MODE_SGMII:
        switch(speed)
        {
        case AAL_SDS_SPEED_DEFAULT:
        case AAL_SDS_SPEED_1G:
            /* Release reset */
            gb_reset.wrd = CA_REG_READ(AAL_GLB_REG_ADDR(GLOBAL_BLOCK_RESET));
            gb_reset.bf.reset_qxgmii = 0;
            CA_REG_WRITE(gb_reset.wrd, AAL_GLB_REG_ADDR(GLOBAL_BLOCK_RESET));

            /* Digital SDS related configuration */
            /* SDS mode */
            qx_mode.wrd = CA_NE_QX_REG_READ(QX_MODE);
            qx_mode.bf.sds_mode_s0 = 0x2;
            CA_NE_QX_REG_WRITE(qx_mode.wrd, QX_MODE);
            /* SDS ability */
            qx_ability0.wrd = CA_NE_QX_REG_READ(QX_CH0_ABILITY);
            qx_ability0.bf.sds01_sds0_ablty = 0x4cf6;
            CA_NE_QX_REG_WRITE(qx_ability0.wrd, QX_CH0_ABILITY);
            qx_ability1.wrd = CA_NE_QX_REG_READ(QX_CH1_ABILITY);
            qx_ability1.bf.sds01_sds0_ablty = 0x4cf6;
            CA_NE_QX_REG_WRITE(qx_ability1.wrd, QX_CH1_ABILITY);
            qx_ability2.wrd = CA_NE_QX_REG_READ(QX_CH2_ABILITY);
            qx_ability2.bf.sds01_sds0_ablty = 0x4cf6;
            CA_NE_QX_REG_WRITE(qx_ability2.wrd, QX_CH2_ABILITY);
            qx_ability3.wrd = CA_NE_QX_REG_READ(QX_CH3_ABILITY);
            qx_ability3.bf.sds01_sds0_ablty = 0x4cf6;
            CA_NE_QX_REG_WRITE(qx_ability3.wrd, QX_CH3_ABILITY);

            /* Anlog SDS configurations */
            sds_acc.page = 0x20;
            sds_acc.regaddr = 5;
            if((ret = __p6_serdes_ind_read(sds_acc, &data)) != CA_E_OK)
            {
                return CA_E_PARAM;
            }
            data = 0x9f;
            if((ret = __p6_serdes_ind_write(sds_acc, data)) != CA_E_OK)
            {
                return CA_E_PARAM;
            }

            /* Load serdes patch from file if any */
            /* TBD: chip revsion */
            ret = __p6_prof_load_from_file(AAL_SDS_NAME_SGMII_1G, rev);
            if(ret)
            {
                ca_printf("ca-sds: load p6 SerDes configuration from SerDes file failed ret %d\r\n", ret);
            }
            else
            {
                ca_printf("ca-sds: load p6 SerDes configuration from SerDes file OK\r\n");
            }

            /* Release datapath reset */
            qx_reset.wrd = CA_NE_QX_REG_READ(QX_RESET);
            qx_reset.bf.dp_reset = 0;
            CA_NE_QX_REG_WRITE(qx_reset.wrd, QX_RESET);

            /* NI related configuration */
            __p6_mac_1g_config();
            break;
        case AAL_SDS_SPEED_100M:
            /* Release reset */
            gb_reset.wrd = CA_REG_READ(AAL_GLB_REG_ADDR(GLOBAL_BLOCK_RESET));
            gb_reset.bf.reset_qxgmii = 0;
            CA_REG_WRITE(gb_reset.wrd, AAL_GLB_REG_ADDR(GLOBAL_BLOCK_RESET));

            /* Digital SDS related configuration */
            /* SDS mode */
            qx_mode.wrd = CA_NE_QX_REG_READ(QX_MODE);
            qx_mode.bf.sds_mode_s0 = 0x2;
            CA_NE_QX_REG_WRITE(qx_mode.wrd, QX_MODE);
            /* SDS ability */
            qx_ability0.wrd = CA_NE_QX_REG_READ(QX_CH0_ABILITY);
            qx_ability0.bf.sds01_sds0_ablty = 0x4cf5;
            CA_NE_QX_REG_WRITE(qx_ability0.wrd, QX_CH0_ABILITY);
            qx_ability1.wrd = CA_NE_QX_REG_READ(QX_CH1_ABILITY);
            qx_ability1.bf.sds01_sds0_ablty = 0x4cf5;
            CA_NE_QX_REG_WRITE(qx_ability1.wrd, QX_CH1_ABILITY);
            qx_ability2.wrd = CA_NE_QX_REG_READ(QX_CH2_ABILITY);
            qx_ability2.bf.sds01_sds0_ablty = 0x4cf5;
            CA_NE_QX_REG_WRITE(qx_ability2.wrd, QX_CH2_ABILITY);
            qx_ability3.wrd = CA_NE_QX_REG_READ(QX_CH3_ABILITY);
            qx_ability3.bf.sds01_sds0_ablty = 0x4cf5;
            CA_NE_QX_REG_WRITE(qx_ability3.wrd, QX_CH3_ABILITY);

            /* Anlog SDS configurations */
            sds_acc.page = 0x20;
            sds_acc.regaddr = 5;
            if((ret = __p6_serdes_ind_read(sds_acc, &data)) != CA_E_OK)
            {
                return CA_E_PARAM;
            }
            data = 0x9f;
            if((ret = __p6_serdes_ind_write(sds_acc, data)) != CA_E_OK)
            {
                return CA_E_PARAM;
            }

            /* Load serdes patch from file if any */
            /* TBD: chip revsion */
            ret = __p6_prof_load_from_file(AAL_SDS_NAME_SGMII_1G, rev);
            if(ret)
            {
                ca_printf("ca-sds: load p6 SerDes configuration from SerDes file failed ret %d\r\n", ret);
            }
            else
            {
                ca_printf("ca-sds: load p6 SerDes configuration from SerDes file OK\r\n");
            }

            /* Release datapath reset */
            qx_reset.wrd = CA_NE_QX_REG_READ(QX_RESET);
            qx_reset.bf.dp_reset = 0;
            CA_NE_QX_REG_WRITE(qx_reset.wrd, QX_RESET);

            /* NI related configuration */
            __p6_mac_1g_config();
            break;
        case AAL_SDS_SPEED_10M:
            /* Release reset */
            gb_reset.wrd = CA_REG_READ(AAL_GLB_REG_ADDR(GLOBAL_BLOCK_RESET));
            gb_reset.bf.reset_qxgmii = 0;
            CA_REG_WRITE(gb_reset.wrd, AAL_GLB_REG_ADDR(GLOBAL_BLOCK_RESET));

            /* Digital SDS related configuration */
            /* SDS mode */
            qx_mode.wrd = CA_NE_QX_REG_READ(QX_MODE);
            qx_mode.bf.sds_mode_s0 = 0x2;
            CA_NE_QX_REG_WRITE(qx_mode.wrd, QX_MODE);
            /* SDS ability */
            qx_ability0.wrd = CA_NE_QX_REG_READ(QX_CH0_ABILITY);
            qx_ability0.bf.sds01_sds0_ablty = 0x4cf4;
            CA_NE_QX_REG_WRITE(qx_ability0.wrd, QX_CH0_ABILITY);
            qx_ability1.wrd = CA_NE_QX_REG_READ(QX_CH1_ABILITY);
            qx_ability1.bf.sds01_sds0_ablty = 0x4cf4;
            CA_NE_QX_REG_WRITE(qx_ability1.wrd, QX_CH1_ABILITY);
            qx_ability2.wrd = CA_NE_QX_REG_READ(QX_CH2_ABILITY);
            qx_ability2.bf.sds01_sds0_ablty = 0x4cf4;
            CA_NE_QX_REG_WRITE(qx_ability2.wrd, QX_CH2_ABILITY);
            qx_ability3.wrd = CA_NE_QX_REG_READ(QX_CH3_ABILITY);
            qx_ability3.bf.sds01_sds0_ablty = 0x4cf4;
            CA_NE_QX_REG_WRITE(qx_ability3.wrd, QX_CH3_ABILITY);

            /* Anlog SDS configurations */
            sds_acc.page = 0x20;
            sds_acc.regaddr = 5;
            if((ret = __p6_serdes_ind_read(sds_acc, &data)) != CA_E_OK)
            {
                return CA_E_PARAM;
            }
            data = 0x9f;
            if((ret = __p6_serdes_ind_write(sds_acc, data)) != CA_E_OK)
            {
                return CA_E_PARAM;
            }

            /* Load serdes patch from file if any */
            /* TBD: chip revsion */
            ret = __p6_prof_load_from_file(AAL_SDS_NAME_SGMII_1G, rev);
            if(ret)
            {
                ca_printf("ca-sds: load p6 SerDes configuration from SerDes file failed ret %d\r\n", ret);
            }
            else
            {
                ca_printf("ca-sds: load p6 SerDes configuration from SerDes file OK\r\n");
            }

            /* Release datapath reset */
            qx_reset.wrd = CA_NE_QX_REG_READ(QX_RESET);
            qx_reset.bf.dp_reset = 0;
            CA_NE_QX_REG_WRITE(qx_reset.wrd, QX_RESET);

            /* NI related configuration */
            __p6_mac_1g_config();
            break;
        case AAL_SDS_SPEED_2G5:
            /* Release reset */
            gb_reset.wrd = CA_REG_READ(AAL_GLB_REG_ADDR(GLOBAL_BLOCK_RESET));
            gb_reset.bf.reset_qxgmii = 0;
            CA_REG_WRITE(gb_reset.wrd, AAL_GLB_REG_ADDR(GLOBAL_BLOCK_RESET));

            /* Digital SDS related configuration */
            /* SDS mode */
            qx_mode.wrd = CA_NE_QX_REG_READ(QX_MODE);
            qx_mode.bf.sds_mode_s0 = 0x12;
            CA_NE_QX_REG_WRITE(qx_mode.wrd, QX_MODE);
            /* SDS ability */
            qx_ability0.wrd = CA_NE_QX_REG_READ(QX_CH0_ABILITY);
            qx_ability0.bf.sds01_sds0_ablty = 0x5cf5;
            CA_NE_QX_REG_WRITE(qx_ability0.wrd, QX_CH0_ABILITY);
            qx_ability1.wrd = CA_NE_QX_REG_READ(QX_CH1_ABILITY);
            qx_ability1.bf.sds01_sds0_ablty = 0x5cf5;
            CA_NE_QX_REG_WRITE(qx_ability1.wrd, QX_CH1_ABILITY);
            qx_ability2.wrd = CA_NE_QX_REG_READ(QX_CH2_ABILITY);
            qx_ability2.bf.sds01_sds0_ablty = 0x5cf5;
            CA_NE_QX_REG_WRITE(qx_ability2.wrd, QX_CH2_ABILITY);
            qx_ability3.wrd = CA_NE_QX_REG_READ(QX_CH3_ABILITY);
            qx_ability3.bf.sds01_sds0_ablty = 0x5cf5;
            CA_NE_QX_REG_WRITE(qx_ability3.wrd, QX_CH3_ABILITY);

            /* Anlog SDS configurations */
            sds_acc.page = 0x20;
            sds_acc.regaddr = 5;
            if((ret = __p6_serdes_ind_read(sds_acc, &data)) != CA_E_OK)
            {
                return CA_E_PARAM;
            }
            data = 0x9f;
            if((ret = __p6_serdes_ind_write(sds_acc, data)) != CA_E_OK)
            {
                return CA_E_PARAM;
            }

            /* Load serdes patch from file if any */
            /* TBD: chip revsion */
            ret = __p6_prof_load_from_file(AAL_SDS_NAME_SGMII_2G5, rev);
            if(ret)
            {
                ca_printf("ca-sds: load p6 SerDes configuration from SerDes file failed ret %d\r\n", ret);
            }
            else
            {
                ca_printf("ca-sds: load p6 SerDes configuration from SerDes file OK\r\n");
            }

            /* Release datapath reset */
            qx_reset.wrd = CA_NE_QX_REG_READ(QX_RESET);
            qx_reset.bf.dp_reset = 0;
            CA_NE_QX_REG_WRITE(qx_reset.wrd, QX_RESET);

            /* NI related configuration */
            __p6_mac_1g_config();
            break;
        default:
            return CA_E_PARAM;
        }
        break;
    case AAL_SDS_MODE_FIBER:
        switch(speed)
        {
        case AAL_SDS_SPEED_100M:
            /* Release reset */
            gb_reset.wrd = CA_REG_READ(AAL_GLB_REG_ADDR(GLOBAL_BLOCK_RESET));
            gb_reset.bf.reset_qxgmii = 0;
            CA_REG_WRITE(gb_reset.wrd, AAL_GLB_REG_ADDR(GLOBAL_BLOCK_RESET));

            /* Digital SDS related configuration */
            /* SDS mode */
            qx_mode.wrd = CA_NE_QX_REG_READ(QX_MODE);
            qx_mode.bf.sds_mode_s0 = 0x5;
            CA_NE_QX_REG_WRITE(qx_mode.wrd, QX_MODE);
            /* SDS ability */
            qx_ability0.wrd = CA_NE_QX_REG_READ(QX_CH0_ABILITY);
            qx_ability0.bf.sds01_sds0_ablty = 0x4cf5;
            CA_NE_QX_REG_WRITE(qx_ability0.wrd, QX_CH0_ABILITY);
            qx_ability1.wrd = CA_NE_QX_REG_READ(QX_CH1_ABILITY);
            qx_ability1.bf.sds01_sds0_ablty = 0x4cf5;
            CA_NE_QX_REG_WRITE(qx_ability1.wrd, QX_CH1_ABILITY);
            qx_ability2.wrd = CA_NE_QX_REG_READ(QX_CH2_ABILITY);
            qx_ability2.bf.sds01_sds0_ablty = 0x4cf5;
            CA_NE_QX_REG_WRITE(qx_ability2.wrd, QX_CH2_ABILITY);
            qx_ability3.wrd = CA_NE_QX_REG_READ(QX_CH3_ABILITY);
            qx_ability3.bf.sds01_sds0_ablty = 0x4cf5;
            CA_NE_QX_REG_WRITE(qx_ability3.wrd, QX_CH3_ABILITY);

            /* Anlog SDS configurations */
            sds_acc.page = 0x20;
            sds_acc.regaddr = 5;
            if((ret = __p6_serdes_ind_read(sds_acc, &data)) != CA_E_OK)
            {
                return CA_E_PARAM;
            }
            data = 0x9f;
            if((ret = __p6_serdes_ind_write(sds_acc, data)) != CA_E_OK)
            {
                return CA_E_PARAM;
            }

            /* Load serdes patch from file if any */
            /* TBD: chip revsion */
            ret = __p6_prof_load_from_file(AAL_SDS_NAME_FIBER_100M, rev);
            if(ret)
            {
                ca_printf("ca-sds: load p6 SerDes configuration from SerDes file failed ret %d\r\n", ret);
            }
            else
            {
                ca_printf("ca-sds: load p6 SerDes configuration from SerDes file OK\r\n");
            }

            /* Release datapath reset */
            qx_reset.wrd = CA_NE_QX_REG_READ(QX_RESET);
            qx_reset.bf.dp_reset = 0;
            CA_NE_QX_REG_WRITE(qx_reset.wrd, QX_RESET);

            /* NI related configuration */
            __p6_mac_1g_config();
            break;
        case AAL_SDS_SPEED_DEFAULT:
        case AAL_SDS_SPEED_1G:
            /* Release reset */
            gb_reset.wrd = CA_REG_READ(AAL_GLB_REG_ADDR(GLOBAL_BLOCK_RESET));
            gb_reset.bf.reset_qxgmii = 0;
            CA_REG_WRITE(gb_reset.wrd, AAL_GLB_REG_ADDR(GLOBAL_BLOCK_RESET));

            /* Digital SDS related configuration */
            /* SDS mode */
            qx_mode.wrd = CA_NE_QX_REG_READ(QX_MODE);
            qx_mode.bf.sds_mode_s0 = 0x4;
            CA_NE_QX_REG_WRITE(qx_mode.wrd, QX_MODE);
            /* SDS ability */
            qx_ability0.wrd = CA_NE_QX_REG_READ(QX_CH0_ABILITY);
            qx_ability0.bf.sds01_sds0_ablty = 0x4cf6;
            CA_NE_QX_REG_WRITE(qx_ability0.wrd, QX_CH0_ABILITY);
            qx_ability1.wrd = CA_NE_QX_REG_READ(QX_CH1_ABILITY);
            qx_ability1.bf.sds01_sds0_ablty = 0x4cf6;
            CA_NE_QX_REG_WRITE(qx_ability1.wrd, QX_CH1_ABILITY);
            qx_ability2.wrd = CA_NE_QX_REG_READ(QX_CH2_ABILITY);
            qx_ability2.bf.sds01_sds0_ablty = 0x4cf6;
            CA_NE_QX_REG_WRITE(qx_ability2.wrd, QX_CH2_ABILITY);
            qx_ability3.wrd = CA_NE_QX_REG_READ(QX_CH3_ABILITY);
            qx_ability3.bf.sds01_sds0_ablty = 0x4cf6;
            CA_NE_QX_REG_WRITE(qx_ability3.wrd, QX_CH3_ABILITY);

            /* Anlog SDS configurations */
            sds_acc.page = 0x20;
            sds_acc.regaddr = 5;
            if((ret = __p6_serdes_ind_read(sds_acc, &data)) != CA_E_OK)
            {
                return CA_E_PARAM;
            }
            data = 0x9f;
            if((ret = __p6_serdes_ind_write(sds_acc, data)) != CA_E_OK)
            {
                return CA_E_PARAM;
            }

            /* Load serdes patch from file if any */
            /* TBD: chip revsion */
            ret = __p6_prof_load_from_file(AAL_SDS_NAME_FIBER_1G, rev);
            if(ret)
            {
                ca_printf("ca-sds: load p6 SerDes configuration from SerDes file failed ret %d\r\n", ret);
            }
            else
            {
                ca_printf("ca-sds: load p6 SerDes configuration from SerDes file OK\r\n");
            }

            /* Release datapath reset */
            qx_reset.wrd = CA_NE_QX_REG_READ(QX_RESET);
            qx_reset.bf.dp_reset = 0;
            CA_NE_QX_REG_WRITE(qx_reset.wrd, QX_RESET);

            /* NI related configuration */
            __p6_mac_1g_config();
            break;
        default:
            return CA_E_PARAM;
        }
        break;
    case AAL_SDS_MODE_XFI:
        switch(speed)
        {
        case AAL_SDS_SPEED_DEFAULT:
            /* XFI only 10G */
        case AAL_SDS_SPEED_10G:
            /* Release reset */
            gb_reset.wrd = CA_REG_READ(AAL_GLB_REG_ADDR(GLOBAL_BLOCK_RESET));
            gb_reset.bf.reset_qxgmii = 0;
            CA_REG_WRITE(gb_reset.wrd, AAL_GLB_REG_ADDR(GLOBAL_BLOCK_RESET));

            /* Digital SDS related configuration */
            /* SDS mode */
            qx_mode.wrd = CA_NE_QX_REG_READ(QX_MODE);
            qx_mode.bf.sds_mode_s0 = 0x1a;
            CA_NE_QX_REG_WRITE(qx_mode.wrd, QX_MODE);
            /* SDS ability */
            qx_ability0.wrd = CA_NE_QX_REG_READ(QX_CH0_ABILITY);
            qx_ability0.bf.sds01_sds0_ablty = 0x5cf4;
            CA_NE_QX_REG_WRITE(qx_ability0.wrd, QX_CH0_ABILITY);

            qx_misc.wrd = CA_NE_QX_REG_READ(QX_MISC_CNTL_1);
            qx_misc.bf.cfg_fb_on = 1;
            CA_NE_QX_REG_WRITE(qx_misc.wrd, QX_MISC_CNTL_1);

            /* Anlog SDS configurations */
            sds_acc.page = 0x20;
            sds_acc.regaddr = 5;
            if((ret = __p6_serdes_ind_read(sds_acc, &data)) != CA_E_OK)
            {
                return CA_E_PARAM;
            }
            data = 0x9f;
            if((ret = __p6_serdes_ind_write(sds_acc, data)) != CA_E_OK)
            {
                return CA_E_PARAM;
            }

            /* Load serdes patch from file if any */
            /* TBD: chip revsion */
            ret = __p6_prof_load_from_file(AAL_SDS_NAME_XFI_10G, rev);
            if(ret)
            {
                ca_printf("ca-sds: load p6 SerDes configuration from SerDes file failed ret %d\r\n", ret);
            }
            else
            {
                ca_printf("ca-sds: load p6 SerDes configuration from SerDes file OK\r\n");
            }

            /* Release datapath reset */
            qx_reset.wrd = CA_NE_QX_REG_READ(QX_RESET);
            qx_reset.bf.dp_reset = 0;
            CA_NE_QX_REG_WRITE(qx_reset.wrd, QX_RESET);

            /* NI related configuration */
            __p6_mac_10g_config();
            break;
        default:
            return CA_E_PARAM;
        }
        break;
    case AAL_SDS_MODE_USXGMII:
        switch(speed)
        {
        case AAL_SDS_SPEED_DEFAULT:
        case AAL_SDS_SPEED_10G:
            /* Release reset */
            gb_reset.wrd = CA_REG_READ(AAL_GLB_REG_ADDR(GLOBAL_BLOCK_RESET));
            gb_reset.bf.reset_qxgmii = 0;
            CA_REG_WRITE(gb_reset.wrd, AAL_GLB_REG_ADDR(GLOBAL_BLOCK_RESET));

            /* Digital SDS related configuration */
            /* SDS mode */
            qx_mode.wrd = CA_NE_QX_REG_READ(QX_MODE);
            qx_mode.bf.sds_mode_s0 = 0xd;
            qx_mode.bf.usx_sub_mx_s0 = 0;
            CA_NE_QX_REG_WRITE(qx_mode.wrd, QX_MODE);
            /* SDS ability */
            qx_ability0.wrd = CA_NE_QX_REG_READ(QX_CH0_ABILITY);
            qx_ability0.bf.sds01_sds0_ablty = 0x5cf4;
            CA_NE_QX_REG_WRITE(qx_ability0.wrd, QX_CH0_ABILITY);

            qx_misc.wrd = CA_NE_QX_REG_READ(QX_MISC_CNTL_1);
            qx_misc.bf.cfg_fb_on = 1;
            CA_NE_QX_REG_WRITE(qx_misc.wrd, QX_MISC_CNTL_1);

            /* Anlog SDS configurations */
            sds_acc.page = 0x20;
            sds_acc.regaddr = 5;
            if((ret = __p6_serdes_ind_read(sds_acc, &data)) != CA_E_OK)
            {
                return CA_E_PARAM;
            }
            data = 0x9f;
            if((ret = __p6_serdes_ind_write(sds_acc, data)) != CA_E_OK)
            {
                return CA_E_PARAM;
            }

            /* Load serdes patch from file if any */
            /* TBD: chip revsion */
            ret = __p6_prof_load_from_file(AAL_SDS_NAME_USXGMII_10G, rev);
            if(ret)
            {
                ca_printf("ca-sds: load p6 SerDes configuration from SerDes file failed ret %d\r\n", ret);
            }
            else
            {
                ca_printf("ca-sds: load p6 SerDes configuration from SerDes file OK\r\n");
            }

            /* Release datapath reset */
            qx_reset.wrd = CA_NE_QX_REG_READ(QX_RESET);
            qx_reset.bf.dp_reset = 0;
            CA_NE_QX_REG_WRITE(qx_reset.wrd, QX_RESET);

            /* NI related configuration */
            __p6_mac_10g_config();
            break;
        case AAL_SDS_SPEED_5G:
            /* Release reset */
            gb_reset.wrd = CA_REG_READ(AAL_GLB_REG_ADDR(GLOBAL_BLOCK_RESET));
            gb_reset.bf.reset_qxgmii = 0;
            CA_REG_WRITE(gb_reset.wrd, AAL_GLB_REG_ADDR(GLOBAL_BLOCK_RESET));

            /* Digital SDS related configuration */
            /* SDS mode */
            qx_mode.wrd = CA_NE_QX_REG_READ(QX_MODE);
            qx_mode.bf.sds_mode_s0 = 0xd;
            qx_mode.bf.usx_sub_mx_s0 = 0;
            CA_NE_QX_REG_WRITE(qx_mode.wrd, QX_MODE);
            /* SDS ability */
            qx_ability0.wrd = CA_NE_QX_REG_READ(QX_CH0_ABILITY);
            qx_ability0.bf.sds01_sds0_ablty = 0x5cf6;
            CA_NE_QX_REG_WRITE(qx_ability0.wrd, QX_CH0_ABILITY);

            qx_misc.wrd = CA_NE_QX_REG_READ(QX_MISC_CNTL_1);
            qx_misc.bf.cfg_fb_on = 1;
            CA_NE_QX_REG_WRITE(qx_misc.wrd, QX_MISC_CNTL_1);

            /* Anlog SDS configurations */
            sds_acc.page = 0x20;
            sds_acc.regaddr = 5;
            if((ret = __p6_serdes_ind_read(sds_acc, &data)) != CA_E_OK)
            {
                return CA_E_PARAM;
            }
            data = 0x9f;
            if((ret = __p6_serdes_ind_write(sds_acc, data)) != CA_E_OK)
            {
                return CA_E_PARAM;
            }

            /* Load serdes patch from file if any */
            /* TBD: chip revsion */
            ret = __p6_prof_load_from_file(AAL_SDS_NAME_USXGMII_10G, rev);
            if(ret)
            {
                ca_printf("ca-sds: load p6 SerDes configuration from SerDes file failed ret %d\r\n", ret);
            }
            else
            {
                ca_printf("ca-sds: load p6 SerDes configuration from SerDes file OK\r\n");
            }

            /* Release datapath reset */
            qx_reset.wrd = CA_NE_QX_REG_READ(QX_RESET);
            qx_reset.bf.dp_reset = 0;
            CA_NE_QX_REG_WRITE(qx_reset.wrd, QX_RESET);

            /* NI related configuration */
            __p6_mac_10g_config();
            break;
        case AAL_SDS_SPEED_2G5:
            /* Release reset */
            gb_reset.wrd = CA_REG_READ(AAL_GLB_REG_ADDR(GLOBAL_BLOCK_RESET));
            gb_reset.bf.reset_qxgmii = 0;
            CA_REG_WRITE(gb_reset.wrd, AAL_GLB_REG_ADDR(GLOBAL_BLOCK_RESET));

            /* Digital SDS related configuration */
            /* SDS mode */
            qx_mode.wrd = CA_NE_QX_REG_READ(QX_MODE);
            qx_mode.bf.sds_mode_s0 = 0xd;
            qx_mode.bf.usx_sub_mx_s0 = 0;
            CA_NE_QX_REG_WRITE(qx_mode.wrd, QX_MODE);
            /* SDS ability */
            qx_ability0.wrd = CA_NE_QX_REG_READ(QX_CH0_ABILITY);
            qx_ability0.bf.sds01_sds0_ablty = 0x5cf5;
            CA_NE_QX_REG_WRITE(qx_ability0.wrd, QX_CH0_ABILITY);

            qx_misc.wrd = CA_NE_QX_REG_READ(QX_MISC_CNTL_1);
            qx_misc.bf.cfg_fb_on = 1;
            CA_NE_QX_REG_WRITE(qx_misc.wrd, QX_MISC_CNTL_1);

            /* Anlog SDS configurations */
            sds_acc.page = 0x20;
            sds_acc.regaddr = 5;
            if((ret = __p6_serdes_ind_read(sds_acc, &data)) != CA_E_OK)
            {
                return CA_E_PARAM;
            }
            data = 0x9f;
            if((ret = __p6_serdes_ind_write(sds_acc, data)) != CA_E_OK)
            {
                return CA_E_PARAM;
            }

            /* Load serdes patch from file if any */
            /* TBD: chip revsion */
            ret = __p6_prof_load_from_file(AAL_SDS_NAME_USXGMII_10G, rev);
            if(ret)
            {
                ca_printf("ca-sds: load p6 SerDes configuration from SerDes file failed ret %d\r\n", ret);
            }
            else
            {
                ca_printf("ca-sds: load p6 SerDes configuration from SerDes file OK\r\n");
            }

            /* Release datapath reset */
            qx_reset.wrd = CA_NE_QX_REG_READ(QX_RESET);
            qx_reset.bf.dp_reset = 0;
            CA_NE_QX_REG_WRITE(qx_reset.wrd, QX_RESET);

            /* NI related configuration */
            __p6_mac_1g_config();
            break;
        case AAL_SDS_SPEED_1G:
            /* Release reset */
            gb_reset.wrd = CA_REG_READ(AAL_GLB_REG_ADDR(GLOBAL_BLOCK_RESET));
            gb_reset.bf.reset_qxgmii = 0;
            CA_REG_WRITE(gb_reset.wrd, AAL_GLB_REG_ADDR(GLOBAL_BLOCK_RESET));

            /* Digital SDS related configuration */
            /* SDS mode */
            qx_mode.wrd = CA_NE_QX_REG_READ(QX_MODE);
            qx_mode.bf.sds_mode_s0 = 0xd;
            qx_mode.bf.usx_sub_mx_s0 = 0;
            CA_NE_QX_REG_WRITE(qx_mode.wrd, QX_MODE);
            /* SDS ability */
            qx_ability0.wrd = CA_NE_QX_REG_READ(QX_CH0_ABILITY);
            qx_ability0.bf.sds01_sds0_ablty = 0x4cf6;
            CA_NE_QX_REG_WRITE(qx_ability0.wrd, QX_CH0_ABILITY);

            qx_misc.wrd = CA_NE_QX_REG_READ(QX_MISC_CNTL_1);
            qx_misc.bf.cfg_fb_on = 1;
            CA_NE_QX_REG_WRITE(qx_misc.wrd, QX_MISC_CNTL_1);

            /* Anlog SDS configurations */
            sds_acc.page = 0x20;
            sds_acc.regaddr = 5;
            if((ret = __p6_serdes_ind_read(sds_acc, &data)) != CA_E_OK)
            {
                return CA_E_PARAM;
            }
            data = 0x9f;
            if((ret = __p6_serdes_ind_write(sds_acc, data)) != CA_E_OK)
            {
                return CA_E_PARAM;
            }

            /* Load serdes patch from file if any */
            /* TBD: chip revsion */
            ret = __p6_prof_load_from_file(AAL_SDS_NAME_USXGMII_10G, rev);
            if(ret)
            {
                ca_printf("ca-sds: load p6 SerDes configuration from SerDes file failed ret %d\r\n", ret);
            }
            else
            {
                ca_printf("ca-sds: load p6 SerDes configuration from SerDes file OK\r\n");
            }

            /* Release datapath reset */
            qx_reset.wrd = CA_NE_QX_REG_READ(QX_RESET);
            qx_reset.bf.dp_reset = 0;
            CA_NE_QX_REG_WRITE(qx_reset.wrd, QX_RESET);

            /* NI related configuration */
            __p6_mac_1g_config();
            break;
        case AAL_SDS_SPEED_100M:
            /* Release reset */
            gb_reset.wrd = CA_REG_READ(AAL_GLB_REG_ADDR(GLOBAL_BLOCK_RESET));
            gb_reset.bf.reset_qxgmii = 0;
            CA_REG_WRITE(gb_reset.wrd, AAL_GLB_REG_ADDR(GLOBAL_BLOCK_RESET));

            /* Digital SDS related configuration */
            /* SDS mode */
            qx_mode.wrd = CA_NE_QX_REG_READ(QX_MODE);
            qx_mode.bf.sds_mode_s0 = 0xd;
            qx_mode.bf.usx_sub_mx_s0 = 0;
            CA_NE_QX_REG_WRITE(qx_mode.wrd, QX_MODE);
            /* SDS ability */
            qx_ability0.wrd = CA_NE_QX_REG_READ(QX_CH0_ABILITY);
            qx_ability0.bf.sds01_sds0_ablty = 0x4cf5;
            CA_NE_QX_REG_WRITE(qx_ability0.wrd, QX_CH0_ABILITY);

            qx_misc.wrd = CA_NE_QX_REG_READ(QX_MISC_CNTL_1);
            qx_misc.bf.cfg_fb_on = 1;
            CA_NE_QX_REG_WRITE(qx_misc.wrd, QX_MISC_CNTL_1);

            /* Anlog SDS configurations */
            sds_acc.page = 0x20;
            sds_acc.regaddr = 5;
            if((ret = __p6_serdes_ind_read(sds_acc, &data)) != CA_E_OK)
            {
                return CA_E_PARAM;
            }
            data = 0x9f;
            if((ret = __p6_serdes_ind_write(sds_acc, data)) != CA_E_OK)
            {
                return CA_E_PARAM;
            }

            /* Load serdes patch from file if any */
            /* TBD: chip revsion */
            ret = __p6_prof_load_from_file(AAL_SDS_NAME_USXGMII_10G, rev);
            if(ret)
            {
                ca_printf("ca-sds: load p6 SerDes configuration from SerDes file failed ret %d\r\n", ret);
            }
            else
            {
                ca_printf("ca-sds: load p6 SerDes configuration from SerDes file OK\r\n");
            }

            /* Release datapath reset */
            qx_reset.wrd = CA_NE_QX_REG_READ(QX_RESET);
            qx_reset.bf.dp_reset = 0;
            CA_NE_QX_REG_WRITE(qx_reset.wrd, QX_RESET);

            /* NI related configuration */
            __p6_mac_1g_config();
            break;
        case AAL_SDS_SPEED_10M:
            /* Release reset */
            gb_reset.wrd = CA_REG_READ(AAL_GLB_REG_ADDR(GLOBAL_BLOCK_RESET));
            gb_reset.bf.reset_qxgmii = 0;
            CA_REG_WRITE(gb_reset.wrd, AAL_GLB_REG_ADDR(GLOBAL_BLOCK_RESET));

            /* Digital SDS related configuration */
            /* SDS mode */
            qx_mode.wrd = CA_NE_QX_REG_READ(QX_MODE);
            qx_mode.bf.sds_mode_s0 = 0xd;
            qx_mode.bf.usx_sub_mx_s0 = 0;
            CA_NE_QX_REG_WRITE(qx_mode.wrd, QX_MODE);
            /* SDS ability */
            qx_ability0.wrd = CA_NE_QX_REG_READ(QX_CH0_ABILITY);
            qx_ability0.bf.sds01_sds0_ablty = 0x4cf4;
            CA_NE_QX_REG_WRITE(qx_ability0.wrd, QX_CH0_ABILITY);

            qx_misc.wrd = CA_NE_QX_REG_READ(QX_MISC_CNTL_1);
            qx_misc.bf.cfg_fb_on = 1;
            CA_NE_QX_REG_WRITE(qx_misc.wrd, QX_MISC_CNTL_1);

            /* Anlog SDS configurations */
            sds_acc.page = 0x20;
            sds_acc.regaddr = 5;
            if((ret = __p6_serdes_ind_read(sds_acc, &data)) != CA_E_OK)
            {
                return CA_E_PARAM;
            }
            data = 0x9f;
            if((ret = __p6_serdes_ind_write(sds_acc, data)) != CA_E_OK)
            {
                return CA_E_PARAM;
            }

            /* Load serdes patch from file if any */
            /* TBD: chip revsion */
            ret = __p6_prof_load_from_file(AAL_SDS_NAME_USXGMII_10G, rev);
            if(ret)
            {
                ca_printf("ca-sds: load p6 SerDes configuration from SerDes file failed ret %d\r\n", ret);
            }
            else
            {
                ca_printf("ca-sds: load p6 SerDes configuration from SerDes file OK\r\n");
            }

            /* Release datapath reset */
            qx_reset.wrd = CA_NE_QX_REG_READ(QX_RESET);
            qx_reset.bf.dp_reset = 0;
            CA_NE_QX_REG_WRITE(qx_reset.wrd, QX_RESET);

            /* NI related configuration */
            __p6_mac_1g_config();
            break;
        default:
            return CA_E_PARAM;
        }
        break;
    default:
        return CA_E_PARAM;
    }

    return CA_E_OK;
}

void __p6_sds_status_get(
    aal_sds_status_t *status)
{
    QX_SDS_STATE_t sds_state;
    QX_IF_STATUS_t if_status;

    /* Analog SDS status */
    sds_state.wrd = CA_NE_QX_REG_READ(QX_SDS_STATE);
    status->ber_notify = sds_state.bf.BER_NOTIFY;
    status->rx_idle = sds_state.bf.RXIDLE;
    status->ck_rdy = sds_state.bf.CKRDY;

    /* Digital SDS status */
    if_status.wrd = CA_NE_QX_REG_READ(QX_IF_STATUS);
    status->link_ok_10G = if_status.bf.link_ok_tgxr0;
    status->link_ok_ch0 = if_status.bf.sds01_sds_link_ok_0;
    status->link_ok_ch1 = if_status.bf.sds01_sds_link_ok_1;
    status->link_ok_ch2 = if_status.bf.sds01_sds_link_ok_2;
    status->link_ok_ch3 = if_status.bf.sds01_sds_link_ok_3;

    return;
}

/** aal_sds_mode_set :
 * @brief: Set SDS interface mode/speed based on port index
 * @note: 
 */
ca_status_t
aal_sds_mode_set(
    ca_device_id_t       device_id,
    ca_uint32_t          port_index,
    aal_sds_mode_t       mode,
    aal_sds_speed_t      speed)
{
    ca_status_t ret;

    switch(port_index)
    {
    case CA_PORT_ID_NI4:
        if((ret = __p4_sds_mode_set(mode, speed)) != CA_E_OK)
        {
            return ret;
        }
        p4_sds_mode = mode;
        p4_sds_speed = speed;
        break;
    case CA_PORT_ID_NI5:
        if((ret = __p5_sds_mode_set(mode, speed)) != CA_E_OK)
        {
            return ret;
        }
        p5_sds_mode = mode;
        p5_sds_speed = speed;
        break;
    case CA_PORT_ID_NI6:
        if((ret = __p6_sds_mode_set(mode, speed)) != CA_E_OK)
        {
            return ret;
        }
        p6_sds_mode = mode;
        p6_sds_speed = speed;
        break;
    default:
        return CA_E_PARAM;
    }

    return CA_E_OK;
}

/** aal_sds_mode_get :
 * @brief: Set SDS interface mode/speed based on port index
 * @note: 
 */
ca_status_t
aal_sds_mode_get(
    ca_device_id_t       device_id,
    ca_uint32_t          port_index,
    aal_sds_mode_t       *mode,
    aal_sds_speed_t      *speed)
{
    ca_status_t ret;

    switch(port_index)
    {
    case CA_PORT_ID_NI4:
        *mode = p4_sds_mode;
        *speed = p4_sds_speed;
        break;
    case CA_PORT_ID_NI5:
        *mode = p5_sds_mode;
        *speed = p5_sds_speed;
        break;
    case CA_PORT_ID_NI6:
        *mode = p6_sds_mode;
        *speed = p6_sds_speed;
        break;
    default:
        return CA_E_PARAM;
    }

    return CA_E_OK;
}

/** aal_sds_mode_get :
 * @brief: Get SDS interface status based on port index
 * @note: for each port, part or all of the status in aal_sds_status_t are valid
 * for CA_PORT_ID_NI6:
 *   ca_uint8_t ber_notify;
 *   ca_uint8_t rx_idle;
 *   ca_uint8_t ck_rdy;
 *   ca_uint8_t link_ok_10G;
 *   ca_uint8_t link_ok_ch0;
 *   ca_uint8_t link_ok_ch1;
 *   ca_uint8_t link_ok_ch2;
 *   ca_uint8_t link_ok_ch3;
 */
ca_status_t
aal_sds_status_get(
    ca_device_id_t       device_id,
    ca_uint32_t          port_index,
    aal_sds_status_t     *status)
{

    memset(status, 0, sizeof(aal_sds_status_t));

    switch(port_index)
    {
    case CA_PORT_ID_NI4:
        __p4_sds_status_get(status);
        break;
    case CA_PORT_ID_NI5:
        __p5_sds_status_get(status);
        break;
    case CA_PORT_ID_NI6:
        __p6_sds_status_get(status);
        break;
    default:
        return CA_E_PARAM;
    }
    
    return CA_E_OK;
}

#ifdef __KERNEL__
EXPORT_SYMBOL(aal_sds_mode_set);
EXPORT_SYMBOL(aal_sds_mode_get);
EXPORT_SYMBOL(aal_sds_status_get);
#endif

