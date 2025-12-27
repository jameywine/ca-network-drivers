#include <soc/cortina/registers.h>
#include "aal_common.h"
#include "osal_common.h"
#include "aal_port.h"
#include "aal_ptp.h"
#include "aal_pon.h"
#include "aal_gpon.h"
#include "aal_l2_specpkt.h"
#include "aal_ni_l2.h"

#include "ni-drv-77c/ca_ni.h"
#include "ca_ext.h"

#include "ca-scfg/scfg.h"

ca_int32_t aal_ptp_debug = 0;

ca_status_t aal_ptp_init(CA_IN ca_device_id_t device_id)
{
    GLOBAL_PON_CNTL_t gbl_pon_cntl;
    PTP_PPS_CFG_0_t ptp_pps_cfg_0;

    gbl_pon_cntl.wrd = AAL_GLB_REG_READ(GLOBAL_PON_CNTL);
    gbl_pon_cntl.bf.ptp_rst_n = 1;
    AAL_GLB_REG_WRITE(gbl_pon_cntl.wrd, GLOBAL_PON_CNTL);

    aal_ptp_timer_enable_set(device_id,1);

    return CA_E_OK; 
}

ca_status_t aal_ptp_timer_enable_set(
    CA_IN   ca_device_id_t  device_id,
    CA_IN   ca_uint32_t enable)
{
    PTP_PPS_CFG_0_t ptp_pps_cfg_0;

    ptp_pps_cfg_0.wrd = CA_NE_PTP_REG_READ(PTP_PPS_CFG_0);
    ptp_pps_cfg_0.bf.ptp_en = enable;
    CA_NE_PTP_REG_WRITE(ptp_pps_cfg_0.wrd, PTP_PPS_CFG_0);

    return CA_E_OK;
}

ca_status_t aal_ptp_timer_enable_get(
    CA_IN   ca_device_id_t  device_id,
    CA_OUT  ca_uint32_t *enable)
{
    PTP_PPS_CFG_0_t ptp_pps_cfg_0;

    ptp_pps_cfg_0.wrd = CA_NE_PTP_REG_READ(PTP_PPS_CFG_0);
    *enable = ptp_pps_cfg_0.bf.ptp_en ;

    return CA_E_OK;
}

ca_status_t aal_ptp_load_timer_get(
    CA_IN   ca_device_id_t  device_id,
    CA_OUT   ca_uint64_t *sec,
    CA_OUT   ca_uint32_t *nsec)
{
    PTP_TIMER_CFG_1_t ptp_timer_cfg_1;
    PTP_TIMER_SEC_LOADL_t ptp_timer_sec_loadl;
    PTP_TIMER_SEC_LOADH_t ptp_timer_sec_loadh;

    /*load time*/
    ptp_timer_sec_loadl.wrd = CA_NE_PTP_REG_READ(PTP_TIMER_SEC_LOADL);
    ptp_timer_sec_loadh.wrd = CA_NE_PTP_REG_READ(PTP_TIMER_SEC_LOADH);
    ptp_timer_cfg_1.wrd = CA_NE_PTP_REG_READ(PTP_TIMER_CFG_1);

    *sec = (ptp_timer_sec_loadl.bf.sec_loadl & 0xffffffff) + ((ptp_timer_sec_loadh.bf.sec_loadh &0xffff)<<32);
    *nsec = ptp_timer_cfg_1.bf.ptp_tmr_load_val;

    return CA_E_OK;
}

ca_status_t aal_ptp_load_timer_set(
    CA_IN   ca_device_id_t  device_id,
    CA_IN   ca_uint64_t sec,
    CA_IN   ca_uint32_t nsec)
{
    PTP_TIMER_CFG_1_t ptp_timer_cfg_1;
    PTP_TIMER_SEC_LOADL_t ptp_timer_sec_loadl;
    PTP_TIMER_SEC_LOADH_t ptp_timer_sec_loadh;

    /*load time*/
    ptp_timer_sec_loadl.bf.sec_loadl = sec & 0xffffffff;
    CA_NE_PTP_REG_WRITE(ptp_timer_sec_loadl.wrd,PTP_TIMER_SEC_LOADL);

    ptp_timer_sec_loadh.bf.sec_loadh = (sec>>32) & 0xffff;
    CA_NE_PTP_REG_WRITE(ptp_timer_sec_loadh.wrd,PTP_TIMER_SEC_LOADH);

    ptp_timer_cfg_1.bf.ptp_tmr_load_val = nsec;
    CA_NE_PTP_REG_WRITE(ptp_timer_cfg_1.wrd,PTP_TIMER_CFG_1);

    return CA_E_OK;
}

ca_status_t aal_ptp_match_load_get(
    CA_IN   ca_device_id_t  device_id,
    CA_OUT  aal_ptp_match_load_t *load)
{
    PTP_TIMER_CFG_2_t ptp_timer_cfg_2;
    PTP_TIMER_CFG_3_t ptp_timer_cfg_3;

    ptp_timer_cfg_2.wrd = CA_NE_PTP_REG_READ(PTP_TIMER_CFG_2);
    load->ptp_match_time = ptp_timer_cfg_2.bf.ptp_tmr_match_val;

    ptp_timer_cfg_3.wrd = CA_NE_PTP_REG_READ(PTP_TIMER_CFG_3);

    load->ptp_load = ptp_timer_cfg_3.bf.ptp_tmr_match_load;
    load->pon_load = ptp_timer_cfg_3.bf.pon_tmr_match_load;

    return CA_E_OK;
}

ca_status_t aal_ptp_match_load_set(
    CA_IN   ca_device_id_t  device_id,
    CA_IN   aal_ptp_match_load_mask_t mask,
    CA_IN   aal_ptp_match_load_t load)
{
    PTP_TIMER_CFG_2_t ptp_timer_cfg_2;
    PTP_TIMER_CFG_3_t ptp_timer_cfg_3;

    ptp_timer_cfg_2.wrd = CA_NE_PTP_REG_READ(PTP_TIMER_CFG_2);

    if(mask.s.ptp_match_time)
    {
        ptp_timer_cfg_2.bf.ptp_tmr_match_val = load.ptp_match_time;
    }

    CA_NE_PTP_REG_WRITE(ptp_timer_cfg_2.wrd, PTP_TIMER_CFG_2);

    ptp_timer_cfg_3.wrd = CA_NE_PTP_REG_READ(PTP_TIMER_CFG_3);

    if(mask.s.ptp_load)
    {
        ptp_timer_cfg_3.bf.ptp_tmr_match_load = load.ptp_load;
    }

    if(mask.s.pon_load)
    {
        ptp_timer_cfg_3.bf.pon_tmr_match_load = load.pon_load;
    }

    CA_NE_PTP_REG_WRITE(ptp_timer_cfg_3.wrd, PTP_TIMER_CFG_3);

    return CA_E_OK;
}

ca_status_t aal_ptp_timer_get(
    CA_IN   ca_device_id_t  device_id,
    CA_OUT  ca_uint64_t *sec,
    CA_OUT  ca_uint32_t *nsec)
{
    PTP_TIMER_t ptp_timer;
    PTP_TIMER_SECL_t ptp_timer_sec_l;
    PTP_TIMER_SECH_t ptp_timer_sec_h;

    ptp_timer.wrd = CA_NE_PTP_REG_READ(PTP_TIMER);

    ptp_timer_sec_l.wrd = CA_NE_PTP_REG_READ(PTP_TIMER_SECL);
    
    ptp_timer_sec_h.wrd = CA_NE_PTP_REG_READ(PTP_TIMER_SECH);

    if (sec == NULL || nsec == NULL) return CA_E_PARAM;

    *sec = ((((uint64_t)ptp_timer_sec_h.bf.ptp_hw_ts_sech)<<32) + (uint64_t)ptp_timer_sec_l.bf.ptp_hw_ts_secl);
    *nsec = ptp_timer.bf.ptp_hw_ts;

    return CA_E_OK;
}

