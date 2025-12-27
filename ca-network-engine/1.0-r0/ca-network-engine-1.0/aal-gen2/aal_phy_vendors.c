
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
/* aal_phy_vendors.c PHY driver for all vendors */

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
#include "rate.h"

/**************************************************************/
/*             Private Etherent PHY APIs                      */
/**************************************************************/
/* Fiber Mode and Loopback */
#define __RTL8021F_REG_FM_LPKT                        (28)
#define __RTL8021F_REG_FM_LPKT_BIT_FIBER_MODE         (5)
#define __RTL8021F_REG_FM_LPKT_BIT_AUTO_MDIX          (2)
#define __RTL8021F_REG_FM_LPKT_BIT_FORCE_MDI          (1)

/*Int mask Register */
#define __RTL8201F_REG_INTR_EN                        (0x13)
#define __RTL8201F_REG_INTR_EN_BIT_AN_ERR             (11)
#define __RTL8201F_REG_INTR_EN_BIT_SPEED
#define __RTL8201F_REG_INTR_EN_BIT_DUPLEX             (12)
#define __RTL8201F_REG_INTR_EN_BIT_LINK               (13)

/*MDI mode Register*/
#define __RTL8201F_REG_MDI_MODE                       (0x1c)
#define __RTL8201F_REG_MDI_MODE_BIT_MDI_AUTO          (2)
#define __RTL8201F_REG_MDI_MODE_BIT_MDI_FORCE         (1)

/*Int Status Register*/
#define __RTL8201F_REG_INTR_STATUS                    (0x1e)
#define __RTL8201F_REG_INTR_STATUS_BIT_AN_ERR         (15)
#define __RTL8201F_REG_INTR_STATUS_BIT_SPEED          (14)
#define __RTL8201F_REG_INTR_STATUS_BIT_DUPLEX         (13)
#define __RTL8201F_REG_INTR_STATUS_BIT_LINK           (11)

 /* Page select register */
#define __RTL8201F_REG_PAGE_SEL                       (0x1f)
#define __RTL8201F_REG_PAGE_INTR_EN                   (0x7)

#define  __RTL8201F_POWER_DOWN_CYCLE_TIME                 (10)
#define  __RTL8201F_POWER_UP_CYCLE_TIME                   (500)

/*******************************************************************************/
/*                 internal/external GPHY profile data                         */
/*******************************************************************************/

aal_intrnl_gphy_init_t gphy_init_sram_data [ ] = {
	{0x1E, 1, 27, 0xFFFF, 0x83ED},
	{0x1E, 1, 28, 0xFFFF, 0xAF83},
	{0x1E, 1, 27, 0xFFFF, 0x83EF},
	{0x1E, 1, 28, 0xFFFF, 0xF9AF},
	{0x1E, 1, 27, 0xFFFF, 0x83F1},
	{0x1E, 1, 28, 0xFFFF, 0x8401},
	{0x1E, 1, 27, 0xFFFF, 0x83F3},
	{0x1E, 1, 28, 0xFFFF, 0xAF84},
	{0x1E, 1, 27, 0xFFFF, 0x83F5},
	{0x1E, 1, 28, 0xFFFF, 0x01AF},
	{0x1E, 1, 27, 0xFFFF, 0x83F7},
	{0x1E, 1, 28, 0xFFFF, 0x8401},
	{0x1E, 1, 27, 0xFFFF, 0x83F9},
	{0x1E, 1, 28, 0xFFFF, 0xEF96},
	{0x1E, 1, 27, 0xFFFF, 0x83FB},
	{0x1E, 1, 28, 0xFFFF, 0x0284},
	{0x1E, 1, 27, 0xFFFF, 0x83FD},
	{0x1E, 1, 28, 0xFFFF, 0x01AF},
	{0x1E, 1, 27, 0xFFFF, 0x83FF},
	{0x1E, 1, 28, 0xFFFF, 0x0C3B},
	{0x1E, 1, 27, 0xFFFF, 0x8401},
	{0x1E, 1, 28, 0xFFFF, 0xF8F9},
	{0x1E, 1, 27, 0xFFFF, 0x8403},
	{0x1E, 1, 28, 0xFFFF, 0xFBEF},
	{0x1E, 1, 27, 0xFFFF, 0x8405},
	{0x1E, 1, 28, 0xFFFF, 0x79BF},
	{0x1E, 1, 27, 0xFFFF, 0x8407},
	{0x1E, 1, 28, 0xFFFF, 0x8455},
	{0x1E, 1, 27, 0xFFFF, 0x8409},
	{0x1E, 1, 28, 0xFFFF, 0x0249},
	{0x1E, 1, 27, 0xFFFF, 0x840B},
	{0x1E, 1, 28, 0xFFFF, 0xB30D},
	{0x1E, 1, 27, 0xFFFF, 0x840D},
	{0x1E, 1, 28, 0xFFFF, 0x11F6},
	{0x1E, 1, 27, 0xFFFF, 0x840F},
	{0x1E, 1, 28, 0xFFFF, 0x2FEF},
	{0x1E, 1, 27, 0xFFFF, 0x8411},
	{0x1E, 1, 28, 0xFFFF, 0x31E0},
	{0x1E, 1, 27, 0xFFFF, 0x8413},
	{0x1E, 1, 28, 0xFFFF, 0x87F7},
	{0x1E, 1, 27, 0xFFFF, 0x8415},
	{0x1E, 1, 28, 0xFFFF, 0x0d01},
	{0x1E, 1, 27, 0xFFFF, 0x8417},
	{0x1E, 1, 28, 0xFFFF, 0xF627},
	{0x1E, 1, 27, 0xFFFF, 0x8419},
	{0x1E, 1, 28, 0xFFFF, 0x1B03},
	{0x1E, 1, 27, 0xFFFF, 0x841B},
	{0x1E, 1, 28, 0xFFFF, 0xAA1A},
	{0x1E, 1, 27, 0xFFFF, 0x841D},
	{0x1E, 1, 28, 0xFFFF, 0xE087},
	{0x1E, 1, 27, 0xFFFF, 0x841F},
	{0x1E, 1, 28, 0xFFFF, 0xFCE1},
	{0x1E, 1, 27, 0xFFFF, 0x8421},
	{0x1E, 1, 28, 0xFFFF, 0x87FD},
	{0x1E, 1, 27, 0xFFFF, 0x8423},
	{0x1E, 1, 28, 0xFFFF, 0xBF84},
	{0x1E, 1, 27, 0xFFFF, 0x8425},
	{0x1E, 1, 28, 0xFFFF, 0x5802},
	{0x1E, 1, 27, 0xFFFF, 0x8427},
	{0x1E, 1, 28, 0xFFFF, 0x496F},
	{0x1E, 1, 27, 0xFFFF, 0x8429},
	{0x1E, 1, 28, 0xFFFF, 0xE087},
	{0x1E, 1, 27, 0xFFFF, 0x842B},
	{0x1E, 1, 28, 0xFFFF, 0xFEE1},
	{0x1E, 1, 27, 0xFFFF, 0x842D},
	{0x1E, 1, 28, 0xFFFF, 0x87FF},
	{0x1E, 1, 27, 0xFFFF, 0x842F},
	{0x1E, 1, 28, 0xFFFF, 0xBF84},
	{0x1E, 1, 27, 0xFFFF, 0x8431},
	{0x1E, 1, 28, 0xFFFF, 0x5B02},
	{0x1E, 1, 27, 0xFFFF, 0x8433},
	{0x1E, 1, 28, 0xFFFF, 0x496F},
	{0x1E, 1, 27, 0xFFFF, 0x8435},
	{0x1E, 1, 28, 0xFFFF, 0xAE18},
	{0x1E, 1, 27, 0xFFFF, 0x8437},
	{0x1E, 1, 28, 0xFFFF, 0xE087},
	{0x1E, 1, 27, 0xFFFF, 0x8439},
	{0x1E, 1, 28, 0xFFFF, 0xF8E1},
	{0x1E, 1, 27, 0xFFFF, 0x843B},
	{0x1E, 1, 28, 0xFFFF, 0x87F9},
	{0x1E, 1, 27, 0xFFFF, 0x843D},
	{0x1E, 1, 28, 0xFFFF, 0xBF84},
	{0x1E, 1, 27, 0xFFFF, 0x843F},
	{0x1E, 1, 28, 0xFFFF, 0x5802},
	{0x1E, 1, 27, 0xFFFF, 0x8441},
	{0x1E, 1, 28, 0xFFFF, 0x496F},
	{0x1E, 1, 27, 0xFFFF, 0x8443},
	{0x1E, 1, 28, 0xFFFF, 0xE087},
	{0x1E, 1, 27, 0xFFFF, 0x8445},
	{0x1E, 1, 28, 0xFFFF, 0xFAE1},
	{0x1E, 1, 27, 0xFFFF, 0x8447},
	{0x1E, 1, 28, 0xFFFF, 0x87FB},
	{0x1E, 1, 27, 0xFFFF, 0x8449},
	{0x1E, 1, 28, 0xFFFF, 0xBF84},
	{0x1E, 1, 27, 0xFFFF, 0x844B},
	{0x1E, 1, 28, 0xFFFF, 0x5B02},
	{0x1E, 1, 27, 0xFFFF, 0x844D},
	{0x1E, 1, 28, 0xFFFF, 0x496F},
	{0x1E, 1, 27, 0xFFFF, 0x844F},
	{0x1E, 1, 28, 0xFFFF, 0xEF97},
	{0x1E, 1, 27, 0xFFFF, 0x8451},
	{0x1E, 1, 28, 0xFFFF, 0xFFFD},
	{0x1E, 1, 27, 0xFFFF, 0x8453},
	{0x1E, 1, 28, 0xFFFF, 0xFC04},
	{0x1E, 1, 27, 0xFFFF, 0x8455},
	{0x1E, 1, 28, 0xFFFF, 0x70A8},
	{0x1E, 1, 27, 0xFFFF, 0x8457},
	{0x1E, 1, 28, 0xFFFF, 0x80F0},
	{0x1E, 1, 27, 0xFFFF, 0x8459},
	{0x1E, 1, 28, 0xFFFF, 0xBCDC},
	{0x1E, 1, 27, 0xFFFF, 0x845B},
	{0x1E, 1, 28, 0xFFFF, 0xF0BC},
	{0x1E, 1, 27, 0xFFFF, 0x845D},
	{0x1E, 1, 28, 0xFFFF, 0xDE00},
	{0x1E, 1, 27, 0xFFFF, 0xB818},
	{0x1E, 1, 28, 0xFFFF, 0x0C39},
	{0x1E, 1, 27, 0xFFFF, 0xB81A},
	{0x1E, 1, 28, 0xFFFF, 0x0000},
	{0x1E, 1, 27, 0xFFFF, 0xB81C},
	{0x1E, 1, 28, 0xFFFF, 0x0000},
	{0x1E, 1, 27, 0xFFFF, 0xB81E},
	{0x1E, 1, 28, 0xFFFF, 0x0000},
	{0x1E, 1, 27, 0xFFFF, 0xB832},
	{0x1E, 1, 28, 0xFFFF, 0x0001},
	{0x0, 0, 0, 0x0000, 0x0000}
};

aal_intrnl_gphy_init_t gphy_init_0 [ ] = {
	{0x1E, 1, 31, 0xFFFF, 0x0C40},
	{0x1E, 1, 17, 0xFFFF, 0x0480},
	{0x0, 0, 0, 0x0000, 0x0000}
};

aal_intrnl_gphy_init_t gphy_init_1 [ ] = {
	{0x8, 1, 31, 0xFFFF, 0x0BC6},
	{0x8, 1, 16, 0xFFFF, 0x0053},
	{0x8, 1, 18, 0xFFFF, 0x4003},
	{0x8, 1, 22, 0xFFFF, 0x7E01},
	{0x8, 1, 23, 0xFFFF, 0x0000},
	{0x0, 0, 0, 0x0000, 0x0000}
};

aal_intrnl_gphy_init_t gphy_init_2 [ ] = {
	{0x1E, 1, 31, 0xFFFF, 0x0BC0},
	{0x1E, 1, 19, 0xFFFF, 0x01C0},
	{0x1E, 1, 20, 0xFFFF, 0x3C61},
	{0x1E, 1, 21, 0xFFFF, 0x8022},
	{0x1E, 1, 23, 0xFFFF, 0x0441},
	{0x1E, 1, 31, 0xFFFF, 0x0BC1},
	{0x1E, 1, 16, 0xFFFF, 0x1328},
	{0x1E, 1, 17, 0xFFFF, 0xF0B0},
	{0x1E, 1, 18, 0xFFFF, 0x0E00},
	{0x0, 0, 0, 0x0000, 0x0000}
};

aal_intrnl_gphy_init_t gphy_init_3 [ ] = {
	{0x1E, 1, 31, 0xFFFF, 0x0C40},
	{0x1E, 0, 18, 0x0001, 0x0000},
	{0x1E, 1, 31, 0xFFFF, 0x0B90},
	{0x1E, 0, 19, 0x0000, 0x0000},
	{0x1E, 1, 31, 0xFFFF, 0x0B90},
	{0x1E, 0, 19, 0xFFFF, 0x0000},
	{0x1E, 1, 31, 0xFFFF, 0x0C40},
	{0x1E, 1, 17, 0xFFFF, 0x0080},
	{0x0, 0, 0, 0x0000, 0x0000}
};

aal_intrnl_gphy_init_t gphy_init_4[ ] = {
	{0x1E, 1, 31, 0xFFFF, 0x0A42},
	{0x1E, 1, 0, 0xFFFF, 0x9140},
	{0x0, 0, 0, 0x0000, 0x0000}
};

/* disable R-code finetune and disable spdchg, SRAM address 0x8011[3] =1'b0 */
aal_intrnl_gphy_init_t gphy_init_disable_rcode[] = {
	{0x1E, 1, 27, 0xFFFF, 0x8011},
	{0x1E, 1, 28, 0xFFFF, 0xF577},
	{0x0, 0, 0, 0x0000, 0x0000}
};

/* fine-tune GDAC current to increase MLT-3 Vout voltage gdac_lb_dn_up=1 */
aal_intrnl_gphy_init_t gphy_init_fine_tune_gdac_current[] = {
	{0x1E, 1, 31, 0xFFFF, 0x0BCC},
	{0x1E, 1, 18, 0xFFFF, 0x00AA},
	{0x0, 0, 0, 0x0000, 0x0000}
};

/* fine-tune GDAC current to increase MLT-3 Vout voltage when gdac_lb_dn_up=0 */
aal_intrnl_gphy_init_t gphy_init_fine_tune_gdac_current_0[] = {
        {0x1E, 1, 31, 0xFFFF, 0x0BCC},
        {0x1E, 1, 18, 0xFFFF, 0x0000},
        {0x0, 0, 0, 0x0000, 0x0000}
};

/* patch INRX parameter table */
aal_intrnl_gphy_init_t gphy_init_inrx[] = {
	{0x1E, 1, 27, 0xFFFF, 0x808E},
	{0x1E, 1, 28, 0xFFFF, 0x1FA4},
	{0x1E, 1, 27, 0xFFFF, 0x80A0},
	{0x1E, 1, 28, 0xFFFF, 0xFD8F},
	{0x1E, 1, 27, 0xFFFF, 0x80B2},
	{0x1E, 1, 28, 0xFFFF, 0xFD7F},
	{0x1E, 1, 27, 0xFFFF, 0x80A2},
	{0x1E, 1, 28, 0xFFFF, 0x4F19},
	{0x1E, 1, 27, 0xFFFF, 0x80B4},
	{0x1E, 1, 28, 0xFFFF, 0x4F19},
	{0x1E, 1, 27, 0xFFFF, 0x8088},
	{0x1E, 1, 28, 0xFFFF, 0x8B8B},
	{0x1E, 1, 27, 0xFFFF, 0x809A},
	{0x1E, 1, 28, 0xFFFF, 0x066C},
	{0x1E, 1, 27, 0xFFFF, 0x80AC},
	{0x1E, 1, 28, 0xFFFF, 0x3A7C},
	{0x0, 0, 0, 0x0000, 0x0000}
};

aal_intrnl_gphy_init_t gphy_fix_ado_damping_RL6562A[] = {
	{0x1E, 1, 27, 0xFFFF, 0x8011},
	{0x1E, 1, 28, 0xFFFF, 0x7577},
	{0x1E, 1, 31, 0xFFFF, 0x0BCC},
	{0x1E, 1, 23, 0xFFFF, 0x00F0},
	{0x1E, 1, 31, 0xFFFF, 0x0BCD},
	{0x1E, 1, 19, 0xFFFF, 0xB0E0},
	{0x0, 0, 0, 0x0000, 0x0000}
};

aal_intrnl_gphy_init_t gphy_fix_ado_damping_RL6562B[] = {
	{0x1E, 1, 27, 0xFFFF, 0x8011},
	{0x1E, 1, 28, 0xFFFF, 0x7577},
	{0x1E, 1, 31, 0xFFFF, 0x0BCC},
	{0x1E, 1, 23, 0xFFFF, 0x00E0},
	{0x1E, 1, 31, 0xFFFF, 0x0BCA},
	{0x1E, 1, 23, 0xFFFF, 0x4000},
	{0x1E, 1, 31, 0xFFFF, 0x0BCC},
	{0x1E, 1, 16, 0xFFFF, 0xA408},
	{0x1E, 1, 31, 0xFFFF, 0x0BCD},
	{0x1E, 1, 19, 0xFFFF, 0xB0E1},
	{0x0, 0, 0, 0x0000, 0x0000}
};

aal_intrnl_gphy_init_t* gphy_init_tbl_RL6562A[] = {
	gphy_init_0,
	gphy_init_1,
	gphy_init_2,
	gphy_init_3,
	gphy_fix_ado_damping_RL6562A,
	gphy_init_fine_tune_gdac_current,
	gphy_init_inrx,
	gphy_init_4,
	NULL
};

aal_intrnl_gphy_init_t* gphy_init_tbl_0_RL6562A[] = {
	gphy_init_0,
	gphy_init_1,
	gphy_init_2,
	gphy_init_3,
	gphy_fix_ado_damping_RL6562A,
	gphy_init_fine_tune_gdac_current_0,
	gphy_init_inrx,
	gphy_init_4,
	NULL
};

aal_intrnl_gphy_init_t* gphy_init_tbl_RL6562B[] = {
	gphy_init_0,
	gphy_init_1,
	gphy_init_2,
	gphy_init_3,
	gphy_fix_ado_damping_RL6562B,
	gphy_init_fine_tune_gdac_current,
	gphy_init_inrx,
	gphy_init_4,
	NULL
};

aal_intrnl_gphy_init_t* gphy_init_tbl_0_RL6562B[] = {
	gphy_init_0,
	gphy_init_1,
	gphy_init_2,
	gphy_init_3,
	gphy_fix_ado_damping_RL6562B,
	gphy_init_fine_tune_gdac_current_0,
	gphy_init_inrx,
	gphy_init_4,
	NULL
};

aal_phy_reg_ops_t  rtl8226b_reg_ops[ ] = {
	{AAL_PHY_MMD_RD, 31, 0xa420, 0x0007, 0x0003},
	{AAL_PHY_MMD_WR, 31, 0xb820, 0x0010, 0x0010},
	{AAL_PHY_MMD_RD, 31, 0xb800, 0x0040, 0x0040},
	{AAL_PHY_MMD_WR, 31, 0xa436, 0xFFFF, 0x8024},
	{AAL_PHY_MMD_WR, 31, 0xa438, 0xFFFF, 0x3701},
	{AAL_PHY_MMD_WR, 31, 0xa436, 0xFFFF, 0xb82e},
	{AAL_PHY_MMD_WR, 31, 0xa438, 0xFFFF, 0x0001},
	{AAL_PHY_MMD_WR, 31, 0xb820, 0x0080, 0x0080},

	{AAL_PHY_MMD_WR, 31, 0xa436, 0xFFFF, 0xb87c},
	{AAL_PHY_MMD_WR, 31, 0xa438, 0xFFFF, 0x8625},
	{AAL_PHY_MMD_WR, 31, 0xa436, 0xFFFF, 0xb87e},
	{AAL_PHY_MMD_WR, 31, 0xa438, 0xFFFF, 0xaf86},
	{AAL_PHY_MMD_WR, 31, 0xa438, 0xFFFF, 0x3daf},
	{AAL_PHY_MMD_WR, 31, 0xa438, 0xFFFF, 0x8689},
	{AAL_PHY_MMD_WR, 31, 0xa438, 0xFFFF, 0xaf86},
	{AAL_PHY_MMD_WR, 31, 0xa438, 0xFFFF, 0x89af},
	{AAL_PHY_MMD_WR, 31, 0xa438, 0xFFFF, 0x8689},
	{AAL_PHY_MMD_WR, 31, 0xa438, 0xFFFF, 0xaf86},
	{AAL_PHY_MMD_WR, 31, 0xa438, 0xFFFF, 0x89af},
	{AAL_PHY_MMD_WR, 31, 0xa438, 0xFFFF, 0x8689},
	{AAL_PHY_MMD_WR, 31, 0xa438, 0xFFFF, 0xaf86},
	{AAL_PHY_MMD_WR, 31, 0xa438, 0xFFFF, 0x89af},
	{AAL_PHY_MMD_WR, 31, 0xa438, 0xFFFF, 0x8689},
	{AAL_PHY_MMD_WR, 31, 0xa438, 0xFFFF, 0xbf86},
	{AAL_PHY_MMD_WR, 31, 0xa438, 0xFFFF, 0x49d7},
	{AAL_PHY_MMD_WR, 31, 0xa438, 0xFFFF, 0x0040},
	{AAL_PHY_MMD_WR, 31, 0xa438, 0xFFFF, 0x0277},
	{AAL_PHY_MMD_WR, 31, 0xa438, 0xFFFF, 0x7daf},
	{AAL_PHY_MMD_WR, 31, 0xa438, 0xFFFF, 0x2727},
	{AAL_PHY_MMD_WR, 31, 0xa438, 0xFFFF, 0x0000},
	{AAL_PHY_MMD_WR, 31, 0xa438, 0xFFFF, 0x7205},
	{AAL_PHY_MMD_WR, 31, 0xa438, 0xFFFF, 0x0000},
	{AAL_PHY_MMD_WR, 31, 0xa438, 0xFFFF, 0x7208},
	{AAL_PHY_MMD_WR, 31, 0xa438, 0xFFFF, 0x0000},
	{AAL_PHY_MMD_WR, 31, 0xa438, 0xFFFF, 0x71f3},
	{AAL_PHY_MMD_WR, 31, 0xa438, 0xFFFF, 0x0000},
	{AAL_PHY_MMD_WR, 31, 0xa438, 0xFFFF, 0x71f6},
	{AAL_PHY_MMD_WR, 31, 0xa438, 0xFFFF, 0x0000},
	{AAL_PHY_MMD_WR, 31, 0xa438, 0xFFFF, 0x7229},
	{AAL_PHY_MMD_WR, 31, 0xa438, 0xFFFF, 0x0000},
	{AAL_PHY_MMD_WR, 31, 0xa438, 0xFFFF, 0x722c},
	{AAL_PHY_MMD_WR, 31, 0xa438, 0xFFFF, 0x0000},
	{AAL_PHY_MMD_WR, 31, 0xa438, 0xFFFF, 0x7217},
	{AAL_PHY_MMD_WR, 31, 0xa438, 0xFFFF, 0x0000},
	{AAL_PHY_MMD_WR, 31, 0xa438, 0xFFFF, 0x721a},
	{AAL_PHY_MMD_WR, 31, 0xa438, 0xFFFF, 0x0000},
	{AAL_PHY_MMD_WR, 31, 0xa438, 0xFFFF, 0x721d},
	{AAL_PHY_MMD_WR, 31, 0xa438, 0xFFFF, 0x0000},
	{AAL_PHY_MMD_WR, 31, 0xa438, 0xFFFF, 0x7211},
	{AAL_PHY_MMD_WR, 31, 0xa438, 0xFFFF, 0x0000},
	{AAL_PHY_MMD_WR, 31, 0xa438, 0xFFFF, 0x7220},
	{AAL_PHY_MMD_WR, 31, 0xa438, 0xFFFF, 0x0000},
	{AAL_PHY_MMD_WR, 31, 0xa438, 0xFFFF, 0x7214},
	{AAL_PHY_MMD_WR, 31, 0xa438, 0xFFFF, 0x0000},
	{AAL_PHY_MMD_WR, 31, 0xa438, 0xFFFF, 0x722f},
	{AAL_PHY_MMD_WR, 31, 0xa438, 0xFFFF, 0x0000},
	{AAL_PHY_MMD_WR, 31, 0xa438, 0xFFFF, 0x7223},
	{AAL_PHY_MMD_WR, 31, 0xa438, 0xFFFF, 0x0000},
	{AAL_PHY_MMD_WR, 31, 0xa438, 0xFFFF, 0x7232},
	{AAL_PHY_MMD_WR, 31, 0xa438, 0xFFFF, 0x0000},
	{AAL_PHY_MMD_WR, 31, 0xa438, 0xFFFF, 0x7226},
	{AAL_PHY_MMD_WR, 31, 0xa436, 0xFFFF, 0x8b5e},
	{AAL_PHY_MMD_WR, 31, 0xa438, 0xFFFF, 0x271e},
	{AAL_PHY_MMD_WR, 31, 0xa436, 0xFFFF, 0xb860},
	{AAL_PHY_MMD_WR, 31, 0xa438, 0xFFFF, 0xffff},
	{AAL_PHY_MMD_WR, 31, 0xa436, 0xFFFF, 0xb862},
	{AAL_PHY_MMD_WR, 31, 0xa438, 0xFFFF, 0xffff},
	{AAL_PHY_MMD_WR, 31, 0xa436, 0xFFFF, 0xb864},
	{AAL_PHY_MMD_WR, 31, 0xa438, 0xFFFF, 0xffff},
	{AAL_PHY_MMD_WR, 31, 0xa436, 0xFFFF, 0xb886},
	{AAL_PHY_MMD_WR, 31, 0xa438, 0xFFFF, 0xffff},
	{AAL_PHY_MMD_WR, 31, 0xa436, 0xFFFF, 0xb888},
	{AAL_PHY_MMD_WR, 31, 0xa438, 0xFFFF, 0xffff},
	{AAL_PHY_MMD_WR, 31, 0xa436, 0xFFFF, 0xb88a},
	{AAL_PHY_MMD_WR, 31, 0xa438, 0xFFFF, 0xffff},
	{AAL_PHY_MMD_WR, 31, 0xa436, 0xFFFF, 0xb88c},
	{AAL_PHY_MMD_WR, 31, 0xa438, 0xFFFF, 0xffff},
	{AAL_PHY_MMD_WR, 31, 0xa436, 0xFFFF, 0xb838},
	{AAL_PHY_MMD_WR, 31, 0xa438, 0xFFFF, 0x0001},

	{AAL_PHY_MMD_WR, 31, 0xb820, 0x0080, 0x0000},

	{AAL_PHY_MMD_WR, 31, 0xa436, 0xFFFF, 0x0000},
	{AAL_PHY_MMD_WR, 31, 0xa438, 0xFFFF, 0x0000},
	{AAL_PHY_MMD_WR, 31, 0xb82e, 0x0001, 0x0000},
	{AAL_PHY_MMD_WR, 31, 0xa436, 0xFFFF, 0x8024},
	{AAL_PHY_MMD_WR, 31, 0xa438, 0xFFFF, 0x0000},
	{AAL_PHY_MMD_WR, 31, 0xb820, 0x0010, 0x0000},

	{AAL_PHY_MMD_RD, 31, 0xb800, 0x0040, 0x0000},

	{AAL_PHY_MMD_WR, 31, 0xa46a, 0xFFFF, 0x0302},
	{AAL_PHY_MMD_WR, 31, 0xac46, 0x00F0, 0x0090},
	{AAL_PHY_MMD_WR, 31, 0xa412, 0x0200, 0x0200},
	{AAL_PHY_MMD_WR, 31, 0xa5d4, 0x0080, 0x0080},
	{AAL_PHY_MMD_WR, 31, 0xad30, 0x0001, 0x0001},
	{AAL_PHY_MMD_WR, 31, 0xad30, 0x0002, 0x0000},
	{AAL_PHY_MMD_WR, 31, 0xa46a, 0xFFFF, 0x0300},

	{AAL_PHY_MMD_WR, 30, 0x75f3, 0xFFFF, 0x0000},
	{AAL_PHY_MMD_WR, 30, 0x697a, 0xFFFF, 0x0001},
	{AAL_PHY_MMD_WR, 31, 0xa436, 0xFFFF, 0x801e},
	{AAL_PHY_MMD_WR, 31, 0xa438, 0xFFFF, 0x0004},
	{AAL_PHY_MMD_WR, 31, 0xa400, 0xFFFF, 0x9200},
	{MAX_AAL_PHY_MMD_OPS, 0, 0, 0, 0},
};

