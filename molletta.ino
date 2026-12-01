// Molletta digitale v2 - LilyGO T-Display S3
// Novita: testo scorrevole, icone (cuore, stella, facce) e velocita regolabile.
// La scheda crea la rete Wi-Fi "Molletta": collegati dal telefono,
// apri il browser su 192.168.4.1 e cambia testo, icone e colori.
//
// Icone: scrivi nel testo :heart: :star: :smile: :sad: :angry:
// oppure usa i pulsanti nella pagina. Anche le emoji della tastiera
// del telefono (cuore, stella, facce) vengono convertite in automatico.

#include <WiFi.h>
#include <WebServer.h>
#include <Preferences.h>
#include <TFT_eSPI.h>
#include <vector>

TFT_eSPI tft = TFT_eSPI();
TFT_eSprite spr = TFT_eSprite(&tft);  // "striscia" in cui disegno il testo, per evitare sfarfallii
WebServer server(80);
Preferences prefs;

// Valori di partenza (poi vengono salvati e restano anche dopo lo spegnimento)
String testo = "hello! :heart:";
String sfondo = "#ff9ee0";
String colTesto = "#000000";
bool scorri = false;
int velocita = 2;  // 1 lenta, 2 media, 3 veloce

const char* WIFI_NOME = "Molletta";
const char* WIFI_PASSWORD = "12345678";  // almeno 8 caratteri

const int LARGH = 320;       // larghezza schermo (con rotazione 1)
const int STRISCIA_H = 100;  // altezza della striscia
const int STRISCIA_Y = 35;   // posizione verticale della striscia
const int ICONA_W = 56;      // spazio occupato da un'icona

const uint16_t GIALLO = 0xFFE0;
const uint16_t ROSSO = 0xF800;
const uint16_t NERO = 0x0000;

const char* NOMI_ICONE[] = {"heart", "star", "smile", "sad", "angry"};
const int N_ICONE = 5;

// Pezzi in cui viene diviso il testo: o testo normale o un'icona
struct Seg {
  bool icona;
  int tipo;
  String s;
  int w;
};
std::vector<Seg> segs;
int totaleW = 0;
bool inScorrimento = false;
int offsetX = 0;
unsigned long ultimoFrame = 0;

// Emoji e lettere accentate -> versioni che lo schermo sa disegnare
const char* SOSTITUZIONI[][2] = {
  {"\xE2\x9D\xA4", ":heart:"},          // cuore
  {"\xE2\xAD\x90", ":star:"},           // stella
  {"\xF0\x9F\x8C\x9F", ":star:"},       // stella luminosa
  {"\xF0\x9F\x99\x82", ":smile:"},
  {"\xF0\x9F\x98\x8A", ":smile:"},
  {"\xF0\x9F\x98\x80", ":smile:"},
  {"\xF0\x9F\x98\x84", ":smile:"},
  {"\xF0\x9F\x98\xA2", ":sad:"},
  {"\xF0\x9F\x98\xAD", ":sad:"},
  {"\xF0\x9F\x98\x9E", ":sad:"},
  {"\xF0\x9F\x98\xA1", ":angry:"},
  {"\xF0\x9F\x98\xA0", ":angry:"},
  {"\xC3\xA0", "a"}, {"\xC3\xA8", "e"}, {"\xC3\xA9", "e"},
  {"\xC3\xAC", "i"}, {"\xC3\xB2", "o"}, {"\xC3\xB9", "u"},
  {"\xC3\x80", "A"}, {"\xC3\x88", "E"}, {"\xC3\x89", "E"},
  {"\xC3\x8C", "I"}, {"\xC3\x92", "O"}, {"\xC3\x99", "U"},
};

String pulisci(String s) {
  int n = sizeof(SOSTITUZIONI) / sizeof(SOSTITUZIONI[0]);
  for (int i = 0; i < n; i++) s.replace(SOSTITUZIONI[i][0], SOSTITUZIONI[i][1]);
  String out = "";
  for (unsigned int i = 0; i < s.length(); i++) {
    char c = s[i];
    if (c >= 32 && c <= 126) out += c;  // tengo solo i caratteri semplici
  }
  if (out.length() > 80) out = out.substring(0, 80);
  return out;
}

// Trasforma "#rrggbb" in un colore per lo schermo
uint16_t toColor(String hex) {
  long v = strtol(hex.c_str() + 1, NULL, 16);
  return tft.color565((v >> 16) & 0xFF, (v >> 8) & 0xFF, v & 0xFF);
}

bool coloreValido(String s) {
  if (s.length() != 7 || s[0] != '#') return false;
  for (int i = 1; i < 7; i++) {
    if (!isxdigit(s[i])) return false;
  }
  return true;
}

