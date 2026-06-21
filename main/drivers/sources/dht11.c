#include "dht11.h"
#include "rom/ets_sys.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "rom/ets_sys.h"
#include "driver/gpio.h"
#include <stdio.h>
#define address_set ((volatile uint32_t *)0x3FF44008)
#define address_clear ((volatile uint32_t *)0x3FF4400C)
#define address_read ((volatile uint32_t *)0x3FF4403C)
#define address_enable_set ((volatile uint32_t *)0x3FF44024)   // Output
#define address_enable_clear ((volatile uint32_t *)0x3FF44028) // Input
#define pin inner_dht->one_wire_pin
volatile uint64_t start_time = 0;
volatile uint64_t timer_duration = 0;

dht11 *inner_dht;

void toggle_pin(bool choice)
{
    if (choice)
    {
        *address_set = (1 << pin);
    }
    else
    {
        *address_clear = (1 << pin);
    }
}

void toggle_pin_mode(bool choice)
{ // True means output
    if (choice)
    {
        *address_enable_set = (1 << pin);
    }
    else
    {
        *address_enable_clear = (1 << pin);
    }
}

int read_pin()
{
    if (*address_read & (1 << pin))
    {
        return 1;
    }
    else
    {
        return 0;
    }
}

void response_wait(int expected, int64_t *result)
{
    int64_t current_time = esp_timer_get_time();
    start_time = 0;
    if (read_pin() != expected)
    {
        *result = 0;
        return;
    }

    if (read_pin() == expected)
    {
        start_time = current_time;
        while (read_pin() == expected)
        {
            current_time = esp_timer_get_time();
            if (current_time - start_time > 150)
            {

                *result = 0;
                return;
            }
        }
    }
    if (start_time > 0)
    {
        *result = current_time - start_time;
    }
}

bool dht11_init(dht11 *dht11_instance)
{
    inner_dht = dht11_instance;
    if (gpio_reset_pin(pin) != ESP_OK)
        return false;
    if (gpio_set_pull_mode(pin, GPIO_PULLUP_ONLY) != ESP_OK)
        return false;
    if (gpio_set_direction(pin, GPIO_MODE_INPUT) != ESP_OK)
        return false;
    return true;
}

bool dht_read_atomic()
{
    toggle_pin_mode(1);
    toggle_pin(0);
    ets_delay_us(20000);
    toggle_pin_mode(0);
    uint32_t timeout_counter = 0;
    static portMUX_TYPE mySpinlock = portMUX_INITIALIZER_UNLOCKED;

    taskENTER_CRITICAL(&mySpinlock);
    while (read_pin() == 0)
    {
        if (timeout_counter++ > 10000)
        {
            taskEXIT_CRITICAL(&mySpinlock);
            return false;
        }
    }
    timeout_counter = 0;
    while (read_pin() == 1)
    {
        if (timeout_counter++ > 10000)
        {
            taskEXIT_CRITICAL(&mySpinlock);
            return false;
        }
    }

    int64_t wait_duration = 0;
    response_wait(0, &wait_duration);
    if (wait_duration < 40 || wait_duration > 120)
    {
        taskEXIT_CRITICAL(&mySpinlock);
        return false;
    }

    response_wait(1, &wait_duration);
    if (wait_duration < 40 || wait_duration > 120)
    {
        taskEXIT_CRITICAL(&mySpinlock);
        return false;
    }
    for (int i = 0; i < 40; i++)
    {
        response_wait(0, &wait_duration);
        if (wait_duration == 0)
        {
            taskEXIT_CRITICAL(&mySpinlock);
            return false;
        }

        response_wait(1, &wait_duration);
        if (wait_duration == 0)
        {
            taskEXIT_CRITICAL(&mySpinlock);
            return false;
        }

        if (wait_duration > 45)
        {
            inner_dht->raw_data[i / 8] |= (1 << (7 - (i % 8)));
        }
    }
    taskEXIT_CRITICAL(&mySpinlock);
    uint8_t checksum = inner_dht->raw_data[0] +
                       inner_dht->raw_data[1] +
                       inner_dht->raw_data[2] +
                       inner_dht->raw_data[3];

    if (inner_dht->raw_data[4] != checksum)
    {
        return false;
    }
    inner_dht->relative_humidity = inner_dht->raw_data[0] + (inner_dht->raw_data[1] / 10.0);
    inner_dht->temperature = inner_dht->raw_data[2] + (inner_dht->raw_data[3] / 10.0);
    inner_dht->initialized = true;
    return true;
}

void dht11_read(int limit, int delay,bool toPrint)
{
    if (limit > 10000 || limit < 0)
    {
        while (1)
        {
            for (int i = 0; i < 5; i++)
            {
                inner_dht->raw_data[i] = 0;
            }
            if(toPrint){

                if (dht_read_atomic())
                {
                    printf("RH = %.1f %%\nTemp = %.1f C\n\n", inner_dht->relative_humidity, inner_dht->temperature);
                }
                else
                {
                    printf("Sensor read failed. Retrying...\n\n");
                }
            }
            vTaskDelay(pdMS_TO_TICKS(delay));
        }
    }
    else
    {
        for (int i = 0; i < limit; i++)
        {
            for (int j = 0; j < 5; j++)
            {
                inner_dht->raw_data[i] = 0;
            }
            if(toPrint){
                if(dht_read_atomic())
                {
                    printf("Reading [%d/%d]: RH = %.1f %%, Temp = %.1f C\n\n", i + 1, limit, inner_dht->relative_humidity, inner_dht->temperature);
                }
                else
                {
                    printf("Reading [%d/%d]: Failed.\n\n", i + 1, limit);
                }
            }
            vTaskDelay(pdMS_TO_TICKS(delay));
        }
    }
}