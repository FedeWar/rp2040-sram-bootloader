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
 * Setup the SSI as standard SPI.
 */
BOOT_FUNC void setup_spi()
{
	ssi_hw->ssienr = 0;

	ssi_hw->baudr = 4;

	ssi_hw->ctrlr0 =
			(0 << SSI_CTRLR0_SCPH_LSB) | (0 << SSI_CTRLR0_SCPOL_LSB) |	// SPI mode 0
			(SSI_CTRLR0_TMOD_VALUE_EEPROM_READ << SSI_CTRLR0_TMOD_LSB) |// EEPROM mode
			(31 << SSI_CTRLR0_DFS_32_LSB) |								// 32 clocks per data frame
			(SSI_CTRLR0_SPI_FRF_VALUE_STD << SSI_CTRLR0_SPI_FRF_LSB);	// Standard SPI

	ssi_hw->spi_ctrlr0 = SSI_SPI_CTRLR0_RESET;
	ssi_hw->rxftlr = 8;
	ssi_hw->imr = SSI_IMR_RXOIM_BITS;

	ssi_hw->ssienr = 1;
}

} /* ssi */

/*
 * Precondition: flash must be configured for QSPI.
 */
BOOT_FUNC void setup_ssi()
{
	ssi::setup_spi();
}

#define ADDRESS_MASK 0xffffff

BOOT_FUNC void flash_read_data(const uint32_t addr, uint32_t* rx, const size_t count)
{
	// Sets the number of frames to copy (1 frame = 32 bits)
	const size_t frames = count / 4 - 1;
	ssi_hw->ctrlr1 = (frames << SSI_CTRLR1_NDF_LSB) & SSI_CTRLR1_NDF_BITS;

	// Push OPCODE + ADDRESS to TX FIFO
	ssi::write((0x03 << 24) | (addr & ADDRESS_MASK));
	
	// Wait for TX FIFO flush
	while(!ssi::is_txfifo_empty());
	
	// Receiving data
	while(ssi::is_busy())
	{
		if(ssi_hw->isr & SSI_ISR_RXOIS_BITS)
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
