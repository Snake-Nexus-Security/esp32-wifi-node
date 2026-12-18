#pragma once

void ui_boot(void);
void ui_boot_ready(void);
void ui_dashboard(int online, int rssi,
                  int clients, int nat,
                  unsigned long heap,
                  unsigned long uptime,
                  const char *ip);
