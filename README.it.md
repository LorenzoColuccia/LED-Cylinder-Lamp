# Lampada LED cilindrica 8×32

Lampada da scrivania stampata in 3D: una matrice flessibile **WS2812B 8×32** (256 LED) avvolta a cilindro e comandata da un **ESP32-C3 SuperMini**, con un tasto touch nascosto nel tappo e un'app web per il telefono (inglese / italiano).

🇬🇧 [English version](README.md)

![Effetti](docs/img/effects.png)

## Funzioni
- **21 effetti** che girano attorno al cilindro senza interruzioni: tinta unita, arcobaleno, spirale, respiro, fuoco, plasma, pioggia, scintille, lava, oceano, testo scorrevole, DNA, barbiere, acquario, gioco della vita, serpente, candela, aurora, fuochi d'artificio, timer, disegno.
- **App web** su `http://lampada.local`: luminosità, velocità (da 0,125× a 4×), colore (preimpostati più le barre tonalità e bianco ↔ colore), testo (con cuore `<3` e opzione arcobaleno), timer, disegno 32×8 con 4 salvataggi.
- **Touch sul tappo**: 1 tocco = acceso/spento · 2 tocchi = effetto successivo · 3 tocchi = timer · tieni premuto = luminosità.
- Impostazioni divise in **Generali** (lingua, Wi-Fi, fronte della lampada) e **Avanzate** (limite di corrente, potenza Wi-Fi, test orientamento, specchia, cablaggio, sensore touch, diagnostica, aggiornamento).
- Limite di corrente (2,5 A di default); scende da solo a **400 mA** quando la scheda è collegata a un computer.

## Collegamenti
![Schema](docs/img/wiring.png)

| Da | A | Note |
|---|---|---|
| Presa USB-C + (rosso) | Linea +5 V | Filo 0,5 mm² |
| Presa USB-C − (nero) | Linea GND | Filo 0,5 mm² |
| +5 V / GND | Matrice: 5V e GND del connettore d'ingresso (lato DIN) | Segui le scritte sui pad |
| +5 V / GND | Matrice: fili 5V/GND al centro | Alimentazione extra |
| Condensatore 1000 µF | Tra +5 V e GND, vicino alla matrice | Striscia "−" a GND |
| +5 V / GND | C3: pin 5V e GND | |
| C3 **GPIO4** | Resistenza 330 Ω → **DIN** matrice | Resistenza vicino alla matrice |
| C3 **3V3** | TTP223 VCC | 3,3 V, non 5 V |
| C3 GND | TTP223 GND | |
| C3 **GPIO3** | TTP223 SIG | |
| Matrice lato DOUT | non collegato | Isola i fili |

Level shifter 74AHCT125 solo se compaiono sfarfallii. Non collegare la C3 al computer mentre la lampada è alimentata dalla sua presa.

Guida completa (schema, caricamento firmware, primo avvio): [docs/wiring_it.html](docs/wiring_it.html)

## Firmware
- Prima volta: <https://espressif.github.io/esptool-js/>, indirizzo `0x0`, file [`bin/LampadaLED_completo.bin`](bin/LampadaLED_completo.bin).
- Aggiornamenti: app → *Impostazioni avanzate → Firmware* → [`bin/LampadaLED_aggiornamento.bin`](bin/LampadaLED_aggiornamento.bin).
- Primo avvio: rete `Lampada-LED`, password `lampada123`, poi inserisci il tuo Wi-Fi in *Impostazioni generali*.
- Compilazione: core esp32 3.x, FastLED ≥ 3.9, scheda ESP32C3 Dev Module, USB CDC On Boot attivo, Flash DIO, Partition Scheme *Minimal SPIFFS*.

## Licenza
MIT, vedi [LICENSE](LICENSE).
