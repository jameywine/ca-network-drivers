#include <linux/io.h>
#include <soc/cortina/registers.h>
#include "osal_common.h"
#include "aal_common.h"
#include "aal_pon.h"
#include "aal_pmd.h"


#define PMD_8BIT_MODE 0


#define CA8277B_GPIO_PIN_NUM 32
#define AAL_PMD_IO_0 0
#define AAL_PMD_IO_1 1
#define AAL_PMD_CLK  2
#define AAL_PMD_ACK  3
#define TIMEOUT_CNT  10

#if PMD_8BIT_MODE
#define AAL_PMD_IO_2 1
#define AAL_PMD_IO_3 1
#define AAL_PMD_IO_4 1
#define AAL_PMD_IO_5 1
#define AAL_PMD_IO_6 1
#define AAL_PMD_IO_7 1
#endif



ca_status_t
aal_pmd_gpio_state_set ( ca_uint32_t gpioId, ca_boolean_t enable )
{
    ca_uint32_t value,tmp;
    ca_uint32_t groupId = gpioId/32;

    CA_ASSERT_RET((gpioId < CA8277B_GPIO_PIN_NUM), CA_E_PARAM);
    CA_BOOL_VAL_CHECK(enable);

    /* function body */
    tmp = 1<<(gpioId%32);

    value = AAL_GLB_REG_READ(GLOBAL_GPIO_MUX_0 + (0x4*groupId));

    if(enable == TRUE)
        value |= tmp;
    else
        value &= ~tmp;

    AAL_GLB_REG_WRITE(value, (GLOBAL_GPIO_MUX_0 + (0x4*groupId)));

    return CA_E_OK;
}

ca_status_t
aal_pmd_gpio_state_get ( ca_uint32_t gpioId, ca_boolean_t* enable )
{
    ca_uint32_t value;
    ca_uint32_t groupId = gpioId/32;

    CA_ASSERT_RET((gpioId < CA8277B_GPIO_PIN_NUM), CA_E_PARAM);
    CA_NULL_PTR_CHECK(enable);

    /* function body */
    value = AAL_GLB_REG_READ(GLOBAL_GPIO_MUX_0 + (0x4*groupId));

    if(value&1<<(gpioId%32))
        *enable = TRUE;
    else
        *enable = FALSE;

    return CA_E_OK;
}

ca_status_t
aal_pmd_gpio_mode_set ( ca_uint32_t gpioId, aal_pmd_gpio_mode_t mode )
{
    ca_uint32_t value,tmp;
    ca_uint32_t groupId = gpioId/32;

    CA_ASSERT_RET((gpioId < CA8277B_GPIO_PIN_NUM), CA_E_PARAM);
    CA_ASSERT_RET((mode < AAL_PMD_GPIO_MODE_END), CA_E_PARAM);

    /* function body */
    tmp = 1<<(gpioId%32);

    value = AAL_PERI_REG_READ(PER_GPIO0_CFG + (0x24*groupId));

    if(mode == AAL_PMD_GPIO_INPUT)
        value |= tmp;
    else
        value &= ~tmp;

    AAL_PERI_REG_WRITE(value, (PER_GPIO0_CFG + (0x24*groupId)));

    return CA_E_OK;
}


ca_status_t
aal_pmd_gpio_mode_mask_set ( ca_uint32_t mask, aal_pmd_gpio_mode_t mode )
{
    ca_uint32_t value;

    /* function body */
    value = AAL_PERI_REG_READ(PER_GPIO0_CFG);

    if(mode == AAL_PMD_GPIO_INPUT)
        value |= mask;
    else
        value &= ~mask;

    AAL_PERI_REG_WRITE(value, PER_GPIO0_CFG);

    return CA_E_OK;
}


ca_status_t
aal_pmd_gpio_mode_get ( ca_uint32_t gpioId, aal_pmd_gpio_mode_t* mode )
{
    ca_uint32_t value;
    ca_uint32_t groupId = gpioId/32;

    CA_ASSERT_RET((gpioId < CA8277B_GPIO_PIN_NUM), CA_E_PARAM);
    CA_NULL_PTR_CHECK(mode);

    /* function body */

    value = AAL_PERI_REG_READ(PER_GPIO0_CFG + (0x24*groupId));

    if(value&1<<(gpioId%32))
        *mode = AAL_PMD_GPIO_INPUT;
    else
        *mode = AAL_PMD_GPIO_OUTPUT;

    return CA_E_OK;
}