aal_phy_reg_ops_t  rtl8261i_lock_reg_ops[ ] = {
        {AAL_PHY_MMD_WR, 31, 0xB87C, 0xffff, 0x80b4},
        {AAL_PHY_MMD_WR, 31, 0xB87E, 0xffff, 0x4000},
        {AAL_PHY_MMD_WR, 31, 0xB87C, 0xffff, 0x8092},
        {AAL_PHY_MMD_WR, 31, 0xB87E, 0xffff, 0x7427},
        {AAL_PHY_MMD_WR, 31, 0xB87C, 0xffff, 0x81b3},
        {AAL_PHY_MMD_WR, 31, 0xB87E, 0xffff, 0x1002},
        {AAL_PHY_MMD_WR, 31, 0xB87C, 0xffff, 0x8223},
        {AAL_PHY_MMD_WR, 31, 0xB87E, 0xffff, 0x1002},
        {AAL_PHY_MMD_WR, 31, 0xB87C, 0xffff, 0x8293},
        {AAL_PHY_MMD_WR, 31, 0xB87E, 0xffff, 0x1002},
        {AAL_PHY_MMD_WR, 31, 0xB87C, 0xffff, 0x81b4},
        {AAL_PHY_MMD_WR, 31, 0xB87E, 0xffff, 0x0401},
        {AAL_PHY_MMD_WR, 31, 0xB87C, 0xffff, 0x8224},
        {AAL_PHY_MMD_WR, 31, 0xB87E, 0xffff, 0x0301},
        {AAL_PHY_MMD_WR, 31, 0xB87C, 0xffff, 0x8294},
        {AAL_PHY_MMD_WR, 31, 0xB87E, 0xffff, 0x0302},
        {AAL_PHY_MMD_WR, 31, 0xB87C, 0xffff, 0x81d0},
        {AAL_PHY_MMD_WR, 31, 0xB87E, 0xffff, 0x0106},
        {AAL_PHY_MMD_WR, 31, 0xB87C, 0xffff, 0x81d1},
        {AAL_PHY_MMD_WR, 31, 0xB87E, 0xffff, 0xB500},
        {AAL_PHY_MMD_WR, 31, 0xB87C, 0xffff, 0x8240},
        {AAL_PHY_MMD_WR, 31, 0xB87E, 0xffff, 0x0106},
        {AAL_PHY_MMD_WR, 31, 0xB87C, 0xffff, 0x8241},
        {AAL_PHY_MMD_WR, 31, 0xB87E, 0xffff, 0xD800},
        {AAL_PHY_MMD_WR, 31, 0xB87C, 0xffff, 0x82b0},
        {AAL_PHY_MMD_WR, 31, 0xB87E, 0xffff, 0x0206},
        {AAL_PHY_MMD_WR, 31, 0xB87C, 0xffff, 0x82b1},
        {AAL_PHY_MMD_WR, 31, 0xB87E, 0xffff, 0x0000},
        {AAL_PHY_MMD_WR, 31, 0xB87C, 0xffff, 0x82da},
        {AAL_PHY_MMD_WR, 31, 0xB87E, 0xffff, 0x3400},
        {AAL_PHY_MMD_WR, 31, 0xB87C, 0xffff, 0x826a},
        {AAL_PHY_MMD_WR, 31, 0xB87E, 0xffff, 0x6300},
        {AAL_PHY_MMD_WR, 31, 0xB87C, 0xffff, 0x8886},
        {AAL_PHY_MMD_WR, 31, 0xB87E, 0xffff, 0x1464},
        {AAL_PHY_MMD_WR, 31, 0xB87C, 0xffff, 0x8536},
        {AAL_PHY_MMD_WR, 31, 0xB87E, 0xffff, 0x1440},
        {AAL_PHY_MMD_WR, 31, 0xB87C, 0xffff, 0x8537},
        {AAL_PHY_MMD_WR, 31, 0xB87E, 0xffff, 0xFC7A},
        {AAL_PHY_MMD_WR, 31, 0xB87C, 0xffff, 0x8538},
        {AAL_PHY_MMD_WR, 31, 0xB87E, 0xffff, 0x1440},
        {AAL_PHY_MMD_WR, 31, 0xB87C, 0xffff, 0x8539},
        {AAL_PHY_MMD_WR, 31, 0xB87E, 0xffff, 0xFC7A},
        {AAL_PHY_MMD_WR, 31, 0xB87C, 0xffff, 0x853a},
        {AAL_PHY_MMD_WR, 31, 0xB87E, 0xffff, 0x1440},
        {AAL_PHY_MMD_WR, 31, 0xB87C, 0xffff, 0x853b},
        {AAL_PHY_MMD_WR, 31, 0xB87E, 0xffff, 0xFC7A},
        {AAL_PHY_MMD_WR, 31, 0xB87C, 0xffff, 0x853c},
        {AAL_PHY_MMD_WR, 31, 0xB87E, 0xffff, 0x1440},
        {AAL_PHY_MMD_WR, 31, 0xB87C, 0xffff, 0x853d},
        {AAL_PHY_MMD_WR, 31, 0xB87E, 0xffff, 0xFC19},
        {AAL_PHY_MMD_WR, 31, 0xA436, 0xffff, 0x8048},
        {AAL_PHY_MMD_WR, 31, 0xA438, 0xffff, 0x1F17},
        {AAL_PHY_MMD_WR, 31, 0xB516, 0xffff, 0x0001},
        {AAL_PHY_MMD_WR, 31, 0xB518, 0xffff, 0x001F},
        {AAL_PHY_MMD_WR, 31, 0xB87C, 0xffff, 0x8a76},
        {AAL_PHY_MMD_WR, 31, 0xB87E, 0xffff, 0x4000},
        {AAL_PHY_MMD_WR, 31, 0xac4a, 0xffff, 0x0925},
        {AAL_PHY_MMD_WR, 31, 0xB87C, 0xffff, 0x82de},
        {AAL_PHY_MMD_WR, 31, 0xB87E, 0xffff, 0x27C4},
        {AAL_PHY_MMD_WR, 31, 0xB87C, 0xffff, 0x817a},
        {AAL_PHY_MMD_WR, 31, 0xB87E, 0xffff, 0x2047},
        {AAL_PHY_MMD_WR, 31, 0xB87C, 0xffff, 0x817b},
        {AAL_PHY_MMD_WR, 31, 0xB87E, 0xffff, 0x7A10},
        {AAL_PHY_MMD_WR, 31, 0xB87C, 0xffff, 0x810e},
        {AAL_PHY_MMD_WR, 31, 0xB87E, 0xffff, 0x20E3},
        {AAL_PHY_MMD_WR, 31, 0xB87C, 0xffff, 0x810f},
        {AAL_PHY_MMD_WR, 31, 0xB87E, 0xffff, 0x7A28},
        {AAL_PHY_MMD_WR, 31, 0xB87C, 0xffff, 0x80a6},
        {AAL_PHY_MMD_WR, 31, 0xB87E, 0xffff, 0x16FE},
        {AAL_PHY_MMD_WR, 31, 0xB87C, 0xffff, 0x80a7},
        {AAL_PHY_MMD_WR, 31, 0xB87E, 0xffff, 0xFE00},
        {AAL_PHY_MMD_WR, 31, 0xB87C, 0xffff, 0x80a2},
        {AAL_PHY_MMD_WR, 31, 0xB87E, 0xffff, 0x20CC},
        {AAL_PHY_MMD_WR, 31, 0xB87C, 0xffff, 0x80a3},
        {AAL_PHY_MMD_WR, 31, 0xB87E, 0xffff, 0x7A10},
        {AAL_PHY_MMD_WR, 31, 0xB87C, 0xffff, 0x80b0},
        {AAL_PHY_MMD_WR, 31, 0xB87E, 0xffff, 0x02D4},
        {AAL_PHY_MMD_WR, 31, 0xB87C, 0xffff, 0x80b1},
        {AAL_PHY_MMD_WR, 31, 0xB87E, 0xffff, 0xE501},
        {AAL_PHY_MMD_WR, 31, 0xB87C, 0xffff, 0x807a},
        {AAL_PHY_MMD_WR, 31, 0xB87E, 0xffff, 0x02D4},
        {AAL_PHY_MMD_WR, 31, 0xB87C, 0xffff, 0x807b},
        {AAL_PHY_MMD_WR, 31, 0xB87E, 0xffff, 0xE501},
        {AAL_PHY_MMD_WR, 31, 0xB87C, 0xffff, 0x811c},
        {AAL_PHY_MMD_WR, 31, 0xB87E, 0xffff, 0x02D4},
        {AAL_PHY_MMD_WR, 31, 0xB87C, 0xffff, 0x811d},
        {AAL_PHY_MMD_WR, 31, 0xB87E, 0xffff, 0xE501},
        {AAL_PHY_MMD_WR, 31, 0xB87C, 0xffff, 0x80e6},
        {AAL_PHY_MMD_WR, 31, 0xB87E, 0xffff, 0x02D4},
        {AAL_PHY_MMD_WR, 31, 0xB87C, 0xffff, 0x80e7},
        {AAL_PHY_MMD_WR, 31, 0xB87E, 0xffff, 0xE501},
        {AAL_PHY_MMD_WR, 31, 0xB87C, 0xffff, 0x8ff7},
        {AAL_PHY_MMD_WR, 31, 0xB87E, 0xffff, 0x1E00},
        {AAL_PHY_MMD_WR, 31, 0xB87C, 0xffff, 0x8ff8},
        {AAL_PHY_MMD_WR, 31, 0xB87E, 0xffff, 0x5A00},
        {AAL_PHY_MMD_WR, 31, 0xB87C, 0xffff, 0x8ff9},
        {AAL_PHY_MMD_WR, 31, 0xB87E, 0xffff, 0xA000},
        {AAL_PHY_MMD_WR, 31, 0xB87C, 0xffff, 0x8ffa},
        {AAL_PHY_MMD_WR, 31, 0xB87E, 0xffff, 0x1E00},
        {AAL_PHY_MMD_WR, 31, 0xB87C, 0xffff, 0x8ffb},
        {AAL_PHY_MMD_WR, 31, 0xB87E, 0xffff, 0x4600},
        {AAL_PHY_MMD_WR, 31, 0xB87C, 0xffff, 0x8ffc},
        {AAL_PHY_MMD_WR, 31, 0xB87E, 0xffff, 0x7800},
        {AAL_PHY_MMD_WR, 31, 0xB87C, 0xffff, 0x8ffd},
        {AAL_PHY_MMD_WR, 31, 0xB87E, 0xffff, 0x1400},
        {AAL_PHY_MMD_WR, 31, 0xB87C, 0xffff, 0x8ffe},
        {AAL_PHY_MMD_WR, 31, 0xB87E, 0xffff, 0x3200},
        {AAL_PHY_MMD_WR, 31, 0xB87C, 0xffff, 0x8fff},
        {AAL_PHY_MMD_WR, 31, 0xB87E, 0xffff, 0x5000},
        {AAL_PHY_MMD_WR, 31, 0xA436, 0xffff, 0x80BA},
        {AAL_PHY_MMD_WR, 31, 0xA438, 0xffff, 0xA00F},
        {AAL_PHY_MMD_WR, 31, 0xA436, 0xffff, 0x80BC},
        {AAL_PHY_MMD_WR, 31, 0xA438, 0xffff, 0xBB0B},
        {AAL_PHY_MMD_WR, 31, 0xA436, 0xffff, 0x80BE},
        {AAL_PHY_MMD_WR, 31, 0xA438, 0xffff, 0xF5A4},
        {AAL_PHY_MMD_WR, 31, 0xa436, 0xffff, 0x80CD},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x4392},
        {AAL_PHY_MMD_WR, 31, 0xa436, 0xffff, 0x80CC},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x0743},
        {AAL_PHY_MMD_WR, 31, 0xa436, 0xffff, 0x80CD},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x4392},
        {AAL_PHY_MMD_WR, 31, 0xa436, 0xffff, 0x80D3},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x3A42},
        {AAL_PHY_MMD_WR, 31, 0xa436, 0xffff, 0x80D0},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0xCF02},
        {AAL_PHY_MMD_WR, 31, 0xa436, 0xffff, 0x80D1},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x020C},
        {AAL_PHY_MMD_WR, 31, 0xa436, 0xffff, 0x80D6},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x720C},
        {AAL_PHY_MMD_WR, 31, 0xa436, 0xffff, 0x80D7},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x0C23},
        {AAL_PHY_MMD_WR, 31, 0xa436, 0xffff, 0x80CE},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x920D},
        {AAL_PHY_MMD_WR, 31, 0xa436, 0xffff, 0x80CF},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x0DCF},
        {AAL_PHY_MMD_WR, 31, 0xa436, 0xffff, 0x80D4},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x4219},
        {AAL_PHY_MMD_WR, 31, 0xa436, 0xffff, 0x80D5},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x1972},
        {AAL_PHY_MMD_WR, 31, 0xa436, 0xffff, 0x80D2},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x0C3A},
        {AAL_PHY_MMD_WR, 31, 0xa436, 0xffff, 0x80E1},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x4342},
        {AAL_PHY_MMD_WR, 31, 0xa436, 0xffff, 0x80E0},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x0643},
        {AAL_PHY_MMD_WR, 31, 0xa436, 0xffff, 0x80E1},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x4342},
        {AAL_PHY_MMD_WR, 31, 0xa436, 0xffff, 0x80E7},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x2F45},
        {AAL_PHY_MMD_WR, 31, 0xa436, 0xffff, 0x80E4},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0xDE02},
        {AAL_PHY_MMD_WR, 31, 0xa436, 0xffff, 0x80E5},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x020D},
        {AAL_PHY_MMD_WR, 31, 0xa436, 0xffff, 0x80EA},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0xA70C},
        {AAL_PHY_MMD_WR, 31, 0xa436, 0xffff, 0x80EB},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x0C23},
        {AAL_PHY_MMD_WR, 31, 0xa436, 0xffff, 0x80E2},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x420C},
        {AAL_PHY_MMD_WR, 31, 0xa436, 0xffff, 0x80E3},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x0CDE},
        {AAL_PHY_MMD_WR, 31, 0xa436, 0xffff, 0x80E8},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x4519},
        {AAL_PHY_MMD_WR, 31, 0xa436, 0xffff, 0x80E9},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x19A7},
        {AAL_PHY_MMD_WR, 31, 0xa436, 0xffff, 0x80E6},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x0D2F},
        {AAL_PHY_MMD_WR, 31, 0xa436, 0xffff, 0x8011},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x9337},
        {AAL_PHY_MMD_WR, 31, 0xa80c, 0xffff, 0x9F8F},
        {AAL_PHY_MMD_WR, 31, 0xA436, 0xffff, 0x806b},
        {AAL_PHY_MMD_WR, 31, 0xA438, 0xffff, 0xFF55},
        {AAL_PHY_MMD_WR, 31, 0xA436, 0xffff, 0x8075},
        {AAL_PHY_MMD_WR, 31, 0xA438, 0xffff, 0xFF55},
        {AAL_PHY_MMD_WR, 31, 0xA436, 0xffff, 0x807f},
        {AAL_PHY_MMD_WR, 31, 0xA438, 0xffff, 0xFF55},
        {AAL_PHY_MMD_WR, 31, 0xA436, 0xffff, 0x806c},
        {AAL_PHY_MMD_WR, 31, 0xA438, 0xffff, 0xFF55},
        {AAL_PHY_MMD_WR, 31, 0xA436, 0xffff, 0x8076},
        {AAL_PHY_MMD_WR, 31, 0xA438, 0xffff, 0xFF55},
        {AAL_PHY_MMD_WR, 31, 0xA436, 0xffff, 0x8080},
        {AAL_PHY_MMD_WR, 31, 0xA438, 0xffff, 0xFF55},
        {AAL_PHY_MMD_WR, 31, 0xA436, 0xffff, 0x806d},
        {AAL_PHY_MMD_WR, 31, 0xA438, 0xffff, 0xFF55},
        {AAL_PHY_MMD_WR, 31, 0xA436, 0xffff, 0x8077},
        {AAL_PHY_MMD_WR, 31, 0xA438, 0xffff, 0xFF55},
        {AAL_PHY_MMD_WR, 31, 0xA436, 0xffff, 0x8081},
        {AAL_PHY_MMD_WR, 31, 0xA438, 0xffff, 0xFF55},
        {AAL_PHY_MMD_WR, 31, 0xA436, 0xffff, 0x806e},
        {AAL_PHY_MMD_WR, 31, 0xA438, 0xffff, 0xFF11},
        {AAL_PHY_MMD_WR, 31, 0xA436, 0xffff, 0x8078},
        {AAL_PHY_MMD_WR, 31, 0xA438, 0xffff, 0xFF11},
        {AAL_PHY_MMD_WR, 31, 0xA436, 0xffff, 0x8082},
        {AAL_PHY_MMD_WR, 31, 0xA438, 0xffff, 0xFF11},
        {AAL_PHY_MMD_WR, 31, 0xAcb6, 0xffff, 0x0004},
        {AAL_PHY_MMD_WR, 31, 0xAcb6, 0xffff, 0x0004},
        {AAL_PHY_MMD_WR, 31, 0xA6EE, 0xffff, 0x0005},
        {AAL_PHY_MMD_WR, 31, 0xA6EE, 0xffff, 0x0007},
        {AAL_PHY_MMD_WR, 31, 0xA436, 0xffff, 0x83e9},
        {AAL_PHY_MMD_WR, 31, 0xA438, 0xffff, 0xFC83},
        {AAL_PHY_MMD_WR, 31, 0xA4a0, 0xffff, 0x0180},
	{MAX_AAL_PHY_MMD_OPS, 0, 0, 0, 0},
};

