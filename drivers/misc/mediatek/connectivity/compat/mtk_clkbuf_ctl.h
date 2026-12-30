/* SPDX-License-Identifier: GPL-2.0-only */
#pragma once

#define CLK_BUF_CONN	0

#ifndef KERNEL_clk_buf_ctrl
static inline int KERNEL_clk_buf_ctrl(int id, int onoff)
{
	return 0;
}
#endif
