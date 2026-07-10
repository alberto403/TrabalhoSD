/*
  Controle de 6 servos via WiFi - Arduino Uno R4 WiFi
  Interface (HTML/CSS/JS + modelo 3D estilo MG90) fica em webpage.h
  e e servida pelo proprio Arduino. Acesse pelo Safari do iPhone
  no endereco IP impresso no Serial Monitor apos conectar ao WiFi.

  Ligacoes: servos nas saidas PWM ~3, ~5, ~6, ~9, ~10, ~11.
  ATENCAO: alimente os servos com fonte externa 5V (nao pelo 5V do
  Arduino) e uniforme o GND entre a fonte e o Arduino.
*/

#include <WiFiS3.h>
#include <Servo.h>
#include <EEPROM.h>
#include <ArduinoJson.h>
#include "webpage.h"

// ---------- Configuracao da rede ----------
// Usados so na primeira vez, se nunca tiver sido configurado pelo modo de
// configuracao (tela de WiFi que aparece quando o Arduino nao consegue
// conectar). Depois disso, o SSID/senha reais ficam salvos na EEPROM.
const char* DEFAULT_WIFI_SSID = "iPhone de Alberto";
const char* DEFAULT_WIFI_PASSWORD = "51736310";

String wifiSsid;
String wifiPass;
bool inSetupMode = false;
bool pendingReset = false;
unsigned long resetAtMs = 0;

// ---------- Configuracao dos servos ----------
const int NUM_SERVOS = 6;
// Pinos PWM validos no Uno R4; SERVO_PINS e mutavel pois cada slot pode ser
// remapeado para outro pino PWM pela tela de configuracao da interface.
const int ALLOWED_PINS[NUM_SERVOS] = {3, 5, 6, 9, 10, 11};
int SERVO_PINS[NUM_SERVOS] = {3, 5, 6, 9, 10, 11};

// ---------- Layout do armazenamento em EEPROM (config de servos + WiFi + caminhos) ----------
const int SERVOS_OFFSET = 0;
const int SERVOS_REGION_SIZE = 1024; // reservado para a config dos 6 servos
const int WIFI_OFFSET = SERVOS_OFFSET + 2 + SERVOS_REGION_SIZE;
const int WIFI_REGION_SIZE = 150; // reservado pro JSON {"ssid":"...","pass":"..."}
const int PATHS_OFFSET = WIFI_OFFSET + 2 + WIFI_REGION_SIZE;

// Faixa de pulso usada pelo Servo.write() por baixo dos panos; escrevendo em
// microssegundos diretamente ganhamos resolucao bem mais fina que 1 grau.
const int MIN_PULSE_US = 544;
const int MAX_PULSE_US = 2400;

Servo servos[NUM_SERVOS];
float currentAngle[NUM_SERVOS];
float targetAngle[NUM_SERVOS];
float speedDegPerSec[NUM_SERVOS];

// Limites de curso configuraveis por servo (protege servos com curso
// mecanico menor que 0-180 de forcar contra o batente).
float minAngle[NUM_SERVOS];
float maxAngle[NUM_SERVOS];

unsigned long lastUpdateMs = 0;

// ---------- Reproducao nativa de caminhos/execucoes (sem depender do WiFi
// a cada passo -- a API so manda "toque X" e o Arduino conduz sozinho) ----------
const int MAX_STEPS_PER_PATH = 20;
const int MAX_EXEC_ITEMS = 12;

struct StepDef {
  bool isWait;
  char mode;               // 'a' absoluto ou 'r' relativo (so pra move)
  float value;
  float speed;
  unsigned long duration;  // ms, so pra wait
};

struct ExecItem {
  bool isDelay;
  unsigned long delayMs;
  char pathId[12];
};

struct SlotPlayback {
  bool active;

  StepDef steps[MAX_STEPS_PER_PATH];
  int numSteps;
  int stepIndex;
  int direction; // 1 ou -1 (usado no modo ida-e-volta)

  char repeatMode;      // 'n' nenhuma, 'l' repetir, 'p' ida-e-volta
  bool repeatInfinite;
  int repeatsRemaining;

  bool isExecution;
  ExecItem execItems[MAX_EXEC_ITEMS];
  int numExecItems;
  int execIndex;
  bool execRepeat;

  bool waitingStep;
  bool waitingRamp;
  unsigned long waitUntil;
};

SlotPlayback playback[NUM_SERVOS];

WiFiServer server(80);

// Converte um angulo (0-180) na largura de pulso em microssegundos que o
// Servo.writeMicroseconds() espera. Escrever direto em microssegundos (em
// vez de usar Servo.write(), que so aceita inteiros de 0-180) da uma
// resolucao de movimento bem mais fina.
int angleToMicroseconds(float angle) {
  return MIN_PULSE_US + (int)round((angle / 180.0) * (MAX_PULSE_US - MIN_PULSE_US));
}

