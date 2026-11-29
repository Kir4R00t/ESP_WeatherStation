# ESP Weather Station

Projekt uczelniany stacji pogodowej dla **ESP32 DevKit z modułem ESP32-WROOM-32 i 4 MB flash**. Płytka mierzy temperaturę z przodu i z tyłu, wilgotność oraz ciśnienie. Wyniki można odczytać na ekranie OLED i w przeglądarce. Panel, wykres i dane przykładowe są zapisane w firmware i działają bez internetu.

## Pierwsze uruchomienie

1. Podłącz płytkę przewodem USB z transmisją danych. Gotowy [obraz dla ESP32](firmware/esp32dev.bin) zawiera bootloader, tablicę partycji i aplikację. Wgraj go od adresu **0x0**. Przy zainstalowanym narzędziu esptool wykonaj w katalogu repozytorium:

   ```sh
   python -m esptool --chip esp32 write_flash 0x0 firmware/esp32dev.bin
   ```

2. Po restarcie połącz telefon lub komputer z siecią **Stacja-ESP32**, używając hasła **pogoda32**. Otwórz [panel stacji](http://192.168.4.1/). Panel uruchomi się również na samej płytce ESP32. Brakujące pomiary oznacza kreską.
3. Aby sprawdzić tor pomiarowy po podłączeniu czujników, ogrzej jedną sondę dłonią. Po około 5 sekundach zmiana powinna być widoczna we właściwym polu na OLED i w otwartej karcie przeglądarki.

## Podłączenie modułów

Połącz masy wszystkich modułów z GND płytki. Użyj modułów pracujących z zasilaniem i sygnałami 3,3 V. Schemat z identycznymi pinami jest w [diagram.json](diagram.json).

| Moduł | Sygnał | GPIO ESP32 | Podłączenie |
| --- | --- | --- | --- |
| DS18B20 z przodu | DQ | 25 | Osobny rezystor 4,7 kΩ między DQ i 3V3 |
| DS18B20 z tyłu | DQ | 26 | Osobny rezystor 4,7 kΩ między DQ i 3V3 |
| DHT22, opcjonalny | DATA | 27 | Podciąganie 4,7 kΩ do 3V3, o ile nie ma go już na module |
| SSD1306 128×64, I²C | SDA / SCL | 21 / 22 | Adres `0x3C` |
| BMP180, opcjonalny | SDA / SCL | 21 / 22 | Wspólna magistrala z OLED, adres `0x77` |

Obie sondy DS18B20 podłącz trzema przewodami (VDD, GND, DQ). Osobne linie danych przypisują każdej sondzie jej położenie. Linie I²C wymagają podciągania do 3V3, które zwykle zapewniają moduły. Przypisania GPIO, adres OLED oraz ustawienia punktu dostępowego znajdziesz w [include/config.h](include/config.h).

## Własna sieć Wi-Fi i budowa ze źródeł

Aby stacja dołączyła do domowej sieci Wi-Fi 2,4 GHz, utwórz lokalny plik `include/wifi_secrets.h` i wpisz dane routera. Git pomija ten plik. Dane będą częścią zbudowanego przez Ciebie obrazu.

```cpp
#pragma once
constexpr char WIFI_SSID[] = "Nazwa sieci";
constexpr char WIFI_PASSWORD[] = "Hasło sieci";
```

Otwórz katalog projektu w VS Code z rozszerzeniem PlatformIO IDE. Użyj akcji **Upload** dla środowiska `esp32dev` lub wykonaj:

```sh
pio run -e esp32dev -t upload
pio device monitor -b 115200
```

Adres przydzielony przez router pojawi się na OLED i w monitorze portu szeregowego. Otwórz go na urządzeniu w tej samej sieci. Przy braku połączenia przez 15 sekund stacja uruchamia także własny punkt dostępowy. Przy pustej nazwie sieci uruchamia go od razu.

Sama kompilacja to `pio run -e esp32dev`. PlatformIO pobiera zależności przy pierwszej budowie i umieszcza wyniki w `.pio/build/esp32dev/`. Polecenie **Upload** wgrywa wszystkie wymagane segmenty. Plik `firmware.bin` z tego katalogu zawiera samą aplikację pod adres `0x10000`. Scalony obraz z katalogu `firmware/` wgrywa się pod `0x0`.

## Pomiary i dane przykładowe

- **Czujniki** aktualizują odczyty co około 5 sekund. ESP32 rozsyła je do otwartych paneli przez WebSocket. Przy przerwaniu połączenia panel ponawia je i korzysta z REST.
- **OLED** pokazuje obie temperatury, wilgotność, ciśnienie, przykładowe warunki pogodowe i adres stacji. Panel ma przełącznik trybu ciemnego i zapamiętuje wybór w przeglądarce.
- **Wykres 24-godzinny** pokazuje obie sondy. ESP32 zachowuje w RAM pierwszy odczyt z każdego pięciominutowego przedziału, do 288 próbek. Dane zbierają się również przy zamkniętej przeglądarce. Restart płytki rozpoczyna historię od nowa.
- **Pogoda, FoxESS i ZKM Gdynia** korzystają ze stałych danych w [src/mock_feeds.h](src/mock_feeds.h). Panel prezentuje aktualne warunki i 7 dni prognozy, moc i produkcję energii oraz przykładowe odjazdy z przystanku Dworzec Główny. Czasy odjazdów są częścią przykładowego rozkładu. Każda z tych odpowiedzi ma pole `"source":"mock"`.

## Interfejs stacji

| Metoda | Ścieżka | Odpowiedź |
| --- | --- | --- |
| GET | `/` | Panel w języku polskim |
| GET | `/api/sensors` | Ostatni pomiar. Pola `uptimeS`, `frontC`, `backC`, `humidityPct`, `pressureHpa`. Brak odczytu daje `null` |
| GET | `/api/history` | Bieżący czas pracy `uptimeS` i chronologiczna lista `samples`. Każdy punkt ma postać `[sekundyOdStartu, przód°C, tył°C]` |
| GET | `/api/weather` | Pogoda i 7 pozycji prognozy z przesunięciem dnia od 0 do 6 |
| GET | `/api/solar` | Moc w kW, energia dzienna i całkowita w kWh |
| GET | `/api/departures` | Przystanek, linie, kierunki i liczby minut do odjazdu |

HTTP działa na porcie 80. WebSocket pod `ws://<adres-płytki>:81/` wysyła JSON w formacie `/api/sensors` po połączeniu oraz po każdym pomiarze.

## Symulacja w Wokwi

Zbuduj wariant symulatora przez `pio run -e wokwi`. W VS Code z rozszerzeniem Wokwi wybierz z palety poleceń **Wokwi: Start Simulator**. Ten wariant łączy się z siecią `Wokwi-GUEST`. Przy włączonej bramie sieciowej Wokwi panel jest dostępny pod [localhost:8080](http://localhost:8080/), a port 8081 przenosi WebSocket. Kliknięcie czujnika w symulatorze pozwala zmienić jego odczyt. Konfiguracja portów i plików wynikowych jest w [wokwi.toml](wokwi.toml). [Dokumentacja Wokwi](https://docs.wokwi.com/vscode/project-config)
