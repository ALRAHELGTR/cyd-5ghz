// Bruce module: show 5GHz networks received from an external ESP32-C5 over UART.
//
// CYD wiring:
//   CYD GPIO27 (RX) <- C5 GPIO5 (TX)
//   CYD GPIO22 (TX) -> C5 GPIO4 (RX)
//   GND <-> GND
//
// Protocol from the C5 (newline terminated):
//   SCAN:<n>
//   AP|<idx>|<rssi>|<ch>|<enc>|<ssid>
//   END

#include "core/display.h"
#include "core/mykeyboard.h"
#include <Arduino.h>
#include <globals.h>

#define EXT5G_RX 27
#define EXT5G_TX 22
#define EXT5G_BAUD 115200
#define EXT5G_MAX 20

static const char *encName(int e) {
    switch (e) {
        case 0: return "OPEN";
        case 2: return "WPA";
        case 3: return "WPA2";
        case 4: return "WPA/2";
        case 5: return "ENT";
        case 6: return "WPA3";
        case 7: return "WPA23";
        default: return "?";
    }
}

struct Ap5 {
    int rssi;
    int ch;
    int enc;
    String ssid;
};

void ext5g_setup() {
    HardwareSerial in(1);
    in.begin(EXT5G_BAUD, SERIAL_8N1, EXT5G_RX, EXT5G_TX);

    Ap5 aps[EXT5G_MAX];
    Ap5 tmp[EXT5G_MAX];
    int count = 0;
    int tmpCount = 0;
    unsigned long lastData = 0;
    bool haveData = false;
    bool dirty = true;
    String line = "";

    returnToMenu = false;
    tft.fillScreen(bruceConfig.bgColor);

    auto draw = [&]() {
        tft.fillScreen(bruceConfig.bgColor);
        tft.setTextSize(FP);
        tft.setTextColor(bruceConfig.priColor, bruceConfig.bgColor);
        tft.drawString("< BACK", 6, 2, 1);
        tft.drawString("5GHz (C5)", 64, 2, 1);
        tft.drawRightString(String(count), tftWidth - 6, 2, 1);
        tft.drawFastHLine(6, 14, tftWidth - 12, bruceConfig.priColor);

        if (!haveData) {
            tft.setTextColor(TFT_LIGHTGREY, bruceConfig.bgColor);
            tft.drawString("Waiting for C5...", 10, 30, 1);
            return;
        }
        if (count == 0) {
            tft.setTextColor(TFT_LIGHTGREY, bruceConfig.bgColor);
            tft.drawString("No 5GHz networks", 10, 30, 1);
            return;
        }
        int y = 20;
        for (int i = 0; i < count; i++) {
            if (y > tftHeight - 12) break;
            String s = aps[i].ssid;
            if (s.length() > 16) s = s.substring(0, 16);
            String row = String(aps[i].rssi) + " c" + String(aps[i].ch) + " " + s;
            tft.setTextColor(bruceConfig.priColor, bruceConfig.bgColor);
            tft.drawString(row, 6, y, 1);
            tft.drawRightString(encName(aps[i].enc), tftWidth - 6, y, 1);
            y += 12;
        }
    };

    auto handleLine = [&](String l) {
        l.trim();
        if (l.startsWith("SCAN:")) {
            tmpCount = 0;
        } else if (l.startsWith("AP|")) {
            int p1 = l.indexOf('|', 3);
            int p2 = l.indexOf('|', p1 + 1);
            int p3 = l.indexOf('|', p2 + 1);
            int p4 = l.indexOf('|', p3 + 1);
            if (p1 > 0 && p2 > 0 && p3 > 0 && p4 > 0 && tmpCount < EXT5G_MAX) {
                tmp[tmpCount].rssi = l.substring(p1 + 1, p2).toInt();
                tmp[tmpCount].ch = l.substring(p2 + 1, p3).toInt();
                tmp[tmpCount].enc = l.substring(p3 + 1, p4).toInt();
                tmp[tmpCount].ssid = l.substring(p4 + 1);
                tmpCount++;
            }
        } else if (l.startsWith("END")) {
            count = tmpCount;
            for (int i = 0; i < count; i++) aps[i] = tmp[i];
            haveData = true;
            dirty = true;
            lastData = millis();
        }
    };

    draw();
    while (!returnToMenu) {
        if (check(EscPress)) break;

        while (in.available()) {
            char c = in.read();
            if (c == '\n') {
                handleLine(line);
                line = "";
            } else if (c != '\r') {
                if (line.length() < 120) line += c;
            }
        }

        if (dirty) {
            draw();
            dirty = false;
        }
        delay(10);
    }

    in.end();
}
