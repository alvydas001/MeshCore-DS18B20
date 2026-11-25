#pragma once
/*
 * TempReporter.h  —  DS18B20 temperatūros kaupimas MeshCore repeateriui
 *
 * Kas 10 min (TEMP_SAMPLE_MIN) nuskaitoma DS18B20 temperatūra ir įrašoma į buferį.
 * Kas 60 min (TEMP_REPORT_MIN) buferio turinys sujungiamas kabliataškiais
 * ir atiduodamas MyMesh, kuris išsiunčia jį kaip privačią (DM) žinutę companion'ui.
 *
 * Šis failas nežino nieko apie mesh tinklą — tik jutiklis + buferis + laikmačiai.
 * Visas siuntimas / ACK / pakartojimai yra MyMesh.cpp.
 */

#include <Arduino.h>
#include <OneWire.h>
#include <DallasTemperature.h>

// ------------------------- Konfigūracija (keičiama per platformio.ini -D ...) -------------------------
#ifndef DS18B20_PIN
  #define DS18B20_PIN            2      // XIAO ESP32S3: D1 = GPIO2
#endif
#ifndef TEMP_SAMPLE_MIN
  #define TEMP_SAMPLE_MIN        10     // matavimo intervalas, min
#endif
#ifndef TEMP_REPORT_MIN
  #define TEMP_REPORT_MIN        60     // siuntimo intervalas, min
#endif
#ifndef TEMP_FIRST_SAMPLE_SEC
  #define TEMP_FIRST_SAMPLE_SEC  15     // pirmas matavimas po įjungimo, s
#endif
#ifndef TEMP_DECIMALS
  #define TEMP_DECIMALS          1      // skaičių po kablelio žinutėje
#endif
#ifndef TEMP_MSG_PREFIX
  #define TEMP_MSG_PREFIX        ""     // pvz. '"T:"' -> "T:21.5;21.6;..."
#endif
#ifndef TEMP_ERR_TEXT
  #define TEMP_ERR_TEXT          "ERR"  // įrašoma vietoj vertės, jei jutiklis neatsakė
#endif

#define TEMP_MAX_SAMPLES   ((TEMP_REPORT_MIN / TEMP_SAMPLE_MIN) + 2)   // atsarga
#define TEMP_CONVERT_MS    800          // 12-bit konversija trunka iki 750 ms

class TempReporter {
  OneWire _ow;
  DallasTemperature _ds;
  float _samples[TEMP_MAX_SAMPLES];
  uint8_t _count;
  unsigned long _next_sample;     // millis()
  unsigned long _next_report;     // millis()
  unsigned long _convert_ready;   // millis(), 0 = konversija nevyksta
  bool _report_ready;
  float _last_temp;
  uint8_t _num_devices;

  static bool passed(unsigned long t) { return (long)(millis() - t) >= 0; }

  void startConversion() {
    if (_ds.getDeviceCount() == 0) {   // jutiklis galėjo būti prijungtas vėliau
      _ds.begin();
      _ds.setResolution(12);
      _ds.setWaitForConversion(false);
      _num_devices = _ds.getDeviceCount();
    }
    _ds.requestTemperatures();         // neblokuojantis režimas
    _convert_ready = millis() + TEMP_CONVERT_MS;
    if (_convert_ready == 0) _convert_ready = 1;
  }

  void finishConversion() {
    _convert_ready = 0;
    float t = _ds.getTempCByIndex(0);
    if (t == DEVICE_DISCONNECTED_C || t < -55.0f || t > 125.0f || t == 85.0f) {
      // 85.0 = DS18B20 power-on reikšmė (konversija neįvyko)
      t = NAN;
    }
    _last_temp = t;
    if (_count < TEMP_MAX_SAMPLES) {
      _samples[_count++] = t;
    } else {  // apsauga: perstumiam, paliekam naujausias
      memmove(&_samples[0], &_samples[1], sizeof(float) * (TEMP_MAX_SAMPLES - 1));
      _samples[TEMP_MAX_SAMPLES - 1] = t;
    }
    Serial.printf("[TEMP] matavimas #%d: ", _count);
    if (isnan(t)) Serial.println(TEMP_ERR_TEXT); else Serial.printf("%.2f C\n", t);
  }

public:
  TempReporter() : _ow(DS18B20_PIN), _ds(&_ow), _count(0), _next_sample(0), _next_report(0),
                   _convert_ready(0), _report_ready(false), _last_temp(NAN), _num_devices(0) { }

