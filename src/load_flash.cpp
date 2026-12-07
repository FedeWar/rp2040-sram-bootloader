/*
 * load_flash.cpp
 *
 *  Created on: 22 nov 2026
 *      Author: feder
 */
// Project
#include "load_flash.h"
// PICO
#include <hardware/regs/io_qspi.h>
#include <hardware/structs/ssi.h>

/* 24 bit mask */
#define ADDRESS_MASK 0xffffff

/* Fast Read Quad I/O opcode of W25Q128JV */
#define FAST_READ_QUAD_IO 0xeb

/* Fast Read Quad Output opcode */
#define FAST_READ_QUAD_OUT 0x6b

namespace ssi
{

BOOT_FUNC_INLINE void write(uint32_t d)
{
	ssi_hw->dr0 = d;
}

BOOT_FUNC_INLINE uint32_t read()
{
	return ssi_hw->dr0;
}

BOOT_FUNC_INLINE bool is_busy()
{
	return ssi_hw->sr & SSI_SR_BUSY_BITS;
}

BOOT_FUNC_INLINE bool is_txfifo_empty()
{
	return ssi_hw->sr & SSI_SR_TFE_BITS;
}

BOOT_FUNC_INLINE bool isn_rxfifo_empty()
{
	return ssi_hw->sr & SSI_SR_RFNE_BITS;
}

/*
 * Setup the SSI as Quad SPI.
 */
BOOT_FUNC void setup_qspi()
{
	// Disable SSI
	ssi_hw->ssienr = 0;

	// Max flash frequency for Quad read is 133 MHz
	ssi_hw->baudr = 2;

	ssi_hw->ctrlr0 =
			(0 << SSI_CTRLR0_SCPH_LSB) | (0 << SSI_CTRLR0_SCPOL_LSB) |		// SPI mode 0
			(SSI_CTRLR0_TMOD_VALUE_EEPROM_READ << SSI_CTRLR0_TMOD_LSB) |	// EEPROM mode
			(31 << SSI_CTRLR0_DFS_32_LSB) |									// 32 clocks per data frame
			(SSI_CTRLR0_SPI_FRF_VALUE_QUAD << SSI_CTRLR0_SPI_FRF_LSB);		// Quad SPI

	// COnfiguration according to Fast Read Quad Output needs (§8.2.9 of W25Q128JV)
	ssi_hw->spi_ctrlr0 =
			(SSI_SPI_CTRLR0_TRANS_TYPE_VALUE_1C1A << SSI_SPI_CTRLR0_TRANS_TYPE_LSB) |	// Command and address in SPI format
			(6 << SSI_SPI_CTRLR0_ADDR_L_LSB) |											// 6*4b = 24b address
			(SSI_SPI_CTRLR0_INST_L_VALUE_8B << SSI_SPI_CTRLR0_INST_L_LSB) |				// 8b instruction
			(8 << SSI_SPI_CTRLR0_WAIT_CYCLES_LSB) |										// 8 wait cycles
			(0 << SSI_SPI_CTRLR0_XIP_CMD_LSB);
}

} /* ssi */

/*
 * Precondition: flash must be configured for QSPI.
 */
BOOT_FUNC void setup_ssi()
{
	ssi::setup_qspi();
}

BOOT_FUNC void flash_read_data(const uint32_t addr, uint32_t* rx, const size_t count)
{
	// Disable SSI
	ssi_hw->ssienr = 0;
	
	// Sets the number of frames to copy (1 frame = 32 bits)
	const size_t frames = count / 4 - 1;
	ssi_hw->ctrlr1 = (frames << SSI_CTRLR1_NDF_LSB) & SSI_CTRLR1_NDF_BITS;
	
	// Enable SSI
	ssi_hw->ssienr = 1;

	// Push OPCODE + ADDRESS to TX FIFO
	ssi::write(FAST_READ_QUAD_OUT);
	ssi::write(addr & ADDRESS_MASK);
	
	// Wait for TX FIFO flush
	while(!ssi::is_txfifo_empty());
	
	// Receiving data
	while(ssi::is_busy())
	{
		if(ssi::isn_rxfifo_empty())
		{
			*rx = __builtin_bswap32(ssi::read());
			rx++;
		}
	}

	// Finished receiving, empty RX FIFO
	while(ssi::isn_rxfifo_empty())
	{
		*rx = __builtin_bswap32(ssi::read());
		rx++;
	}
}
