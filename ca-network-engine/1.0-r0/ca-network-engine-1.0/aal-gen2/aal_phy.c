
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
/* aal_phy.c Cortina-Access PHY driver*/

#include <soc/cortina/cortina-soc.h>

#include "ca_types.h"
#include "osal_common.h"
#include "peri.h"
#include "ca-scfg/scfg.h"
#include "ca_aal_proc.h"
#include "aal_common.h"
#include "aal_pon.h"
#include "aal_ni.h"
#include "aal_phy.h"
#include "aal_phy_common.h"

#if defined(CONFIG_NE_PHY_CALIBRATION)
#include <linux/nvmem-consumer.h>
#include <soc/cortina/ca_efuse_cfg.h>
#endif

/**************************************************************/
/*           MDIO Access implementation definition            */
/**************************************************************/

typedef struct {
    ca_uint aal_mdio_lock; /* spinlock for MDIO operation */
    ca_uint32_t init_flag; /* initialized flag: 1 means initialized done */
    ca_uint8_t  is_xgphy[__MDIO_MAX_ADDR]; /* XG-PHY meet the IEEE802.3 Clause 45 and later, index is MDIO address */
} aal_mdio_drv_t;

static aal_mdio_drv_t g_mdio_drv = {0};
ca_uint8_t  g_phy_intf[CFG_ID_PHY_INTERFACE_LEN] = {0};
ca_uint8_t  g_phy_addr[CFG_ID_PHY_BASE_ADDR_LEN] = {0};

phy_dev_t  *p_eth_phy_dev[ETH_PHY_NUM_MAX] = {0};
static ca_uint8_t g_phy_eee_enable = 0;

#if defined(CONFIG_NE_PHY_CALIBRATION)
static int __phy_param_load(struct device *dev, ca_phy_param_t *phy_param);
static int phy_cal_load(struct device *dev, ca_phy_param_t *phy_param);
#endif

/**aal_mdio_global_init:
 *@breif: MDIO driver initialization
 *@return: CA_E_OK if successfully, otherwise return CA_E_PARAM
 */
ca_status_t aal_mdio_global_init(ca_device_id_t device_id)
{
    ca_uint32_t idx = 0;

    if(g_mdio_drv.init_flag==1) {
        return CA_E_OK;
    }
    memset(&g_mdio_drv, 0, sizeof(g_mdio_drv));
    if (CA_E_OK != ca_spin_lock_init(&g_mdio_drv.aal_mdio_lock, SPINLOCK_BH)) {
        ca_printf("%s(): ca_spin_lock_init aal_mdio_lock fail!\r\n");
        return CA_E_RESOURCE;
    }


    if (CA_E_OK == ca_scfg_read(device_id, CFG_ID_PHY_INTERFACE,
        CFG_ID_PHY_INTERFACE_LEN, g_phy_intf)) {
        ca_scfg_read(device_id, CFG_ID_PHY_BASE_ADDR,
            CFG_ID_PHY_BASE_ADDR_LEN, g_phy_addr);
        for (idx = 0; idx < CFG_ID_PHY_INTERFACE_LEN; idx++) {

            if (g_phy_intf[idx] > AAL_NI_IF_MODE_MAX)
                continue;

            if (g_phy_intf[idx] == AAL_NI_IF_MODE_XFI_XG
                || g_phy_intf[idx] == AAL_NI_IF_MODE_XGMII
                || g_phy_intf[idx] == AAL_NI_IF_MODE_RXAUI
                || g_phy_intf[idx] >= AAL_NI_IF_MODE_USXGMII) { /* find XG-PHY */

                if (!__PHY_IS_INTERNAL(g_phy_addr[idx]) && g_phy_addr[idx] < __MDIO_MAX_ADDR) {
                    g_mdio_drv.is_xgphy[g_phy_addr[idx]] = TRUE;
                    ca_printf("port %d PHY addr %d connect to XG-PHY.\r\n", idx, g_phy_addr[idx]);
                }
            }
        }
    }
    
    ca_scfg_read(device_id, CFG_ID_PHY_EEE_ENABLE, 1, &g_phy_eee_enable);

    g_mdio_drv.init_flag = 1;
    ca_printf("ca-ne: init MDIO OK.\r\n");
    return CA_E_OK;
}
EXPORT_SYMBOL(aal_mdio_global_init);

/**aal_mdio_global_exit:
 *@breif: MDIO driver destroy
 *@return: CA_E_OK if successfully, otherwise return CA_E_PARAM
 */
ca_status_t aal_mdio_global_exit(ca_device_id_t device_id)
{
    if (g_mdio_drv.aal_mdio_lock)
        ca_spin_lock_destroy(g_mdio_drv.aal_mdio_lock);
    g_mdio_drv.aal_mdio_lock = 0;
    g_mdio_drv.init_flag = 0;
    return CA_E_OK;
}
EXPORT_SYMBOL(aal_mdio_global_exit);

/**aal_mdio_speed_set:
 *@breif: Set MDC clock frequency
 *@param [in] addr: PHY Address, 0~31
 *@param [in] clock: clock frequency, Hz
 *@return: CA_E_OK if successfully, otherwise return CA_E_PARAM
 */
ca_status_t aal_mdio_speed_set (
    CA_IN  ca_device_id_t  device_id,
    CA_IN  ca_uint32_t  addr,
    CA_IN  ca_uint32_t  clock)

{
    ca_uint16_t    prer = 0;
    volatile PER_MDIO_CFG_t cfg;


    if (clock < __MDIO_CLOCK_MIN ||
        clock > __MDIO_CLOCK_MAX ) {
        return CA_E_PARAM;
    }

    AAL_MDIO_LOCK(device_id);

    cfg.wrd = __PER_REG_READ(device_id, PER_MDIO_CFG);

    /* Caculate pre scale for MDIO clock adjust */
    prer = ( CA_AAL_MDIO_PER_CLK / (clock << 1)) - 1;
    if (( CA_AAL_MDIO_PER_CLK % (clock << 1)) > clock) {
        prer += 1;
    }

    cfg.bf.mdio_pre_scale = prer;
    cfg.bf.mdio_manual    = 1;

    __PER_REG_WRITE(device_id, PER_MDIO_CFG, cfg.wrd);

    AAL_MDIO_UNLOCK(device_id);

    return CA_E_OK;

}

/**aal_mdio_speed_get:
 *@breif: Get MDC clock frequency
 *@param [in] addr: PHY Address, 0~31
 *@param [out] clock: clock frequency, Hz
 *@return: CA_E_OK if successfully, otherwise return CA_E_PARAM
 */
ca_status_t aal_mdio_speed_get (
    CA_IN       ca_device_id_t         device_id,
    CA_IN       ca_uint32_t         addr,
    CA_OUT      ca_uint32_t        *clock)
{
    PER_MDIO_CFG_t cfg;

    CA_ASSERT_RET(clock, CA_E_PARAM);

    AAL_MDIO_LOCK(device_id);

    cfg.wrd = __PER_REG_READ(device_id, PER_MDIO_CFG);

    *clock = CA_AAL_MDIO_PER_CLK / (cfg.bf.mdio_pre_scale + 1) >> 1;

    AAL_MDIO_UNLOCK(device_id);

    return CA_E_OK;

}

static ca_status_t aal_mdio_write_direct(
   CA_IN       ca_device_id_t          device_id,
    CA_IN      ca_uint8_t              phy_port_addr,
    CA_IN      ca_uint8_t              reg_addr,
    CA_IN      ca_uint16_t             data)
{
    PER_MDIO_ADDR_t  mdio_addr;
    PER_MDIO_CTRL_t  mdio_ctrl;
    ca_uint32_t      loop_wait = CA_AAL_MDIO_ACCESS_TIMEOUT;

    mdio_addr.wrd            = 0;
    mdio_addr.bf.mdio_addr   = phy_port_addr;
    mdio_addr.bf.mdio_op     = 1;  /* type of indirect access */
    mdio_addr.bf.mdio_offset = reg_addr;                  /* offset */
    mdio_addr.bf.mdio_rd_wr  = CA_AAL_MDIO_WR_FLAG;
    mdio_addr.bf.mdio_st     = 0;  /* indirect/direct access */

    __PER_REG_WRITE(device_id, PER_MDIO_ADDR, mdio_addr.wrd);
    __PER_REG_WRITE(device_id, PER_MDIO_WRDATA, data);

    mdio_ctrl.wrd          = 0;
    mdio_ctrl.bf.mdiostart = 1;
    __PER_REG_WRITE(device_id, PER_MDIO_CTRL, mdio_ctrl.wrd);

    do {
        mdio_ctrl.wrd = __PER_REG_READ(device_id, PER_MDIO_CTRL);
        if (mdio_ctrl.bf.mdiodone) {
            /* Clear MDIO done */
             mdio_ctrl.bf.mdiodone = 1;
            __PER_REG_WRITE(device_id, PER_MDIO_CTRL, mdio_ctrl.wrd);
            return CA_E_OK;
        }
        ca_udelay(1);
    } while(--loop_wait);

    __MDIO_DBG("direct write address %#x timeout!!\n", phy_port_addr);

    return CA_E_TIMEOUT;
}

ca_status_t aal_mdio_write_indirect(
   CA_IN       ca_device_id_t             device_id,
   CA_IN       ca_uint8_t             phy_port_addr,
   CA_IN       ca_uint8_t             dev_addr,
   CA_IN       ca_uint16_t             addr,
   CA_IN       ca_uint16_t             data)
{
    PER_MDIO_ADDR_t  mdio_addr;
    PER_MDIO_CTRL_t  mdio_ctrl;
    ca_uint32_t      loop_wait = CA_AAL_MDIO_ACCESS_TIMEOUT;
    ca_uint32_t      tmp_data;

    mdio_addr.wrd            = 0;
    mdio_addr.bf.mdio_addr   = phy_port_addr;
    mdio_addr.bf.mdio_op     = 0;                       /* address write */
    mdio_addr.bf.mdio_offset = dev_addr;                  /* region area */
    mdio_addr.bf.mdio_rd_wr  = CA_AAL_MDIO_WR_FLAG;
    mdio_addr.bf.mdio_st     = 1;                       /* indirect access */
    __PER_REG_WRITE(device_id, PER_MDIO_ADDR, mdio_addr.wrd);
    __PER_REG_WRITE(device_id, PER_MDIO_WRDATA, addr);

    tmp_data = __PER_REG_READ(device_id, PER_MDIO_ADDR);
    //printk("%s: PER_MDIO_ADDR=0x%x\n", __func__, tmp_data);

    mdio_ctrl.wrd          = 0;
    mdio_ctrl.bf.mdiostart = 1;
    __PER_REG_WRITE(device_id, PER_MDIO_CTRL, mdio_ctrl.wrd);

    do {
        mdio_ctrl.wrd = __PER_REG_READ(device_id, PER_MDIO_CTRL);
        if (mdio_ctrl.bf.mdiodone) {
                __PER_REG_WRITE(device_id, PER_MDIO_CTRL, mdio_ctrl.wrd);
                break;
        }
        ca_udelay(1);
    } while(--loop_wait);
    if (loop_wait == 0) {
        ca_printf("%s: indirect write address timeout!!\n", __func__);
        return CA_E_TIMEOUT;
    }

    mdio_addr.wrd            = 0;
    mdio_addr.bf.mdio_addr   = phy_port_addr;
    mdio_addr.bf.mdio_offset = dev_addr;
    mdio_addr.bf.mdio_op     = 1;           /* indriect WRITE */
    mdio_addr.bf.mdio_st     = 1;	    /* indirect access */

    mdio_addr.bf.mdio_rd_wr  = CA_AAL_MDIO_WR_FLAG;
    __PER_REG_WRITE(device_id, PER_MDIO_ADDR, mdio_addr.wrd);
    __PER_REG_WRITE(device_id, PER_MDIO_WRDATA, data);

    mdio_ctrl.wrd          = 0;
    mdio_ctrl.bf.mdiostart = 1;
    __PER_REG_WRITE(device_id, PER_MDIO_CTRL, mdio_ctrl.wrd);

    loop_wait = CA_AAL_MDIO_ACCESS_TIMEOUT;
    do {
        mdio_ctrl.wrd = __PER_REG_READ(device_id, PER_MDIO_CTRL);
        if (mdio_ctrl.bf.mdiodone) {
            /* Clear MDIO done */
             mdio_ctrl.bf.mdiodone = 1;
            __PER_REG_WRITE(device_id, PER_MDIO_CTRL, mdio_ctrl.wrd);
            return CA_E_OK;
        }
        ca_udelay(1);
    } while(--loop_wait);

    __MDIO_DBG("indirect write address %#x timeout!!\n", phy_port_addr);

    return CA_E_TIMEOUT;
}
EXPORT_SYMBOL(aal_mdio_write_indirect);

 /**aal_mdio_write:
 *@breif: Write data to MDIO slaver device with 16bits width
 *@param [in] st_code : Start of Frame (01 for Clause 22;00 for Clause 45)
 *@param [in] phy_port_addr : PHY Address, 0~31
 *@param [in] reg_dev_addr  : Register Address, 0~31
 *@param [in] addr  : extended address for Clause45, normally NOT used
 *@param [in] data  : the Data writen to MDIO slaver
 *@return: CA_E_OK if successfully, otherwise return CA_E_PARAM
 */
