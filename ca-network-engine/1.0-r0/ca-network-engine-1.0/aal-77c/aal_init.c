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
/*
 * aal_init.c: AAL initialization
 */
#include <generated/ca_ne_autoconf.h>
#include "ca_types.h"
#include "aal_table.h"
#include "aal_ni.h"
#include "aal_l3_if.h"
#include "aal_l3_cam.h"
#include "aal_l3_pe.h"
#include "aal_l3qm.h"
#include "aal_l3_cls.h"
#include "aal_l3fe.h"
#include "aal_hash.h"
#include "aal_l3_te_cb.h"
#include "aal_mcast.h"
#include "aal_arb.h"
#include "aal_mir.h"
#include "aal_l2_tm.h"
#include "aal_l2_tm_cb.h"
#include "aal_l2_cls.h"
#include "aal_sa_id.h"
#include "aal_ni_l2.h"
#include "aal_l3_ddos.h"
#include "aal_common.h"
#include "aal_fdb.h"
#include "aal_port.h"
#include "aal_l2_qos.h"
#include "aal_l2_vlan.h"
#include "aal_l2_classification.h"
#include "aal_pon.h"
#include "aal_epon.h"
#include "aal_gpon.h"
#include "aal_xgpon.h"
#include "aal_l2_specpkt.h"
#include "aal_phy.h"
#include "aal_pdc.h"

#include "ca-scfg/scfg.h"

static int aal_system_setup(void)
{
    int ret = CA_E_OK;

    if (SOC_HAS_L3FE()) {
        /* Setup CAM Table
         */
        if ((ret = aal_cam_init()) != AAL_E_OK) {
            ca_printf("%s:%d: Fail to initialize CAM. (ret %d)\n", __func__, __LINE__, ret);
            return ret;
        }

        /* Setup Hash Table (T2)
         *  - all used hash masks
         *  - all profiles including action group if hit, default action if miss
         */
#ifndef CONFIG_CORTINA_BOARD_FPGA
        if ((ret = aal_hash_init()) != AAL_E_OK) {
            ca_printf("%s:%d: Fail to initialize Hash Engine. (ret %d)\n", __func__, __LINE__, ret);
            return ret;
        }
#endif
    }

    return ret;
}

