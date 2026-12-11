# Code for 6Sens Project : test of MDBT50Q SoC ADC (AIN0 - P0.02) and MX25R64 Flash Memory (QSPI)

## Overview
This first code allows us to convert a voltage and digital values and adds processing to it:

 - take sample of sensor level (Analog-to-Digital), from filtering and ampliflying part of PCB (from geophone sensor to analog P0.02 of MDBT50Q)
 - calculate the average of 100 samples (1 sample every 1msec)
 - store 4 average values in an area of partitioned external QSPI flash memory MX25R64

This allows us to test the analog part of PCB (probe on TP301, TP302 and TP303), the internal ADC of the MDBT50Q and a cyvle of read/write of the external flash memory. The final goal will be to send the samples to a lorawan server and clear the memory location once a day or when it is full.

The version of Zephyr RTOS used is the version v4.3.

## Board used
Original MDBT50Q board, powered by battery/solar panel. (see 6sens_prj repository/hardware part, for more information.)

## Building and Running
The following commands clean build folder, build and flash the sample:

**Command to use**
````
west build -t pristine

west build -p always -b mdbt50q_lora_dev_v3 applications/nrf52840_rtos_adc

west -v flash --runner jlink