aal_phy_reg_ops_t  rtl8261i_patch_reg_ops[ ] = {
        {AAL_PHY_MMD_WR, 31, 0xA436, 0xffff, 0x8023},
        {AAL_PHY_MMD_WR, 31, 0xA438, 0xffff, 0x6901},
        {AAL_PHY_MMD_WR, 31, 0xA436, 0xffff, 0xB82E},
        {AAL_PHY_MMD_WR, 31, 0xA438, 0xffff, 0x0001},
        {AAL_PHY_MMD_WR, 31, 0xB820, 0xffff, 0x0090},
        {AAL_PHY_MMD_WR, 31, 0xa436, 0xffff, 0xA016},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x0000},
        {AAL_PHY_MMD_WR, 31, 0xa436, 0xffff, 0xA012},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x0FF8},
        {AAL_PHY_MMD_WR, 31, 0xa436, 0xffff, 0xA014},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x0000},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x0000},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x0000},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x0000},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x0000},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x0000},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x0000},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x0000},
        {AAL_PHY_MMD_WR, 31, 0xa436, 0xffff, 0xA152},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x15AB},
        {AAL_PHY_MMD_WR, 31, 0xa436, 0xffff, 0xA154},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x3FFF},
        {AAL_PHY_MMD_WR, 31, 0xa436, 0xffff, 0xA156},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x3FFF},
        {AAL_PHY_MMD_WR, 31, 0xa436, 0xffff, 0xA158},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x3FFF},
        {AAL_PHY_MMD_WR, 31, 0xa436, 0xffff, 0xA15A},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x3FFF},
        {AAL_PHY_MMD_WR, 31, 0xa436, 0xffff, 0xA15C},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x3FFF},
        {AAL_PHY_MMD_WR, 31, 0xa436, 0xffff, 0xA15E},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x3FFF},
        {AAL_PHY_MMD_WR, 31, 0xa436, 0xffff, 0xA160},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x3FFF},
        {AAL_PHY_MMD_WR, 31, 0xa436, 0xffff, 0xA150},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x0001},
        {AAL_PHY_MMD_WR, 31, 0xa436, 0xffff, 0xA016},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x0020},
        {AAL_PHY_MMD_WR, 31, 0xa436, 0xffff, 0xA012},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x0000},
        {AAL_PHY_MMD_WR, 31, 0xa436, 0xffff, 0xA014},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x1800},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x8010},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x1800},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x80C5},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x1800},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x80CD},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x1800},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x80D9},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x1800},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x8115},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x1800},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x8120},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x1800},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x8173},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x1800},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x817E},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0xCD1C},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0xD703},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x40B2},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x8408},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0xD413},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x1000},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x149C},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x0C03},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x1502},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x8BC0},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x8C3F},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x9503},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0xAA10},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0xA120},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x0C18},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x0410},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0xA522},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x0C03},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x1502},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0xAE04},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x9503},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x8204},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x8304},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0xA706},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0xCD1D},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0xD1C4},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0xD045},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x1000},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x14A6},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0xD700},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x5FBA},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0xD706},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x5F61},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0xD700},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x6081},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0xD1D6},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0xD04C},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0xF003},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0xD115},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0xD04B},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0xA110},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0xD703},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x4072},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x8408},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0xF002},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0xA408},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x0C03},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x1502},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0xAE03},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x9503},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x1000},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x14A6},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0xD700},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x409A},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0xD706},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x4048},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0xF012},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0xD701},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x5F18},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x8110},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x8408},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x0C03},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x1502},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0xAE10},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x9503},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x1000},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x14A6},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0xD701},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x5FB9},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x0C03},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x1502},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x8E10},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x9503},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0xFFDF},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0xD199},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0xD05B},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0xCD1E},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0xD13B},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0xD045},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0xD700},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x60CF},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x6111},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x6153},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x6195},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x61D7},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0xF010},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x0C1F},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x0E03},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0xF00F},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x0C1F},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x0E03},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0xF00C},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x0C1F},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x0E03},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0xF009},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x0C1F},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x0E03},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0xF006},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x0C1F},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x0E03},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0xF003},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x0C1F},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x0E03},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x1000},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x14AC},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x0C03},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x1502},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x0C3F},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x0C12},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x9503},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x0C82},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x0780},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0xA190},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0xD703},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x4072},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x8408},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0xF002},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0xA408},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x0C03},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x1502},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0xAE03},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x9503},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x1000},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x14A6},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0xD700},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x625A},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0xD701},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x5F78},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x8190},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x8408},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x0C03},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x1502},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0xAE10},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x9503},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x1000},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x14A6},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0xD701},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x5FB9},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x0C03},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x1502},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x8E10},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x9503},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0xFFE2},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0xA190},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0xA580},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0xD703},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x4072},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x8408},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0xF002},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0xA408},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x0C03},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x1502},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0xAE03},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x9503},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x1000},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x14A6},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0xD700},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x409B},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0xD706},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x404A},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0xF013},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0xD701},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x5F18},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x8190},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x8408},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x8580},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x0C03},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x1502},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0xAE10},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x9503},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x1000},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x14A6},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0xD701},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x5FB9},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x0C03},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x1502},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x8E10},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x9503},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0xFFDD},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x1800},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x03EB},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0xA410},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0xD703},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x4072},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x8408},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0xF002},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0xA408},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x1800},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x0453},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0xD703},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x4112},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0xD700},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x4067},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x8418},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0xF005},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x0C18},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x0410},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0xF002},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0xA418},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x1800},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x0A40},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0xD703},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x3299},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x80DE},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0xD707},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x615F},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0xD703},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x6113},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0xD700},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x2739},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x0B15},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0xD707},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x607F},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x1800},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x0B15},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0xD700},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x37C9},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x8100},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x33A9},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x80F6},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0xD700},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x40C7},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0xD702},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x6094},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0xD17A},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0xD05A},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0xF010},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0xD17A},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0xD05A},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0xF00D},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0xD700},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x40C7},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0xD702},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x6094},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0xD1AB},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0xD059},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0xF006},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0xD17A},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0xD05A},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0xF003},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0xD17A},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0xD05A},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x1000},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x14A6},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0xD700},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x5FBB},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0xD703},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x3399},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x0B66},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0xD703},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x40D2},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0xD706},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x2211},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x0B66},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x1800},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x0B18},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0xD706},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x2B59},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x0B66},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x1800},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x0B18},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x8CC0},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0xD700},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x40A7},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0xD707},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x407F},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x8C07},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0xF003},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x0C07},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x0C03},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x1800},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x0CD6},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x9503},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0xD703},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x40B4},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x8408},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0xD413},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x1000},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x149C},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x0CA8},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x0288},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x0C03},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x1502},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0xAE04},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x9503},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0xA301},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0xA416},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0xD703},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x4074},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x8408},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0xF002},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0xA408},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0xA533},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0xA130},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x800A},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0xCD85},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0xD700},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x37C9},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x8143},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x33A9},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x8140},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0xD1A8},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0xD04B},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0xF006},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0xD1A8},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0xD04B},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0xF003},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0xD1A8},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0xD04B},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0xD703},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x3499},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x814A},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0xD707},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x615F},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0xD703},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x6113},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0xD700},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x2739},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x0E52},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0xD707},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x607F},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x1800},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x0E52},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0xD700},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x37C9},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x815E},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x33A9},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x815B},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0xD17A},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0xD05A},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0xF006},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0xD17A},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0xD05A},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0xF003},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0xD1B7},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0xD05A},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x1000},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x14A6},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0xD700},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x5FBB},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0xD703},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x3399},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x0E76},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0xD703},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x40D4},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0xD706},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x2211},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x0E76},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x1800},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x0E52},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0xD706},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x2B59},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x0E76},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x1800},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x0E52},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0xD700},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x2F89},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x8177},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0xF004},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x0C3F},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x0C3F},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0xF003},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x0C3F},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x0C24},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x1800},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x0770},
        {AAL_PHY_MMD_WR, 31, 0xa436, 0xffff, 0xA10E},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0xFFFF},
        {AAL_PHY_MMD_WR, 31, 0xa436, 0xffff, 0xA10C},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x076E},
        {AAL_PHY_MMD_WR, 31, 0xa436, 0xffff, 0xA10A},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x0E19},
        {AAL_PHY_MMD_WR, 31, 0xa436, 0xffff, 0xA108},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x0CD4},
        {AAL_PHY_MMD_WR, 31, 0xa436, 0xffff, 0xA106},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x0AE7},
        {AAL_PHY_MMD_WR, 31, 0xa436, 0xffff, 0xA104},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x0A39},
        {AAL_PHY_MMD_WR, 31, 0xa436, 0xffff, 0xA102},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x0452},
        {AAL_PHY_MMD_WR, 31, 0xa436, 0xffff, 0xA100},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x034A},
        {AAL_PHY_MMD_WR, 31, 0xa436, 0xffff, 0xA110},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x007F},
        {AAL_PHY_MMD_WR, 31, 0xa436, 0xffff, 0xA016},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x0020},
        {AAL_PHY_MMD_WR, 31, 0xa436, 0xffff, 0xA012},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x1FF8},
        {AAL_PHY_MMD_WR, 31, 0xa436, 0xffff, 0xA014},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0xD04C},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x0C3F},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0xD057},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x0000},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x0000},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x0000},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x0000},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x0000},
        {AAL_PHY_MMD_WR, 31, 0xa436, 0xffff, 0xA164},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x09F5},
        {AAL_PHY_MMD_WR, 31, 0xa436, 0xffff, 0xA166},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x076E},
        {AAL_PHY_MMD_WR, 31, 0xa436, 0xffff, 0xA168},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x02D3},
        {AAL_PHY_MMD_WR, 31, 0xa436, 0xffff, 0xA16A},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x0000},
        {AAL_PHY_MMD_WR, 31, 0xa436, 0xffff, 0xA16C},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x0000},
        {AAL_PHY_MMD_WR, 31, 0xa436, 0xffff, 0xA16E},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x0000},
        {AAL_PHY_MMD_WR, 31, 0xa436, 0xffff, 0xA170},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x0000},
        {AAL_PHY_MMD_WR, 31, 0xa436, 0xffff, 0xA172},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x0000},
        {AAL_PHY_MMD_WR, 31, 0xa436, 0xffff, 0xA162},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x0007},
        {AAL_PHY_MMD_WR, 31, 0xa436, 0xffff, 0xB87C},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x8AEF},
        {AAL_PHY_MMD_WR, 31, 0xa436, 0xffff, 0xB87E},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0xAF8B},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x13AF},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x8B7F},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0xAF8B},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x82AF},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x8B91},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0xAF8C},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x20AF},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x8C2E},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0xAF8C},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x35AF},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x8CFD},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x52AE},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x40F0},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0xAC8A},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x54AC},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x88F0},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0xADAE},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x0231},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x62E0},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x8A09},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0xE18A},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x0AEF},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x640C},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x6702},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x6D8A},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0xBF65},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0xAF02},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x635A},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x3928},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0xAD2F},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x17BF},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x64DD},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x0263},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x5AAC},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x2809},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0xBF64},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0xE002},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x635A},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0xAD28},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x05E1},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x8A76},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0xAE03},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0xE18A},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x081F},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x000C},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x49EF},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x6402},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x6D8A},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0xBF68},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x9402},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x635A},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0xAC28},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x20BF},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x6891},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x0263},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x5AAC},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x2817},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0xBF6A},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0xDD02},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x635A},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0xAD2D},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x0379},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x3F11},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x1F00},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0xEF64},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x0C63},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0xD307},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x026C},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x920D},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x73AF},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x3112},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0xAF31},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x5ABF},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x6561},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x0263},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x5ABF},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x8B07},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x0263},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x3BAF},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x5B72},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0xA204},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x03AF},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x5C68},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0xBF65},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x6102},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x635A},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0xAC28},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x0BAC},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x290C},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0xAC2A},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x0DAC},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x2B0E},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0xAE15},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0xD100},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0xAE0A},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0xD101},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0xAE06},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0xD102},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0xAE02},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0xD103},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x1F12},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0xA100},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x02AE},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x1EEF},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x12BF},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x8B0D},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x0263},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x3BD3},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x00D6},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0xC364},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0xD000},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0xE18A},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x751A},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x64D0},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x00E1},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x8A74},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x1A64},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0xA310},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x0312},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0xAEB0},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0xF705},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0xEEFF},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0xD200},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0xEF96},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0xD8F6},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x05D1},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x00EF},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x755F},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x00FF},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x3F00},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x04AD},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x5F02},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x0D41},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0xEF75},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x5F00},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0xFF3F},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x0006},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0xAD5F},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x020D},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x41EF},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x74EF},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x13BF},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x6A89},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x0263},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x3BEF},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x47BF},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x8B0A},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x0263},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x3B2E},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x0032},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x13AE},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0xBB02},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x6C4C},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0xD10F},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0xBF8B},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x0702},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x633B},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0xAF5B},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x40EE},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x8A76},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x40AF},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x2F58},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x028C},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x3EE1},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x88B0},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0xAF36},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x8AF8},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0xF9FA},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0xFBEF},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x69FA},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0xBF64},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0xD102},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x635A},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0xAC28},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x1DBF},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x64D4},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x0263},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x5AAC},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x2814},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0xBF64},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0xD702},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x635A},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0xAC28},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x13BF},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x64DA},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x0263},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x5AAC},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x280A},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0xAE10},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0xD6C6},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x84D7},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x8FF7},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0xAE0E},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0xD6C6},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x94D7},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x8FFA},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0xAE06},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0xD6C6},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0xA4D7},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x8FFD},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0xD200},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0xBF65},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0xAF02},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x635A},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0xEF97},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0xDB1B},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x45AD},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x2702},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0xAE2B},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0xBF65},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0xAF02},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x635A},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x17EF},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x97DB},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x1B45},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0xAD27},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x052E},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x0004},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0xAE17},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0xBF65},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0xAF02},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x635A},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x17EF},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x97DB},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x1B45},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0xAD27},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x052E},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x0008},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0xAE03},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x2E00},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x0CF7},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x05EE},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0xFFD2},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x00EF},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x96D9},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0xF605},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0xBF68},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x1302},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x633B},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0xF705},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0xEEFF},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0xD200},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x16EF},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x96D9},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0xF605},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0xBF68},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x1602},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x633B},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0xF705},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0xEEFF},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0xD200},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x16EF},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x96D8},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x19D9},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0xF605},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0xBF8B},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x1002},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x633B},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0xFEEF},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x96FF},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0xFEFD},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0xFC04},
        {AAL_PHY_MMD_WR, 31, 0xa436, 0xffff, 0xB85E},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x30D7},
        {AAL_PHY_MMD_WR, 31, 0xa436, 0xffff, 0xB860},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x3157},
        {AAL_PHY_MMD_WR, 31, 0xa436, 0xffff, 0xB862},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x5B6C},
        {AAL_PHY_MMD_WR, 31, 0xa436, 0xffff, 0xB864},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x5C03},
        {AAL_PHY_MMD_WR, 31, 0xa436, 0xffff, 0xB886},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x5B3D},
        {AAL_PHY_MMD_WR, 31, 0xa436, 0xffff, 0xB888},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x2F54},
        {AAL_PHY_MMD_WR, 31, 0xa436, 0xffff, 0xB88A},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x3687},
        {AAL_PHY_MMD_WR, 31, 0xa436, 0xffff, 0xB88C},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0xFFFF},
        {AAL_PHY_MMD_WR, 31, 0xa436, 0xffff, 0xB838},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x007F},
        {AAL_PHY_MMD_WR, 31, 0xB820, 0xffff, 0x0010},
        {AAL_PHY_MMD_WR, 31, 0xa436, 0xffff, 0x862B},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0xAF86},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x43AF},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x8682},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0xAF86},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x82AF},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x8682},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0xAF86},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x82AF},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x8682},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0xAF86},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x82AF},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x8682},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0xBF86},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x7602},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x73E7},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0xBF77},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x4402},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x73C8},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0xBF86},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x7902},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x73E7},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0xBF77},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x4702},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x73C8},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0xBF86},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x7C02},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x73E7},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0xBF77},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x4A02},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x73C8},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0xBF86},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x7F02},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x73E7},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0xBF77},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x4D02},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x73C8},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0xAF26},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x7230},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0xBCE2},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x74BC},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0xE2B8},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0xBCE2},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0xFCBC},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0xE200},
        {AAL_PHY_MMD_WR, 31, 0xa436, 0xffff, 0xB818},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x264E},
        {AAL_PHY_MMD_WR, 31, 0xa436, 0xffff, 0xB81A},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0xFFFF},
        {AAL_PHY_MMD_WR, 31, 0xa436, 0xffff, 0xB81C},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0xFFFF},
        {AAL_PHY_MMD_WR, 31, 0xa436, 0xffff, 0xB81E},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0xFFFF},
        {AAL_PHY_MMD_WR, 31, 0xa436, 0xffff, 0xB850},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0xFFFF},
        {AAL_PHY_MMD_WR, 31, 0xa436, 0xffff, 0xB852},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0xFFFF},
        {AAL_PHY_MMD_WR, 31, 0xa436, 0xffff, 0xB878},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0xFFFF},
        {AAL_PHY_MMD_WR, 31, 0xa436, 0xffff, 0xB884},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0xFFFF},
        {AAL_PHY_MMD_WR, 31, 0xa436, 0xffff, 0xB832},
        {AAL_PHY_MMD_WR, 31, 0xa438, 0xffff, 0x0001},
        {AAL_PHY_MMD_WR, 31, 0xb896, 0xffff, 0x0000},
        {AAL_PHY_MMD_WR, 31, 0xb892, 0xffff, 0x0000},
        {AAL_PHY_MMD_WR, 31, 0xB88E, 0xffff, 0xc0a5},
        {AAL_PHY_MMD_WR, 31, 0xB890, 0xffff, 0x1010},
        {AAL_PHY_MMD_WR, 31, 0xB88E, 0xffff, 0xc0a6},
        {AAL_PHY_MMD_WR, 31, 0xB890, 0xffff, 0x1003},
        {AAL_PHY_MMD_WR, 31, 0xB88E, 0xffff, 0xc0a7},
        {AAL_PHY_MMD_WR, 31, 0xB890, 0xffff, 0x1010},
        {AAL_PHY_MMD_WR, 31, 0xB88E, 0xffff, 0xc0a8},
        {AAL_PHY_MMD_WR, 31, 0xB890, 0xffff, 0x1002},
        {AAL_PHY_MMD_WR, 31, 0xB88E, 0xffff, 0xc0a9},
        {AAL_PHY_MMD_WR, 31, 0xB890, 0xffff, 0x1010},
        {AAL_PHY_MMD_WR, 31, 0xB88E, 0xffff, 0xc0aa},
        {AAL_PHY_MMD_WR, 31, 0xB890, 0xffff, 0x1001},
        {AAL_PHY_MMD_WR, 31, 0xB88E, 0xffff, 0xc0e3},
        {AAL_PHY_MMD_WR, 31, 0xB890, 0xffff, 0xECEC},
        {AAL_PHY_MMD_WR, 31, 0xB88E, 0xffff, 0xc0e4},
        {AAL_PHY_MMD_WR, 31, 0xB890, 0xffff, 0xEC37},
        {AAL_PHY_MMD_WR, 31, 0xB88E, 0xffff, 0xc0e5},
        {AAL_PHY_MMD_WR, 31, 0xB890, 0xffff, 0xECEC},
        {AAL_PHY_MMD_WR, 31, 0xB88E, 0xffff, 0xc0e6},
        {AAL_PHY_MMD_WR, 31, 0xB890, 0xffff, 0xEC92},
        {AAL_PHY_MMD_WR, 31, 0xB88E, 0xffff, 0xc0e7},
        {AAL_PHY_MMD_WR, 31, 0xB890, 0xffff, 0xECEC},
        {AAL_PHY_MMD_WR, 31, 0xB88E, 0xffff, 0xc0e8},
        {AAL_PHY_MMD_WR, 31, 0xB890, 0xffff, 0xECEE},
        {AAL_PHY_MMD_WR, 31, 0xB88E, 0xffff, 0xc06e},
        {AAL_PHY_MMD_WR, 31, 0xB890, 0xffff, 0xDC9F},
        {AAL_PHY_MMD_WR, 31, 0xB88E, 0xffff, 0xc06f},
        {AAL_PHY_MMD_WR, 31, 0xB890, 0xffff, 0xDCFF},
        {AAL_PHY_MMD_WR, 31, 0xB88E, 0xffff, 0xc070},
        {AAL_PHY_MMD_WR, 31, 0xB890, 0xffff, 0xFFA6},
        {AAL_PHY_MMD_WR, 31, 0xB88E, 0xffff, 0xc071},
        {AAL_PHY_MMD_WR, 31, 0xB890, 0xffff, 0xFFFF},
        {AAL_PHY_MMD_WR, 31, 0xB88E, 0xffff, 0xc072},
        {AAL_PHY_MMD_WR, 31, 0xB890, 0xffff, 0xFFB7},
        {AAL_PHY_MMD_WR, 31, 0xB88E, 0xffff, 0xc073},
        {AAL_PHY_MMD_WR, 31, 0xB890, 0xffff, 0xFFFF},
        {AAL_PHY_MMD_WR, 31, 0xB88E, 0xffff, 0xc074},
        {AAL_PHY_MMD_WR, 31, 0xB890, 0xffff, 0xFFC5},
        {AAL_PHY_MMD_WR, 31, 0xB88E, 0xffff, 0xc075},
        {AAL_PHY_MMD_WR, 31, 0xB890, 0xffff, 0xFFFF},
        {AAL_PHY_MMD_WR, 31, 0xB88E, 0xffff, 0xc076},
        {AAL_PHY_MMD_WR, 31, 0xB890, 0xffff, 0xFFBA},
        {AAL_PHY_MMD_WR, 31, 0xB88E, 0xffff, 0xc077},
        {AAL_PHY_MMD_WR, 31, 0xB890, 0xffff, 0xFFFF},
        {AAL_PHY_MMD_WR, 31, 0xB88E, 0xffff, 0xc078},
        {AAL_PHY_MMD_WR, 31, 0xB890, 0xffff, 0xFFBE},
        {AAL_PHY_MMD_WR, 31, 0xB88E, 0xffff, 0xc079},
        {AAL_PHY_MMD_WR, 31, 0xB890, 0xffff, 0xFFFF},
        {AAL_PHY_MMD_WR, 31, 0xB88E, 0xffff, 0xc07a},
        {AAL_PHY_MMD_WR, 31, 0xB890, 0xffff, 0xFFBE},
        {AAL_PHY_MMD_WR, 31, 0xB88E, 0xffff, 0xc07b},
        {AAL_PHY_MMD_WR, 31, 0xB890, 0xffff, 0xFFFF},
        {AAL_PHY_MMD_WR, 31, 0xB88E, 0xffff, 0xc057},
        {AAL_PHY_MMD_WR, 31, 0xB890, 0xffff, 0xB499},
        {AAL_PHY_MMD_WR, 31, 0xB88E, 0xffff, 0xc041},
        {AAL_PHY_MMD_WR, 31, 0xB890, 0xffff, 0x889C},
        {AAL_PHY_MMD_WR, 31, 0xB88E, 0xffff, 0xc042},
        {AAL_PHY_MMD_WR, 31, 0xB890, 0xffff, 0x9F92},
        {AAL_PHY_MMD_WR, 31, 0xB88E, 0xffff, 0xc386},
        {AAL_PHY_MMD_WR, 31, 0xB890, 0xffff, 0x6269},
        {AAL_PHY_MMD_WR, 31, 0xB88E, 0xffff, 0xc387},
        {AAL_PHY_MMD_WR, 31, 0xB890, 0xffff, 0x626F},
        {AAL_PHY_MMD_WR, 31, 0xB88E, 0xffff, 0xc388},
        {AAL_PHY_MMD_WR, 31, 0xB890, 0xffff, 0x7277},
        {AAL_PHY_MMD_WR, 31, 0xB88E, 0xffff, 0xc389},
        {AAL_PHY_MMD_WR, 31, 0xB890, 0xffff, 0x727A},
        {AAL_PHY_MMD_WR, 31, 0xB88E, 0xffff, 0xc3b8},
        {AAL_PHY_MMD_WR, 31, 0xB890, 0xffff, 0x3742},
        {AAL_PHY_MMD_WR, 31, 0xB88E, 0xffff, 0xc3b9},
        {AAL_PHY_MMD_WR, 31, 0xB890, 0xffff, 0x374F},
        {AAL_PHY_MMD_WR, 31, 0xB88E, 0xffff, 0xc3ba},
        {AAL_PHY_MMD_WR, 31, 0xB890, 0xffff, 0x5768},
        {AAL_PHY_MMD_WR, 31, 0xB88E, 0xffff, 0xc3bb},
        {AAL_PHY_MMD_WR, 31, 0xB890, 0xffff, 0x5766},
        {AAL_PHY_MMD_WR, 31, 0xB88E, 0xffff, 0xc3ea},
        {AAL_PHY_MMD_WR, 31, 0xB890, 0xffff, 0x101A},
        {AAL_PHY_MMD_WR, 31, 0xB88E, 0xffff, 0xc3eb},
        {AAL_PHY_MMD_WR, 31, 0xB890, 0xffff, 0x1024},
        {AAL_PHY_MMD_WR, 31, 0xB88E, 0xffff, 0xc3ec},
        {AAL_PHY_MMD_WR, 31, 0xB890, 0xffff, 0x2F47},
        {AAL_PHY_MMD_WR, 31, 0xB88E, 0xffff, 0xc3ed},
        {AAL_PHY_MMD_WR, 31, 0xB890, 0xffff, 0x2F3E},
        {AAL_PHY_MMD_WR, 31, 0xB88E, 0xffff, 0xc41c},
        {AAL_PHY_MMD_WR, 31, 0xB890, 0xffff, 0xEFF8},
        {AAL_PHY_MMD_WR, 31, 0xB88E, 0xffff, 0xc41d},
        {AAL_PHY_MMD_WR, 31, 0xB890, 0xffff, 0xEFFC},
        {AAL_PHY_MMD_WR, 31, 0xB88E, 0xffff, 0xc41e},
        {AAL_PHY_MMD_WR, 31, 0xB890, 0xffff, 0x061C},
        {AAL_PHY_MMD_WR, 31, 0xB88E, 0xffff, 0xc41f},
        {AAL_PHY_MMD_WR, 31, 0xB890, 0xffff, 0x060E},
        {AAL_PHY_MMD_WR, 31, 0xB88E, 0xffff, 0xc44e},
        {AAL_PHY_MMD_WR, 31, 0xB890, 0xffff, 0xE0E4},
        {AAL_PHY_MMD_WR, 31, 0xB88E, 0xffff, 0xc44f},
        {AAL_PHY_MMD_WR, 31, 0xB890, 0xffff, 0xE0E5},
        {AAL_PHY_MMD_WR, 31, 0xB88E, 0xffff, 0xc450},
        {AAL_PHY_MMD_WR, 31, 0xB890, 0xffff, 0xEAF7},
        {AAL_PHY_MMD_WR, 31, 0xB88E, 0xffff, 0xc451},
        {AAL_PHY_MMD_WR, 31, 0xB890, 0xffff, 0xEAEA},
        {AAL_PHY_MMD_WR, 31, 0xB88E, 0xffff, 0xc480},
        {AAL_PHY_MMD_WR, 31, 0xB890, 0xffff, 0xDEE0},
        {AAL_PHY_MMD_WR, 31, 0xB88E, 0xffff, 0xc481},
        {AAL_PHY_MMD_WR, 31, 0xB890, 0xffff, 0xDEDD},
        {AAL_PHY_MMD_WR, 31, 0xB88E, 0xffff, 0xc482},
        {AAL_PHY_MMD_WR, 31, 0xB890, 0xffff, 0xDEE4},
        {AAL_PHY_MMD_WR, 31, 0xB88E, 0xffff, 0xc483},
        {AAL_PHY_MMD_WR, 31, 0xB890, 0xffff, 0xDEDB},
        {AAL_PHY_MMD_WR, 31, 0xB88E, 0xffff, 0xc4b2},
        {AAL_PHY_MMD_WR, 31, 0xB890, 0xffff, 0xE1E2},
        {AAL_PHY_MMD_WR, 31, 0xB88E, 0xffff, 0xc4b3},
        {AAL_PHY_MMD_WR, 31, 0xB890, 0xffff, 0xE1DD},
        {AAL_PHY_MMD_WR, 31, 0xB88E, 0xffff, 0xc4b4},
        {AAL_PHY_MMD_WR, 31, 0xB890, 0xffff, 0xDCDB},
        {AAL_PHY_MMD_WR, 31, 0xB88E, 0xffff, 0xc4b5},
        {AAL_PHY_MMD_WR, 31, 0xB890, 0xffff, 0xDCD6},
        {AAL_PHY_MMD_WR, 31, 0xB88E, 0xffff, 0xc4e4},
        {AAL_PHY_MMD_WR, 31, 0xB890, 0xffff, 0xDFE1},
        {AAL_PHY_MMD_WR, 31, 0xB88E, 0xffff, 0xc4e5},
        {AAL_PHY_MMD_WR, 31, 0xB890, 0xffff, 0xDFDB},
        {AAL_PHY_MMD_WR, 31, 0xB88E, 0xffff, 0xc4e6},
        {AAL_PHY_MMD_WR, 31, 0xB890, 0xffff, 0xD6D0},
        {AAL_PHY_MMD_WR, 31, 0xB88E, 0xffff, 0xc4e7},
        {AAL_PHY_MMD_WR, 31, 0xB890, 0xffff, 0xD6CE},
        {AAL_PHY_MMD_WR, 31, 0xB88E, 0xffff, 0xc516},
        {AAL_PHY_MMD_WR, 31, 0xB890, 0xffff, 0xE1E0},
        {AAL_PHY_MMD_WR, 31, 0xB88E, 0xffff, 0xc517},
        {AAL_PHY_MMD_WR, 31, 0xB890, 0xffff, 0xE1DA},
        {AAL_PHY_MMD_WR, 31, 0xB88E, 0xffff, 0xc518},
        {AAL_PHY_MMD_WR, 31, 0xB890, 0xffff, 0xD3C9},
        {AAL_PHY_MMD_WR, 31, 0xB88E, 0xffff, 0xc519},
        {AAL_PHY_MMD_WR, 31, 0xB890, 0xffff, 0xD3C9},
        {AAL_PHY_MMD_WR, 31, 0xB88E, 0xffff, 0xc548},
        {AAL_PHY_MMD_WR, 31, 0xB890, 0xffff, 0xE9E7},
        {AAL_PHY_MMD_WR, 31, 0xB88E, 0xffff, 0xc549},
        {AAL_PHY_MMD_WR, 31, 0xB890, 0xffff, 0xE9E0},
        {AAL_PHY_MMD_WR, 31, 0xB88E, 0xffff, 0xc54a},
        {AAL_PHY_MMD_WR, 31, 0xB890, 0xffff, 0xDACC},
        {AAL_PHY_MMD_WR, 31, 0xB88E, 0xffff, 0xc54b},
        {AAL_PHY_MMD_WR, 31, 0xB890, 0xffff, 0xDAD1},
        {AAL_PHY_MMD_WR, 31, 0xB88E, 0xffff, 0xc57a},
        {AAL_PHY_MMD_WR, 31, 0xB890, 0xffff, 0xF0EC},
        {AAL_PHY_MMD_WR, 31, 0xB88E, 0xffff, 0xc57b},
        {AAL_PHY_MMD_WR, 31, 0xB890, 0xffff, 0xF0E6},
        {AAL_PHY_MMD_WR, 31, 0xB88E, 0xffff, 0xc57c},
        {AAL_PHY_MMD_WR, 31, 0xB890, 0xffff, 0xE1D2},
        {AAL_PHY_MMD_WR, 31, 0xB88E, 0xffff, 0xc57d},
        {AAL_PHY_MMD_WR, 31, 0xB890, 0xffff, 0xE1DC},
        {AAL_PHY_MMD_WR, 31, 0xB88E, 0xffff, 0xc5ac},
        {AAL_PHY_MMD_WR, 31, 0xB890, 0xffff, 0xF1EA},
        {AAL_PHY_MMD_WR, 31, 0xB88E, 0xffff, 0xc5ad},
        {AAL_PHY_MMD_WR, 31, 0xB890, 0xffff, 0xF1E7},
        {AAL_PHY_MMD_WR, 31, 0xB88E, 0xffff, 0xc5ae},
        {AAL_PHY_MMD_WR, 31, 0xB890, 0xffff, 0xE2D2},
        {AAL_PHY_MMD_WR, 31, 0xB88E, 0xffff, 0xc5af},
        {AAL_PHY_MMD_WR, 31, 0xB890, 0xffff, 0xE2DE},
        {AAL_PHY_MMD_WR, 31, 0xB88E, 0xffff, 0xc5de},
        {AAL_PHY_MMD_WR, 31, 0xB890, 0xffff, 0xF4EA},
        {AAL_PHY_MMD_WR, 31, 0xB88E, 0xffff, 0xc5df},
        {AAL_PHY_MMD_WR, 31, 0xB890, 0xffff, 0xF4E9},
        {AAL_PHY_MMD_WR, 31, 0xB88E, 0xffff, 0xc5e0},
        {AAL_PHY_MMD_WR, 31, 0xB890, 0xffff, 0xE4D6},
        {AAL_PHY_MMD_WR, 31, 0xB88E, 0xffff, 0xc5e1},
        {AAL_PHY_MMD_WR, 31, 0xB890, 0xffff, 0xE4E0},
        {AAL_PHY_MMD_WR, 31, 0xB88E, 0xffff, 0xc610},
        {AAL_PHY_MMD_WR, 31, 0xB890, 0xffff, 0xFEF3},
        {AAL_PHY_MMD_WR, 31, 0xB88E, 0xffff, 0xc611},
        {AAL_PHY_MMD_WR, 31, 0xB890, 0xffff, 0xFEF3},
        {AAL_PHY_MMD_WR, 31, 0xB88E, 0xffff, 0xc612},
        {AAL_PHY_MMD_WR, 31, 0xB890, 0xffff, 0xEFE7},
        {AAL_PHY_MMD_WR, 31, 0xB88E, 0xffff, 0xc613},
        {AAL_PHY_MMD_WR, 31, 0xB890, 0xffff, 0xEFEE},
        {AAL_PHY_MMD_WR, 31, 0xB88E, 0xffff, 0xc642},
        {AAL_PHY_MMD_WR, 31, 0xB890, 0xffff, 0x06FE},
        {AAL_PHY_MMD_WR, 31, 0xB88E, 0xffff, 0xc643},
        {AAL_PHY_MMD_WR, 31, 0xB890, 0xffff, 0x06FD},
        {AAL_PHY_MMD_WR, 31, 0xB88E, 0xffff, 0xc644},
        {AAL_PHY_MMD_WR, 31, 0xB890, 0xffff, 0xFCFA},
        {AAL_PHY_MMD_WR, 31, 0xB88E, 0xffff, 0xc645},
        {AAL_PHY_MMD_WR, 31, 0xB890, 0xffff, 0xFCFE},
        {AAL_PHY_MMD_WR, 31, 0xB88E, 0xffff, 0xc674},
        {AAL_PHY_MMD_WR, 31, 0xB890, 0xffff, 0x0300},
        {AAL_PHY_MMD_WR, 31, 0xB88E, 0xffff, 0xc675},
        {AAL_PHY_MMD_WR, 31, 0xB890, 0xffff, 0x0301},
        {AAL_PHY_MMD_WR, 31, 0xB88E, 0xffff, 0xc676},
        {AAL_PHY_MMD_WR, 31, 0xB890, 0xffff, 0x0000},
        {AAL_PHY_MMD_WR, 31, 0xB88E, 0xffff, 0xc677},
        {AAL_PHY_MMD_WR, 31, 0xB890, 0xffff, 0x0002},
        {AAL_PHY_MMD_WR, 31, 0xB88E, 0xffff, 0xc09c},
        {AAL_PHY_MMD_WR, 31, 0xB890, 0xffff, 0x7132},
        {AAL_PHY_MMD_WR, 31, 0xB88E, 0xffff, 0xc09d},
        {AAL_PHY_MMD_WR, 31, 0xB890, 0xffff, 0x7164},
        {AAL_PHY_MMD_WR, 31, 0xB88E, 0xffff, 0xc09e},
        {AAL_PHY_MMD_WR, 31, 0xB890, 0xffff, 0x5D2A},
        {AAL_PHY_MMD_WR, 31, 0xB88E, 0xffff, 0xc09f},
        {AAL_PHY_MMD_WR, 31, 0xB890, 0xffff, 0x5D54},
        {AAL_PHY_MMD_WR, 31, 0xB88E, 0xffff, 0xc0a0},
        {AAL_PHY_MMD_WR, 31, 0xB890, 0xffff, 0x4B23},
        {AAL_PHY_MMD_WR, 31, 0xB88E, 0xffff, 0xc0da},
        {AAL_PHY_MMD_WR, 31, 0xB890, 0xffff, 0x8328},
        {AAL_PHY_MMD_WR, 31, 0xB88E, 0xffff, 0xc0db},
        {AAL_PHY_MMD_WR, 31, 0xB890, 0xffff, 0x8313},
        {AAL_PHY_MMD_WR, 31, 0xB88E, 0xffff, 0xc0dc},
        {AAL_PHY_MMD_WR, 31, 0xB890, 0xffff, 0x4750},
        {AAL_PHY_MMD_WR, 31, 0xB88E, 0xffff, 0xc0dd},
        {AAL_PHY_MMD_WR, 31, 0xB890, 0xffff, 0x476D},
        {AAL_PHY_MMD_WR, 31, 0xB88E, 0xffff, 0xc0de},
        {AAL_PHY_MMD_WR, 31, 0xB890, 0xffff, 0x725E},
        {AAL_PHY_MMD_WR, 31, 0xB88E, 0xffff, 0xc108},
        {AAL_PHY_MMD_WR, 31, 0xB890, 0xffff, 0x3D18},
        {AAL_PHY_MMD_WR, 31, 0xB88E, 0xffff, 0xc146},
        {AAL_PHY_MMD_WR, 31, 0xB890, 0xffff, 0x40B0},
        {AAL_PHY_MMD_WR, 31, 0xB88E, 0xffff, 0xc109},
        {AAL_PHY_MMD_WR, 31, 0xB890, 0xffff, 0x3D3D},
        {AAL_PHY_MMD_WR, 31, 0xB88E, 0xffff, 0xc147},
        {AAL_PHY_MMD_WR, 31, 0xB890, 0xffff, 0x4040},
        {AAL_PHY_MMD_WR, 31, 0xB88E, 0xffff, 0xc10a},
        {AAL_PHY_MMD_WR, 31, 0xB890, 0xffff, 0x3D20},
        {AAL_PHY_MMD_WR, 31, 0xB88E, 0xffff, 0xc148},
        {AAL_PHY_MMD_WR, 31, 0xB890, 0xffff, 0x40D0},
        {AAL_PHY_MMD_WR, 31, 0xB88E, 0xffff, 0xc10b},
        {AAL_PHY_MMD_WR, 31, 0xB890, 0xffff, 0x3D3D},
        {AAL_PHY_MMD_WR, 31, 0xB88E, 0xffff, 0xc149},
        {AAL_PHY_MMD_WR, 31, 0xB890, 0xffff, 0x4040},
        {AAL_PHY_MMD_WR, 31, 0xB88E, 0xffff, 0xc10c},
        {AAL_PHY_MMD_WR, 31, 0xB890, 0xffff, 0x452A},
        {AAL_PHY_MMD_WR, 31, 0xB88E, 0xffff, 0xc14a},
        {AAL_PHY_MMD_WR, 31, 0xB890, 0xffff, 0x6030},
        {AAL_PHY_MMD_WR, 31, 0xB88E, 0xffff, 0xc10d},
        {AAL_PHY_MMD_WR, 31, 0xB890, 0xffff, 0x4545},
        {AAL_PHY_MMD_WR, 31, 0xB88E, 0xffff, 0xc14b},
        {AAL_PHY_MMD_WR, 31, 0xB890, 0xffff, 0x6060},
        {AAL_PHY_MMD_WR, 31, 0xB88E, 0xffff, 0xc10e},
        {AAL_PHY_MMD_WR, 31, 0xB890, 0xffff, 0x4536},
        {AAL_PHY_MMD_WR, 31, 0xB88E, 0xffff, 0xc14c},
        {AAL_PHY_MMD_WR, 31, 0xB890, 0xffff, 0x6010},
        {AAL_PHY_MMD_WR, 31, 0xB88E, 0xffff, 0xc10f},
        {AAL_PHY_MMD_WR, 31, 0xB890, 0xffff, 0x4545},
        {AAL_PHY_MMD_WR, 31, 0xB88E, 0xffff, 0xc14d},
        {AAL_PHY_MMD_WR, 31, 0xB890, 0xffff, 0x6060},
        {AAL_PHY_MMD_WR, 31, 0xB88E, 0xffff, 0xc110},
        {AAL_PHY_MMD_WR, 31, 0xB890, 0xffff, 0x4502},
        {AAL_PHY_MMD_WR, 31, 0xB88E, 0xffff, 0xc14e},
        {AAL_PHY_MMD_WR, 31, 0xB890, 0xffff, 0x6080},
        {AAL_PHY_MMD_WR, 31, 0xB88E, 0xffff, 0xc377},
        {AAL_PHY_MMD_WR, 31, 0xB890, 0xffff, 0x636D},
        {AAL_PHY_MMD_WR, 31, 0xB88E, 0xffff, 0xc378},
        {AAL_PHY_MMD_WR, 31, 0xB890, 0xffff, 0x6D6B},
        {AAL_PHY_MMD_WR, 31, 0xB88E, 0xffff, 0xc379},
        {AAL_PHY_MMD_WR, 31, 0xB890, 0xffff, 0x6D6D},
        {AAL_PHY_MMD_WR, 31, 0xB88E, 0xffff, 0xc3a9},
        {AAL_PHY_MMD_WR, 31, 0xB890, 0xffff, 0x3853},
        {AAL_PHY_MMD_WR, 31, 0xB88E, 0xffff, 0xc3aa},
        {AAL_PHY_MMD_WR, 31, 0xB890, 0xffff, 0x534A},
        {AAL_PHY_MMD_WR, 31, 0xB88E, 0xffff, 0xc3ab},
        {AAL_PHY_MMD_WR, 31, 0xB890, 0xffff, 0x5353},
        {AAL_PHY_MMD_WR, 31, 0xB88E, 0xffff, 0xc3db},
        {AAL_PHY_MMD_WR, 31, 0xB890, 0xffff, 0x0E2C},
        {AAL_PHY_MMD_WR, 31, 0xB88E, 0xffff, 0xc3dc},
        {AAL_PHY_MMD_WR, 31, 0xB890, 0xffff, 0x2C1D},
        {AAL_PHY_MMD_WR, 31, 0xB88E, 0xffff, 0xc3dd},
        {AAL_PHY_MMD_WR, 31, 0xB890, 0xffff, 0x2C2C},
        {AAL_PHY_MMD_WR, 31, 0xB88E, 0xffff, 0xc40d},
        {AAL_PHY_MMD_WR, 31, 0xB890, 0xffff, 0xEC01},
        {AAL_PHY_MMD_WR, 31, 0xB88E, 0xffff, 0xc40e},
        {AAL_PHY_MMD_WR, 31, 0xB890, 0xffff, 0x01F5},
        {AAL_PHY_MMD_WR, 31, 0xB88E, 0xffff, 0xc40f},
        {AAL_PHY_MMD_WR, 31, 0xB890, 0xffff, 0x0101},
        {AAL_PHY_MMD_WR, 31, 0xB88E, 0xffff, 0xc43f},
        {AAL_PHY_MMD_WR, 31, 0xB890, 0xffff, 0xDBE8},
        {AAL_PHY_MMD_WR, 31, 0xB88E, 0xffff, 0xc440},
        {AAL_PHY_MMD_WR, 31, 0xB890, 0xffff, 0xE8DD},
        {AAL_PHY_MMD_WR, 31, 0xB88E, 0xffff, 0xc441},
        {AAL_PHY_MMD_WR, 31, 0xB890, 0xffff, 0xE8E8},
        {AAL_PHY_MMD_WR, 31, 0xB88E, 0xffff, 0xc471},
        {AAL_PHY_MMD_WR, 31, 0xB890, 0xffff, 0xD2D7},
        {AAL_PHY_MMD_WR, 31, 0xB88E, 0xffff, 0xc472},
        {AAL_PHY_MMD_WR, 31, 0xB890, 0xffff, 0xD7CF},
        {AAL_PHY_MMD_WR, 31, 0xB88E, 0xffff, 0xc473},
        {AAL_PHY_MMD_WR, 31, 0xB890, 0xffff, 0xD7D7},
        {AAL_PHY_MMD_WR, 31, 0xB88E, 0xffff, 0xc4a3},
        {AAL_PHY_MMD_WR, 31, 0xB890, 0xffff, 0xD3D0},
        {AAL_PHY_MMD_WR, 31, 0xB88E, 0xffff, 0xc4a4},
        {AAL_PHY_MMD_WR, 31, 0xB890, 0xffff, 0xD0CC},
        {AAL_PHY_MMD_WR, 31, 0xB88E, 0xffff, 0xc4a5},
        {AAL_PHY_MMD_WR, 31, 0xB890, 0xffff, 0xD0D0},
        {AAL_PHY_MMD_WR, 31, 0xB88E, 0xffff, 0xc4d5},
        {AAL_PHY_MMD_WR, 31, 0xB890, 0xffff, 0xD7CC},
        {AAL_PHY_MMD_WR, 31, 0xB88E, 0xffff, 0xc4d6},
        {AAL_PHY_MMD_WR, 31, 0xB890, 0xffff, 0xCCCE},
        {AAL_PHY_MMD_WR, 31, 0xB88E, 0xffff, 0xc4d7},
        {AAL_PHY_MMD_WR, 31, 0xB890, 0xffff, 0xCCCC},
        {AAL_PHY_MMD_WR, 31, 0xB88E, 0xffff, 0xc507},
        {AAL_PHY_MMD_WR, 31, 0xB890, 0xffff, 0xE0CC},
        {AAL_PHY_MMD_WR, 31, 0xB88E, 0xffff, 0xc508},
        {AAL_PHY_MMD_WR, 31, 0xB890, 0xffff, 0xCCD5},
        {AAL_PHY_MMD_WR, 31, 0xB88E, 0xffff, 0xc509},
        {AAL_PHY_MMD_WR, 31, 0xB890, 0xffff, 0xCCCC},
        {AAL_PHY_MMD_WR, 31, 0xB88E, 0xffff, 0xc539},
        {AAL_PHY_MMD_WR, 31, 0xB890, 0xffff, 0xE9D6},
        {AAL_PHY_MMD_WR, 31, 0xB88E, 0xffff, 0xc53a},
        {AAL_PHY_MMD_WR, 31, 0xB890, 0xffff, 0xD6E0},
        {AAL_PHY_MMD_WR, 31, 0xB88E, 0xffff, 0xc53b},
        {AAL_PHY_MMD_WR, 31, 0xB890, 0xffff, 0xD6D6},
        {AAL_PHY_MMD_WR, 31, 0xB88E, 0xffff, 0xc56b},
        {AAL_PHY_MMD_WR, 31, 0xB890, 0xffff, 0xF3E5},
        {AAL_PHY_MMD_WR, 31, 0xB88E, 0xffff, 0xc56c},
        {AAL_PHY_MMD_WR, 31, 0xB890, 0xffff, 0xE5ED},
        {AAL_PHY_MMD_WR, 31, 0xB88E, 0xffff, 0xc56d},
        {AAL_PHY_MMD_WR, 31, 0xB890, 0xffff, 0xE5E5},
        {AAL_PHY_MMD_WR, 31, 0xB88E, 0xffff, 0xc59d},
        {AAL_PHY_MMD_WR, 31, 0xB890, 0xffff, 0xFCEE},
        {AAL_PHY_MMD_WR, 31, 0xB88E, 0xffff, 0xc59e},
        {AAL_PHY_MMD_WR, 31, 0xB890, 0xffff, 0xEEF8},
        {AAL_PHY_MMD_WR, 31, 0xB88E, 0xffff, 0xc59f},
        {AAL_PHY_MMD_WR, 31, 0xB890, 0xffff, 0xEEEE},
        {AAL_PHY_MMD_WR, 31, 0xB88E, 0xffff, 0xc5cf},
        {AAL_PHY_MMD_WR, 31, 0xB890, 0xffff, 0x03F6},
        {AAL_PHY_MMD_WR, 31, 0xB88E, 0xffff, 0xc5d0},
        {AAL_PHY_MMD_WR, 31, 0xB890, 0xffff, 0xF600},
        {AAL_PHY_MMD_WR, 31, 0xB88E, 0xffff, 0xc5d1},
        {AAL_PHY_MMD_WR, 31, 0xB890, 0xffff, 0xF6F6},
        {AAL_PHY_MMD_WR, 31, 0xB88E, 0xffff, 0xc601},
        {AAL_PHY_MMD_WR, 31, 0xB890, 0xffff, 0x08FE},
        {AAL_PHY_MMD_WR, 31, 0xB88E, 0xffff, 0xc602},
        {AAL_PHY_MMD_WR, 31, 0xB890, 0xffff, 0xFE06},
        {AAL_PHY_MMD_WR, 31, 0xB88E, 0xffff, 0xc603},
        {AAL_PHY_MMD_WR, 31, 0xB890, 0xffff, 0xFEFE},
        {AAL_PHY_MMD_WR, 31, 0xB88E, 0xffff, 0xc633},
        {AAL_PHY_MMD_WR, 31, 0xB890, 0xffff, 0x0902},
        {AAL_PHY_MMD_WR, 31, 0xB88E, 0xffff, 0xc634},
        {AAL_PHY_MMD_WR, 31, 0xB890, 0xffff, 0x0208},
        {AAL_PHY_MMD_WR, 31, 0xB88E, 0xffff, 0xc635},
        {AAL_PHY_MMD_WR, 31, 0xB890, 0xffff, 0x0202},
        {AAL_PHY_MMD_WR, 31, 0xB88E, 0xffff, 0xc665},
        {AAL_PHY_MMD_WR, 31, 0xB890, 0xffff, 0x0401},
        {AAL_PHY_MMD_WR, 31, 0xB88E, 0xffff, 0xc666},
        {AAL_PHY_MMD_WR, 31, 0xB890, 0xffff, 0x0104},
        {AAL_PHY_MMD_WR, 31, 0xB88E, 0xffff, 0xc667},
        {AAL_PHY_MMD_WR, 31, 0xB890, 0xffff, 0x0101},
        {AAL_PHY_MMD_WR, 31, 0xB88E, 0xffff, 0xc38a},
        {AAL_PHY_MMD_WR, 31, 0xB890, 0xffff, 0x3C0E},
        {AAL_PHY_MMD_WR, 31, 0xB88E, 0xffff, 0xc38b},
        {AAL_PHY_MMD_WR, 31, 0xB890, 0xffff, 0x3C3C},
        {AAL_PHY_MMD_WR, 31, 0xB88E, 0xffff, 0xc3bc},
        {AAL_PHY_MMD_WR, 31, 0xB890, 0xffff, 0xF9C0},
        {AAL_PHY_MMD_WR, 31, 0xB88E, 0xffff, 0xc3bd},
        {AAL_PHY_MMD_WR, 31, 0xB890, 0xffff, 0xF9F9},
        {AAL_PHY_MMD_WR, 31, 0xB88E, 0xffff, 0xc3ee},
        {AAL_PHY_MMD_WR, 31, 0xB890, 0xffff, 0xF3ED},
        {AAL_PHY_MMD_WR, 31, 0xB88E, 0xffff, 0xc3ef},
        {AAL_PHY_MMD_WR, 31, 0xB890, 0xffff, 0xF3F3},
        {AAL_PHY_MMD_WR, 31, 0xB88E, 0xffff, 0xc420},
        {AAL_PHY_MMD_WR, 31, 0xB890, 0xffff, 0xF00C},
        {AAL_PHY_MMD_WR, 31, 0xB88E, 0xffff, 0xc421},
        {AAL_PHY_MMD_WR, 31, 0xB890, 0xffff, 0xF0F0},
        {AAL_PHY_MMD_WR, 31, 0xB88E, 0xffff, 0xc452},
        {AAL_PHY_MMD_WR, 31, 0xB890, 0xffff, 0xF41B},
        {AAL_PHY_MMD_WR, 31, 0xB88E, 0xffff, 0xc453},
        {AAL_PHY_MMD_WR, 31, 0xB890, 0xffff, 0xF4F4},
        {AAL_PHY_MMD_WR, 31, 0xB88E, 0xffff, 0xc484},
        {AAL_PHY_MMD_WR, 31, 0xB890, 0xffff, 0x0018},
        {AAL_PHY_MMD_WR, 31, 0xB88E, 0xffff, 0xc485},
        {AAL_PHY_MMD_WR, 31, 0xB890, 0xffff, 0x0000},
        {AAL_PHY_MMD_WR, 31, 0xB88E, 0xffff, 0xc4b6},
        {AAL_PHY_MMD_WR, 31, 0xB890, 0xffff, 0xFCF8},
        {AAL_PHY_MMD_WR, 31, 0xB88E, 0xffff, 0xc4b7},
        {AAL_PHY_MMD_WR, 31, 0xB890, 0xffff, 0xFCFC},
        {AAL_PHY_MMD_WR, 31, 0xB88E, 0xffff, 0xc4e8},
        {AAL_PHY_MMD_WR, 31, 0xB890, 0xffff, 0xEADA},
        {AAL_PHY_MMD_WR, 31, 0xB88E, 0xffff, 0xc4e9},
        {AAL_PHY_MMD_WR, 31, 0xB890, 0xffff, 0xEAEA},
        {AAL_PHY_MMD_WR, 31, 0xB88E, 0xffff, 0xc51a},
        {AAL_PHY_MMD_WR, 31, 0xB890, 0xffff, 0xE6EE},
        {AAL_PHY_MMD_WR, 31, 0xB88E, 0xffff, 0xc51b},
        {AAL_PHY_MMD_WR, 31, 0xB890, 0xffff, 0xE6E6},
        {AAL_PHY_MMD_WR, 31, 0xB88E, 0xffff, 0xc54c},
        {AAL_PHY_MMD_WR, 31, 0xB890, 0xffff, 0xF514},
        {AAL_PHY_MMD_WR, 31, 0xB88E, 0xffff, 0xc54d},
        {AAL_PHY_MMD_WR, 31, 0xB890, 0xffff, 0xF5F5},
        {AAL_PHY_MMD_WR, 31, 0xB88E, 0xffff, 0xc57e},
        {AAL_PHY_MMD_WR, 31, 0xB890, 0xffff, 0xFB17},
        {AAL_PHY_MMD_WR, 31, 0xB88E, 0xffff, 0xc57f},
        {AAL_PHY_MMD_WR, 31, 0xB890, 0xffff, 0xFBFB},
        {AAL_PHY_MMD_WR, 31, 0xB88E, 0xffff, 0xc5b0},
        {AAL_PHY_MMD_WR, 31, 0xB890, 0xffff, 0xF4FB},
        {AAL_PHY_MMD_WR, 31, 0xB88E, 0xffff, 0xc5b1},
        {AAL_PHY_MMD_WR, 31, 0xB890, 0xffff, 0xF4F4},
        {AAL_PHY_MMD_WR, 31, 0xB88E, 0xffff, 0xc5e2},
        {AAL_PHY_MMD_WR, 31, 0xB890, 0xffff, 0xF8F5},
        {AAL_PHY_MMD_WR, 31, 0xB88E, 0xffff, 0xc5e3},
        {AAL_PHY_MMD_WR, 31, 0xB890, 0xffff, 0xF8F8},
        {AAL_PHY_MMD_WR, 31, 0xB88E, 0xffff, 0xc614},
        {AAL_PHY_MMD_WR, 31, 0xB890, 0xffff, 0x0600},
        {AAL_PHY_MMD_WR, 31, 0xB88E, 0xffff, 0xc615},
        {AAL_PHY_MMD_WR, 31, 0xB890, 0xffff, 0x0606},
        {AAL_PHY_MMD_WR, 31, 0xB88E, 0xffff, 0xc646},
        {AAL_PHY_MMD_WR, 31, 0xB890, 0xffff, 0x0800},
        {AAL_PHY_MMD_WR, 31, 0xB88E, 0xffff, 0xc647},
        {AAL_PHY_MMD_WR, 31, 0xB890, 0xffff, 0x0808},
        {AAL_PHY_MMD_WR, 31, 0xB88E, 0xffff, 0xc678},
        {AAL_PHY_MMD_WR, 31, 0xB890, 0xffff, 0x00FA},
        {AAL_PHY_MMD_WR, 31, 0xB88E, 0xffff, 0xc679},
        {AAL_PHY_MMD_WR, 31, 0xB890, 0xffff, 0x0000},
        {AAL_PHY_MMD_WR, 31, 0xB88E, 0xffff, 0xc684},
        {AAL_PHY_MMD_WR, 31, 0xB890, 0xffff, 0x0402},
        {AAL_PHY_MMD_WR, 31, 0xB88E, 0xffff, 0xc685},
        {AAL_PHY_MMD_WR, 31, 0xB890, 0xffff, 0x0410},
        {AAL_PHY_MMD_WR, 31, 0xB88E, 0xffff, 0xc686},
        {AAL_PHY_MMD_WR, 31, 0xB890, 0xffff, 0x01BF},
        {AAL_PHY_MMD_WR, 31, 0xB88E, 0xffff, 0xc687},
        {AAL_PHY_MMD_WR, 31, 0xB890, 0xffff, 0x01B5},
        {AAL_PHY_MMD_WR, 31, 0xB88E, 0xffff, 0xc688},
        {AAL_PHY_MMD_WR, 31, 0xB890, 0xffff, 0x0472},
        {AAL_PHY_MMD_WR, 31, 0xB88E, 0xffff, 0xc689},
        {AAL_PHY_MMD_WR, 31, 0xB890, 0xffff, 0x0410},
        {AAL_PHY_MMD_WR, 31, 0xB88E, 0xffff, 0xc68a},
        {AAL_PHY_MMD_WR, 31, 0xB890, 0xffff, 0x011D},
        {AAL_PHY_MMD_WR, 31, 0xB88E, 0xffff, 0xc68b},
        {AAL_PHY_MMD_WR, 31, 0xB890, 0xffff, 0x01B5},
        {AAL_PHY_MMD_WR, 31, 0xB88E, 0xffff, 0xc68c},
        {AAL_PHY_MMD_WR, 31, 0xB890, 0xffff, 0x04CB},
        {AAL_PHY_MMD_WR, 31, 0xB88E, 0xffff, 0xc68d},
        {AAL_PHY_MMD_WR, 31, 0xB890, 0xffff, 0x0410},
        {AAL_PHY_MMD_WR, 31, 0xB88E, 0xffff, 0xc68e},
        {AAL_PHY_MMD_WR, 31, 0xB890, 0xffff, 0x0163},
        {AAL_PHY_MMD_WR, 31, 0xB88E, 0xffff, 0xc68f},
        {AAL_PHY_MMD_WR, 31, 0xB890, 0xffff, 0x01B5},
        {AAL_PHY_MMD_WR, 31, 0xB88E, 0xffff, 0xc690},
        {AAL_PHY_MMD_WR, 31, 0xB890, 0xffff, 0x0EE0},
        {AAL_PHY_MMD_WR, 31, 0xB88E, 0xffff, 0xc691},
        {AAL_PHY_MMD_WR, 31, 0xB890, 0xffff, 0x0E10},
        {AAL_PHY_MMD_WR, 31, 0xB88E, 0xffff, 0xc692},
        {AAL_PHY_MMD_WR, 31, 0xB890, 0xffff, 0x0148},
        {AAL_PHY_MMD_WR, 31, 0xB88E, 0xffff, 0xc693},
        {AAL_PHY_MMD_WR, 31, 0xB890, 0xffff, 0x01B5},
        {AAL_PHY_MMD_WR, 31, 0xB88E, 0xffff, 0xc694},
        {AAL_PHY_MMD_WR, 31, 0xB890, 0xffff, 0x0300},
        {AAL_PHY_MMD_WR, 31, 0xB88E, 0xffff, 0xc695},
        {AAL_PHY_MMD_WR, 31, 0xB890, 0xffff, 0x0310},
        {AAL_PHY_MMD_WR, 31, 0xB88E, 0xffff, 0xc696},
        {AAL_PHY_MMD_WR, 31, 0xB890, 0xffff, 0x01E7},
        {AAL_PHY_MMD_WR, 31, 0xB88E, 0xffff, 0xc697},
        {AAL_PHY_MMD_WR, 31, 0xB890, 0xffff, 0x01D8},
        {AAL_PHY_MMD_WR, 31, 0xB88E, 0xffff, 0xc698},
        {AAL_PHY_MMD_WR, 31, 0xB890, 0xffff, 0x0375},
        {AAL_PHY_MMD_WR, 31, 0xB88E, 0xffff, 0xc699},
        {AAL_PHY_MMD_WR, 31, 0xB890, 0xffff, 0x0310},
        {AAL_PHY_MMD_WR, 31, 0xB88E, 0xffff, 0xc69a},
        {AAL_PHY_MMD_WR, 31, 0xB890, 0xffff, 0x01B4},
        {AAL_PHY_MMD_WR, 31, 0xB88E, 0xffff, 0xc69b},
        {AAL_PHY_MMD_WR, 31, 0xB890, 0xffff, 0x01D8},
        {AAL_PHY_MMD_WR, 31, 0xB88E, 0xffff, 0xc69c},
        {AAL_PHY_MMD_WR, 31, 0xB890, 0xffff, 0x0385},
        {AAL_PHY_MMD_WR, 31, 0xB88E, 0xffff, 0xc69d},
        {AAL_PHY_MMD_WR, 31, 0xB890, 0xffff, 0x0310},
        {AAL_PHY_MMD_WR, 31, 0xB88E, 0xffff, 0xc69e},
        {AAL_PHY_MMD_WR, 31, 0xB890, 0xffff, 0x017F},
        {AAL_PHY_MMD_WR, 31, 0xB88E, 0xffff, 0xc69f},
        {AAL_PHY_MMD_WR, 31, 0xB890, 0xffff, 0x01D8},
        {AAL_PHY_MMD_WR, 31, 0xB88E, 0xffff, 0xc6a0},
        {AAL_PHY_MMD_WR, 31, 0xB890, 0xffff, 0x0E85},
        {AAL_PHY_MMD_WR, 31, 0xB88E, 0xffff, 0xc6a1},
        {AAL_PHY_MMD_WR, 31, 0xB890, 0xffff, 0x0E10},
        {AAL_PHY_MMD_WR, 31, 0xB88E, 0xffff, 0xc6a2},
        {AAL_PHY_MMD_WR, 31, 0xB890, 0xffff, 0x017B},
        {AAL_PHY_MMD_WR, 31, 0xB88E, 0xffff, 0xc6a3},
        {AAL_PHY_MMD_WR, 31, 0xB890, 0xffff, 0x01D8},
        {AAL_PHY_MMD_WR, 31, 0xB88E, 0xffff, 0xc6a4},
        {AAL_PHY_MMD_WR, 31, 0xB890, 0xffff, 0x0329},
        {AAL_PHY_MMD_WR, 31, 0xB88E, 0xffff, 0xc6a5},
        {AAL_PHY_MMD_WR, 31, 0xB890, 0xffff, 0x0310},
        {AAL_PHY_MMD_WR, 31, 0xB88E, 0xffff, 0xc6a6},
        {AAL_PHY_MMD_WR, 31, 0xB890, 0xffff, 0x0279},
        {AAL_PHY_MMD_WR, 31, 0xB88E, 0xffff, 0xc6a7},
        {AAL_PHY_MMD_WR, 31, 0xB890, 0xffff, 0x0200},
        {AAL_PHY_MMD_WR, 31, 0xB88E, 0xffff, 0xc6a8},
        {AAL_PHY_MMD_WR, 31, 0xB890, 0xffff, 0x0354},
        {AAL_PHY_MMD_WR, 31, 0xB88E, 0xffff, 0xc6a9},
        {AAL_PHY_MMD_WR, 31, 0xB890, 0xffff, 0x0310},
        {AAL_PHY_MMD_WR, 31, 0xB88E, 0xffff, 0xc6aa},
        {AAL_PHY_MMD_WR, 31, 0xB890, 0xffff, 0x02D5},
        {AAL_PHY_MMD_WR, 31, 0xB88E, 0xffff, 0xc6ab},
        {AAL_PHY_MMD_WR, 31, 0xB890, 0xffff, 0x0200},
        {AAL_PHY_MMD_WR, 31, 0xB88E, 0xffff, 0xc6ac},
        {AAL_PHY_MMD_WR, 31, 0xB890, 0xffff, 0x030E},
        {AAL_PHY_MMD_WR, 31, 0xB88E, 0xffff, 0xc6ad},
        {AAL_PHY_MMD_WR, 31, 0xB890, 0xffff, 0x0310},
        {AAL_PHY_MMD_WR, 31, 0xB88E, 0xffff, 0xc6ae},
        {AAL_PHY_MMD_WR, 31, 0xB890, 0xffff, 0x02CD},
        {AAL_PHY_MMD_WR, 31, 0xB88E, 0xffff, 0xc6af},
        {AAL_PHY_MMD_WR, 31, 0xB890, 0xffff, 0x0200},
        {AAL_PHY_MMD_WR, 31, 0xB88E, 0xffff, 0xc6b0},
        {AAL_PHY_MMD_WR, 31, 0xB890, 0xffff, 0x0EA2},
        {AAL_PHY_MMD_WR, 31, 0xB88E, 0xffff, 0xc6b1},
        {AAL_PHY_MMD_WR, 31, 0xB890, 0xffff, 0x0E10},
        {AAL_PHY_MMD_WR, 31, 0xB88E, 0xffff, 0xc6b2},
        {AAL_PHY_MMD_WR, 31, 0xB890, 0xffff, 0x027A},
        {AAL_PHY_MMD_WR, 31, 0xB88E, 0xffff, 0xc6b3},
        {AAL_PHY_MMD_WR, 31, 0xB890, 0xffff, 0x0200},
        {AAL_PHY_MMD_WR, 31, 0xb896, 0xffff, 0x0001},
        {AAL_PHY_MMD_WR, 31, 0xA436, 0xffff, 0x0000},
        {AAL_PHY_MMD_WR, 31, 0xA438, 0xffff, 0x0000},
        {AAL_PHY_MMD_WR, 31, 0xB82E, 0xffff, 0x0000},
        {AAL_PHY_MMD_WR, 31, 0xA436, 0xffff, 0x8023},
        {AAL_PHY_MMD_WR, 31, 0xA438, 0xffff, 0x0000},
	{MAX_AAL_PHY_MMD_OPS, 0, 0, 0, 0},
};