static int aal_driver_init(ca_device_id_t device_id, struct device *dev)
{
    int ret = 0,i;
    aal_ilpb_cfg_msk_t igr_msk;
    aal_ilpb_cfg_t igr_cfg;


    /* NI */
    if ((ret = aal_ni_init(device_id)) != AAL_E_OK) {
        ca_printf("%s:%d: Fail to initialize NI. (ret %d)\n", __func__, __LINE__, ret);
        return ret;
    }

    /* L3 Multicast */
    if ((ret = aal_mce_indx_init()) != AAL_E_OK) {
        ca_printf("%s:%d: Fail to initialize MCE INDX Table. (ret %d)\n", __func__, __LINE__, ret);
        return ret;
    }

    if ((ret = aal_arb_fib_init()) != AAL_E_OK) {
        ca_printf("%s:%d: Fail to initialize ARB FIB Table. (ret %d)\n", __func__, __LINE__, ret);
        return ret;
    }

    /* ARB */
    if ((ret = aal_arb_init(device_id)) != AAL_E_OK) {
        ca_printf("%s:%d: Fail to initialize L2 ARB. (ret %d)\n", __func__, __LINE__, ret);
        return ret;
    }

    /* L2 Mirror Engine */
    if ((ret = aal_mire_init(device_id)) != AAL_E_OK) {
        ca_printf("%s:%d: Fail to initialize L2 Mirror Engine. (ret %d)\n", __func__, __LINE__, ret);
        return ret;
    }

    /* L2 Traffic Manager */
    if ((ret = aal_l2_tm_init(device_id)) != AAL_E_OK) {
        ca_printf("%s:%d: Fail to initialize L2 TM. (ret %d)\n", __func__, __LINE__, ret);
        return ret;
    }
    if ((ret = aal_l2_tm_cb_init(device_id)) != AAL_E_OK) {
        ca_printf("%s:%d: Fail to initialize L2 TM CB. (ret %d)\n", __func__, __LINE__, ret);
        return ret;
    }

    /* L3 Traffic Engine */
    if ((ret = aal_l3_te_cb_init(device_id)) != AAL_E_OK) {
        ca_printf("%s:%d: Fail to initialize L3 TE CB. (ret %d)\n", __func__, __LINE__, ret);
        return ret;
    }

    /* L2 Classifier */
    if ((ret = aal_l2_cls_init(device_id)) != AAL_E_OK) {
        ca_printf("%s:%d: Fail to initialize L2 CLS. (ret %d)\n", __func__, __LINE__, ret);
        return ret;
    }

    /* L2 Classification */
    if ((ret = aal_l2_cf_init(device_id)) != AAL_E_OK) {
        ca_printf("%s:%d: Fail to initialize L2 CF. (ret %d)\n", __func__, __LINE__, ret);
        return ret;
    }

    /* SA ID */
    if ((ret = __aal_sa_id_tbl_init()) != AAL_E_OK) {
        ca_printf("%s:%d: Fail to initialize SA ID Table. (ret %d)\n", __func__, __LINE__, ret);
        return ret;
    }

    if (SOC_HAS_L3FE()) {
        /* L3 Forwarding Engine */
        if ((ret = aal_l3fe_init()) != AAL_E_OK) {
            ca_printf("%s:%d: Fail to initialize L3 FE. (ret %d)\n", __func__, __LINE__, ret);
            return ret;
        }

        /* L3 PP CAM */
        if ((ret = aal_l3_cam_tbls_init()) != AAL_E_OK) {
            ca_printf("%s:%d: Fail to initialize L3 PP CAM Table. (ret %d)\n", __func__, __LINE__, ret);
            return ret;
        }

        /* L3 IF */
        if ((ret = aal_fe_l3e_if_tbl_init()) != AAL_E_OK) {
            ca_printf("%s:%d: Fail to initialize L3 If Table. (ret %d)\n", __func__, __LINE__, ret);
            return ret;
        }

        /* Hash */
        if ((ret = _hash_tbls_init()) != AAL_E_OK) {
            ca_printf("%s:%d: Fail to initialize Hash Table. (ret %d)\n", __func__, __LINE__, ret);
            return ret;
        }

        /* L3 PE */
#if 0 //8277C remove
        if ((ret = aal_l3pe_sixrd_tbl_init()) != AAL_E_OK) {
            ca_printf("%s:%d: Fail to initialize L3FE PE 6RD Table. (ret %d)\n", __func__, __LINE__, ret);
            return ret;
        }

        if ((ret = aal_l3pe_dsl_tbl_init()) != AAL_E_OK) {
            ca_printf("%s:%d: Fail to initialize L3FE PE DS-Lite Table. (ret %d)\n", __func__, __LINE__, ret);
            return ret;
        }
		
#endif
		/* L3 PE */
        if ((ret = aal_l3pe_dual_content_tbl_init()) != AAL_E_OK) {
            ca_printf("%s:%d: Fail to initialize L3FE PE DUAL CONTENT Table. (ret %d)\n", __func__, __LINE__, ret);
            return ret;
        }
		if ((ret = aal_l3pe_dual_control_tbl_init()) != AAL_E_OK) {
            ca_printf("%s:%d: Fail to initialize L3FE PE DUAL CONTROL Table. (ret %d)\n", __func__, __LINE__, ret);
            return ret;
        }
		if ((ret = aal_l3pe_dual_fmr_tbl_init()) != AAL_E_OK) {
            ca_printf("%s:%d: Fail to initialize L3FE PE DUAL FMR Table. (ret %d)\n", __func__, __LINE__, ret);
            return ret;
        }else{
			l3pe_dual_FMR_tbl_entry_t dual_FMR_entry;
			//flush fmr table to all ones by deleting it after add
			for(i=0;i<L3PE_DUAL_FMR_TBL_ENTRY_MAX;i++){
				aal_pe_dual_fmr_entry_add(i, &dual_FMR_entry);
				aal_pe_dual_fmr_entry_del(i);
			}
        }
		
        /* L3 Classifier */
        if ((ret = aal_l3_cls_tbl_init()) != AAL_E_OK) {
            ca_printf("%s:%d: Fail to initialize L3 CLS Table. (ret %d)\n", __func__, __LINE__, ret);
            return ret;
        }

        /*L3 dos*/
        if ((ret = aal_dos_init(device_id)) != AAL_E_OK) {
            ca_printf("%s:%d: Fail to initialize L3 DOS conf. (ret %d)\n", __func__, __LINE__, ret);
            return ret;
        }
    }

    /* fdb */
    if ((ret = aal_fdb_init(device_id)) != AAL_E_OK) {
        ca_printf("%s:%d: Fail to initialize FDB. (ret %d)\n", __func__, __LINE__, ret);
        return ret;
    }

    /* port */
    if ((ret = aal_port_init(device_id, dev)) != AAL_E_OK) {
        ca_printf("%s:%d: Fail to initialize PORT. (ret %d)\n", __func__, __LINE__, ret);
        return ret;
    }

    /* qos */
    if ((ret = aal_l2_qos_init(device_id)) != AAL_E_OK) {
        ca_printf("%s:%d: Fail to initialize QOS. (ret %d)\n", __func__, __LINE__, ret);
        return ret;
    }

    /* vlan */
    if ((ret = aal_l2_vlan_init(device_id)) != AAL_E_OK) {
        ca_printf("%s:%d: Fail to initialize VLAN. (ret %d)\n", __func__, __LINE__, ret);
        return ret;
    }
#ifdef CONFIG_CORTINA_BOARD_FPGA
    { // Initial FPGA setting
        aal_l2_vlan_default_cfg_t l2_vlan_default_cfg;
        aal_arb_mc_fib_mask_t arb_mc_fib_mask;
        aal_arb_mc_fib_t arb_mc_fib;
        int i;
        L2FE_PP_ILPB_DATA4_t data4;
        L2FE_PP_ILPB_DATA3_t data3;
        L2FE_PP_ILPB_DATA2_t data2;
        L2FE_PP_ILPB_DATA1_t data1;
        L2FE_PP_ILPB_DATA0_t data0;

        aal_port_enable_set(device_id,0,TRUE);
        aal_port_enable_set(device_id,1,TRUE);
        aal_port_enable_set(device_id,2,TRUE);
        aal_port_enable_set(device_id,3,TRUE);

        aal_l2_vlan_default_cfg_get(device_id,&l2_vlan_default_cfg);

        aal_ni_mc_lkup_set(device_id,l2_vlan_default_cfg.rx_unknown_vlan_grp_id,0xf);

        for(i=0;i<4;i++)
        {
            memset(&arb_mc_fib_mask,0,sizeof(aal_arb_mc_fib_mask_t));
            memset(&arb_mc_fib,0,sizeof(aal_arb_mc_fib_t));
            
            arb_mc_fib_mask.s.ldpid =1;
            arb_mc_fib.ldpid = i;
            aal_arb_mc_fib_set(device_id,i,arb_mc_fib_mask,&arb_mc_fib);
        }
    }
#endif

    /*System Initial*/
    for(i = AAL_LPORT_ETH_NI0; i <= AAL_LPORT_ETH_NI7; i++){
        //uuc: port0~3 => pkt1~4, port7 => pkt5, other port => 11
        //bc: port0~3 => pkt6~9, port7 => pkt10, other port => 12
        memset(&igr_msk, 0, sizeof(aal_ilpb_cfg_msk_t));
        memset(&igr_cfg, 0, sizeof(aal_ilpb_cfg_t));

        igr_msk.s.ilpb_unkwn_pol_mode = 1;
        igr_cfg.ilpb_unkwn_pol_mode = 1;
        igr_msk.s.unkwn_pol_idx = 1;

        if(i < AAL_LPORT_ETH_NI4 || i == AAL_LPORT_ETH_NI7)  {
            if(i == AAL_LPORT_ETH_NI7)
                igr_cfg.unkwn_pol_idx = 5;
            else
                igr_cfg.unkwn_pol_idx = i+1;

            aal_arb_non_known_pol_map_set(device_id, igr_cfg.unkwn_pol_idx, AAL_ARB_PKT_FWD_TYPE_UUC, igr_cfg.unkwn_pol_idx);
            aal_arb_non_known_pol_map_set(device_id, igr_cfg.unkwn_pol_idx, AAL_ARB_PKT_FWD_TYPE_BC, igr_cfg.unkwn_pol_idx+5);
        }
        else
        {
            igr_cfg.unkwn_pol_idx = 6;
            aal_arb_non_known_pol_map_set(device_id, igr_cfg.unkwn_pol_idx, AAL_ARB_PKT_FWD_TYPE_UUC, 11);
            aal_arb_non_known_pol_map_set(device_id, igr_cfg.unkwn_pol_idx, AAL_ARB_PKT_FWD_TYPE_BC, 12);
        }
        aal_port_ilpb_cfg_set(device_id, i, igr_msk, &igr_cfg);
    }

    return AAL_E_OK;
}