/* PTP clock period is similar to PTP clock frequency */
ca_status_t aal_ptp_clock_period_set(
    CA_IN   ca_device_id_t  device_id,
    CA_IN   ca_uint32_t clock_period)
{
    CA_NE_PTP_REG_WRITE(clock_period, PTP_TIMER_CFG_0);
    return CA_E_OK;
}

ca_status_t aal_ptp_clock_period_get(
    CA_IN   ca_device_id_t  device_id,
    CA_OUT  ca_uint32_t *clock_period)
{
    if (clock_period == NULL) return CA_E_PARAM;

    *clock_period = CA_NE_PTP_REG_READ(PTP_TIMER_CFG_0);
    return CA_E_OK;
}

int nic_register_rxhook(int portmask,int priority,p2rfunc_t rx);
int nic_unregister_rxhook(int portmask,int priority,p2rfunc_t rx);

int aal_ptp_pkt_rx(struct napi_struct *napi,struct net_device *dev, struct sk_buff *skb, nic_hook_private_t *nh_priv)
{
    if(nh_priv->hdr_a->bits.hdr_type == 3)
    {
        ca_uint64_t t1,ts;
        ca_uint32_t nt1,nts;

        aal_ptp_timer_get(0,&t1,&nt1);
        aal_ptp_rx_timer_get(0,nh_priv->hdr_a->bits.lspid,&ts,&nts);

        ca_printf("PTP lspid = %d, ldpid = %d ptp_info = %d (0x%08x)\n"
            ,nh_priv->hdr_a->bits.lspid,nh_priv->hdr_a->bits.ldpid
            ,nh_priv->hdr_a->bits.bits_32_63.ptp_info.ptp_info
            ,nh_priv->hdr_a->bits.bits_32_63.ptp_info.ptp_info);
        ca_printf("NE latch time = %lld.%09d (sec=0x%llx nsec=0x%08x)\n",ts,nts,ts,nts);
        ca_printf("CPU receive time = %lld.%09d (sec=0x%llx nsec=0x%08x)\n",t1,nt1,t1,nt1);
    }

    return RE8670_RX_STOP_SKBNOFREE;
}

ca_status_t aal_ptp_two_step_timer_get(
    CA_IN   ca_device_id_t  device_id,
    CA_IN   ca_uint32_t ldpid,
    CA_OUT  ca_uint64_t *sec,
    CA_OUT  ca_uint32_t *nsec)
{
    NI_HV_GLB_P0_PTP_TX_TIMESTAMP_t timer;
    NI_HV_GLB_P0_PTP_TX_TIMESTAMP_SEC0_t timer_sec_l;
    NI_HV_GLB_P0_PTP_TX_TIMESTAMP_SEC1_t timer_sec_h;

    timer.wrd = CA_NI_REG_READ(NI_HV_GLB_P0_PTP_TX_TIMESTAMP + ldpid*12);

    timer_sec_l.wrd = CA_NI_REG_READ(NI_HV_GLB_P0_PTP_TX_TIMESTAMP_SEC0  + ldpid*12);
    timer_sec_h.wrd = CA_NI_REG_READ(NI_HV_GLB_P0_PTP_TX_TIMESTAMP_SEC1  + ldpid*12);


    if (sec == NULL || nsec == NULL) return CA_E_PARAM;

    *sec = (uint64_t) ((timer_sec_h.bf.tx_ts_sec1<<32) + timer_sec_l.bf.tx_ts_sec0);
    *nsec = timer.bf.tx_ts;

    return CA_E_OK;
}

ca_status_t aal_ptp_rx_timer_get(
    CA_IN   ca_device_id_t  device_id,
    CA_IN   ca_uint32_t lspid,
    CA_OUT  ca_uint64_t *sec,
    CA_OUT  ca_uint32_t *nsec)
{
    PTP_LATCH_TIMER_P0_t timer;
    PTP_LATCH_TIMER_SECL_P0_t timer_sec_l;
    PTP_LATCH_TIMER_SECH_P0_t timer_sec_h;

    timer.wrd = CA_NI_REG_READ(PTP_LATCH_TIMER_P0 + lspid*12);

    timer_sec_l.wrd = CA_NI_REG_READ(PTP_LATCH_TIMER_SECL_P0  + lspid*12);
    timer_sec_h.wrd = CA_NI_REG_READ(PTP_LATCH_TIMER_SECH_P0  + lspid*12);


    if (sec == NULL || nsec == NULL) return CA_E_PARAM;

    *sec = (uint64_t) ((timer_sec_h.bf.port_hw_ts_sech<<32) + timer_sec_l.bf.port_hw_ts_secl);
    *nsec = timer.bf.port_hw_ts;

    return CA_E_OK;
}

ca_status_t aal_ptp_pps_set(
    CA_IN   ca_device_id_t      device_id,
    CA_IN   aal_ptp_pps_mask_t  mask,
    CA_IN   aal_ptp_pps_t   config)
{
    PTP_PPS_CFG_0_t ptp_pps_cfg_0;
    PTP_PPS_CFG_1_t ptp_pps_cfg_1;

    ptp_pps_cfg_0.wrd = CA_NE_PTP_REG_READ(PTP_PPS_CFG_0);
    ptp_pps_cfg_1.wrd = CA_NE_PTP_REG_READ(PTP_PPS_CFG_1);

    if (mask.s.pps_out_en) {
         ptp_pps_cfg_0.bf.pps_out_en = config.pps_out_en;
    }

    if (mask.s.pps_width) {
        ptp_pps_cfg_0.bf.pps_width = config.pps_width;
    }

    if (mask.s.s_pps) {
        ptp_pps_cfg_1.bf.s_pps = config.s_pps;
    }

    CA_NE_REG_WRITE(ptp_pps_cfg_0.wrd, PTP_PPS_CFG_0);
    CA_NE_REG_WRITE(ptp_pps_cfg_1.wrd, PTP_PPS_CFG_1);

    return CA_E_OK;
}

ca_status_t aal_ptp_pps_get(
    CA_IN   ca_device_id_t      device_id,
    CA_OUT  aal_ptp_pps_t   *config)
{
    PTP_PPS_CFG_0_t ptp_pps_cfg_0;
    PTP_PPS_CFG_1_t ptp_pps_cfg_1;

    ptp_pps_cfg_0.wrd = CA_NE_PTP_REG_READ(PTP_PPS_CFG_0);
    ptp_pps_cfg_1.wrd = CA_NE_PTP_REG_READ(PTP_PPS_CFG_1);

    config->pps_out_en = ptp_pps_cfg_0.bf.pps_out_en;
    config->pps_width = ptp_pps_cfg_0.bf.pps_width;
    config->s_pps = ptp_pps_cfg_1.bf.s_pps;

    return CA_E_OK;
}

