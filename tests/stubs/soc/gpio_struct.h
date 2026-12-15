// SPDX-License-Identifier: GPL-3.0-only
#pragma once
struct FakeGPIO {
    struct Route { int func_sel; } func_out_sel_cfg[40]{};
} GPIO;
