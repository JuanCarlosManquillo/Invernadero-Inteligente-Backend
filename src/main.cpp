#include <Arduino.h>
#include <WiFi.h>
#include <DHT.h>               //Librería para sensor DHT22

#include <IoTdeviceLib.h>       //Librería con funciones de sensor - actuador
#include <IoTcomLib.h>          //Librería con funciones de comunicación del dispositivo
#include <IoMetadada.h>         //Libreria con metadatos Web of Things
#include <WebServer.h>
#include <DNSServer.h>          //Es necesario instalar la librería EspSoftwareSerial y Wifimanager 
#include <WiFiManager.h>         //Librería para configuración WIFI desde celular

// ====== CONFIGURACIÓN DEL SENSOR DHT22 ======
#define TIPO_DHT DHT22           // Especificar el tipo de sensor: DHT22
DHT dhtSensor(21, TIPO_DHT);     // Crear instancia: pin 21, tipo DHT22

//Entradas digitales del ESP 32
const int bombillopin = 19;     //Bombilla Incandecente
const int ventiladorpin = 18;   //Relé Ventilador
const int temperaturapin = 21;   //Sensor de Temperatura DHT11 o DHT22
const int buzzerpin = 33;        //Buzzer para la alarma

//Entradas Analogas del ESP 32
const int sensorluzpin = 34;    //Fotocelda

//Variables Globales
int umbralLuz = 2500;                               //Es el umbral de LDR en el cual se enciende el bombillo (LDR > 2500 = poca luz)
int umbralTemperaturaMin = 20;                      //Temperatura mínima (< 20°C encender bombillo para calentar)   
int apagadoTemperaturaMax = 23;                     //Temperatura de apagado del bombillo (>= 23°C apagar)
int umbralTemperatura = 28;                         //Umbral para encender ventilador (> 28°C)
int apagadoVentilador = 26;                         //Temperatura de apagado del ventilador (<= 26°C)
int umbralTemperaturaAlerta = 30;                   //Umbral crítico para alarma (>= 30°C)
float luminosidad;                                  //Toma el valor de la luminosidad leida del LDR
float temperatura;                                  //Toma el valor de la temperatura leida
float humedad;                                      //Toma el valor de la humedad leida
boolean estadoventilador = false;                   //false = apagado
boolean estadobombillo = false;                     //false = apagado
boolean estadobuzzer = false;                       //false = apagado
int nummedicion = 0;                                //Establece el número consecutivo de observacion hecha
const unsigned long postingInterval = 5L * 1000L;   //Establece cada cuanto se envia a ThingSpeak (5 segundos)
unsigned long lastConnectionTime = 0;               //Para controlar el tiempo de generar nueva medición
long lastUpdateTime = 0;                            //Para controlar el tiempo de nueva publicación 

// Variables para establecer el Modo manual o automático con la AppWeb
bool lightManual = false;
bool fanManual = false;
bool buzzerManual = false;

//Conección WiFi
char ssid[] = "sumothings";
char password[] = "sum0th1ngs@manzamb";
//char ssid[] = "ROXANA";
//char password[] = "Cata031318";

// -------- SERVIDOR --------
WebServer server(80);
IoMetadada metadata;

// Forward declaration para usar la función antes de definirla
String getStatusJson();
IoTServiceState buildServiceState();
String buildStatusJson(const IoTServiceState& data);
void syncMetadata();
void handleWotTd();
void handleWotBehavior();
void handleWotAffordances();

// ===== Helpers CORS =====
void addCors() {
  server.sendHeader("Access-Control-Allow-Origin", "*");
  server.sendHeader("Access-Control-Allow-Methods", "GET, POST, OPTIONS");
  server.sendHeader("Access-Control-Allow-Headers", "Content-Type");
}

void handlePreflight() {
  addCors();
  server.send(200);
}

