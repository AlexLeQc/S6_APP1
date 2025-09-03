// ------------------------------------
// Raphael Bouchard - bour0703
// Alexis Guérard - guea0903
// Fichier pour la station des capteurs
// 6 mai 2025
// ------------------------------------

#include <Wire.h>
#include <Adafruit_DPS310.h>
#include <BLEDevice.h>
#include <BLEServer.h>
#include <BLEUtils.h>
#include <BLE2902.h>
#include <string>
#include "SparkFun_Weather_Meter_Kit_Arduino_Library.h"

#define SERVICE_UUID           "14fa21aa-4c85-4ff8-972e-463fcfdc4f33"
#define CHARACTERISTIC_UUID_RX "14fa21aa-4c85-4ff8-972e-463fcfdc4f33"
#define CHARACTERISTIC_UUID_TX "14fa21aa-4c85-4ff8-972e-463fcfdc4f33"

// Définition des PIN pour UART
#define RX_PIN 26
#define TX_PIN 25

// Déclaration du capteur DPS310
Adafruit_DPS310 dps;

// Définition des broches
const int pinLuminosite = 34;
const int pinDHT = 16;
const int pinDirection = 35;
const int pinVitesse = 27;
const int pinPluie = 19;

SFEWeatherMeterKit weatherMeterKit(pinDirection, pinVitesse, pinPluie);

static char displayTable[512] = {'\0'};
static String displayString;

BLEServer *pServer = NULL;
BLECharacteristic * pTxCharacteristic;
bool deviceConnected = false;
bool oldDeviceConnected = false;
uint8_t txValue = 0;

static bool nouveauData = false;

// Variables globales pour les valeurs
float humiditeDHT11, temperatureDPS, pressionDPS;
float pourcentageLum;
const char* directionVent;
float vitesseVent = 0.00;
float pluie;

class MyServerCallbacks: public BLEServerCallbacks {
    void onConnect(BLEServer* pServer) {
      deviceConnected = true;
    };

    void onDisconnect(BLEServer* pServer) {
      deviceConnected = false;
    }
};

class MyCallbacks: public BLECharacteristicCallbacks {
    void onWrite(BLECharacteristic *pCharacteristic) {
      String rxValue = pCharacteristic->getValue();

      if (rxValue.length() > 0) {
        Serial.print("Received Value: ");
        for (int i = 0; i < rxValue.length(); i++)
          Serial.print(rxValue[i]);

        Serial.println();
      }
    }
};

// =======================
// SETUP
// =======================
void setup() {
  Serial.begin(115200);
  Serial2.begin(115200, SERIAL_8N1, RX_PIN, TX_PIN);
  // Initialisation du DPS310
  if (!dps.begin_I2C()) {
    Serial.println("Erreur : capteur DPS310 non détecté !");
    while (1);
  }

  #ifdef SFE_WMK_PLAFTORM_UNKNOWN
    // The platform you're using hasn't been added to the library, so the
    // expected ADC values have been calculated assuming a 10k pullup resistor
    // and a perfectly linear 16-bit ADC. Your ADC likely has a different
    // resolution, so you'll need to specify it here:
    weatherMeterKit.setADCResolutionBits(10);
    
    Serial.println(F("Unknown platform! Please edit the code with your ADC resolution!"));
    Serial.println();
  #endif

  weatherMeterKit.begin();

  Serial.println("Tous les capteurs sont initialisés.");

  // Create the BLE Device
  BLEDevice::init("Station de base");

  // Create the BLE Server
  pServer = BLEDevice::createServer();
  pServer->setCallbacks(new MyServerCallbacks());

  // Create the BLE Service
  BLEService *pService = pServer->createService(SERVICE_UUID);

  // Create a BLE Characteristic
  pTxCharacteristic = pService->createCharacteristic(
                    CHARACTERISTIC_UUID_TX,
                    BLECharacteristic::PROPERTY_NOTIFY
                  );
                      
  pTxCharacteristic->addDescriptor(new BLE2902());
  
  BLECharacteristic * pRxCharacteristic = pService->createCharacteristic(
                       CHARACTERISTIC_UUID_RX,
                      BLECharacteristic::PROPERTY_WRITE
                    );  

  pRxCharacteristic->setCallbacks(new MyCallbacks());

  // Start the service
  pService->start();

  // Start advertising
  pServer->getAdvertising()->addServiceUUID(pService->getUUID());
  pServer->getAdvertising()->start();
}

