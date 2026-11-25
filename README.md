# MeshCore retransliatorius su DS18B20 temperatūros siuntimu

[![Kalba: Lietuvių](https://img.shields.io/badge/kalba-Lietuvių-green)](README.md)
[![Language: English](https://img.shields.io/badge/language-English-blue)](README_EN.md)

**Lietuvių** | [English](README_EN.md)

Ši modifikacija prideda **DS18B20 temperatūros matavimą** prie MeshCore `simple_repeater`, skirto **Seeed Studio XIAO ESP32S3 + Wio-SX1262** (`xiao_s3_wio`). Retransliatorius išlaiko įprastas MeshCore funkcijas ir gali siųsti sukauptus matavimus:

- privačia šifruota žinute konkrečiam Companion pagal jo public key;
- į MeshCore kanalą `#meshtemp`;
- abiem būdais vienu metu.

Siuntimo metodai pasirenkami `platformio.ini`, nustatant `1` arba `0`.

> [!IMPORTANT]
> Pakeitimai parengti pagal oficialų `meshcore-dev/MeshCore`, commit `75b04ef`, firmware `v1.18.0`. Naudojant kitą MeshCore versiją gali reikėti pakeitimus pritaikyti rankiniu būdu.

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
3. Kas **60 minučių** sukauptos reikšmės sujungiamos į vieną žinutę:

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
- Naudojamas kanalas `#meshtemp` ir jo bendras raktas.
- Kanalo žinutė siunčiama `flood` režimu.
- Kanalo žinutėms ACK nelaukiamas.

Retransliatoriaus paketų persiuntimas, admin prisijungimas, CLI ir OTA lieka nepakitę.

## Aparatinė įranga ir prijungimas

### Reikalinga įranga

- Seeed Studio XIAO ESP32S3;
- Wio-SX1262;
- DS18B20 temperatūros jutiklis;
- 4,7 kΩ pull-up rezistorius.

### DS18B20 prijungimas

| DS18B20 laidas | XIAO ESP32S3 kontaktas |
|---|---|
| VDD, raudonas | `3V3` |
| GND, juodas | `GND` |
| DQ / DATA, geltonas | `D1`, GPIO2 |

Tarp **DQ ir 3V3** būtinas **4,7 kΩ** pull-up rezistorius. Naudokite trijų laidų jungimą. Parazitinis dviejų laidų maitinimas nepalaikomas.

Jei pasirenkamas kitas kontaktas, `DS18B20_PIN` turi būti nurodytas kaip GPIO numeris, o ne `Dx` žymėjimas.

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
| `variants/xiao_s3_wio/platformio.ini` | Aplinka `Xiao_S3_WIO_repeater_temp` |

Failus nukopijuokite į tas pačias vietas MeshCore projekto kataloge.

## Konfigūracija

Atidarykite:

```text
variants/xiao_s3_wio/platformio.ini
```

Naudojama aplinka:

```ini
[env:Xiao_S3_WIO_repeater_temp]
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
-D TEMP_CHANNEL_NAME='"#meshtemp"'
-D TEMP_CHANNEL_KEY='"54340995a7d029cd85c6fc2f82bd6520"'

; DS18B20 ir intervalai
-D DS18B20_PIN=2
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
| `TEMP_CHANNEL_NAME` | `#meshtemp` | Kanalo pavadinimas |
| `TEMP_CHANNEL_KEY` | privalomas, kai kanalas=`1` | 32 hex simbolių kanalo raktas |
| `DS18B20_PIN` | `2` | DS18B20 GPIO numeris |
| `TEMP_SAMPLE_MIN` | `10` | Matavimo intervalas minutėmis |
| `TEMP_REPORT_MIN` | `60` | Ataskaitos siuntimo intervalas minutėmis |
| `TEMP_FIRST_SAMPLE_SEC` | `15` | Pirmo matavimo delsa sekundėmis |
| `TEMP_DECIMALS` | `1` | Skaitmenų po kablelio skaičius |
| `TEMP_MSG_PREFIX` | tuščias | Papildomas tekstas žinutės pradžioje |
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

### Siųsti tik į kanalą `#meshtemp`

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

### Visual Studio Code

1. Atidarykite projektą su PlatformIO.
2. Pasirinkite aplinką `env:Xiao_S3_WIO_repeater_temp`.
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

- pavadinimu `#meshtemp`;
- kanalo raktu `54340995a7d029cd85c6fc2f82bd6520`.

Nesutampant kanalo raktui, žinutė nebus iššifruota.

## CLI komandos

Komandos veikia per Serial ir nuotolinį admin CLI:

| Komanda | Veiksmas |
|---|---|
| `temp` | Parodo jutiklių skaičių, paskutinę reikšmę, buferį ir likusį laiką iki siuntimo |
| `temp send` | Nedelsiant išsiunčia sukauptą buferį į visus įjungtus metodus |

Testavimui galima laikinai naudoti:

```ini
-D TEMP_SAMPLE_MIN=1
-D TEMP_REPORT_MIN=6
```

Tada ataskaita siunčiama kas 6 minutes ir paprastai turi 6 reikšmes.

## Serial diagnostika

Paleidimo metu, kai įjungti abu metodai, turėtų būti matomos panašios eilutės:

```text
[TEMP] DM gavejas: Kompaniono Vardas (da1c3e9a...)
[TEMP] kanalas: #meshtemp (54340995a7d029cd85c6fc2f82bd6520), hash=XX
[TEMP] DS18B20 ant GPIO2, rasta jutikliu: 1
[TEMP] matavimas #1: 21.44 C
[TEMP] issiusta i kanala #meshtemp: 21.4;21.5;21.5;21.6;21.8;21.9
[TEMP] siunciu (flood, bandymas 1/3) -> Kompaniono Vardas: 21.4;21.5;21.5;21.6;21.8;21.9
[TEMP] ACK gautas (bandymas 1) - zinute pristatyta
```

Kai DM išjungtas:

```text
[TEMP] DM siuntimas isjungtas (TEMP_SEND_DM=0)
```

Jei rodoma `rasta jutikliu: 0` arba reikšmė `ERR`, patikrinkite DS18B20 laidus, GPIO numerį ir 4,7 kΩ rezistorių.

## Pastabos

- **Energijos taupymas:** įjungus power saving, matavimai gali pasislinkti maždaug iki 30 s. Konversijos ir DM ACK laukimo metu įrenginys neužmiega.
- **Nepristatyta DM:** po visų nesėkmingų bandymų žinutė atmetama. Kito ataskaitos intervalo metu siunčiami nauji duomenys.
- **Galimas DM dublis:** jei žinutė pristatyta, bet ACK nepasiekė retransliatoriaus, pakartotinis bandymas gali sukurti dublį.
- **Kanalo ACK nėra:** Serial įrašas apie išsiuntimą patvirtina paketo perdavimą į radijo siuntimo grandinę, bet ne konkretaus gavėjo gavimą.
- **MeshCore atnaujinimas:** naujesnėje versijoje failų struktūra ar metodų parašai gali būti pasikeitę, todėl pakeitimus gali reikėti sujungti rankiniu būdu.

## Licencija

Šiai modifikacijai taikykite pagrindinio MeshCore projekto licencijos sąlygas. Trečiųjų šalių bibliotekoms galioja jų pačių licencijos.