// Evita che apici e simboli rompano la pagina web
String esc(String s) {
  s.replace("&", "&amp;");
  s.replace("<", "&lt;");
  s.replace(">", "&gt;");
  s.replace("\"", "&quot;");
  return s;
}

// ---------- Disegno delle icone ----------

int ptx(int c, float angolo, float raggio) {
  return c + (int)(raggio * cos(angolo * DEG_TO_RAD));
}
int pty(int c, float angolo, float raggio) {
  return c + (int)(raggio * sin(angolo * DEG_TO_RAD));
}

void disegnaIcona(int tipo, int cx, int cy) {
  if (tipo == 0) {  // cuore
    spr.fillCircle(cx - 11, cy - 7, 13, ROSSO);
    spr.fillCircle(cx + 11, cy - 7, 13, ROSSO);
    spr.fillTriangle(cx - 23, cy - 1, cx + 23, cy - 1, cx, cy + 24, ROSSO);
  } else if (tipo == 1) {  // stella
    for (int i = 0; i < 5; i++) {
      float a1 = -90 + 72 * i;
      float a2 = a1 + 36;
      float a3 = a1 + 72;
      spr.fillTriangle(cx, cy, ptx(cx, a1, 25), pty(cy, a1, 25), ptx(cx, a2, 10), pty(cy, a2, 10), GIALLO);
      spr.fillTriangle(cx, cy, ptx(cx, a2, 10), pty(cy, a2, 10), ptx(cx, a3, 25), pty(cy, a3, 25), GIALLO);
    }
  } else {  // facce: 2 sorriso, 3 triste, 4 arrabbiata
    uint16_t colFaccia = (tipo == 4) ? ROSSO : GIALLO;
    spr.fillCircle(cx, cy, 24, colFaccia);
    spr.drawCircle(cx, cy, 24, NERO);
    spr.fillCircle(cx - 9, cy - 5, 3, NERO);
    spr.fillCircle(cx + 9, cy - 5, 3, NERO);
    if (tipo == 2) {  // bocca sorridente
      for (int a = 25; a <= 155; a += 10) spr.fillCircle(ptx(cx, a, 12), pty(cy + 2, a, 12), 2, NERO);
    } else {  // bocca triste o arrabbiata
      for (int a = 205; a <= 335; a += 10) spr.fillCircle(ptx(cx, a, 10), pty(cy + 16, a, 10), 2, NERO);
    }
    if (tipo == 4) {  // sopracciglia
      for (int k = 0; k < 3; k++) {
        spr.drawLine(cx - 15, cy - 15 + k, cx - 4, cy - 9 + k, NERO);
        spr.drawLine(cx + 15, cy - 15 + k, cx + 4, cy - 9 + k, NERO);
      }
    }
  }
}

// ---------- Testo diviso in pezzi ----------

int indiceIcona(String nome) {
  for (int i = 0; i < N_ICONE; i++) {
    if (nome == NOMI_ICONE[i]) return i;
  }
  return -1;
}

void aggiungiTesto(String s) {
  Seg g;
  g.icona = false;
  g.tipo = 0;
  g.s = s;
  g.w = spr.textWidth(s);
  segs.push_back(g);
  totaleW += g.w;
}

void aggiungiIcona(int tipo) {
  Seg g;
  g.icona = true;
  g.tipo = tipo;
  g.s = "";
  g.w = ICONA_W;
  segs.push_back(g);
  totaleW += g.w;
}

void analizzaTesto() {
  segs.clear();
  totaleW = 0;
  String buf = "";
  int pos = 0;
  int len = testo.length();
  while (pos < len) {
    if (testo[pos] == ':') {
      int fine = testo.indexOf(':', pos + 1);
      if (fine > pos + 1) {
        int t = indiceIcona(testo.substring(pos + 1, fine));
        if (t >= 0) {
          if (buf.length()) {
            aggiungiTesto(buf);
            buf = "";
          }
          aggiungiIcona(t);
          pos = fine + 1;
          continue;
        }
      }
    }
    buf += testo[pos];
    pos++;
  }
  if (buf.length()) aggiungiTesto(buf);
}

// Disegna un fotogramma con il testo che parte da x0
void fotogramma(int x0) {
  uint16_t bg = toColor(sfondo);
  spr.fillSprite(bg);
  spr.setTextColor(toColor(colTesto), bg);
  int x = x0;
  for (unsigned int i = 0; i < segs.size(); i++) {
    if (x + segs[i].w > 0 && x < LARGH) {
      if (segs[i].icona) disegnaIcona(segs[i].tipo, x + ICONA_W / 2, STRISCIA_H / 2);
      else spr.drawString(segs[i].s, x, STRISCIA_H / 2);
    }
    x += segs[i].w;
  }
  spr.pushSprite(0, STRISCIA_Y);
}

