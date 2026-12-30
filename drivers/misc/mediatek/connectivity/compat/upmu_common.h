/* SPDX-License-Identifier: GPL-2.0 */
#ifndef _COMPAT_UPMU_COMMON_H_
#define _COMPAT_UPMU_COMMON_H_

#define MT6358_LDO_VCN18_OP_EN		0
#define MT6358_LDO_VCN33_OP_EN		0
#define PMIC_RG_LDO_VCN28_HW0_OP_EN	0
#define PMIC_RG_LDO_VCN28_HW0_OP_CFG	0
#define PMIC_RG_LDO_VCN33_HW0_OP_EN	0
#define PMIC_RG_LDO_VCN33_HW0_OP_CFG	0

static inline void mt6351_upmu_set_rg_vcn33_on_ctrl(unsigned int val)
{
}

#endif /* _COMPAT_UPMU_COMMON_H_ */
