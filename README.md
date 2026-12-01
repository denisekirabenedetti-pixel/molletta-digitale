# Molletta digitale

Una molletta per capelli con uno schermo che mostra "quello che penso": testo, colori e piccole icone, che si cambiano dal telefono via Wi-Fi. Progetto per principianti, basato su una scheda **LilyGO T-Display S3** (ESP32-S3 con schermo a colori da 1,9").

Ispirato al video di *meshtimes* su Instagram ("let's make a hair clip").

## Cosa fa

- Mostra un testo con colori di sfondo e di scrittura a scelta
- Testo scorrevole (lento, medio, veloce); se il testo è troppo lungo scorre da solo
- Icone disegnate: cuore, stella, faccina sorridente, triste e arrabbiata
- Controllo da telefono: la scheda crea una rete Wi-Fi tutta sua, quindi non serve il Wi-Fi di casa
- Ultimo testo e colori salvati anche dopo lo spegnimento

## Componenti

- LilyGO T-Display S3 (versione base, senza touch e senza AMOLED)
- Batteria LiPo 3,7 V 150 mAh (tipo 401730) con connettore JST 1,25 mm
- Clip a coccodrillo per capelli, colla trasparente (B-7000 o simile), anellini e charm per la decorazione
- Cavo USB-C che trasmetta anche i dati

**Attenzione alla batteria**: la scheda non ha protezione contro l'inversione di polarità. Prima di collegarla, controlla che il filo rosso corrisponda al simbolo + stampato accanto al connettore sulla scheda.

## Come installare

1. Installa [Arduino IDE](https://www.arduino.cc/en/software).
2. In Impostazioni, nel campo "Additional boards manager URLs" inserisci `https://raw.githubusercontent.com/espressif/arduino-esp32/gh-pages/package_esp32_index.json`.
3. Nel Gestore schede installa **esp32 by Espressif Systems, versione 2.0.14** (con le versioni 3.x la libreria dello schermo non funziona).
4. Scarica il [repository ufficiale di LilyGO per la T-Display S3](https://github.com/Xinyuan-LilyGO/T-Display-S3) e copia tutte le cartelle della sua cartella `lib` dentro la cartella `libraries` di Arduino (di solito `Documenti/Arduino/libraries`). Se Arduino propone di aggiornare TFT_eSPI, rispondi di no.
5. Apri `molletta/molletta.ino` e in Strumenti imposta: scheda **ESP32S3 Dev Module**, **USB CDC On Boot: Enabled**, CPU **240 MHz (WiFi)**, la porta giusta.
6. Premi Carica. Se non trova la scheda, scollega l'USB, tieni premuto **BOOT**, ricollega il cavo, rilascia BOOT e riprova (controlla anche la porta COM).

## Come si usa

1. Dal telefono collegati alla rete Wi-Fi **Molletta** (password `12345678`, modificabile nel codice).
2. Apri il browser su **192.168.4.1**.
3. Scrivi il testo, scegli i colori e premi "Mostra". Se il telefono dice che la rete non ha internet, resta collegato.

### Icone

Nel testo scrivi `:heart:`, `:star:`, `:smile:`, `:sad:`, `:angry:` oppure usa i pulsanti nella pagina. Anche le emoji corrispondenti della tastiera del telefono vengono convertite. Le emoticon semplici come `:)` o `<3` funzionano come testo normale.

### Limiti

- Il carattere integrato dello schermo supporta solo caratteri ASCII: le lettere accentate diventano lettere semplici (è → e) e le emoji non riconosciute vengono ignorate.
- Con la batteria da 150 mAh e lo schermo acceso l'autonomia è di poche ore.
- Quando la scheda va a batteria il pin 15 deve essere HIGH per accendere lo schermo (già gestito nel codice).
- Se il testo risulta capovolto, nel codice cambia `tft.setRotation(1)` in `3`.

## Idee per il futuro

- Carattere con lettere accentate e più icone
- Modalità con più frasi che si alternano
- Controllo via Bluetooth
- Spegnimento automatico dello schermo per risparmiare batteria

## Licenza

Da scegliere (per esempio MIT).
