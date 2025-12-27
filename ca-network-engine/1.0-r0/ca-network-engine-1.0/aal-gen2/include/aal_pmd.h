#ifndef __AAL_PMD_H__
#define __AAL_PMD_H__

#include "ca_types.h"


typedef enum aal_pmd_gpio_mode_e {
    AAL_PMD_GPIO_INPUT=0,
    AAL_PMD_GPIO_OUTPUT,
    AAL_PMD_GPIO_MODE_END
} aal_pmd_gpio_mode_t;


ca_status_t aal_pmd_init(
    ca_device_id_t     device_id
);


ca_uint32_t aal_pmd_2bit_mode_get(
    CA_IN ca_device_id_t    device_id,
    CA_IN ca_uint32_t       reg,
    CA_OUT ca_uint32_t      *data
);


ca_uint32_t aal_pmd_2bit_mode_set(
    CA_IN ca_device_id_t    device_id,
    CA_IN ca_uint32_t       reg,
    CA_IN ca_uint32_t       data
);


ca_uint32_t aal_pmd_reg_read(
    CA_IN ca_uint32_t       reg
);


void aal_pmd_reg_write(
    CA_IN ca_uint32_t   data,
    CA_IN ca_uint32_t   reg
);

#endif