String getPage() {
  String html = "<!DOCTYPE html><html><head><meta charset='UTF-8'>";
  html += "<title>Invernadero Inteligente IoT</title>";
  html += "<style>";
  html += "body { font-family: Arial; margin:20px; background:#f5f5f5; }";
  html += "h1 { color:#2e7d32; text-align:center; }";
  html += ".container { max-width: 1200px; margin: 0 auto; }";
  html += ".card { background:white; border:1px solid #ccc; padding:20px; margin-bottom:20px; border-radius:8px; box-shadow: 0 2px 4px rgba(0,0,0,0.1); }";
  html += "button { padding:10px 20px; margin:5px; cursor:pointer; border:none; border-radius:4px; font-size:14px; }";
  html += ".on { background:#4CAF50; color:white; }";
  html += ".off { background:#f44336; color:white; }";
  html += ".auto { background:#2196F3; color:white; }";
  html += ".status { margin:8px 0; font-size:16px; }";
  html += ".sensor-value { font-weight:bold; color:#1976d2; font-size:20px; }";
  html += "h2 { color:#1976d2; border-bottom: 2px solid #1976d2; padding-bottom:10px; }";
  html += "</style></head><body>";
  html += "<div class='container'>";
  html += "<h1> Invernadero Inteligente - ESP32 Gateway</h1>";

  // ----- SERVICIO 1: LUZ Y CALEFACCIÓN -----
  html += "<div class='card'>";
  html += "<h2> Control de Iluminación y Calefacción</h2>";
  html += "<div class='status'><strong>Luminosidad (LDR):</strong> <span class='sensor-value' id='ldrValue'>--</span></div>";
  html += "<div class='status'><strong>Modo:</strong> <span id='lightMode'>--</span></div>";
  html += "<div class='status'><strong>Estado Bombillo:</strong> <span id='lightState'>--</span></div>";
  html += "<div class='status'><strong>Umbral Luz (LDR):</strong> <span id='lightThresholdText'>--</span> | Temp. Mín: 20°C</div>";
  html += "<div class='status'><input type='number' id='lightThresholdInput' placeholder='2500' style='width:100px;'/> <button data-th-action='light'>Guardar Umbral LDR</button></div>";
  html += "<p><small> El bombillo se enciende si LDR > 2500 (poca luz) O temperatura < 20°C (necesita calor)</small></p>";
  html += "<button class='on' data-action='light/on'>Encender</button>";
  html += "<button class='off' data-action='light/off'>Apagar</button>";
  html += "<button class='auto' data-action='light/auto'>Automático</button>";
  html += "</div>";

  // ----- SERVICIO 2: TEMPERATURA Y HUMEDAD -----
  html += "<div class='card'>";
  html += "<h2>Control de Temperatura y Ventilación</h2>";
  html += "<div class='status'><strong>Temperatura:</strong> <span class='sensor-value' id='tempValue'>--</span> °C</div>";
  html += "<div class='status'><strong>Humedad:</strong> <span class='sensor-value' id='humidityValue'>--</span> %</div>";
  html += "<div class='status'><strong>Modo:</strong> <span id='fanMode'>--</span></div>";
  html += "<div class='status'><strong>Estado Ventilador:</strong> <span id='fanState'>--</span></div>";
  html += "<div class='status'><strong>Umbral Ventilador:</strong> <span id='fanThresholdText'>--</span>°C</div>";
  html += "<div class='status'><input type='number' id='fanThresholdInput' placeholder='28' style='width:100px;'/> <button data-th-action='fan'>Guardar Umbral</button></div>";
  html += "<p><small> Ventilador: ON si T > 28°C, OFF si T <= 26°C (histéresis)</small></p>";
  html += "<button class='on' data-action='fan/on'>Encender</button>";
  html += "<button class='off' data-action='fan/off'>Apagar</button>";
  html += "<button class='auto' data-action='fan/auto'>Automático</button>";
  html += "</div>";

  // ----- SERVICIO 3: ALARMA -----
  html += "<div class='card'>";
  html += "<h2> Sistema de Alarma por Temperatura Crítica</h2>";
  html += "<div class='status'><strong>Modo:</strong> <span id='buzzerMode'>--</span></div>";
  html += "<div class='status'><strong>Estado Alarma:</strong> <span id='buzzerState'>--</span></div>";
  html += "<div class='status'><strong>Umbral Crítico:</strong> 30°C</div>";
  html += "<p><small>La alarma se activa automáticamente cuando T >= 30°C (peligro)</small></p>";
  html += "<button class='on' data-action='buzzer/on'>Activar</button>";
  html += "<button class='off' data-action='buzzer/off'>Desactivar</button>";
  html += "<button class='auto' data-action='buzzer/auto'>Automático</button>";
  html += "</div>";
  html += "</div>"; // Cierre container

  // Estado inicial para que la UI no arranque en blanco
  html += "<script>";
  html += "const apiStatus = '/api/status';";
  html += "const buttons = [];";
  html += "function applyStatus(data){";
  html += "  if(!data||!data.light||!data.fan||!data.buzzer)return;";
  html += "  document.getElementById('ldrValue').textContent = Number(data.light.luminosity).toFixed(0);";
  html += "  document.getElementById('lightMode').textContent = data.light.mode === 'MANUAL' ? 'MANUAL' : 'AUTOMÁTICO';";
  html += "  document.getElementById('lightState').textContent = data.light.isOn ? '✅ ENCENDIDO' : '⭕ APAGADO';";
  html += "  if(document.getElementById('lightThresholdText')) document.getElementById('lightThresholdText').textContent = data.light.threshold;";
  html += "  if(document.getElementById('lightThresholdInput')) document.getElementById('lightThresholdInput').placeholder = data.light.threshold;";
  html += "  document.getElementById('tempValue').textContent = Number(data.fan.temperature).toFixed(1);";
  html += "  if(data.fan.humidity !== undefined) document.getElementById('humidityValue').textContent = Number(data.fan.humidity).toFixed(1);";
  html += "  document.getElementById('fanMode').textContent = data.fan.mode === 'MANUAL' ? 'MANUAL' : 'AUTOMÁTICO';";
  html += "  document.getElementById('fanState').textContent = data.fan.isOn ? '✅ ENCENDIDO' : '⭕ APAGADO';";
  html += "  if(document.getElementById('fanThresholdText')) document.getElementById('fanThresholdText').textContent = data.fan.threshold;";
  html += "  if(document.getElementById('fanThresholdInput')) document.getElementById('fanThresholdInput').placeholder = data.fan.threshold;";
  html += "  document.getElementById('buzzerMode').textContent = data.buzzer.mode === 'MANUAL' ? 'MANUAL' : 'AUTOMÁTICO';";
  html += "  document.getElementById('buzzerState').textContent = data.buzzer.isOn ? '🚨 ACTIVADA' : '⭕ DESACTIVADA';";
  html += "}";
  html += "function refreshStatus(){";
  html += "  fetch(apiStatus).then(r=>r.json()).then(applyStatus).catch(err=>console.log('Error status',err));";
  html += "}";
  html += "function sendAction(path){";
  html += "  fetch('/api/' + path).then(r=>r.json()).then(applyStatus).catch(err=>console.log('Error action',err));";
  html += "}";
  html += "function updateThreshold(type){";
  html += "  const input = document.getElementById(type + 'ThresholdInput');";
  html += "  if(!input) return;";
  html += "  const value = input.value;";
  html += "  if(value === '') return;";
  html += "  fetch('/api/' + type + '/threshold?value=' + encodeURIComponent(value))";
  html += "    .then(r=>r.json())";
  html += "    .then(data => {";
  html += "       applyStatus(data);";
  html += "       input.value = '';";
  html += "    })";
  html += "    .catch(err=>console.log('Error updating threshold', err));";
  html += "}";
  html += "document.addEventListener('DOMContentLoaded',()=>{";
  html += "  document.querySelectorAll('[data-action]').forEach(btn=>{";
  html += "    btn.addEventListener('click',()=>sendAction(btn.dataset.action));";
  html += "    buttons.push(btn);";
  html += "  });";
  html += "  document.querySelectorAll('[data-th-action]').forEach(btn=>{";
  html += "    btn.addEventListener('click',()=>updateThreshold(btn.dataset.thAction));";
  html += "  });";
  html += "  applyStatus(" + getStatusJson() + ");";
  html += "  refreshStatus();";
  html += "  setInterval(refreshStatus,3000);";
  html += "});";
  html += "</script>";

  html += "</body></html>";
  return html;
}

