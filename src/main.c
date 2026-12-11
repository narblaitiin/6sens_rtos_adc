/*
 * Copyright (c) 2025
 * Regis Rousseau
 * Univ Lyon, INSA Lyon, Inria, CITI, EA3720
 * SPDX-License-Identifier: Apache-2.0
 */

//  ========== includes ===================================================================
#include "app_eeprom.h"
#include "app_adc.h"

#include <zephyr/kernel.h>
#include <zephyr/init.h>
#include <stdbool.h>
#include <stdio.h>

static int startup_trace(void)
{
    printk("BOOT: entering POST_KERNEL initialization\n");
    return 0;
}
SYS_INIT(startup_trace, POST_KERNEL, 0);

//  ========== interrupt sub-routine ======================================================
void geo_work_handler(struct k_work *work_geo)
{
	const struct device *rom_dev = DEVICE_DT_GET(SPI_FLASH_DEVICE);
	static int32_t average_mv_raw = 0;
	static int32_t average_mv = 0;
	static uint16_t count = 0;

	average_mv_raw += app_nrf52_get_adc();
	count++;

	if (count == 100) {
		average_mv = average_mv_raw / 100;
        printk("average on 100 samples: %d mV\n", average_mv);
		app_eeprom_handler(rom_dev, (int16_t)average_mv);
		average_mv_raw = 0;
        average_mv = 0;
        count = 0;
    }
}

K_WORK_DEFINE(geo_work, geo_work_handler);

void geo_timer_handler(struct k_timer *geo_dum)
{
	k_work_submit(&geo_work);
}
K_TIMER_DEFINE(geo_timer, geo_timer_handler, NULL);

// ========== main ========================================================================
int8_t main(void)
{
	// initialize ADC device
	int ret = app_nrf52_adc_init();
	if (ret != 1) {
		printk("failed to initialize ADC device\n");
		return 0;
	}

	// retrieve the EEPROM device
	const struct device *flash_dev = DEVICE_DT_GET(SPI_FLASH_DEVICE);
	ret = app_eeprom_init(flash_dev);
	if (ret != 1) {
		printk("failed to initialize QSPI Flash device\n");
		return 0;
	}

	printk("ADC nRF52 and QSPI Flash EEPROM Example\n");
	// start the timer to trigger the interrupt subroutine every 5 seconds
	k_timer_start(&geo_timer, K_NO_WAIT, K_MSEC(1));
	return 0;
}