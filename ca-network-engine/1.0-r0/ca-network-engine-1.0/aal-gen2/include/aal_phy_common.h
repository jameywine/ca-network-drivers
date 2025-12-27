#ifndef __AAL_PHY_COMMON_H__
#define __AAL_PHY_COMMON_H__

#include "ca_types.h"
#include <soc/cortina/registers.h>
#include "aal_ni_l2.h"

#define PHY_REG_MAX_LEN            16

/*Organizationally Unique Identifier (OUI) */
#define PHY_OUI_BCM5461            0x000818
#define PHY_OUI_BCM54612           0x00d897
#define PHY_OUI_RTK                0x000732
#define PHY_OUI_VTS                0x0001c1
#define PHY_OUI_AR                 0x001374
#define PHY_OUI_MVL                0x000ac2
#define PHY_OUI_AQR_G2             0x00e86d
#define PHY_OUI_AQR_G4             0x0070c7
#define PHY_OUI_INTL               0x00f277

/*Manufacturer's Model Number  */
#define PHY_MODEL_BCM5461          0x000c
#define PHY_MODEL_BCM54612         0x0026
#define PHY_MODEL_RTL8211E         0x0010
#define PHY_MODEL_RTL8211          0x0011
#define PHY_MODEL_RTL8211_ASIC     0x0018
#define PHY_MODEL_RTL8201F         0x0001
#define PHY_MODEL_RTL8214          0x0026
#define PHY_MODEL_RTL8214C         0x0014
#define PHY_MODEL_RTL8226B         0x0004
#define PHY_MODEL_RTL8261I         0x002f
#define PHY_MODEL_VTS8641          0x0003
#define PHY_MODEL_AR8305           0x0007
#define PHY_MODEL_RTL8198F         0x0008
#define PHY_MODEL_MVL88X3310       0x001a
#define PHY_MODEL_AQR107           0x000e
#define PHY_MODEL_AQR113           0x0001
#define PHY_MODEL_INTL212B         0x0020

#define ETH_PHY_NUM_MAX  32

/**************************************************************/
/*       Etherent PHY MII Standard Registers definition       */
/**************************************************************/

#define PHY_REG_CTRL                             (0)
#define PHY_REG_STATUS                           (1)
#define PHY_REG_ID_1                             (2)
#define PHY_REG_ID_2                             (3)
#define PHY_REG_AUTONEG_ADV                      (4)
#define PHY_REG_LP_ABILITY_BASE                  (5)
#define PHY_REG_AN_EXT                           (6)
#define PHY_REG_AUTONEG_NEXT_PAGE                (7)
#define PHY_REG_LP_NEXT_PAGE                     (8)
#define PHY_REG_1000BASET_CTRL                   (9)
#define PHY_REG_1000BASET_STATUS                 (10)
#define PHY_REG_RSVD1                            (11)
#define PHY_REG_RSVD2                            (12)
#define PHY_REG_RSVD3                            (13)
#define PHY_REG_RSVD4                            (14)
#define PHY_REG_1000BSET_STATUS_EXT              (15)
#define PHY_REG_SPECIFIC_STATUS                  (17)

/* Control register bits */
#define PHY_REG_CTRL_BIT_SPEED_SEL_MSB           (6)
#define PHY_REG_CTRL_BIT_COLLISTION_TEST         (7)
#define PHY_REG_CTRL_BIT_DUPLEX                  (8)
#define PHY_REG_CTRL_BIT_AN_RESTART              (9)
#define PHY_REG_CTRL_BIT_ISOLATE                 (10)
#define PHY_REG_CTRL_BIT_PWR_DOWN                (11)
#define PHY_REG_CTRL_BIT_AN_CTRL                 (12)
#define PHY_REG_CTRL_BIT_SPEED_SEL_LSB           (13)
#define PHY_REG_CTRL_BIT_LPBK                    (14)
#define PHY_REG_CTRL_BIT_RESET                   (15)