ca_status_t aal_ptp_tod_set(
    CA_IN   ca_device_id_t      device_id,
    CA_IN   aal_ptp_tod_mask_t  mask,
    CA_IN   aal_ptp_tod_t   config)
{
    PER_TOD_CFG_t per_tod_cfg;
    PTP_TOD_CFG_t ptp_tod_cfg;

    per_tod_cfg.wrd = AAL_PERI_REG_READ(PER_TOD_CFG);
    ptp_tod_cfg.wrd = CA_NE_PTP_REG_READ(PTP_TOD_CFG);

    if(mask.s.tod_en)
    {
        per_tod_cfg.bf.tod_en = config.tod_en;
    }

    if(mask.s.tod_uart)
    {
        per_tod_cfg.bf.tod_uart = config.tod_uart;
    }

    if(mask.s.tod_counter)
    {
        per_tod_cfg.bf.tod_counter = config.tod_counter;
    }

    if(mask.s.s_tod)
    {
        ptp_tod_cfg.bf.s_tod = config.s_tod;
    }

    AAL_PERI_REG_WRITE(per_tod_cfg.wrd, PER_TOD_CFG);
    CA_NE_REG_WRITE(ptp_tod_cfg.wrd, PTP_TOD_CFG);

    return CA_E_OK;
}

ca_status_t aal_ptp_tod_get(
    CA_IN   ca_device_id_t      device_id,
    CA_OUT  aal_ptp_tod_t   *config)
{
    PER_TOD_CFG_t per_tod_cfg;
    PTP_TOD_CFG_t ptp_tod_cfg;

    per_tod_cfg.wrd = AAL_PERI_REG_READ(PER_TOD_CFG);
    config->tod_en = per_tod_cfg.bf.tod_en;
    config->tod_uart = per_tod_cfg.bf.tod_uart;
    config->tod_counter = per_tod_cfg.bf.tod_counter;

    ptp_tod_cfg.wrd = CA_NE_PTP_REG_READ(PTP_TOD_CFG);
    config->s_tod = ptp_tod_cfg.bf.s_tod;

    return CA_E_OK;
}

ca_status_t aal_ptp_tod_mem_set(
    CA_IN   ca_device_id_t      device_id,
    CA_IN   ca_uint8_t idx,
    CA_IN   ca_uint8_t val)
{
    uint32_t reg,data,tmp,msk;
    uint8_t sft;

    if(idx>63)
    {
        return CA_E_PARAM;
    }

    reg = PER_TOD_MEM + (idx/4)*4;
    sft = (idx%4)*8;

    data = AAL_PERI_REG_READ(reg);

    msk = (0xff << sft);
    tmp = (val << sft);

    data &= ~msk;
    data |= tmp;

    AAL_PERI_REG_WRITE(data,reg);

    return CA_E_OK;
}

ca_status_t aal_ptp_tod_mem_get(
    CA_IN   ca_device_id_t      device_id,
    CA_IN   ca_uint8_t idx,
    CA_OUT  ca_uint8_t *val)
{
    uint32_t reg,data;
    uint8_t sft;

    if(idx>63)
    {
        return CA_E_PARAM;
    }

    reg = PER_TOD_MEM + (idx/4)*4;

    data = AAL_PERI_REG_READ(reg);

    sft = (idx%4)*8;

    *val = (data >> sft)&0xff;

    return CA_E_OK;
}