rtl8261i_top_reg_t rtl8261i_top_reg_ops[ ] = {
        {0x2, 20, 0x0005},
        {0x2, 22, 0x0080},
        {0x2, 23, 0x0014},
        {0x3, 16, 0x0100},
        {0x3, 18, 0x000C},
        {0x3, 17, 0x01FF},
        {0x3, 19, 0x0155},
        {0x3, 21, 0x0015},
        {0x24, 18, 0x881F},
        {0x24, 19, 0x003F},
        {0x24, 20, 0x003F},
        {0x24, 21, 0x003F},
        {0x24, 22, 0x001F},
        {0x40, 19, 0x8346},
        {0x40, 17, 0xf00},
        {0x40, 19, 0x8b46},
        {0x40, 19, 0x8386},
        {0x40, 17, 0x3f5a},
        {0x40, 19, 0x8b86},
        {0x40, 19, 0x8407},
        {0x40, 17, 0x6003},
        {0x40, 19, 0x8c07},
        {0x40, 19, 0x8746},
        {0x40, 17, 0x600},
        {0x40, 19, 0x8f46},
        {0x40, 19, 0x8021},
        {0x40, 17, 0x4902},
        {0x40, 19, 0x8821},
        {0x40, 19, 0x8221},
        {0x40, 17, 0xfc0},
        {0x40, 19, 0x8a21},
        {0x40, 19, 0x8261},
        {0x40, 17, 0x33f0},
        {0x40, 19, 0x8a61},
        {0x40, 19, 0x8321},
        {0x40, 17, 0x8bf},
        {0x40, 19, 0x8b21},
        {0x40, 19, 0x84a1},
        {0x40, 17, 0x8000},
        {0x40, 19, 0x8ca1},
        {0x40, 19, 0x81f6},
        {0x40, 17, 0x4c0},
        {0x40, 19, 0x89f6},
        {0x40, 19, 0x8236},
        {0x40, 17, 0x2000},
        {0x40, 19, 0x8a36},
        {0x40, 19, 0x832e},
        {0x40, 17, 0x8a17},
        {0x40, 19, 0x8b2e},
        {0x40, 19, 0x836e},
        {0x40, 17, 0xfe40},
        {0x40, 19, 0x8b6e},
        {0x40, 19, 0x846e},
        {0x40, 17, 0xf2ad},
        {0x40, 19, 0x8c6e},
        {0x40, 19, 0x856e},
        {0x40, 17, 0x8245},
        {0x40, 19, 0x8d6e},
        {0x40, 19, 0x8334},
        {0x40, 17, 0x8517},
        {0x40, 19, 0x8b34},
        {0x40, 19, 0x8374},
        {0x40, 17, 0xfe41},
        {0x40, 19, 0x8b74},
        {0x40, 19, 0x8474},
        {0x40, 17, 0xf2ad},
        {0x40, 19, 0x8c74},
        {0x40, 19, 0x8574},
        {0x40, 17, 0x8245},
        {0x40, 19, 0x8d74},
        {0x40, 19, 0x832c},
        {0x40, 17, 0x8517},
        {0x40, 19, 0x8b2c},
        {0x40, 19, 0x836c},
        {0x40, 17, 0xfe41},
        {0x40, 19, 0x8b6c},
        {0x40, 19, 0x846c},
        {0x40, 17, 0xf2ad},
        {0x40, 19, 0x8c6c},
        {0x40, 19, 0x856c},
        {0x40, 17, 0x8265},
        {0x40, 19, 0x8d6c},
        {0x40, 19, 0x8328},
        {0x40, 17, 0x8514},
        {0x40, 19, 0x8b28},
        {0x40, 19, 0x8368},
        {0x40, 17, 0xfe43},
        {0x40, 19, 0x8b68},
        {0x40, 19, 0x8468},
        {0x40, 17, 0xf2ad},
        {0x40, 19, 0x8c68},
        {0x40, 19, 0x8568},
        {0x40, 17, 0x8265},
        {0x40, 19, 0x8d68},
        {0x40, 19, 0x8324},
        {0x40, 17, 0x8514},
        {0x40, 19, 0x8b24},
        {0x40, 19, 0x8364},
        {0x40, 17, 0xfe43},
        {0x40, 19, 0x8b64},
        {0x40, 19, 0x8464},
        {0x40, 17, 0xf2ad},
        {0x40, 19, 0x8c64},
        {0x40, 19, 0x8564},
        {0x40, 17, 0x8245},
        {0x40, 19, 0x8d64},
        {0x24, 18, 0x880D},
        {0x24, 19, 0x0024},
        {0x24, 20, 0x0036},
        {0x24, 21, 0x0035},
        {0x24, 22, 0x001A},
        {0x40, 19, 0x801f},
        {0x40, 17, 0x1b},
        {0x40, 19, 0x881f},
        {0x40, 19, 0x801f},
        {0x40, 17, 0x0},
        {0x40, 19, 0x881f},
};
static ca_status_t __eth_phy_rtl8201f_init(ca_uint8_t phy_dev)
{
    /*
      * RGMII mode select
      */
    /* REG31 write 0x0007, set to extension page 7*/
    __eth_phy_regfield_write(phy_dev, 31, 0, 16, 0x0007);

    /* REG16 write 0x1FFB, set an external clock input to CKXTAL2 */
    __eth_phy_regfield_write(phy_dev, 16, 0, 16, 0x7FFB);

    /* REG31 write 0X0000, back to page0 */
    __eth_phy_regfield_write(phy_dev, 31, 0, 16, 0);

    /*
      * LED mode select
      */
    /* REG31 write 0x0007, set to extension page 7*/
    __eth_phy_regfield_write(phy_dev, 31, 0, 16, 0x0007);

    /* Write MII Phy 2 Reg 19 Data = 0xc03c */
    __eth_phy_regfield_write(phy_dev, 19, 0, 16, 0xc03c);
    __eth_phy_regfield_write(phy_dev, 17, 0, 16, 0x00bb);

    /* REG31 write 0X0000, back to page0 */
    __eth_phy_regfield_write(phy_dev, 31, 0, 16, 0);

    return CA_E_OK;

}

