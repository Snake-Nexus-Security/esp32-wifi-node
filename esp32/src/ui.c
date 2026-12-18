#include "ui.h"
#include "tft.h"
#include <stdio.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#define BLACK   0x0000
#define GREEN   0x07E0
#define CYAN    0x07FF
#define MAGENTA 0xF81F
#define WHITE   0xFFFF
#define RED     0xF800
#define DIM     0x0320
#define GREY    0x8410
#define DARK    0x0120

static void delay_ms(int ms)
{
    vTaskDelay(pdMS_TO_TICKS(ms));
}

static void frame(void)
{
    tft_rect(3,3,18,1,GREEN);
    tft_rect(3,3,1,18,GREEN);

    tft_rect(107,3,18,1,GREEN);
    tft_rect(124,3,1,18,GREEN);

    tft_rect(3,156,18,1,GREEN);
    tft_rect(3,139,1,18,GREEN);

    tft_rect(107,156,18,1,GREEN);
    tft_rect(124,139,1,18,GREEN);
}

static void progress(int percent)
{
    tft_rect(9,135,110,8,DIM);
    tft_rect(11,137,106,4,BLACK);

    int width = percent * 106 / 100;

    for (int x = 0; x < width; x += 4)
        tft_rect(11+x,137,3,4,GREEN);
}

void ui_boot(void)
{
    tft_fill(BLACK);
    frame();

    tft_text(13,10,"SYSTEM BOOT V0.3",CYAN,1);

    for (int i = 0; i < 5; i++) {
        tft_rect(6,24,116,49,BLACK);

        tft_text(8+i,29,"404",MAGENTA,6);
        tft_text(16-i,31,"404",CYAN,6);
        tft_text(11,27,"404",GREEN,6);

        tft_rect(7,40+i*4,114,2,BLACK);
        delay_ms(80);
    }

    tft_rect(6,24,116,49,BLACK);
    tft_text(10,28,"404",GREEN,6);

    tft_text(4,78,"SNAKENEXUS",GREEN,2);
    tft_text(46,94,"LAB",CYAN,2);

    tft_rect(9,110,110,1,DIM);

    tft_text(9,115,"DISPLAY READY",GREEN,1);
    tft_text(9,125,"NETWORK INIT...",CYAN,1);

    progress(25);
}

void ui_boot_ready(void)
{
    tft_rect(7,114,114,20,BLACK);

    tft_text(9,115,"CORE INITIALIZED",GREEN,1);
    tft_text(9,125,"WIFI STARTED",GREEN,1);

    for (int p = 25; p <= 100; p += 5) {
        progress(p);
        delay_ms(50);
    }

    tft_text(22,148,"ACCESS GRANTED",CYAN,1);
    delay_ms(1200);
}

void ui_dashboard(int online, int rssi,
                  int clients, int nat,
                  unsigned long heap,
                  unsigned long uptime,
                  const char *ip)
{
    static int first = 1;
    static int pulse = 0;
    char buf[32];

    unsigned short status = online ? GREEN : RED;

    if (first) {
        tft_fill(BLACK);
        frame();

        tft_text(8,8,"404",MAGENTA,2);
        tft_text(7,7,"404",GREEN,2);

        tft_text(47,7,"SNAKENEXUS",GREEN,1);
        tft_text(47,18,"LAB / NODE",CYAN,1);

        tft_rect(5,29,118,1,GREEN);
        tft_rect(5,82,118,1,DIM);
        tft_rect(5,135,118,1,DIM);

        tft_text(7,53,"SIGNAL STRENGTH",GREY,1);
        tft_text(7,88,"CONNECTED",CYAN,1);
        tft_text(76,88,"SECURITY",CYAN,1);
        tft_text(76,99,"WPA2",GREEN,1);

        first = 0;
    }

    /* Connection status */

    tft_rect(6,34,116,14,DARK);
    tft_rect(9,38,5,5,pulse ? status : GREY);

    tft_text(19,38,
        online ? "UPLINK ACTIVE" : "RECONNECTING",
        status,1);

    pulse = !pulse;

    /* Live RSSI */

    tft_rect(6,63,53,17,BLACK);

    if (online)
        snprintf(buf,sizeof(buf),"%d",rssi);
    else
        snprintf(buf,sizeof(buf),"--");

    tft_text(7,63,buf,status,2);
    tft_text(43,72,"DBM",status,1);

    int bars = online ? (rssi + 100) * 8 / 60 : 0;

    if (bars < 0) bars = 0;
    if (bars > 8) bars = 8;

    for (int i = 0; i < 8; i++) {
        int h = 4 + i*3;

        tft_rect(65+i*7,79-h,4,h,
            i < bars ? status : DIM);
    }

    /* Connected clients */

    tft_rect(7,99,62,15,BLACK);

    snprintf(buf,sizeof(buf),"%02d/04",clients);
    tft_text(7,99,buf,WHITE,2);

    /* NAT status */

    tft_rect(7,116,114,9,BLACK);

    tft_text(7,116,
        nat ? "NAT ACTIVE" : "NAT OFFLINE",
        nat ? GREEN : RED,1);

    /* Access point IP */

    tft_rect(7,126,114,8,BLACK);
    tft_text(7,126,ip,CYAN,1);

    /* Memory and uptime */

    tft_rect(7,139,114,16,BLACK);

    snprintf(buf,sizeof(buf),"RAM:%luK UP:%luS",
        heap/1024,uptime);

    tft_text(7,139,buf,CYAN,1);

    int memory = heap / 1024;
    int width = memory * 114 / 320;

    if (width > 114) width = 114;

    tft_rect(7,150,114,4,DIM);
    tft_rect(7,150,width,4,GREEN);
}