ca_status_t aal_ptp_debug_set(
    CA_IN ca_device_id_t device_id,
    CA_IN ca_uint32_t value1,
    CA_IN ca_uint64_t value2,
    CA_IN ca_uint32_t value3
)
{
    ca_printf("\r\nvalue1 1: Set value3 to aal_ptp_debug\r\n ");

    switch (value1){
        case 1:
            aal_ptp_debug = value3;
            ca_printf("ptp debug %d\r\n", aal_ptp_debug);
            break;
        case 2:
            aal_ptp_init(0);
            break;
        case 3:
            {
                PTP_INTERRUPT_t ptp_interrupt;
                ca_uint64_t t1=0,t2=0;
                ca_uint32_t nt1=0,nt2=0;
                int i=0,cnt=0;
                
                ca_printf("Check %d second interrupt cnt\n",value2);

                ptp_interrupt.wrd = 0;
                ptp_interrupt.bf.timer_rollover_intI = 1;
                CA_NE_PTP_REG_WRITE(ptp_interrupt.wrd,PTP_INTERRUPT);

                aal_ptp_timer_get(0,&t1,&nt1);

                for(i=0;i<value2*10;i++)
                {
                    ca_mdelay(100);
                    ptp_interrupt.wrd = CA_NE_PTP_REG_READ(PTP_INTERRUPT);
                    if(ptp_interrupt.bf.timer_rollover_intI == 1)
                    {
                        ptp_interrupt.wrd = 0;
                        ptp_interrupt.bf.timer_rollover_intI = 1;
                        CA_NE_PTP_REG_WRITE(ptp_interrupt.wrd,PTP_INTERRUPT);
                        cnt++;
                    }
                }
                aal_ptp_timer_get(0,&t2,&nt2);

                ca_printf("t1 = %lld.%09d\n",t1,nt1);
                ca_printf("t2 = %lld.%09d\n",t2,nt2);
                if(nt2 >= nt1)
                    ca_printf("t2 - t1 = %lld.%09d\n",t2-t1,nt2-nt1);
                else
                    ca_printf("t2 - t1 = %lld.%09d\n",t2-t1-1,(1000000000-nt1)+nt2);
                ca_printf("interrupt cnt = %d\n",cnt);

            }
            break;
        case 4:
            {
                ca_printf("Set period = 0x80000000\n",value2);

                aal_ptp_clock_period_set(0,0x80000000);

                aal_ptp_debug_set(0,3,value2,value3);

                ca_printf("Set period = 0x40000000\n",value2);

                aal_ptp_clock_period_set(0,0x40000000);

                aal_ptp_debug_set(0,3,value2,value3);

                ca_printf("Set period = 0xffffffff\n",value2);

                aal_ptp_clock_period_set(0,0xffffffff);

                aal_ptp_debug_set(0,3,value2,value3);
                
            }
            break;
        case 5:
            {
                ca_uint64_t t1=0,t2=0;
                ca_uint32_t nt1=0,nt2=0;
                int i;
                PTP_TIMER_CFG_3_t ptp_timer_cfg_3;
                aal_ptp_match_load_mask_t mask;
                aal_ptp_match_load_t load;

                ptp_timer_cfg_3.wrd=0;

                aal_ptp_load_timer_set(0,value2,value3);
                
                aal_ptp_timer_get(0,&t1,&nt1);

                mask.u32 = 0;
                mask.s.ptp_load = 1;
                mask.s.ptp_match_time = 1;

                memset(&load,0,sizeof(aal_ptp_match_load_t));
                load.ptp_load = 1;
                load.ptp_match_time = 0;
                aal_ptp_match_load_set(0,mask,load);

                t2 = 0;
                nt2 = 0;

                /*wait 10sec*/
                for(i=0;i<10*10;i++)
                {
                    ca_mdelay(100);
                    ptp_timer_cfg_3.wrd = CA_NE_PTP_REG_READ(PTP_TIMER_CFG_3);
                    if(ptp_timer_cfg_3.bf.ptp_tmr_match_load == 0)
                    {
                        aal_ptp_timer_get(0,&t2,&nt2);;
                        break;
                    }
                }

                ca_printf("before t1 = %lld.%09d\n",t1,nt1);
                ca_printf("set timer %lld.%09d\n",value2,value3);
                ca_printf("after t2 = %lld.%09d\n",t2,nt2);
                ca_printf("ptp_tmr_match_load = %d\n",ptp_timer_cfg_3.bf.ptp_tmr_match_load);
            }
            break;
        case 6:
            {
                struct sk_buff *p_skb;
                HEADER_A_T ni_header_a;
                ca_uint64_t ts=0;
                ca_uint32_t nts=0;

                ca_uint8_t packet[64] = {
                    0x00, 0x01, 0x02, 0x03, 0x04, 0x05, 0x00, 0x11, 0x22, 0x33, 0x44, 0x55, 0xff, 0xff, 0xff, 0xff,
                    0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 
                    0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 
                    0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff};

                memset(&ni_header_a, 0, sizeof(HEADER_A_T));

                ni_header_a.bits.hdr_type = 3;
                ni_header_a.bits.bits_32_63.ptp_cmd.cmd_offset = value3;
                ni_header_a.bits.bits_32_63.ptp_cmd.cmd_mode = 1;
                ni_header_a.bits.bits_32_63.ptp_cmd.cmd_op = 1;

                ni_header_a.bits.fe_bypass = 1;
                ni_header_a.bits.ldpid = value2;
                
                p_skb = netdev_alloc_skb(NULL, 96);
                if (p_skb == NULL) 
                {
                    ca_printf("netdev_alloc_skb fail\n");
                    break;
                }
                memcpy(p_skb->data,packet,64);
                p_skb->len = 64;

                ca_printf("header_a.bits64=0x%llx\n",ni_header_a.bits64);
                ca_printf("header_a.bits32.bits32_h=0x%08x\n",ni_header_a.bits32.bits32_h);
                ca_printf("header_a.bits32.bits32_l=0x%08x\n",ni_header_a.bits32.bits32_l);

                print_hex_dump(KERN_INFO, "", DUMP_PREFIX_ADDRESS, 16, 1, p_skb->data, p_skb->len, true);

                aal_ptp_timer_get(0,&ts,&nts);

                __rtk_ni_start_xmit(p_skb, &ni_header_a, NULL , NULL , NULL, 1);

                ca_printf("one step to port %d, cur time = %lld.%09d (sec=0x%llx nsec=0x%08x), check offset %d\n",value2,ts,nts,ts,nts);

                //Checking NI ptp tx fifo error
                memset(&ni_header_a, 0, sizeof(HEADER_A_T));

                ni_header_a.bits.hdr_type = 0;
                ni_header_a.bits.fe_bypass = 1;
                ni_header_a.bits.ldpid = value2;
                
                p_skb = netdev_alloc_skb(NULL, 96);
                if (p_skb == NULL) 
                {
                    ca_printf("netdev_alloc_skb fail\n");
                    break;
                }
                memcpy(p_skb->data,packet,64);
                p_skb->len = 64;

                ca_printf("header_a.bits64=0x%llx\n",ni_header_a.bits64);
                ca_printf("header_a.bits32.bits32_h=0x%08x\n",ni_header_a.bits32.bits32_h);
                ca_printf("header_a.bits32.bits32_l=0x%08x\n",ni_header_a.bits32.bits32_l);

                print_hex_dump(KERN_INFO, "", DUMP_PREFIX_ADDRESS, 16, 1, p_skb->data, p_skb->len, true);

                __rtk_ni_start_xmit(p_skb, &ni_header_a, NULL , NULL , NULL, 1);

                ca_printf("send no ptp_info to port %d\n",value2);
            }
            break;
        case 7:
            {
                struct sk_buff *p_skb;
                HEADER_A_T ni_header_a;
                ca_uint64_t ts=0,lts=0;
                ca_uint32_t nts=0,nlts=0;
                NI_HV_GLB_PTP_INTERRUPT_t ni_ptp_interrupt;
                int i=0;

                ca_uint8_t packet[64] = {
                    0x00, 0x01, 0x02, 0x03, 0x04, 0x05, 0x00, 0x11, 0x22, 0x33, 0x44, 0x55, 0xff, 0xff, 0xff, 0xff,
                    0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 
                    0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 
                    0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff};

                memset(&ni_header_a, 0, sizeof(HEADER_A_T));

                ni_header_a.bits.hdr_type = 3;
                ni_header_a.bits.fe_bypass = 1;
                ni_header_a.bits.ldpid = value2;
                
                p_skb = netdev_alloc_skb(NULL, 96);
                if (p_skb == NULL) 
                {
                    ca_printf("netdev_alloc_skb fail\n");
                    break;
                }
                memcpy(p_skb->data,packet,64);
                p_skb->len = 64;

                ca_printf("header_a.bits64=0x%llx\n",ni_header_a.bits64);
                ca_printf("header_a.bits32.bits32_h=0x%08x\n",ni_header_a.bits32.bits32_h);
                ca_printf("header_a.bits32.bits32_l=0x%08x\n",ni_header_a.bits32.bits32_l);

                print_hex_dump(KERN_INFO, "", DUMP_PREFIX_ADDRESS, 16, 1, p_skb->data, p_skb->len, true);

                ni_ptp_interrupt.wrd = CA_NI_REG_READ(NI_HV_GLB_PTP_INTERRUPT);
                CA_NI_REG_WRITE(ni_ptp_interrupt.wrd,NI_HV_GLB_PTP_INTERRUPT);

                aal_ptp_timer_get(0,&ts,&nts);

                __rtk_ni_start_xmit(p_skb, &ni_header_a, NULL , NULL , NULL, 1);

                ca_printf("two step to port %d, cur time = %lld.%09d (sec=0x%llx nsec=0x%08x)\n",value2,ts,nts,ts,nts);

                ca_sleep(1000);

                for(i=0;i<value3*10;i++)
                {
                    ca_mdelay(100);
                    ni_ptp_interrupt.wrd = CA_NI_REG_READ(NI_HV_GLB_PTP_INTERRUPT);
                    if((ni_ptp_interrupt.wrd&(1<<value2)) == 1)
                    {
                        break;
                    }
                }

                ca_printf("ni_ptp_interrupt.bf.port0_tx_timestamp_rdy_intI = %d\n",ni_ptp_interrupt.bf.port0_tx_timestamp_rdy_intI);
                ca_printf("ni_ptp_interrupt.bf.port1_tx_timestamp_rdy_intI = %d\n",ni_ptp_interrupt.bf.port1_tx_timestamp_rdy_intI);
                ca_printf("ni_ptp_interrupt.bf.port2_tx_timestamp_rdy_intI = %d\n",ni_ptp_interrupt.bf.port2_tx_timestamp_rdy_intI);
                ca_printf("ni_ptp_interrupt.bf.port3_tx_timestamp_rdy_intI = %d\n",ni_ptp_interrupt.bf.port3_tx_timestamp_rdy_intI);
                ca_printf("ni_ptp_interrupt.bf.port4_tx_timestamp_rdy_intI = %d\n",ni_ptp_interrupt.bf.port4_tx_timestamp_rdy_intI);
                ca_printf("ni_ptp_interrupt.bf.port5_tx_timestamp_rdy_intI = %d\n",ni_ptp_interrupt.bf.port5_tx_timestamp_rdy_intI);
                ca_printf("ni_ptp_interrupt.bf.port6_tx_timestamp_rdy_intI = %d\n",ni_ptp_interrupt.bf.port6_tx_timestamp_rdy_intI);

                aal_ptp_two_step_timer_get(0,value2,&lts,&nlts);

                ca_printf("port %d latch time = %lld.%09d (sec=0x%llx nsec=0x%08x)\n",value2,lts,nlts,lts,nlts);

                //
                memset(&ni_header_a, 0, sizeof(HEADER_A_T));

                ni_header_a.bits.fe_bypass = 1;
                ni_header_a.bits.ldpid = value2;
                
                p_skb = netdev_alloc_skb(NULL, 96);
                if (p_skb == NULL) 
                {
                    ca_printf("netdev_alloc_skb fail\n");
                    break;
                }
                memcpy(p_skb->data,packet,64);
                p_skb->len = 64;

                ca_printf("header_a.bits64=0x%llx\n",ni_header_a.bits64);
                ca_printf("header_a.bits32.bits32_h=0x%08x\n",ni_header_a.bits32.bits32_h);
                ca_printf("header_a.bits32.bits32_l=0x%08x\n",ni_header_a.bits32.bits32_l);

                print_hex_dump(KERN_INFO, "", DUMP_PREFIX_ADDRESS, 16, 1, p_skb->data, p_skb->len, true);

                ni_ptp_interrupt.wrd = CA_NI_REG_READ(NI_HV_GLB_PTP_INTERRUPT);
                CA_NI_REG_WRITE(ni_ptp_interrupt.wrd,NI_HV_GLB_PTP_INTERRUPT);

                aal_ptp_timer_get(0,&ts,&nts);

                __rtk_ni_start_xmit(p_skb, &ni_header_a, NULL , NULL , NULL, 1);

                ca_printf("two step to port %d, cur time = %lld.%09d (sec=0x%llx nsec=0x%08x)\n",value2,ts,nts,ts,nts);

                ca_sleep(1000);

                for(i=0;i<value3*10;i++)
                {
                    ca_mdelay(100);
                    ni_ptp_interrupt.wrd = CA_NI_REG_READ(NI_HV_GLB_PTP_INTERRUPT);
                    if((ni_ptp_interrupt.wrd&(1<<value2)) == 1)
                    {
                        break;
                    }
                }

                ca_printf("ni_ptp_interrupt.bf.port0_tx_timestamp_rdy_intI = %d\n",ni_ptp_interrupt.bf.port0_tx_timestamp_rdy_intI);
                ca_printf("ni_ptp_interrupt.bf.port1_tx_timestamp_rdy_intI = %d\n",ni_ptp_interrupt.bf.port1_tx_timestamp_rdy_intI);
                ca_printf("ni_ptp_interrupt.bf.port2_tx_timestamp_rdy_intI = %d\n",ni_ptp_interrupt.bf.port2_tx_timestamp_rdy_intI);
                ca_printf("ni_ptp_interrupt.bf.port3_tx_timestamp_rdy_intI = %d\n",ni_ptp_interrupt.bf.port3_tx_timestamp_rdy_intI);
                ca_printf("ni_ptp_interrupt.bf.port4_tx_timestamp_rdy_intI = %d\n",ni_ptp_interrupt.bf.port4_tx_timestamp_rdy_intI);
                ca_printf("ni_ptp_interrupt.bf.port5_tx_timestamp_rdy_intI = %d\n",ni_ptp_interrupt.bf.port5_tx_timestamp_rdy_intI);
                ca_printf("ni_ptp_interrupt.bf.port6_tx_timestamp_rdy_intI = %d\n",ni_ptp_interrupt.bf.port6_tx_timestamp_rdy_intI);

                aal_ptp_two_step_timer_get(0,value2,&lts,&nlts);

                ca_printf("port %d latch time = %lld.%09d (sec=0x%llx nsec=0x%08x)\n",value2,lts,nlts,lts,nlts);
            }
            break;
        case 8:
            {
                aal_ilpb_cfg_t cfg;
                aal_l2_specpkt_ctrl_mask_t mask;
                aal_l2_specpkt_ctrl_t config;
                PTP_INTERRUPT_t ptp_interrupt;
                ca_uint64_t t1=0;
                ca_uint32_t nt1=0;
                int i=0,j=0,cnt=0;

                aal_port_ilpb_cfg_get(0,value2,&cfg);

                aal_l2_specpkt_ctrl_get(0,cfg.spcl_pkt_idx,AAL_L2_SPECPKT_TYPE_L2_PTP,&config); 
            
                memset(&config,0,sizeof(aal_l2_specpkt_ctrl_t));

                mask.u32 = 0;
                mask.s.learn_dis = 1;
                mask.s.ldpid = 1;
                mask.s.keep_ts = 1;
                mask.s.spcl_fwd = 1;

                config.learn_dis = 1;
                config.ldpid = 0x10;
                config.keep_ts = 1;
                config.spcl_fwd = 1;
                aal_l2_specpkt_ctrl_set(0,cfg.spcl_pkt_idx,AAL_L2_SPECPKT_TYPE_L2_PTP,mask,&config);

                nic_register_rxhook(0xffffffff,RENIC_RXPRI_PATCH,aal_ptp_pkt_rx);

                ptp_interrupt.wrd = 0;
                ptp_interrupt.bf.timer_spec_latch_intI = 1;
                CA_NE_PTP_REG_WRITE(ptp_interrupt.wrd,PTP_INTERRUPT);

                cnt = 0;

                for(i=0;i<value3*10;i++)
                {
                    ca_mdelay(100);
                    ptp_interrupt.wrd = CA_NE_PTP_REG_READ(PTP_INTERRUPT);
                    if(ptp_interrupt.bf.timer_spec_latch_intI == 1)
                    {
                        cnt++;
                        aal_ptp_timer_get(0,&t1,&nt1);
                        ca_printf("receive timer_spec_latch_intI %d times t1 = %lld.%09d\n",cnt,t1,nt1);
                        for(j=0;j<8;j++)
                        {
                            aal_ptp_rx_timer_get(0,j,&t1,&nt1);
                            ca_printf("\t- special packet latch lspid=%d latch rx times = %lld.%09d\n",j,t1,nt1);
                        }
                        ptp_interrupt.wrd = 0;
                        ptp_interrupt.bf.timer_spec_latch_intI = 1;
                        CA_NE_PTP_REG_WRITE(ptp_interrupt.wrd,PTP_INTERRUPT);
                    }
                }

                config.learn_dis = 0;
                config.ldpid = 0;
                config.keep_ts = 0;
                config.spcl_fwd = 0;
                aal_l2_specpkt_ctrl_set(0,cfg.spcl_pkt_idx,AAL_L2_SPECPKT_TYPE_L2_PTP,mask,&config);

                nic_unregister_rxhook(0x7f,RENIC_RXPRI_PATCH,aal_ptp_pkt_rx);

                ca_printf("receive timer_spec_latch_intI %d times last t1 = %lld.%09d\n",cnt,t1,nt1);
            }
            break;
        case 9: 
            {
                aal_ilpb_cfg_t cfg;
                aal_l2_specpkt_ctrl_mask_t mask;
                aal_l2_specpkt_ctrl_t config;
                PTP_INTERRUPT_t ptp_interrupt;
                ca_uint64_t t1=0;
                ca_uint32_t nt1=0;
                int i=0,j=0,cnt=0;

                aal_port_ilpb_cfg_get(0,value2,&cfg);

                aal_l2_specpkt_ctrl_get(0,cfg.spcl_pkt_idx,AAL_L2_SPECPKT_TYPE_PTP_UDP,&config); 
            
                memset(&config,0,sizeof(aal_l2_specpkt_ctrl_t));

                mask.u32 = 0;
                mask.s.learn_dis = 1;
                mask.s.ldpid = 1;
                mask.s.keep_ts = 1;
                mask.s.spcl_fwd = 1;

                config.learn_dis = 1;
                config.ldpid = 0x10;
                config.keep_ts = 1;
                config.spcl_fwd = 1;
                aal_l2_specpkt_ctrl_set(0,cfg.spcl_pkt_idx,AAL_L2_SPECPKT_TYPE_PTP_UDP,mask,&config);

                nic_register_rxhook(0x7f,RENIC_RXPRI_PATCH,aal_ptp_pkt_rx);

                ptp_interrupt.wrd = 0;
                ptp_interrupt.bf.timer_spec_latch_intI = 1;
                CA_NE_PTP_REG_WRITE(ptp_interrupt.wrd,PTP_INTERRUPT);

                cnt = 0;

                for(i=0;i<value3*10;i++)
                {
                    ca_mdelay(100);
                    ptp_interrupt.wrd = CA_NE_PTP_REG_READ(PTP_INTERRUPT);
                    if(ptp_interrupt.bf.timer_spec_latch_intI == 1)
                    {
                        cnt++;
                        aal_ptp_timer_get(0,&t1,&nt1);
                        ca_printf("receive timer_spec_latch_intI %d times t1 = %lld.%09d\n",cnt,t1,nt1);
                        for(j=0;j<8;j++)
                        {
                            aal_ptp_rx_timer_get(0,j,&t1,&nt1);
                            ca_printf("\t- special packet latch lspid=%d latch rx times = %lld.%09d\n",j,t1,nt1);
                        }
                        ptp_interrupt.wrd = 0;
                        ptp_interrupt.bf.timer_spec_latch_intI = 1;
                        CA_NE_PTP_REG_WRITE(ptp_interrupt.wrd,PTP_INTERRUPT);
                    }
                }

                config.learn_dis = 0;
                config.ldpid = 0;
                config.keep_ts = 0;
                config.spcl_fwd = 0;
                aal_l2_specpkt_ctrl_set(0,cfg.spcl_pkt_idx,AAL_L2_SPECPKT_TYPE_PTP_UDP,mask,&config);

                nic_unregister_rxhook(0x7f,RENIC_RXPRI_PATCH,aal_ptp_pkt_rx);

                ca_printf("receive timer_spec_latch_intI %d times last t1 = %lld.%09d\n",cnt,t1,nt1);
            }
            break;
        case 10:
            {
                struct sk_buff *p_skb;
                HEADER_A_T ni_header_a;
                ca_uint64_t ts;
                ca_uint32_t nts;

                ca_uint8_t packet[64] = {
                    0x00, 0x01, 0x02, 0x03, 0x04, 0x05, 0x00, 0x11, 0x22, 0x33, 0x44, 0x55, 0x00, 0x00, 0x00, 0x00,
                    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 
                    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 
                    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00};

                memset(&ni_header_a, 0, sizeof(HEADER_A_T));

                ni_header_a.bits.hdr_type = 3;
                ni_header_a.bits.bits_32_63.ptp_cmd.cmd_offset = value3;
                ni_header_a.bits.bits_32_63.ptp_cmd.cmd_op = 1;

                ni_header_a.bits.fe_bypass = 1;
                ni_header_a.bits.ldpid = value2;
                
                p_skb = netdev_alloc_skb(NULL, 96);
                if (p_skb == NULL) 
                {
                    ca_printf("netdev_alloc_skb fail\n");
                    break;
                }
                memcpy(p_skb->data,packet,64);
                p_skb->len = 64;

                ca_printf("header_a.bits64=0x%llx\n",ni_header_a.bits64);
                ca_printf("header_a.bits32.bits32_h=0x%08x\n",ni_header_a.bits32.bits32_h);
                ca_printf("header_a.bits32.bits32_l=0x%08x\n",ni_header_a.bits32.bits32_l);

                print_hex_dump(KERN_INFO, "", DUMP_PREFIX_ADDRESS, 16, 1, p_skb->data, p_skb->len, true);

                aal_ptp_timer_get(0,&ts,&nts);

                __rtk_ni_start_xmit(p_skb, &ni_header_a, NULL , NULL , NULL, 1);

                ca_printf("cf + ptp timer to port %d, cur time = %lld.%09d (sec=0x%llx nsec=0x%08x)\n",value2,ts,nts,ts,nts);
            }
            break;
        case 11:
            {
                struct sk_buff *p_skb;
                HEADER_A_T ni_header_a;
                ca_uint64_t ts=0;
                ca_uint32_t nts=0;
                int i=0;
                ca_uint64_t oft=0;

                ca_uint8_t packet[64] = {
                    0x00, 0x01, 0x02, 0x03, 0x04, 0x05, 0x00, 0x11, 0x22, 0x33, 0x44, 0x55, 0x00, 0x00, 0x00, 0x00,
                    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 
                    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 
                    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00};

                for(i=0;i<4;i++)
                {
                    memset(&ni_header_a, 0, sizeof(HEADER_A_T));

                    ni_header_a.bits.hdr_type = 3;
                    ni_header_a.bits.bits_32_63.ptp_cmd.cmd_offset = value3;
                    ni_header_a.bits.bits_32_63.ptp_cmd.cmd_op = 3;
                    ni_header_a.bits.bits_32_63.ptp_cmd.cmd_asel = i;

                    ni_header_a.bits.fe_bypass = 1;
                    ni_header_a.bits.ldpid = value2;
                    
                    p_skb = netdev_alloc_skb(NULL, 96);
                    if (p_skb == NULL) 
                    {
                        ca_printf("netdev_alloc_skb fail\n");
                        break;
                    }
                    memcpy(p_skb->data,packet,64);
                    p_skb->len = 64;

                    ca_printf("header_a.bits64=0x%llx\n",ni_header_a.bits64);
                    ca_printf("header_a.bits32.bits32_h=0x%08x\n",ni_header_a.bits32.bits32_h);
                    ca_printf("header_a.bits32.bits32_l=0x%08x\n",ni_header_a.bits32.bits32_l);

                    print_hex_dump(KERN_INFO, "", DUMP_PREFIX_ADDRESS, 16, 1, p_skb->data, p_skb->len, true);

                    aal_ptp_timer_get(0,&ts,&nts);

                    __rtk_ni_start_xmit(p_skb, &ni_header_a, NULL , NULL , NULL, 1);

                    aal_ni_ptp_asym_cfg_get(0,i,&oft);

                    ca_printf("cf + ptp timer + 0x%llx(cmd_asel %d) to port %d, cur time = %lld.%09d (sec=0x%llx nsec=0x%08x)\n",oft,i,value2,ts,nts,ts,nts);
                }
            }
            break;
        case 12:
            {
                struct sk_buff *p_skb;
                HEADER_A_T ni_header_a;
                ca_uint64_t ts=0;
                ca_uint32_t nts=0;
                int i=0;
                ca_uint64_t oft=0;

                ca_uint8_t packet[64] = {
                    0x00, 0x01, 0x02, 0x03, 0x04, 0x05, 0x00, 0x11, 0x22, 0x33, 0x44, 0x55, 0x00, 0x00, 0x00, 0x00,
                    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 
                    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 
                    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00};

                for(i=0;i<4;i++)
                {
                    memset(&ni_header_a, 0, sizeof(HEADER_A_T));

                    ni_header_a.bits.hdr_type = 3;
                    ni_header_a.bits.bits_32_63.ptp_cmd.cmd_offset = value3;
                    ni_header_a.bits.bits_32_63.ptp_cmd.cmd_op = 2;
                    ni_header_a.bits.bits_32_63.ptp_cmd.cmd_asel = i;

                    ni_header_a.bits.fe_bypass = 1;
                    ni_header_a.bits.ldpid = value2;
                    
                    p_skb = netdev_alloc_skb(NULL, 96);
                    if (p_skb == NULL) 
                    {
                        ca_printf("netdev_alloc_skb fail\n");
                        break;
                    }
                    memcpy(p_skb->data,packet,64);
                    p_skb->len = 64;

                    ca_printf("header_a.bits64=0x%llx\n",ni_header_a.bits64);
                    ca_printf("header_a.bits32.bits32_h=0x%08x\n",ni_header_a.bits32.bits32_h);
                    ca_printf("header_a.bits32.bits32_l=0x%08x\n",ni_header_a.bits32.bits32_l);

                    print_hex_dump(KERN_INFO, "", DUMP_PREFIX_ADDRESS, 16, 1, p_skb->data, p_skb->len, true);

                    aal_ptp_timer_get(0,&ts,&nts);

                    __rtk_ni_start_xmit(p_skb, &ni_header_a, NULL , NULL , NULL, 1);

                    aal_ni_ptp_asym_cfg_get(0,i,&oft);

                    ca_printf("cf + ptp timer - 0x%llx(cmd_asel %d) to port %d, cur time = %lld.%09d (sec=0x%llx nsec=0x%08x)\n",oft,i,value2,ts,nts,ts,nts);
                }
            }
            break;
        case 13:
            {
                aal_ptp_tod_mask_t mask;
                aal_ptp_tod_t config;
                uint32_t reg_ie=0,date_ie=0;
                uint32_t reg_int=0,data_int=0;
                int i=0,cnt=0;
                ca_uint64_t t1=0,t2=0;
                ca_uint32_t nt1=0,nt2=0;

                for(i=0;i<20;i++)
                {
                    aal_ptp_tod_mem_set(0,i,i+0x50);
                }

                reg_ie = PER_UART0_IE_0 + 0x30*value3;
                reg_int = PER_UART0_INT_0 + 0x30*value3;

                date_ie= AAL_PERI_REG_READ(reg_ie);
                date_ie |= (1<<5);
                AAL_PERI_REG_WRITE(date_ie,reg_ie);

                data_int = AAL_PERI_REG_READ(reg_int);
                data_int |= (1<<5);
                AAL_PERI_REG_WRITE(data_int,reg_int);

                aal_ptp_timer_get(0,&t1,&nt1);

                mask.u32 = 0;
                mask.s.tod_counter = 1;
                mask.s.tod_en = 1;
                mask.s.tod_uart = 1;

                memset(&config,0,sizeof(aal_ptp_tod_t));
                config.tod_en = 1;
                config.tod_counter = 20;
                config.tod_uart = value3;
                aal_ptp_tod_set(0,mask,config);

                cnt = 0;
                for(i=0;i<value2*100;i++)
                {
                    ca_mdelay(10);
                    data_int = AAL_PERI_REG_READ(reg_int);
                    if(data_int&(1<<5))
                    {
                        data_int = (1<<5);
                        AAL_PERI_REG_WRITE(data_int,reg_int);
                        cnt++;
                    }
                }

                mask.u32 = 0;
                mask.s.tod_en = 1;
                config.tod_en = 0;
                aal_ptp_tod_set(0,mask,config);

                aal_ptp_timer_get(0,&t2,&nt2);

                //Wait uart ready
                if(value3 == 0)
                {
                    printk("\n");
                }
                
                printk("sec=%lld uart=%d tx_fifo_empty interrupt cnt=%d\n",value2,value3,cnt);
                ca_printf("before t1 = %lld.%09d\n",t1,nt1);
                ca_printf("after t2 = %lld.%09d\n",t2,nt2);
            }
            break;
        case 14:
            {
                ca_uint32_t pon_mode = 0;
                pon_mode = aal_pon_mac_mode_get(0);

                switch(pon_mode)    
                {
                    case ONU_PON_MAC_EPON_1G:
                    case ONU_PON_MAC_EPON_D10G:
                    case ONU_PON_MAC_EPON_BI10G:
                        {
                            //1TQ = 16ns, 62500TQ=1sec
                            ca_uint32_t i,cur_time,local_time,t1_time,t2_time = 0;
                            ca_uint64_t t1,t2;
                            ca_uint32_t nt1,nt2;
                            PTP_TIMER_CFG_3_t ptp_timer_cfg_3;
                            aal_ptp_match_load_mask_t mask;
                            aal_ptp_match_load_t load;

                            aal_mpcp_local_time_get(0,0,&cur_time);
                            aal_epon_onu_mpcp_timer_match_cfg_set(0,0,cur_time + value2);
                            aal_ptp_load_timer_set(0,value3,0);

                            aal_mpcp_local_time_get(0,0,&t1_time);
                            aal_ptp_timer_get(0,&t1,&nt1);

                            mask.u32 = 0;
                            mask.s.pon_load = 1;

                            memset(&load,0,sizeof(aal_ptp_match_load_t));
                            load.pon_load = 1;
                            aal_ptp_match_load_set(0,mask,load);

                            t2 = 0;
                            nt2 = 0;

                            /*wait 600sec*/
                            for(i=0;i<10*10;i++)
                            {
                                ca_mdelay(100);
                                ptp_timer_cfg_3.wrd = CA_NE_PTP_REG_READ(PTP_TIMER_CFG_3);
                                if(ptp_timer_cfg_3.bf.pon_tmr_match_load == 0)
                                {
                                    aal_mpcp_local_time_get(0,0,&t2_time);
                                    aal_ptp_timer_get(0,&t2,&nt2);;
                                    break;
                                }
                                if((i%10)==0)
                                {
                                    aal_mpcp_local_time_get(0,0,&local_time);
                                    ca_printf("%d sec local_time = %lld\n",i/10,local_time);
                                }
                            }

                            if(i>=600)
                                ca_printf("wait 600 sec and no load\n");

                            ca_printf("cnrrent local time(%lld) + %lld = match local time(%lld)\n",cur_time,value2,cur_time + value2);
                            ca_printf("after match local time and set sec time to = %lld\n",value3);
                            ca_printf("before t1 = %lld.%09d t1_local_time = %lld\n",t1,nt1,t1_time);
                            ca_printf("after t2 = %lld.%09d t2_local_time = %lld\n",t2,nt2,t2_time);
                        }
                        break;
                    case ONU_PON_MAC_GPON:
                        {
                            //1superframe = 125us, 8000superframe=1sec
                            ca_uint32_t i=0;
                            GPON_MAC_GPON_superframe_t sfrm,cur_sfrm,t1_time,t2_time;
                            ca_uint64_t t1=0,t2=0;
                            ca_uint32_t nt1=0,nt2=0;
                            PTP_TIMER_CFG_3_t ptp_timer_cfg_3;
                            aal_ptp_match_load_mask_t mask;
                            aal_ptp_match_load_t load;

                            sfrm.wrd = 0;
                            cur_sfrm.wrd = 0;
                            t1_time.wrd = 0;
                            t2_time.wrd = 0;

                            cur_sfrm.bf.counter = AAL_PON_REG_READ(GPON_MAC_GPON_superframe);
                            aal_gpon_sup_frame_value_set(0,cur_sfrm.bf.counter + value2);
                            aal_ptp_load_timer_set(0,value3,0);

                            t1_time.bf.counter = AAL_PON_REG_READ(GPON_MAC_GPON_superframe);
                            aal_ptp_timer_get(0,&t1,&nt1);

                            mask.u32 = 0;
                            mask.s.pon_load = 1;

                            memset(&load,0,sizeof(aal_ptp_match_load_t));
                            load.pon_load = 1;
                            aal_ptp_match_load_set(0,mask,load);

                            memset(&t2_time,0,sizeof(GPON_MAC_GPON_superframe_t));
                            t2 = 0;
                            nt2 = 0;

                            /*wait 10sec*/
                            for(i=0;i<10*10;i++)
                            {
                                ca_mdelay(100);
                                ptp_timer_cfg_3.wrd = CA_NE_PTP_REG_READ(PTP_TIMER_CFG_3);
                                if(ptp_timer_cfg_3.bf.pon_tmr_match_load == 0)
                                {
                                    t2_time.bf.counter = AAL_PON_REG_READ(GPON_MAC_GPON_superframe);
                                    aal_ptp_timer_get(0,&t2,&nt2);
                                    break;
                                }
                                if((i%10)==0)
                                {
                                    sfrm.bf.counter = AAL_PON_REG_READ(GPON_MAC_GPON_superframe);
                                    ca_printf("%d sec super_frame = %lld\n",i/10,sfrm.bf.counter);
                                }
                            }

                            ca_printf("cnrrent super frame(%lld) + %lld = match local time(%lld)\n",cur_sfrm.bf.counter,value2,cur_sfrm.bf.counter + value2);
                            ca_printf("after match local time and set sec time to = %lld\n",value3);
                            ca_printf("before t1 = %lld.%09d t1_local_time = %lld\n",t1,nt1,t1_time.bf.counter);
                            if(i>=100)
                                ca_printf("wait 10 sec and no pon_tmr_match_load\n");
                            else
                            ca_printf("after t2 = %lld.%09d t2_local_time = %lld\n",t2,nt2,t2_time.bf.counter);
                        }
                        break;
                    case ONU_PON_MAC_XGPON1:
                    case ONU_PON_MAC_XGSPON:
                        {
                            //1superframe = 125us, 8000superframe=1sec
                            ca_uint32_t i=0,cur_sfrmh=0,cur_sfrml=0,sfrmh=0,sfrml=0,t1_timeh=0,t1_timel=0,t2_timeh=0,t2_timel=0;
                            aal_xgpn_glb_super_frame_match_val_t sfrm_match;
                            ca_uint64_t t1=0,t2=0;
                            ca_uint32_t nt1=0,nt2=0;
                            PTP_TIMER_CFG_3_t ptp_timer_cfg_3;
                            aal_ptp_match_load_mask_t mask;
                            aal_ptp_match_load_t load;

                            aal_xgpon_dsfp_super_frame_get(0,&cur_sfrml,&cur_sfrmh);
                            sfrm_match.sfc1 = cur_sfrmh;
                            sfrm_match.sfc0 = cur_sfrml + value2;
                            aal_xgpon_xgpn_glb_super_frame_match_val_set(0,sfrm_match);
                            aal_ptp_load_timer_set(0,value3,0);

                            aal_xgpon_dsfp_super_frame_get(0,&t1_timel,&t1_timeh);
                            aal_ptp_timer_get(0,&t1,&nt1);

                            mask.u32 = 0;
                            mask.s.pon_load = 1;

                            memset(&load,0,sizeof(aal_ptp_match_load_t));
                            load.pon_load = 1;
                            aal_ptp_match_load_set(0,mask,load);

                            t2 = 0;
                            nt2 = 0;

                            /*wait 600sec*/
                            for(i=0;i<600*10;i++)
                            {
                                ca_mdelay(100);
                                ptp_timer_cfg_3.wrd = CA_NE_PTP_REG_READ(PTP_TIMER_CFG_3);
                                if(ptp_timer_cfg_3.bf.pon_tmr_match_load == 0)
                                {
                                    aal_xgpon_dsfp_super_frame_get(0,&t2_timel,&t2_timeh);
                                    aal_ptp_timer_get(0,&t2,&nt2);
                                    break;
                                }
                                if((i%10)==0)
                                {
                                    aal_xgpon_dsfp_super_frame_get(0,&sfrml,&sfrmh);
                                    ca_printf("%d sec super_frame = %lld\n",i/10,sfrml+((sfrmh&0x7ffff)<<16));
                                }
                            }

                            if(i>=600)
                                ca_printf("wait 600 sec and no load\n");

                            ca_printf("cnrrent super frame(%lld) + %lld = match super frame(%lld)\n",cur_sfrml+((cur_sfrmh&0x7ffff)<<16),value2,sfrm_match.sfc0 +((sfrm_match.sfc1&0x7ffff)<<16));
                            ca_printf("after match super frame and set sec time to = %lld\n",value3);
                            ca_printf("before t1 = %lld.%09d t1_super_frame = %lld\n",t1,nt1,t1_timel+((t1_timeh&0x7ffff)<<16));
                            ca_printf("after t2 = %lld.%09d t2_super_frame = %lld\n",t2,nt2,t2_timel+((t2_timeh&0x7ffff)<<16));
                        }
                        break;
                    default:
                        {
                            printk("not support PON mode=%d\n",pon_mode);
                        }
                        break;
                }
            }
            break;
        default:
            {
                ca_int32_t value3;
                aal_ptp_debug_get(0,0,0,&value3);
            }
            break;

    }
    return CA_E_OK;
}