ca_status_t aal_mdio_write (
    CA_IN       ca_device_id_t         device_id,
    CA_IN      ca_uint8_t              st_code,
    CA_IN      ca_uint8_t              phy_port_addr,
    CA_IN      ca_uint8_t              reg_dev_addr,
    CA_IN      ca_uint16_t             addr,
    CA_IN      ca_uint16_t             data)
{
    ca_status_t ret = CA_E_OK;

    AAL_MDIO_LOCK(device_id);
#ifdef CONFIG_CORTINA_BOARD_FPGA
    ret = aal_mdio_write_direct(device_id, phy_port_addr, reg_dev_addr, data);
#else

    if (__PHY_IS_INTERNAL(phy_port_addr)) {
        ASIC_PHY_MDIO_WRITE((ca_uint32_t)phy_port_addr, (ca_uint32_t)reg_dev_addr, data);
        ca_mdelay( 1 );
    } else {
        /*1 for IEEE 802.3 clause 22.2.4.5.3 (direct access),
          0 for IEEE 802.3 clause 45.3.3  (indirect access) */
        if (st_code == 0){
            ret = aal_mdio_write_indirect(device_id, phy_port_addr, reg_dev_addr, addr, data);
        } else {
            ret = aal_mdio_write_direct(device_id, phy_port_addr, reg_dev_addr, data);
        }
    }
#endif

    AAL_MDIO_UNLOCK(device_id);
    return ret;
}
EXPORT_SYMBOL(aal_mdio_write);

static ca_status_t aal_mdio_read_direct (
    CA_IN       ca_device_id_t         device_id,
    CA_IN      ca_uint8_t              phy_port_addr,
    CA_IN      ca_uint8_t              reg_addr,
    CA_OUT      ca_uint16_t           *data)
{
    PER_MDIO_ADDR_t    mdio_addr;
    PER_MDIO_CTRL_t    mdio_ctrl;
    PER_MDIO_RDDATA_t  read_data;
    ca_uint32_t        loop_wait = CA_AAL_MDIO_ACCESS_TIMEOUT;


    CA_ASSERT_RET(data, CA_E_PARAM);

    mdio_addr.wrd            = 0;
    mdio_addr.bf.mdio_addr   = phy_port_addr;
    mdio_addr.bf.mdio_op     = 3;
    mdio_addr.bf.mdio_offset = reg_addr;
    mdio_addr.bf.mdio_st     = 0;
    mdio_addr.bf.mdio_rd_wr  = CA_AAL_MDIO_RD_FLAG;

    __PER_REG_WRITE(device_id, PER_MDIO_ADDR, mdio_addr.wrd);

    mdio_ctrl.wrd = __PER_REG_READ(device_id, PER_MDIO_CTRL);
    mdio_ctrl.bf.mdiostart = 1;
    __PER_REG_WRITE(device_id, PER_MDIO_CTRL, mdio_ctrl.wrd);

    do {
        mdio_ctrl.wrd = __PER_REG_READ(device_id, PER_MDIO_CTRL);
        if (mdio_ctrl.bf.mdiodone) {
            /* Read MDIO data */
            read_data.wrd = __PER_REG_READ(device_id, PER_MDIO_RDDATA);
            *data = read_data.bf.mdio_rddata;
            /* Clear MDIO done */
             mdio_ctrl.bf.mdiodone = 1;
            __PER_REG_WRITE(device_id, PER_MDIO_CTRL, mdio_ctrl.wrd);
            return CA_E_OK;
        }
        ca_udelay(1);
    } while(--loop_wait);

    __MDIO_DBG("direct read address %#x timeout!!\n", phy_port_addr);

    return CA_E_TIMEOUT;
}

ca_status_t aal_mdio_read_indirect (
    CA_IN       ca_device_id_t         device_id,
    CA_IN       ca_uint8_t             phy_port_addr,
    CA_IN       ca_uint8_t             dev_type,
    CA_IN       ca_uint16_t            addr,
    CA_OUT      ca_uint16_t           *data)
{
    PER_MDIO_ADDR_t    mdio_addr;
    PER_MDIO_CTRL_t    mdio_ctrl;
    PER_MDIO_RDDATA_t  read_data;
    ca_uint32_t        loop_wait = CA_AAL_MDIO_ACCESS_TIMEOUT;
    ca_uint32_t        tmp_data;

    CA_ASSERT_RET(data, CA_E_PARAM);
    mdio_addr.wrd            = 0;
    mdio_addr.bf.mdio_addr   = phy_port_addr;
    mdio_addr.bf.mdio_op     = 0;           /* address write */
    mdio_addr.bf.mdio_offset = dev_type;                  /* region area */
    mdio_addr.bf.mdio_rd_wr  = CA_AAL_MDIO_WR_FLAG;
    mdio_addr.bf.mdio_st     = 1;           /* indirect access */
    __PER_REG_WRITE(device_id, PER_MDIO_ADDR, mdio_addr.wrd);
    __PER_REG_WRITE(device_id, PER_MDIO_WRDATA, addr);
    tmp_data = __PER_REG_READ(device_id, PER_MDIO_ADDR);
    /*ca_printf("%s: PER_MDIO_ADDR=0x%x\n", __func__, tmp_data);*/
    mdio_ctrl.wrd          = 0;
    mdio_ctrl.bf.mdiostart = 1;
    __PER_REG_WRITE(device_id, PER_MDIO_CTRL, mdio_ctrl.wrd);
    do {
        mdio_ctrl.wrd = __PER_REG_READ(device_id, PER_MDIO_CTRL);
        if (mdio_ctrl.bf.mdiodone) {
            __PER_REG_WRITE(device_id, PER_MDIO_CTRL, mdio_ctrl.wrd);
            break;
        }
        ca_udelay(1);
    } while(--loop_wait);
    if (loop_wait == 0) {
        ca_printf("%s: indirect write address timeout!!\n", __func__);
    }

    mdio_addr.wrd            = 0;
    mdio_addr.bf.mdio_addr   = phy_port_addr;
    mdio_addr.bf.mdio_op     = 3;             /* indirect read */
    mdio_addr.bf.mdio_offset = dev_type;              /* region area */
    mdio_addr.bf.mdio_st     = 1;             /* indirect access */
    mdio_addr.bf.mdio_rd_wr  = CA_AAL_MDIO_RD_FLAG;
    __PER_REG_WRITE(device_id, PER_MDIO_ADDR, mdio_addr.wrd);

    mdio_ctrl.wrd = __PER_REG_READ(device_id, PER_MDIO_CTRL);
    mdio_ctrl.bf.mdiostart = 1;
    __PER_REG_WRITE(device_id, PER_MDIO_CTRL, mdio_ctrl.wrd);

    loop_wait = CA_AAL_MDIO_ACCESS_TIMEOUT;
    do {
        mdio_ctrl.wrd = __PER_REG_READ(device_id, PER_MDIO_CTRL);
        if (mdio_ctrl.bf.mdiodone) {
            /* Read MDIO data */
            read_data.wrd = __PER_REG_READ(device_id, PER_MDIO_RDDATA);
            *data = read_data.bf.mdio_rddata;
            /* Clear MDIO done */
             mdio_ctrl.bf.mdiodone = 1;
            __PER_REG_WRITE(device_id, PER_MDIO_CTRL, mdio_ctrl.wrd);
            return CA_E_OK;
        }
        ca_udelay(1);
    } while(--loop_wait);

    __MDIO_DBG("indirect read address %#x timeout!!\n", phy_port_addr);

    return CA_E_TIMEOUT;
}
EXPORT_SYMBOL(aal_mdio_read_indirect);

 /**aal_mdio_read:
 *@breif: Read MDIO slaver device data with 16bits width
 *@param [in] st_code : Start of Frame (01 for Clause 22;00 for Clause 45)
 *@param [in] phy_port_addr : PHY Address, 0~31
 *@param [in] reg_dev_addr  : Register Address, 0~31
 *@param [in] addr  : extended address for Clause45, normally NOT used
 *@param [out] data : the Data returned from MDIO slaver
 *@return: CA_E_OK if successfully, otherwise return CA_E_PARAM
 */
ca_status_t aal_mdio_read (
    CA_IN      ca_device_id_t          device_id,
    CA_IN      ca_uint8_t              st_code,
    CA_IN      ca_uint8_t              phy_port_addr,
    CA_IN      ca_uint8_t              reg_dev_addr,
    CA_IN      ca_uint16_t             addr,
    CA_OUT     ca_uint16_t            *data)
{
    ca_status_t ret = CA_E_OK;

    AAL_MDIO_LOCK(device_id);
#ifdef CONFIG_CORTINA_BOARD_FPGA
    ret = aal_mdio_read_direct(device_id, phy_port_addr, reg_dev_addr, data);
#else

    if (__PHY_IS_INTERNAL(phy_port_addr)) {
        *data = ASIC_PHY_MDIO_READ((ca_uint32_t)phy_port_addr, (ca_uint32_t)reg_dev_addr);
    } else {
        /* 1 for IEEE 802.3 clause 22.2.4.5.3 (direct access) */
        /* 0 for IEEE 802.3 clause 45.3.3  (indirect access) */
        if (st_code == 0) {
            ret = aal_mdio_read_indirect(device_id, phy_port_addr, reg_dev_addr, addr, data);
        } else {
            ret = aal_mdio_read_direct(device_id, phy_port_addr, reg_dev_addr, data);
        }
    } 
#endif /* CONFIG_CORTINA_BOARD_FPGA */

    AAL_MDIO_UNLOCK(device_id);
    return ret;
}
EXPORT_SYMBOL(aal_mdio_read);

/**aal_mdio_set
 *@brief: function to support AAL PHY CLI auto-generation format for MDIO write
 */
ca_status_t aal_mdio_set (
    CA_IN      ca_device_id_t         device_id,
    CA_IN      ca_uint8_t             st_code,
    CA_IN      ca_uint8_t             phy_port_addr,
    CA_IN      ca_uint8_t             reg_dev_addr,
    CA_IN      ca_uint16_t            addr,
    CA_IN      ca_uint16_t            data)
{
    return aal_mdio_write (device_id,st_code, phy_port_addr, reg_dev_addr, addr, data);
}

/**aal_mdio_get
 *@brief: function to support AAL PHY CLI auto-generation format for MDIO read
 */
ca_status_t aal_mdio_get (
    CA_IN       ca_device_id_t         device_id,
    CA_IN      ca_uint8_t              st_code,
    CA_IN      ca_uint8_t              phy_port_addr,
    CA_IN      ca_uint8_t              reg_dev_addr,
    CA_IN      ca_uint16_t             addr,
    CA_OUT      ca_uint16_t           *data)
{
    return aal_mdio_read (device_id,st_code, phy_port_addr, reg_dev_addr, addr, data);
}

/**************************************************************/
/*       Internal Etherent PHY register access functions      */
/**************************************************************/
ca_status_t __eth_phy_regfield_read
(
    ca_uint8_t   phy_dev,
    ca_uint8_t   reg,
    ca_uint8_t   offset,
    ca_uint8_t   length,
    ca_uint16_t *p_val16
)
{
    ca_status_t ret = CA_E_OK;
    ca_uint16_t data = 0;

    if (length == 0
        || offset >= PHY_REG_MAX_LEN
        || length > (PHY_REG_MAX_LEN - offset)
        || !p_val16) {
        return CA_E_PARAM;
    }

    ret = aal_mdio_read(0, 1, phy_dev, reg, 0, &data);
    if (ret != CA_E_OK) {
        goto end;
    }

    if ((0 == offset) && (16 == length)) {
        *p_val16 = data & 0xffff;
    }
    else {
        *p_val16 = (data >> offset) & ((0x1 << length) -1);
    }

end:
    return ret;

}

ca_status_t __eth_phy_regfield_write
(
    ca_uint8_t   phy_dev,
    ca_uint8_t   reg,
    ca_uint8_t   offset,
    ca_uint8_t   length,
    ca_uint16_t  val16
)
{
    ca_status_t ret = CA_E_OK;
    ca_uint16_t data = 0;
    ca_uint16_t data16 = 0;

    if (length == 0
        || offset >= PHY_REG_MAX_LEN
        || length > (PHY_REG_MAX_LEN - offset)){
        return CA_E_PARAM;
    }

    ret = aal_mdio_read(0, 1, phy_dev, reg, 0, &data);
    if (ret != CA_E_OK ) {
        goto end;
    }

    data16 = (data & ~(((0x1 << length) -1) << offset))
                | (val16 << offset);

    if ((data & 0xffff) == data16) {
        goto end;
    }

    ret = aal_mdio_write(0, 1, phy_dev, reg, 0, data16);
    if (ret != CA_E_OK ) {
        goto end;
    }

end:
    return ret;

}


ca_status_t __eth_phy_regfield_mask_write
(
    ca_uint8_t   phy_dev,
    ca_uint8_t   reg,
    ca_uint16_t  mask,
    ca_uint16_t  val16
)
{
    ca_status_t ret = CA_E_OK;
    ca_uint16_t data = 0;
    ca_uint16_t data16 = val16;

    if (mask != 0xffff) {
        ret = aal_mdio_read(0, 1, phy_dev, reg, 0, &data);
        if (ret != CA_E_OK ) {
            goto end;
        }

        data &= ~mask;  /*mask the bits want to be overwrited */
        data16 = (data & 0xffff) | (val16 & mask); /*overwrite the data */
    }

    ret = aal_mdio_write(0, 1, phy_dev, reg, 0, data16);
    if (ret != CA_E_OK ) {
        goto end;
    }

end:

    return ret;
}