ca_status_t
aal_pmd_gpio_databit_get ( ca_uint32_t gpioId, ca_uint32_t* data )
{
    ca_uint32_t ret;
    ca_uint32_t value;
    aal_pmd_gpio_mode_t mode;
    ca_uint32_t groupId = gpioId/32;

    CA_ASSERT_RET((gpioId < CA8277B_GPIO_PIN_NUM), CA_E_PARAM);
    CA_NULL_PTR_CHECK(data);

    /* function body */
    ret = aal_pmd_gpio_mode_get(gpioId,&mode);
    CA_RET_VALUE_CHECK(ret);

    if(mode == AAL_PMD_GPIO_INPUT)
    {
        value = AAL_PERI_REG_READ(PER_GPIO0_IN + (0x24*groupId));

        if(value&1<<gpioId)
            *data = 1;
        else
            *data = 0;
    }
    else
    {
        value = AAL_PERI_REG_READ(PER_GPIO0_OUT + (0x24*groupId));

        if(value&1<<gpioId)
            *data = 1;
        else
            *data = 0;
    }

    return CA_E_OK;
}


ca_status_t
aal_pmd_gpio_databit_set ( ca_uint32_t gpioId, ca_uint32_t data )
{
    ca_uint32_t value = 0;
    ca_uint32_t groupId = gpioId/32;
    void __iomem *venus_per_gpio_iobase = NULL;

    /* parameter check */
    CA_ASSERT_RET((gpioId < CA8277B_GPIO_PIN_NUM), CA_E_PARAM);
    CA_BOOL_VAL_CHECK(data);

    /* function body */
    value = AAL_PERI_REG_READ(PER_GPIO0_OUT + (0x24*groupId));

    if(data == 1)
        value |= (1<<(gpioId%32));
    else
        value &= ~(1<<(gpioId%32));

    AAL_PERI_REG_WRITE(value, (PER_GPIO0_OUT + (0x24*groupId)));

    return CA_E_OK;
}


ca_status_t
aal_pmd_gpio_databit_mask_get ( ca_uint32_t mask, ca_uint32_t* data )
{
    ca_uint32_t value;

    CA_NULL_PTR_CHECK(data);

    /* function body */
    value = AAL_PERI_REG_READ(PER_GPIO0_OUT);

    *data = value & mask;

    return CA_E_OK;
}


ca_status_t
aal_pmd_gpio_databit_mask_set ( ca_uint32_t mask, ca_uint32_t data )
{
    ca_uint32_t value;

    /* function body */
    value = AAL_PERI_REG_READ(PER_GPIO0_OUT);

    value = (value & ~mask) | (data & mask);

    AAL_PERI_REG_WRITE(value, PER_GPIO0_OUT);

    return CA_E_OK;
}