/* Status register bits */
#define PHY_REG_STATUS_BIT_EXT_CAP               (0)
#define PHY_REG_STATUS_BIT_JBRD                  (1)
#define PHY_REG_STATUS_BIT_LNK                   (2)
#define PHY_REG_STATUS_BIT_AN_CAPABLE            (3)
#define PHY_REG_STATUS_BIT_RMT_FAULT             (4)
#define PHY_REG_STATUS_BIT_AN_DONE               (5)
#define PHY_REG_STATUS_BIT_EXT_STATUS            (8)
#define PHY_REG_STATUS_BIT_100BT2_HD_SUPP        (9)
#define PHY_REG_STATUS_BIT_100BT2_FD_SUPP        (10)
#define PHY_REG_STATUS_BIT_10_HD_SUPP            (11)
#define PHY_REG_STATUS_BIT_10_FD_SUPP            (12)
#define PHY_REG_STATUS_BIT_100BX_HD_SUPP         (13)
#define PHY_REG_STATUS_BIT_100BX_FD_SUPP         (14)
#define PHY_REG_STATUS_BIT_100BT4_SUPP           (15)

/* Advertisement control register bits */
#define PHY_REG_AN_ADVR_BIT_CSMA                 (0)
#define PHY_REG_AN_ADVR_BIT_10BT_HD              (5)
#define PHY_REG_AN_ADVR_BIT_10BT_FD              (6)
#define PHY_REG_AN_ADVR_BIT_100BX_HD             (7)
#define PHY_REG_AN_ADVR_BIT_100BX_FD             (8)
#define PHY_REG_AN_ADVR_BIT_100BT4_CAP           (9)
#define PHY_REG_AN_ADVR_BIT_PAUSE_CAP            (10)
#define PHY_REG_AN_ADVR_BIT_PAUSE_ASYM           (11)
#define PHY_REG_AN_ADVR_BIT_RMT_FAULT            (13)
#define PHY_REG_AN_ADVR_BIT_NPAGE                (15)

/* Link partner ability register bits */
#define PHY_REG_LP_ABLITY_BIT_10BT_HD            (5)
#define PHY_REG_LP_ABLITY_BIT_10BT_FD            (6)
#define PHY_REG_LP_ABLITY_BIT_100BX_HD           (7)
#define PHY_REG_LP_ABLITY_BIT_100BX_FD           (8)
#define PHY_REG_LP_ABLITY_BIT_100BT4_CAP         (9)
#define PHY_REG_LP_ABLITY_BIT_PAUSE_CAP          (10)
#define PHY_REG_LP_ABLITY_BIT_PAUSE_ASYM         (11)
#define PHY_REG_LP_ABLITY_BIT_RESV               (12)
#define PHY_REG_LP_ABLITY_BIT_RMT_FAULT          (13)
#define PHY_REG_LP_ABLITY_BIT_LP_ACK             (14)
#define PHY_REG_LP_ABLITY_BIT_NP                 (15)

/* Auto-negotiation Expansion register bits */
 #define PHY_REG_AN_EXT_BIT_LP_AN_CAP            (0)
 #define PHY_REG_AN_EXT_BIT_LP_NP_RX             (1)
 #define PHY_REG_AN_EXT_BIT_NP_CAP               (2)
 #define PHY_REG_AN_EXT_BIT_LP_NP_CAP            (3)
 #define PHY_REG_AN_EXT_BIT_P_FAULT              (4)

/* 1000BASE-T Control register bits */
#define PHY_REG_1000BT_CTRL_BIT_ADVR_1000_HD     (8)
#define PHY_REG_1000BT_CTRL_BIT_ADVR_1000_FD     (9)
#define PHY_REG_1000BT_CTRL_BIT_MASTER_CFG       (10)
#define PHY_REG_1000BT_CTRL_BIT_MMODE_CFG_ENBL   (11)

/* 1000BASE-T Status register bits */
#define PHY_REG_1000BT_STATUS_BIT_LP_1000_HD     (10)
#define PHY_REG_1000BT_STATUS_BIT_LP_1000_FD     (11)
#define PHY_REG_1000BT_STATUS_BIT_RMTRX_OK       (12)
#define PHY_REG_1000BT_STATUS_BIT_LCLRX_OK       (13)