// Roda uma vez ao ligar/reiniciar: centraliza os servos, tenta conectar no
// WiFi salvo e, se falhar, entra no modo de configuracao (hotspot proprio).
void setup() {
  Serial.begin(115200);
  unsigned long serialWait = millis() + 3000;
  while (!Serial && millis() < serialWait) { /* aguarda um pouco o monitor abrir */ }

  for (int i = 0; i < NUM_SERVOS; i++) {
    servos[i].attach(SERVO_PINS[i]);
    currentAngle[i] = 0.0;
    targetAngle[i] = 0.0;
    speedDegPerSec[i] = 60.0;
    minAngle[i] = 0.0;
    maxAngle[i] = 180.0;
    servos[i].writeMicroseconds(angleToMicroseconds(currentAngle[i]));
  }

  loadWifiCredentials();
  bool connected = connectWiFi(wifiSsid, wifiPass);
  if (connected) {
    inSetupMode = false;
  } else {
    startSetupAP();
    inSetupMode = true;
  }

  server.begin();
  lastUpdateMs = millis();
}

// Loop principal: avanca a rampa de movimento dos servos, avanca a
// reproducao de caminhos/execucoes, atende uma requisicao HTTP por vez, e
// finaliza um reinicio pendente (usado pela configuracao de WiFi).
void loop() {
  updateServoPositions();
  updatePlaybacks();
  handleClient();
  if (pendingReset && millis() >= resetAtMs) {
    // desliga o modulo WiFi explicitamente antes de reiniciar -- so
    // resetar o microcontrolador principal pode nao resetar o
    // co-processador de WiFi, que ficaria "preso" em modo AP.
    WiFi.end();
    delay(200);
    NVIC_SystemReset();
  }
}

// Le o SSID/senha salvos na EEPROM (tela de configuracao de WiFi); se nunca
// foi configurado por la, cai pros valores fixos no topo do arquivo.
void loadWifiCredentials() {
  String raw = readBlobAsString(WIFI_OFFSET, WIFI_REGION_SIZE);
  DynamicJsonDocument doc(256);
  DeserializationError err = deserializeJson(doc, raw);
  if (!err) {
    String s = doc["ssid"] | "";
    if (s.length() > 0) {
      wifiSsid = s;
      wifiPass = (const char*)(doc["pass"] | "");
      Serial.print("WiFi salvo carregado da EEPROM -- SSID: '");
      Serial.print(wifiSsid);
      Serial.println("'");
      return;
    }
  } else {
    Serial.print("Nenhum WiFi salvo na EEPROM ainda (");
    Serial.print(err.c_str());
    Serial.println("), usando o padrao do sketch.");
  }
  wifiSsid = DEFAULT_WIFI_SSID;
  wifiPass = DEFAULT_WIFI_PASSWORD;
}

bool connectWiFi(const String& ssid, const String& pass) {
  Serial.print("Conectando na rede: ");
  Serial.println(ssid);
  WiFi.begin(ssid.c_str(), pass.c_str());

  unsigned long start = millis();
  while (WiFi.status() != WL_CONNECTED && millis() - start < 20000) {
    delay(400);
    Serial.print(".");
  }
  Serial.println();

  if (WiFi.status() != WL_CONNECTED) {
    Serial.println("Falha ao conectar no WiFi.");
    return false;
  }

  Serial.print("Conectado! Aguardando IP");
  IPAddress ip = WiFi.localIP();
  unsigned long ipTimeout = millis() + 8000;
  while (ip == IPAddress(0, 0, 0, 0) && millis() < ipTimeout) {
    delay(300);
    Serial.print(".");
    ip = WiFi.localIP();
  }
  Serial.println();

  if (ip == IPAddress(0, 0, 0, 0)) {
    Serial.println("Conectado, mas nao recebi IP valido do DHCP.");
    return false;
  }

  Serial.print("Abra no navegador do celular: http://");
  Serial.println(ip);
  return true;
}

// Modo de configuracao: o Arduino vira seu proprio roteador. Conecte o
// celular na rede "ServoController-Setup" e abra o IP mostrado no Serial
// (normalmente 192.168.4.1) pra escolher a rede WiFi de verdade.
void startSetupAP() {
  Serial.println("Nao consegui conectar. Entrando em modo de configuracao de WiFi.");
  Serial.println("Conecte-se a rede 'ServoController-Setup' (senha: config1234)");

  int status = WiFi.beginAP("ServoController-Setup", "config1234");
  Serial.print("Resultado de WiFi.beginAP(): ");
  Serial.println(status); // 7 = WL_AP_LISTENING (sucesso); qualquer outro valor indica falha

  unsigned long start = millis();
  while (WiFi.status() != WL_AP_LISTENING && millis() - start < 6000) {
    delay(200);
    Serial.print(".");
  }
  Serial.println();
  Serial.print("Status atual do WiFi: ");
  Serial.println(WiFi.status());

  IPAddress ip = WiFi.localIP();
  Serial.print("IP do modo de configuracao: ");
  Serial.println(ip);
  Serial.print("Acesse: http://");
  Serial.println(ip);
}