IoTServiceState buildServiceState() {
  IoTServiceState current;
  current.luminosity = luminosidad;
  current.temperature = temperatura;
  current.humidity = humedad;
  current.lightOn = estadobombillo;
  current.fanOn = estadoventilador;
  current.buzzerOn = estadobuzzer;
  current.lightThreshold = umbralLuz;
  current.fanThreshold = umbralTemperatura;
  current.lightManual = lightManual;
  current.fanManual = fanManual;
  current.buzzerManual = buzzerManual;
  return current;
}

String buildStatusJson(const IoTServiceState& data) {
  String json = "{";

  json += "\"light\":{";
  json += "\"luminosity\":" + String(data.luminosity) + ",";
  json += "\"mode\":\"" + String(data.lightManual ? "MANUAL" : "AUTO") + "\",";
  json += "\"isOn\":"; 
  json += (data.lightOn ? "true" : "false");
  json += ",";
  json += "\"threshold\":" + String(data.lightThreshold);
  json += "}";

  json += ",";
  json += "\"fan\":{";
  json += "\"temperature\":" + String(data.temperature) + ",";
  json += "\"humidity\":" + String(data.humidity) + ",";
  json += "\"mode\":\"" + String(data.fanManual ? "MANUAL" : "AUTO") + "\",";
  json += "\"isOn\":"; 
  json += (data.fanOn ? "true" : "false");
  json += ",";
  json += "\"threshold\":" + String(data.fanThreshold);
  json += "}";

  json += ",";
  json += "\"buzzer\":{";
  json += "\"mode\":\"" + String(data.buzzerManual ? "MANUAL" : "AUTO") + "\",";
  json += "\"isOn\":"; 
  json += (data.buzzerOn ? "true" : "false");
  json += ",";
  json += "\"threshold\":" + String(data.buzzerThreshold);
  json += "}";

  json += "}";
  return json;
}

