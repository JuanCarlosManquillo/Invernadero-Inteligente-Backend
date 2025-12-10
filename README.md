# 🌿 Invernadero Inteligente IoT - ESP32

## Descripción del Proyecto

Sistema de automatización para invernadero inteligente que monitorea y controla variables ambientales (temperatura, humedad y luminosidad) para optimizar las condiciones de cultivo de plantas como suculentas, tomates, berenjenas, pepinos y pimientos.

## 📋 Componentes de Hardware

### Sensores
- **DHT22**: Sensor de temperatura y humedad
- **LDR (Fotoresistencia)**: Sensor de luminosidad

### Actuadores
- **Bombillo Incandescente** (Pin 19 - Relé 24V): Proporciona luz artificial y calor
- **Ventilador PC** (Pin 18 - Relé 24V): Sistema de enfriamiento
- **Buzzer** (Pin 16): Alarma sonora para condiciones críticas

### Microcontrolador
- **ESP32**: Control principal y comunicación WiFi

## ⚙️ Configuración de Pines

```cpp
const int bombillopin = 19;      // Relé del bombillo
const int ventiladorpin = 18;    // Relé del ventilador
const int temperaturapin = 17;   // DHT22
const int buzzerpin = 16;        // Buzzer alarma
const int sensorluzpin = 34;     // LDR (analógico)
```

## 📊 Umbrales y Lógica de Control

### 1. Control de Iluminación y Calefacción (Bombillo)

El bombillo tiene **doble función**: proporcionar luz artificial Y calor cuando es necesario.

| Condición | Acción | Umbral |
|-----------|--------|--------|
| **LDR > 2500** (Poca luz natural) | ✅ Encender | 2500 |
| **Temperatura < 20°C** (Frío) | ✅ Encender | 20°C |
| **Temperatura ≥ 23°C** (Caliente) | ❌ Apagar | 23°C |

**Lógica**: `Encender si (LDR > 2500 OR Temp < 20°C) AND Temp < 23°C`

### 2. Control de Ventilación (Ventilador)

Sistema con histéresis para evitar encendido/apagado constante.

| Condición | Acción | Umbral |
|-----------|--------|--------|
| Temperatura > 28°C | ✅ Encender | 28°C |
| Temperatura ≤ 26°C | ❌ Apagar | 26°C |

### 3. Sistema de Alarma (Buzzer)

Alerta de condiciones peligrosas por temperatura crítica.

| Condición | Acción | Umbral |
|-----------|--------|--------|
| Temperatura ≥ 30°C | 🚨 Activar alarma + ventilador | 30°C |
| Temperatura < 30°C | ⭕ Desactivar | 30°C |

## 🌐 Características IoT

### Conectividad WiFi
```cpp
char ssid[] = "TU_RED_WIFI";
char password[] = "TU_CONTRASEÑA";
```

### Interfaz Web Interactiva
- **URL**: `http://[IP_ESP32]`
- Visualización en tiempo real de sensores
- Control manual/automático de actuadores
- Configuración de umbrales personalizados
- Actualización cada 3 segundos

### Endpoints API REST

#### Consulta de Estado
```
GET /api/status
```
Retorna JSON con:
- Luminosidad, temperatura, humedad
- Estados de actuadores (bombillo, ventilador, alarma)
- Modos de operación (AUTO/MANUAL)
- Umbrales configurados

#### Control de Actuadores

**Bombillo:**
- `GET /api/light/on` - Encender manualmente
- `GET /api/light/off` - Apagar manualmente
- `GET /api/light/auto` - Modo automático
- `GET /api/light/threshold?value=2500` - Configurar umbral LDR

**Ventilador:**
- `GET /api/fan/on` - Encender manualmente
- `GET /api/fan/off` - Apagar manualmente
- `GET /api/fan/auto` - Modo automático
- `GET /api/fan/threshold?value=28` - Configurar umbral temperatura

**Alarma:**
- `GET /api/buzzer/on` - Activar manualmente
- `GET /api/buzzer/off` - Desactivar manualmente
- `GET /api/buzzer/auto` - Modo automático

### Metadatos Web of Things (WoT)

El sistema implementa el estándar W3C Web of Things:

- **Thing Description**: `GET /wot/td`
- **Behavior Description**: `GET /wot/behavior`
- **Affordances**: `GET /wot/affordances`

## 📚 Librerías Personalizadas