// Avanca currentAngle[] em direcao a targetAngle[] respeitando a velocidade
// configurada (speedDegPerSec), criando o efeito de rampa suave em vez de
// um salto instantaneo. Chamada a cada volta do loop().
void updateServoPositions() {
  unsigned long now = millis();
  float dt = (now - lastUpdateMs) / 1000.0;
  lastUpdateMs = now;
  if (dt <= 0) return;

  for (int i = 0; i < NUM_SERVOS; i++) {
    if (currentAngle[i] != targetAngle[i]) {
      float diff = targetAngle[i] - currentAngle[i];
      float maxStep = speedDegPerSec[i] * dt;
      if (fabs(diff) <= maxStep) {
        currentAngle[i] = targetAngle[i];
      } else {
        currentAngle[i] += (diff > 0 ? maxStep : -maxStep);
      }
      servos[i].writeMicroseconds(angleToMicroseconds(currentAngle[i]));
    }
  }
}

// ---------- Servidor HTTP minimo ----------

String getQueryParam(const String& query, const String& key) {
  String search = key + "=";
  int idx = query.indexOf(search);
  if (idx == -1) return "";
  idx += search.length();
  int end = query.indexOf('&', idx);
  if (end == -1) end = query.length();
  return query.substring(idx, end);
}

// A interface manda SSID/senha via encodeURIComponent() (pra sobreviver a
// espacos, &, etc. dentro da query string), mas getQueryParam() so extrai o
// texto cru -- sem isso, qualquer rede/senha com espaco ou caractere
// especial ficava salva errada (tipo "Minha%20Rede") e nunca conectava.
String urlDecode(const String& input) {
  String result;
  result.reserve(input.length());
  for (unsigned int i = 0; i < input.length(); i++) {
    char c = input.charAt(i);
    if (c == '+') {
      result += ' ';
    } else if (c == '%' && i + 2 < input.length()) {
      char hex[3] = { input.charAt(i + 1), input.charAt(i + 2), 0 };
      result += (char)strtol(hex, NULL, 16);
      i += 2;
    } else {
      result += c;
    }
  }
  return result;
}

// Atende no maximo uma conexao HTTP por chamada (nao bloqueante em relacao
// ao resto do loop()): le a linha de requisicao e os cabecalhos, identifica
// a rota e a query string, e despacha pro handler certo.
void handleClient() {
  WiFiClient client = server.available();
  if (!client) return;

  // Timeout curto: evita que a leitura da requisicao trave o loop() por
  // muito tempo, o que atrasava updateServoPositions() e causava saltos
  // no movimento dos servos em vez de uma rampa continua.
  client.setTimeout(20);

  unsigned long timeout = millis() + 200;
  String requestLine = "";
  while (client.connected() && millis() < timeout) {
    if (client.available()) {
      requestLine = client.readStringUntil('\n');
      break;
    }
  }

  // descarta o resto dos cabecalhos ate a linha em branco, mas guarda o
  // Content-Length (necessario para ler o corpo do POST /paths)
  long contentLength = 0;
  while (client.connected() && millis() < timeout) {
    if (client.available()) {
      String line = client.readStringUntil('\n');
      if (line.length() <= 1) break; // linha "\r" vazia = fim dos headers
      if (line.startsWith("Content-Length:")) {
        contentLength = line.substring(16).toInt();
      }
    }
  }

  // requestLine ex: "GET /move?id=0&mode=abs&val=90&spd=60 HTTP/1.1\r"
  int firstSpace = requestLine.indexOf(' ');
  int secondSpace = requestLine.indexOf(' ', firstSpace + 1);
  String method = (firstSpace != -1) ? requestLine.substring(0, firstSpace) : "GET";
  String path = "/";
  if (firstSpace != -1 && secondSpace != -1) {
    path = requestLine.substring(firstSpace + 1, secondSpace);
  }

  String route = path;
  String query = "";
  int qIdx = path.indexOf('?');
  if (qIdx != -1) {
    route = path.substring(0, qIdx);
    query = path.substring(qIdx + 1);
  }

  if (route == "/") {
    sendPage(client);
  } else if (route == "/status") {
    sendStatus(client);
  } else if (route == "/move") {
    handleMove(client, query);
  } else if (route == "/configure") {
    handleConfigure(client, query);
  } else if (route == "/wifiStatus") {
    handleWifiStatus(client);
  } else if (route == "/wifiScan") {
    handleWifiScan(client);
  } else if (route == "/wifiSave") {
    handleWifiSave(client, query);
  } else if (route == "/wifiReset") {
    handleWifiForget(client);
  } else if (route == "/play") {
    handlePlay(client, query);
  } else if (route == "/playExec") {
    handlePlayExec(client);
  } else if (route == "/stopPlayback") {
    handleStopPlayback(client, query);
  } else if (route == "/servos" && method == "GET") {
    sendBlobFile(client, SERVOS_OFFSET, SERVOS_REGION_SIZE);
  } else if (route == "/servos" && method == "POST") {
    saveBlobFile(client, contentLength, SERVOS_OFFSET, SERVOS_REGION_SIZE);
  } else if (route == "/paths" && method == "GET") {
    sendBlobFile(client, PATHS_OFFSET, pathsRegionSize());
  } else if (route == "/paths" && method == "POST") {
    saveBlobFile(client, contentLength, PATHS_OFFSET, pathsRegionSize());
  } else {
    send404(client);
  }

  client.stop();
}

