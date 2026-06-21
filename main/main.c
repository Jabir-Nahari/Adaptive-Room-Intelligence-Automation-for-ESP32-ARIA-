#include "dht11.h"
#include <stdbool.h>
#include <stdio.h>
void app_main()
{

    printf("Initializing ARIA Node...\n");
    dht11 myDHT11 =
    {
    .one_wire_pin = 14,
    .raw_data = {0, 0, 0, 0, 0},
    .relative_humidity = 0,
    .temperature = 0,
    .initialized = 0
};

    bool status = dht11_init(&myDHT11);
    printf("Status is: %s\n", status ? "TRUE" : "FALSE");

    dht11_read(1000000, 2000, true);
    



}
