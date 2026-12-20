#pragma once
#include <Updater.h>
#include <eboot_command.h>

// No Update.end() on partial uploads, hash mismatches or aborted requests.
// A restart releases a rejected session without submitting an eboot command.
struct Transfer {
  bool active = false, complete = false, stock = false;
  uint32_t bytes = 0, expected = 0;
  const char* error = nullptr;
} transfer;

bool layoutOK() {
  extern uint32_t _FS_start, _FS_end;
  return ESP.getFlashChipRealSize() == 0x400000 && ESP.getFlashChipMode() == FM_DIO &&
         ESP.getSketchSize() > 8192 && ESP.getSketchSize() <= image::limit &&
         uintptr_t(&_FS_start) == 0x40300000 && uintptr_t(&_FS_end) == 0x405fa000;
}
void receiveImage(bool stock) {
  HTTPUpload& u = web.upload();
  if (!authorized() || rebootAt) return;
  if (u.status == UPLOAD_FILE_START) {
    if (transfer.active) {
      transfer.error = "Send one file only";
      return;
    }
    transfer = {};
    transfer.stock = stock;
    transfer.expected = web.header("X-Image-Bytes").toInt();
    if (u.name != "image" || !image::validSize(transfer.expected, stock) || !layoutOK()) {
      transfer.error = "Incompatible image size or board";
      return;
    }
    if (mqtt.connected()) mqttOffline();
    if (!Update.begin(transfer.expected, U_FLASH)) {
      transfer.error = "Cannot stage image";
      return;
    }
    transfer.active = true;
    if (!recovery) progressScreen(stock);
  } else if (u.status == UPLOAD_FILE_ABORTED) {
    if (transfer.active) {
      transfer.error = "Transfer interrupted";
      rebootAt = millis() + 1200;
    }
  } else if (transfer.active && !transfer.error && u.status == UPLOAD_FILE_WRITE) {
    if (u.currentSize > transfer.expected - transfer.bytes ||
        Update.write(u.buf, u.currentSize) != u.currentSize || Update.hasError()) {
      transfer.error = "Write failed";
      return;
    }
    transfer.bytes += u.currentSize;
    if (!recovery) panel.fillRect(20, 116, transfer.bytes * 200 / transfer.expected, 7, aqua);
  } else if (u.status == UPLOAD_FILE_END) {
    transfer.complete = transfer.active && u.totalSize == transfer.expected &&
                        transfer.bytes == transfer.expected &&
                        transfer.bytes == Update.progress() && !Update.hasError();
  }
}
void finishImage(bool stock) {
  if (!permit()) return;
  auto& t = transfer;
  const char* err = t.error;
  if (!err && (!t.active || !t.complete || t.stock != stock)) err = "Incomplete transfer";
  if (!err) {
    if (!recovery) label("Checking flash", 94, slate);
    const uint32_t base = image::stage(t.expected);
    err = image::check(t.expected, stock, [base](uint32_t offset, uint8_t* dst, size_t size) {
      yield();
      return ESP.flashRead(base + offset, (uint32_t*)dst, size);
    });
  }
  if (!err && stock && !erasePrefs()) err = "Could not clear Cove settings";
  if (!err && !Update.end(false)) err = "Updater refused this image";
  if (!err) {
    eboot_command plan{};
    if (eboot_command_read(&plan) != 0 || plan.action != ACTION_COPY_RAW ||
        plan.args[0] != image::stage(t.expected) || plan.args[1] != 0 ||
        plan.args[2] != t.expected) {
      eboot_command_clear();
      err = "Unexpected boot command";
    }
  }
  if (err) {
    web.send(422, "text/plain", String(err) + (t.active ? ". Restarting Cove." : ""));
    if (t.active) rebootAt = millis() + 1800;
    return;
  }
  web.send(200, "text/plain",
           stock ? "Stock verified. Keep power connected until SD Pro starts."
                 : "Verified. Keep power connected until Cove starts.");
  rebootAt = millis() + 1200;
}