ca_status_t aal_pmd_init(
    ca_device_id_t     device_id
)
{
    ca_status_t         ret = CA_E_OK;

    ret = aal_pmd_gpio_databit_set(AAL_PMD_IO_0, 0);
    CA_RET_VALUE_CHECK(ret);
    ret = aal_pmd_gpio_databit_set(AAL_PMD_IO_1, 0);
    CA_RET_VALUE_CHECK(ret);
    ret = aal_pmd_gpio_databit_set(AAL_PMD_CLK, 1);
    CA_RET_VALUE_CHECK(ret);
    ret = aal_pmd_gpio_databit_set(AAL_PMD_ACK, 0);
    CA_RET_VALUE_CHECK(ret);

    ret = aal_pmd_gpio_mode_set(AAL_PMD_IO_0, AAL_PMD_GPIO_OUTPUT);
    CA_RET_VALUE_CHECK(ret);
    ret = aal_pmd_gpio_mode_set(AAL_PMD_IO_1, AAL_PMD_GPIO_OUTPUT);
    CA_RET_VALUE_CHECK(ret);
    ret = aal_pmd_gpio_mode_set(AAL_PMD_CLK, AAL_PMD_GPIO_OUTPUT);
    CA_RET_VALUE_CHECK(ret);
    ret = aal_pmd_gpio_mode_set(AAL_PMD_ACK, AAL_PMD_GPIO_INPUT);
    CA_RET_VALUE_CHECK(ret);

    ret = aal_pmd_gpio_state_set(AAL_PMD_IO_0, TRUE);
    CA_RET_VALUE_CHECK(ret);
    ret = aal_pmd_gpio_state_set(AAL_PMD_IO_1, TRUE);
    CA_RET_VALUE_CHECK(ret);
    ret = aal_pmd_gpio_state_set(AAL_PMD_CLK, TRUE);
    CA_RET_VALUE_CHECK(ret);
    ret = aal_pmd_gpio_state_set(AAL_PMD_ACK, TRUE);
    CA_RET_VALUE_CHECK(ret);


#if PMD_8BIT_MODE
    ret = aal_pmd_gpio_databit_set(AAL_PMD_IO_2, 0);
    CA_RET_VALUE_CHECK(ret);
    ret = aal_pmd_gpio_databit_set(AAL_PMD_IO_3, 0);
    CA_RET_VALUE_CHECK(ret);
    ret = aal_pmd_gpio_databit_set(AAL_PMD_IO_4, 1);
    CA_RET_VALUE_CHECK(ret);
    ret = aal_pmd_gpio_databit_set(AAL_PMD_IO_5, 0);
    CA_RET_VALUE_CHECK(ret);
    ret = aal_pmd_gpio_databit_set(AAL_PMD_IO_6, 0);
    CA_RET_VALUE_CHECK(ret);
    ret = aal_pmd_gpio_databit_set(AAL_PMD_IO_7, 0);
    CA_RET_VALUE_CHECK(ret);

    ret = aal_pmd_gpio_mode_set(AAL_PMD_IO_2, AAL_PMD_GPIO_OUTPUT);
    CA_RET_VALUE_CHECK(ret);
    ret = aal_pmd_gpio_mode_set(AAL_PMD_IO_3, AAL_PMD_GPIO_OUTPUT);
    CA_RET_VALUE_CHECK(ret);
    ret = aal_pmd_gpio_mode_set(AAL_PMD_IO_4, AAL_PMD_GPIO_OUTPUT);
    CA_RET_VALUE_CHECK(ret);
    ret = aal_pmd_gpio_mode_set(AAL_PMD_IO_5, AAL_PMD_GPIO_OUTPUT);
    CA_RET_VALUE_CHECK(ret);
    ret = aal_pmd_gpio_mode_set(AAL_PMD_IO_6, AAL_PMD_GPIO_OUTPUT);
    CA_RET_VALUE_CHECK(ret);
    ret = aal_pmd_gpio_mode_set(AAL_PMD_IO_7, AAL_PMD_GPIO_OUTPUT);
    CA_RET_VALUE_CHECK(ret);

    ret = aal_pmd_gpio_state_set(AAL_PMD_IO_2, TRUE);
    CA_RET_VALUE_CHECK(ret);
    ret = aal_pmd_gpio_state_set(AAL_PMD_IO_3, TRUE);
    CA_RET_VALUE_CHECK(ret);
    ret = aal_pmd_gpio_state_set(AAL_PMD_IO_4, TRUE);
    CA_RET_VALUE_CHECK(ret);
    ret = aal_pmd_gpio_state_set(AAL_PMD_IO_5, TRUE);
    CA_RET_VALUE_CHECK(ret);
    ret = aal_pmd_gpio_state_set(AAL_PMD_IO_6, TRUE);
    CA_RET_VALUE_CHECK(ret);
    ret = aal_pmd_gpio_state_set(AAL_PMD_IO_7, TRUE);
    CA_RET_VALUE_CHECK(ret);
#endif

    return ret;
}

void _aal_pmd_wait_half_clk(void)
{
#if 0
    ca_uint32_t i;

    for(i = 0; i<= 1000; i++)
    {
        /* Dummy loop */
    }
#endif
}