/* Interrupts Definitions */
#define PHY_INTR_LINK_CHANGE           0x0001 /* Link Change Interrupt   */
#define PHY_INTR_SPEED_CHANGE          0x0002 /* Speed Change Interrupt  */
#define PHY_INTR_DUPLEX_CHANGE         0x0004 /* Duplex Change Interrupt */
#define PHY_INTR_AN_DONE               0x0008 /* AN Done Interrupt       */
#define PHY_INTR_AN_FAIL               0x0010 /* AN Fail Interrupt       */

//Register 13================================================================
//  Bits   |  R/W  | Default |   DESC
//---------+-------+---------+----------------------------------------------
//[15:14]  |   WO  |00       | Function Code, detail is as following:
//         |       |         | 00: Address
//         |       |         | 01: Data with no post increment
//         |       |         | 10: Data with post increment on reads and writes
//         |       |         | 11: Data with post increment on writes only
//[13:05]  | RO    |000000000|  Reserved.
//[04:00]  | WO    |0        |  Device Address.
//============================================================================
#define PHY_REG_MACR          13 // for MMD access
#define PHY_REG_MAADR         14 // for MMD content W/R

//Register 14=================================================================
//  Bits   |  R/W  | Default   |   DESC
//---------+-------+-----------+----------------------------------------------
//[15:0]   | RW    | 0         | -If MMD Function == 0, means register address
//         |       |           | -If MMD Function != 0, means register data
//============================================================================

#define MMD_FUNC_ADDR          0
#define MMD_FUNC_DATA_NO_INC   1
#define MMD_FUNC_DATA_INC_RW   2
#define MMD_FUNC_DATA_INC_WO   3
#define MAKE_MMD(fcode, mmddev) ((((fcode)&0x3)<<14)|((mmddev) &0x1f))

#define __INTERNAL_PHY_MDIO_START 1
#define __INTERNAL_PHY_MDIO_END   4

#if defined(CONFIG_CORTINA_BOARD_FPGA)
#define __PHY_IS_INTERNAL(addr)        0
#else
#define __PHY_IS_INTERNAL(addr) ((addr) >= __INTERNAL_PHY_MDIO_START && (addr) <= __INTERNAL_PHY_MDIO_END)
#endif
#define __MDIO_MAX_ADDR      32
#define __PHY_IS_XGPHY(addr) (g_mdio_drv.is_xgphy[addr])
/* MDC clock frequency */
#define __MDIO_CLOCK_MIN     (1)
#define __MDIO_CLOCK_MAX     (20000)
#define __MDIO_CLOCK_DEF     (4000)

#define __PER_REG_READ(dev,addr)         CA_PER_MDIO_REG_READ(addr)
#define __PER_REG_WRITE(dev,addr,data)   CA_PER_MDIO_REG_WRITE(data, addr)

#define __DELAY_US(usecs)      ca_udelay(usecs)
#define __DELAY_MS(msecs)      ca_mdelay(msecs)


#define __PHY_DBG(fmt,...)  do {\
                                if (ca_aal_debug & AAL_DBG_PHY)\
                                    ca_printf("%s():"fmt, __func__,##__VA_ARGS__);\
                            }while(0)

#define __MDIO_DBG(fmt,...)  do {\
                                if (ca_aal_debug & AAL_DBG_MDIO)\
                                    ca_printf("%s():"fmt, __func__,##__VA_ARGS__);\
                            }while(0)

#define ASIC_PHY_REG_BASE                0xF4339000
#define ASIC_PHY_MDIO_READ(phy,reg)      \
    CA_NE_PHY_REG_READ(ASIC_PHY_REG_BASE+(((phy)&0x1F)<<7)+(((reg)&0x1F)<<2))
#define ASIC_PHY_MDIO_WRITE(phy,reg,data) \
    CA_NE_PHY_REG_WRITE(data,ASIC_PHY_REG_BASE+(((phy)&0x1F)<<7)+(((reg)&0x1F)<<2))