// Serve a interface (HTML/CSS/JS embutido em webpage.h, direto da flash).
// Cache-Control: no-store garante que o Safari sempre pegue a versao mais
// recente depois de uma nova gravacao do firmware.
void sendPage(WiFiClient& client) {
  client.println("HTTP/1.1 200 OK");
  client.println("Content-Type: text/html; charset=utf-8");
  client.println("Cache-Control: no-store, must-revalidate");
  client.println("Connection: close");
  client.println();
  client.print((const __FlashStringHelper *)PAGE_HTML);
}

// Devolve o angulo atual de cada servo e se cada um esta com uma
// reproducao (caminho/execucao) ativa no momento -- e o que a interface
// consulta a cada 150ms pra desenhar o modelo 3D e os icones de play/stop.
void sendStatus(WiFiClient& client) {
  String json = "{\"s\":[";
  for (int i = 0; i < NUM_SERVOS; i++) {
    json += String(currentAngle[i], 1);
    if (i < NUM_SERVOS - 1) json += ",";
  }
  json += "],\"p\":[";
  for (int i = 0; i < NUM_SERVOS; i++) {
    json += playback[i].active ? "true" : "false";
    if (i < NUM_SERVOS - 1) json += ",";
  }
  json += "]}";

  client.println("HTTP/1.1 200 OK");
  client.println("Content-Type: application/json");
  client.println("Connection: close");
  client.println();
  client.print(json);
}

// Move um servo (absoluto ou relativo). Usado pelos botoes do painel, pelo
// slider de posicao (com snap=1) e por qualquer controle manual em geral --
// cancela automaticamente qualquer caminho/execucao tocando naquele slot.
void handleMove(WiFiClient& client, const String& query) {
  String idStr = getQueryParam(query, "id");
  String mode = getQueryParam(query, "mode");
  String valStr = getQueryParam(query, "val");
  String spdStr = getQueryParam(query, "spd");
  String snapStr = getQueryParam(query, "snap");

  int id = idStr.toInt();
  bool ok = (id >= 0 && id < NUM_SERVOS && valStr.length() > 0 &&
             (mode == "abs" || mode == "rel"));

  if (ok) {
    playback[id].active = false; // comando manual cancela qualquer reproducao em andamento
    float val = valStr.toFloat();
    float newTarget = (mode == "abs") ? val : currentAngle[id] + val;
    if (newTarget < minAngle[id]) newTarget = minAngle[id];
    if (newTarget > maxAngle[id]) newTarget = maxAngle[id];
    targetAngle[id] = newTarget;

    if (spdStr.length() > 0) {
      float spd = spdStr.toFloat();
      if (spd > 0) speedDegPerSec[id] = spd;
    }

    // snap=1: usado pelo slider de posicao (arrastar deve mover na hora,
    // sem esperar a rampa de velocidade, senao o servo fica "perseguindo"
    // um alvo que muda a cada pixel arrastado.
    if (snapStr == "1") {
      currentAngle[id] = newTarget;
      servos[id].writeMicroseconds(angleToMicroseconds(currentAngle[id]));
    }
  }

  client.println(ok ? "HTTP/1.1 200 OK" : "HTTP/1.1 400 Bad Request");
  client.println("Content-Type: text/plain");
  client.println("Connection: close");
  client.println();
  client.print(ok ? "OK" : "ERRO");
}

// Leva um slot pra sua posicao "de repouso" (0 graus, ou o minimo
// configurado se 0 estiver fora do curso permitido). Chamada ao trocar o
// pino de um servo, ja que a posicao anterior deixa de fazer sentido.
void resetSlot(int slot) {
  playback[slot].active = false;
  float safe = 0.0;
  if (safe < minAngle[slot]) safe = minAngle[slot];
  if (safe > maxAngle[slot]) safe = maxAngle[slot];
  currentAngle[slot] = safe;
  targetAngle[slot] = safe;
  servos[slot].writeMicroseconds(angleToMicroseconds(safe));
}

// Configura um slot: pino PWM (troca com outro slot se ja estiver em uso)
// e os limites de angulo minimo/maximo. Chamada pela tela "Configurar
// servos" toda vez que um servo e salvo.
void handleConfigure(WiFiClient& client, const String& query) {
  String slotStr = getQueryParam(query, "slot");
  String pinStr = getQueryParam(query, "pin");
  String minStr = getQueryParam(query, "min");
  String maxStr = getQueryParam(query, "max");
  int slot = slotStr.toInt();
  int pin = pinStr.toInt();

  bool validPin = false;
  for (int i = 0; i < NUM_SERVOS; i++) {
    if (ALLOWED_PINS[i] == pin) validPin = true;
  }
  bool ok = (slot >= 0 && slot < NUM_SERVOS && validPin);

  if (ok) {
    if (minStr.length() > 0) minAngle[slot] = minStr.toFloat();
    if (maxStr.length() > 0) maxAngle[slot] = maxStr.toFloat();
    if (minAngle[slot] > maxAngle[slot]) minAngle[slot] = maxAngle[slot];
    if (targetAngle[slot] < minAngle[slot] || targetAngle[slot] > maxAngle[slot]) {
      targetAngle[slot] = constrain(targetAngle[slot], minAngle[slot], maxAngle[slot]);
    }
  }

  if (ok && SERVO_PINS[slot] != pin) {
    // se outro slot ja usa esse pino, troca os pinos entre os dois slots
    int otherSlot = -1;
    for (int i = 0; i < NUM_SERVOS; i++) {
      if (i != slot && SERVO_PINS[i] == pin) { otherSlot = i; break; }
    }

    if (otherSlot != -1) {
      int thisOldPin = SERVO_PINS[slot];
      servos[slot].detach();
      servos[otherSlot].detach();
      SERVO_PINS[slot] = pin;
      SERVO_PINS[otherSlot] = thisOldPin;
      servos[slot].attach(SERVO_PINS[slot]);
      servos[otherSlot].attach(SERVO_PINS[otherSlot]);
      resetSlot(slot);
      resetSlot(otherSlot);
    } else {
      servos[slot].detach();
      SERVO_PINS[slot] = pin;
      servos[slot].attach(pin);
      resetSlot(slot);
    }
  }

  client.println(ok ? "HTTP/1.1 200 OK" : "HTTP/1.1 400 Bad Request");
  client.println("Content-Type: text/plain");
  client.println("Connection: close");
  client.println();
  client.print(ok ? "OK" : "ERRO");
}