ca_status_t aal_ptp_debug_get(
    CA_IN ca_device_id_t device_id,
    CA_IN ca_uint32_t  value1,
    CA_IN ca_uint64_t  value2,
    CA_OUT ca_uint32_t *value3
)
{

    if (value3) *value3 = aal_ptp_debug;

    ca_printf("ptp debug %d\r\n", aal_ptp_debug);

    ca_printf("debug 0 1 0 0: set aal_ptp_debug\n");
    ca_printf("debug 0 2 0 0: ptp timer init\n");
    ca_printf("debug 0 3 [sec] 0: wait sec to check time roller intr\n");
    ca_printf("debug 0 4 [sec] 0: change timer period and wait sec to check time roller intr\n");
    ca_printf("debug 0 5 [sec] [nsec]]: update timer test\n");
    ca_printf("debug 0 6 [ldpid] [ts_oft]: send one step ts to ldpid with ts_oft\n");
    ca_printf("debug 0 7 [ldpid] [sec]: send two step ts to ldpid wait sec to check intr\n");
    ca_printf("debug 0 8 [lspid] [sec] : rx l2 ptp 0x88f7 from lspid and wait sec to check intr\n");
    ca_printf("debug 0 9 [lspid] [sec] : rx udp ptp l4_DP 319 or 320 from lspid and wait sec to check intr\n");
    ca_printf("debug 0 10 [ldpid] [cf_oft]: send cf + ptp timer\n");
    ca_printf("debug 0 11 [ldpid] [cf_oft]: send cf + ptp timer + asym\n");
    ca_printf("debug 0 12 [ldpid] [cf_oft]: send cf + ptp timer - asym\n");
    ca_printf("debug 0 13 [sec] [uart]: tod select uart to send test data and wait sec to check intr\n");
    ca_printf("debug 0 14 [local time or super frame] [sec]: pon tod set match local time or superframe and will update sec\n");

    return CA_E_OK;
}