### IoTdeviceLib
Funciones para lectura de sensores y control de actuadores:
- `LeerTemperatura()` - DHT22
- `LeerHumedad()` - DHT22
- `LeerLuminosidad()` - LDR
- `UmbralDualLuzTemperaturaActuador()` - Lógica dual para bombillo
- `UmbralTemperaturaConAlarma()` - Control ventilador + alarma

### IoTcomLib
Comunicación y conectividad:
- `ConectarRed()` - Conexión WiFi
- ThingSpeak (opcional)
- MQTT (opcional)

### IoMetadada
Implementación de Web of Things:
- Generación de Thing Description
- Registro de APIs REST
- Gestión de affordances

## 🚀 Instalación y Uso

### 1. Configuración de PlatformIO

El proyecto está configurado para ESP32 con las siguientes dependencias:

```ini
[env:esp32dev]
platform = espressif32
board = esp32dev
framework = arduino
lib_deps = 
    beegee-tokyo/DHT sensor library for ESPx@^1.19
```

### 2. Configurar WiFi

Editar en `main.cpp`:
```cpp
char ssid[] = "TU_RED_WIFI";
char password[] = "TU_CONTRASEÑA";
```

### 3. Compilar y Subir

```bash
pio run --target upload
pio device monitor
```

### 4. Acceder a la Interfaz Web

1. Observar en el monitor serial la IP asignada
2. Abrir navegador: `http://[IP_ESP32]`
3. Controlar el invernadero desde la interfaz

## 📈 Funcionamiento Automático

El sistema opera en modo automático por defecto:

1. **Cada 5 segundos**:
   - Lee temperatura, humedad y luminosidad
   - Aplica lógica de umbrales
   - Actualiza estado de actuadores
   - Sincroniza metadatos WoT

2. **Bombillo** (Dual):
   - Si LDR > 2500: Enciende (poca luz natural)
   - Si Temp < 20°C: Enciende (necesita calor)
   - Si Temp ≥ 23°C: Apaga (ya está caliente)

3. **Ventilador** (Histéresis):
   - Si Temp > 28°C: Enciende
   - Si Temp ≤ 26°C: Apaga
   - Entre 26-28°C: Mantiene estado

4. **Alarma**:
   - Si Temp ≥ 30°C: Activa buzzer + ventilador
   - Si Temp < 30°C: Desactiva buzzer

## 🔧 Personalización

### Modificar Umbrales

Editar variables globales en `main.cpp`:

```cpp
int umbralLuz = 2500;              // LDR
int umbralTemperaturaMin = 20;     // Calor mínimo
int apagadoTemperaturaMax = 23;    // Apagado bombillo
int umbralTemperatura = 28;        // Ventilador ON
int apagadoVentilador = 26;        // Ventilador OFF
int umbralTemperaturaAlerta = 30;  // Alarma crítica
```

### Intervalo de Actualización

```cpp
const unsigned long postingInterval = 5L * 1000L; // 5 segundos
```

## 📱 Interfaz Web - Características

- **Diseño Responsivo**: Compatible con móviles y tablets
- **Visualización en Tiempo Real**: Actualización automática cada 3 segundos
- **Indicadores Visuales**: Emojis y colores para estados
- **Control Remoto**: Botones para control manual/automático
- **Configuración Dinámica**: Ajuste de umbrales sin recompilar

## 🎯 Objetivos Cumplidos

✅ Monitoreo ambiental (temperatura, humedad, luz)  
✅ Control automático de actuadores  
✅ Interfaz web interactiva  
✅ Comunicación IoT (WiFi + REST API)  
✅ Implementación de estándar Web of Things  
✅ Sistema de alarma por condiciones críticas  
✅ Lógica dual para optimización energética  

## 📖 Referencias

- [Web of Things W3C](https://www.w3.org/WoT/)
- [ESP32 Arduino Core](https://github.com/espressif/arduino-esp32)
- [DHT Sensor Library](https://github.com/beegee-tokyo/DHTesp)

## 👥 Autores

- **Desarrollo**: Adaptación para Invernadero Inteligente
- **Base**: Taller 9 - Metadatos Web of Things Estándar

## 📝 Licencia

MIT License - Proyecto educativo IoT

---

**Versión**: 2.0 - Invernadero Inteligente  
**Fecha**: Diciembre 2025  
**Plataforma**: ESP32 + PlatformIO