#if PMD_8BIT_MODE
ca_status_t aal_pmd_8bit_ack_check(void)
{
    ca_status_t ret = CA_E_OK;
    ca_uint32_t data;
    ca_uint32_t cnt=0;

    /* get until ack TRUE or timeout */
    do
    {
        /* set data and clock=0 */
        ret = aal_pmd_gpio_databit_mask_set(((1<<AAL_PMD_IO_0)|(1<<AAL_PMD_IO_1)|(1<<AAL_PMD_IO_2)|(1<<AAL_PMD_IO_3)|
                                             (1<<AAL_PMD_IO_4)|(1<<AAL_PMD_IO_5)|(1<<AAL_PMD_IO_6)|(1<<AAL_PMD_IO_7)|(1<<AAL_PMD_CLK)), 0);
        CA_RET_VALUE_CHECK(ret);

        _aal_pmd_wait_half_clk();

        ret = aal_pmd_gpio_databit_get(AAL_PMD_ACK, &data);
        CA_RET_VALUE_CHECK(ret);

        ret = aal_pmd_gpio_databit_set(AAL_PMD_CLK, 1);
        CA_RET_VALUE_CHECK(ret);

        _aal_pmd_wait_half_clk();

        cnt++;
    }while((data == 0) && (cnt < TIMEOUT_CNT));

    if(cnt >= TIMEOUT_CNT)
    {
        return CA_E_BUSY;
    }

    return CA_E_OK;
}


ca_status_t aal_pmd_8bit_data_set(
    CA_IN ca_uint32_t     data
)
{
    ca_status_t ret = CA_E_OK;
    ca_uint32_t value;

    /* set data and clock=0 */
    value = ((data & 0x1) << AAL_PMD_IO_0) | (((data >> 1) & 0x1) << AAL_PMD_IO_1) | (((data >> 2) & 0x1) << AAL_PMD_IO_2) | (((data >> 3) & 0x1) << AAL_PMD_IO_3) | 
            (((data >> 4) & 0x1) << AAL_PMD_IO_4) | (((data >> 5) & 0x1) << AAL_PMD_IO_5) | (((data >> 6) & 0x1) << AAL_PMD_IO_6) | (((data >> 7) & 0x1) << AAL_PMD_IO_7);
    ret = aal_pmd_gpio_databit_mask_set(((1<<AAL_PMD_IO_0)|(1<<AAL_PMD_IO_1)|(1<<AAL_PMD_IO_2)|(1<<AAL_PMD_IO_3)|
                                         (1<<AAL_PMD_IO_4)|(1<<AAL_PMD_IO_5)|(1<<AAL_PMD_IO_6)|(1<<AAL_PMD_IO_7)|(1<<AAL_PMD_CLK)), value);

    _aal_pmd_wait_half_clk();

    /* set clock=1 */
    ret = aal_pmd_gpio_databit_set(AAL_PMD_CLK, 1);
    CA_RET_VALUE_CHECK(ret);

    _aal_pmd_wait_half_clk();

    return CA_E_OK;
}


ca_status_t aal_pmd_8bit_data_get(
    CA_OUT ca_uint32_t*     data
)
{
    ca_status_t ret = CA_E_OK, state = CA_E_BUSY;
    ca_uint32_t value;

    *data = 0;

    ret = aal_pmd_gpio_databit_set(AAL_PMD_CLK, 0);
    CA_RET_VALUE_CHECK(ret);

    _aal_pmd_wait_half_clk();

    ret = aal_pmd_gpio_databit_mask_get((1<<AAL_PMD_IO_0)|(1<<AAL_PMD_IO_1)|(1<<AAL_PMD_IO_2)|(1<<AAL_PMD_IO_3)|
                                        (1<<AAL_PMD_IO_4)|(1<<AAL_PMD_IO_5)|(1<<AAL_PMD_IO_6)|(1<<AAL_PMD_IO_7)|(1<<AAL_PMD_ACK), &value);
    CA_RET_VALUE_CHECK(ret);

    if((value>>AAL_PMD_ACK)&0x1)
    {
        *data = ((value>>AAL_PMD_IO_0)&0x1)|(((value>>AAL_PMD_IO_1)&0x1) << 1)|(((value>>AAL_PMD_IO_2)&0x1) << 2)|(((value>>AAL_PMD_IO_3)&0x1) << 3)|
                (((value>>AAL_PMD_IO_4)&0x1) << 4)|(((value>>AAL_PMD_IO_5)&0x1) << 5)|(((value>>AAL_PMD_IO_6)&0x1) << 6)|(((value>>AAL_PMD_IO_7)&0x1) << 7);
        state = CA_E_OK;
    }

    ret = aal_pmd_gpio_databit_set(AAL_PMD_CLK, 1);
    CA_RET_VALUE_CHECK(ret);

    _aal_pmd_wait_half_clk();

    if(state == CA_E_BUSY)
    {
        return CA_E_BUSY;
    }

    return CA_E_OK;
}


