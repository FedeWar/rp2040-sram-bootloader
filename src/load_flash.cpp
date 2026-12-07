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
			(7 << SSI_CTRLR0_DFS_32_LSB) |								// 8 clocks per data frame
			(SSI_CTRLR0_SPI_FRF_VALUE_STD << SSI_CTRLR0_SPI_FRF_LSB);	// Standard SPI

	ssi_hw->spi_ctrlr0 = SSI_SPI_CTRLR0_RESET;

	ssi_hw->ssienr = 1;
}

/*BOOT_FUNC void setup_qspi()
{
	// Disable SSI
	ssi_hw->ssienr = 0;

	// Max flash frequency = 133 MHz
	ssi_hw->baudr = 4;

	ssi_hw->ctrlr0 =
			(0 << SSI_CTRLR0_SCPH_LSB) | (0 << SSI_CTRLR0_SCPOL_LSB) |		// SPI mode 0
			(SSI_CTRLR0_TMOD_VALUE_TX_AND_RX << SSI_CTRLR0_TMOD_LSB) |	// EEPROM mode
			(31 << SSI_CTRLR0_DFS_32_LSB) |									// 32 clocks per data frame
			(SSI_CTRLR0_SPI_FRF_VALUE_STD << SSI_CTRLR0_SPI_FRF_LSB);		// QSPI

	ssi_hw->spi_ctrlr0 = SSI_SPI_CTRLR0_RESET;
	// §8.2.9 Fast Read Quad Output (6Bh)
	ssi_hw->spi_ctrlr0 =
			(SSI_SPI_CTRLR0_TRANS_TYPE_VALUE_1C1A << SSI_SPI_CTRLR0_TRANS_TYPE_LSB) |	// Standard SPI format
			(6 << SSI_SPI_CTRLR0_ADDR_L_LSB) |											// 6*4b = 24b address
			(SSI_SPI_CTRLR0_INST_L_VALUE_8B << SSI_SPI_CTRLR0_INST_L_LSB) |				// 8b instruction
			(8 << SSI_SPI_CTRLR0_WAIT_CYCLES_LSB) |										// 8 wait cycles
			(0x6b << SSI_SPI_CTRLR0_XIP_CMD_LSB);										// opcode 0x6b

	// Set interrupt
	ssi_hw->txftlr = 8;
	ssi_hw->rxftlr = 8;
	ssi_hw->imr = SSI_IMR_TXEIM_BITS | SSI_IMR_RXOIM_BITS;

	// Enable SSI
	ssi_hw->ssienr = 1;
}*/

} /* ssi */

/*
 * Precondition: flash must be configured for QSPI.
 */
BOOT_FUNC void setup_ssi()
{
	ssi::setup_spi();
}

#define ADDRESS_MASK ((1 << 24) - 1)

BOOT_FUNC void flash_read_data(uint32_t addr, uint8_t* rx, const size_t count)
{
	for(size_t i = 0; i < count; i++, addr++)
	{
		//ssi::write((0x03 << 24) | (addr & ADDRESS_MASK));
		ssi::write(0x03);
		ssi::write((addr >> 16) & 0xff);
		ssi::write((addr >> 8) & 0xff);
		ssi::write((addr >> 0) & 0xff);
		while(ssi::is_busy() || !ssi::is_txfifo_empty());
		rx[i] = ssi::read();
	}

	/*while(count > 0 || ssi::is_busy() || !ssi::is_txfifo_empty())
	{
		if((ssi_hw->isr & SSI_ISR_TXEIS_BITS) && (count > 0))
		{
			ssi::write(0);
			count -= 4;
		}

		if(ssi_hw->isr & SSI_ISR_RXOIS_BITS)
		{
			*rx = ssi::read();
			rx++;
		}
	}

	while(ssi::isn_rxfifo_empty())
	{
		*rx = ssi::read();
		rx++;
	}*/
}