// =======================
// LOOP
// =======================
void loop() {
  lireLuminosite(pinLuminosite);
  lireDHT11(pinDHT);
  lireDPS310();
  lireDirection(pinDirection);
  lireVitesseVent();
  lirePluie(pinPluie);
  display();

  // Affichage des résultats
  // Serial.println("-------- Données capteurs --------");
  // Serial.printf("Luminosité           : %.1f %%\n", pourcentageLum);
  // Serial.printf("Humidité (DHT11)     : %.1f %%\n", humiditeDHT11);
  // //Serial.printf("Température (DHT11)  : %.1f °C\n", temperatureDHT);
  // Serial.printf("Température (DPS310) : %.2f °C\n", temperatureDPS);
  // Serial.printf("Pression (DPS310)    : %.2f kPa\n", pressionDPS);
  // Serial.printf("Direction du vent    : %s  \n", directionVent);
  // Serial.printf("Vitesse du vent      : %.2f km/h\n", vitesseVent);
  // Serial.printf("Pluie                : %2.4f mm\n", pluie);
  // Serial.println("----------------------------------\n");

  if (deviceConnected && nouveauData) {
        pTxCharacteristic->setValue("Nouvelle valeur à la station météo, Domingo est le meilleur");
        pTxCharacteristic->notify();
        envoyerUART();
        nouveauData = false;
      delay(10); // bluetooth stack will go into congestion, if too many packets are sent
  }

    // disconnecting
  if (!deviceConnected && oldDeviceConnected) {
        delay(500); // give the bluetooth stack the chance to get things ready
        pServer->startAdvertising(); // restart advertising
        Serial.println("start advertising");
        oldDeviceConnected = deviceConnected;
    }
    // connecting
  if (deviceConnected && !oldDeviceConnected) {
    // do stuff here on connecting
        oldDeviceConnected = deviceConnected;
    }

  delay(100);  // Pause entre les lectures
}

// =======================
// FONCTION : Luminosité analogique
// =======================
void lireLuminosite(int pin) {
  int val = analogRead(pin);
  if (val != pourcentageLum) {
    nouveauData = true;
  }
  pourcentageLum = val / (3.3/5 * 4096) * 100 ;
}

// =======================
// FONCTION : Direction du vent
// =======================
void lireDirection(int pin) {
  float valDirection = analogRead(pin)/ 4096.0 * 3.3f;

  static const char* directions[]     = {"N",   "NNE", "NE",  "NEE", "E",   "SEE", "SE",  "SSE", "S",   "SSW", "SW",  "SWW", "W",   "NWW", "NW",  "NNW"};
  static const float directionVals[]  = {0.81f, 0.67f, 1.94f, 1.84f, 3.18f, 2.62f, 2.87f, 2.18f, 2.47f, 1.20f, 1.39f, 0.13f, 0.17f, 0.08f, 0.47f, 0.28f};
  const int nbDirections = sizeof(directions) / sizeof(char*);

  float minDiff = 10.0f;  // plus grand que toutes les différences possibles
  int minIndex = -1;

  for (int i = 0; i < nbDirections; i++) {
    float diff = abs(valDirection - directionVals[i]);
    if (diff < minDiff) {
      minDiff = diff;
      minIndex = i;
    }
  }

  if (minIndex != -1) {
    if (directions[minIndex] != directionVent) {
      nouveauData = true;
    }
    directionVent = directions[minIndex];
  } else {
    directionVent = "?";
    Serial.println("Unknown direction");
  }
}