static ca_status_t  __eth_phy_rtl8201f_int_mask_all(ca_uint8 phy_dev)
{
    __eth_phy_regfield_write(phy_dev,__RTL8201F_REG_PAGE_SEL, 0, 16, __RTL8201F_REG_PAGE_INTR_EN);
    __eth_phy_regfield_write(phy_dev, __RTL8201F_REG_INTR_EN, 0, 16, 0);
    __eth_phy_regfield_write(phy_dev,__RTL8201F_REG_PAGE_SEL, 0, 16, 0);

    return CA_E_OK;
}

static ca_status_t  __eth_phy_rtl8201f_int_en_set(ca_uint8 phy_dev, ca_uint16_t data)
{

    __eth_phy_regfield_write(phy_dev,__RTL8201F_REG_PAGE_SEL, 0, 16, __RTL8201F_REG_PAGE_INTR_EN);

    if (data & PHY_INTR_LINK_CHANGE) {
        __eth_phy_regfield_write(phy_dev,
                           __RTL8201F_REG_INTR_EN,
                           __RTL8201F_REG_INTR_EN_BIT_LINK,
                           1,
                           1);
    }

    if (data & PHY_INTR_DUPLEX_CHANGE) {
        __eth_phy_regfield_write(phy_dev,
                           __RTL8201F_REG_INTR_EN,
                           __RTL8201F_REG_INTR_EN_BIT_DUPLEX,
                           1,
                           1);
    }

    if (data & PHY_INTR_SPEED_CHANGE) {
        __eth_phy_regfield_write(phy_dev,
                           __RTL8201F_REG_INTR_EN,
                           __RTL8201F_REG_INTR_EN_BIT_LINK,
                           1,
                           1);
    }

    if (data & PHY_INTR_AN_FAIL) {
        __eth_phy_regfield_write(phy_dev,
                           __RTL8201F_REG_INTR_EN,
                           __RTL8201F_REG_INTR_EN_BIT_AN_ERR,
                           1,
                           1);
    }

    __eth_phy_regfield_write(phy_dev,__RTL8201F_REG_PAGE_SEL, 0, 16, 0);

    return CA_E_OK;
}