static void aal_driver_exit(void)
{
    if (SOC_HAS_L3FE()) {
        /* NI */
        aal_l3_cam_tbls_exit();

        /* L3 IF */
        aal_fe_l3e_if_tbl_exit();

        /* Hash */
        _hash_tbls_exit();

        /* L3FE PE */
#if 0 // 8277C remove
        aal_l3pe_sixrd_tbl_exit();
        aal_l3pe_dsl_tbl_exit();
#endif
    }

    /* L2/3 Multicast */
    aal_mce_indx_exit();
    aal_arb_fib_exit();

    __aal_sa_id_tbl_exit();

}

ca_status_t aal_init(ca_device_id_t device_id, struct device *dev)
{
    int ret;

    /* Initialize all AAL configuration and tables */
    ret = aal_driver_init(device_id, dev);
    if (ret != AAL_E_OK)
        goto end_aal_init;

    /* Setup system configuration through AAL functions; this must be behind AAL table initialization. */
    ret = aal_system_setup();
    if (ret != AAL_E_OK)
        goto end_aal_init;


end_aal_init:
    switch (ret) {
    case AAL_E_OK:
        return CA_E_OK;
    case AAL_E_TBLFULL:
        return CA_E_FULL;
    case AAL_E_ENTRY_USED:
        return CA_E_UNAVAIL;
    case AAL_E_OPNOTSUPP:
        return CA_E_NOT_SUPPORT;
    case AAL_E_NOMEM:
        return CA_E_MEMORY;
    case AAL_E_EXIST:
        return CA_E_EXISTS;
    default:
        return CA_E_INIT;
    }
}

