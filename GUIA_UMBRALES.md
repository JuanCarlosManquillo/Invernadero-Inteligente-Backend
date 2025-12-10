# 📊 Guía Rápida - Umbrales del Invernadero Inteligente

## Tabla Completa de Umbrales

### 🌡️ TEMPERATURA Y HUMEDAD (Sensor DHT22 - Pin 17)

| Variable | Rango Normal | Valor Crítico | Acción |
|----------|--------------|---------------|--------|
| Temperatura | 20-28°C | < 20°C ó > 30°C | Control automático |
| Humedad | 40-80% | - | Solo monitoreo |

---

## 💡 BOMBILLO INCANDESCENTE (Pin 19 - Relé 24V)

### Función Dual: Luz Artificial + Calefacción

| Condición | Encender | Apagar | Histéresis | Nota |
|-----------|----------|--------|------------|------|
| **Luz (LDR)** | LDR > 2500 | LDR < 2000 | 500 unidades | Poca luz natural |
| **Temperatura** | < 20°C | ≥ 23°C | 3°C | Necesita calor |

**Lógica Combinada**:
```
ENCENDER si:
  - LDR > 2500 (poca luz) O
  - Temperatura < 20°C (frío)
  
APAGAR si:
  - Temperatura ≥ 23°C (ya caliente) O
  - (LDR < 2000 Y Temperatura ≥ 20°C)
```

**Valores en el Código**:
```cpp
int umbralLuz = 2500;              // Umbral LDR para encender
int umbralTemperaturaMin = 20;     // Temp mínima - encender
int apagadoTemperaturaMax = 23;    // Temp máxima - apagar
```

---

## ❄️ VENTILADOR (Pin 18 - Relé 24V)

### Función: Enfriamiento por Temperatura Alta

| Variable | Encender | Apagar | Histéresis | Nota |
|----------|----------|--------|------------|------|
| Temperatura | > 28°C | ≤ 26°C | 2°C | Enfriamiento |

**Lógica**:
```
ENCENDER si:
  - Temperatura > 28°C
  
APAGAR si:
  - Temperatura ≤ 26°C
  
MANTENER ESTADO si:
  - Temperatura entre 26°C y 28°C (zona de histéresis)
```

**Valores en el Código**:
```cpp
int umbralTemperatura = 28;      // Encender ventilador
int apagadoVentilador = 26;      // Apagar ventilador
```

---

## 🚨 ALARMA - BUZZER (Pin 16)

### Función: Alerta de Temperatura Peligrosa

| Variable | Encender (Alarma) | Apagar | Nota |
|----------|-------------------|--------|------|
| Temperatura | ≥ 30°C | < 30°C | Temperatura peligrosa |

**Lógica**:
```
ACTIVAR ALARMA si:
  - Temperatura ≥ 30°C
  - TAMBIÉN activa el ventilador automáticamente
  
DESACTIVAR si:
  - Temperatura < 30°C
```

**Valores en el Código**:
```cpp
int umbralTemperaturaAlerta = 30;  // Alarma crítica
```

---

## 📈 Diagrama de Estados por Temperatura

```
TEMPERATURA (°C)
     |
  < 20°C  ──► 💡 BOMBILLO ON (calefacción)
     |
  20-23°C ──► 💡 BOMBILLO OFF (si LDR < 2000)
     |         💡 BOMBILLO ON (si LDR > 2500, solo luz)
  23-26°C ──► 💡 BOMBILLO OFF
     |         ❄️ VENTILADOR OFF
  26-28°C ──► ❄️ VENTILADOR mantiene estado anterior
     |
  28-30°C ──► ❄️ VENTILADOR ON
     |
  ≥ 30°C  ──► ❄️ VENTILADOR ON + 🚨 ALARMA ON
```

---

## 🌞 Diagrama de Estados por Luminosidad (LDR)

```
LUMINOSIDAD (LDR 0-4095)
     |
  0-2000  ──► 💡 BOMBILLO OFF (luz suficiente)
     |         (solo si Temp >= 20°C)
2000-2500 ──► 💡 Zona de histéresis
     |
 > 2500   ──► 💡 BOMBILLO ON (luz artificial necesaria)
     |         (excepto si Temp >= 23°C)
```

**Nota**: LDR inverso - Valor ALTO = POCA luz

---

## 🎯 Escenarios de Operación