// ---------- Configuracao de WiFi sem editar o codigo ----------

// Diz pra interface se o Arduino esta no modo de configuracao de WiFi
// (hotspot proprio) e qual o IP atual -- consultado ao carregar a pagina,
// antes de decidir se mostra a tela normal ou a de configurar rede.
void handleWifiStatus(WiFiClient& client) {
  String json = "{\"setupMode\":";
  json += inSetupMode ? "true" : "false";
  json += ",\"ip\":\"";
  json += WiFi.localIP().toString();
  json += "\"}";

  client.println("HTTP/1.1 200 OK");
  client.println("Content-Type: application/json");
  client.println("Connection: close");
  client.println();
  client.print(json);
}

// Lista as redes WiFi visiveis por perto. Nota: em muitos modulos isso nao
// funciona enquanto o Arduino esta em modo AP (escanear exige trocar de
// canal e derruba a propria rede que ele esta criando) -- por isso a
// interface sempre permite digitar o SSID manualmente tambem.
void handleWifiScan(WiFiClient& client) {
  int n = WiFi.scanNetworks();
  String json = "{\"networks\":[";
  for (int i = 0; i < n; i++) {
    json += "\"";
    json += String(WiFi.SSID(i));
    json += "\"";
    if (i < n - 1) json += ",";
  }
  json += "]}";

  client.println("HTTP/1.1 200 OK");
  client.println("Content-Type: application/json");
  client.println("Connection: close");
  client.println();
  client.print(json);
}

// Salva o SSID/senha digitados na tela de configuracao e agenda um
// reinicio (via loop(), depois que a resposta HTTP ja foi enviada) pra
// aplicar a rede nova.
void handleWifiSave(WiFiClient& client, const String& query) {
  String ssid = urlDecode(getQueryParam(query, "ssid"));
  String pass = urlDecode(getQueryParam(query, "pass"));
  bool ok = ssid.length() > 0;

  Serial.print("Salvando WiFi -- SSID: '");
  Serial.print(ssid);
  Serial.print("' (senha com ");
  Serial.print(pass.length());
  Serial.println(" caracteres)");

  if (ok) {
    DynamicJsonDocument doc(200);
    doc["ssid"] = ssid;
    doc["pass"] = pass;
    String json;
    serializeJson(doc, json);
    int len = json.length();
    if (len <= WIFI_REGION_SIZE) {
      EEPROM.write(WIFI_OFFSET, (uint8_t)(len & 0xFF));
      EEPROM.write(WIFI_OFFSET + 1, (uint8_t)((len >> 8) & 0xFF));
      for (int i = 0; i < len; i++) EEPROM.write(WIFI_OFFSET + 2 + i, (uint8_t)json[i]);
    } else {
      ok = false;
    }
  }

  client.println(ok ? "HTTP/1.1 200 OK" : "HTTP/1.1 400 Bad Request");
  client.println("Content-Type: text/plain");
  client.println("Connection: close");
  client.println();
  client.print(ok ? "OK" : "ERRO");

  if (ok) {
    // reinicia so depois da resposta ser enviada (handleClient() chama
    // client.stop() logo em seguida, que flusha o que foi escrito acima).
    pendingReset = true;
    resetAtMs = millis() + 500;
  }
}

// Apaga a rede WiFi salva e reinicia -- usado pelo "Reconfigurar WiFi" do
// menu, faz o Arduino cair de volta no modo de configuracao (hotspot).
void handleWifiForget(WiFiClient& client) {
  EEPROM.write(WIFI_OFFSET, 0);
  EEPROM.write(WIFI_OFFSET + 1, 0);

  client.println("HTTP/1.1 200 OK");
  client.println("Content-Type: text/plain");
  client.println("Connection: close");
  client.println();
  client.print("OK");

  pendingReset = true;
  resetAtMs = millis() + 500;
}

// ---------- "Arquivos" guardados na EEPROM (flash emulada) ----------
// Duas regioes independentes, cada uma com o layout:
//   2 bytes = tamanho (uint16, little endian) do JSON guardado
//   N bytes = o JSON cru (o conteudo e interpretado pela interface, o
//             Arduino so guarda/devolve os bytes, por isso serve tanto
//             para /servos quanto para /paths).

