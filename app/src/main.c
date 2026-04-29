#include <stdio.h>
#include <zephyr/kernel.h>
#include <zephyr/drivers/gpio.h>

#include <zephyr/logging/log.h>
LOG_MODULE_REGISTER(main, LOG_LEVEL_DBG);

#define SLEEP_TIME_MS 1000

int main(void)
{
    while (1)
    {
        for (int i = 0; i < 10; i++)
        {
            // Simulate some work
            k_msleep(100);
        }
        LOG_DBG("Hello, world!");
        k_msleep(SLEEP_TIME_MS);
    }
    return 0;
}