void aal_exit(void)
{
    /* Uninitialize all AAL tables */
    aal_driver_exit();
}

#if defined(CONFIG_CORTINA_BOARD_FPGA)
ca_int32_t aal_init_debug = 0;
extern ca_uint32_t aal_pon_mac_mode;
extern ca_uint32_t aal_init_pon;
ca_status_t ca_pon_init(ca_device_id_t device_id);

ca_status_t aal_init_debug_set(
    CA_IN ca_device_id_t device_id,
    CA_IN ca_uint32_t value1,
    CA_IN ca_uint32_t value2)
{
    aal_init_debug = value2;
    NI_HV_GLB_NIRX_MISC_CFG_t nirx_misc;
    NI_HV_GLB_INTERNAL_PORT_ID_CFG_t niint_port;
    aal_l2_specpkt_ctrl_t ctrl;
    aal_l2_specpkt_ctrl_mask_t ctrl_mask;
    aal_l2_specpkt_detect_t detect;
    aal_l2_specpkt_detect_mask_t detect_mask;
    aal_pdc_pdc_map_mem_data_mask_t pdc_mask;
    aal_pdc_pdc_map_mem_data_t pdc_cfg;
    aal_l2_vlan_default_cfg_t l2_vlan_default_cfg;
    aal_arb_mc_fib_mask_t arb_mc_fib_mask;
    aal_arb_mc_fib_t arb_mc_fib;
    ca_uint8_t sw_idx = 0;
    int i;

    switch (value1){
        case 1:
            ca_printf("pon debug %d\r\n", aal_init_debug);
            break;
        case 2:
            if(aal_init_pon == 0)
            {
                AAL_GLB_REG_WRITE(0x30e, GLOBAL_PON_CNTL);
                AAL_GLB_REG_WRITE(0x0, GLOBAL_PON_CNTL);
                AAL_GLB_REG_WRITE(0x30e, GLOBAL_PON_CNTL);
                ca_mdelay(100);
            }
            nirx_misc.wrd = CA_NI_REG_READ(NI_HV_GLB_NIRX_MISC_CFG);
            nirx_misc.bf.use_p0_as_wan_port_en = 1;
            nirx_misc.bf.p0_as_wan_encap_decap_en = 1;
            CA_NI_REG_WRITE(nirx_misc.wrd, NI_HV_GLB_NIRX_MISC_CFG);

            niint_port.wrd = CA_NI_REG_READ(NI_HV_GLB_INTERNAL_PORT_ID_CFG);
            niint_port.bf.wan_rxsel = 2;
            CA_NI_REG_WRITE(niint_port.wrd, NI_HV_GLB_INTERNAL_PORT_ID_CFG);

            ctrl_mask.s.ldpid = 1;
            ctrl_mask.s.pkt_no_drop = 1;
            ctrl_mask.s.spcl_fwd = 1;
            ctrl_mask.s.cos = 7;
            ctrl_mask.s.learn_dis = 1;

            ctrl.ldpid = 0x10;
            ctrl.pkt_no_drop = 1;
            ctrl.spcl_fwd = 1;
            ctrl.cos = 7;
            ctrl.learn_dis =1;

            aal_l2_specpkt_ctrl_set(0, 0, AAL_L2_SPECPKT_TYPE_UDF_0, ctrl_mask, &ctrl);

            detect_mask.s.udf0_detect_enable = 1;
            detect_mask.s.udf0_ethtype_enable = 1;
            detect_mask.s.udf0_ethtype = 1;
            detect_mask.s.udf0_mac_mask = 1;
            detect_mask.s.udf0_mac = 1;

            detect.udf0_mac[0] = 0x00;
            detect.udf0_mac[1] = 0x13;
            detect.udf0_mac[2] = 0x25;
            detect.udf0_mac[3] = 0x00;
            detect.udf0_mac[4] = 0x00;
            detect.udf0_mac[5] = 0x00;
            detect.udf0_mac_mask[0] = 0xFF;
            detect.udf0_mac_mask[1] = 0xFF;
            detect.udf0_mac_mask[2] = 0xFF;
            detect.udf0_mac_mask[3] = 0xFF;
            detect.udf0_mac_mask[4] = 0xFF;
            detect.udf0_mac_mask[5] = 0x00;
            detect.udf0_ethtype = 0xfff1;
            detect.udf0_ethtype_enable = 1;
            detect.udf0_detect_enable = 1;

            aal_l2_specpkt_detect_set(0, detect_mask, &detect);

            aal_arb_pdpid_map_set(device_id,0,0,0,0xf);
            aal_arb_pdpid_map_set(device_id,0,0,7,0xf);
            aal_arb_pdpid_map_set(device_id,0,0,0xf,7);
            
            aal_eth_phy_auto_neg_set(device_id,1,0);
            aal_eth_phy_auto_neg_set(device_id,1,1);

            for(i=0x20;i<0x3f;i++)
            {
                aal_arb_pdpid_map_set(device_id,0,0,i,8);
            }
        
            break;
        case 3:
            aal_pon_mac_mode = value2;
            ca_pon_init(device_id);
            break;
        case 4:
            if(CA_PON_MODE_IS_EPON_FAMILY(aal_pon_mac_mode)){
                aal_epon_init(device_id,0,value2);
            }
            else if (CA_PON_MODE_IS_GPON_FAMILY(aal_pon_mac_mode)){
                if(aal_pon_mac_mode != ONU_PON_MAC_GPON){
                    aal_xgpon_init(device_id,value2); 
                }else{
                    aal_gpon_init(device_id);
                }
            }
            break;
        case 5:
            if(CA_PON_MODE_IS_EPON_FAMILY(aal_pon_mac_mode)){

                aal_mpcp_reg_sw_index_offset_get(device_id,&sw_idx);

                pdc_mask.wrd = 0;
                pdc_mask.bf.lspid = 1;
                pdc_cfg.lspid = 0x20 | sw_idx;
                aal_pdc_map_mem_set(device_id, 0, pdc_mask, &pdc_cfg);
                aal_pdc_map_mem_set(device_id, 63, pdc_mask, &pdc_cfg);

                aal_l2_vlan_default_cfg_get(device_id,&l2_vlan_default_cfg);
                aal_ni_mc_lkup_set(device_id,l2_vlan_default_cfg.rx_unknown_vlan_grp_id,0xd);

                memset(&arb_mc_fib_mask,0,sizeof(aal_arb_mc_fib_mask_t));
                memset(&arb_mc_fib,0,sizeof(aal_arb_mc_fib_t));
                arb_mc_fib_mask.s.ldpid =1;
                arb_mc_fib.ldpid = 0x20 | sw_idx;
                aal_arb_mc_fib_set(device_id,0,arb_mc_fib_mask,&arb_mc_fib);
            }
            else if(CA_PON_MODE_IS_GPON_FAMILY(aal_pon_mac_mode))
            {
                aal_l2_vlan_default_cfg_get(device_id,&l2_vlan_default_cfg);
                aal_ni_mc_lkup_set(device_id,l2_vlan_default_cfg.rx_unknown_vlan_grp_id,0xc);
            }
            break;
        default:
            break;
    }

    return CA_E_OK;
}