#define AAL_MDIO_LOCK(device_id)        ca_spin_lock(g_mdio_drv.aal_mdio_lock)
#define AAL_MDIO_UNLOCK(device_id)      ca_spin_unlock(g_mdio_drv.aal_mdio_lock)

/* Ethernet PHY driver object */
typedef struct {
    ca_status_t (*init)(ca_uint8_t);
    ca_status_t (*reset)(ca_uint8_t );
    ca_status_t (*auto_neg_restart)(ca_uint8_t );
    ca_status_t (*power_set)(ca_uint8_t, ca_boolean_t );
    ca_status_t (*power_get)(ca_uint8_t, ca_boolean_t*);
    ca_status_t (*auto_neg_set)(ca_uint8_t, ca_boolean_t );
    ca_status_t (*auto_neg_get)(ca_uint8_t, ca_boolean_t*);
    ca_status_t (*ability_adv_set)(ca_uint8_t, aal_phy_autoneg_adv_t );
    ca_status_t (*ability_adv_get)(ca_uint8_t, aal_phy_autoneg_adv_t*);
    ca_status_t (*partner_ability_adv_get)(ca_uint8_t, aal_phy_autoneg_adv_t*);
    ca_status_t (*link_status_get)(ca_uint8_t, aal_phy_link_status_t* );
    ca_status_t (*speed_set)(ca_uint8_t, aal_phy_speed_mode_t );
    ca_status_t (*speed_get)(ca_uint8_t, aal_phy_speed_mode_t*);
    ca_status_t (*duplex_set)(ca_uint8_t, ca_boolean_t );
    ca_status_t (*duplex_get)(ca_uint8_t, ca_boolean_t*);
    ca_status_t (*flow_ctrl_set)(ca_uint8_t, ca_boolean_t );
    ca_status_t (*flow_ctrl_get)(ca_uint8_t, ca_boolean_t*);
    ca_status_t (*mdix_set)(ca_uint8_t, aal_phy_mdi_mode_t );
    ca_status_t (*mdix_get)(ca_uint8_t, aal_phy_mdi_mode_t*);
    ca_status_t (*loopback_set)(ca_uint8_t, aal_phy_lpbk_mode_t);
    ca_status_t (*loopback_get)(ca_uint8_t, aal_phy_lpbk_mode_t*);
    ca_status_t (*int_mask_all)(ca_uint8_t);
    ca_status_t (*int_en_set)(ca_uint8_t, ca_uint16_t);
    ca_status_t (*int_en_get)(ca_uint8_t, ca_uint16_t*);
    ca_status_t (*int_status_get)(ca_uint8_t, ca_uint16_t*);
    ca_status_t (*int_status_clr)(ca_uint8_t);
    ca_status_t (*debug_info_get)(ca_uint8_t);
    ca_status_t (*fw_upgrade_set)(ca_uint8_t, aal_phy_boot_mode_t);
    ca_status_t (*fw_upgrade_get)(ca_uint8_t, aal_phy_boot_mode_t*);

} phy_drv_t;

typedef struct {
    char        name[32];
    ca_uint32_t oui;
    ca_uint32_t model;
    phy_drv_t   *drv;
} phy_dev_t;

typedef struct {
	ca_uint32_t port_mask;
	ca_uint32_t op;
	ca_uint16_t reg;
	ca_uint16_t msk;
	ca_uint16_t data;
} aal_intrnl_gphy_init_t;

typedef enum aal_phy_mmd_ops_e {
	AAL_PHY_MMD_RD,
	AAL_PHY_MMD_WR,
	MAX_AAL_PHY_MMD_OPS
} aal_phy_mmd_ops_t ;

typedef struct aal_phy_reg_ops_s {
    ca_uint32_t ops;
    ca_uint32_t dev;
    ca_uint32_t reg;
    ca_uint32_t msk;
    ca_uint16_t data;
} aal_phy_reg_ops_t;

typedef struct {
        ca_uint16_t     page;
        ca_uint16_t     reg;
        ca_uint16_t     data;
} rtl8261i_top_reg_t;

