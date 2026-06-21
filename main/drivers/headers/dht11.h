#ifndef DHT11_H
#define DHT11_H
#define dht11_sensor
#include <stdio.h>
#include <stdbool.h>
#include <stdint.h>
#include "freertos/FreeRTOS.h" 
#include "freertos/task.h"     
#include "rom/ets_sys.h"
typedef struct{
    uint8_t one_wire_pin;
    uint8_t raw_data[5];
    float relative_humidity;
    float temperature;
    bool initialized;
} dht11;

bool dht11_init(dht11 *dht11_instance);
void dht11_read(int limit, int delay, bool to_print);
#endif