void syncMetadata() {
  metadata.updateState(buildServiceState(), WiFi.localIP());
}

String getStatusJson() {
  IoTServiceState current = buildServiceState();
  metadata.updateState(current, WiFi.localIP());
  return buildStatusJson(current);
}

// -------- MANEJADORES --------
void handleRoot() {
  server.send(200, "text/html", getPage());
}

void handleLightOn() {
  lightManual = true;
  estadobombillo = true;
  digitalWrite(bombillopin, HIGH);
  server.send(200, "text/html", getPage());
}

void handleLightOff() {
  lightManual = true;
  estadobombillo = false;
  digitalWrite(bombillopin, LOW);
  server.send(200, "text/html", getPage());
}

void handleLightAuto() {
  lightManual = false; // vuelve a automático
  server.send(200, "text/html", getPage());
}

void handleFanOn() {
  fanManual = true;
  estadoventilador = true;
  digitalWrite(ventiladorpin, HIGH);
  server.send(200, "text/html", getPage());
}

void handleFanOff() {
  fanManual = true;
  estadoventilador = false;
  digitalWrite(ventiladorpin, LOW);
  server.send(200, "text/html", getPage());
}

void handleFanAuto() {
  fanManual = false; // vuelve a automático
  server.send(200, "text/html", getPage());
}

void handleBuzzerOn() {
  buzzerManual = true;
  estadobuzzer = true;
  digitalWrite(buzzerpin, HIGH);
  server.send(200, "text/html", getPage());
}

void handleBuzzerOff() {
  buzzerManual = true;
  estadobuzzer = false;
  digitalWrite(buzzerpin, LOW);
  server.send(200, "text/html", getPage());
}

void handleBuzzerAuto() {
  buzzerManual = false; // vuelve a automático
  server.send(200, "text/html", getPage());
}

// Handlers WoT
void handleWotTd() {
  Serial.println(" >> Servir /wot/td");
  server.send(200, "application/td+json", metadata.thingDescription());
}

void handleWotBehavior() {
  Serial.println(" >> Servir /wot/behavior");
  server.send(200, "application/json", metadata.behaviorDescription());
}