extern phy_dev_t __phy_rtl_8201f_dev;
extern phy_dev_t __phy_rtl_8211_dev;
extern phy_dev_t __phy_rtl_8214_dev;
extern phy_dev_t __phy_intl_212b_dev;
extern phy_dev_t __phy_intl_gpy241_dev;
extern phy_dev_t __phy_rtl_8226b_dev;
extern phy_dev_t __phy_rtl_8261i_dev;
extern ca_uint8_t  g_phy_intf[];
extern ca_uint8_t  g_phy_addr[];
extern aal_intrnl_gphy_init_t *gphy_init_tbl_RL6562A[];
extern aal_intrnl_gphy_init_t *gphy_init_tbl_RL6562B[];
extern aal_intrnl_gphy_init_t *gphy_init_tbl_0_RL6562A[];
extern aal_intrnl_gphy_init_t *gphy_init_tbl_0_RL6562B[];
extern aal_intrnl_gphy_init_t gphy_init_3[];
extern aal_intrnl_gphy_init_t gphy_init_4[];
extern aal_intrnl_gphy_init_t gphy_init_sram_data[];

ca_status_t __eth_phy_regfield_write(ca_uint8_t phy_dev, ca_uint8_t reg, ca_uint8_t offset, ca_uint8_t length, ca_uint16_t val16);
ca_status_t __eth_phy_regfield_mask_write(ca_uint8_t phy_dev, ca_uint8_t reg, ca_uint16_t mask, ca_uint16_t val16);
ca_status_t __eth_phy_regfield_read (ca_uint8_t phy_dev, ca_uint8_t reg, ca_uint8_t offset, ca_uint8_t length, ca_uint16_t *p_val16);
ca_status_t __eth_phy_debug_info_get(ca_uint8_t phy_dev);
ca_status_t __eth_phy_reset(ca_uint8_t phy_dev);
ca_status_t __eth_phy_auto_neg_restart(ca_uint8_t phy_devv);
ca_status_t __eth_phy_power_set(ca_uint8_t phy_dev, ca_boolean_t power_up);
ca_status_t __eth_phy_power_get(ca_uint8_t phy_dev, ca_boolean_t *power_up);
ca_status_t __eth_phy_auto_neg_set(ca_uint8_t phy_dev, ca_boolean_t enable);
ca_status_t __eth_phy_auto_neg_get(ca_uint8_t phy_dev, ca_boolean_t *enable);
ca_status_t __eth_phy_ability_adv_set(ca_uint8_t phy_dev, aal_phy_autoneg_adv_t adv);
ca_status_t __eth_phy_ability_adv_get(ca_uint8_t phy_dev, aal_phy_autoneg_adv_t *adv);
ca_status_t __eth_phy_partner_ability_adv_get(ca_uint8_t phy_dev, aal_phy_autoneg_adv_t *adv);
ca_status_t __eth_phy_link_status_get(ca_uint8_t phy_dev, aal_phy_link_status_t *link_status);
ca_status_t __eth_phy_speed_set(ca_uint8_t phy_dev, aal_phy_speed_mode_t speed);
ca_status_t __eth_phy_speed_get(ca_uint8_t phy_dev, aal_phy_speed_mode_t *speed);
ca_status_t __eth_phy_duplex_set(ca_uint8_t phy_dev, ca_boolean_t is_full);
ca_status_t __eth_phy_duplex_get(ca_uint8_t phy_dev, ca_boolean_t *duplex);
ca_status_t __eth_phy_flow_ctrl_set(ca_uint8_t phy_dev, ca_boolean_t enable);
ca_status_t __eth_phy_flow_ctrl_get(ca_uint8_t phy_dev, ca_boolean_t *enable);
ca_status_t __eth_phy_mdix_set(ca_uint8_t phy_dev, aal_phy_mdi_mode_t mdix_mode);
ca_status_t __eth_phy_mdix_get(ca_uint8_t phy_dev, aal_phy_mdi_mode_t *mdix_mode);
ca_status_t __eth_phy_loopback_set(ca_uint8_t phy_dev, aal_phy_lpbk_mode_t mode);
ca_status_t __eth_phy_loopback_get(ca_uint8_t phy_dev, aal_phy_lpbk_mode_t *mode);

#endif