ca_uint32_t aal_pmd_8bit_mode_get(
    CA_IN ca_device_id_t    device_id,
    CA_IN ca_uint32_t       reg,
    CA_OUT ca_uint32_t      *data
)
{
    ca_status_t ret = CA_E_OK;
    ca_uint32_t value;
    ca_uint32_t cnt=0, pos=0;
    ca_uint32_t i;

    /* read command 0xf9 */
    value = 0xf9;
    ret = aal_pmd_8bit_data_set(value);
    CA_RET_VALUE_CHECK(ret);

    /* split 32bit reg to 4 8-bits */
    for(i=0; i<4; i++)
    {
        value = (reg >> (8*i)) & 0xff;
        ret = aal_pmd_8bit_data_set(value);
        CA_RET_VALUE_CHECK(ret);
    }
    
    /* read data */
    ret = aal_pmd_gpio_mode_mask_set((1<<AAL_PMD_IO_0)|(1<<AAL_PMD_IO_1)|(1<<AAL_PMD_IO_2)|(1<<AAL_PMD_IO_3)|
                                     (1<<AAL_PMD_IO_4)|(1<<AAL_PMD_IO_5)|(1<<AAL_PMD_IO_6)|(1<<AAL_PMD_IO_7), AAL_PMD_GPIO_INPUT);
    CA_RET_VALUE_CHECK(ret);

    *data = 0;
    do
    {
        ret = aal_pmd_8bit_data_get(&value);
        if(ret == CA_E_OK)
        {
            *data += (value&0xff) << (pos*8);
            pos++;
            if(pos == 4)
                break;
        }
        cnt++;
    }while(cnt < TIMEOUT_CNT);

    ret = aal_pmd_gpio_mode_mask_set((1<<AAL_PMD_IO_0)|(1<<AAL_PMD_IO_1)|(1<<AAL_PMD_IO_2)|(1<<AAL_PMD_IO_3)|
                                     (1<<AAL_PMD_IO_4)|(1<<AAL_PMD_IO_5)|(1<<AAL_PMD_IO_6)|(1<<AAL_PMD_IO_7), AAL_PMD_GPIO_OUTPUT);
    CA_RET_VALUE_CHECK(ret);

    if(cnt >= TIMEOUT_CNT)
        return CA_E_BUSY;

    return CA_E_OK;
}


ca_uint32_t aal_pmd_8bit_mode_set(
    CA_IN ca_device_id_t    device_id,
    CA_IN ca_uint32_t       reg,
    CA_IN ca_uint32_t       data
)
{
    ca_status_t ret = CA_E_OK;
    ca_uint32_t value;
    ca_uint32_t i;

    /* write command 0xfd */
    value = 0xfd;
    ret = aal_pmd_8bit_data_set(value);
    CA_RET_VALUE_CHECK(ret);

    /* split 32bit reg to 4 8-bits */
    for(i=0; i<4; i++)
    {
        value = (reg >> (8*i)) & 0xff;
        ret = aal_pmd_8bit_data_set(value);
        CA_RET_VALUE_CHECK(ret);
    }

    /* split 32bit data to 4 8-bits */
    for(i=0; i<4; i++)
    {
        value = (data >> (8*i)) & 0xff;
        ret = aal_pmd_8bit_data_set(value);
        CA_RET_VALUE_CHECK(ret);
    }

    return aal_pmd_8bit_ack_check();
}
#endif