void handleWotAffordances() {
  Serial.println(" >> Servir /wot/affordances");
  server.send(200, "application/json", metadata.affordancesDescription());
}

void setLightOn() {
  lightManual = true;
  estadobombillo = true;
  digitalWrite(bombillopin, HIGH);
}

void setLightOff() {
  lightManual = true;
  estadobombillo = false;
  digitalWrite(bombillopin, LOW);
}

void setLightAuto() {
  lightManual = false;
}

void setFanOn() {
  fanManual = true;
  estadoventilador = true;
  digitalWrite(ventiladorpin, HIGH);
}

void setFanOff() {
  fanManual = true;
  estadoventilador = false;
  digitalWrite(ventiladorpin, LOW);
}

void setFanAuto() {
  fanManual = false;
}

void setBuzzerOn() {
  buzzerManual = true;
  estadobuzzer = true;
  digitalWrite(buzzerpin, HIGH);
}

void setBuzzerOff() {
  buzzerManual = true;
  estadobuzzer = false;
  digitalWrite(buzzerpin, LOW);
}

void setBuzzerAuto() {
  buzzerManual = false;
}

void setLightThreshold(int value) {
  umbralLuz = value;
}

void setFanThreshold(int value) {
  umbralTemperatura = value;
}

void handleNotFound() {
  String uri = server.uri();
  Serial.print("NotFound URI: ");
  Serial.println(uri);
  // Fallback por si la ruta WoT no se registra a tiempo
  if (uri.startsWith("/wot/td")) { handleWotTd(); return; }
  if (uri.startsWith("/wot/behavior")) { handleWotBehavior(); return; }
  if (uri.startsWith("/wot/affordances")) { handleWotAffordances(); return; }
  String message = "Ruta no encontrada\n\n";
  message += "URI: ";
  message += uri;
  message += "\n";
  server.send(404, "text/plain", message);
}

//----Programa principal----

