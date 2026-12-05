// NovaOS USB drive: shows the SD card to the PC as a removable disk (USB MSC).
// Needs the build option USB Mode = "USB-OTG (TinyUSB)" and a cable on the native USB port (GPIO19/20).
#pragma once

#if defined(ARDUINO_USB_MODE) && ARDUINO_USB_MODE == 0
#include "USB.h"
#include "USBMSC.h"
#define NV_HAS_MSC 1

static USBMSC msc;
static SemaphoreHandle_t sdLock = nullptr;
static volatile uint32_t mscR = 0, mscW = 0;
static uint32_t mscSS = 512;

static uint8_t mscSectorBuf[4096];
static int32_t mscRead(uint32_t lba, uint32_t offset, void *buf, uint32_t size) {
  if (!mscSS || mscSS > sizeof(mscSectorBuf)) return -1;
  uint8_t *out = (uint8_t *)buf;
  uint32_t done = 0;
  bool ok = true;
  xSemaphoreTake(sdLock, portMAX_DELAY);
  while (done < size && ok) {
    uint32_t pos = offset + done;
    uint32_t sector = pos / mscSS;
    uint32_t inSector = pos % mscSS;
    uint32_t chunk = min(size - done, mscSS - inSector);
    if (inSector == 0 && chunk == mscSS) ok = SD.readRAW(out + done, lba + sector);
    else if (SD.readRAW(mscSectorBuf, lba + sector)) memcpy(out + done, mscSectorBuf + inSector, chunk);
    else ok = false;
    done += ok ? chunk : 0;
  }
  xSemaphoreGive(sdLock);
  if (ok) mscR += (size + mscSS - 1) / mscSS;
  return ok ? (int32_t)size : -1;
}
static int32_t mscWrite(uint32_t lba, uint32_t offset, uint8_t *buf, uint32_t size) {
  if (!mscSS || mscSS > sizeof(mscSectorBuf)) return -1;
  uint32_t done = 0;
  bool ok = true;
  xSemaphoreTake(sdLock, portMAX_DELAY);
  while (done < size && ok) {
    uint32_t pos = offset + done;
    uint32_t sector = pos / mscSS;
    uint32_t inSector = pos % mscSS;
    uint32_t chunk = min(size - done, mscSS - inSector);
    if (inSector == 0 && chunk == mscSS) ok = SD.writeRAW(buf + done, lba + sector);
    else {
      ok = SD.readRAW(mscSectorBuf, lba + sector);
      if (ok) { memcpy(mscSectorBuf + inSector, buf + done, chunk); ok = SD.writeRAW(mscSectorBuf, lba + sector); }
    }
    done += ok ? chunk : 0;
  }
  xSemaphoreGive(sdLock);
  if (ok) mscW += (size + mscSS - 1) / mscSS;
  return ok ? (int32_t)size : -1;
}
static bool mscStartStop(uint8_t, bool, bool) { return true; }

void appUsbDrive() {
  if (!sdRemount()) { toast("No SD card"); return; }  // needs the real card, flash cannot be exported
  uint32_t ns = SD.numSectors();
  mscSS = SD.sectorSize();
  if (!ns || !mscSS) { toast("SD error"); return; }
  if (!sdLock) sdLock = xSemaphoreCreateMutex();
  if (!sdLock) { toast("No memory"); return; }
  // From here the PC owns the FAT. Firmware code (screenshots, logging) must not touch the card,
  // otherwise both sides write to the same filesystem and corrupt it. The app ends with a reboot.
  sdHostOwned = true;
  oledHold(false);
  USB.productName("NovaOS Drive");
  USB.manufacturerName("NovaOS");
  msc.vendorID("NovaOS");
  msc.productID("SD Card");
  msc.productRevision("1.0");
  msc.onRead(mscRead);
  msc.onWrite(mscWrite);
  msc.onStartStop(mscStartStop);
  msc.isWritable(true);
  msc.mediaPresent(true);
  msc.begin(ns, mscSS);
  USB.begin();
  blockHeld();
  uint32_t lastIo = 0, seen = 0;
  while (true) {
    inputPoll(); serialPoll(); ledTick();
    if (in.back) break;
    uint32_t io = mscR + mscW;
    if (io != seen) { seen = io; lastIo = millis(); }
    ledManual = millis() - lastIo < 120 && lastIo; ledManualVal = 255;
    cls(); uiBar("USB drive");
    tf(SW / 2, 20, C_ACC, 1, lgfx::top_center, "SD  %.1f GB", ns * (double)mscSS / 1e9);
    txt("native USB port to PC", SW / 2, 34, C_DIM, 1, lgfx::top_center);
    txt("D- GPIO19  D+ GPIO20", SW / 2, 45, C_DIM, 1, lgfx::top_center);
    txt(io ? "PC connected" : "waiting for PC", SW / 2, 62, io ? C_OK : C_WARN, 1, lgfx::top_center);
    tf(10, 78, C_TXT, 1, lgfx::top_left, "read  %u", (unsigned)mscR);
    tf(10, 90, C_TXT, 1, lgfx::top_left, "write %u", (unsigned)mscW);
    uiHint("eject on PC, hold click");
    xSemaphoreTake(sdLock, portMAX_DELAY);
    sprite.pushSprite(0, 0);
    xSemaphoreGive(sdLock);
    delay(40);
  }
  ledManual = false;
  toast("Rebooting", 400);
  ESP.restart();
}
#else
void appUsbDrive() { toast("needs USB-OTG build"); }
#endif
