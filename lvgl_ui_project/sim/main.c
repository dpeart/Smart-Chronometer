/**
 * @file main.c
 *
 * PC simulator entry point for a UI exported from LVGL Pro: opens a window,
 * initializes the exported UI library and starts the LVGL loop.
 */

/* Built only by sim/CMakeLists.txt; lets a glob-based embedded build skip it. */
#ifdef LVGL_PRO_SIMULATOR_BUILD

#include "lvgl.h"
#include "hal.h"
#include "clock_driver.h"
#include "weather_driver.h"
#include "moon_driver.h"
#include "config_store.h"
#include "config_server.h"
#include "ha_driver.h"
#include "../screens/weather_home_gen.h"
#include "../screens/clock_home_gen.h"
// #include "../screens/components/weather_day_card_gen.h"
#include UI_HEADER   /* exported UI library: header, UI_INIT and size come from
                        project.xml via sim/CMakeLists.txt */

int main(void)
{
    lv_init();

    /* Before lv_lock(): the Windows driver's window thread needs the mutex. */
    hal_init(UI_WIDTH, UI_HEIGHT);

    /* Hold the LVGL mutex while building the UI: a no-op without an OS, but
     * required to stay off the Windows driver's render thread. */
    lv_lock();

    UI_INIT("A:");      /* "A:" = file-system drive for file-based assets */

    lv_screen_load(clock_home_create());

    /* Time comes from NTP packets on UDP port 12300 (see tools/ntp/send_ntp.ps1). */
    /* NULL uses this PC's time zone, so the clock follows whichever machine runs it. */
    clock_driver_init(NULL);

    /* Saved settings (location, Home Assistant), editable at
     * http://127.0.0.1:8080/ while the simulator runs. */
    config_store_init();
    config_server_start(CONFIG_SERVER_PORT);

    /* Forecast from Open-Meteo; refreshes every 15 minutes. */
    weather_driver_init();

    /* Home Assistant indoor and outdoor sensors for the clock face. */
    ha_driver_init();

    /* Moon phase and shadow, updated once a minute. */
    moon_driver_init();

    lv_unlock();

    while(1) {
        uint32_t idle_ms = lv_timer_handler();
        if(idle_ms == LV_NO_TIMER_READY) idle_ms = LV_DEF_REFR_PERIOD;
        lv_sleep_ms(idle_ms);
    }

    return 0;
}

#endif /*LVGL_PRO_SIMULATOR_BUILD*/