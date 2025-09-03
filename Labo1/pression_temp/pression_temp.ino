#include <Adafruit_DPS310.h>
#include <Wire.h>

Adafruit_DPS310 dps;

void setup() {
  Serial.begin(9600);
  while (!Serial);  // Attend que le port série soit prêt (utile sur certains PC)

  if (!dps.begin_I2C()) {
    Serial.println("Erreur : capteur DPS310 non détecté !");
    while (1); // Boucle infinie si le capteur n'est pas trouvé
  }

  Serial.println("Capteur DPS310 détecté.");
}

void loop() {
  sensors_event_t tempEvent, pressureEvent;

  // Lire température et pression
  dps.getEvents(&tempEvent, &pressureEvent);

  Serial.print("Température : ");
  Serial.print(tempEvent.temperature);
  Serial.println(" °C");

  Serial.print("Pression : ");
  Serial.print(pressureEvent.pressure * 100);  // hPa → Pa
  Serial.println(" Pa");

  delay(1000); // Pause de 1 seconde
}
