#include <systemd/sd-bus.h>

#include "../trumpet.h"

static int bat_callback(sd_bus_message *m, void *data, sd_bus_error *err) {
    struct trumpet_state *s = data;
    
    sd_bus_message_skip(m, "s");
    sd_bus_message_enter_container(m, 'a', "{sv}");

    while (1) {
        const char *field;

        if (sd_bus_message_enter_container(m, 'e', "sv") <= 0)
            break;
        sd_bus_message_read(m, "s", &field);

        if (!strcmp(field, "Percentage")) {
            double pct = 0;
            sd_bus_message_enter_container(m, 'v', "d");
            sd_bus_message_read_basic(m, 'd', &pct);
            sd_bus_message_exit_container(m);
            s->bat_pct = pct;
        } else if (!strcmp(field, "State")) {
            // 1 = charging; 2 = discharging
            sd_bus_message_enter_container(m, 'v', "u");
            sd_bus_message_read_basic(m, 'u', &s->bat_state);
            sd_bus_message_exit_container(m);
        } else {
            sd_bus_message_skip(m, "v");
        }

        sd_bus_message_exit_container(m);
    }
    sd_bus_message_exit_container(m);

    s->last_level = s->level;

    if (s->bat_state == 1) {
        s->level = 0;
        s->last_level = 0;
        return 0;
    }

    if (s->bat_pct <= 5)
        s->level = 3;
    else if (s->bat_pct <= 10)
        s->level = 2;
    else if (s->bat_pct <= 20)
        s->level = 1;
    else
        s->level = 0;

    return 0;
}


void bat_init(trumpet_state_t *s) {
    // establish connection
    sd_bus_open_system(&s->bus);

    double pct = 0;

    // initial battery data
    sd_bus_get_property_trivial(s->bus, "org.freedesktop.UPower",
                                "/org/freedesktop/UPower/devices/DisplayDevice",
                                "org.freedesktop.UPower.Device",
                                "State", NULL, 'u', &s->bat_state);
    sd_bus_get_property_trivial(s->bus, "org.freedesktop.UPower",
                                "/org/freedesktop/UPower/devices/DisplayDevice",
                                "org.freedesktop.UPower.Device",
                                "Percentage", NULL, 'd', &pct);

    // cast pct to uint8
    s->bat_pct = pct;

    if (s->bat_state == 1) {
        s->last_level = 0;
        s->level = 0;
        return;
    } 

    if (s->bat_pct <= 5)
        s->level = 3;
    else if (s->bat_pct <= 10)
        s->level = 2;
    else if (s->bat_pct <= 20)
        s->level = 1;
    else
        s->level = 0;

    s->last_level = s->level;

    sd_bus_match_signal(s->bus, &s->bus_slot, "org.freedesktop.UPower", 
                        "/org/freedesktop/UPower/devices/DisplayDevice",
                        "org.freedesktop.DBus.Properties", "PropertiesChanged",
                        bat_callback, s);
}

void bat_destroy(trumpet_state_t *s) {
    if (s->bus_slot)
        sd_bus_slot_unref(s->bus_slot);
    if (s->bus)
        sd_bus_unref(s->bus);
}