static ca_status_t __eth_phy_mmd_read
(
    ca_uint8_t   phy_dev,
    ca_uint8_t   mmd_dev,
    ca_uint8_t   reg,
    ca_uint16_t *p_val16
)
{
    ca_status_t ret    = CA_E_OK;

    ret = aal_mdio_write(0, 1, phy_dev, PHY_REG_MACR, 0, MAKE_MMD(MMD_FUNC_ADDR, mmd_dev));
    if (ret != CA_E_OK) {
        goto end;
    }
    ret = aal_mdio_write(0, 1, phy_dev, PHY_REG_MAADR, 0, reg);
    if (ret != CA_E_OK) {
        goto end;
    }
    ret = aal_mdio_write(0, 1, phy_dev, PHY_REG_MACR, 0, MAKE_MMD(MMD_FUNC_DATA_NO_INC, mmd_dev));
    if (ret != CA_E_OK) {
        goto end;
    }
    ret = aal_mdio_read(0, 1, phy_dev, PHY_REG_MAADR, 0, p_val16);


end:
    return ret;

}

static ca_status_t __eth_phy_mmd_write
(
    ca_uint8_t   phy_dev,
    ca_uint8_t   mmd_dev,
    ca_uint8_t   reg,
    ca_uint16_t  val16
)
{


    ca_status_t ret = CA_E_OK;

    ret = aal_mdio_write(0, 1, phy_dev, PHY_REG_MACR, 0, MAKE_MMD(MMD_FUNC_ADDR, mmd_dev));
    if (ret != CA_E_OK) {
        goto end;
    }
    ret = aal_mdio_write(0, 1, phy_dev, PHY_REG_MAADR, 0, reg);
    if (ret != CA_E_OK) {
        goto end;
    }
    ret = aal_mdio_write(0, 1, phy_dev, PHY_REG_MACR, 0, MAKE_MMD(MMD_FUNC_DATA_NO_INC, mmd_dev));
    if (ret != CA_E_OK) {
        goto end;
    }
    ret = aal_mdio_write(0, 1, phy_dev, PHY_REG_MAADR, 0, val16);

end:
    return ret;

}

/**************************************************************/
/*       Internal Etherent PHY clause 45 register access functions      */
/**************************************************************/
static ca_status_t __eth_phy_clause45_regfield_read
(
    ca_uint8_t   phy_dev,
    ca_uint8_t   reg_dev_addr,
    ca_uint16_t   reg,
    ca_uint8_t   offset,
    ca_uint8_t   length,
    ca_uint16_t *p_val16
)
{
    ca_status_t ret = CA_E_OK;
    ca_uint16_t data = 0;

    if (length == 0
        || offset >= PHY_REG_MAX_LEN
        || length > (PHY_REG_MAX_LEN - offset)
        || !p_val16) {
        return CA_E_PARAM;
    }

    ret = aal_mdio_read(0, 0, phy_dev, reg_dev_addr, reg, &data);
    if (ret != CA_E_OK) {
        goto end;
    }

    if ((0 == offset) && (16 == length)) {
        *p_val16 = data & 0xffff;
    }
    else {
        *p_val16 = (data >> offset) & ((0x1 << length) -1);
    }

end:
    return ret;

}

/**************************************************************/
/*             Common Etherent PHY APIs                       */
/**************************************************************/

ca_status_t  __eth_phy_debug_info_get(ca_uint8_t phy_dev)
{
    return CA_E_OK;
}

ca_status_t  __eth_phy_reset(ca_uint8_t phy_dev)
{
    return __eth_phy_regfield_write(phy_dev, PHY_REG_CTRL, PHY_REG_CTRL_BIT_RESET, 1, 1);
}

ca_status_t  __eth_phy_auto_neg_restart(ca_uint8_t phy_dev)
{
    return __eth_phy_regfield_write(phy_dev, PHY_REG_CTRL, PHY_REG_CTRL_BIT_AN_RESTART, 1, 1);
}

ca_status_t  __eth_phy_power_set(ca_uint8_t phy_dev, ca_boolean_t power_up)
{
    return __eth_phy_regfield_write(phy_dev, PHY_REG_CTRL, PHY_REG_CTRL_BIT_PWR_DOWN, 1, power_up ? FALSE : TRUE);
}

ca_status_t  __eth_phy_power_get(ca_uint8_t phy_dev, ca_boolean_t *power_up)
{
    ca_uint16 data16 = 0;
    ca_status_t ret = CA_E_OK;

    ret = __eth_phy_regfield_read(phy_dev, PHY_REG_CTRL, PHY_REG_CTRL_BIT_PWR_DOWN, 1, &data16);
    *power_up = data16 ? FALSE : TRUE;

    return ret;
}

ca_status_t  __eth_phy_auto_neg_set(ca_uint8_t phy_dev, ca_boolean_t enable)
{
    return __eth_phy_regfield_write(phy_dev, PHY_REG_CTRL, PHY_REG_CTRL_BIT_AN_CTRL, 1, enable ? 1 : 0);
}

ca_status_t  __eth_phy_auto_neg_get(ca_uint8_t phy_dev, ca_boolean_t *enable)
{
    ca_uint16 data16 = 0;
    ca_status_t ret = CA_E_OK;

    ret = __eth_phy_regfield_read(phy_dev, PHY_REG_CTRL, PHY_REG_CTRL_BIT_AN_CTRL, 1, &data16);
    *enable = data16 ? TRUE : FALSE;

    return ret;
}

ca_status_t  __eth_phy_ability_adv_set(ca_uint8_t phy_dev, aal_phy_autoneg_adv_t adv)
{
    ca_uint16_t  val16 = 0;
    ca_status_t  ret = CA_E_OK;
    
    if (__PHY_IS_INTERNAL(phy_dev)) {
        ASIC_PHY_MDIO_WRITE(phy_dev, 31, 0x0a47); /* page select 0xa47 */
        ca_mdelay(1);
        /*mask nway ability
        [0]: mask my10f/my10h
        [1]: mask my100f/my100h
        [2]: mask my500
        [3]: mask my1000f/my1000h
        */
        ASIC_PHY_MDIO_WRITE(phy_dev, 17, 0x0004); /* disable masks for 10,100,1000*/
        ca_mdelay(1);
        ASIC_PHY_MDIO_WRITE(phy_dev, 31, 0x0a40);
    }

    val16 = ((ca_uint16_t)adv.adv_10base_t_half << PHY_REG_AN_ADVR_BIT_10BT_HD) |
            ((ca_uint16_t)adv.adv_10base_t_full << PHY_REG_AN_ADVR_BIT_10BT_FD) |
            ((ca_uint16_t)adv.adv_100base_tx_half << PHY_REG_AN_ADVR_BIT_100BX_HD) |
            ((ca_uint16_t)adv.adv_100base_tx_full << PHY_REG_AN_ADVR_BIT_100BX_FD) |
            ((ca_uint16_t)adv.adv_100base_t4 << PHY_REG_AN_ADVR_BIT_100BT4_CAP) |
            ((ca_uint16_t)adv.adv_pause << PHY_REG_AN_ADVR_BIT_PAUSE_CAP) |
            ((ca_uint16_t)adv.adv_asym_pause << PHY_REG_AN_ADVR_BIT_PAUSE_ASYM);
   // | ((ca_uint16_t)(adv.adv_1000base_t_full | adv.adv_1000base_t_half) << PHY_REG_AN_ADVR_BIT_NPAGE) ;

    ret = __eth_phy_regfield_mask_write(phy_dev, PHY_REG_AUTONEG_ADV, 0x0fe0, val16);
    //ca_printf("set phy %d reg %d value %#x\r\n", phy_dev, PHY_REG_AUTONEG_ADV, val16);
    //__eth_phy_regfield_read( phy_dev, PHY_REG_AUTONEG_ADV, 0, 16, &val16);
    //ca_printf("get phy %d reg %d value %#x\r\n", phy_dev, PHY_REG_AUTONEG_ADV, val16);
    if (CA_E_OK == ret) {
        /* 1G adv */
        val16 = ((ca_uint16_t)adv.adv_1000base_t_full << PHY_REG_1000BT_CTRL_BIT_ADVR_1000_FD) |
                ((ca_uint16_t)adv.adv_1000base_t_half << PHY_REG_1000BT_CTRL_BIT_ADVR_1000_HD);
        ret = __eth_phy_regfield_mask_write(phy_dev, PHY_REG_1000BASET_CTRL, 0x300, val16);
        if (ret != CA_E_OK) {
		return ret;
	}
        //ca_printf("set phy %d reg %d value %#x\r\n", phy_dev, PHY_REG_1000BASET_CTRL, val16);
        //__eth_phy_regfield_read( phy_dev, PHY_REG_1000BASET_CTRL, 0, 16, &val16);
        //ca_printf("get phy %d reg %d value %#x\r\n", phy_dev, PHY_REG_1000BASET_CTRL, val16);
    }
    else {
	return ret;
    }

    /* EEE (Energy Efficient Ethernet) support PHY types according to IEEE802.3az:
     * 10BASE-Te   Clause14
     * 100BASE-TX  Clause24
     * 1000BASE-T  Clause40
     * XGXS (XAUI) Clause47
     * 1000BASE-KX Clause70
     * 10GBASE-T   Clause55
     * 10GBASE-KX4 Clause71
     * 10GBASE-KR  Clause72
     */
    if (__PHY_IS_INTERNAL(phy_dev)) {
        ASIC_PHY_MDIO_WRITE(phy_dev, 31, 0x0a43); /* page A43 */
        ca_mdelay(1);
        val16 = ASIC_PHY_MDIO_READ(phy_dev, 25);
        /* bit4 for 10BASE-Te */
        val16 = (val16 & (~(0x0001<<4))) | (adv.adv_10base_te << 4);
        ASIC_PHY_MDIO_WRITE(phy_dev, 25, val16); 
        ca_mdelay(1);
        ASIC_PHY_MDIO_WRITE(phy_dev, 31, 0x0a40);/* back to page 0 */
    } else {
        __eth_phy_regfield_read(phy_dev, 0x1a, 0, 16, &val16);
        if ((val16 >> 8) & 0x1) {
        /* NOT found configure adv_10base_te for other RTL8211 PHY */
        } else {
        /* NOT support 10M EEE in current RTL PHY */
        }
    }
    
    __eth_phy_mmd_read(phy_dev, 7, 0x3c, &val16);
    /* bit2 for 1000BASE-T, bit1 for 100BASE-TX */
    val16 = (val16 & (~(0x3<<1))) | (adv.adv_100base_tx_eee << 1) | (adv.adv_1000base_t_eee << 2);
    ret = __eth_phy_mmd_write(phy_dev, 7, 0x3c, val16);

    return ret;
}

ca_status_t  __eth_phy_ability_adv_get(ca_uint8_t phy_dev, aal_phy_autoneg_adv_t *adv)
{
    ca_uint16 val16 = 0;
    ca_status_t ret = CA_E_OK;

    if (__PHY_IS_INTERNAL(phy_dev)) {
        ASIC_PHY_MDIO_WRITE(phy_dev, 31, 0x0a47);
        ca_mdelay(1);
        /*mask nway ability
        [0]: mask my10f/my10h
        [1]: mask my100f/my100h
        [2]: mask my500
        [3]: mask my1000f/my1000h
        [4]: mask_eee_ability
        */
        ASIC_PHY_MDIO_WRITE(phy_dev, 17, 0x0004); /* disable masks for 10,100,1000*/
        ca_mdelay(1);
        ASIC_PHY_MDIO_WRITE(phy_dev, 31, 0x0a40);
    }

    ret = __eth_phy_regfield_read(phy_dev, PHY_REG_AUTONEG_ADV, 0, 16, &val16);
    if (CA_E_OK != ret)
        return ret;

    adv->adv_asym_pause       = (val16 >> PHY_REG_AN_ADVR_BIT_PAUSE_ASYM) & 0x1;
    adv->adv_pause            = (val16 >> PHY_REG_AN_ADVR_BIT_PAUSE_CAP) & 0x1;
    adv->adv_100base_t4       = (val16 >> PHY_REG_AN_ADVR_BIT_100BT4_CAP) & 0x1;
    adv->adv_100base_tx_full  = (val16 >> PHY_REG_AN_ADVR_BIT_100BX_FD) & 0x1;
    adv->adv_100base_tx_half  = (val16 >> PHY_REG_AN_ADVR_BIT_100BX_HD) & 0x1;
    adv->adv_10base_t_full    = (val16 >> PHY_REG_AN_ADVR_BIT_10BT_FD) & 0x1;
    adv->adv_10base_t_half    = (val16 >> PHY_REG_AN_ADVR_BIT_10BT_HD) & 0x1;

    val16 = 0;
    ret = __eth_phy_regfield_read(phy_dev, PHY_REG_1000BASET_CTRL, 0, 16, &val16);
    if (CA_E_OK != ret)
        return ret;

    adv->adv_1000base_t_full  = (val16 >> PHY_REG_1000BT_CTRL_BIT_ADVR_1000_FD) & 0x1;
    adv->adv_1000base_t_half  = (val16 >> PHY_REG_1000BT_CTRL_BIT_ADVR_1000_HD) & 0x1;

    if (__PHY_IS_INTERNAL(phy_dev)) {
        ASIC_PHY_MDIO_WRITE(phy_dev, 31, 0x0a43); /* page select 0xa47 */
        ca_mdelay(1);
        val16 = ASIC_PHY_MDIO_READ(phy_dev, 25);
        /* bit4 FOR 10M_EEE */
        adv->adv_10base_te = (val16 >> 4 ) & 0x1;
        ASIC_PHY_MDIO_WRITE(phy_dev, 25, val16);
        ca_mdelay(1);
        ASIC_PHY_MDIO_WRITE(phy_dev, 31, 0x0a40); /* page select 0xa40 */
    } else {
        __eth_phy_regfield_read(phy_dev, 0x1a, 0, 16, &val16);
        adv->adv_10base_te = (val16 >> 8) & 0x1;
    }

    /* read the EEE cap. */
    ret = __eth_phy_mmd_read(phy_dev, 7, 0x3c, &val16);
    adv->adv_100base_tx_eee = (val16 >> 1) & 0x01;
    adv->adv_1000base_t_eee = (val16 >> 2) & 0x01;
    adv->adv_2d5gbase_t_eee = 0;
    adv->adv_5gbase_t_eee   = 0;
    adv->adv_10gbase_t_eee  = 0;

    return ret;
}