void setup() {
  //Abrir el puerto de lectura en el PC para mensajes
  Serial.begin(115200);

  // Resolución Sensores ADC
  //Resolucion de los puesrtos ADC
  analogReadResolution(12); // Resolución de 12 bits (0-4095)
  //analogSetPinAttenuation(sensorluzpin, ADC_11db); // Rango ~0-3.3V
  
   //----------- Comando para Conectarse a la WIFI el ESP ---------
  ConectarRed(ssid,password);  //Conectar con datos desde el programa

  //----------- Fin de conección ESP8266 -----------------------------

  //Establecer los modos de los puertos
  pinMode(sensorluzpin, INPUT);
  pinMode(bombillopin, OUTPUT);
  pinMode(ventiladorpin, OUTPUT);
  pinMode(temperaturapin, INPUT);
  pinMode(buzzerpin, OUTPUT);
  digitalWrite(buzzerpin, LOW);

  // Inicializar el sensor DHT22
  dhtSensor.begin();
  Serial.println("Sensor DHT22 inicializado");

  // Sincroniza metadatos WoT con el estado inicial
  syncMetadata();

// ---- RUTAS DEL SERVIDOR ----
  server.on("/", handleRoot);

  server.on("/light/on", handleLightOn);
  server.on("/light/off", handleLightOff);
  server.on("/light/auto", handleLightAuto);

  server.on("/fan/on", handleFanOn);
  server.on("/fan/off", handleFanOff);
  server.on("/fan/auto", handleFanAuto);

  server.on("/buzzer/on", handleBuzzerOn);
  server.on("/buzzer/off", handleBuzzerOff);
  server.on("/buzzer/auto", handleBuzzerAuto);

//Rutas API REST


  // Alias directos en main por si la libreria no se registra
  server.on("/wot/td", HTTP_ANY, handleWotTd);
  server.on("/wot/td/", HTTP_ANY, handleWotTd); // fallback por si el cliente agrega /
  server.on("/wot/behavior", HTTP_ANY, handleWotBehavior);
  server.on("/wot/behavior/", HTTP_ANY, handleWotBehavior);
  server.on("/wot/affordances", HTTP_ANY, handleWotAffordances);
  server.on("/wot/affordances/", HTTP_ANY, handleWotAffordances);


  // Rutas API REST centralizadas en la libreria
  metadata.registerApi(server,
                       []() { return getStatusJson(); },
                       []() { setLightOn(); },
                       []() { setLightOff(); },
                       []() { setLightAuto(); },
                       []() { setFanOn(); },
                       []() { setFanOff(); },
                       []() { setFanAuto(); },
                       []() { setBuzzerOn(); },
                       []() { setBuzzerOff(); },
                       []() { setBuzzerAuto(); },
                       [](int value) { setLightThreshold(value); },
                       [](int value) { setFanThreshold(value); });

// ===== RUTAS API REST PARA REACT (con CORS) =====
  // /api/status
  server.on("/api/status", HTTP_GET, []() {
    addCors();
    server.send(200, "application/json", getStatusJson());
  });
  server.on("/api/status", HTTP_OPTIONS, handlePreflight);

  // /api/light/on
  server.on("/api/light/on", HTTP_GET, []() {
    addCors();
    setLightOn();
    server.send(200, "application/json", getStatusJson());
  });
  server.on("/api/light/on", HTTP_OPTIONS, handlePreflight);

  // /api/light/off
  server.on("/api/light/off", HTTP_GET, []() {
    addCors();
    setLightOff();
    server.send(200, "application/json", getStatusJson());
  });
  server.on("/api/light/off", HTTP_OPTIONS, handlePreflight);

  // /api/light/auto
  server.on("/api/light/auto", HTTP_GET, []() {
    addCors();
    setLightAuto();
    server.send(200, "application/json", getStatusJson());
  });
  server.on("/api/light/auto", HTTP_OPTIONS, handlePreflight);

  // /api/light/threshold
  server.on("/api/light/threshold", HTTP_GET, []() {
    addCors();
    if (server.hasArg("value")) setLightThreshold(server.arg("value").toInt());
    server.send(200, "application/json", getStatusJson());
  });
  server.on("/api/light/threshold", HTTP_OPTIONS, handlePreflight);

  // /api/fan/on
  server.on("/api/fan/on", HTTP_GET, []() {
    addCors();
    setFanOn();
    server.send(200, "application/json", getStatusJson());
  });
  server.on("/api/fan/on", HTTP_OPTIONS, handlePreflight);

  // /api/fan/off
  server.on("/api/fan/off", HTTP_GET, []() {
    addCors();
    setFanOff();
    server.send(200, "application/json", getStatusJson());
  });
  server.on("/api/fan/off", HTTP_OPTIONS, handlePreflight);

  // /api/fan/auto
  server.on("/api/fan/auto", HTTP_GET, []() {
    addCors();
    setFanAuto();
    server.send(200, "application/json", getStatusJson());
  });
  server.on("/api/fan/auto", HTTP_OPTIONS, handlePreflight);

  // /api/fan/threshold
  server.on("/api/fan/threshold", HTTP_GET, []() {
    addCors();
    if (server.hasArg("value")) setFanThreshold(server.arg("value").toInt());
    server.send(200, "application/json", getStatusJson());
  });
  server.on("/api/fan/threshold", HTTP_OPTIONS, handlePreflight);

  // /api/buzzer/on
  server.on("/api/buzzer/on", HTTP_GET, []() {
    addCors();
    setBuzzerOn();
    server.send(200, "application/json", getStatusJson());
  });
  server.on("/api/buzzer/on", HTTP_OPTIONS, handlePreflight);

  // /api/buzzer/off
  server.on("/api/buzzer/off", HTTP_GET, []() {
    addCors();
    setBuzzerOff();
    server.send(200, "application/json", getStatusJson());
  });
  server.on("/api/buzzer/off", HTTP_OPTIONS, handlePreflight);

  // /api/buzzer/auto
  server.on("/api/buzzer/auto", HTTP_GET, []() {
    addCors();
    setBuzzerAuto();
    server.send(200, "application/json", getStatusJson());
  });
  server.on("/api/buzzer/auto", HTTP_OPTIONS, handlePreflight);


  // Handlers para error por el favicon
server.on("/favicon.ico", []() {
  server.send(204); // 204 = No Content
});
  server.onNotFound(handleNotFound); 

  //Iniciar el Servidor Web
  Serial.println("Invocando metadata.begin");
  metadata.begin(server);
  server.begin();
  Serial.println("Servidor web iniciado");
}