EXPORT_SYMBOL(aal_ptp_init);
EXPORT_SYMBOL(aal_ptp_timer_enable_set);
EXPORT_SYMBOL(aal_ptp_timer_enable_get);
EXPORT_SYMBOL(aal_ptp_load_timer_get);
EXPORT_SYMBOL(aal_ptp_load_timer_set);
EXPORT_SYMBOL(aal_ptp_match_load_get);
EXPORT_SYMBOL(aal_ptp_match_load_set);
EXPORT_SYMBOL(aal_ptp_timer_get);
EXPORT_SYMBOL(aal_ptp_clock_period_set);
EXPORT_SYMBOL(aal_ptp_clock_period_get);
EXPORT_SYMBOL(aal_ptp_two_step_timer_get);
EXPORT_SYMBOL(aal_ptp_rx_timer_get);
EXPORT_SYMBOL(aal_ptp_pps_set);
EXPORT_SYMBOL(aal_ptp_pps_get);
EXPORT_SYMBOL(aal_ptp_tod_set);
EXPORT_SYMBOL(aal_ptp_tod_get);
EXPORT_SYMBOL(aal_ptp_tod_mem_set);
EXPORT_SYMBOL(aal_ptp_tod_mem_get);
EXPORT_SYMBOL(aal_ptp_debug_set);
EXPORT_SYMBOL(aal_ptp_debug_get);