### Escenario 1: Día Soleado y Calor
```
Condiciones:
  - LDR: 1500 (mucha luz solar)
  - Temperatura: 29°C
  
Acciones:
  ✅ Bombillo: OFF (luz suficiente, temperatura alta)
  ✅ Ventilador: ON (temperatura > 28°C)
  ❌ Alarma: OFF (< 30°C)
```

### Escenario 2: Noche Fría
```
Condiciones:
  - LDR: 3500 (oscuridad)
  - Temperatura: 18°C
  
Acciones:
  ✅ Bombillo: ON (necesita luz Y calor)
  ❌ Ventilador: OFF (temperatura baja)
  ❌ Alarma: OFF
```

### Escenario 3: Día Nublado Templado
```
Condiciones:
  - LDR: 2800 (poca luz)
  - Temperatura: 24°C
  
Acciones:
  ❌ Bombillo: OFF (temp >= 23°C, apagar aunque LDR > 2500)
  ❌ Ventilador: OFF (temperatura < 28°C)
  ❌ Alarma: OFF
```

### Escenario 4: CRÍTICO - Calor Extremo
```
Condiciones:
  - LDR: 2000 (luz adecuada)
  - Temperatura: 31°C
  
Acciones:
  ❌ Bombillo: OFF
  ✅ Ventilador: ON (máxima potencia)
  🚨 Alarma: ON (PELIGRO!)
```

---

## ⚙️ Configuración Rápida

### Modificar Umbrales via Web

1. Acceder a `http://[IP_ESP32]`
2. En cada tarjeta de servicio:
   - **Umbral LDR**: Ingresa valor (ej: 2500) → "Guardar Umbral LDR"
   - **Umbral Ventilador**: Ingresa valor (ej: 28) → "Guardar Umbral"

### Modificar en Código

Editar `main.cpp` líneas 20-26:

```cpp
//Variables Globales
int umbralLuz = 2500;                    // LDR > 2500 = enciende bombillo
int umbralTemperaturaMin = 20;           // < 20°C = enciende bombillo  
int apagadoTemperaturaMax = 23;          // >= 23°C = apaga bombillo
int umbralTemperatura = 28;              // > 28°C = enciende ventilador
int apagadoVentilador = 26;              // <= 26°C = apaga ventilador
int umbralTemperaturaAlerta = 30;        // >= 30°C = alarma
```

---

## 🔍 Monitoreo Serial

El sistema imprime cada 5 segundos:

```
=========== Medición No.: 42 ============
📊 SENSORES:
  Temperatura: 25.3 °C
  Humedad: 65.2 %
  Luminosidad LDR: 2345 (0-4095)

🎛️  ACTUADORES:
  💡 Bombillo Apagado
  ❄️  Ventilador Apagado
  🚨 Alarma Apagado
========================================
```

---

## 📱 Control Manual vs Automático

### Modo AUTOMÁTICO (Recomendado)
- El sistema controla según umbrales
- Botón **"Automático"** en cada servicio

### Modo MANUAL
- Control directo del usuario
- Botones **"Encender"** / **"Apagar"**
- El sistema NO aplica lógica automática
- Útil para pruebas o mantenimiento

### Cambio de Modo

```
Web Interface:
  [Encender] [Apagar] [Automático]
                         ↑
                    Click aquí para volver a modo AUTO
```

---

## ⚠️ Advertencias Importantes

1. **Relés de 24V**: Verificar conexión correcta
2. **DHT22**: Usar pin digital (17)
3. **LDR**: Usar pin analógico (34)
4. **Buzzer**: No exceder voltaje máximo
5. **Temperatura >= 23°C**: Bombillo siempre se apaga (prioridad seguridad)

---

## 🆘 Solución de Problemas

### Bombillo no enciende de noche
- ✓ Verificar LDR > 2500 en monitor serial
- ✓ Verificar Temperatura < 23°C
- ✓ Modo debe estar en AUTOMÁTICO

### Ventilador no enfría
- ✓ Temperatura debe ser > 28°C
- ✓ Verificar relé conectado correctamente
- ✓ Modo AUTO activado

### Alarma no suena
- ✓ Temperatura debe ser >= 30°C
- ✓ Buzzer conectado al pin 16
- ✓ Modo AUTO activado

---

**Última actualización**: Diciembre 2025  
**Versión**: 2.0 - Invernadero Inteligente
