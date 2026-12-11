/*
 * Copyright (c) 2025
 * Regis Rousseau
 * Univ Lyon, INSA Lyon, Inria, CITI, EA3720
 * SPDX-License-Identifier: Apache-2.0
 */

//  ========== includes ===================================================================
#include "app_eeprom.h"
#include <stdbool.h>

//  ========== app_eeprom_init ============================================================
int8_t app_eeprom_init(const struct device *dev)
{
	// check if the EEPROM device is ready
	if (!device_is_ready(dev)) {
		printk("%s: device is not ready\n", dev->name);
		return -1;
	}

	// erase the data storage partition
	int ret = flash_erase(dev, SPI_FLASH_OFFSET, SPI_FLASH_SECTOR_SIZE*SPI_FLASH_SECTOR_NB);
	if (ret != 0){
		printf("MX25R64 flash erase failed. error: %d\n", ret);
		return -1;
	} else {
		printk("MX25R64 flash erase succeeded\n");
	}	
	return 1;
}

//  ========== app_eeprom_write ===========================================================
// write data to EEPROM
int8_t app_eeprom_write(const struct device *dev, const uint8_t *data, size_t length)
{
    int ret = flash_write(dev, SPI_FLASH_OFFSET, data, length);
    if (ret != 0) {
        printk("error writing data. Error: %d\n", ret);
        return -1;
    }
    printk("successfully wrote %zu bytes to address 0x%X\n", length, SPI_FLASH_OFFSET);
    return 0;
}

//  ========== app_rom_read ===============================================================
// read data from EEPROM
int8_t app_eeprom_read(const struct device *dev, uint8_t *data, size_t length)
{
    int ret = flash_read(dev, SPI_FLASH_OFFSET, data, length);
    if (ret != 0) {
        printk("error reading data. Error: %d\n", ret);
        return -1;
    }
    printk("successfully read %zu bytes from address 0x%X\n", length, SPI_FLASH_OFFSET);
    return 0;
}

//  ======== app_rom_handler ==============================================================
int8_t app_eeprom_handler(const struct device *dev, int16_t value)
{
    // collect four successive averages, then test the flash once
    enum { TEST_COUNT = 4 };
    static uint8_t buffer[2 * TEST_COUNT] __aligned(4);
    static uint8_t read_buffer[sizeof(buffer)] __aligned(4);
    static uint8_t count;
    static bool finished;

    if (finished) {
        return 0;
    }

    buffer[2 * count] = (uint16_t)value >> 8;
    buffer[2 * count + 1] = (uint16_t)value & 0xFF;
    if (++count < TEST_COUNT) {
        return 0;
    }
    finished = true;

    // the sector was erased once by app_eeprom_init()
    if (app_eeprom_write(dev, buffer, sizeof(buffer)) != 0 ||
        app_eeprom_read(dev, read_buffer, sizeof(read_buffer)) != 0) {
        printk("MX25R64 test: FAIL (write/read error)\n");
        return -1;
    }

    bool passed = true;
    for (int i = 0; i < TEST_COUNT; i++) {
        int16_t expected = (int16_t)(((uint16_t)buffer[2 * i] << 8) |
                                     buffer[2 * i + 1]);
        int16_t actual = (int16_t)(((uint16_t)read_buffer[2 * i] << 8) |
                                   read_buffer[2 * i + 1]);
        bool match = (expected == actual);
        passed = passed && match;
        printk("Flash [%d]: written=%d mV, read=%d mV: %s\n",
               i, (int)expected, (int)actual, match ? "OK" : "FAIL");
    }
    printk("MX25R64 test: %s (4 averages, 8 bytes)\n",
           passed ? "PASS" : "FAIL");
    return passed ? 0 : -1;
}
