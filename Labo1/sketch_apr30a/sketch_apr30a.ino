#define CAPTEUR_PIN 34  // Broche analogique utilisée pour le capteur

void setup() {
  Serial.begin(9600);  // Démarre la communication série
  Serial.println("Début de la lecture du capteur de luminosité...");
}

void loop() {
  int valeur = analogRead(CAPTEUR_PIN);  // Lire la valeur analogique (0 à 4095)
  Serial.print("Valeur du capteur : ");
  Serial.println(valeur);  // Affiche la valeur brute

  delay(1000);  // Attendre 500 millisecondes entre les lectures
}