ca_status_t  __eth_phy_partner_ability_adv_get(ca_uint8_t phy_dev, aal_phy_autoneg_adv_t *adv)
{
    ca_uint16 val16 = 0;
    ca_status_t ret = CA_E_OK;

    __eth_phy_regfield_read(phy_dev, PHY_REG_LP_ABILITY_BASE, 0, 16, &val16);

    adv->adv_asym_pause       = (val16 >> PHY_REG_AN_ADVR_BIT_PAUSE_ASYM) & 0x1;
    adv->adv_pause            = (val16 >> PHY_REG_AN_ADVR_BIT_PAUSE_CAP) & 0x1;
    adv->adv_100base_t4       = (val16 >> PHY_REG_AN_ADVR_BIT_100BT4_CAP) & 0x1;
    adv->adv_100base_tx_full  = (val16 >> PHY_REG_AN_ADVR_BIT_100BX_FD) & 0x1;
    adv->adv_100base_tx_half  = (val16 >> PHY_REG_AN_ADVR_BIT_100BX_HD) & 0x1;
    adv->adv_10base_t_full    = (val16 >> PHY_REG_AN_ADVR_BIT_10BT_FD) & 0x1;
    adv->adv_10base_t_half    = (val16 >> PHY_REG_AN_ADVR_BIT_10BT_HD) & 0x1;

    /* read the EEE cap. of link partner */
    ret = __eth_phy_mmd_read(phy_dev, 7, 0x3d, &val16);
    adv->adv_100base_tx_eee = (val16 >> 1) & 0x01;
    adv->adv_1000base_t_eee = (val16 >> 2) & 0x01;
    adv->adv_2d5gbase_t_eee = 0;
    adv->adv_5gbase_t_eee   = 0;
    adv->adv_10gbase_t_eee  = 0;

    return ret;

}

ca_status_t __eth_phy_pcs_state_get(ca_uint8_t phy_dev, ca_uint8_t *pcs_state)
{
    ca_uint16 val16 = 0;
    ca_status_t ret = CA_E_OK;

    *pcs_state = 0;

    /* [7:0] = 0x48 1000Mbps EEE LPI quiet[7:0] = 0x34 100Mbps EEE LPI quiet */
    if (__PHY_IS_INTERNAL(phy_dev)) {
        ASIC_PHY_MDIO_WRITE(phy_dev, 31, 0x0a60);
        ca_mdelay(1);
        val16 = ASIC_PHY_MDIO_READ(phy_dev, 16);
    }
    return ret;
}

ca_status_t  __eth_phy_link_status_get(ca_uint8_t phy_dev, aal_phy_link_status_t *link_status)
{

    ca_uint16 data16 = 0;
    __eth_phy_regfield_read(phy_dev, PHY_REG_STATUS, 0, 16, &data16);
    __eth_phy_regfield_read(phy_dev, PHY_REG_STATUS, 0, 16, &data16);

    if (data16 & (0x1 << 1)) {
        link_status->link_up = TRUE;
    }
    else {
        link_status->link_up  = FALSE;
        link_status->speed    = AAL_PHY_SPEED_10;
        link_status->duplex   = FALSE;
        return CA_E_OK;
    }

    /* phy's actual speed and duplex can be got from ctrl register directily*/
    data16 = 0;
    __eth_phy_regfield_read(phy_dev, PHY_REG_CTRL, 0, 16, &data16);
    if (data16 & (0x1 << PHY_REG_CTRL_BIT_SPEED_SEL_LSB)) {
        link_status->speed = CA_SPEED_100MBPS;
    }
    else {
        link_status->speed = CA_SPEED_10MBPS;
    }

    if (data16 & (0x1 << PHY_REG_CTRL_BIT_DUPLEX)) {
        link_status->duplex = CA_DUPLEX_FULL;
    }
    else {
        link_status->duplex = CA_DUPLEX_HALF;
    }
    return CA_E_OK;
}

ca_status_t  __eth_phy_speed_set(ca_uint8_t phy_dev, aal_phy_speed_mode_t speed)
{
    ca_status_t ret    = CA_E_OK;
    ca_uint16 data16 = 0, ge_data = 0;
/*
speed selection msb bit
{regspd1(bit6), regspd0(bit13)}:
2'b00: 10Mb/s
2'b01: 100Mb/s
2'b10: 1000Mb/s
2'b11: Reserved

*/
    switch(speed){
        case AAL_PHY_SPEED_10:
            data16 = 0;
            //ge_data = 0x0;
            break;
        case AAL_PHY_SPEED_100:
            data16 = 0x2000;
            //ge_data = 0x0;
            break;
        case AAL_PHY_SPEED_1000:
            data16 = 0x40;
            ge_data = 0x300; /* should enable 1G advertise for 1G FULL*/
            ret |=  __eth_phy_regfield_mask_write(phy_dev, PHY_REG_1000BASET_CTRL,
                0x300, ge_data);
            if (ret != CA_E_OK) {
                return ret;
            }
            break;
        default:
            return CA_E_PARAM;
    }

    ret =  __eth_phy_regfield_mask_write(phy_dev, PHY_REG_CTRL,
        0x2040, data16);


    return ret;

}

ca_status_t  __eth_phy_speed_get(ca_uint8_t phy_dev, aal_phy_speed_mode_t *speed)
{
    ca_uint16  data16 = 0;
    ca_status_t ret   = CA_E_OK;

    ret = __eth_phy_regfield_read(phy_dev, PHY_REG_CTRL, 0, 16, &data16);

    if (CA_E_OK != ret)
        return ret;

    data16 &= 0x2040;
    switch(data16){
        case 0:
            *speed = AAL_PHY_SPEED_10;
            break;
        case 0x2000:
            *speed = AAL_PHY_SPEED_100;
            break;
        case 0x40:
            *speed = AAL_PHY_SPEED_1000;
            break;
        default:
            return CA_E_ERROR;
    }

    return CA_E_OK;
}


ca_status_t  __eth_phy_duplex_set(ca_uint8_t phy_dev, ca_boolean_t is_full)
{
    return __eth_phy_regfield_write(phy_dev, PHY_REG_CTRL, PHY_REG_CTRL_BIT_DUPLEX, 1, is_full ? 1 : 0);
}

ca_status_t  __eth_phy_duplex_get(ca_uint8_t phy_dev, ca_boolean_t *duplex)
{
    ca_uint16 data16 = 0;
    ca_status_t ret  = CA_E_OK;

    ret = __eth_phy_regfield_read(phy_dev, PHY_REG_CTRL, PHY_REG_CTRL_BIT_DUPLEX, 1, &data16);
    if (CA_E_OK != ret)
        return ret;

    *duplex = (data16 != 0);

    return CA_E_OK;
}

ca_status_t  __eth_phy_flow_ctrl_set(ca_uint8_t phy_dev, ca_boolean_t enable)
{
    return CA_E_NOT_SUPPORT;
}

ca_status_t  __eth_phy_flow_ctrl_get(ca_uint8_t phy_dev, ca_boolean_t *enable)
{
    return CA_E_NOT_SUPPORT;
}

ca_status_t  __eth_phy_mdix_set(ca_uint8_t phy_dev, aal_phy_mdi_mode_t mdix_mode)
{
    return CA_E_NOT_SUPPORT;
}

ca_status_t  __eth_phy_mdix_get(ca_uint8_t phy_dev, aal_phy_mdi_mode_t *mdix_mode)
{
    return CA_E_NOT_SUPPORT;
}

ca_status_t  __eth_phy_loopback_set(ca_uint8_t phy_dev, aal_phy_lpbk_mode_t mode)
{
    ca_status_t ret  = CA_E_OK;

    if (mode.rx2tx_enable) {
        return CA_E_PARAM;
    }

    ret = __eth_phy_regfield_write(phy_dev, PHY_REG_CTRL, PHY_REG_CTRL_BIT_LPBK, 1, mode.tx2rx_enable ? 1 : 0);
    if (CA_E_OK != ret)
        return ret;

    return CA_E_OK;
}

ca_status_t  __eth_phy_loopback_get(ca_uint8_t phy_dev, aal_phy_lpbk_mode_t *mode)
{
    ca_uint16  data = 0;
    ca_status_t ret  = CA_E_OK;

    ret = __eth_phy_regfield_read(phy_dev, PHY_REG_CTRL, PHY_REG_CTRL_BIT_LPBK,  1, &data);
    if (CA_E_OK != ret)
        return ret;

    mode->tx2rx_enable = data;
    mode->rx2tx_enable = 0;

    return CA_E_OK;
}

inline static void
__en_sgmii (
	ca_device_id_t dev_id,
    aal_ni_if_mode_t intf_mod)
{
	GLOBAL_PHY_CONTROL_t glb_phy_ctrl;

	glb_phy_ctrl.wrd = AAL_GLB_REG_READ (GLOBAL_PHY_CONTROL);

	if(intf_mod != AAL_NI_IF_MODE_HISGMII) {
		glb_phy_ctrl.bf.s3_sata_sgmii_sel = 0x1;
	} else {
		glb_phy_ctrl.bf.s3_sata_sgmii_sel = 0x2;
	}

	glb_phy_ctrl.bf.s3_POW_SGMII      = 1;
	glb_phy_ctrl.bf.s3_POW_USB3       = 0;
	glb_phy_ctrl.bf.s3_combo_sel      = 0;
	AAL_GLB_REG_WRITE ( glb_phy_ctrl.wrd, GLOBAL_PHY_CONTROL );
	glb_phy_ctrl.wrd = AAL_GLB_REG_READ (GLOBAL_PHY_CONTROL);
	__PHY_DBG(
		"%s: wrd %#x, pow %u, s3_data_sgmii_sel %#x\n", __FUNCTION__,
		glb_phy_ctrl.wrd,
		glb_phy_ctrl.bf.s3_POW_SGMII,
		glb_phy_ctrl.bf.s3_sata_sgmii_sel);
}

inline static void
__cfg_sgmii_pcs_spd(
	ca_device_id_t dev_id,
	aal_ni_if_mode_t     intf_mod,
	aal_phy_speed_mode_t intf_spd)
{
	GLOBAL_PHY_SGMII_PCS_CONTROL_t  glb_phy_sgmii_pcs_ctrl;

	glb_phy_sgmii_pcs_ctrl.wrd = AAL_GLB_REG_READ(GLOBAL_PHY_SGMII_PCS_CONTROL);
	
	glb_phy_sgmii_pcs_ctrl.bf.sgmii_spdup_ini = 1;

	if(intf_mod != AAL_NI_IF_MODE_HISGMII) {
		glb_phy_sgmii_pcs_ctrl.bf.sgmii_sds_mode0  = AAL_PHY_SGMII_SDS_MOD_SGMII;
	} else {
		glb_phy_sgmii_pcs_ctrl.bf.sgmii_sds_mode0  = AAL_PHY_SGMII_SDS_MOD_HSGMII;
		glb_phy_sgmii_pcs_ctrl.bf.sgmii_cf_spd0x   = AAL_PHY_SGMII_SPD_2D5G;
		glb_phy_sgmii_pcs_ctrl.bf.sgmii_sds0_ablty = 0x1001;
	}

	switch(intf_spd) {
	case AAL_PHY_SPEED_10:
		if(intf_mod == AAL_NI_IF_MODE_HISGMII) {
			break;
		}
		glb_phy_sgmii_pcs_ctrl.bf.sgmii_cf_spd0x   = AAL_PHY_SGMII_SPD_10M;
		glb_phy_sgmii_pcs_ctrl.bf.sgmii_sds0_ablty = AAL_PHY_SGMII_SPD_10M;
		break;
	case AAL_PHY_SPEED_100:
		if(intf_mod == AAL_NI_IF_MODE_HISGMII) {
			break;
		}
		glb_phy_sgmii_pcs_ctrl.bf.sgmii_cf_spd0x   = AAL_PHY_SGMII_SPD_100M;
		glb_phy_sgmii_pcs_ctrl.bf.sgmii_sds0_ablty = AAL_PHY_SGMII_SPD_100M;
		break;
	case AAL_PHY_SPEED_1000:
		if(intf_mod == AAL_NI_IF_MODE_HISGMII) {
			break;
		}
		glb_phy_sgmii_pcs_ctrl.bf.sgmii_cf_spd0x   = AAL_PHY_SGMII_SPD_1G;
		glb_phy_sgmii_pcs_ctrl.bf.sgmii_sds0_ablty = AAL_PHY_SGMII_SPD_1G;
		break;
	case AAL_PHY_SPEED_2500:
		if(intf_mod != AAL_NI_IF_MODE_HISGMII) {
			break;
		}
		glb_phy_sgmii_pcs_ctrl.bf.sgmii_cf_spd0x   = AAL_PHY_SGMII_SPD_2D5G;
		glb_phy_sgmii_pcs_ctrl.bf.sgmii_sds0_ablty = 0x1001;
		break;
	default:
		break;
	}

	glb_phy_sgmii_pcs_ctrl.bf.sgmii_sds_rx_disable_s0 = 0;
	glb_phy_sgmii_pcs_ctrl.bf.sgmii_sds_tx_disable_s0 = 0;

	AAL_GLB_REG_WRITE(glb_phy_sgmii_pcs_ctrl.wrd,GLOBAL_PHY_SGMII_PCS_CONTROL);
	glb_phy_sgmii_pcs_ctrl.wrd = AAL_GLB_REG_READ(GLOBAL_PHY_SGMII_PCS_CONTROL);
	__PHY_DBG(
		"%s: GLOBAL_PHY_SGMII_PCS_CONTROL wrd %#x\n",__FUNCTION__,
		glb_phy_sgmii_pcs_ctrl.wrd);
}