ca_status_t aal_pmd_2bit_ack_check(void)
{
    ca_status_t ret = CA_E_OK;
    ca_uint32_t data;
    ca_uint32_t cnt=0;

    /* get until ack TRUE or timeout */
    do
    {
        /* set data and clock=0 */
        ret = aal_pmd_gpio_databit_mask_set(((1<<AAL_PMD_IO_0) | (1<<AAL_PMD_IO_1) | (1<<AAL_PMD_CLK)), 0);
        CA_RET_VALUE_CHECK(ret);

        _aal_pmd_wait_half_clk();

        ret = aal_pmd_gpio_databit_get(AAL_PMD_ACK, &data);
        CA_RET_VALUE_CHECK(ret);

        ret = aal_pmd_gpio_databit_set(AAL_PMD_CLK, 1);
        CA_RET_VALUE_CHECK(ret);

        _aal_pmd_wait_half_clk();

        cnt++;
    }while((data == 0) && (cnt < TIMEOUT_CNT));

    if(cnt >= TIMEOUT_CNT)
    {
        return CA_E_BUSY;
    }

    return CA_E_OK;
}


ca_status_t aal_pmd_2bit_data_set(
    CA_IN ca_uint32_t     data
)
{
    ca_status_t ret = CA_E_OK;
    ca_uint32_t value;

    /* set data and clock=0 */
    value = ((data & 0x1) << AAL_PMD_IO_0) | (((data >> 1) & 0x1) << AAL_PMD_IO_1);
    ret = aal_pmd_gpio_databit_mask_set(((1<<AAL_PMD_IO_0) | (1<<AAL_PMD_IO_1) | (1<<AAL_PMD_CLK)), value);

    _aal_pmd_wait_half_clk();

    /* set clock=1 */
    ret = aal_pmd_gpio_databit_set(AAL_PMD_CLK, 1);
    CA_RET_VALUE_CHECK(ret);

    _aal_pmd_wait_half_clk();

    return CA_E_OK;
}


ca_status_t aal_pmd_2bit_data_get(
    CA_OUT ca_uint32_t*     data
)
{
    ca_status_t ret = CA_E_OK, state = CA_E_BUSY;
    ca_uint32_t value;

    *data = 0;

    ret = aal_pmd_gpio_databit_mask_set(((1<<AAL_PMD_IO_0) | (1<<AAL_PMD_IO_1) | (1<<AAL_PMD_CLK)), 0);
    CA_RET_VALUE_CHECK(ret);

    _aal_pmd_wait_half_clk();

    ret = aal_pmd_gpio_databit_mask_get((1<<AAL_PMD_IO_1) | (1<<AAL_PMD_IO_0) | (1<<AAL_PMD_ACK), &value);
    CA_RET_VALUE_CHECK(ret);

    if((value>>AAL_PMD_ACK)&0x1)
    {
        *data = ((value>>AAL_PMD_IO_0)&0x1) | (((value>>AAL_PMD_IO_1)&0x1) << 1);
        state = CA_E_OK;
    }

    ret = aal_pmd_gpio_databit_set(AAL_PMD_CLK, 1);
    CA_RET_VALUE_CHECK(ret);

    _aal_pmd_wait_half_clk();

    if(state == CA_E_BUSY)
    {
        return CA_E_BUSY;
    }

    return CA_E_OK;
}