void disegna() {
  tft.fillScreen(toColor(sfondo));
  analizzaTesto();
  inScorrimento = scorri || totaleW > LARGH - 10;  // se non ci sta, scorre da solo
  offsetX = LARGH;
  if (!inScorrimento) fotogramma((LARGH - totaleW) / 2);
}

// ---------- Pagina web ----------

String pagina() {
  String h = R"HTML(<!DOCTYPE html><html><head><meta charset='utf-8'><meta name='viewport' content='width=device-width,initial-scale=1'><style>body{font-family:sans-serif;padding:20px;max-width:420px;margin:auto}input,select,button{width:100%;font-size:18px;margin:8px 0;padding:10px;box-sizing:border-box}input[type=color]{height:50px;padding:2px}input[type=checkbox]{width:auto;transform:scale(1.5);margin:12px}.ic{display:flex;gap:6px}.ic button{font-size:24px;padding:6px}</style><script>function add(t){var i=document.getElementById('t');i.value+=t;}</script></head><body><h2>Molletta</h2><form action='/set'>)HTML";
  h += "Testo<input id='t' name='t' maxlength='80' value=\"" + esc(testo) + "\">";
  h += R"HTML(<div class='ic'><button type='button' onclick="add(':heart:')">&#10084;&#65039;</button><button type='button' onclick="add(':star:')">&#11088;</button><button type='button' onclick="add(':smile:')">&#128578;</button><button type='button' onclick="add(':sad:')">&#128546;</button><button type='button' onclick="add(':angry:')">&#128545;</button></div>)HTML";
  h += "Colore sfondo<input type='color' name='bg' value='" + sfondo + "'>";
  h += "Colore testo<input type='color' name='fg' value='" + colTesto + "'>";
  h += "<label><input type='checkbox' name='sc' value='1'" + String(scorri ? " checked" : "") + "> Testo scorrevole</label>";
  h += "Velocita<select name='v'>";
  h += "<option value='1'" + String(velocita == 1 ? " selected" : "") + ">Lenta</option>";
  h += "<option value='2'" + String(velocita == 2 ? " selected" : "") + ">Media</option>";
  h += "<option value='3'" + String(velocita == 3 ? " selected" : "") + ">Veloce</option>";
  h += "</select><button type='submit'>Mostra</button></form></body></html>";
  return h;
}

void handleRoot() {
  server.send(200, "text/html", pagina());
}

void handleSet() {
  if (server.hasArg("t")) testo = pulisci(server.arg("t"));
  if (server.hasArg("bg") && coloreValido(server.arg("bg"))) sfondo = server.arg("bg");
  if (server.hasArg("fg") && coloreValido(server.arg("fg"))) colTesto = server.arg("fg");
  scorri = server.hasArg("sc");
  if (server.hasArg("v")) velocita = constrain(server.arg("v").toInt(), 1, 3);

  prefs.putString("t", testo);
  prefs.putString("bg", sfondo);
  prefs.putString("fg", colTesto);
  prefs.putBool("sc", scorri);
  prefs.putInt("v", velocita);

  disegna();
  server.sendHeader("Location", "/");
  server.send(303);
}

void setup() {
  // Serve per accendere lo schermo quando la scheda va a batteria
  pinMode(15, OUTPUT);
  digitalWrite(15, HIGH);

  tft.init();
  tft.setRotation(1);  // se il testo e' capovolto prova 3

  spr.createSprite(LARGH, STRISCIA_H);
  spr.setTextFont(4);
  spr.setTextSize(2);
  spr.setTextDatum(ML_DATUM);  // testo allineato a sinistra e centrato in verticale

  prefs.begin("molletta", false);
  testo = prefs.getString("t", testo);
  sfondo = prefs.getString("bg", sfondo);
  colTesto = prefs.getString("fg", colTesto);
  scorri = prefs.getBool("sc", scorri);
  velocita = prefs.getInt("v", velocita);

  WiFi.softAP(WIFI_NOME, WIFI_PASSWORD);

  server.on("/", handleRoot);
  server.on("/set", handleSet);
  server.begin();

  disegna();
}

void loop() {
  server.handleClient();

  if (inScorrimento && millis() - ultimoFrame > 30) {
    ultimoFrame = millis();
    fotogramma(offsetX);
    offsetX -= velocita * 2;
    if (offsetX < -totaleW) offsetX = LARGH;
  }
}