inline static void
__cfg_sgmii_pcs(
	ca_device_id_t dev_id,
	aal_ni_if_mode_t     intf_mod,
	aal_phy_speed_mode_t intf_spd)
{
	GLOBAL_DPHY_RESET_t             glb_dphy_rst;
	GLOBAL_PHY_SGMII_MISC_CONTROL_t glb_phy_sgmii_ctrl;

	glb_dphy_rst.wrd = AAL_GLB_REG_READ(GLOBAL_DPHY_RESET);
	glb_phy_sgmii_ctrl.wrd = AAL_GLB_REG_READ(GLOBAL_PHY_SGMII_MISC_CONTROL);
	//
	// Release s3 sgmii
	//
	glb_dphy_rst.bf.reset_dphy_s3_sgmii = 0;
	glb_dphy_rst.bf.reset_sgmii         = 0;
	glb_dphy_rst.bf.reset_sdsif         = 0;
	AAL_GLB_REG_WRITE(glb_dphy_rst.wrd,GLOBAL_DPHY_RESET);
	ca_mdelay(5);

	glb_phy_sgmii_ctrl.bf.s3_SGMII_RX50_LINK = 1;
	AAL_GLB_REG_WRITE(glb_phy_sgmii_ctrl.wrd,GLOBAL_PHY_SGMII_MISC_CONTROL);

	__cfg_sgmii_pcs_spd(dev_id,intf_mod,intf_spd);

}

inline static void
__chk_sgmii_link_sts (
	void)
{
	GLOBAL_PHY_STATUS_t glb_phy_sts;
	GLOBAL_SGMII_PCS_INTERRUPT_t glb_sgmii_pcs_intr;
	GLOBAL_PHY_SGMII_PCS_INFO_t  glb_phy_sgmii_pcs_info;

	glb_phy_sts.wrd = AAL_GLB_REG_READ(GLOBAL_PHY_STATUS);
	glb_sgmii_pcs_intr.wrd = AAL_GLB_REG_READ(GLOBAL_SGMII_PCS_INTERRUPT);
	glb_phy_sgmii_pcs_info.wrd = AAL_GLB_REG_READ( GLOBAL_PHY_SGMII_PCS_INFO );

	__PHY_DBG(
		"%s: CKUSABLE_SGMII %u, SYM_ERRi %u, LINK_OKi %u, pcs_info %#x\n", __FUNCTION__,
		glb_phy_sts.bf.CKUSABLE_SGMII,
		glb_sgmii_pcs_intr.bf.SYM_ERRi,
		glb_sgmii_pcs_intr.bf.LINK_OKi,
		glb_phy_sgmii_pcs_info.wrd);
}

ca_status_t
aal_phy_sgmii_speed_set(
	ca_device_id_t       dev_id,
	ca_uint32_t          aal_port,
	aal_ni_if_mode_t     intf_mod,
	aal_phy_speed_mode_t intf_spd)
{
	ca_status_t          ret          = CA_E_OK;

	__PHY_DBG(
		"%s: aal_port %u, intf_mod %u, intf_spd %u\n",__FUNCTION__,
		aal_port,
		intf_mod,intf_spd);

	__en_sgmii(dev_id,intf_mod);

	__cfg_sgmii_pcs(dev_id,intf_mod,intf_spd);

	__chk_sgmii_link_sts();

	return ret;
}


/**************************************************************/
/*             Export Etherent PHY APIs                       */
/**************************************************************/
ca_uint16_t aal_phy_get_int_status(ca_uint8_t phy_dev)
{

        ca_uint16_t data16;
        ca_uint16_t status;

        ASIC_PHY_MDIO_WRITE(phy_dev, 31, 0x0a43); /* page A43 */
        ca_mdelay(1);
        status = data16 = ASIC_PHY_MDIO_READ(phy_dev, 29);

        ASIC_PHY_MDIO_WRITE(phy_dev, 31, 0x0a42); /* page A42 */
        ca_mdelay(1);
        ASIC_PHY_MDIO_WRITE(phy_dev, 18, 0x10); /* bit4-link change interrupt enabled */

        ASIC_PHY_MDIO_WRITE(phy_dev, 31, 0x0a42); /* page A42 */
        ca_mdelay(1);
        data16 = ASIC_PHY_MDIO_READ(phy_dev, 18);

        return status;
}

ca_status_t aal_eth_phy_init(ca_device_id_t  device_id, ca_uint8_t phy_addr)
{
    ca_uint16_t  phy_id1   = 0;
    ca_uint16_t  phy_id2   = 0;
    ca_uint16_t  phy_oui   = 0;
    ca_uint16_t  phy_model = 0;
    ca_status_t  ret       = CA_E_OK;
    static ca_boolean_t mdio_init = 0;

	if(phy_addr >= ETH_PHY_NUM_MAX || phy_addr == 0) {
        return CA_E_PARAM;
    }

    if (mdio_init == 0) {
        (void)aal_mdio_speed_set(device_id, phy_addr, __MDIO_CLOCK_DEF);
        mdio_init = 1;
        ca_mdelay(1);
    }

    if (__PHY_IS_XGPHY(phy_addr)) { /* Clause45 MDIO access */
        ret = __eth_phy_clause45_regfield_read(phy_addr, 1, PHY_REG_ID_1, 0, 16, &phy_id1);
        if (ret != CA_E_OK)
            return CA_E_ERROR;

        ret = __eth_phy_clause45_regfield_read(phy_addr, 1, PHY_REG_ID_2, 0, 16, &phy_id2);
        if (ret != CA_E_OK)
            return CA_E_ERROR;
    } else {/* Clause22 MDIO access */
        ret = __eth_phy_regfield_read(phy_addr, PHY_REG_ID_1, 0, 16, &phy_id1);
        if (ret != CA_E_OK)
            return CA_E_ERROR;

        ret = __eth_phy_regfield_read(phy_addr, PHY_REG_ID_2, 0, 16, &phy_id2);
        if (ret != CA_E_OK)
            return CA_E_ERROR;
    }

    if ((phy_id1 == 0xFFFF) && (phy_id2 == 0xFFFF))
        return CA_E_NOT_FOUND;

    phy_oui   = (((phy_id1 & 0x3ff) << 6)|((phy_id2 & 0xfc00) >> 10));
    phy_model = ((phy_id2 & 0x03f0) >> 4);

    ca_printf("ca-ne: read Ethernet PHY %u IDs(%#x %#x): phy_oui %#x, phy_model %#x .\n",
        phy_addr, phy_id1, phy_id2, phy_oui, phy_model);

    if(phy_oui == PHY_OUI_RTK) { /* RealTek Ethernet PHY */
        switch (phy_model) {
            case PHY_MODEL_RTL8201F:
                p_eth_phy_dev[phy_addr] = &__phy_rtl_8201f_dev;
                ca_printf("ca-ne: detect Eth PHY RTL8201F at PHY addr %u\n", phy_addr);
                break;

            case PHY_MODEL_RTL8211:
            case PHY_MODEL_RTL8211E:
            case PHY_MODEL_RTL8211_ASIC:
                p_eth_phy_dev[phy_addr] = &__phy_rtl_8211_dev;
                ca_printf("ca-ne: detect Eth PHY RTL8211 at PHY addr %u\n", phy_addr);
                break;
            case PHY_MODEL_RTL8198F:
                p_eth_phy_dev[phy_addr] = &__phy_rtl_8211_dev;
                ca_printf("ca-ne: detect Embedded FE PHY RTL8198F at PHY addr %u\n", phy_addr);
                break;
            case PHY_MODEL_RTL8214:
            case PHY_MODEL_RTL8214C:
                p_eth_phy_dev[phy_addr] = &__phy_rtl_8214_dev;
                ca_printf("ca-ne: detect Eth PHY RTL8214(C) at PHY addr %u\n", phy_addr);
                break;
            case PHY_MODEL_RTL8226B:
				p_eth_phy_dev[phy_addr] = &__phy_rtl_8226b_dev;
				ca_printf("ca-ne: detect Eth PHY RTL8226B at PHY addr %u\n",phy_addr);
			break;
	    case PHY_MODEL_RTL8261I:
		p_eth_phy_dev[phy_addr] = &__phy_rtl_8261i_dev;
		ca_printf("ca-ne: detect Eth PHY RTL8261I at PHY addr %u\n",phy_addr);
		break;

            default:
                p_eth_phy_dev[phy_addr] = NULL;
                ca_printf("ca-ne: !!!No driver support for PHY at addr %u\n", phy_addr);
                return CA_E_NOT_SUPPORT;
        }
	} else if ( phy_oui == PHY_OUI_MVL ) { /* Marvel 10G Ethernet PHY */
        switch (phy_model) {
            case PHY_MODEL_MVL88X3310:
			if (cap_phy_drv_get(device_id, CA_PHY_TYPE_0, (void**)&p_eth_phy_dev[phy_addr])) {
                    p_eth_phy_dev[phy_addr] = NULL;
                    ca_printf("ca-ne: !!!No driver support for PHY at addr %u\n", phy_addr);
                    return CA_E_NOT_SUPPORT;
                }
				ca_printf("ca-ne: detect Eth PHY MVL88x3310 at PHY addr %u\n", phy_addr);
                break;
            default:
                p_eth_phy_dev[phy_addr] = NULL;
                ca_printf("ca-ne: !!!No driver support for PHY at addr %u\n", phy_addr);
                return CA_E_NOT_SUPPORT;
        }
	} else if ( phy_oui == PHY_OUI_AQR_G2 ) { /* Aquantia 10G Ethernet PHY */
		switch (phy_model) {
			case PHY_MODEL_AQR107:
				if (cap_phy_drv_get(device_id, CA_PHY_TYPE_1, (void**)&p_eth_phy_dev[phy_addr])) {
                    p_eth_phy_dev[phy_addr] = NULL;
                    ca_printf("ca-ne: !!!No driver support for PHY at addr %u\n", phy_addr);
                    return CA_E_NOT_SUPPORT;
                }
				ca_printf("ca-ne: detect Eth PHY AQR107 at PHY addr %u\n", phy_addr);
                break;
			default:
				p_eth_phy_dev[phy_addr] = NULL;
				ca_printf("ca-ne: !!!No driver support for PHY at addr %u\n", phy_addr);
				return CA_E_NOT_SUPPORT;
		}
	} else if (phy_oui == PHY_OUI_AQR_G4) { /* Aquantia Gen4-14nm 10G Ethernet PHY */
		switch (phy_model) {
			case PHY_MODEL_AQR113:
				if (cap_phy_drv_get(device_id, CA_PHY_TYPE_2, (void **)&p_eth_phy_dev[phy_addr])) {
					p_eth_phy_dev[phy_addr] = NULL;
					ca_printf("ca-ne: !!!cap_phy_drv_get() failed for PHY at addr %u\n", phy_addr);
					break;
				}
				ca_printf("ca-ne: detect Eth PHY AQR113 at PHY addr %u\n", phy_addr);
				break;
			default:
				p_eth_phy_dev[phy_addr] = NULL;
				ca_printf("ca-ne: !!!No driver support for AQR PHY at addr %u\n", phy_addr);
				return CA_E_NOT_SUPPORT;
		}
	} else if (phy_oui == PHY_OUI_INTL) { /* Intel 2.5G Ethernet PHY */
		switch (phy_model) {
			case PHY_MODEL_INTL212B:
				p_eth_phy_dev[phy_addr] = &__phy_intl_212b_dev;
				ca_printf("ca-ne: detect Eth PHY INTL212B at PHY addr %u\n", phy_addr);
				break;
			case PHY_MODEL_INTL241:
                                p_eth_phy_dev[phy_addr] = &__phy_intl_gpy241_dev;
                                ca_printf("ca-ne: detect Eth PHY INTL241 at PHY addr %u\n", phy_addr);
                                break;
			default:
				p_eth_phy_dev[phy_addr] = NULL;
				ca_printf("ca-ne: !!!No driver support for AQR PHY at addr %u\n", phy_addr);
				return CA_E_NOT_SUPPORT;
		}
	} else {
        ca_printf("ca-ne: !!!No driver support for PHY at addr %u\n", phy_addr);
        return CA_E_NOT_SUPPORT;
    }

    if (p_eth_phy_dev[phy_addr] && p_eth_phy_dev[phy_addr]->drv->init) {
	ca_uint32_t clock = __MDIO_CLOCK_DEF;

	printk("%s: phy_addr=%d, p_eth_phy_dev[phy_addr]->drv->init=0x%p\n", __func__, phy_addr, p_eth_phy_dev[phy_addr]->drv->init);

	/* set MDIO speed to 15Mhz for AQR firmware download */
	if (phy_oui == PHY_OUI_AQR_G2 ||  phy_oui == PHY_OUI_AQR_G4) {
		aal_mdio_speed_get(0, phy_addr, &clock);
		aal_mdio_speed_set(0, phy_addr, 15000);
		mdelay(1);
	}

        p_eth_phy_dev[phy_addr]->drv->init(phy_addr);

	if (phy_oui == PHY_OUI_AQR_G2 ||  phy_oui == PHY_OUI_AQR_G4) {
		aal_mdio_speed_set(0, phy_addr, clock);
		mdelay(1);
	}
    }

    return CA_E_OK;

}