// Tamanho disponivel pra regiao de caminhos: tudo que sobrar da EEPROM
// depois das regioes fixas de servos e WiFi.
int pathsRegionSize() {
  int size = EEPROM.length() - PATHS_OFFSET - 2;
  return size > 0 ? size : 0;
}

// Devolve os bytes crus guardados numa regiao (usado por GET /servos e
// GET /paths) -- o Arduino nao entende o conteudo, so guarda e devolve.
void sendBlobFile(WiFiClient& client, int offset, int maxLen) {
  int len = EEPROM.read(offset) | (EEPROM.read(offset + 1) << 8);
  if (len < 0 || len > maxLen) len = 0;

  client.println("HTTP/1.1 200 OK");
  client.println("Content-Type: application/json");
  client.println("Connection: close");
  client.println();
  if (len == 0) {
    client.print("[]");
  } else {
    for (int i = 0; i < len; i++) {
      client.write((char)EEPROM.read(offset + 2 + i));
    }
  }
}

// Grava o corpo de um POST direto na EEPROM, byte a byte, prefixado pelo
// tamanho -- usado por POST /servos e POST /paths.
void saveBlobFile(WiFiClient& client, long contentLength, int offset, int maxLen) {
  bool ok = (contentLength > 0 && contentLength <= maxLen);

  if (ok) {
    EEPROM.write(offset, (uint8_t)(contentLength & 0xFF));
    EEPROM.write(offset + 1, (uint8_t)((contentLength >> 8) & 0xFF));

    unsigned long deadline = millis() + 4000;
    for (long i = 0; i < contentLength; i++) {
      while (!client.available() && client.connected() && millis() < deadline) { /* aguarda o corpo chegar */ }
      int c = client.read();
      if (c < 0) { ok = false; break; }
      EEPROM.write(offset + 2 + i, (uint8_t)c);
    }
  }

  client.println(ok ? "HTTP/1.1 200 OK" : "HTTP/1.1 400 Bad Request");
  client.println("Content-Type: text/plain");
  client.println("Connection: close");
  client.println();
  client.print(ok ? "OK" : "ERRO");
}

// ---------- Leitura dos caminhos/execucoes guardados na EEPROM ----------

// Le uma regiao da EEPROM de volta como String (pra poder passar pro
// ArduinoJson analisar) -- usado quando o proprio firmware precisa
// entender o conteudo (tocar um caminho, por exemplo), nao so devolver.
String readBlobAsString(int offset, int maxLen) {
  int len = EEPROM.read(offset) | (EEPROM.read(offset + 1) << 8);
  if (len < 0 || len > maxLen) len = 0;
  if (len == 0) return String("[]");
  String s;
  s.reserve(len);
  for (int i = 0; i < len; i++) s += (char)EEPROM.read(offset + 2 + i);
  return s;
}

// Procura o caminho com o id dado dentro do JSON de /paths e copia os
// passos dele (limitado a MAX_STEPS_PER_PATH) pro array de saida.
// Devolve false se o caminho nao existir ou o JSON estiver invalido.
bool loadPathSteps(const String& pathId, StepDef* outSteps, int& outCount) {
  outCount = 0;
  String raw = readBlobAsString(PATHS_OFFSET, pathsRegionSize());
  DynamicJsonDocument doc(4096);
  if (deserializeJson(doc, raw)) return false;

  JsonArray arr = doc.as<JsonArray>();
  for (JsonVariant v : arr) {
    JsonObject p = v.as<JsonObject>();
    String pid = p["id"] | "";
    if (pid != pathId) continue;

    JsonArray stepsArr = p["steps"];
    for (JsonVariant sv : stepsArr) {
      if (outCount >= MAX_STEPS_PER_PATH) break;
      JsonObject s = sv.as<JsonObject>();
      String type = s["type"] | "";
      if (type == "wait") {
        outSteps[outCount].isWait = true;
        outSteps[outCount].duration = s["duration"] | 0;
      } else {
        outSteps[outCount].isWait = false;
        String mode = s["mode"] | "abs";
        outSteps[outCount].mode = (mode == "rel") ? 'r' : 'a';
        outSteps[outCount].value = s["value"] | 0.0;
        outSteps[outCount].speed = s["speed"] | 60.0;
      }
      outCount++;
    }
    return true;
  }
  return false;
}

