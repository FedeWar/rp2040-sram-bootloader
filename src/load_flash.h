/*
 * load_flash.h
 *
 *  Created on: 22 nov 2026
 *      Author: feder
 */
#pragma once
// Project
#include "bootloader.h"
// C++
#include <cstdint>
#include <cstddef>

BOOT_FUNC void setup_ssi();
BOOT_FUNC void flash_read_data(const uint32_t addr, uint32_t* rx, const size_t count);
