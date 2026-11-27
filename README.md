# MeshCore retransliatorius su DS18B20 temperatūros siuntimu

[![Kalba: Lietuvių](https://img.shields.io/badge/kalba-Lietuvių-green)](README.md)
[![Language: English](https://img.shields.io/badge/language-English-blue)](README_EN.md)

**Lietuvių** | [English](README_EN.md)

Ši modifikacija prideda **DS18B20 temperatūros matavimą** prie MeshCore `simple_repeater`, skirto **Seeed Studio XIAO ESP32S3 + Wio-SX1262** (`xiao_s3_wio`) arba **XIAO nRF52840 + Wio-SX1262** (`xiao_nrf52`). Retransliatorius išlaiko įprastas MeshCore funkcijas ir gali siųsti sukauptus matavimus:

- privačia šifruota žinute konkrečiam Companion pagal jo public key;
- į MeshCore kanalą, pvz `#temp`;
- abiem būdais vienu metu.

Siuntimo metodai pasirenkami `platformio.ini`, nustatant `1` arba `0`.

Vienu DATA laidu galima prijungti **1–4 DS18B20 jutiklius**; kiekvieno jutiklio duomenys siunčiami **atskira žinute**.

> [!IMPORTANT]
> Pakeitimai parengti pagal oficialų `meshcore-dev/MeshCore`, commit `75b04ef`, firmware `v1.18.0`. Naudojant kitą MeshCore versiją gali reikėti pakeitimus pritaikyti rankiniu būdu.

> [!NOTE]
> Kelių jutiklių palaikymas ir XIAO nRF52840 aplinka pridėti vėliau. Prieš naudojant juos reikia patikrinti savo aparatūroje.

## Turinys

- [Veikimas](#veikimas)
- [Aparatinė įranga ir prijungimas](#aparatinė-įranga-ir-prijungimas)
- [Diegimas](#diegimas)
- [Konfigūracija](#konfigūracija)
- [Siuntimo metodo pasirinkimas](#siuntimo-metodo-pasirinkimas)
- [Kompiliavimas ir įrašymas](#kompiliavimas-ir-įrašymas)
- [Companion ir kanalo paruošimas](#companion-ir-kanalo-paruošimas)
- [CLI komandos](#cli-komandos)
- [Serial diagnostika](#serial-diagnostika)
- [Pastabos](#pastabos)

## Veikimas

Pagal numatytąją konfigūraciją:

1. Pirmas matavimas atliekamas po **15 sekundžių** nuo įjungimo.
2. Temperatūra matuojama kas **10 minučių**.
3. Kas **60 minučių** sukauptos reikšmės sujungiamos į vieną žinutę (kiekvienam jutikliui atskirą, žr. [Keli jutikliai](#keli-jutikliai)):

```text
21.4;21.5;21.5;21.6;21.8;21.9
```

Jei matavimas nepavyksta, atitinkamoje pozicijoje įrašoma `ERR`:

```text
21.4;21.5;ERR;21.6;21.8;21.9
```

### Privati žinutė Companion

- Pirmas bandymas siunčiamas `flood`, jei kelias iki Companion dar nežinomas.
- Gavus ACK, įsimenamas kelias ir vėlesnės žinutės siunčiamos `direct`.
- ACK laukiama 30 s siunčiant `flood` arba 12 s siunčiant `direct`.
- Negavus ACK, kartojama iki 3 kartų. Nepavykus `direct`, kitas bandymas siunčiamas `flood`.

### Žinutė į kanalą

- Siunčiama kaip MeshCore `GRP_TXT` kanalo žinutė.
- Naudojamas kanalas `#temp` ir jo bendras raktas.
- Kanalo žinutė siunčiama `flood` režimu.
- Kanalo žinutėms ACK nelaukiamas.

Retransliatoriaus paketų persiuntimas, admin prisijungimas, CLI ir OTA lieka nepakitę.

## Keli jutikliai

Vienu 1-Wire laidu galima prijungti **1–4 DS18B20** jutiklius. Jų skaičius nustatomas `TEMP_SENSOR_COUNT` (numatyta `1`).

- Visi jutikliai jungiami lygiagrečiai: visi VDD į `3V3`, visi GND į `GND`, visi DQ į tą patį kontaktą. Pakanka **vieno** 4,7 kΩ rezistoriaus tarp DQ ir 3V3.
- Visi jutikliai matuojami vienu metu, tuo pačiu intervalu.
- Kiekvieno jutiklio duomenys siunčiami **atskira žinute** su savo žyme, pvz.:

```text
T1:21.4;21.5;21.5;21.6;21.8;21.9
T2:19.8;19.9;19.9;20.0;20.1;20.1
T3:5.2;5.1;5.1;5.0;5.0;4.9
```

- Žinutės siunčiamos paeiliui, tarp jų daroma `TEMP_MSG_GAP_MS` (numatyta 4 s) pauzė. Siunčiant privačią žinutę, kita siunčiama tik gavus ankstesnės ACK arba išnaudojus visus bandymus.
- Žymės keičiamos per `TEMP_SENSOR1_LABEL`, `TEMP_SENSOR2_LABEL` ir t. t. Kai `TEMP_SENSOR_COUNT=1`, naudojamas `TEMP_MSG_PREFIX`.
- `temp` komanda parodo paskutines visų jutiklių reikšmes, pvz. `jut:3/3 pask:21.50/19.80/ERR buf:4 siunt.po:1800s`.

### Jutiklių tvarka

Jutikliai `T1`, `T2`, `T3` priskiriami pagal radimo laide eilę, o jų ROM adresai išspausdinami Serial žurnale. Jei vėliau vienas jutiklis neatsako, jo vieta išlieka ir rodoma `ERR`, o kiti nesikeičia. Tačiau po perkrovimo eilė gali pasikeisti.

Kad `T1` visada būtų tas pats fizinis jutiklis, nukopijuokite adresus iš žurnalo į `platformio.ini`:

```ini
-D TEMP_SENSOR_COUNT=3
-D TEMP_SENSOR1_ADDR='"28FF641E8D3C0479"'
-D TEMP_SENSOR2_ADDR='"28AA1B2C3D4E5F60"'
-D TEMP_SENSOR3_ADDR='"28BB7788990011AA"'
```

## Aparatinė įranga ir prijungimas

### Reikalinga įranga

- Seeed Studio XIAO ESP32S3 arba XIAO nRF52840;
- Wio-SX1262;
- DS18B20 temperatūros jutiklis (arba keli, žr. [Keli jutikliai](#keli-jutikliai));
- 4,7 kΩ pull-up rezistorius.

### DS18B20 prijungimas

| DS18B20 laidas | XIAO ESP32S3 | XIAO nRF52840 |
|---|---|---|
| VDD, raudonas | `3V3` | `3V3` |
| GND, juodas | `GND` | `GND` |
| DQ / DATA, geltonas | `D1`, GPIO2 | `D0` |

Tarp **DQ ir 3V3** būtinas **4,7 kΩ** pull-up rezistorius. Naudokite trijų laidų jungimą. Parazitinis dviejų laidų maitinimas nepalaikomas.

Jei pasirenkamas kitas kontaktas, ESP32S3 plokštėje `DS18B20_PIN` turi būti nurodytas kaip GPIO numeris, o ne `Dx` žymėjimas.

XIAO nRF52840 plokštėje naudokite `-D DS18B20_PIN=D0`. Kontaktai D1–D5 ir D8–D10 užimti Wio-SX1262, o D6/D7 `platformio.ini` nustatyti kaip I2C. Prieš litavimą patikrinkite `variants/xiao_nrf52/variant.h`.

## Diegimas

### 1. Atsisiųskite MeshCore

```bash
git clone https://github.com/meshcore-dev/MeshCore.git
cd MeshCore
git checkout 75b04ef
```

### 2. Nukopijuokite modifikuotus failus

| Failas | Paskirtis |
|---|---|
| `examples/simple_repeater/TempReporter.h` | DS18B20 nuskaitymas, matavimų buferis ir laikmačiai |
| `examples/simple_repeater/MyMesh.h` | Temperatūros modulio aprašai ir siuntimo metodų pasirinkimas |
| `examples/simple_repeater/MyMesh.cpp` | DM, kanalo, ACK, pakartojimų ir CLI logika |
| `variants/xiao_s3_wio/platformio.ini` | Aplinka `Xiao_S3_WIO_repeater_temp` (ESP32S3) |
| `variants/xiao_nrf52/platformio.ini` | Aplinka `Xiao_nrf52_repeater_temp` (nRF52840) |

Failus nukopijuokite į tas pačias vietas MeshCore projekto kataloge. `TempReporter.h`, `MyMesh.h` ir `MyMesh.cpp` yra bendri abiem plokštėms, skiriasi tik `platformio.ini`.

## Konfigūracija

Atidarykite savo plokštės `platformio.ini`:

```text
variants/xiao_s3_wio/platformio.ini    (ESP32S3)
variants/xiao_nrf52/platformio.ini     (nRF52840)
```

Naudojama aplinka:

```ini
[env:Xiao_S3_WIO_repeater_temp]        ; ESP32S3
[env:Xiao_nrf52_repeater_temp]         ; nRF52840
```

Pagrindinis konfigūracijos pavyzdys:

```ini
-D WITH_TEMP_REPORT=1

; 1 = įjungta, 0 = išjungta
-D TEMP_SEND_DM=1
-D TEMP_SEND_CHANNEL=1

; Privati žinutė Companion
-D TEMP_DEST_NAME='"Kompaniono Vardas"'
-D TEMP_DEST_PUBKEY='"<64 simbolių Companion public key>"'

; MeshCore kanalas
-D TEMP_CHANNEL_NAME='"#temp"'
-D TEMP_CHANNEL_KEY='"<#temp public key>"'

; DS18B20 ir intervalai
-D DS18B20_PIN=2                ; nRF52840: D0
-D TEMP_SENSOR_COUNT=1          ; 1..4 jutikliai
-D TEMP_SAMPLE_MIN=10
-D TEMP_REPORT_MIN=60
-D TEMP_FIRST_SAMPLE_SEC=15
-D TEMP_DECIMALS=1
-D TEMP_MAX_ATTEMPTS=3
```

> [!CAUTION]
> Jei saugykla vieša, prieš publikavimą įvertinkite, ar norite joje laikyti tikrą Companion public key, kanalo raktą ir `ADMIN_PASSWORD`. Slaptus ar privačius parametrus galima laikyti atskirame neviešinamame PlatformIO konfigūracijos faile.

### Nustatymų lentelė

| Define | Numatyta reikšmė | Paskirtis |
|---|---:|---|
| `WITH_TEMP_REPORT` | nėra | Įjungia temperatūros funkcionalumą |
| `TEMP_SEND_DM` | `1` | Įjungia arba išjungia privačią žinutę Companion |
| `TEMP_SEND_CHANNEL` | `1` | Įjungia arba išjungia siuntimą į kanalą |
| `TEMP_DEST_PUBKEY` | privalomas, kai DM=`1` | Companion public key, 64 hex simboliai |
| `TEMP_DEST_NAME` | `companion` | Gavėjo vardas Serial žurnale |
| `TEMP_CHANNEL_NAME` | `#temp` | Kanalo pavadinimas |
| `TEMP_CHANNEL_KEY` | privalomas, kai kanalas=`1` | 32 hex simbolių kanalo raktas |
| `DS18B20_PIN` | `2` | DS18B20 GPIO numeris (ESP32S3) arba kontakto žymė (nRF52840, pvz. `D0`) |
| `TEMP_SENSOR_COUNT` | `1` | Jutiklių skaičius, nuo 1 iki 4 |
| `TEMP_SENSOR1_LABEL` … `TEMP_SENSOR4_LABEL` | `T1:` … `T4:` | Žinutės pradžia kiekvienam jutikliui (kai jutiklių daugiau nei 1) |
| `TEMP_SENSOR1_ADDR` … `TEMP_SENSOR4_ADDR` | nenurodyta | Neprivalomas fiksuotas jutiklio ROM adresas, 16 hex simbolių |
| `TEMP_MSG_GAP_MS` | `4000` | Pauzė tarp skirtingų jutiklių žinučių, ms |
| `TEMP_MSG_MAX_LEN` | `120` | Didžiausias vienos žinutės teksto ilgis |
| `TEMP_SAMPLE_MIN` | `10` | Matavimo intervalas minutėmis |
| `TEMP_REPORT_MIN` | `60` | Ataskaitos siuntimo intervalas minutėmis |
| `TEMP_FIRST_SAMPLE_SEC` | `15` | Pirmo matavimo delsa sekundėmis |
| `TEMP_DECIMALS` | `1` | Skaitmenų po kablelio skaičius |
| `TEMP_MSG_PREFIX` | tuščias | Papildomas tekstas žinutės pradžioje (tik kai `TEMP_SENSOR_COUNT=1`) |
| `TEMP_ERR_TEXT` | `ERR` | Nepavykusio matavimo žymė |
| `TEMP_MAX_ATTEMPTS` | `3` | DM siuntimo bandymų skaičius, nuo 1 iki 4 |
| `TEMP_ACK_TIMEOUT_FLOOD_MS` | `30000` | ACK laukimas po `flood`, ms |
| `TEMP_ACK_TIMEOUT_DIRECT_MS` | `12000` | ACK laukimas po `direct`, ms |

## Siuntimo metodo pasirinkimas

Keičiamos tik šios dvi `platformio.ini` eilutės:

```ini
-D TEMP_SEND_DM=1
-D TEMP_SEND_CHANNEL=1
```

### Siųsti abiem būdais

```ini
-D TEMP_SEND_DM=1
-D TEMP_SEND_CHANNEL=1
```

### Siųsti tik į kanalą `#temp`

```ini
-D TEMP_SEND_DM=0
-D TEMP_SEND_CHANNEL=1
```

### Siųsti tik privačią žinutę Companion

```ini
-D TEMP_SEND_DM=1
-D TEMP_SEND_CHANNEL=0
```

### Abu metodai išjungti

Ši kombinacija neleidžiama:

```ini
-D TEMP_SEND_DM=0
-D TEMP_SEND_CHANNEL=0
```

Kompiliavimas bus sustabdytas su klaida:

```text
Bent vienas siuntimo metodas turi buti ijungtas
```

Kai metodas išjungtas, jo rakto parametrų trinti nereikia. Atitinkamas kodas kompiliavimo metu neįtraukiamas.

## Kompiliavimas ir įrašymas

### PlatformIO komandų eilutė

```bash
pio run -e Xiao_S3_WIO_repeater_temp
pio run -e Xiao_S3_WIO_repeater_temp -t upload
pio device monitor -b 115200
```

XIAO nRF52840:

```bash
pio run -e Xiao_nrf52_repeater_temp
pio run -e Xiao_nrf52_repeater_temp -t upload
```

### Visual Studio Code

1. Atidarykite projektą su PlatformIO.
2. Pasirinkite aplinką `env:Xiao_S3_WIO_repeater_temp` (arba `env:Xiao_nrf52_repeater_temp`).
3. Paleiskite **Build**.
4. Paleiskite **Upload**.
5. Serial diagnostikai naudokite **Monitor**, 115200 baud.

Jei XIAO nerodomas kaip prievadas, laikykite nuspaustą **BOOT**, prijunkite USB, atleiskite **BOOT** ir pakartokite įrašymą.

Jei plokštėje jau veikė MeshCore retransliatorius ir SPIFFS neištrintas, įrenginio raktas, nustatymai, ACL ir ID išlieka.

## Companion ir kanalo paruošimas

### Jei naudojama privati žinutė

Companion gali iššifruoti žinutę tik tada, kai retransliatorius yra jo kontaktų sąraše.

1. Išsiųskite retransliatoriaus advert.
2. MeshCore programėlėje patikrinkite **Contacts**.
3. Jei automatinis kontaktų pridėjimas išjungtas, pridėkite retransliatorių rankiniu būdu.
4. Sinchronizuokite retransliatoriaus laikrodį naudodami **Sync clock** arba CLI komandą:

```text
time <unix_epoch>
```

### Jei naudojamas kanalas

Companion ar kitas gavėjas turi turėti kanalą su tuo pačiu:

- pavadinimu `#temp`;
- kanalo raktu `xxxxxxxxx...xxxxxxx`.

Nesutampant kanalo raktui, žinutė nebus iššifruota. Kai jutiklių keli, kiekvieno žinutė kanale rodoma atskirai.

## CLI komandos

Komandos veikia per Serial ir nuotolinį admin CLI:

| Komanda | Veiksmas |
|---|---|
| `temp` | Parodo rastų jutiklių skaičių, paskutines visų jutiklių reikšmes, buferio dydį ir likusį laiką iki siuntimo |
| `temp send` | Nedelsiant išsiunčia sukauptą buferį (kiekvieno jutiklio atskira žinute) į visus įjungtus metodus |

Testavimui galima laikinai naudoti:

```ini
-D TEMP_SAMPLE_MIN=1
-D TEMP_REPORT_MIN=6
```

Tada ataskaita siunčiama kas 6 minutes ir paprastai turi 6 reikšmes.

Komanda `temp send` veikia tik kai buferyje jau yra bent vienas matavimas (pirmas matavimas atliekamas po `TEMP_FIRST_SAMPLE_SEC`). Kitaip gausite `Err - buferis tuscias`.

## Serial diagnostika

Paleidimo metu, kai įjungti abu metodai, turėtų būti matomos panašios eilutės:

```text
[TEMP] DM gavejas: Kompaniono Vardas (da1c3e9a...)
[TEMP] kanalas: #temp (xxx...xxxx), hash=XX
[TEMP] DS18B20 ant GPIO2, nustatyta jutikliu: 3
[TEMP] jutiklis 1 (T1:): 28FF641E8D3C0479
[TEMP] jutiklis 2 (T2:): 28AA1B2C3D4E5F60
[TEMP] jutiklis 3 (T3:): 28BB7788990011AA
[TEMP] rasta jutikliu laide: 3
[TEMP] matavimas #1: 1=21.44 2=19.80 3=ERR C
[TEMP] issiusta i kanala #temp: T1:21.4;21.5;21.5;21.6;21.8;21.9
[TEMP] siunciu (flood, bandymas 1/3) -> Kompaniono Vardas: T1:21.4;21.5;21.5;21.6;21.8;21.9
[TEMP] ACK gautas (bandymas 1) - zinute pristatyta
```

Kai DM išjungtas:

```text
[TEMP] DM siuntimas isjungtas (TEMP_SEND_DM=0)
```

Jei rodoma `rasta jutikliu laide: 0`, `jutiklis N ...: nerastas` arba reikšmė `ERR`, patikrinkite DS18B20 laidus, kontakto numerį ir 4,7 kΩ rezistorių. Dalis jutiklių gali būti nerasta, o likusieji toliau veiks.

## Pastabos

- **Energijos taupymas:** įjungus power saving, matavimai gali pasislinkti maždaug iki 30 s. Konversijos ir DM ACK laukimo metu įrenginys neužmiega.
- **Keli jutikliai ir DM:** kiekviena jutiklio žinutė siunčiama ir patvirtinama atskirai, todėl pilnai ataskaitai su 3 jutikliais prireikia daugiau eterio laiko. Kanalo žinutės nesiunčiamos vienu metu, o su `TEMP_MSG_GAP_MS` pauzėmis.
- **nRF52840:** `OneWire` naudoja bendrą (lėtesnį) GPIO kodą. Jei Serial žurnale visada `ERR`, pirmiausia patikrinkite laidus ir rezistorių. Jei nRF52 plokštė migdosi, matavimų laikas gali šiek tiek dreifuoti.
- **Nepristatyta DM:** po visų nesėkmingų bandymų žinutė atmetama. Kito ataskaitos intervalo metu siunčiami nauji duomenys.
- **Galimas DM dublis:** jei žinutė pristatyta, bet ACK nepasiekė retransliatoriaus, pakartotinis bandymas gali sukurti dublį.
- **Kanalo ACK nėra:** Serial įrašas apie išsiuntimą patvirtina paketo perdavimą į radijo siuntimo grandinę, bet ne konkretaus gavėjo gavimą.
- **MeshCore atnaujinimas:** naujesnėje versijoje failų struktūra ar metodų parašai gali būti pasikeitę, todėl pakeitimus gali reikėti sujungti rankiniu būdu.

## Licencija

Šiai modifikacijai taikykite pagrindinio MeshCore projekto licencijos sąlygas. Trečiųjų šalių bibliotekoms galioja jų pačių licencijos.
