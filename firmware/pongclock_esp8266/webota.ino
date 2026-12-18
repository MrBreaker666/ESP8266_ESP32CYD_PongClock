// Firmware bijwerken via de webpagina (OTA). Alleen met wachtwoord en geldig formulier.

static bool otaActive = false, otaDone = false;
static char otaError[80];

static void ota_fail(const char *why) {
  if (!otaError[0]) strlcpy(otaError, why, sizeof(otaError));
}

static void ota_fail_updater() {
  char t[60];
  snprintf(t, sizeof(t), "fout %d van de updater (verkeerd of beschadigd bestand?)", Update.getError());
  ota_fail(t);
}

static void upload_firmware() {
  HTTPUpload &up = web.upload();
  if (up.status == UPLOAD_FILE_START) {
    if (otaDone || !upload_allowed()) return;
    otaError[0] = 0;
    if (Update.isRunning()) Update.end();        // restant van een eerdere poging weggooien
    otaActive = false;
    if (!up.filename.endsWith(".bin")) { ota_fail("kies een .bin-bestand"); return; }
#if BOARD_TDECK
    if (plat_launcher()) { ota_fail("klok draait onder Launcher: bijwerken via Launcher (SD-kaart)"); return; }
#endif
    Serial.printf("update: %s\n", up.filename.c_str());
    mqtt_stop();
    cls();
    tiny_text(12, 3, "UPDATE");
    if (plat_update_begin()) otaActive = true;
    else ota_fail_updater();
  } else if (up.status == UPLOAD_FILE_WRITE) {
    if (!otaActive || otaError[0]) return;
    if (up.totalSize == 0) {                     // eerste stuk: hoort deze firmware bij dit board?
      const char *bad = plat_check_image(up.buf, up.currentSize);
      if (bad) { ota_fail(bad); Serial.printf("update geweigerd: %s\n", bad); return; }
    }
    if (Update.write(up.buf, up.currentSize) != up.currentSize) { ota_fail_updater(); return; }
#if BOARD_CYD
    size_t total = web.clientContentLength();   // ESP32: lengte van het hele verzoek (bestand + een paar honderd bytes formulier)
#else
    size_t total = up.contentLength;
#endif
    if (total) {                                 // voortgangsbalk
      int w = (int)((uint64_t)(up.totalSize + up.currentSize) * 48 / total);
      for (int x = 0; x < w && x <= X_MAX; x++)
        if (!get_shadowram(x, 12)) { plot(x, 11, 1); plot(x, 12, 1); }
    }
    ht1632_keepalive();
  } else if (up.status == UPLOAD_FILE_END) {
    if (!otaActive || otaError[0]) return;
    if (Update.end(true)) otaDone = true;
    else ota_fail_updater();
    otaActive = false;
  } else if (up.status == UPLOAD_FILE_ABORTED) {
    if (otaDone) { request_restart(); return; }  // alles was al binnen: toch toepassen
    if (!otaActive && !otaError[0]) return;
    Update.end();                                // onvolledig: weggooien
    otaActive = false;
    pendingRefresh = true;
    mqtt_reconfigure();
  }
}

static void post_update() {
  if (!web_guard(true)) return;
  if (otaDone) {
    result_page("Update gelukt. De klok start opnieuw op; wacht ongeveer een halve minuut.", false);
    delay(500);
    web.client().stop();
    ESP.restart();
    return;
  }
  if (otaActive) { Update.end(); otaActive = false; }
  char msg[130];
  snprintf(msg, sizeof(msg), "Update mislukt: %s. De oude versie blijft staan.", otaError[0] ? otaError : "geen bestand ontvangen");
  otaError[0] = 0;
  result_page(msg, true);
  pendingRefresh = true;
  mqtt_reconfigure();
}