// =======================
// FONCTION : Vitesse du vent
// =======================
void lireVitesseVent() {

  if (vitesseVent == weatherMeterKit.getWindSpeed()){
    nouveauData = true;
  }
  vitesseVent = weatherMeterKit.getWindSpeed();

}

// =======================
// FONCTION : Pluie
// =======================
void lirePluie(int pin){
  if (pluie == weatherMeterKit.getTotalRainfall()){
    nouveauData = true;
  }
  pluie = weatherMeterKit.getTotalRainfall();
}

// =======================
// FONCTION : Capteur DHT11
// =======================
void lireDHT11(int pin) {
  int i, j;
  int duree[42];
  unsigned long pulse;
  byte data[5];

  float humidite = -1;

  pinMode(pin, OUTPUT_OPEN_DRAIN);
  digitalWrite(pin, HIGH);
  delay(250);
  digitalWrite(pin, LOW);
  delay(20);
  digitalWrite(pin, HIGH);
  delayMicroseconds(40);
  pinMode(pin, INPUT_PULLUP);

  while (digitalRead(pin) == HIGH);
  i = 0;
  do {
    pulse = pulseIn(pin, HIGH);
    duree[i] = pulse;
    i++;
  } while (pulse != 0 && i < 42);

  if (i == 42) {
    for (i = 0; i < 5; i++) {
      data[i] = 0;
      for (j = ((8 * i) + 1); j < ((8 * i) + 9); j++) {
        data[i] = data[i] * 2;
        if (duree[j] > 50) {
          data[i] = data[i] + 1;
        }
      }
    }
    if ((data[0] + data[1] + data[2] + data[3]) == data[4]) {
      humidite = data[0] + (data[1] / 256.0);
      if (humidite != humiditeDHT11){
        nouveauData = true;
      }
      humiditeDHT11 = humidite;

    } else {
      Serial.println("Erreur checksum DHT11");
    }
  } else {
    Serial.println("Erreur timing DHT11");
  }

}

// =======================
// FONCTION : DPS310 (pression + température)
// =======================
void lireDPS310() {
  sensors_event_t temperatureEvent, pressureEvent;
  dps.getEvents(&temperatureEvent, &pressureEvent);

  float temperature = temperatureEvent.temperature;
  if (temperature != temperatureDPS) {
    nouveauData = true;
  }
  temperatureDPS = temperature;
  float pression = pressureEvent.pressure * 0.1;  // hPa → kPa
  if (pression != pressionDPS){
    nouveauData = true;
  }
  pressionDPS = pression;
}

// =======================
// FONCTION : Display les valeurs Pour BLE
// =======================
static inline void display()
{
  sprintf(displayTable,"\n"
                "Pression = %5.2fkPa\n"
                "Temperature = %4.2f degreC\n"
                "Vitesse = %2.2f km/h\n"
                "Humidite = %2.1f %%\n"
                "Lumiere = %4.0f %%\n"
                "Direction = %s\n"
                "Niveau d'eau = %2.4f mm\n",
                pressionDPS, temperatureDPS, vitesseVent, humiditeDHT11, pourcentageLum, directionVent, pluie);
                displayString = displayTable;
}

// =======================
// FONCTION : Envoyer les valeurs en UART
// =======================
void envoyerUART() {
  Serial2.println("===== Données météo =====");
  Serial2.printf("Pression      : %.2f kPa\n", pressionDPS);
  Serial2.printf("Température   : %.2f °C\n", temperatureDPS);
  Serial2.printf("Humidité      : %.1f %%\n", humiditeDHT11);
  Serial2.printf("Luminosité    : %.0f %%\n", pourcentageLum);
  Serial2.printf("Vent (dir)    : %s\n", directionVent);
  Serial2.printf("Vent (vit)    : %.2f km/h\n", vitesseVent);
  Serial2.printf("Pluie         : %.4f mm\n", pluie);
  Serial2.println("==========================");
}