// Procura, dentro do JSON de /servos, o servo cuja posicao corresponde ao
// slot dado, e copia a execucao configurada dele (sequencia de
// caminhos/delays + repeticao) pro array de saida.
bool loadExecutionForSlot(int slot, ExecItem* outItems, int& outCount, bool& outRepeat) {
  outCount = 0;
  outRepeat = false;
  String raw = readBlobAsString(SERVOS_OFFSET, SERVOS_REGION_SIZE);
  DynamicJsonDocument doc(2048);
  if (deserializeJson(doc, raw)) return false;

  JsonArray arr = doc.as<JsonArray>();
  for (JsonVariant v : arr) {
    JsonObject cfg = v.as<JsonObject>();
    int position = cfg["position"] | 0;
    if (position - 1 != slot) continue;

    JsonObject exec = cfg["execution"];
    if (exec.isNull()) return false;
    outRepeat = exec["repeat"] | false;

    JsonArray stepsArr = exec["steps"];
    for (JsonVariant sv : stepsArr) {
      if (outCount >= MAX_EXEC_ITEMS) break;
      JsonObject s = sv.as<JsonObject>();
      String type = s["type"] | "";
      if (type == "delay") {
        outItems[outCount].isDelay = true;
        outItems[outCount].delayMs = s["duration"] | 0;
      } else {
        outItems[outCount].isDelay = false;
        String pid = s["pathId"] | "";
        pid.toCharArray(outItems[outCount].pathId, sizeof(outItems[outCount].pathId));
      }
      outCount++;
    }
    return true;
  }
  return false;
}

// ---------- Motor de reproducao (state machine por servo, movida por
// millis() dentro do loop() -- nao depende de nenhuma requisicao HTTP
// depois de iniciada) ----------

// Executa o passo atual de pb.steps[pb.stepIndex]: se for um movimento,
// define o alvo/velocidade e marca "esperando a rampa terminar"; se for
// uma pausa, marca "esperando o tempo passar". Se nao houver mais passos,
// encerra o bloco atual (onBlockFinished).
void dispatchCurrentStep(int slot) {
  SlotPlayback& pb = playback[slot];
  if (pb.stepIndex < 0 || pb.stepIndex >= pb.numSteps) {
    onBlockFinished(slot);
    return;
  }
  StepDef& step = pb.steps[pb.stepIndex];
  if (step.isWait) {
    pb.waitUntil = millis() + step.duration;
    pb.waitingStep = true;
  } else {
    float newTarget = (step.mode == 'a') ? step.value : currentAngle[slot] + step.value;
    if (newTarget < minAngle[slot]) newTarget = minAngle[slot];
    if (newTarget > maxAngle[slot]) newTarget = maxAngle[slot];
    targetAngle[slot] = newTarget;
    speedDegPerSec[slot] = step.speed;
    pb.waitingRamp = true;
  }
}

// Chamada quando o passo atual termina (rampa chegou no alvo, ou a pausa
// venceu): avanca pro proximo passo do caminho, ou encerra o bloco se
// chegou no fim.
void onStepFinished(int slot) {
  SlotPlayback& pb = playback[slot];
  int next = pb.stepIndex + pb.direction;
  if (next < 0 || next >= pb.numSteps) {
    onBlockFinished(slot);
    return;
  }
  pb.stepIndex = next;
  dispatchCurrentStep(slot);
}

// Avanca pro proximo item da execucao (um caminho ou um delay). Se
// acabaram os itens, repete do inicio (se configurado) ou para. Um item
// do tipo "caminho" carrega os passos dele em pb.steps e comeca a tocar;
// um "delay" so espera o tempo passar.
void advanceExecItem(int slot) {
  SlotPlayback& pb = playback[slot];
  pb.execIndex++;
  if (pb.execIndex >= pb.numExecItems) {
    if (pb.execRepeat && pb.numExecItems > 0) {
      pb.execIndex = 0;
    } else {
      pb.active = false;
      return;
    }
  }

  ExecItem& item = pb.execItems[pb.execIndex];
  if (item.isDelay) {
    pb.numSteps = 0;
    pb.stepIndex = 0;
    pb.waitUntil = millis() + item.delayMs;
    pb.waitingStep = true;
  } else {
    int count = 0;
    loadPathSteps(String(item.pathId), pb.steps, count);
    pb.numSteps = count;
    pb.stepIndex = 0;
    pb.direction = 1;
    if (count == 0) {
      advanceExecItem(slot);
    } else {
      dispatchCurrentStep(slot);
    }
  }
}

// Chamada quando os passos do "bloco atual" (um caminho avulso, ou o
// caminho referenciado pelo item de execucao atual) terminam. Se for uma
// execucao, delega pra advanceExecItem(); se for um caminho avulso,
// aplica a regra de repeticao (nenhuma / repetir / ida-e-volta).
void onBlockFinished(int slot) {
  SlotPlayback& pb = playback[slot];

  if (pb.isExecution) {
    advanceExecItem(slot);
    return;
  }

  // caminho avulso: aplica repeticao / ida-e-volta / infinito
  if (pb.repeatMode == 'n') { pb.active = false; return; }

  if (pb.repeatMode == 'p') {
    pb.direction = -pb.direction;
  } else {
    pb.direction = 1;
  }

  if (!pb.repeatInfinite) {
    pb.repeatsRemaining--;
    if (pb.repeatsRemaining <= 0) { pb.active = false; return; }
  }

  int next = pb.stepIndex + pb.direction;
  if (next < 0 || next >= pb.numSteps) {
    next = 0;
    pb.direction = 1;
  }
  pb.stepIndex = next;
  dispatchCurrentStep(slot);
}