ca_uint32_t aal_pmd_2bit_mode_get(
    CA_IN ca_device_id_t    device_id,
    CA_IN ca_uint32_t       reg,
    CA_OUT ca_uint32_t      *data
)
{
    ca_status_t ret = CA_E_OK;
    ca_uint32_t value;
    ca_uint32_t cnt=0, pos=0;
    ca_uint32_t i;

    /* read command 0xf9 */
    for(i=0; i<4; i++)
    {
        value = (0xf9 >> (2*i)) & 0x3;
        ret = aal_pmd_2bit_data_set(value);
        CA_RET_VALUE_CHECK(ret);
    }

    /* split 32bit reg to 16 2-bits */
    for(i=0; i<16; i++)
    {
        value = (reg >> (2*i)) & 0x3;
        ret = aal_pmd_2bit_data_set(value);
        CA_RET_VALUE_CHECK(ret);
    }
    
    /* read data */
    ret = aal_pmd_gpio_mode_mask_set((1<<AAL_PMD_IO_0)|(1<<AAL_PMD_IO_1), AAL_PMD_GPIO_INPUT);
    CA_RET_VALUE_CHECK(ret);

    *data = 0;
    do
    {
        ret = aal_pmd_2bit_data_get(&value);
        if(ret == CA_E_OK)
        {
            *data += (value&0x3) << (pos*2);
            pos++;
            if(pos == 16)
                break;
        }
        cnt++;
    }while(cnt < TIMEOUT_CNT);

    ret = aal_pmd_gpio_mode_mask_set((1<<AAL_PMD_IO_0)|(1<<AAL_PMD_IO_1), AAL_PMD_GPIO_OUTPUT);
    CA_RET_VALUE_CHECK(ret);

    if(cnt >= TIMEOUT_CNT)
        return CA_E_BUSY;

    return CA_E_OK;
}


ca_uint32_t aal_pmd_2bit_mode_set(
    CA_IN ca_device_id_t    device_id,
    CA_IN ca_uint32_t       reg,
    CA_IN ca_uint32_t       data
)
{
    ca_status_t ret = CA_E_OK;
    ca_uint32_t value;
    ca_uint32_t i;

    /* write command 0xfd */
    for(i=0; i<4; i++)
    {
        value = (0xfd >> (2*i)) & 0x3;
        ret = aal_pmd_2bit_data_set(value);
        CA_RET_VALUE_CHECK(ret);
    }

    /* split 32bit reg to 16 2-bits */
    for(i=0; i<16; i++)
    {
        value = (reg >> (2*i)) & 0x3;
        ret = aal_pmd_2bit_data_set(value);
        CA_RET_VALUE_CHECK(ret);
    }

    /* split 32bit data to 16 2-bits */
    for(i=0; i<16; i++)
    {
        value = (data >> (2*i)) & 0x3;
        ret = aal_pmd_2bit_data_set(value);
        CA_RET_VALUE_CHECK(ret);
    }

    return aal_pmd_2bit_ack_check();
}


ca_uint32_t aal_pmd_reg_read(
    CA_IN ca_uint32_t       reg
)
{
    ca_status_t ret = CA_E_OK;
    ca_uint32_t value;

#if PMD_8BIT_MODE
    ret = aal_pmd_8bit_mode_get(0, reg, &value);
    if(ret != CA_E_OK)
    {
        ca_printf("%s:[%d] return %d!!\n", __FUNCTION__, __LINE__, ret);
        return 0;
    }
#else    
    ret = aal_pmd_2bit_mode_get(0, reg, &value);
    if(ret != CA_E_OK)
    {
        ca_printf("%s:[%d] return %d!!\n", __FUNCTION__, __LINE__, ret);
        return 0;
    }
#endif
    return value;
}


void aal_pmd_reg_write(
    CA_IN ca_uint32_t   data,
    CA_IN ca_uint32_t   reg
)
{
    ca_status_t ret = CA_E_OK;

#if PMD_8BIT_MODE
    ret = aal_pmd_8bit_mode_set(0, reg, data);
    if(ret != CA_E_OK)
    {
        ca_printf("%s:[%d] return %d!!\n", __FUNCTION__, __LINE__, ret);
        return ;
    }
#else
    ret = aal_pmd_2bit_mode_set(0, reg, data);
    if(ret != CA_E_OK)
    {
        ca_printf("%s:[%d] return %d!!\n", __FUNCTION__, __LINE__, ret);
        return ;
    }
#endif
    return ;
}

#ifdef __KERNEL__
EXPORT_SYMBOL(aal_pmd_init);
EXPORT_SYMBOL(aal_pmd_2bit_mode_get);
EXPORT_SYMBOL(aal_pmd_2bit_mode_set);
EXPORT_SYMBOL(aal_pmd_reg_read);
EXPORT_SYMBOL(aal_pmd_reg_write);
#endif

