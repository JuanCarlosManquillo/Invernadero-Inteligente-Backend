#include <IoTdeviceLib.h>
#include <WiFi.h>
#include <SoftwareSerial.h>
#include <math.h>
#include "DHTesp.h"

//------ SECCION DE LECTURA Y CONVERSION DIGITAL DE SENSORES ---------- 
float LeerTemperatura(int temperaturapin, TipoSensor ts, float tension)
{
   //Valor de la temperatura leida
    float temperatura =0.0;
   
   //Variables para un sensor Grove de temperatura
   int B=3975; //Valor del termistor
   float resistance=(float)(1023-temperatura)*10000/temperatura; //Obtencion del valor de la resistencia

    //Asegura el valor correcto de alimentación en dado de ser erroneo
    if (tension != 5.0 || tension != 3.3)
    {
        tension = 5.0;
    }
    
   //Seleccionar el tipo de sensor de temperatura adecuado y
   //obtener su correspondiente valor digital
    switch (ts)
    {
    case Lm35dz:
        //Lee el voltaje reportado por el sensor
        temperatura = analogRead(temperaturapin);
         //recibe la temperatura para el sensor LM35DZ 
        temperatura = (tension/1024.0) * temperatura * 100;    
    case Tmp36:
        //Lee el voltaje reportado por el sensor
        temperatura = analogRead(temperaturapin);    
        //recibe la temperatura para el sensor TMP36 
        temperatura = (tension/1024.0) * temperatura * 100 -50; 
        break;
    
    case Lm35:
         //Lee el voltaje reportado por el sensor
        temperatura = analogRead(temperaturapin);   
        //recibe la temperatura para el sensor LM35  
        temperatura = (tension * temperatura * 100.0)/1024.0; 
        break;

    case GroveTmp: 
         //Lee el voltaje reportado por el sensor
        temperatura = analogRead(temperaturapin);          
        //Lee estado de sensor de Temperatura para GROVE temp
        temperatura=1/(log(resistance/10000)/B+1/298.15)-273.15; //Calculo de la temperatura
        break;

    case dht:
        DHTesp dht;
        dht.setup(temperaturapin, DHTesp::DHT11); // Connect DHT
         //Lee el voltaje reportado por el sensor
        temperatura = digitalRead(temperaturapin);       
         //Lee estado de sensor DHT11
        temperatura = dht.getTemperature();
        break;

    case dht22:
        DHTesp dht22;
        dht22.setup(temperaturapin, DHTesp::DHT22); // Connect DHT22
         //Lee el voltaje reportado por el sensor
        temperatura = digitalRead(temperaturapin);       
         //Lee estado de sensor DHT22
        temperatura = dht22.getTemperature();
        break;

    default:
        break;
    }
    return temperatura;
}

float LeerHumedad(int humedadpin, TipoSensor ts, float tension)
{
    float humedad = 0.0;
    
    // Solo los sensores DHT pueden leer humedad
    switch (ts)
    {
    case dht:
        DHTesp dht;
        dht.setup(humedadpin, DHTesp::DHT11);
        humedad = dht.getHumidity();
        break;
    
    case dht22:
        DHTesp dht22;
        dht22.setup(humedadpin, DHTesp::DHT22);
        humedad = dht22.getHumidity();
        break;
    
    default:
        humedad = 0.0;
        break;
    }
    
    return humedad;
}


//---Simulador de Luninosidad -------////long fotoceldafuncion()
long fotoceldafuncion(long semilla)
{
    //Inicializar el generador de numeros aleatorios
    randomSeed(semilla);
    return random(1023);
}

int LeerLuminosidad(int luminosidadPin)
{
    //Dado que se esta comn un ESP y no hay más puertos analogicos se simulatura
    //Simular lectura de fotocelda 

    //float luminosidad = fotoceldafuncion(luminosidadPin);

    float luminosidad = analogRead(luminosidadPin);
    return luminosidad;
}

//--------------- SECCION DE INTERACCIÓN CON ACTUADORES --------------- 
int LeerEstadoActuador (int actuadorPin)
{
    return digitalRead(actuadorPin);
}