// Chamada a cada volta do loop(): pra cada slot com reproducao ativa,
// checa se o que ele estava esperando (uma pausa vencer, ou a rampa
// chegar no alvo) ja aconteceu, e se sim avanca pro proximo passo.
void updatePlaybacks() {
  for (int slot = 0; slot < NUM_SERVOS; slot++) {
    SlotPlayback& pb = playback[slot];
    if (!pb.active) continue;

    if (pb.waitingStep) {
      if ((long)(millis() - pb.waitUntil) >= 0) {
        pb.waitingStep = false;
        onStepFinished(slot);
      }
    } else if (pb.waitingRamp) {
      if (currentAngle[slot] == targetAngle[slot]) {
        pb.waitingRamp = false;
        onStepFinished(slot);
      }
    }
  }
}

// Inicia a reproducao de um unico caminho num slot (usado pelo botao de
// play do painel do servo). Carrega os passos do caminho e configura o
// modo de repeticao escolhido na interface.
void startPathPlayback(int slot, const String& pathId, char repeatMode, bool infinite, int count) {
  SlotPlayback& pb = playback[slot];
  int cnt = 0;
  loadPathSteps(pathId, pb.steps, cnt);
  pb.numSteps = cnt;
  pb.stepIndex = 0;
  pb.direction = 1;
  pb.isExecution = false;
  pb.repeatMode = repeatMode;
  pb.repeatInfinite = infinite;
  pb.repeatsRemaining = count;
  pb.waitingStep = false;
  pb.waitingRamp = false;
  pb.active = (cnt > 0);
  if (pb.active) dispatchCurrentStep(slot);
}

// Inicia a execucao configurada de um slot (sequencia de caminhos/delays).
// Chamada pra cada servo com execucao configurada quando o botao de play
// global (no canto da simulacao 3D) e pressionado.
void startExecPlayback(int slot) {
  SlotPlayback& pb = playback[slot];
  ExecItem items[MAX_EXEC_ITEMS];
  int count = 0;
  bool repeat = false;
  bool ok = loadExecutionForSlot(slot, items, count, repeat);
  if (!ok || count == 0) { pb.active = false; return; }

  pb.isExecution = true;
  for (int i = 0; i < count; i++) pb.execItems[i] = items[i];
  pb.numExecItems = count;
  pb.execIndex = 0;
  pb.execRepeat = repeat;
  pb.numSteps = 0;
  pb.stepIndex = 0;
  pb.direction = 1;
  pb.waitingStep = false;
  pb.waitingRamp = false;
  pb.active = true;

  ExecItem& item = pb.execItems[0];
  if (item.isDelay) {
    pb.waitUntil = millis() + item.delayMs;
    pb.waitingStep = true;
  } else {
    int cnt = 0;
    loadPathSteps(String(item.pathId), pb.steps, cnt);
    pb.numSteps = cnt;
    pb.stepIndex = 0;
    if (cnt == 0) advanceExecItem(slot); else dispatchCurrentStep(slot);
  }
}

// ---------- Handlers HTTP da reproducao ----------

// GET /play?slot=&pathId=&repeat=&count= -- toca um caminho num servo.
void handlePlay(WiFiClient& client, const String& query) {
  int slot = getQueryParam(query, "slot").toInt();
  String pathId = getQueryParam(query, "pathId");
  String repeatStr = getQueryParam(query, "repeat");
  int count = getQueryParam(query, "count").toInt();
  bool ok = (slot >= 0 && slot < NUM_SERVOS && pathId.length() > 0);

  if (ok) {
    char repeatMode = 'n';
    if (repeatStr == "loop") repeatMode = 'l';
    else if (repeatStr == "pingpong") repeatMode = 'p';
    bool infinite = (count <= 0);
    startPathPlayback(slot, pathId, repeatMode, infinite, infinite ? 0 : count);
  }

  client.println(ok ? "HTTP/1.1 200 OK" : "HTTP/1.1 400 Bad Request");
  client.println("Content-Type: text/plain");
  client.println("Connection: close");
  client.println();
  client.print(ok ? "OK" : "ERRO");
}

// GET /playExec -- dispara a execucao configurada de todos os servos ao
// mesmo tempo (botao de play global da simulacao 3D).
void handlePlayExec(WiFiClient& client) {
  for (int slot = 0; slot < NUM_SERVOS; slot++) {
    startExecPlayback(slot);
  }
  client.println("HTTP/1.1 200 OK");
  client.println("Content-Type: text/plain");
  client.println("Connection: close");
  client.println();
  client.print("OK");
}

// GET /stopPlayback?slot= -- para a reproducao de um slot; sem o
// parametro, para todos de uma vez.
void handleStopPlayback(WiFiClient& client, const String& query) {
  String slotStr = getQueryParam(query, "slot");
  if (slotStr.length() > 0) {
    int slot = slotStr.toInt();
    if (slot >= 0 && slot < NUM_SERVOS) playback[slot].active = false;
  } else {
    for (int i = 0; i < NUM_SERVOS; i++) playback[i].active = false;
  }
  client.println("HTTP/1.1 200 OK");
  client.println("Content-Type: text/plain");
  client.println("Connection: close");
  client.println();
  client.print("OK");
}

void send404(WiFiClient& client) {
  client.println("HTTP/1.1 404 Not Found");
  client.println("Content-Type: text/plain");
  client.println("Connection: close");
  client.println();
  client.print("Not found");
}