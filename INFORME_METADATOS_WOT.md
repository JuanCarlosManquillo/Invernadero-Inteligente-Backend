# 📋 INFORME TÉCNICO: METADATOS Y ESTÁNDAR WEB OF THINGS (WoT)
## Sistema de Invernadero Inteligente IoT - ESP32

**Autor:** Sistema IoT Semantics  
**Fecha:** Diciembre 2025  
**Versión:** 1.0  
**Proyecto:** Invernadero Inteligente con Metadatos WoT Estándar

---

## 📑 TABLA DE CONTENIDOS

1. [Resumen Ejecutivo](#resumen-ejecutivo)
2. [Introducción](#introducción)
3. [Estándar Web of Things (WoT)](#estándar-web-of-things-wot)
4. [Metadatos Implementados](#metadatos-implementados)
5. [Arquitectura de Metadatos](#arquitectura-de-metadatos)
6. [Endpoints WoT Disponibles](#endpoints-wot-disponibles)
7. [Ejemplos Prácticos](#ejemplos-prácticos)
8. [Beneficios e Interoperabilidad](#beneficios-e-interoperabilidad)
9. [Conclusiones](#conclusiones)

---

## 📌 RESUMEN EJECUTIVO

Este proyecto implementa un **Invernadero Inteligente basado en ESP32** que expone sus capacidades y servicios a través del **estándar Web of Things (WoT)** definido por el **W3C (World Wide Web Consortium)**.

### **Puntos Clave:**
- ✅ Cumplimiento del estándar **WoT 1.1** del W3C
- ✅ **3 tipos de metadatos:** Thing Description (TD), Behavior, Affordances
- ✅ **12 endpoints API REST** con documentación semántica
- ✅ **Interoperabilidad** con cualquier cliente WoT compatible
- ✅ **3 servicios:** Iluminación, Temperatura/Ventilación, Alarma

---

## 🌐 INTRODUCCIÓN

### **¿Por qué los metadatos son importantes en IoT?**

En un ecosistema IoT tradicional, cada dispositivo es **una caja negra**:
- ❌ No hay forma estándar de saber qué hace
- ❌ Cada fabricante usa un formato diferente
- ❌ Integración manual y compleja
- ❌ No escalable para miles de dispositivos

### **La Solución: Metadatos Semánticos**

Con metadatos WoT:
- ✅ El dispositivo **se describe a sí mismo**
- ✅ Cualquier cliente puede **descubrir automáticamente** sus capacidades
- ✅ Formato **estándar y universal**
- ✅ Facilita **interoperabilidad** entre dispositivos de diferentes fabricantes

### **Caso de Uso en Este Proyecto**

Un cliente (aplicación React, dashboard, otro ESP32, etc.) puede:

```
1. Conectarse a http://esp32.local/wot/td
2. Recibir descripción completa de metadatos
3. Entender automáticamente:
   - Qué sensores tiene
   - Qué acciones puede realizar
   - Qué eventos puede emitir
4. Generar interfaz de usuario automáticamente
5. Comunicarse sin código específico previo
```

---

## 🏗️ ESTÁNDAR WEB OF THINGS (WoT)

### **¿Qué es Web of Things?**

**Web of Things (WoT)** es un estándar definido por el **W3C** que proporciona una forma uniforme de exponer las capacidades de dispositivos IoT en la web, independientemente de la tecnología subyacente (WiFi, Bluetooth, Zigbee, etc.).

### **Componentes Principales del Estándar WoT:**

#### **1. Thing Description (TD) - Descripción del Dispositivo**
- Documento JSON-LD que describe **completamente** un dispositivo
- Define propiedades, acciones, eventos
- Incluye esquemas de datos y protocolos de comunicación
- Estándar: `application/td+json`

#### **2. Propiedades (Properties)**
- Datos **observables** del dispositivo
- Solo lectura o lectura/escritura
- Ejemplos: temperatura, humedad, estado de un LED

#### **3. Acciones (Actions)**
- Operaciones que se **pueden invocar** en el dispositivo
- Tienen parámetros de entrada y salida
- Ejemplos: encender luz, cambiar umbral

#### **4. Eventos (Events)**
- Notificaciones que el dispositivo **emite**
- Se disparan cuando algo importante ocurre
- Ejemplos: temperatura peligrosa, umbral superado

#### **5. Formularios (Forms)**
- Especifican **cómo** comunicarse con el dispositivo
- Definen protocolos (HTTP, CoAP, MQTT)
- Incluyen métodos HTTP y rutas

#### **6. Esquemas (Schemas)**
- Describen la **estructura de los datos**
- Tipos: número, string, booleano, objeto
- Validación de rangos y restricciones

### **Contexto JSON-LD**

El TD utiliza **JSON-LD** para semántica:

```json
{
  "@context": "https://www.w3.org/2019/wot/td/v1",
  "id": "urn:dev:ops:esp32:wemos-d1r32:smart-object",
  "title": "SmartRoomGateway",
  "description": "ESP32 exposes WoT metadata..."
}
```

**Ventajas:**
- Máquinas pueden entender el significado de los datos
- Permite razonamiento automático
- Facilita búsqueda semántica

---

## 📊 METADATOS IMPLEMENTADOS

### **1. THING DESCRIPTION (TD) - `/wot/td`**

#### **A. Información General del Dispositivo**

```json
{
  "@context": ["https://www.w3.org/2019/wot/td/v1"],
  "id": "urn:dev:ops:esp32:wemos-d1r32:smart-object",
  "title": "SmartRoomGateway",
  "description": "ESP32 exposes WoT metadata for light and temperature regulators",
  "base": "http://192.168.1.100",
  "security": ["nosec_sc"]
}
```

| Campo | Descripción | Valor |
|-------|-------------|-------|
| `@context` | Contexto semántico W3C | URL estándar WoT v1 |
| `id` | Identificador único (URN) | `urn:dev:ops:esp32:...` |
| `title` | Nombre del dispositivo | SmartRoomGateway |
| `description` | Qué hace el dispositivo | Descripción en inglés |
| `base` | URL base para todas las rutas | IP del ESP32 |
| `security` | Esquema de seguridad | `nosec` (sin autenticación) |

---

#### **B. Propiedades (Properties) Expuestas**

**PROPIEDAD 1: Light Status (Estado de Iluminación)**

```json
"properties": {
  "lightStatus": {
    "title": "Light Status",
    "description": "Current LDR reading and bulb state",
    "type": "object",
    "properties": {
      "luminosity": {
        "type": "number",
        "unit": "volt",
        "readOnly": true,
        "minimum": 0,
        "maximum": 4095
      },
      "mode": {
        "type": "string",
        "enum": ["AUTO", "MANUAL"]
      },
      "isOn": {
        "type": "boolean"
      },
      "threshold": {
        "type": "integer",
        "minimum": 0,
        "maximum": 4095
      }
    },
    "forms": [{
      "href": "/api/status",
      "op": ["readproperty"],
      "contentType": "application/json"
    }]
  }
}
```

**Explicación:**
- **`luminosity`:** Lectura analógica del LDR (0-4095)
  - Solo lectura (`readOnly: true`)
  - Rango: 0-4095 ADC units
  - Unidad: voltios
  
- **`mode`:** Operación automática o manual
  - Valores permitidos: "AUTO" o "MANUAL"
  - Enumeración cerrada
  
- **`isOn`:** Estado booleano del bombillo
  - `true` = encendido
  - `false` = apagado
  
- **`threshold`:** Umbral configurado para activación
  - Rango: 0-4095
  - Configurable por usuario

- **`forms`:** Cómo acceder a esta propiedad
  - Operación: `readproperty`
  - Endpoint: `/api/status`
  - Tipo de contenido: JSON

---

**PROPIEDAD 2: Temperature Status (Estado de Temperatura)**

```json
"temperatureStatus": {
  "title": "Temperature Status",
  "description": "Current ambient temperature, humidity and fan state",
  "type": "object",
  "properties": {
    "temperature": {
      "type": "number",
      "unit": "celsius",
      "readOnly": true
    },
    "humidity": {
      "type": "number",
      "unit": "percent",
      "readOnly": true,
      "minimum": 0,
      "maximum": 100
    },
    "mode": {
      "type": "string",
      "enum": ["AUTO", "MANUAL"]
    },
    "isOn": {
      "type": "boolean"
    },
    "threshold": {
      "type": "integer"
    }
  },
  "forms": [{
    "href": "/api/status",
    "op": ["readproperty"],
    "contentType": "application/json"
  }]
}
```

**Explicación:**
- **`temperature`:** Lectura del sensor DHT22
  - Solo lectura
  - Unidad: grados Celsius
  - Rango típico: -10 a 50°C
  
- **`humidity`:** Humedad relativa
  - Solo lectura
  - Unidad: porcentaje
  - Rango: 0-100%
  
- **`mode`:** Automático o manual
- **`isOn`:** Estado del ventilador
- **`threshold`:** Umbral de activación

---

**PROPIEDAD 3: Buzzer Status (Estado de Alarma)**

```json
"buzzerStatus": {
  "title": "Buzzer Alarm Status",
  "description": "Current buzzer alarm state for critical temperature",
  "type": "object",
  "properties": {
    "mode": {
      "type": "string",
      "enum": ["AUTO", "MANUAL"]
    },
    "isOn": {
      "type": "boolean"
    },
    "threshold": {
      "type": "integer"
    }
  },
  "forms": [{
    "href": "/api/status",
    "op": ["readproperty"],
    "contentType": "application/json"
  }]
}
```

---

#### **C. Acciones (Actions) Disponibles**

**ACCIÓN 1: Set Light Threshold (Cambiar umbral LDR)**

```json
"actions": {
  "setLightThreshold": {
    "title": "Set light threshold",
    "description": "Update the lux threshold that triggers the bulb",
    "input": {
      "type": "object",
      "properties": {
        "value": {
          "type": "integer",
          "minimum": 0,
          "maximum": 4095
        }
      }
    },
    "forms": [{
      "href": "/api/light/threshold",
      "op": ["invokeaction"],
      "contentType": "application/json"
    }]
  }
}
```

**Cómo usar:**
```bash
GET http://esp32/api/light/threshold?value=3000
```

**Parámetros:**
- `value`: nuevo umbral (0-4095)
- Acción: `invokeaction`
- Respuesta: JSON actualizado con nuevo estado

---

**ACCIÓN 2: Switch Light (Control ON/OFF/AUTO)**

```json
"switchLight": {
  "title": "Switch light",
  "description": "Turn the bulb on/off or return to automatic mode",
  "input": {
    "type": "object",
    "properties": {
      "mode": {
        "type": "string",
        "enum": ["on", "off", "auto"]
      }
    }
  },
  "forms": [
    {
      "href": "/api/light/on",
      "op": ["invokeaction"],
      "contentType": "application/json"
    },
    {
      "href": "/api/light/off",
      "op": ["invokeaction"],
      "contentType": "application/json"
    },
    {
      "href": "/api/light/auto",
      "op": ["invokeaction"],
      "contentType": "application/json"
    }
  ]
}
```

**Cómo usar:**
```bash
GET http://esp32/api/light/on      # Encender manualmente
GET http://esp32/api/light/off     # Apagar manualmente
GET http://esp32/api/light/auto    # Volver a automático
```

---

**ACCIÓN 3: Switch Fan (Control de Ventilador)**

Análogo a Switch Light, con endpoints:
- `/api/fan/on`
- `/api/fan/off`
- `/api/fan/auto`

---

**ACCIÓN 4: Switch Buzzer (Control de Alarma)**

Análogo a Switch Light, con endpoints:
- `/api/buzzer/on`
- `/api/buzzer/off`
- `/api/buzzer/auto`

---

#### **D. Eventos (Events) Descritos**

```json
"events": {
  "lightThresholdBreached": {
    "description": "Emitted when luminosity falls below threshold while in AUTO",
    "data": {
      "type": "object",
      "properties": {
        "luminosity": {"type": "number"},
        "threshold": {"type": "integer"}
      }
    },
    "forms": [{
      "href": "/api/status",
      "subprotocol": "longpoll",
      "contentType": "application/json"
    }]
  },
  "temperatureThresholdBreached": {
    "description": "Emitted when temperature rises above threshold while in AUTO",
    "data": {
      "type": "object",
      "properties": {
        "temperature": {"type": "number"},
        "threshold": {"type": "integer"}
      }
    }
  },
  "criticalTemperatureAlert": {
    "description": "Emitted when temperature reaches critical level triggering buzzer alarm",
    "data": {
      "type": "object",
      "properties": {
        "temperature": {"type": "number"},
        "alarmThreshold": {"type": "integer"}
      }
    }
  }
}
```

**Explicación:**
- **`lightThresholdBreached`:** Se dispara cuando luminosidad < umbral (AUTO)
- **`temperatureThresholdBreached`:** Se dispara cuando temperatura > umbral (AUTO)
- **`criticalTemperatureAlert`:** Se dispara cuando temperatura ≥ 30°C

---

### **2. BEHAVIOR DESCRIPTION - `/wot/behavior`**

Este endpoint devuelve **las reglas de negocio** que gobiernan el dispositivo:

```json
{
  "lightRegulator": {
    "goal": "Turn bulb on when luminosity is high (low light) OR temperature is low (needs heat)",
    "automaticRule": "if (luminosity > threshold OR temperature < minTemp) and mode=AUTO => bulb ON else OFF",
    "manualOverride": "/api/light/on|off|auto",
    "currentThreshold": 2500,
    "lastLuminosity": 3200
  },
  "temperatureRegulator": {
    "goal": "Turn fan on when temperature rises above threshold, activate alarm at critical temperature",
    "automaticRule": "if temperature > threshold and mode=AUTO => fan ON; if temperature >= 30°C => buzzer ON",
    "manualOverride": "/api/fan/on|off|auto",
    "currentThreshold": 28,
    "lastTemperature": 25.5,
    "lastHumidity": 65.2
  },
  "alarmSystem": {
    "goal": "Alert when temperature reaches critical levels (>=30°C)",
    "automaticRule": "if temperature >= 30°C and mode=AUTO => buzzer ON else OFF",
    "manualOverride": "/api/buzzer/on|off|auto",
    "criticalThreshold": 30
  }
}
```

**Utilidad:**
- Explica **QUÉ hace** cada componente
- Facilita **comprensión** sin leer código
- Útil para **documentación** y **mantenimiento**

---

### **3. AFFORDANCES DESCRIPTION - `/wot/affordances`**

Resume todas las **capacidades disponibles**:

```json
{
  "properties": ["/api/status"],
  "actions": [
    "/api/light/on",
    "/api/light/off",
    "/api/light/auto",
    "/api/fan/on",
    "/api/fan/off",
    "/api/fan/auto",
    "/api/buzzer/on",
    "/api/buzzer/off",
    "/api/buzzer/auto",
    "/api/light/threshold",
    "/api/fan/threshold"
  ],
  "events": [
    "lightThresholdBreached",
    "temperatureThresholdBreached",
    "criticalTemperatureAlert"
  ],
  "dataSchemas": {
    "light": {
      "luminosity": "number",
      "threshold": "integer"
    },
    "temperature": {
      "temperature": "number",
      "humidity": "number",
      "threshold": "integer"
    },
    "alarm": {
      "buzzerOn": "boolean",
      "criticalThreshold": "integer"
    }
  },
  "security": {
    "scheme": "nosec"
  },
  "protocolBinding": "HTTP GET endpoints exposed by WebServer"
}
```

---

## 🏛️ ARQUITECTURA DE METADATOS

### **Diagrama de Estructura**

```
┌─────────────────────────────────────────────────┐
│           THING DESCRIPTION (TD)                │
│         (application/td+json)                   │
├─────────────────────────────────────────────────┤
│                                                 │
│  ┌──────────────────────────────────────────┐  │
│  │ PROPIEDADES (Properties)                 │  │
│  │ • lightStatus   → /api/status            │  │
│  │ • temperatureStatus → /api/status        │  │
│  │ • buzzerStatus → /api/status             │  │
│  └──────────────────────────────────────────┘  │
│                                                 │
│  ┌──────────────────────────────────────────┐  │
│  │ ACCIONES (Actions)                       │  │
│  │ • setLightThreshold → /api/light/th...   │  │
│  │ • switchLight → /api/light/on|off|auto   │  │
│  │ • switchFan → /api/fan/on|off|auto       │  │
│  │ • switchBuzzer → /api/buzzer/on|off...   │  │
│  └──────────────────────────────────────────┘  │
│                                                 │
│  ┌──────────────────────────────────────────┐  │
│  │ EVENTOS (Events)                         │  │
│  │ • lightThresholdBreached                 │  │
│  │ • temperatureThresholdBreached           │  │
│  │ • criticalTemperatureAlert               │  │
│  └──────────────────────────────────────────┘  │
│                                                 │
└─────────────────────────────────────────────────┘
            ↓               ↓               ↓
     
    /wot/td            /wot/behavior    /wot/affordances
  (Completo)         (Reglas negocio)   (Resumen)
```

### **Flujo de Descubrimiento de Metadatos**

```
Cliente IoT
    ↓
    └─→ GET http://esp32/wot/td
         ↓
         Recibe JSON-LD completo
         ↓
         Analiza propiedades, acciones, eventos
         ↓
         Extrae endpoints de formularios
         ↓
         Mapea tipos de datos y esquemas
         ↓
         Genera interfaz automáticamente
```

---

## 📡 ENDPOINTS WOT DISPONIBLES

### **Tabla de Endpoints Totales**

| Tipo | Endpoint | Método | Descripción | Respuesta |
|------|----------|--------|-------------|-----------|
| **Metadatos** | `/wot/td` | GET | Thing Description completo | TD JSON-LD |
| **Metadatos** | `/wot/behavior` | GET | Reglas de comportamiento | JSON |
| **Metadatos** | `/wot/affordances` | GET | Resumen de capacidades | JSON |
| **Propiedad** | `/api/status` | GET | Estado de todos los sensores | JSON de datos |
| **Acción** | `/api/light/on` | GET | Encender bombillo manualmente | Estado JSON |
| **Acción** | `/api/light/off` | GET | Apagar bombillo manualmente | Estado JSON |
| **Acción** | `/api/light/auto` | GET | Modo automático para luz | Estado JSON |
| **Acción** | `/api/light/threshold` | GET | Cambiar umbral LDR | Estado JSON |
| **Acción** | `/api/fan/on` | GET | Encender ventilador manualmente | Estado JSON |
| **Acción** | `/api/fan/off` | GET | Apagar ventilador manualmente | Estado JSON |
| **Acción** | `/api/fan/auto` | GET | Modo automático para ventilador | Estado JSON |
| **Acción** | `/api/fan/threshold` | GET | Cambiar umbral temperatura | Estado JSON |
| **Acción** | `/api/buzzer/on` | GET | Activar alarma manualmente | Estado JSON |
| **Acción** | `/api/buzzer/off` | GET | Desactivar alarma manualmente | Estado JSON |
| **Acción** | `/api/buzzer/auto` | GET | Modo automático para alarma | Estado JSON |

**Total: 15 endpoints (3 de metadatos + 12 de API funcional)**

---

## 🔧 EJEMPLOS PRÁCTICOS

### **EJEMPLO 1: Cliente Descubriendo Metadatos**

#### **Paso 1: Obtener Thing Description**

```bash
curl -H "Accept: application/td+json" \
  http://192.168.1.100/wot/td
```

**Respuesta (parcial):**
```json
{
  "@context": ["https://www.w3.org/2019/wot/td/v1"],
  "id": "urn:dev:ops:esp32:wemos-d1r32:smart-object",
  "title": "SmartRoomGateway",
  "properties": {
    "lightStatus": {...},
    "temperatureStatus": {...},
    "buzzerStatus": {...}
  },
  "actions": {
    "switchLight": {...},
    "switchFan": {...},
    "setLightThreshold": {...}
  }
}
```

#### **Paso 2: Cliente Analiza TD**

```javascript
// JavaScript en cliente React
async function discoverDevice() {
  const response = await fetch('http://esp32/wot/td');
  const td = await response.json();
  
  // El cliente ahora sabe:
  console.log("Propiedades:", Object.keys(td.properties));
  // Output: ["lightStatus", "temperatureStatus", "buzzerStatus"]
  
  console.log("Acciones disponibles:", Object.keys(td.actions));
  // Output: ["setLightThreshold", "switchLight", "switchFan", "switchBuzzer"]
  
  // Puede generar UI automáticamente:
  for (let propName in td.properties) {
    const prop = td.properties[propName];
    console.log(`Propiedad: ${propName}`);
    console.log(`  Descripción: ${prop.description}`);
    console.log(`  Endpoint: ${prop.forms[0].href}`);
  }
}
```

---

### **EJEMPLO 2: Lectura de Propiedades**

#### **Obtener Estado Completo**

```bash
curl http://192.168.1.100/api/status
```

**Respuesta:**
```json
{
  "light": {
    "luminosity": 3245,
    "mode": "AUTO",
    "isOn": true,
    "threshold": 2500
  },
  "fan": {
    "temperature": 25.5,
    "humidity": 62.3,
    "mode": "AUTO",
    "isOn": false,
    "threshold": 28
  },
  "buzzer": {
    "mode": "AUTO",
    "isOn": false,
    "threshold": 30
  }
}
```

**Interpretación:**
- Luminosidad: 3245 (> 2500 = poca luz)
- Bombillo: Encendido (por falta de luz)
- Temperatura: 25.5°C (cómoda)
- Ventilador: Apagado
- Alarma: Inactiva

---

### **EJEMPLO 3: Invocación de Acciones**

#### **Encender Bombillo Manualmente**

```bash
# Cliente invoca acción
curl http://192.168.1.100/api/light/on

# ESP32 ejecuta:
# 1. digitalWrite(bombillopin, HIGH)
# 2. lightManual = true (modo manual)
# 3. Retorna estado actualizado

# Respuesta:
{
  "light": {
    "luminosity": 3245,
    "mode": "MANUAL",
    "isOn": true,
    "threshold": 2500
  },
  "fan": {...},
  "buzzer": {...}
}
```

---

#### **Cambiar Umbral de Temperatura**

```bash
# Cliente invoca acción con parámetro
curl "http://192.168.1.100/api/fan/threshold?value=26"

# ESP32 ejecuta:
# 1. umbralTemperatura = 26
# 2. Retorna estado actualizado

# Respuesta:
{
  "fan": {
    "temperature": 25.5,
    "humidity": 62.3,
    "mode": "AUTO",
    "isOn": false,
    "threshold": 26  # ← ACTUALIZADO
  },
  ...
}
```

---

### **EJEMPLO 4: Cliente React Inteligente**

```javascript
// Este cliente NO necesita código específico para ESP32
// Funciona con CUALQUIER dispositivo WoT compatible

class WoTClient {
  constructor(deviceUrl) {
    this.deviceUrl = deviceUrl;
    this.td = null;
    this.cache = {};
  }
  
  // Descubrir dispositivo automáticamente
  async discover() {
    const response = await fetch(`${this.deviceUrl}/wot/td`);
    this.td = await response.json();
    return this.td;
  }
  
  // Leer cualquier propiedad
  async readProperty(propName) {
    const prop = this.td.properties[propName];
    const href = prop.forms[0].href;
    const response = await fetch(`${this.deviceUrl}${href}`);
    return await response.json();
  }
  
  // Invocar cualquier acción
  async invokeAction(actionName, params = {}) {
    const action = this.td.actions[actionName];
    const forms = action.forms;
    
    // Construir URL con parámetros
    let href = forms[0].href;
    if (params.value !== undefined) {
      href += `?value=${params.value}`;
    }
    
    const response = await fetch(`${this.deviceUrl}${href}`);
    return await response.json();
  }
}

// Uso:
const client = new WoTClient('http://192.168.1.100');
await client.discover();

// Leer estado
const state = await client.readProperty('lightStatus');
console.log(`Luz: ${state.isOn ? 'On' : 'Off'}`);

// Cambiar threshold
await client.invokeAction('setLightThreshold', { value: 3000 });
```

---

## 🔗 BENEFICIOS E INTEROPERABILIDAD

### **1. Interoperabilidad Horizontal**

```
┌──────────────────────────────────────────────────────┐
│                 ECOSISTEMA IoT WoT                   │
├──────────────────────────────────────────────────────┤
│                                                      │
│  Sensor 1        Sensor 2         Actuador 1        │
│  (WoT)           (WoT)            (WoT)             │
│   │               │                │                │
│   └───────────────┴────────────────┘                │
│            ↓                                         │
│  ┌─────────────────────────────┐                    │
│  │  Cliente Universal WoT      │                    │
│  │  • Dashboard                │                    │
│  │  • App móvil                │                    │
│  │  • Otro ESP32               │                    │
│  │  • Servidor en la nube      │                    │
│  └─────────────────────────────┘                    │
│            ↓                                         │
│  Descubre automáticamente                           │
│  • Qué sensores hay                                 │
│  • Qué acciones soportan                            │
│  • Genera interfaz dinámica                         │
│                                                      │
└──────────────────────────────────────────────────────┘
```

### **2. Independencia de Tecnología**

```
La misma Thing Description funciona con:

HTTP ← WoT TD → CoAP
  ↓               ↓
REST          Constrained REST
  ↓               ↓
Navegadores   Dispositivos con
  ↓           recursos limitados
JSON            ↓
            CBOR
```

### **3. Descubrimiento Automático**

Sin WoT:
```
Cliente hardcodeado:
  GET /temperature        ← ¿Cómo sé que existe?
  GET /humidity           ← ¿Qué endpoint es?
  POST /control?id=1      ← ¿Qué parámetros?
```

Con WoT:
```
Cliente genérico:
  1. GET /wot/td          ← Descubre TODO
  2. Parsea JSON          ← Entiende estructura
  3. Genera UI            ← Automáticamente
```

### **4. Mantenibilidad**

**Cambio de umbral sin afectar cliente:**

Servidor (ESP32):
```cpp
// Cambiar de 28 a 26
int umbralTemperatura = 26;

// TD se actualiza automáticamente
// Cliente recibe TD actualizado
// ¡Sin recompilar código del cliente!
```

### **5. Composición de Servicios**

```
Servicio compuesto a partir de WoT:

┌──────────────────────────────┐
│  Dashboard Inteligente       │
│  (Agregador de dispositivos) │
├──────────────────────────────┤
│                              │
│ FOR cada dispositivo IoT:    │
│   1. GET /wot/td             │
│   2. Parsear propiedades     │
│   3. Crear widget en UI      │
│   4. Permitir interacción    │
│                              │
│ RESULTADO:                   │
│ Dashboard universal que      │
│ funciona con CUALQUIER       │
│ dispositivo WoT              │
│                              │
└──────────────────────────────┘
```

---

## 📋 ESPECIFICACIÓN TÉCNICA DETALLADA

### **Versión de Estándar**

| Aspecto | Valor |
|--------|-------|
| **Estándar Principal** | Web of Things (WoT) Core Specification |
| **Versión** | WoT 1.1 |
| **Organismo** | W3C (World Wide Web Consortium) |
| **Fecha Publicación** | 2020 |
| **URL Oficial** | https://www.w3.org/TR/wot-architecture-11/ |

### **Componentes Implementados**

| Componente | Implementación | Formato |
|-----------|---------------|---------| 
| Thing Description | Sí | JSON-LD |
| Protocol Binding HTTP | Sí | REST GET |
| Propiedades | Sí | 3 (light, temp, buzzer) |
| Acciones | Sí | 4 (setLight, switchLight, switchFan, switchBuzzer) |
| Eventos | Sí (documentados) | 3 eventos |
| Seguridad | nosec | Sin autenticación |
| Contenido-tipo | application/td+json | JSON + contexto semántico |

### **Validación WoT**

Para validar que el TD es correcto W3C:
```bash
# Usar validador online
https://plugfest.node-wot.io/jsonschema/
```

---

## 🎓 CONCLUSIONES

### **Logros Alcanzados**

1. ✅ **Implementación WoT Completa**
   - Thing Description (TD) con esquema W3C
   - Propiedades, acciones y eventos definidos
   - Formularios con especificación de endpoints

2. ✅ **Estándar de Industria**
   - Cumple especificación WoT 1.1
   - JSON-LD con contexto semántico
   - URN único para dispositivo

3. ✅ **Interoperabilidad Real**
   - Cualquier cliente WoT compatible puede acceder
   - Descubrimiento automático de capacidades
   - Sin requiere código específico del dispositivo

4. ✅ **Documentación Semántica**
   - Propiedades con descripciones
   - Acciones con parámetros tipados
   - Eventos con esquemas de datos

5. ✅ **Escalabilidad**
   - Soporte para múltiples dispositivos
   - Arquitectura agnóstica a protocolo
   - Fácil extensión con nuevos servicios

### **Casos de Uso Habilitados**

```
1. Dashboard Universal
   └─→ Funciona con cualquier WoT device

2. Integración con plataformas
   └─→ AWS IoT, Azure IoT, Google Cloud

3. Orquestación de servicios
   └─→ Automatización con otros dispositivos

4. Apps móviles genéricas
   └─→ Descubren y controlan automáticamente

5. IA y Machine Learning
   └─→ Datos semánticos para análisis
```

### **Recomendaciones Futuras**

1. **Agregar autenticación**
   ```json
   "security": ["oauth2"]
   ```

2. **Implementar WebSocket para eventos**
   ```javascript
   "forms": [{
     "href": "ws://esp32/events",
     "op": ["subscribeevent"]
   }]
   ```

3. **Agregar más propiedades**
   - Historial de lecturas
   - Estadísticas de consumo

4. **Integrar con plataformas**
   - Node-RED
   - Home Assistant
   - IFTTT

---

## 📚 REFERENCIAS

### **Estándares y Especificaciones**

1. **W3C Web of Things**
   - Arquitectura: https://www.w3.org/TR/wot-architecture-11/
   - Thing Description: https://www.w3.org/TR/wot-thing-description-11/
   - Binding HTTP: https://www.w3.org/TR/wot-binding-http/

2. **JSON-LD**
   - Especificación: https://json-ld.org/spec/latest/

3. **REST API**
   - RESTful Web Services: https://www.ics.uci.edu/~fielding/pubs/dissertation/rest_arch_style.htm

### **Herramientas y Validadores**

1. **TD Validator**: https://plugfest.node-wot.io/
2. **JSON Schema**: https://json-schema.org/
3. **Swagger/OpenAPI**: https://swagger.io/

### **Implementaciones Relacionadas**

- **node-wot**: https://github.com/eclipse/thingweb.node-wot
- **Eclipse Thingweb**: https://www.thingweb.io/
- **WoT Marketplace**: https://marketplace.node-wot.io/

---

## 📞 INFORMACIÓN DEL DOCUMENTO

| Campo | Valor |
|-------|-------|
| **Proyecto** | Invernadero Inteligente IoT ESP32 |
| **Versión** | 1.0 |
| **Fecha** | Diciembre 2025 |
| **Autor** | Sistema IoT Semantics |
| **Clasificación** | Técnica - Público |
| **Palabras clave** | WoT, Metadatos, Semántica, IoT, ESP32, JSON-LD |

---

**FIN DEL INFORME**

*Este documento proporciona una descripción técnica completa de la implementación de metadatos Web of Things en el proyecto de Invernadero Inteligente, permitiendo la interoperabilidad y descubrimiento automático de capacidades IoT.*