void loop() {
  // Manejo del servidor web: Atiende peticiones, envia respuestas
  server.handleClient();

  // Solamente actualiza si el tiempo de publicación es excedido
  if (millis() - lastUpdateTime >=  postingInterval) {
      lastUpdateTime = millis();

      //===== LEER SENSORES =====
      // Leer temperatura y humedad del DHT22
      temperatura = dhtSensor.readTemperature();    // Leer en °C
      humedad = dhtSensor.readHumidity();           // Leer en %
      
      // Validar que la lectura sea correcta
      if (isnan(temperatura) || isnan(humedad)) {
        Serial.println("Error leyendo DHT22 - Reintentando...");
        temperatura = 0.0;
        humedad = 0.0;
      }
      
      // Leer luminosidad del LDR
      luminosidad = LeerLuminosidad(sensorluzpin);

      //===== IMPRIMIR VALORES =====
      Serial.print("=========== Medición No.: ");
      Serial.print(nummedicion++);
      Serial.println(" ============");
      Serial.println(" SENSORES:");
      ImprimirValorSensor(temperatura, "  Temperatura", " °C");
      ImprimirValorSensor(humedad, "  Humedad", " %");
      ImprimirValorSensor(luminosidad, "  Luminosidad LDR", " (0-4095)");
      
      Serial.println("\n ACTUADORES:");
      
      //===== CONTROL AUTOMÁTICO DEL BOMBILLO (LUZ Y CALOR) =====
      if (!lightManual) {
        // Lógica dual: enciende si necesita luz (LDR>2500) O calor (T<20°C)
        // Apaga si temperatura >= 23°C (ya está caliente)
        bool debeEstarEncendido = (luminosidad > umbralLuz) || (temperatura < umbralTemperaturaMin);
        bool debeApagarPorTemperatura = temperatura >= apagadoTemperaturaMax;
        
        if (debeApagarPorTemperatura) {
          estadobombillo = false;
        } else if (debeEstarEncendido) {
          estadobombillo = true;
        }
        
        // Aplicar el estado al relé
        digitalWrite(bombillopin, estadobombillo ? HIGH : LOW);
      }
      ImprimirEstadoActuador(bombillopin, " Bombillo");
      
      //===== CONTROL AUTOMÁTICO DEL VENTILADOR Y ALARMA =====
      if (!fanManual && !buzzerManual) {
        // Controla ventilador Y buzzer según temperatura
        if (temperatura > umbralTemperatura) {
          // Enciende ventilador
          digitalWrite(ventiladorpin, HIGH);
          estadoventilador = true;
        } else if (temperatura <= apagadoVentilador) {
          // Apaga ventilador con histéresis
          digitalWrite(ventiladorpin, LOW);
          estadoventilador = false;
        }
        
        // Control de alarma por temperatura crítica
        if (temperatura >= umbralTemperaturaAlerta) {
          digitalWrite(buzzerpin, HIGH);
          estadobuzzer = true;
        } else if (temperatura < umbralTemperaturaAlerta - 2) {
          // Histéresis: apaga si baja 2°C más
          digitalWrite(buzzerpin, LOW);
          estadobuzzer = false;
        }
      } else if (!fanManual) {
        // Solo control automático del ventilador
        if (temperatura > umbralTemperatura) {
          digitalWrite(ventiladorpin, HIGH);
          estadoventilador = true;
        } else if (temperatura <= apagadoVentilador) {
          digitalWrite(ventiladorpin, LOW);
          estadoventilador = false;
        }
      }
      
      ImprimirEstadoActuador(ventiladorpin, "  Ventilador");
      ImprimirEstadoActuador(buzzerpin, "Alarma");
      
      Serial.println("========================================\n");
  }
  
  // Sincronizar metadatos WoT con el estado actual
  syncMetadata();
}