#ifndef CONFIG_CORTINA_BOARD_FPGA


#define __FOR_ALL_INTERNAL_PHY_DO(phy_addr) \
    for (phy_addr = 4; phy_addr > 0; phy_addr--)

ca_status_t
__gphy_prof_apply(
	ca_uint32_t             gphy_id,
	aal_intrnl_gphy_init_t* gphy_prof)
{
	ca_uint32_t i     = 0;
	ca_uint32_t p_msk, oper, reg,
		    d_msk, data, tmp = 0;
	ca_uint8_t timeout = 10;

	if(!gphy_prof) {
		return CA_E_ERROR;
	}

	for(i = 0;; i++){
		p_msk = gphy_prof[i].port_mask;

		if(p_msk == 0) {
			break;
		}

		if(((1 << gphy_id) & p_msk) == 0) {
			continue;
		}

		oper  = gphy_prof[i].op;
		reg   = gphy_prof[i].reg;
		d_msk = gphy_prof[i].msk;
		data  = gphy_prof[i].data;

		if (oper == 0) {
			while (timeout--) {
			tmp = ASIC_PHY_MDIO_READ(gphy_id,reg);
				if ((tmp & d_msk) == (data & d_msk)){
					break;
				}
			}
			if (!timeout) {
				ca_printf("ca-ne: Error!!! intergrated %s phy %d reg %u = %#x, Expect data %#x (msk %#x)\r\n",
						"Read", gphy_id, reg, tmp, data, d_msk);
			}
		} else {
			ASIC_PHY_MDIO_WRITE(gphy_id,reg,data);
        ca_mdelay(1);
			tmp = ASIC_PHY_MDIO_READ(gphy_id,reg);
		}

		__PHY_DBG(
			"ca-ne: intergrated %s phy %d reg %u = %#x (msk %#x)\r\n",
			(oper ? "Write" : "Read"),gphy_id,reg,tmp,d_msk);
	}
	return CA_E_OK;
}

extern aal_intrnl_gphy_init_t gphy_init_disable_rcode[];
static ca_uint8_t dgac_lb_dn_up = 0;

#define AAL_PHY_CHIP_REVISION_A  'A'
static ca_uint32_t aal_phy_get_chip_revision(void)
{
        struct ca_soc_data      data;

        ca_soc_data_get(&data);
        printk("%s: data.chip_revision=%c\n", __func__, data.chip_revision);
        return data.chip_revision;
}

#if defined(CONFIG_NE_PHY_CALIBRATION)
#define PHY_K_PORT_NUM 4
#define GPHY_PATCH_TIMEOUT	100
static ca_phy_k_t phy_k_data[PHY_K_PORT_NUM];

/* for RC calibration short cable CRC error issue */
static void aal_internal_phy_short_cable_crc_patch(void)
{
	ca_uint8_t  phy_addr;
	ca_uint16_t data;
	int timeout = GPHY_PATCH_TIMEOUT;

	__FOR_ALL_INTERNAL_PHY_DO(phy_addr) {

		printk("%s: phy_k_data[%d].rc_cal_len=0x%x\n", __func__, phy_addr-1, phy_k_data[phy_addr-1].rc_cal_len);

		/* do not do the patch if no calibration data exists */
		if (phy_k_data[phy_addr-1].rc_cal_len == 0) {
			continue;
		}
		printk("%s: phy_addr=%d\n", __func__, phy_addr);
		printk("%s: Do patch short_len/rlen_h/l, long_len/rlen_h/l, threshold\n", __func__);
		aal_mdio_write(0, 0, phy_addr, 0x1b, 0, 0x87f6);					/* patch_updrc_70m, sram address */
		aal_mdio_write(0, 0, phy_addr, 0x1c, 0, 0x0046);					/* patch_updrc_70m, sram data */
		aal_mdio_write(0, 0, phy_addr, 0x1b, 0, 0x87f8);					/* patch_long_len_h/l, sram address */
		aal_mdio_write(0, 0, phy_addr, 0x1c, 0, phy_k_data[phy_addr-1].rc_cal_len);	/* patch_long_len_h/l, sram data */
		aal_mdio_write(0, 0, phy_addr, 0x1b, 0, 0x87fa);                                 /* patch_long_rlen_h/l, sram address */
		aal_mdio_write(0, 0, phy_addr, 0x1c, 0, phy_k_data[phy_addr-1].rc_cal_len);      /* patch_long_rlen_h/l, sram data */
		aal_mdio_write(0, 0, phy_addr, 0x1b, 0, 0x87fc);                                 /* patch_short_len_h/l, sram address */
		aal_mdio_write(0, 0, phy_addr, 0x1c, 0, phy_k_data[phy_addr-1].rc_cal_len + 0x3333);  /* patch_short_len_h/l, sram data */
		aal_mdio_write(0, 0, phy_addr, 0x1b, 0, 0x87fe);                                 /* patch_short_len_h/l, sram address */
		aal_mdio_write(0, 0, phy_addr, 0x1c, 0, phy_k_data[phy_addr-1].rc_cal_len);  /* patch_short_len_h/l, sram data */
	}
	__FOR_ALL_INTERNAL_PHY_DO(phy_addr) {

		/* do not do the patch if no calibration data exists */
		if (phy_k_data[phy_addr-1].rc_cal_len == 0) {
			continue;
		}

		printk("%s: phy_addr=%d\n", __func__, phy_addr);
		printk("%s: Set patch request/lock flow\n", __func__);

		aal_mdio_write(0, 0, phy_addr, 0x1f, 0, 0x0a42);         	/* polling phy_status = 0x03 */
		timeout = GPHY_PATCH_TIMEOUT;
		while (timeout--) {
			aal_mdio_read(0, 0, phy_addr, 0x10, 0, &data);         	/* polling page 0x0a42 reg.16[1:0] = 2'b11 */
			if ((data & 0x3) == 0x3)
				break;
		}
		if (timeout == 0) {
			printk("%s: polling phy_status timeout!!\n", __func__);
		}

		aal_mdio_write(0, 0, phy_addr, 0x1f, 0, 0x0b82);         /* set patch request (0xb820[4] = 1) */
		aal_mdio_write(0, 0, phy_addr, 0x10, 0, 0x0010);         /* write page 0x0b82 reg.16[15:0] = 15'h0010 */

		aal_mdio_write(0, 0, phy_addr, 0x1f, 0, 0x0b80);         /* polling patch rdy = 1 (0xb800[6] = 1) */
		timeout = GPHY_PATCH_TIMEOUT;
		while (timeout--) {
			aal_mdio_read(0, 0, phy_addr, 0x10, 0, &data);         /* polling page 0x0a42 reg.16[6] = 1'b1 */
			if (data & 0x40)
				break;
		}
		if (timeout == 0) {
			printk("%s: polling pacth ready timeout!!\n", __func__);
		}

		aal_mdio_write(0, 0, phy_addr, 0x1b, 0, 0x8028);         /* set patch_key to SRAM (W 27 0x8028, W 28 0x6200) */
		aal_mdio_write(0, 0, phy_addr, 0x1c, 0, 0x6200);         /* write SRAM addr.0x8028 data 0x6200 */
		aal_mdio_write(0, 0, phy_addr, 0x1f, 0, 0x0b82);         /* set patch_lock = 1 (W 31 0xb82e, W 23 0x0001) */
		aal_mdio_write(0, 0, phy_addr, 0x17, 0, 0x0001);         /* write page 0xb82 reg.23 = 15'h0001 */

		/* indirect access sram patch data */
		printk("%s: do indirect access sram patch data\n", __func__);
		__gphy_prof_apply(phy_addr, &gphy_init_sram_data[0]);

		printk("%s: set patch clear/release flow\n", __func__);
		aal_mdio_write(0, 0, phy_addr, 0x1b, 0, 0x8028);         /* clear patch key (W 27 0x8028, W 28 0x0000) */
		aal_mdio_write(0, 0, phy_addr, 0x1c, 0, 0x0000);         /* write SRAM addr.0x8028 data 0x0000 */
		aal_mdio_write(0, 0, phy_addr, 0x1f, 0, 0x0b82);         /* clear patch_lock = 1 (W 31 0xb82e, W 23 0x0000) */
		aal_mdio_write(0, 0, phy_addr, 0x17, 0, 0x0000);         /* write page 0xb82 reg.23[15:0] = 15'h0000 */
		aal_mdio_write(0, 0, phy_addr, 0x1f, 0, 0x0b82);         /* release patch request (0xb820[4] = 0) */
		aal_mdio_write(0, 0, phy_addr, 0x10, 0, 0x0000);         /* write page 0xb82 reg.16[15:0] = 15'h0000 */
		aal_mdio_write(0, 0, phy_addr, 0x1f, 0, 0x0b80);         /* polling patch rdy = 0 (0xb800[6] = 0) */

		timeout = GPHY_PATCH_TIMEOUT;
		while (timeout--) {
			aal_mdio_read(0, 0, phy_addr, 0x10, 0, &data);         /* polling page 0x0b80 reg.16[6] = 1'b0 */
			if ((data & 0x40) == 0)
				break;
		}
		if (timeout == 0) {
            printk("%s: polling patch ready timeout!!\n", __func__);
        }
	}
}
#endif

ca_status_t aal_internal_phy_init(ca_device_id_t  device_id, struct device *dev)
{
	ca_uint8_t  phy_addr;
	ca_uint32_t i, ret = 0;
	ca_uint32_t chip_revision = AAL_PHY_CHIP_REVISION_A;
	aal_intrnl_gphy_init_t **p_gphy_init_tbl;
	unsigned long data;
	ca_phy_param_t phy_param;

	ca_printf("ca-ne: init intergrated PHY start\r\n");

#if defined(CONFIG_NE_PHY_CALIBRATION)
	ret = __phy_param_load(dev, &phy_param);
	if (ret != 0) {
		ca_printf("ca-ne: load phy param failed!!\n");
		return ret;
	}
#endif

	chip_revision = aal_phy_get_chip_revision();

	/* use different table for GPHY initialization according to bit "gdac_lb_dn_up" */
    if (dgac_lb_dn_up) {
		if (chip_revision == AAL_PHY_CHIP_REVISION_A) {
			p_gphy_init_tbl = gphy_init_tbl_RL6562A;
		}
		else {
			p_gphy_init_tbl = gphy_init_tbl_RL6562B;
		}
    }
    else {
		if (chip_revision == AAL_PHY_CHIP_REVISION_A) {
			p_gphy_init_tbl = gphy_init_tbl_0_RL6562A;
		}
		else {
			p_gphy_init_tbl = gphy_init_tbl_0_RL6562B;
		}
    }

	for(i = 0; p_gphy_init_tbl[i]; i++){
#if defined(CONFIG_NE_PHY_CALIBRATION)
		printk("%s: p_gphy_init_tbl[%d]=0x%p, gphy_init_4=0x%p\n", __func__,  i, p_gphy_init_tbl[i], gphy_init_4);
		if (p_gphy_init_tbl[i] == gphy_init_4) {
			aal_internal_phy_short_cable_crc_patch();
			ca_mdelay(1);
		}
#endif

		__FOR_ALL_INTERNAL_PHY_DO(phy_addr) {
			__gphy_prof_apply(phy_addr, p_gphy_init_tbl[i]);
		}
        ca_mdelay(1);
#if defined(CONFIG_NE_PHY_CALIBRATION)
		/* do the phy cal. after gphy_init_3 */
		if (p_gphy_init_tbl[i] == gphy_init_3) {
			phy_cal_load(dev, &phy_param);
		}
#endif
    }

	__FOR_ALL_INTERNAL_PHY_DO(phy_addr) {
		/* GPHY EEE enable/disable, page 0xA43 reg.25[5] */
		ASIC_PHY_MDIO_WRITE(phy_addr, 31, 0xa43);
		data = ASIC_PHY_MDIO_READ(phy_addr, 25);
		printk("%s: phy_addr=%d, orig page 0xA43 reg 25=0x%lx\n", __func__, phy_addr, data);

		if (g_phy_eee_enable) {
			set_bit(5, &data);
			printk("%s: phy_addr=%d, after set bit 5, page 0xA43 reg 25=0x%lx\n", __func__, phy_addr, data);
		}
		else {
			clear_bit(5, &data);
			printk("%s: phy_addr=%d, after clear bit 5, page 0xA43 reg 25=0x%lx\n", __func__, phy_addr, data);
		}
		ASIC_PHY_MDIO_WRITE(phy_addr, 25, data);

    /* Recover to Page0 */
	ASIC_PHY_MDIO_WRITE(phy_addr,31,0xa40);
	}

    ca_printf("ca-ne: init intergrated PHY OK\r\n");
    return CA_E_OK;
}