static ca_status_t  __eth_phy_rtl8201f_int_en_get(ca_uint8 phy_dev, ca_uint16_t *data)
{
    ca_uint16_t data16 = 0;

    __eth_phy_regfield_write(phy_dev, __RTL8201F_REG_PAGE_SEL, 0, 16, __RTL8201F_REG_PAGE_INTR_EN);
    __eth_phy_regfield_read(phy_dev, __RTL8201F_REG_INTR_EN, 0, 16, &data16);

    if (data16 & (0x1 << __RTL8201F_REG_INTR_EN_BIT_LINK)) {
        *data |= PHY_INTR_LINK_CHANGE;
        *data |= PHY_INTR_SPEED_CHANGE;
    }

    if (data16 & (0x1 << __RTL8201F_REG_INTR_EN_BIT_DUPLEX)) {
        *data |= PHY_INTR_DUPLEX_CHANGE;
    }

    if (data16 & (0x1 << __RTL8201F_REG_INTR_EN_BIT_AN_ERR)) {
        *data |= PHY_INTR_AN_FAIL;
    }

    __eth_phy_regfield_write(phy_dev,__RTL8201F_REG_PAGE_SEL, 0, 16, 0);

    return CA_E_OK;

}

static ca_status_t  __eth_phy_rtl8201f_int_status_get(ca_uint8 phy_dev, ca_uint16_t *data)
{
    ca_uint16_t data16 = 0;

    __eth_phy_regfield_read(phy_dev, __RTL8201F_REG_INTR_STATUS, 0, 16, &data16);

    if (data16 & (0x1 << __RTL8201F_REG_INTR_STATUS_BIT_LINK)) {
        *data |= PHY_INTR_LINK_CHANGE;
    }

    if (data16 & (0x1 << __RTL8201F_REG_INTR_STATUS_BIT_SPEED)) {
        *data |= PHY_INTR_SPEED_CHANGE;
    }

    if (data16 & (0x1 << __RTL8201F_REG_INTR_STATUS_BIT_DUPLEX)) {
        *data |= PHY_INTR_DUPLEX_CHANGE;
    }

    if (data16 & (0x1 << __RTL8201F_REG_INTR_STATUS_BIT_AN_ERR)) {
        *data |= PHY_INTR_AN_FAIL;
    }

    return CA_E_OK;

}

static ca_status_t  __eth_phy_rtl8201f_int_status_clr(ca_uint8 phy_dev)
{
    ca_uint16 data16 = 0;

    __eth_phy_regfield_read(phy_dev, __RTL8201F_REG_INTR_STATUS, 0, 16, &data16);

    return CA_E_OK;
}

static ca_status_t  __eth_phy_rtl8201f_mdix_set(ca_uint8_t phy_dev, aal_phy_mdi_mode_t mdix_mode)
{
    ca_status_t ret = CA_E_OK;

    if (AAL_PHY_MDI_AUTO == mdix_mode) {
        ret = __eth_phy_regfield_write(phy_dev, __RTL8021F_REG_FM_LPKT, __RTL8021F_REG_FM_LPKT_BIT_AUTO_MDIX, 1, 0x1);
    }
    else if (AAL_PHY_MDI_MDI == mdix_mode) {
        ret = __eth_phy_regfield_mask_write(phy_dev, __RTL8021F_REG_FM_LPKT, 0x6, 0x1);
    }
    else {
        ret = __eth_phy_regfield_mask_write(phy_dev, __RTL8021F_REG_FM_LPKT, 0x6, 0x0);
    }

    return ret;
}

static ca_status_t  __eth_phy_rtl8201f_mdix_get(ca_uint8_t phy_dev, aal_phy_mdi_mode_t *mdix_mode)
{
    ca_uint16 data16 = 0;

    if (CA_E_OK != __eth_phy_regfield_read(phy_dev, __RTL8021F_REG_FM_LPKT, 0, 16, &data16)) {
        return CA_E_INTERNAL;
    }

    if (data16 & (1 << __RTL8021F_REG_FM_LPKT_BIT_AUTO_MDIX)) {
        *mdix_mode = AAL_PHY_MDI_AUTO;
    }
    else if (data16 & (1 << __RTL8021F_REG_FM_LPKT_BIT_FORCE_MDI)){
        *mdix_mode = AAL_PHY_MDI_MDI;
    }
    else {
        *mdix_mode = AAL_PHY_MDI_MDIX;

    }

    return CA_E_NOT_SUPPORT;
}

/* Specific Register */
#define __RTL8211F_REG_SPEC_PHYCR1                   (0x18)
#define __RTL8211F_REG_SPEC_PHYCR2                   (0x19)
#define __RTL8211F_REG_SPEC_PHYSR                    (0x1A)

/*Int mask Register */
#define __RTL8211_REG_INTR_EN                        (0x12)
#define __RTL8211_REG_INTR_EN_BIT_AN_ERR              (0)
#define __RTL8211_REG_INTR_EN_BIT_PAGE_RCVD           (2)
#define __RTL8211_REG_INTR_EN_BIT_AN_DONE             (3)
#define __RTL8211_REG_INTR_EN_BIT_LINK                (4)
#define __RTL8211_REG_INTR_EN_BIT_PME                 (7)
#define __RTL8211_REG_INTR_EN_BIT_ALDPS               (9)
#define __RTL8211_REG_INTR_EN_BIT_JABBER              (10)

/*MDI mode Register*/
#define __RTL8211_REG_MDI_MODE                       (0x18)
#define __RTL8211_REG_MDI_MODE_BIT_MDI_AUTO          (9)
#define __RTL8211_REG_MDI_MODE_BIT_MDI_FORCE         (8)

/*Int Status Register*/
#define __RTL8211_REG_INTR_STATUS                    (0x1d)

#define __RTL8211_REG_INTR_STATUS_BIT_AN_ERR         (0)
#define __RTL8211_REG_INTR_STATUS_BIT_PAGE_RCVD      (2)
#define __RTL8211_REG_INTR_STATUS_BIT_AN_DONE        (3)
#define __RTL8211_REG_INTR_STATUS_BIT_LINK           (4)
#define __RTL8211_REG_INTR_STATUS_BIT_PME            (7)
#define __RTL8211_REG_INTR_STATUS_BIT_ALDPS          (9)
#define __RTL8211_REG_INTR_STATUS_BIT_JABBER         (10)

 /* Page select register */
#define __RTL8211_REG_PAGE_SEL                       (0x1f)
#define __RTL8211_REG_PAGE_INTR_EN                   (0x0)
#define __RTL8211_REG_PAGE_LCR                       (0xd04)
#define __RTL8211_REG_PAGE_INTBCR                    (0xd40)

#define  __RTL8211_POWER_DOWN_CYCLE_TIME              (10)
#define  __RTL8211_POWER_UP_CYCLE_TIME                (500)

static ca_status_t  __eth_phy_rtl8211_int_mask_all(ca_uint8 phy_dev)
{
    __eth_phy_regfield_write(phy_dev,__RTL8211_REG_PAGE_SEL, 0, 16, __RTL8211_REG_PAGE_INTR_EN);
    __eth_phy_regfield_write(phy_dev, __RTL8211_REG_INTR_EN, 0, 16, 0);
    __eth_phy_regfield_write(phy_dev,__RTL8211_REG_PAGE_SEL, 0, 16, 0);

    return CA_E_OK;
}

static ca_status_t  __eth_phy_rtl8211_int_en_set(ca_uint8 phy_dev, ca_uint16_t data)
{

    __eth_phy_regfield_write(phy_dev,__RTL8211_REG_PAGE_SEL, 0, 16, __RTL8211_REG_PAGE_INTR_EN);

    if (data & PHY_INTR_LINK_CHANGE) {
        __eth_phy_regfield_write(phy_dev,
                           __RTL8211_REG_INTR_EN,
                           __RTL8211_REG_INTR_EN_BIT_LINK,
                           1,
                           1);
    }

    if (data & PHY_INTR_AN_FAIL) {
        __eth_phy_regfield_write(phy_dev,
                           __RTL8211_REG_INTR_EN,
                           __RTL8211_REG_INTR_EN_BIT_AN_ERR,
                           1,
                           1);
    }

    __eth_phy_regfield_write(phy_dev,__RTL8211_REG_PAGE_SEL, 0, 16, 0);

    return CA_E_OK;
}

static ca_status_t  __eth_phy_rtl8211_int_en_get(ca_uint8 phy_dev, ca_uint16_t *data)
{
    ca_uint16_t data16 = 0;

    __eth_phy_regfield_write(phy_dev, __RTL8211_REG_PAGE_SEL, 0, 16, __RTL8211_REG_PAGE_INTR_EN);
    __eth_phy_regfield_read(phy_dev, __RTL8211_REG_INTR_EN, 0, 16, &data16);

    if (data16 & (0x1 << __RTL8211_REG_INTR_EN_BIT_LINK)) {
        *data |= PHY_INTR_LINK_CHANGE;
        *data |= PHY_INTR_SPEED_CHANGE;
    }

    if (data16 & (0x1 << __RTL8211_REG_INTR_EN_BIT_AN_ERR)) {
        *data |= PHY_INTR_AN_FAIL;
    }

    __eth_phy_regfield_write(phy_dev,__RTL8211_REG_PAGE_SEL, 0, 16, 0);

    return CA_E_OK;

}

static ca_status_t  __eth_phy_rtl8211_int_status_get(ca_uint8 phy_dev, ca_uint16_t *data)
{
    ca_uint16_t data16 = 0;

    __eth_phy_regfield_read(phy_dev, __RTL8211_REG_INTR_STATUS, 0, 16, &data16);

    if (data16 & (0x1 << __RTL8211_REG_INTR_STATUS_BIT_LINK)) {
        *data |= PHY_INTR_LINK_CHANGE;
    }

    if (data16 & (0x1 << __RTL8211_REG_INTR_STATUS_BIT_AN_ERR)) {
        *data |= PHY_INTR_AN_FAIL;
    }

    return CA_E_OK;

}

static ca_status_t  __eth_phy_rtl8211_int_status_clr(ca_uint8 phy_dev)
{
    ca_uint16 data16 = 0;

    __eth_phy_regfield_read(phy_dev, __RTL8211_REG_INTR_STATUS, 0, 16, &data16);

    return CA_E_OK;
}
static ca_status_t  __eth_phy_rtl8211_link_status_get(ca_uint8_t phy_dev, aal_phy_link_status_t *link_status)
{
        ca_uint16   data16 = 0;
        ca_status_t ret    = CA_E_OK;
        aal_phy_reg_GBCR_t      reg_GBCR_val;
        aal_phy_reg_GBSR_t      reg_GBSR_val;
        aal_phy_reg_ANAR_t      reg_ANAR_val;
        aal_phy_reg_ANLPAR_t    reg_ANLPAR_val;

        ret = __eth_phy_regfield_read(phy_dev, __RTL8211F_REG_SPEC_PHYSR, 0, 16, &data16);
        if (CA_E_OK != ret) {
            return ret;
        }

        /*
         * __RTL8211F_REG_SPEC_PHYSR_BIT_LNK             2
         * __RTL8211F_REG_SPEC_PHYSR_BIT_DUPLEX          3
         * __RTL8211F_REG_SPEC_PHYSR_BIT_SPEED           4,5
         */
                    
        link_status->link_up = (data16 >> 2) & 0x1;

        if (!link_status->link_up) {
                link_status->speed    = AAL_PHY_SPEED_10;
                link_status->duplex   = FALSE;
                return CA_E_OK;
        }

        __eth_phy_regfield_read(phy_dev, PHY_REG_1000BASET_CTRL, 0, 16, (ca_uint16_t *) &reg_GBCR_val.wrd);
        __eth_phy_regfield_read(phy_dev, PHY_REG_1000BASET_STATUS, 0, 16, (ca_uint16_t *) &reg_GBSR_val.wrd);
        //ca_printf("%s: reg_GBCR_val.wrd=0x%x, reg_GBSR_val.wrd=0x%x\n", __func__, reg_GBCR_val.wrd, reg_GBSR_val.wrd);

        /* check 1000Mbps connection */
        if (reg_GBCR_val.bf.adv_1000base_t_full && reg_GBSR_val.bf.lp_1000base_t_full) {
                //ca_printf("%s: Link at 1000Mbps Full Duplex\n", __func__);
                link_status->speed = CA_SPEED_1000MBPS;
                link_status->duplex = CA_DUPLEX_FULL;
                return CA_E_OK;
        }

        __eth_phy_regfield_read(phy_dev, PHY_REG_CTRL, 0, 16, &data16);
        if (!((data16 >> PHY_REG_CTRL_BIT_AN_CTRL) & 0x1)) {/* no autoneg */

            link_status->duplex = (data16 >> PHY_REG_CTRL_BIT_DUPLEX) & 0x1;

            if (0x2000 == (data16 & 0x2040))
                link_status->speed = AAL_PHY_SPEED_100;
            else if (0x40 == (data16 & 0x2040))
                link_status->speed = AAL_PHY_SPEED_1000;
            else
                link_status->speed = AAL_PHY_SPEED_10;

            return CA_E_OK;
        }

        /* autoneg */
        __eth_phy_regfield_read(phy_dev, PHY_REG_AUTONEG_ADV, 0, 16, (ca_uint16_t *) &reg_ANAR_val.wrd);
        __eth_phy_regfield_read(phy_dev, PHY_REG_LP_ABILITY_BASE, 0, 16, (ca_uint16_t *) &reg_ANLPAR_val.wrd);
        //ca_printf("%s: reg_ANAR_val.wrd=0x%x, reg_ANLPAR_val.wrd=0x%x\n", __func__, reg_ANAR_val.wrd, reg_ANLPAR_val.wrd);
        if (reg_ANAR_val.bf.adv_100base_tx_full && reg_ANLPAR_val.bf.adv_100base_tx_full) {
                //ca_printf("%s: Link at 100Mbps Full Duplex\n", __func__);
                link_status->speed = CA_SPEED_100MBPS;
                link_status->duplex = CA_DUPLEX_FULL;
                return CA_E_OK;
        }

        if (reg_ANAR_val.bf.adv_100base_tx_half && reg_ANLPAR_val.bf.adv_100base_tx_half) {
                //ca_printf("%s: Link at 100Mbps Half Duplex\n", __func__);
                link_status->speed = CA_SPEED_100MBPS;
                link_status->duplex = CA_DUPLEX_HALF;
                return CA_E_OK;
                                                                                                      }

        if (reg_ANAR_val.bf.adv_10base_t_full && reg_ANLPAR_val.bf.adv_10base_t_full) {
                //ca_printf("%s: Link at 10Mbps Full Duplex\n", __func__);
                link_status->speed = CA_SPEED_10MBPS;
                link_status->duplex = CA_DUPLEX_FULL;
                return CA_E_OK;
        }

        if (reg_ANAR_val.bf.adv_10base_t_half && reg_ANLPAR_val.bf.adv_10base_t_half) {
                //ca_printf("%s: Link at 10Mbps Half Duplex\n", __func__);
                link_status->speed = CA_SPEED_10MBPS;
                link_status->duplex = CA_DUPLEX_HALF;
                return CA_E_OK;
        }

        return CA_E_OK;
}

static ca_status_t  __eth_phy_rtl8211_mdix_set(ca_uint8_t phy_dev, aal_phy_mdi_mode_t mdix_mode)
{
    ca_status_t ret = CA_E_OK;

    if (AAL_PHY_MDI_AUTO == mdix_mode) {
        ret = __eth_phy_regfield_write(phy_dev, __RTL8211_REG_MDI_MODE, __RTL8211_REG_MDI_MODE_BIT_MDI_AUTO, 1, 0);
    }
    else if (AAL_PHY_MDI_MDI == mdix_mode) {
        ret = __eth_phy_regfield_mask_write(phy_dev, __RTL8211_REG_MDI_MODE, 0x300, 0x300);
    }
    else {
        ret = __eth_phy_regfield_mask_write(phy_dev, __RTL8211_REG_MDI_MODE, 0x300, 0x200);
    }

    /* Should perform reset for RTL8211 PHY after change MDIX */
    if (CA_E_OK == ret) {
        __eth_phy_reset(phy_dev);
    }

    return ret;
}

static ca_status_t  __eth_phy_rtl8211_mdix_get(ca_uint8_t phy_dev, aal_phy_mdi_mode_t *mdix_mode)
{
    ca_uint16 data16 = 0;

    if (CA_E_OK != __eth_phy_regfield_read(phy_dev, __RTL8211_REG_MDI_MODE, 0, 16, &data16)) {
        return CA_E_INTERNAL;
    }

    if (data16 & (1 << __RTL8211_REG_MDI_MODE_BIT_MDI_AUTO)) {/* Manual config */
        if (data16 & (1 << __RTL8211_REG_MDI_MODE_BIT_MDI_FORCE))
            *mdix_mode = AAL_PHY_MDI_MDI;
        else
            *mdix_mode = AAL_PHY_MDI_MDIX;
    }
    else {
        *mdix_mode = AAL_PHY_MDI_AUTO;
    }

    return CA_E_OK;
}

//#define __RTL8211E_REG_MDI_MODE                       (0x10)
//#define __RTL8211E_REG_MDI_MODE_BIT_MDI_AUTO          (6)
//#define __RTL8211E_REG_MDI_MODE_BIT_MDI_FORCE         (5)

static ca_status_t __eth_phy_rtl8211_init(ca_uint8_t phy_dev)
{
    ca_status_t ret    = CA_E_OK;

    ret =__eth_phy_rtl8211_int_mask_all(phy_dev);
    if (CA_E_OK != ret) {
        return CA_E_ERROR;
    }

    ret =__eth_phy_rtl8211_int_status_clr(phy_dev);
    if (CA_E_OK != ret) {
        return CA_E_ERROR;
    }

    ret = __eth_phy_rtl8211_int_en_set(phy_dev, PHY_INTR_LINK_CHANGE);
    if (CA_E_OK != ret) {
        return CA_E_ERROR;
    }


    /* select extension page */
    __eth_phy_regfield_write(phy_dev, 31, 0, 16, __RTL8211_REG_PAGE_LCR);

    __eth_phy_regfield_write(phy_dev, 0x10, 0, 16, 0x6251); /* Link Act LED */
    __eth_phy_regfield_write(phy_dev, 0x11, 0, 16, 0x0); /* disable EEE LED */

    /* back to page 0 */
    __eth_phy_regfield_write(phy_dev, 31, 0, 16, 0);

    return CA_E_OK;

}


static ca_status_t  __eth_phy_rtl8214_int_mask_all(ca_uint8 phy_dev)
{
/*
    __eth_phy_regfield_write(phy_dev,__RTL8201F_REG_PAGE_SEL, 0, 16, __RTL8201F_REG_PAGE_INTR_EN);
    __eth_phy_regfield_write(phy_dev, __RTL8201F_REG_INTR_EN, 0, 16, 0);
    __eth_phy_regfield_write(phy_dev,__RTL8201F_REG_PAGE_SEL, 0, 16, 0);
*/
    return CA_E_OK;
}

static ca_status_t  __eth_phy_rtl8214_int_en_set(ca_uint8 phy_dev, ca_uint16_t data)
{
/*
    __eth_phy_regfield_write(phy_dev,__RTL8201F_REG_PAGE_SEL, 0, 16, __RTL8201F_REG_PAGE_INTR_EN);

    if (data & PHY_INTR_LINK_CHANGE) {
        __eth_phy_regfield_write(phy_dev,
                           __RTL8201F_REG_INTR_EN,
                           __RTL8201F_REG_INTR_EN_BIT_LINK,
                           1,
                           1);
    }

    if (data & PHY_INTR_DUPLEX_CHANGE) {
        __eth_phy_regfield_write(phy_dev,
                           __RTL8201F_REG_INTR_EN,
                           __RTL8201F_REG_INTR_EN_BIT_DUPLEX,
                           1,
                           1);
    }

    if (data & PHY_INTR_SPEED_CHANGE) {
        __eth_phy_regfield_write(phy_dev,
                           __RTL8201F_REG_INTR_EN,
                           __RTL8201F_REG_INTR_EN_BIT_LINK,
                           1,
                           1);
    }

    if (data & PHY_INTR_AN_FAIL) {
        __eth_phy_regfield_write(phy_dev,
                           __RTL8201F_REG_INTR_EN,
                           __RTL8201F_REG_INTR_EN_BIT_AN_ERR,
                           1,
                           1);
    }

    __eth_phy_regfield_write(phy_dev,__RTL8201F_REG_PAGE_SEL, 0, 16, 0);
*/
    return CA_E_OK;
}

static ca_status_t  __eth_phy_rtl8214_int_en_get(ca_uint8 phy_dev, ca_uint16_t *data)
{
    /*
    ca_uint16_t data16 = 0;

    __eth_phy_regfield_write(phy_dev, __RTL8201F_REG_PAGE_SEL, 0, 16, __RTL8201F_REG_PAGE_INTR_EN);
    __eth_phy_regfield_read(phy_dev, __RTL8201F_REG_INTR_EN, 0, 16, &data16);

    if (data16 & (0x1 << __RTL8201F_REG_INTR_EN_BIT_LINK)) {
        *data |= PHY_INTR_LINK_CHANGE;
        *data |= PHY_INTR_SPEED_CHANGE;
    }

    if (data16 & (0x1 << __RTL8201F_REG_INTR_EN_BIT_DUPLEX)) {
        *data |= PHY_INTR_DUPLEX_CHANGE;
    }

    if (data16 & (0x1 << __RTL8201F_REG_INTR_EN_BIT_AN_ERR)) {
        *data |= PHY_INTR_AN_FAIL;
    }

    __eth_phy_regfield_write(phy_dev,__RTL8201F_REG_PAGE_SEL, 0, 16, 0);
    */
    return CA_E_OK;

}

static ca_status_t  __eth_phy_rtl8214_int_status_get(ca_uint8 phy_dev, ca_uint16_t *data)
{
    /*
    ca_uint16_t data16 = 0;

    __eth_phy_regfield_read(phy_dev, __RTL8201F_REG_INTR_STATUS, 0, 16, &data16);

    if (data16 & (0x1 << __RTL8201F_REG_INTR_STATUS_BIT_LINK)) {
        *data |= PHY_INTR_LINK_CHANGE;
    }

    if (data16 & (0x1 << __RTL8201F_REG_INTR_STATUS_BIT_SPEED)) {
        *data |= PHY_INTR_SPEED_CHANGE;
    }

    if (data16 & (0x1 << __RTL8201F_REG_INTR_STATUS_BIT_DUPLEX)) {
        *data |= PHY_INTR_DUPLEX_CHANGE;
    }

    if (data16 & (0x1 << __RTL8201F_REG_INTR_STATUS_BIT_AN_ERR)) {
        *data |= PHY_INTR_AN_FAIL;
    }
    */
    return CA_E_OK;

}

static ca_status_t  __eth_phy_rtl8214_int_status_clr(ca_uint8 phy_dev)
{
    /*
    ca_uint16 data16 = 0;

    __eth_phy_regfield_read(phy_dev, __RTL8201F_REG_INTR_STATUS, 0, 16, &data16);
    */
    return CA_E_OK;
}