ca_status_t aal_init_debug_get(
    CA_IN ca_device_id_t device_id,
    CA_IN ca_uint32_t  value1,
    CA_OUT ca_uint32_t *value2)
{
    if (value2) *value2 = aal_init_debug;

    ca_printf("debug 0 1 x: set debug flag\r\n");
    ca_printf("debug 0 2 x: init setting of FPGA NE for accessing Titan\r\n");
    ca_printf("debug 0 3 <pon_mode>: calling ca_pon_init\r\n");
    ca_printf("debug 0 4 x: calling aal_epon_init or aal_xgpon_init\r\n");
    ca_printf("debug 0 5 x: init setting of FPGA NE for accessing Titan after ponmac init\r\n");

    ca_printf("ONU_PON_MAC_EPON_1G   = 0\n");
    ca_printf("ONU_PON_MAC_EPON_D10G = 1\n");
    ca_printf("ONU_PON_MAC_EPON_BI10G= 2\n");
    ca_printf("ONU_PON_MAC_GPON      = 3\n");
    ca_printf("ONU_PON_MAC_XGPON1    = 4\n");
    ca_printf("ONU_PON_MAC_XGSPON    = 5\n");
    ca_printf("ONU_PON_MAC_NGPON2    = 6\n");

    return CA_E_OK;
}

EXPORT_SYMBOL(aal_init_debug_set);
EXPORT_SYMBOL(aal_init_debug_get);

#endif