#endif /* CONFIG_CORTINA_BOARD_FPGA */

ca_status_t  aal_eth_phy_reset(
		ca_device_id_t  device_id,
    ca_uint8_t   phy_addr)
{
    if (phy_addr < ETH_PHY_NUM_MAX && p_eth_phy_dev[phy_addr] &&  p_eth_phy_dev[phy_addr]->drv->reset)
        return p_eth_phy_dev[phy_addr]->drv->reset(phy_addr);

    return CA_E_NOT_SUPPORT;
}

ca_status_t  aal_eth_phy_reset_get(
        ca_device_id_t  device_id,
        ca_uint8_t   phy_addr)
{
    return CA_E_OK;
}

ca_status_t  aal_eth_phy_reset_set(
        ca_device_id_t  device_id,
        ca_uint8_t   phy_addr)
{
    return aal_eth_phy_reset(device_id, phy_addr);
}

ca_status_t  aal_eth_phy_auto_neg_restart(
    ca_device_id_t  device_id,
    ca_uint8_t   phy_addr)
{
    if (phy_addr < ETH_PHY_NUM_MAX && p_eth_phy_dev[phy_addr] && p_eth_phy_dev[phy_addr]->drv->auto_neg_restart)
        return p_eth_phy_dev[phy_addr]->drv->auto_neg_restart(phy_addr);

    return CA_E_NOT_SUPPORT;
}

ca_status_t  aal_eth_phy_power_set(
    ca_device_id_t  device_id,
    ca_uint8_t   phy_addr,
    ca_boolean_t power_up)
{
    ca_status_t ret = CA_E_OK;

    if (phy_addr < ETH_PHY_NUM_MAX && p_eth_phy_dev[phy_addr] && p_eth_phy_dev[phy_addr]->drv->power_set)
        ret = p_eth_phy_dev[phy_addr]->drv->power_set(phy_addr, power_up);
    else
        return CA_E_NOT_SUPPORT;


    if (power_up) {
        __DELAY_MS(100);
    } else {
        __DELAY_MS(50);
    }

    return ret;
}

ca_status_t  aal_eth_phy_power_get(
    ca_device_id_t   device_id,
    ca_uint8_t    phy_addr,
    ca_boolean_t *power_up)
{
    if (phy_addr < ETH_PHY_NUM_MAX && p_eth_phy_dev[phy_addr] && p_eth_phy_dev[phy_addr]->drv->power_get)
        return p_eth_phy_dev[phy_addr]->drv->power_get(phy_addr, power_up);

    return CA_E_NOT_SUPPORT;
}

ca_status_t  aal_eth_phy_auto_neg_set(
    ca_device_id_t   device_id,
    ca_uint8_t    phy_addr,
    ca_boolean_t  enable)
{
    if (phy_addr < ETH_PHY_NUM_MAX && p_eth_phy_dev[phy_addr] && p_eth_phy_dev[phy_addr]->drv->auto_neg_set)
        return p_eth_phy_dev[phy_addr]->drv->auto_neg_set(phy_addr, enable);

    return CA_E_NOT_SUPPORT;
}

ca_status_t  aal_eth_phy_auto_neg_get(
    ca_device_id_t   device_id,
    ca_uint8_t    phy_addr,
    ca_boolean_t *enable)
{
    if (phy_addr < ETH_PHY_NUM_MAX && p_eth_phy_dev[phy_addr] && p_eth_phy_dev[phy_addr]->drv->auto_neg_get)
        return p_eth_phy_dev[phy_addr]->drv->auto_neg_get(phy_addr, enable);

    return CA_E_NOT_SUPPORT;
}

ca_status_t  aal_eth_phy_ability_adv_set(
    ca_device_id_t   device_id,
    ca_uint8_t    phy_addr,
    aal_phy_autoneg_adv_t adv)
{
    if (phy_addr < ETH_PHY_NUM_MAX && p_eth_phy_dev[phy_addr] && p_eth_phy_dev[phy_addr]->drv->ability_adv_set)
        return p_eth_phy_dev[phy_addr]->drv->ability_adv_set(phy_addr, adv);

    return CA_E_NOT_SUPPORT;
}

ca_status_t  aal_eth_phy_ability_adv_get(
    ca_device_id_t   device_id,
    ca_uint8_t    phy_addr,
    aal_phy_autoneg_adv_t *adv)
{

    if (phy_addr < ETH_PHY_NUM_MAX && p_eth_phy_dev[phy_addr] && p_eth_phy_dev[phy_addr]->drv->ability_adv_get)
        return p_eth_phy_dev[phy_addr]->drv->ability_adv_get(phy_addr, adv);

    return CA_E_NOT_SUPPORT;
}

ca_status_t  aal_eth_phy_partner_ability_adv_get(
    ca_device_id_t   device_id,
    ca_uint8_t    phy_addr,
    aal_phy_autoneg_adv_t *adv)
{
    if (phy_addr < ETH_PHY_NUM_MAX && p_eth_phy_dev[phy_addr] && p_eth_phy_dev[phy_addr]->drv->partner_ability_adv_get)
        return p_eth_phy_dev[phy_addr]->drv->partner_ability_adv_get(phy_addr, adv);

    return CA_E_NOT_SUPPORT;
}

ca_status_t  aal_eth_phy_pcs_state_get(
    ca_device_id_t   device_id,
    ca_uint8_t    phy_addr,
    ca_uint8_t *pcs_state)
{
    if (__PHY_IS_INTERNAL(phy_addr))
        return __eth_phy_pcs_state_get(phy_addr, pcs_state);

    return CA_E_NOT_SUPPORT;
}

ca_status_t  aal_eth_phy_link_status_get(
    ca_device_id_t   device_id,
    ca_uint8_t    phy_addr,
    aal_phy_link_status_t *link_status)
{
    if (phy_addr < ETH_PHY_NUM_MAX && p_eth_phy_dev[phy_addr] && p_eth_phy_dev[phy_addr]->drv->link_status_get) {
        return p_eth_phy_dev[phy_addr]->drv->link_status_get(phy_addr, link_status);
   }

    return CA_E_NOT_SUPPORT;
}

ca_status_t  aal_eth_phy_speed_set(
    ca_device_id_t   device_id,
    ca_uint8_t    phy_addr,
    aal_phy_speed_mode_t speed)
{
    if (phy_addr < ETH_PHY_NUM_MAX && p_eth_phy_dev[phy_addr] && p_eth_phy_dev[phy_addr]->drv->speed_set)
        return p_eth_phy_dev[phy_addr]->drv->speed_set(phy_addr, speed);

    return CA_E_NOT_SUPPORT;
}

ca_status_t  aal_eth_phy_speed_get(
    ca_device_id_t   device_id,
    ca_uint8_t    phy_addr,
    aal_phy_speed_mode_t *speed)
{
    if (phy_addr < ETH_PHY_NUM_MAX && p_eth_phy_dev[phy_addr] && p_eth_phy_dev[phy_addr]->drv->speed_get)
        return p_eth_phy_dev[phy_addr]->drv->speed_get(phy_addr, speed);

    return CA_E_NOT_SUPPORT;
}

ca_status_t  aal_eth_phy_duplex_set(
    ca_device_id_t   device_id,
    ca_uint8_t    phy_addr,
    ca_boolean_t  is_full)
{
    if (phy_addr < ETH_PHY_NUM_MAX && p_eth_phy_dev[phy_addr] && p_eth_phy_dev[phy_addr]->drv->duplex_set)
        return p_eth_phy_dev[phy_addr]->drv->duplex_set(phy_addr, is_full);

    return CA_E_NOT_SUPPORT;
}

ca_status_t  aal_eth_phy_duplex_get(
    ca_device_id_t   device_id,
    ca_uint8_t    phy_addr,
    ca_boolean_t *is_full)
{
    if (phy_addr < ETH_PHY_NUM_MAX && p_eth_phy_dev[phy_addr] && p_eth_phy_dev[phy_addr]->drv->duplex_get)
        return p_eth_phy_dev[phy_addr]->drv->duplex_get(phy_addr, is_full);

    return CA_E_NOT_SUPPORT;
}

ca_status_t  aal_eth_phy_flow_ctrl_set(
    ca_device_id_t   device_id,
    ca_uint8_t    phy_addr,
    ca_boolean_t  enable)
{
    if (phy_addr < ETH_PHY_NUM_MAX && p_eth_phy_dev[phy_addr] && p_eth_phy_dev[phy_addr]->drv->flow_ctrl_set)
        return p_eth_phy_dev[phy_addr]->drv->flow_ctrl_set(phy_addr, enable);

    return CA_E_NOT_SUPPORT;
}

ca_status_t  aal_eth_phy_flow_ctrl_get(
    ca_device_id_t    device_id,
    ca_uint8_t     phy_addr,
    ca_boolean_t  *enable)
{
    if (phy_addr < ETH_PHY_NUM_MAX && p_eth_phy_dev[phy_addr] && p_eth_phy_dev[phy_addr]->drv->flow_ctrl_get)
        return p_eth_phy_dev[phy_addr]->drv->flow_ctrl_get(phy_addr, enable);

    return CA_E_NOT_SUPPORT;
}

ca_status_t  aal_eth_phy_mdix_set(
    ca_device_id_t    device_id,
    ca_uint8_t     phy_addr,
    aal_phy_mdi_mode_t mdix_mode)
{
    if (phy_addr < ETH_PHY_NUM_MAX && p_eth_phy_dev[phy_addr])
        return p_eth_phy_dev[phy_addr]->drv->mdix_set(phy_addr, mdix_mode);

    return CA_E_NOT_SUPPORT;
}

ca_status_t  aal_eth_phy_mdix_get(
    ca_device_id_t    device_id,
    ca_uint8_t     phy_addr,
    aal_phy_mdi_mode_t *mdix_mode)
{
    if (phy_addr < ETH_PHY_NUM_MAX && p_eth_phy_dev[phy_addr] && p_eth_phy_dev[phy_addr]->drv->mdix_get)
        return p_eth_phy_dev[phy_addr]->drv->mdix_get(phy_addr, mdix_mode);

    return CA_E_NOT_SUPPORT;
}


ca_status_t  aal_eth_phy_loopback_set(
    ca_device_id_t    device_id,
    ca_uint8_t     phy_addr,
    aal_phy_lpbk_mode_t mode)
{
    if (phy_addr < ETH_PHY_NUM_MAX && p_eth_phy_dev[phy_addr] && p_eth_phy_dev[phy_addr]->drv->loopback_set)
        return p_eth_phy_dev[phy_addr]->drv->loopback_set(phy_addr, mode);

    return CA_E_NOT_SUPPORT;
}

ca_status_t  aal_eth_phy_loopback_get(
    ca_device_id_t       device_id,
    ca_uint8_t           phy_addr,
    aal_phy_lpbk_mode_t *mode)
{
    if (phy_addr < ETH_PHY_NUM_MAX && p_eth_phy_dev[phy_addr] && p_eth_phy_dev[phy_addr]->drv->loopback_get)
        return p_eth_phy_dev[phy_addr]->drv->loopback_get(phy_addr, mode);

    return CA_E_NOT_SUPPORT;
}

ca_status_t aal_eth_phy_name_get(    
    ca_device_id_t    device_id,
    ca_uint8_t        phy_addr,
    char             *name)
{
    int len;
    if (name != NULL && phy_addr < ETH_PHY_NUM_MAX && p_eth_phy_dev[phy_addr]) {
        strncpy(name, p_eth_phy_dev[phy_addr]->name, CA_AAL_PHY_NAME_LEN_MAX - 12);
	name[CA_AAL_PHY_NAME_LEN_MAX - 12] = 0;
        if (__PHY_IS_INTERNAL(phy_addr)) {
            len = strlen(name);
            memcpy(name + len, "-Internal", 9);
            name[len + 9] = 0;
        }
        return CA_E_OK;
    }
    
    return CA_E_NOT_SUPPORT;
}

ca_status_t 
aal_eth_phy_oui_get ( 
     CA_IN ca_device_id_t    device_id,
     CA_IN ca_port_id_t      aal_port,
     CA_OUT ca_uint32_t       *oui )
{
     ca_uint32_t port_id = PORT_ID(aal_port);
     phy_dev_t*  phy_dev = p_eth_phy_dev[g_phy_addr[ port_id ]];

     if ( oui && port_id < CA_NI_TOTAL_NI_PORT && phy_dev ) {
             *oui = phy_dev->oui;
             return CA_E_OK;
     }

     return CA_E_NOT_SUPPORT;
}