  void begin() {
    _ds.begin();
    _ds.setResolution(12);
    _ds.setWaitForConversion(false);
    _num_devices = _ds.getDeviceCount();
    Serial.printf("[TEMP] DS18B20 ant GPIO%d, rasta jutikliu: %d\n", DS18B20_PIN, _num_devices);

    unsigned long now = millis();
    _next_sample = now + (unsigned long)TEMP_FIRST_SAMPLE_SEC * 1000UL;
    // pirma ataskaita — praėjus TEMP_REPORT_MIN nuo pirmo matavimo (t.y. 1 val.), su tuo, kas surinkta
    _next_report = _next_sample + (unsigned long)TEMP_REPORT_MIN * 60000UL - 5000UL;
  }

  // kviesti iš MyMesh::loop()
  void loop() {
    if (_convert_ready && passed(_convert_ready)) {
      finishConversion();
    }
    // ataskaitą ruošiam tik tada, kai nevyksta konversija (kad neprarastume matavimo).
    // Tikrinama PRIEŠ naują matavimą, kad 60-os min. matavimas patektų jau į kitą valandą.
    if (_convert_ready == 0 && passed(_next_report)) {
      _next_report += (unsigned long)TEMP_REPORT_MIN * 60000UL;
      if (_count > 0) _report_ready = true;
    }
    if (_convert_ready == 0 && passed(_next_sample)) {
      startConversion();
      _next_sample += (unsigned long)TEMP_SAMPLE_MIN * 60000UL;
    }
  }

  bool isBusy() const { return _convert_ready != 0; }   // nemiegoti konversijos metu
  bool hasReport() const { return _report_ready; }

  // suformuoja žinutę ir išvalo buferį. Grąžina teksto ilgį.
  int takeReport(char* dest, int dest_size) {
    int n = snprintf(dest, dest_size, "%s", TEMP_MSG_PREFIX);
    for (int i = 0; i < _count && n < dest_size - 1; i++) {
      if (i > 0) n += snprintf(&dest[n], dest_size - n, ";");
      if (isnan(_samples[i])) {
        n += snprintf(&dest[n], dest_size - n, "%s", TEMP_ERR_TEXT);
      } else {
        n += snprintf(&dest[n], dest_size - n, "%.*f", TEMP_DECIMALS, _samples[i]);
      }
    }
    if (n >= dest_size) n = dest_size - 1;
    _count = 0;
    _report_ready = false;
    return n;
  }

  // rankinis siuntimas per CLI ("temp send")
  void forceReport() { if (_count > 0) _report_ready = true; }

  // CLI: "temp" — būsenos santrauka
  void formatStatus(char* reply, int size) {
    int n = snprintf(reply, size, "jut:%d pask:", _num_devices);
    if (isnan(_last_temp)) n += snprintf(&reply[n], size - n, "%s", TEMP_ERR_TEXT);
    else n += snprintf(&reply[n], size - n, "%.2f", _last_temp);
    n += snprintf(&reply[n], size - n, " buf(%d):", _count);
    for (int i = 0; i < _count && n < size - 8; i++) {
      if (i > 0) n += snprintf(&reply[n], size - n, ";");
      if (isnan(_samples[i])) n += snprintf(&reply[n], size - n, "%s", TEMP_ERR_TEXT);
      else n += snprintf(&reply[n], size - n, "%.*f", TEMP_DECIMALS, _samples[i]);
    }
    long left = (long)(_next_report - millis()) / 1000;
    if (n < size - 16) snprintf(&reply[n], size - n, " siunt.po:%lds", left < 0 ? 0 : left);
  }
};