void CambiarEstadoActuador(int actuadorPin, String nombreActuador)
{
    int estadoActual = digitalRead(actuadorPin);
    if (estadoActual ==1)
    {
        digitalWrite(actuadorPin,0);
    }
    else
    {
        digitalWrite(actuadorPin,1);
    }
    ImprimirEstadoActuador(actuadorPin, nombreActuador);
}

//--------------- SECCION DE INTERACCIÓN DE SENSORES-ACTUADORES --------------- 
int UmbralMayorDeSensorActuador (float dato, float umbral, int actuadorPin)
{
    if(dato > umbral){
        digitalWrite(actuadorPin, 1); 
        delay(1000);
        return 1;
    }  
    else{
        digitalWrite(actuadorPin, 0);  
        delay(10); 
        return 0;
    } 
}

int UmbralMenorDeSensorActuador(float dato, float umbral, int actuadorPin)
{
    if(dato < umbral){
        digitalWrite(actuadorPin, 1); 
        delay(1000);
        return 1;
    }  
    else{
        digitalWrite(actuadorPin, 0);  
        delay(10); 
        return 0;
    } 
}

int UmbralDualLuzTemperaturaActuador(float luminosidad, float temperatura, float umbralLuz, float umbralTempMin, float apagadoTempMax, int actuadorPin)
{
    // Condiciones para ENCENDER el bombillo:
    // 1. Luminosidad > umbralLuz (necesita luz artificial porque hay poca luz)
    // 2. Temperatura < umbralTempMin (necesita calor)
    
    // Condiciones para APAGAR:
    // - Temperatura >= apagadoTempMax (ya está caliente suficiente)
    // - Luminosidad <= umbralLuz Y temperatura >= umbralTempMin (hay suficiente luz y caloor)
    
    bool necesitaLuz = (luminosidad > umbralLuz);
    bool necesitaCalor = (temperatura < umbralTempMin);
    bool muyCaliente = (temperatura >= apagadoTempMax);
    
    if (muyCaliente) {
        // Si está muy caliente, apagar siempre
        digitalWrite(actuadorPin, 0);
        return 0;
    }
    else if (necesitaLuz || necesitaCalor) {
        // Encender si necesita luz O calor
        digitalWrite(actuadorPin, 1);
        delay(100);
        return 1;
    }
    else {
        // Apagar si no necesita ni luz ni calor
        digitalWrite(actuadorPin, 0);
        return 0;
    }
}

int UmbralTemperaturaConAlarma(float temperatura, float umbralVentilador, float umbralAlarma, int ventiladorPin, int buzzerPin)
{
    // Histeresis para evitar encendido/apagado constante
    float histeresisVentilador = 2.0; // Apagar ventilador a umbralVentilador - 2°C
    
    if(temperatura >= umbralAlarma){
        // Temperatura crítica: ventilador Y alarma
        digitalWrite(ventiladorPin, 1);
        digitalWrite(buzzerPin, 1);
        delay(100);
        return 1;
    }
    else if(temperatura >= umbralVentilador){
        // Temperatura alta: solo ventilador, sin alarma
        digitalWrite(ventiladorPin, 1);
        digitalWrite(buzzerPin, 0);
        delay(100);
        return 1;
    }
    else if(temperatura <= (umbralVentilador - histeresisVentilador)){
        // Temperatura normal: apagar ambos
        digitalWrite(ventiladorPin, 0);
        digitalWrite(buzzerPin, 0);
        return 0;
    }
    else {
        // Zona de histéresis: mantener estado actual del ventilador
        digitalWrite(buzzerPin, 0);
        return digitalRead(ventiladorPin);
    }
}

//--------------- SECCION DE INTERACCIÓN M2H --------------- 
void ImprimirValorSensor(float dato, String entidaddeInteres,String simboloMedida)
{
    //Imprimir el dato reportado
    Serial.print(entidaddeInteres);
    Serial.print(": ");
    Serial.print(dato);
    Serial.print(" ");
    Serial.println(simboloMedida);
}

void ImprimirEstadoActuador (int actuadorPin,String nombreActuador)
{
    if (digitalRead(actuadorPin) == 1)
    {
        Serial.print(nombreActuador);
        Serial.println(" Encendido");
    }
    else
    {
        Serial.print(nombreActuador);
        Serial.println(" Apagado");
    }
}