ca_status_t __eth_phy_rtl8214_init(ca_uint8_t phy_dev)
{
    /* From TaiWan team and Realtek
    Reg 29: 0x6602
    Reg 30: 0x84D7
    Reg 29: 0x6601
    Reg 30: 0x0540
    Reg 29: 0x6600
    Reg 30: 0x00C0

    Reg 29: 0x6602
    Reg 30: 0xF994
    Reg 29: 0x6601
    Reg 30: 0x0541
    Reg 29: 0x6600
    Reg 30: 0x00C0

    Reg 29: 0x6602
    Reg 30: 0x2DA3
    Reg 29: 0x6601
    Reg 30: 0x0542
    Reg 29: 0x6600
    Reg 30: 0x00C0

    Reg 29: 0x6602
    Reg 30: 0x3960
    Reg 29: 0x6601
    Reg 30: 0x0543
    Reg 29: 0x6600
    Reg 30: 0x00C0

    Reg 29: 0x6602
    Reg 30: 0x9728
    Reg 29: 0x6601
    Reg 30: 0x0544
    Reg 29: 0x6600
    Reg 30: 0x00C0

    Reg 29: 0x6602
    Reg 30: 0xF83F
    Reg 29: 0x6601
    Reg 30: 0x0545
    Reg 29: 0x6600
    Reg 30: 0x00C0

    Reg 29: 0x6602
    Reg 30: 0x9D85
    Reg 29: 0x6601
    Reg 30: 0x0423
    Reg 29: 0x6600
    Reg 30: 0x00C0

    Reg 29: 0x6602
    Reg 30: 0xD810
    Reg 29: 0x6601
    Reg 30: 0x0424
    Reg 29: 0x6600
    Reg 30: 0x00C0

    Reg 29: 0x1D11
    Reg 30: 0x1506

    Reg 29: 0x1D12
    Reg 30: 0x0800

    Reg 29: 0x6602
    Reg 30: 0xC3FA
    Reg 29: 0x6601
    Reg 30: 0x002E
    Reg 29: 0x6600
    Reg 30: 0x00C0
    */
    __eth_phy_regfield_write(phy_dev, 29, 0, 16, 0x6602);
    __eth_phy_regfield_write(phy_dev, 30, 0, 16, 0x84D7);
    __eth_phy_regfield_write(phy_dev, 29, 0, 16, 0x6601);
    __eth_phy_regfield_write(phy_dev, 30, 0, 16, 0x0540);
    __eth_phy_regfield_write(phy_dev, 29, 0, 16, 0x6600);
    __eth_phy_regfield_write(phy_dev, 30, 0, 16, 0x00C0);

    __eth_phy_regfield_write(phy_dev, 29, 0, 16, 0x6602);
    __eth_phy_regfield_write(phy_dev, 30, 0, 16, 0xF994);
    __eth_phy_regfield_write(phy_dev, 29, 0, 16, 0x6601);
    __eth_phy_regfield_write(phy_dev, 30, 0, 16, 0x0541);
    __eth_phy_regfield_write(phy_dev, 29, 0, 16, 0x6600);
    __eth_phy_regfield_write(phy_dev, 30, 0, 16, 0x00C0);

    __eth_phy_regfield_write(phy_dev, 29, 0, 16, 0x6602);
    __eth_phy_regfield_write(phy_dev, 30, 0, 16, 0x2DA3);
    __eth_phy_regfield_write(phy_dev, 29, 0, 16, 0x6601);
    __eth_phy_regfield_write(phy_dev, 30, 0, 16, 0x0542);
    __eth_phy_regfield_write(phy_dev, 29, 0, 16, 0x6600);
    __eth_phy_regfield_write(phy_dev, 30, 0, 16, 0x00C0);

    __eth_phy_regfield_write(phy_dev, 29, 0, 16, 0x6602);
    __eth_phy_regfield_write(phy_dev, 30, 0, 16, 0x3960);
    __eth_phy_regfield_write(phy_dev, 29, 0, 16, 0x6601);
    __eth_phy_regfield_write(phy_dev, 30, 0, 16, 0x0543);
    __eth_phy_regfield_write(phy_dev, 29, 0, 16, 0x6600);
    __eth_phy_regfield_write(phy_dev, 30, 0, 16, 0x00C0);

    __eth_phy_regfield_write(phy_dev, 29, 0, 16, 0x6602);
    __eth_phy_regfield_write(phy_dev, 30, 0, 16, 0x9728);
    __eth_phy_regfield_write(phy_dev, 29, 0, 16, 0x6601);
    __eth_phy_regfield_write(phy_dev, 30, 0, 16, 0x0544);
    __eth_phy_regfield_write(phy_dev, 29, 0, 16, 0x6600);
    __eth_phy_regfield_write(phy_dev, 30, 0, 16, 0x00C0);

    __eth_phy_regfield_write(phy_dev, 29, 0, 16, 0x6602);
    __eth_phy_regfield_write(phy_dev, 30, 0, 16, 0xF83F);
    __eth_phy_regfield_write(phy_dev, 29, 0, 16, 0x6601);
    __eth_phy_regfield_write(phy_dev, 30, 0, 16, 0x0545);
    __eth_phy_regfield_write(phy_dev, 29, 0, 16, 0x6600);
    __eth_phy_regfield_write(phy_dev, 30, 0, 16, 0x00C0);
    __eth_phy_regfield_write(phy_dev, 29, 0, 16, 0x6602);
    __eth_phy_regfield_write(phy_dev, 30, 0, 16, 0x9D85);
    __eth_phy_regfield_write(phy_dev, 29, 0, 16, 0x6601);
    __eth_phy_regfield_write(phy_dev, 0 , 0, 16, 0x0423);
    __eth_phy_regfield_write(phy_dev, 29, 0, 16, 0x6600);
    __eth_phy_regfield_write(phy_dev, 30, 0, 16, 0x00C0);
    __eth_phy_regfield_write(phy_dev, 29, 0, 16, 0x6602);
    __eth_phy_regfield_write(phy_dev, 30, 0, 16, 0xD810);
    __eth_phy_regfield_write(phy_dev, 29, 0, 16, 0x6601);
    __eth_phy_regfield_write(phy_dev, 30, 0, 16, 0x0424);
    __eth_phy_regfield_write(phy_dev, 29, 0, 16, 0x6600);
    __eth_phy_regfield_write(phy_dev, 30, 0, 16, 0x00C0);
    __eth_phy_regfield_write(phy_dev, 29, 0, 16, 0x1D11);
    __eth_phy_regfield_write(phy_dev, 30, 0, 16, 0x1506);
    __eth_phy_regfield_write(phy_dev, 29, 0, 16, 0x1D12);
    __eth_phy_regfield_write(phy_dev, 30, 0, 16, 0x0800);
    __eth_phy_regfield_write(phy_dev, 29, 0, 16, 0x6602);
    __eth_phy_regfield_write(phy_dev, 30, 0, 16, 0xC3FA);
    __eth_phy_regfield_write(phy_dev, 29, 0, 16, 0x6601);
    __eth_phy_regfield_write(phy_dev, 30, 0, 16, 0x002E);
    __eth_phy_regfield_write(phy_dev, 29, 0, 16, 0x6600);
    __eth_phy_regfield_write(phy_dev, 30, 0, 16, 0x00C0);

    return CA_E_OK;
}

ca_uint32_t g_phy_ops_dry_run = 0;

inline
ca_status_t
__aal_phy_mmd31_read (
	ca_uint32_t phy_base_addr,
	ca_uint32_t dev,
	ca_uint32_t reg,
	ca_uint16_t msk,
	ca_uint16_t* data)
{
	ca_uint32_t ocp_addr = (reg / 0x10);
	ca_uint32_t ocp_reg  = (16 + ((reg % 0x10) / 2));


	if(g_phy_ops_dry_run) {
		*data = 0xFFFF;
		goto ERR_AAL_PHY_MMD31_READ;
	}

	aal_mdio_write(0, 1, phy_base_addr, 31, 0, ocp_addr);
	aal_mdio_read(0, 1, phy_base_addr, 16, 0, data);

ERR_AAL_PHY_MMD31_READ:
	ca_printf (
	 "%s: L%u, phy_base %u, ocp_addr %#x(dev %u), ocp_reg %#x(reg %#x), msk %#x, data %#x\n", __FUNCTION__, __LINE__,
	 phy_base_addr, ocp_addr, dev,
	 ocp_reg, reg,
	 msk, *data );

	return CA_E_OK;
}

inline
ca_status_t
__aal_phy_mmd31_write (
	ca_uint32_t phy_base_addr,
	ca_uint32_t dev,
	ca_uint32_t reg,
	ca_uint16_t msk,
	ca_uint16_t* data)
{
	ca_uint32_t ocp_addr = (reg / 0x10);
	ca_uint32_t ocp_reg  = (16 + ((reg % 0x10) / 2));
	ca_uint16_t tmp = 0;

	if ( !data ) {
		goto ERR_AAL_PHY_MMD31_WRITE;
	}

	tmp = *data;

	if(g_phy_ops_dry_run) {
		goto ERR_AAL_PHY_MMD31_WRITE;
	}

	aal_mdio_write(0, 1, phy_base_addr, 31, 0, ocp_addr);
	aal_mdio_write(0, 1, phy_base_addr, 16, 0, *data);

	aal_mdio_write(0, 1, phy_base_addr, 31, 0, ocp_addr);
	aal_mdio_read(0, 1, phy_base_addr, 16, 0, &tmp);

ERR_AAL_PHY_MMD31_WRITE:
	ca_printf (
	 "%s: L%u, phy_base %u, ocp_addr %#x(dev %u), ocp_reg %#x(reg %#x), msk %#x, data %#x\n", __FUNCTION__, __LINE__,
	 phy_base_addr, ocp_addr, dev,
	 ocp_reg, reg,
	 msk, tmp );

	return CA_E_OK;
}


inline
ca_status_t
__phy_rtl8226b_read (
	ca_uint32_t phy_base_addr,
	ca_uint32_t st,
	ca_uint32_t dev,
	ca_uint32_t reg,
	ca_uint16_t msk,
	ca_uint16_t* data)
{
	if (g_phy_ops_dry_run) {
		*data = 0xFFFF;
		goto ERR_AAL_PHY_MMD_READ;
	}

	aal_mdio_read (0, st, phy_base_addr, dev, reg, data);

        __PHY_DBG("%s: L%u, phy_base %u, dev %u, reg %#x, msk %#x, data %#x\n", __FUNCTION__, __LINE__,
                phy_base_addr, dev, reg, msk, *data );

	return CA_E_OK;

ERR_AAL_PHY_MMD_READ:
	ca_printf("%s: L%u, [Dry run] phy_base %u, dev %u, reg %#x, msk %#x, data %#x\n", __FUNCTION__, __LINE__,
		phy_base_addr, dev, reg, msk, *data );

	return CA_E_ERROR;
}

inline
ca_status_t
__phy_rtl8226b_write (
	ca_uint32_t phy_base_addr,
	ca_uint32_t st,
	ca_uint32_t dev,
	ca_uint32_t reg,
	ca_uint16_t msk,
	ca_uint16_t* data)
{
	ca_uint16_t tmp;

	if ( !data ) {
		goto ERR_AAL_PHY_MMD_WRITE;
	}

	tmp = *data;

	if(g_phy_ops_dry_run) {
		goto ERR_AAL_PHY_MMD_WRITE;
	}

	aal_mdio_read(0, st, phy_base_addr, dev, reg, &tmp);
	tmp = ( ( tmp & ~msk ) | ( *data & msk ) );
	aal_mdio_write(0, st, phy_base_addr, dev, reg, tmp);
	aal_mdio_read(0, st, phy_base_addr, dev, reg, &tmp);

	*data = 0xffff;

	 __PHY_DBG("%s: L%u, phy_base %u, dev %u,  reg %#x, msk %#x, data %#x\n", __FUNCTION__, __LINE__,
                phy_base_addr, dev, reg, msk, tmp );

	return CA_E_OK;

ERR_AAL_PHY_MMD_WRITE:
	if (data != NULL) {
		ca_printf("%s: L%u, [Dry run] phy_base %u, dev %u,  reg %#x, msk %#x, data %#x\n", __FUNCTION__, __LINE__,
				phy_base_addr, dev, reg, msk, tmp );
		*data = 0xffff;
	}
	return CA_E_ERROR;
}

static ca_status_t
__eth_phy_rtl8226b_duplex_get(
        ca_uint8_t    phy_dev,
        ca_boolean_t* duplex)
{
    ca_uint32_t status;
	ca_uint16_t data;

	status = __phy_rtl8226b_read(phy_dev,0,31,0xa434,0xffff,&data);

    *duplex = ( data & 0x0008 ) ? 1: 0;

	return CA_E_OK;
}

static ca_status_t
__eth_phy_rtl8226b_link_status_get(
	ca_uint8_t phy_dev,
	aal_phy_link_status_t* link_status)
{
	ca_uint32_t  status;
	ca_uint16_t  data,
		     i;
	ca_uint32_t  spd_grp,
		     spd;

	for(i = 0; i < 2; i++){
		status = __phy_rtl8226b_read(phy_dev,0,31,0xa402,0xffff,&data);
	}

	link_status->link_up = (( data & 0x0004 ) ? 1 : 0);

	if(link_status->link_up) {
	} else {
		goto ERR_8226B_LINK_STS_GET;
	}

	status = __phy_rtl8226b_read(phy_dev,0,31,0xa434,0xffff,&data);
	spd_grp = ( data & ( 0x0600 )) >> 9;
	spd = ( data & ( 0x0030 )) >> 4;

	if (spd_grp) {
		if (spd == 1) {
			link_status->speed = AAL_PHY_SPEED_2500;
		} else if(spd == 3) {
			link_status->speed = AAL_PHY_SPEED_1000;
		} else {
			goto ERR_8226B_LINK_STS_GET;
		}
	}
	else {
		if(spd == 0) {
			link_status->speed = AAL_PHY_SPEED_10;
		} else if(spd == 1) {
			link_status->speed = AAL_PHY_SPEED_100;
		} else if(spd == 2) {
			link_status->speed = AAL_PHY_SPEED_1000;
		}
	}

	__eth_phy_rtl8226b_duplex_get(phy_dev,&link_status->duplex);

ERR_8226B_LINK_STS_GET:
	__PHY_DBG(
		"%s: L%u, link status %u, speed %u, duplex %s\n",__FUNCTION__,__LINE__,
		link_status->link_up,link_status->speed,
		( link_status->duplex ? "Full" : "Half" ));

	return CA_E_OK;
}

ca_status_t
__eth_phy_rtl8226b_init(
	ca_uint8_t phy_base_addr)
{
	ca_uint32_t        i, idx;
	aal_phy_reg_ops_t* phy_prf         = &rtl8226b_reg_ops[0];
	ca_uint32_t        mmd_ops, mmd_dv, mmd_rg,
			   mmd_msk, mmd_dt;
        ca_uint16_t        dt;
	ca_uint32_t        mmd_rd_rtry_lmt = 3;
	ca_uint32_t        mmd_rd_rtry_cnt = 0;
	ca_status_t(*ops_fun)(ca_uint32_t,ca_uint32_t,ca_uint32_t,ca_uint32_t,ca_uint16_t,ca_uint16_t * );

        for (idx = 0; idx < CFG_ID_PHY_INTERFACE_LEN; idx++) {
		if(g_phy_addr[ idx ] == phy_base_addr) {
			break;
		}
	}

	for (i = 0; ; i++) {
		mmd_ops = phy_prf[i].ops;

		if (mmd_ops == MAX_AAL_PHY_MMD_OPS) {
			break;
		}

		mmd_dv = phy_prf[i].dev;
		mmd_rg = phy_prf[i].reg;
		mmd_msk = phy_prf[i].msk;
		mmd_dt = phy_prf[i].data;
		dt     = phy_prf[i].data;

		if(phy_prf[i].ops == AAL_PHY_MMD_RD) {
			ops_fun  = __phy_rtl8226b_read;
		} else {
			ops_fun  = __phy_rtl8226b_write;
		}

		while(1) {
			ops_fun(phy_base_addr, 0, mmd_dv, mmd_rg, mmd_msk, &dt);

			if (phy_prf[i].ops == AAL_PHY_MMD_WR) {
				break;
			}
			/* check data read from register */
			if ((mmd_msk & mmd_dt) == (mmd_msk & dt) || mmd_rd_rtry_cnt >= mmd_rd_rtry_lmt || dt == 0xFFFF) {
				break;
			}
			mdelay(10);
			mmd_rd_rtry_cnt++;
		}

		if (mmd_rd_rtry_cnt >= mmd_rd_rtry_lmt) {
			ca_printf("%s: mmd_dv=%d, mmd_rg=0x%x, mmd_rd_rtry_cnt %d exceeds %d!!\n", __func__, mmd_dv, mmd_rg, mmd_rd_rtry_cnt, mmd_rd_rtry_lmt);
			break;
		}
		mmd_rd_rtry_cnt = 0;
	}

	return CA_E_OK;
}

#define PHY_MMD_VEND1   30
#define PHY_MMD_VEND2   31

static ca_status_t
__eth_phy_rtl8261i_duplex_get(
        ca_uint8_t    phy_dev,
        ca_boolean_t* duplex)
{
	printk("%s: phy_dev=%d\n", __func__, phy_dev);
	return CA_E_OK;
}

ca_status_t
__eth_phy_rtl8261i_restart_nway(
	 ca_uint8_t phy_dev)
{
	ca_uint16_t     data;

	printk("%s: restart RTL 8261i nway, phy_dev=%d..\n", __func__, phy_dev);

	data = 0x3200;
	 __phy_rtl8226b_write(phy_dev, 0, 7, 0, 0xffff, &data);
	mdelay(100);
	 __phy_rtl8226b_read(phy_dev, 0, 7, 0, 0xffff, &data);
	printk("%s: read back 7.0-data=0x%x\n", __func__, data);
	return CA_E_OK;
}

ca_status_t
__eth_phy_rtl8261i_check_cfgwrd(
         ca_uint8_t phy_dev)
{
        ca_uint16_t     data;

        printk("%s: check configure word, phy_dev=%d..\n", __func__, phy_dev);

	data = 6;
        __phy_rtl8226b_write(phy_dev, 0, 31, 2, 0xffff, &data);
         __phy_rtl8226b_read(phy_dev, 0, 31, 2, 0xffff, &data);
        printk("%s: read back 31.2-data=0x%x\n", __func__, data);
        data = 0x7000;
        __phy_rtl8226b_write(phy_dev, 0, 6, 12, 0xffff, &data);
        __phy_rtl8226b_read(phy_dev, 0, 6, 12, 0xffff, &data);
        printk("%s: read back 6.12-data=0x%x\n", __func__, data);
        data = 0x140;
        __phy_rtl8226b_write(phy_dev, 0, 7, 31, 0xffff, &data);
        __phy_rtl8226b_read(phy_dev, 0, 7, 31, 0xffff, &data);
        printk("%s: read back 7.31-data=0x%x\n", __func__, data);


        __phy_rtl8226b_read(phy_dev, 0, 31, 21, 0xffff, &data);
        printk("%s: read back 31.21-data=0x%x\n", __func__, data);
        __phy_rtl8226b_read(phy_dev, 0, 31, 21, 0xffff, &data);
        printk("%s: read back 31.21-data=0x%x\n", __func__, data);
        __phy_rtl8226b_read(phy_dev, 0, 31, 21, 0xffff, &data);
        printk("%s: read back 31.21-data=0x%x\n", __func__, data);
        __phy_rtl8226b_read(phy_dev, 0, 31, 21, 0xffff, &data);
        printk("%s: read back 31.21-data=0x%x\n", __func__, data);
        __phy_rtl8226b_read(phy_dev, 0, 31, 21, 0xffff, &data);
        printk("%s: read back 31.21-data=0x%x\n", __func__, data);
        __phy_rtl8226b_read(phy_dev, 0, 31, 21, 0xffff, &data);
        printk("%s: read back 31.21-data=0x%x\n", __func__, data);
	return CA_E_OK;

}

static ca_status_t
__eth_phy_rtl8261i_link_status_get(
        ca_uint8_t phy_dev,
        aal_phy_link_status_t* link_status)
{
	ca_uint16_t	data;
	ca_uint16_t	speed;

	//printk("%s: phy_dev=%d\n", __func__, phy_dev);
	 __phy_rtl8226b_read(phy_dev, 0, 31, 0xa434, 0xffff, &data);

	link_status->link_up = (data & 0x4) >> 2;
	link_status->duplex = (data & 0x8) >> 3;
	//printk("%s: link_up=%d, duplex=%d\n", __func__, link_status->link_up, link_status->duplex);
	//printk("%s: 31.0xa434.1-data=0x%x\n", __func__, data);

	speed = ((data & 0x30) >> 4) + ((data & 0x600) >> 7);
	//printk("%s: speed=0x%x\n", __func__, speed);
	switch (speed) {
		case 0:
			link_status->speed = AAL_PHY_SPEED_10;
			break;
		case 1:
			link_status->speed = AAL_PHY_SPEED_100;
			break;
		case 2:
			link_status->speed = AAL_PHY_SPEED_1000;
			break;
		case 4:
			link_status->speed = AAL_PHY_SPEED_10000;
			break;
		case 5:
			link_status->speed = AAL_PHY_SPEED_2500;
			break;
		case 6:
			link_status->speed = AAL_PHY_SPEED_5000;
			break;
	}
	//printk("%s: link_status->speed=%d\n", __func__, link_status->speed);
	return CA_E_OK;
}

#define REG32_FIELD_SET(_data, _val, _fOffset, _fMask)      ((_data & ~(_fMask)) | ((_val << (_fOffset)) & (_fMask)))
void __eth_phy_rtl8261i_serdes_mode_usxgmii_set(ca_uint8_t phy_dev)
{
	ca_uint16_t data;

	__phy_rtl8226b_read(phy_dev, 0, PHY_MMD_VEND1, 0x105, 0xffff, &data);
	data = REG32_FIELD_SET(data, 0x0, 0, 0x1);
	__phy_rtl8226b_write(phy_dev, 0, PHY_MMD_VEND1, 0x105, 0xffff, &data);
	__phy_rtl8226b_read(phy_dev, 0, PHY_MMD_VEND1, 0x105, 0xffff, &data);
	printk("%s: read back PHY_MMD_VEND1.0x105=0x%x\n", __func__, data);

	__phy_rtl8226b_read(phy_dev, 0, PHY_MMD_VEND1, 0xc2, 0xffff, &data);
        data = REG32_FIELD_SET(data, 0xD, 0, 0x3FF);
        __phy_rtl8226b_write(phy_dev, 0, PHY_MMD_VEND1, 0xc2, 0xffff, &data);
        __phy_rtl8226b_read(phy_dev, 0, PHY_MMD_VEND1, 0xc2, 0xffff, &data);
        printk("%s: read back PHY_MMD_VEND1.0xc2=0x%x\n", __func__, data);

	__phy_rtl8226b_read(phy_dev, 0, PHY_MMD_VEND1, 0x68, 0xffff, &data);
	data = REG32_FIELD_SET(data, 0x0, 15, 0x8000);
	__phy_rtl8226b_write(phy_dev, 0, PHY_MMD_VEND1, 0x68, 0xffff, &data);
	__phy_rtl8226b_read(phy_dev, 0, PHY_MMD_VEND1, 0x68, 0xffff, &data);
	printk("%s: read back PHY_MMD_VEND1.0x68=0x%x\n", __func__, data);

	__phy_rtl8226b_read(phy_dev, 0, PHY_MMD_VEND1, 0x2a2, 0xffff, &data);
	data = REG32_FIELD_SET(data, 0x0, 7, 0x80);
	__phy_rtl8226b_write(phy_dev, 0, PHY_MMD_VEND1, 0x2a2, 0xffff, &data);
	__phy_rtl8226b_read(phy_dev, 0, PHY_MMD_VEND1, 0x2a2, 0xffff, &data);
	printk("%s: read back PHY_MMD_VEND1.0x2a2=0x%x\n", __func__, data);
}

static void __eth_phy_rtl_write_profile(ca_uint8_t phy_base_addr, aal_phy_reg_ops_t* phy_prf)
{
        ca_uint32_t        i;
	ca_uint32_t        mmd_ops, mmd_dv, mmd_rg, mmd_msk, mmd_dt;
	ca_uint16_t        dt;
	ca_uint32_t        mmd_rd_rtry_lmt = 3;
	ca_uint32_t        mmd_rd_rtry_cnt = 0;
        ca_status_t(*ops_fun)(ca_uint32_t,ca_uint32_t,ca_uint32_t,ca_uint32_t,ca_uint16_t,ca_uint16_t * );

        for (i = 0; ; i++) {
                mmd_ops = phy_prf[i].ops;

                if (mmd_ops == MAX_AAL_PHY_MMD_OPS) {
                        break;
                }

                mmd_dv = phy_prf[i].dev;
                mmd_rg = phy_prf[i].reg;
                mmd_msk = phy_prf[i].msk;
                mmd_dt = phy_prf[i].data;
                dt     = phy_prf[i].data;

                if(phy_prf[i].ops == AAL_PHY_MMD_RD) {
                        ops_fun  = __phy_rtl8226b_read;
                } else {
                        ops_fun  = __phy_rtl8226b_write;
                }

//ca_printf("%s: phy_prf[i].ops=%d, mmd_dv=%d, mmd_rg=0x%x, mmd_msk=0x%x, mmd_dt=0x%x\n", __func__, phy_prf[i].ops, mmd_dv, mmd_rg, mmd_msk, mmd_dt);

                while(1) {
                        ops_fun(phy_base_addr, 0, mmd_dv, mmd_rg, mmd_msk, &dt);

                        if (phy_prf[i].ops == AAL_PHY_MMD_WR) {
                                break;
                        }
                        /* check data read from register */
                        if ((mmd_msk & mmd_dt) == (mmd_msk & dt) || mmd_rd_rtry_cnt >= mmd_rd_rtry_lmt || dt == 0xFFFF) {
                                break;
                        }
                        mdelay(10);
                        mmd_rd_rtry_cnt++;
                }

                if (mmd_rd_rtry_cnt >= mmd_rd_rtry_lmt) {
                        ca_printf("%s: mmd_dv=%d, mmd_rg=0x%x, mmd_rd_rtry_cnt %d exceeds %d!!\n", __func__, mmd_dv, mmd_rg, mmd_rd_rtry_cnt, mmd_rd_rtry_lmt);
                        break;
                }
                mmd_rd_rtry_cnt = 0;
        }
}