char *aal_eth_phy_speed_str_get(
    ca_device_id_t       device_id,
    aal_phy_speed_mode_t  phy_speed)
{
    switch(phy_speed) {
    case AAL_PHY_SPEED_10   :
        return "10M";
    case AAL_PHY_SPEED_100  :
        return "100M";
    case AAL_PHY_SPEED_1000 :
        return "1G";
    case AAL_PHY_SPEED_10000:
        return "10G";
    case AAL_PHY_SPEED_2000 :
        return "2G";
    case AAL_PHY_SPEED_2500 :
        return "2.5G";
    case AAL_PHY_SPEED_5000 :
        return "5G";
    default :
        return "Unkown";
    }
}

ca_status_t aal_eth_phy_debug_info_get(
    CA_IN   ca_device_id_t       device_id,
    CA_IN   ca_uint8_t           phy_addr)
{
    if (phy_addr < ETH_PHY_NUM_MAX && p_eth_phy_dev[phy_addr] && p_eth_phy_dev[phy_addr]->drv->debug_info_get) {
        return p_eth_phy_dev[phy_addr]->drv->debug_info_get(phy_addr);
    }

    return CA_E_OK;
}

ca_status_t aal_eth_phy_fw_upgrade_set(
    CA_IN   ca_device_id_t       device_id,
    CA_IN   ca_uint8_t           phy_addr,
    CA_IN   aal_phy_boot_mode_t  boot_mode)
{
    if (phy_addr < ETH_PHY_NUM_MAX && p_eth_phy_dev[phy_addr] && p_eth_phy_dev[phy_addr]->drv->fw_upgrade_set) {
        return p_eth_phy_dev[phy_addr]->drv->fw_upgrade_set(phy_addr, boot_mode);
    }
    return CA_E_OK;
}

ca_status_t aal_eth_phy_fw_upgrade_get(
    CA_IN   ca_device_id_t       device_id,
    CA_IN   ca_uint8_t           phy_addr,
    CA_OUT  aal_phy_boot_mode_t  *boot_mode)
{
    if (phy_addr < ETH_PHY_NUM_MAX && p_eth_phy_dev[phy_addr] && p_eth_phy_dev[phy_addr]->drv->fw_upgrade_get) {
        return p_eth_phy_dev[phy_addr]->drv->fw_upgrade_get(phy_addr, boot_mode);
    }
    return CA_E_OK;
}

ca_status_t aal_eth_phy_is_rtl8261i(
        CA_IN   ca_device_id_t       device_id,
        CA_IN   ca_uint8_t           phy_addr)
{
        phy_dev_t *phy_dev = p_eth_phy_dev[phy_addr];

        printk("%s: phy_addr=%d\n", __func__, phy_addr);
        if (phy_dev != NULL) {
                printk("%s: phy_dev->model=0x%x\n", __func__, phy_dev->model);
                if (phy_dev->model == PHY_MODEL_RTL8261I) {
                        printk("%s: It's RTL8261I..\n", __func__);
                        return CA_E_OK;
                }
        }
        return CA_E_NOT_FOUND;
}

#if defined(CONFIG_NE_PHY_CALIBRATION)

#define PHY_K_PORT_NUM 4

static int __phy_param_load(struct device *dev, ca_phy_param_t *phy_param)
{
    int ret = 0;
    struct nvmem_cell *cell = NULL;
    ca_uint32_t *buf = NULL;
    size_t len = 0;

    cell = nvmem_cell_get(dev, "param");
    ca_printf("%s: param dev=%p cell=%p\n", __func__, dev, cell);
    if (IS_ERR(cell)) {
        cell = nvmem_cell_get(dev, "phy_param");
        ca_printf("%s: phy_param dev=%p cell=%p\n", __func__, dev, cell);
    }
    if (IS_ERR(cell)) {
        if (PTR_ERR(cell) == -EPROBE_DEFER) {
            ca_printf("%s: line %d invalid cell=%p\n", __func__, __LINE__, cell);
            return PTR_ERR(cell);
        }
        return PTR_ERR(cell);
    }

    buf = (ca_uint32_t *)nvmem_cell_read(cell, &len);
    ca_printf("%s: buf=%p, len=%d\n", __func__, buf, len);
    if (IS_ERR(buf)) {
        ca_printf("%s: invalid buf=%p\n", __func__, buf);
        return PTR_ERR(buf);
    }

    if (len < sizeof(ca_phy_param_t)) {
        dev_warn(dev, "invalid calibration data for phy_param\n");
        return -EINVAL;
    }

    nvmem_cell_put(cell);
    ca_printf("%s: read phy_param buf=%p len=%d\n", __func__, buf, len);
    memcpy(phy_param, buf, len);
    if(buf)
        kfree(buf);

    if ((phy_param->sw_patch != 0) || (phy_param->gphy_cal_cmplt != 1)) {
        ca_printf("%s: !!!error: phy_param->sw_patch=%d, phy_param->gphy_cal_cmplt=%d\n", __func__, phy_param->sw_patch, phy_param->gphy_cal_cmplt);
        return -EINVAL;
    }
    dgac_lb_dn_up = phy_param->dgac_lb_dn_up;

    return ret;
}

static int phy_cal_load(struct device *dev, ca_phy_param_t *phy_param)
{
    struct nvmem_cell *cell = NULL;
    ca_uint32_t *buf = NULL;
    size_t len = 0;
    int i = 0, ret = 0;
    ca_uint8_t  phy_dev = 0;

    cell = nvmem_cell_get(dev, "calibration");
    ca_printf("%s: calibration dev=%p cell=%p\n", __func__, dev, cell);
    if (IS_ERR(cell)) {
        cell = nvmem_cell_get(dev, "calib");
        ca_printf("%s: calib dev=%p cell=%p\n", __func__, dev, cell);
    }
    if (IS_ERR(cell)) {
        if (PTR_ERR(cell) == -EPROBE_DEFER) {
            ca_printf("%s: line %d invalid cell=%p\n", __func__, __LINE__, cell);
            return PTR_ERR(cell);
        }
        return 0;
    }

    len = 0;
    buf = (ca_uint32_t *)nvmem_cell_read(cell, &len);
    if (IS_ERR(buf)) {
        ca_printf("%s: line %d invalid buf=%p\n", __func__, __LINE__, buf);
        return PTR_ERR(buf);
    }

    if (len < sizeof(phy_k_data)) {
        dev_warn(dev, "invalid calibration data for phy_k_data\n");
        ret = -EINVAL;
        goto __out;
    }

    nvmem_cell_put(cell);
    ca_printf("%s: read phy_k_data buf=%p len=%d\n", __func__, buf, len);

    memcpy(phy_k_data, buf, len > sizeof(phy_k_data) ? sizeof(phy_k_data) : len);
    if (buf)
        kfree(buf);

    for (i = 0; i < PHY_K_PORT_NUM; i++) {
        ca_printf("rc_cal_len(%d): 0x%04x\n", i, phy_k_data[i].rc_cal_len);
        ca_printf("amp_cal(%d):    0x%04x\n", i, phy_k_data[i].amp_cal);
        ca_printf("adc0_cal(%d):   0x%04x\n", i, phy_k_data[i].adc0_cal);
        ca_printf("r_cal(%d):      0x%04x\n", i, phy_k_data[i].r_cal);
        ca_printf("reserved(%d):   0x%04x\n", i, phy_k_data[i].reserved);
    }

    for (i = 0; i < PHY_K_PORT_NUM; i++) {
        ca_uint16_t adoadj, rlen_val, tapbinrx_pm, ibadj;
        
        phy_dev = __INTERNAL_PHY_MDIO_START + i;

        if (phy_param->sw_patch)
             continue;

        ca_printf("start to write eFuse data to port %d phy_addr %d\n", i, phy_dev);

        if (phy_param->en_ado_cal) {
             adoadj = phy_k_data[i].adc0_cal;
             __eth_phy_regfield_write(phy_dev, 31, 0, 16, 0xbcf);
             __eth_phy_regfield_write(phy_dev, 22, 0, 16, adoadj);
             __eth_phy_regfield_write(phy_dev, 31, 0, 16, 0);
        }

        if (phy_param->en_rc_cal) {
             rlen_val = phy_k_data[i].rc_cal_len;
             __eth_phy_regfield_write(phy_dev, 31, 0, 16, 0xbcd);
#if 0 /* This part is different from CA's trunk - Removed and use A/B version patch */
{
            ca_uint32_t chip_revision = AAL_PHY_CHIP_REVISION_A;

            chip_revision = aal_phy_get_chip_revision();
            if (chip_revision == AAL_PHY_CHIP_REVISION_A) {
                if (rlen_val >= 0xdddd) {
                    __eth_phy_regfield_write(phy_dev, 22, 0, 16, 0xffff);
                    __eth_phy_regfield_write(phy_dev, 23, 0, 16, 0xffff);
                }
                else {
                    __eth_phy_regfield_write(phy_dev, 22, 0, 16, rlen_val + 0x3333); /* CN2 asks us to add 3 to each 4 channels */
                    __eth_phy_regfield_write(phy_dev, 23, 0, 16, rlen_val + 0x3333); /* CN2 asks us to add 3 to each 4 channels */
                }
            }
            else {
                 __eth_phy_regfield_write(phy_dev, 22, 0, 16, rlen_val);
                 __eth_phy_regfield_write(phy_dev, 23, 0, 16, rlen_val);
            }
}
#else
             __eth_phy_regfield_write(phy_dev, 22, 0, 16, rlen_val);
             __eth_phy_regfield_write(phy_dev, 23, 0, 16, rlen_val);
#endif
             __eth_phy_regfield_write(phy_dev, 31, 0, 16, 0);
        }

        if (phy_param->en_r_cal) {
             tapbinrx_pm = phy_k_data[i].r_cal;
             tapbinrx_pm |= (tapbinrx_pm << 4) | (tapbinrx_pm << 8) | (tapbinrx_pm << 12);
             __eth_phy_regfield_write(phy_dev, 31, 0, 16, 0xbce);
             __eth_phy_regfield_write(phy_dev, 16, 0, 16, tapbinrx_pm);
             __eth_phy_regfield_write(phy_dev, 17, 0, 16, tapbinrx_pm);
             __eth_phy_regfield_write(phy_dev, 31, 0, 16, 0);
        }

        if (phy_param->en_amp_cal) {
             ibadj = phy_k_data[i].amp_cal;
             //ibadj = ibadj | (ibadj << 4) | (ibadj << 8) | (ibadj << 12);
             __eth_phy_regfield_write(phy_dev, 31, 0, 16, 0x0bca);
             __eth_phy_regfield_write(phy_dev, 22, 0, 16, ibadj);
             __eth_phy_regfield_write(phy_dev, 31, 0, 16, 0);
        }

        if (phy_param->disable_500m) {
             __eth_phy_regfield_write(phy_dev, 31, 0, 16, 0xa4a);
             __eth_phy_regfield_write(phy_dev, 17, 8, 1, 0);
             __eth_phy_regfield_write(phy_dev, 31, 0, 16, 0);
        } else {
             __eth_phy_regfield_write(phy_dev, 31, 0, 16, 0xa4a);
             __eth_phy_regfield_write(phy_dev, 17, 8, 1, 1);
             __eth_phy_regfield_write(phy_dev, 31, 0, 16, 0);
        }
    }
__out:
    ca_printf("ca-ne: %s return %d\n", __func__, ret);

    return ret;
}
#endif


#ifdef __KERNEL__

EXPORT_SYMBOL(aal_mdio_speed_set);
EXPORT_SYMBOL(aal_mdio_speed_get);
EXPORT_SYMBOL(aal_mdio_set);
EXPORT_SYMBOL(aal_mdio_get);
EXPORT_SYMBOL(aal_eth_phy_reset);
EXPORT_SYMBOL(aal_eth_phy_auto_neg_restart);
EXPORT_SYMBOL(aal_eth_phy_power_set);
EXPORT_SYMBOL(aal_eth_phy_power_get);
EXPORT_SYMBOL(aal_eth_phy_auto_neg_set);
EXPORT_SYMBOL(aal_eth_phy_auto_neg_get);
EXPORT_SYMBOL(aal_eth_phy_ability_adv_set);
EXPORT_SYMBOL(aal_eth_phy_ability_adv_get);
EXPORT_SYMBOL(aal_eth_phy_partner_ability_adv_get);
EXPORT_SYMBOL(aal_eth_phy_link_status_get);
EXPORT_SYMBOL(aal_eth_phy_speed_set);
EXPORT_SYMBOL(aal_eth_phy_speed_get);
EXPORT_SYMBOL(aal_eth_phy_duplex_set);
EXPORT_SYMBOL(aal_eth_phy_duplex_get);
EXPORT_SYMBOL(aal_eth_phy_loopback_set);
EXPORT_SYMBOL(aal_eth_phy_loopback_get);
EXPORT_SYMBOL(aal_eth_phy_mdix_get);
EXPORT_SYMBOL(aal_eth_phy_mdix_set);
EXPORT_SYMBOL(aal_eth_phy_name_get);
EXPORT_SYMBOL(aal_eth_phy_speed_str_get);
EXPORT_SYMBOL(aal_internal_phy_init);
EXPORT_SYMBOL(aal_eth_phy_debug_info_get);
EXPORT_SYMBOL(aal_eth_phy_fw_upgrade_set);
EXPORT_SYMBOL(aal_eth_phy_fw_upgrade_get);
EXPORT_SYMBOL(aal_eth_phy_reset_get);
EXPORT_SYMBOL(aal_eth_phy_reset_set);
EXPORT_SYMBOL(aal_phy_sgmii_speed_set);
#endif