#define BIT_9	0x0200
#define BIT_11	0x0800
#define BIT_15	0x8000
void __eth_phy_rtl8261i_serdes_reg_write(ca_uint8_t phy_base_addr, ca_uint16_t page, ca_uint16_t reg, ca_uint16_t data)
{
	ca_uint16_t  regData = 0, phyData = 0;

	regData |= (page & 0x3f);
	regData |= ((reg & 0x1f) << 6);
	regData |= (BIT_11 | BIT_15);
	phyData = data;

	printk("%s: page=0x%x, reg=0x%x, data=0x%x\n", __func__, page, reg, data);
	printk("%s: regData=0x%x, phyData=0x%x\n", __func__, regData, phyData);
	__phy_rtl8226b_write(phy_base_addr, 0, PHY_MMD_VEND1, 321, 0xffff, &phyData);
	__phy_rtl8226b_write(phy_base_addr, 0, PHY_MMD_VEND1, 323, 0xffff, &regData);
}

#define PHY_826X_SERDES_MAX_RETRY                   10
static void __eth_phy_rtl8261i_serdes_reg_read(ca_uint8_t phy_base_addr, ca_uint16_t page, ca_uint16_t reg, ca_uint16_t *pData)
{
	int i;
	ca_uint16_t  regData = 0, phyData = 0;

	regData |= (page & 0x3f);
	regData |= ((reg & 0x1f) << 6);
	regData |= BIT_15;

	printk("%s: page=0x%x, reg=0x%x\n", __func__, page, reg);
	printk("%s: regData=0x%x\n", __func__, regData);

	__phy_rtl8226b_write(phy_base_addr, 0, PHY_MMD_VEND1, 323, 0xffff, &regData);

	for (i = 0; i < PHY_826X_SERDES_MAX_RETRY; i++)
	{
		__phy_rtl8226b_read(phy_base_addr, 0, PHY_MMD_VEND1, 323, 0xffff, &regData);
		if ((regData & BIT_15) == 0)
		{
			break;
		}
		udelay(10);
	}
	if (i == PHY_826X_SERDES_MAX_RETRY)
	{
		printk("%s: Serdes timeout!!\n", __func__);
		return;
	}

	__phy_rtl8226b_read(phy_base_addr, 0, PHY_MMD_VEND1, 322, 0xffff, &phyData);

	*pData = phyData;
}

ca_status_t
__eth_phy_rtl8261i_init(
        ca_uint8_t phy_base_addr)
{
	int i, count;
	int timeout=10;
	ca_uint16_t reg;
	ca_uint16_t data;

	printk("%s: phy_base_addr=%d\n", __func__, phy_base_addr);

	data = 0x801E;
	__phy_rtl8226b_write(phy_base_addr, 0, PHY_MMD_VEND2, 0xA436, 0xffff, &data);

	data = 0x10;
	__phy_rtl8226b_write(phy_base_addr, 0, PHY_MMD_VEND2, 0xB820, 0xffff, &data);
	while (timeout--) {
		/* check patch request enable is ready */
		__phy_rtl8226b_read(phy_base_addr, 0, PHY_MMD_VEND2, 0xB800, 0xffff, &data);
		if (data & 0x40) {
			printk("%s: patch request enable ready!!\n", __func__);
			break;
		}
		mdelay(10);
	}
	if (timeout == 0) {
		printk("%s: patch request enable timeout!!\n", __func__);
	}

	__eth_phy_rtl_write_profile(phy_base_addr, &rtl8261i_patch_reg_ops[0]);

	data = 0;
	__phy_rtl8226b_write(phy_base_addr, 0, PHY_MMD_VEND2, 0xB820, 0xffff, &data);
	while (timeout--) {
		/* check patch request disable is ready */
		__phy_rtl8226b_read(phy_base_addr, 0, PHY_MMD_VEND2, 0xB800, 0xffff, &data);
		if (!(data & 0x40)) {
			printk("%s: patch request disable ready!!\n", __func__);
			break;
		}
		mdelay(10);
	}
	if (timeout == 0) {
		printk("%s: patch request disable timeout!!\n", __func__);
	}

	/* lock request */
	data = 0x0580;
	__phy_rtl8226b_write(phy_base_addr, 0, PHY_MMD_VEND2, 0xA4A0, 0xffff, &data);

	while (timeout--) {
		/* check patch request enable is ready */
		__phy_rtl8226b_read(phy_base_addr, 0, PHY_MMD_VEND2, 0xA600, 0xffff, &data);
		if (data & 0xff) {
			printk("%s: lock request enable ready!!\n", __func__);
			break;
		}
		mdelay(10);
	}
	if (timeout == 0) {
		printk("%s: lock request enable timeout!!\n", __func__);
	}

	__eth_phy_rtl_write_profile(phy_base_addr, &rtl8261i_lock_reg_ops[0]);

	data = 0x180;
	__phy_rtl8226b_write(phy_base_addr, 0, PHY_MMD_VEND2, 0xA4A0, 0xffff, &data);
	while (timeout--) {
		/* check patch request enable is ready */
		__phy_rtl8226b_read(phy_base_addr, 0, PHY_MMD_VEND2, 0xB800, 0xffff, &data);
		if (!(data & 0x40)) {
			printk("%s: lock request disable ready!!\n", __func__);
			break;
		}
		mdelay(10);
	}
	if (timeout == 0) {
		printk("%s: lock request disable timeout!!\n", __func__);
	}

	data = 0x801E;
	__phy_rtl8226b_write(phy_base_addr, 0, PHY_MMD_VEND2, 0xA436, 0xffff, &data);
	__phy_rtl8226b_read(phy_base_addr, 0, PHY_MMD_VEND2, 0xA436, 0xffff, &data);
        printk("PHY_MMD_VEND2.0xA436-data=0x%x]\n", data);
	data = 0x0001;
	__phy_rtl8226b_write(phy_base_addr, 0, PHY_MMD_VEND2, 0xA438, 0xffff, &data);
	__phy_rtl8226b_read(phy_base_addr, 0, PHY_MMD_VEND2, 0xA438, 0xffff, &data);
        printk("PHY_MMD_VEND2.0xA438-data=0x%x]\n", data);
	data = 0xFA17;
	__phy_rtl8226b_write(phy_base_addr, 0, PHY_MMD_VEND2, 0xBF1A, 0xffff, &data);
	__phy_rtl8226b_read(phy_base_addr, 0, PHY_MMD_VEND2, 0xBF1A, 0xffff, &data);
        printk("PHY_MMD_VEND2.0xBF1A-data=0x%x]\n", data);
	data = 0x7616;
	__phy_rtl8226b_write(phy_base_addr, 0, PHY_MMD_VEND2, 0xBF1C, 0xffff, &data);
	__phy_rtl8226b_read(phy_base_addr, 0, PHY_MMD_VEND2, 0xBF1C, 0xffff, &data);
        printk("PHY_MMD_VEND2.0xBF1C-data=0x%x]\n", data);
	data = 0x577A;
	__phy_rtl8226b_write(phy_base_addr, 0, PHY_MMD_VEND2, 0xBF26, 0xffff, &data);
	__phy_rtl8226b_read(phy_base_addr, 0, PHY_MMD_VEND2, 0xBF26, 0xffff, &data);
        printk("PHY_MMD_VEND2.0xBF26-data=0x%x]\n", data);

	/* top regsiters */
	count = sizeof(rtl8261i_top_reg_ops) / (sizeof(rtl8261i_top_reg_t));
	for (i = 0; i < count; i++) {
		reg = rtl8261i_top_reg_ops[i].page * 8 + (rtl8261i_top_reg_ops[i].reg - 16);
		data = rtl8261i_top_reg_ops[i].data;
		//printk("%s: page=0x%x, reg=%d, data=0x%x\n", __func__, rtl8261i_top_reg_ops[i].page, rtl8261i_top_reg_ops[i].reg, data);
		__phy_rtl8226b_write(phy_base_addr, 0, PHY_MMD_VEND1, reg, 0xffff, &data);
		__phy_rtl8226b_read(phy_base_addr, 0, PHY_MMD_VEND1, reg, 0xffff, &data);
		//printk("TOP[i=%d, reg=0x%x, data=0x%x]\n", i, reg, data);
	}

	/* USXGMII mode */
	__phy_rtl8226b_read(phy_base_addr, 0, PHY_MMD_VEND1, 0x105, 0xffff, &data);
	printk("%s: USXGMII mode PHY_MMD_VEND1.0x105=0x%x\n", __func__, data);

	/* read SDS data for 2.5G mode */
	/* page:6 addr:14 bit:9, 1-XGMII, 0-GMII */
	__eth_phy_rtl8261i_serdes_reg_read(phy_base_addr, 6, 14, &data);
	printk("%s: SDS 6:14-data=0x%x\n", __func__, data);
	data |= BIT_9;
	__eth_phy_rtl8261i_serdes_reg_write(phy_base_addr, 6, 14, data);
	__eth_phy_rtl8261i_serdes_reg_read(phy_base_addr, 6, 14, &data);
	printk("%s: set XGMII mode read back SDS 6:14-data=0x%x\n", __func__, data);
	return CA_E_OK;
}

/*******************************************************************************/
/*                 Intel PHY Driver control block                              */
/*******************************************************************************/
#define PHY_REG_MIISTAT                          (24)
#define INTL_PHY_MIISTAT_DUPLEX_MASK            (0x8)
#define INTL_PHY_MIISTAT_SPEED_MASK             (0x7)
#define INTL_PHY_SPEED_10                       (0x0)
#define INTL_PHY_SPEED_100                      (0x1)
#define INTL_PHY_SPEED_1000                     (0x2)
#define INTL_PHY_SPEED_2500                     (0x4)
static ca_status_t __eth_phy_intl212b_init(ca_uint8_t phy_dev)
{
    return CA_E_OK;
}

static ca_status_t  __eth_phy_intl212b_mdix_set(ca_uint8_t phy_dev, aal_phy_mdi_mode_t mdix_mode)
{
    return CA_E_OK;
}

static ca_status_t  __eth_phy_intl212b_mdix_get(ca_uint8_t phy_dev, aal_phy_mdi_mode_t *mdix_mode)
{
    return CA_E_OK;
}

static ca_status_t  __eth_phy_intl212b_int_mask_all(ca_uint8 phy_dev)
{
    return CA_E_OK;
}

static ca_status_t  __eth_phy_intl212b_int_en_set(ca_uint8 phy_dev, ca_uint16_t data)
{
    return CA_E_OK;
}

static ca_status_t  __eth_phy_intl212b_int_en_get(ca_uint8 phy_dev, ca_uint16_t *data)
{
    return CA_E_OK;
}

static ca_status_t  __eth_phy_intl212b_int_status_get(ca_uint8 phy_dev, ca_uint16_t *data)
{
    return CA_E_OK;
}

static ca_status_t  __eth_phy_intl212b_int_status_clr(ca_uint8 phy_dev)
{
    return CA_E_OK;
}

static ca_status_t __eth_phy_intl212b_link_status_get(ca_uint8_t phy_dev, aal_phy_link_status_t *link_status)
{
    ca_uint16 data16 = 0;

    __eth_phy_regfield_read(phy_dev, PHY_REG_STATUS, 0, 16, &data16);

    if (data16 & (0x1 << 2)) {
        link_status->link_up = TRUE;
    }
    else {
        link_status->link_up  = FALSE;
        link_status->speed    = AAL_PHY_SPEED_10;
        link_status->duplex   = FALSE;
        return CA_E_OK;
    }

    /* phy's actual speed and duplex can be got from mii stat register */
    data16 = 0;
    __eth_phy_regfield_read(phy_dev, PHY_REG_MIISTAT, 0, 16, &data16);

    switch (data16 & INTL_PHY_MIISTAT_SPEED_MASK) {
        case INTL_PHY_SPEED_100:
            link_status->speed = AAL_PHY_SPEED_100;
            break;
        case INTL_PHY_SPEED_1000:
            link_status->speed = AAL_PHY_SPEED_1000;
            break;
        case INTL_PHY_SPEED_2500:
            link_status->speed = AAL_PHY_SPEED_2500;
            break;
        case INTL_PHY_SPEED_10:
        default:
            link_status->speed = AAL_PHY_SPEED_10;
            break;
    }

    if (data16 & INTL_PHY_MIISTAT_DUPLEX_MASK) {
        link_status->duplex = CA_DUPLEX_FULL;
    }
    else {
        link_status->duplex = CA_DUPLEX_HALF;
    }
    return CA_E_OK;
}

ca_status_t __eth_phy_intl241_init(ca_uint8_t phy_base_addr)
{
	ca_status_t ret;
	ca_uint16_t	data;

	/* set to rate adaption mode */
	if (g_phy_intf[AAL_LPORT_ETH_NI6] == AAL_NI_IF_MODE_QXGMII_RATE_ADAPT) {
		printk("%s: phy_base_addr=%d\n", __func__, phy_base_addr);
		ret = aal_mdio_read(0, 0, phy_base_addr, 0x1E, 8, &data);
		printk("%s: read 0x1E.8 ret=%d, data=0x%x\n", __func__, ret, data);
		data = 0x30e2;
		ret = aal_mdio_write(0, 0, phy_base_addr, 0x1E, 8, data);
		printk("%s: write 0x1E.8=0x30e2 ret=%d\n", __func__, ret);
		ret = aal_mdio_read(0, 0, phy_base_addr, 0x1E, 8, &data);
		printk("%s: read 0x1E.8 ret=%d, data=0x%x\n", __func__, ret, data);

		printk("%s: set interrupt mask..\n", __func__);
		data = 1;	/* bit 0 is LSTC */
		ret = aal_mdio_write(0, 1, phy_base_addr, 0x19, 0, data);
		printk("%s: write 0x19=1 ret=%d\n", __func__, ret);
	}
	return CA_E_OK;
}

static ca_status_t  __eth_phy_intl241_link_status_get(ca_uint8_t phy_dev, aal_phy_link_status_t *link_status)
{
	ca_status_t ret;
	ca_uint16_t data;

	ret = __eth_phy_intl212b_link_status_get(phy_dev, link_status);

	aal_mdio_read(0, 1, phy_dev, 0x1a, 0, &data);

	return ret;
}

static ca_status_t __eth_phy_intl241_duplex_get(ca_uint8_t phy_dev, ca_boolean_t *duplex)
{
	return CA_E_ERROR;
}

/*******************************************************************************/
/*                 Ethernet PHY Driver control block                            */
/*******************************************************************************/

//phy_dev_t  *p_eth_phy_dev[ETH_PHY_NUM_MAX] = {0};
extern phy_dev_t  *p_eth_phy_dev[];

phy_drv_t rtl8201f_phy_drv = {
	__eth_phy_rtl8201f_init,
	__eth_phy_reset,
	__eth_phy_auto_neg_restart,
	__eth_phy_power_set,
	__eth_phy_power_get,
	__eth_phy_auto_neg_set,
	__eth_phy_auto_neg_get,
	__eth_phy_ability_adv_set,
	__eth_phy_ability_adv_get,
	__eth_phy_partner_ability_adv_get,
	__eth_phy_link_status_get,
	__eth_phy_speed_set,
	__eth_phy_speed_get,
	__eth_phy_duplex_set,
	__eth_phy_duplex_get,
	__eth_phy_flow_ctrl_set,
	__eth_phy_flow_ctrl_get,
	__eth_phy_rtl8201f_mdix_set,
	__eth_phy_rtl8201f_mdix_get,
	__eth_phy_loopback_set,
	__eth_phy_loopback_get,
	__eth_phy_rtl8201f_int_mask_all,
	__eth_phy_rtl8201f_int_en_set,
	__eth_phy_rtl8201f_int_en_get,
	__eth_phy_rtl8201f_int_status_get,
	__eth_phy_rtl8201f_int_status_clr,
	__eth_phy_debug_info_get
};

phy_dev_t __phy_rtl_8201f_dev ={
	.name  = "RTL8201F",
	.oui   = PHY_OUI_RTK,
	.model = PHY_MODEL_RTL8201F,
	.drv   = &rtl8201f_phy_drv,
};

phy_drv_t rtl8211_phy_drv = {
	__eth_phy_rtl8211_init,
	__eth_phy_reset,
	__eth_phy_auto_neg_restart,
	__eth_phy_power_set,
	__eth_phy_power_get,
	__eth_phy_auto_neg_set,
	__eth_phy_auto_neg_get,
	__eth_phy_ability_adv_set,
	__eth_phy_ability_adv_get,
	__eth_phy_partner_ability_adv_get,
	__eth_phy_rtl8211_link_status_get,
	__eth_phy_speed_set,
	__eth_phy_speed_get,
	__eth_phy_duplex_set,
	__eth_phy_duplex_get,
	__eth_phy_flow_ctrl_set,
	__eth_phy_flow_ctrl_get,
	__eth_phy_rtl8211_mdix_set,
	__eth_phy_rtl8211_mdix_get,
	__eth_phy_loopback_set,
	__eth_phy_loopback_get,
	__eth_phy_rtl8211_int_mask_all,
	__eth_phy_rtl8211_int_en_set,
	__eth_phy_rtl8211_int_en_get,
	__eth_phy_rtl8211_int_status_get,
	__eth_phy_rtl8211_int_status_clr,
	__eth_phy_debug_info_get
};

phy_dev_t __phy_rtl_8211_dev = {
	.name  = "RTL8211",
	.oui   = PHY_OUI_RTK,
	.model = PHY_MODEL_RTL8211,
	.drv   = &rtl8211_phy_drv,
};

phy_drv_t rtl8214_phy_drv = {
	__eth_phy_rtl8214_init,
	__eth_phy_reset,
	__eth_phy_auto_neg_restart,
	__eth_phy_power_set,
	__eth_phy_power_get,
	__eth_phy_auto_neg_set,
	__eth_phy_auto_neg_get,
	__eth_phy_ability_adv_set,
	__eth_phy_ability_adv_get,
	__eth_phy_partner_ability_adv_get,
	__eth_phy_link_status_get,
	__eth_phy_speed_set,
	__eth_phy_speed_get,
	__eth_phy_duplex_set,
	__eth_phy_duplex_get,
	__eth_phy_flow_ctrl_set,
	__eth_phy_flow_ctrl_get,
	__eth_phy_mdix_set,
	__eth_phy_mdix_get,
	__eth_phy_loopback_set,
	__eth_phy_loopback_get,
	__eth_phy_rtl8214_int_mask_all,
	__eth_phy_rtl8214_int_en_set,
	__eth_phy_rtl8214_int_en_get,
	__eth_phy_rtl8214_int_status_get,
	__eth_phy_rtl8214_int_status_clr,
	__eth_phy_debug_info_get
};

phy_dev_t __phy_rtl_8214_dev ={
	.name  = "RTL8214",
	.oui   = PHY_OUI_RTK,
	.model = PHY_MODEL_RTL8214,
	.drv   = &rtl8214_phy_drv,
};

phy_drv_t phy_intl_212b_drv = {
      __eth_phy_intl212b_init,
        __eth_phy_reset,
        __eth_phy_auto_neg_restart,
        __eth_phy_power_set,
        __eth_phy_power_get,
        __eth_phy_auto_neg_set,
        __eth_phy_auto_neg_get,
        __eth_phy_ability_adv_set,
        __eth_phy_ability_adv_get,
        __eth_phy_partner_ability_adv_get,
        __eth_phy_intl212b_link_status_get,
        __eth_phy_speed_set,
        __eth_phy_speed_get,
        __eth_phy_duplex_set,
        __eth_phy_duplex_get,
        __eth_phy_flow_ctrl_set,
        __eth_phy_flow_ctrl_get,
        __eth_phy_intl212b_mdix_set,
        __eth_phy_intl212b_mdix_get,
        __eth_phy_loopback_set,
        __eth_phy_loopback_get,
        __eth_phy_intl212b_int_mask_all,
        __eth_phy_intl212b_int_en_set,
        __eth_phy_intl212b_int_en_get,
        __eth_phy_intl212b_int_status_get,
        __eth_phy_intl212b_int_status_clr,
        __eth_phy_debug_info_get
};

phy_dev_t __phy_intl_212b_dev = {
        .name  = "INTL212B",
        .oui   = PHY_OUI_INTL,
        .model = PHY_MODEL_INTL212B,
        .drv   = &phy_intl_212b_drv,
};

phy_drv_t phy_intl_gpy241_drv = {
	__eth_phy_intl241_init,
        NULL,
        NULL,
        NULL,
        NULL,
        NULL,
        NULL,
        NULL,
        NULL,
        NULL,
        __eth_phy_intl241_link_status_get,
        NULL,
        NULL,
        NULL,
        __eth_phy_intl241_duplex_get,
        NULL,
        NULL,
        NULL,
        NULL,
        NULL,
        NULL,
        NULL,
        NULL,
        NULL,
        NULL,
        NULL,
        NULL,
        NULL,
};

phy_dev_t __phy_intl_gpy241_dev = {
        .name  = "INTL241",
        .oui   = PHY_OUI_INTL,
        .model = PHY_MODEL_INTL241,
        .drv   = &phy_intl_gpy241_drv,
};

phy_drv_t phy_rtl_8226b_drv = {
	__eth_phy_rtl8226b_init,
	NULL,
	NULL,
	__eth_phy_power_set,
	__eth_phy_power_get,
	NULL,
	NULL,
	NULL,
	NULL,
	NULL,
	__eth_phy_rtl8226b_link_status_get,
	NULL,
	NULL,
	NULL,
	__eth_phy_rtl8226b_duplex_get,
	NULL,
	NULL,
	NULL,
	NULL,
	NULL,
	NULL,
	NULL,
	NULL,
	NULL,
	NULL,
	NULL,
	NULL,
	NULL,
};

phy_dev_t __phy_rtl_8226b_dev ={
        .name  = "RTL8226b",
        .oui   = PHY_OUI_RTK,
        .model = PHY_MODEL_RTL8226B,
        .drv   = &phy_rtl_8226b_drv,
};

phy_drv_t phy_rtl_8261i_drv = {
        __eth_phy_rtl8261i_init,
        __eth_phy_reset,
        __eth_phy_auto_neg_restart,
        __eth_phy_power_set,
        __eth_phy_power_get,
        __eth_phy_auto_neg_set,
        __eth_phy_auto_neg_get,
        __eth_phy_ability_adv_set,
        __eth_phy_ability_adv_get,
        __eth_phy_partner_ability_adv_get,
        __eth_phy_rtl8261i_link_status_get,
        __eth_phy_speed_set,
        __eth_phy_speed_get,
        __eth_phy_duplex_set,
        __eth_phy_rtl8261i_duplex_get,
        __eth_phy_flow_ctrl_set,
        __eth_phy_flow_ctrl_get,
        __eth_phy_rtl8211_mdix_set,
        __eth_phy_rtl8211_mdix_get,
        __eth_phy_loopback_set,
        __eth_phy_loopback_get,
        __eth_phy_rtl8211_int_mask_all,
        __eth_phy_rtl8211_int_en_set,
        __eth_phy_rtl8211_int_en_get,
        __eth_phy_rtl8211_int_status_get,
        __eth_phy_rtl8211_int_status_clr,
        __eth_phy_debug_info_get,
        NULL,
};

phy_dev_t __phy_rtl_8261i_dev ={
        .name  = "RTL8261I",
        .oui   = PHY_OUI_RTK,
        .model = PHY_MODEL_RTL8261I,
        .drv   = &phy_rtl_8261i_drv,
};
