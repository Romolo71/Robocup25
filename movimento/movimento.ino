#include <Adafruit_VL53L0X.h>
#include <NewPing.h>

// Definizione dei pin per i sensori ultrasuoni
#define TRIGGER_PIN_1 51
#define ECHO_PIN_1 53
#define TRIGGER_PIN_2 47
#define ECHO_PIN_2 49
#define TRIGGER_PIN_3 43
#define ECHO_PIN_3 41

#define MAX_DISTANCE 200  // Distanza massima in cm

// Creazione degli oggetti NewPing per ciascun sensore ultrasuoni
NewPing sonar1(TRIGGER_PIN_1, ECHO_PIN_1, MAX_DISTANCE);
NewPing sonar2(TRIGGER_PIN_2, ECHO_PIN_2, MAX_DISTANCE);
NewPing sonar3(TRIGGER_PIN_3, ECHO_PIN_3, MAX_DISTANCE);

// Definizione degli indirizzi I2C per i sensori laser
#define LOX1 0x30
#define LOX2 0x31
#define LOX3 0x32

// Pin di spegnimento dei sensori laser (XSHUT)
#define XS_LOX1 22
#define XS_LOX2 26
#define XS_LOX3 28

// Oggetti per i sensori laser
Adafruit_VL53L0X lox1 = Adafruit_VL53L0X();
Adafruit_VL53L0X lox2 = Adafruit_VL53L0X();
Adafruit_VL53L0X lox3 = Adafruit_VL53L0X();

// Variabili per le letture dei sensori
VL53L0X_RangingMeasurementData_t measure1;
VL53L0X_RangingMeasurementData_t measure2;
VL53L0X_RangingMeasurementData_t measure3;

double sensor1, sensor2, sensor3;
float media;

unsigned long previousMillis = 0;  // Variabile per il controllo del tempo
const long interval = 100;  // Intervallo per le letture (100ms)

int AENA = 34;
int AIN1 = 2;
int AIN2 = 3;
int AIN3 = 4;
int AIN4 = 5;
int AENB = 36;
int BENA = 30;
int BIN1 = 6;
int BIN2 = 7;
int BIN3 = 8;
int BIN4 = 9;
int BENB = 32;

#define max 12
int pin_easy[max] = {34, 36, 30, 32, 2, 3, 4, 5, 6, 7, 8, 9};

// Funzione per impostare gli indirizzi dei sensori
void setID() {
  // Reset dei sensori
  digitalWrite(XS_LOX1, LOW);
  digitalWrite(XS_LOX2, LOW);
  digitalWrite(XS_LOX3, LOW);
  delay(10);
  digitalWrite(XS_LOX1, HIGH);
  digitalWrite(XS_LOX2, HIGH);
  digitalWrite(XS_LOX3, HIGH);

  // Attiva LOX1 e resetta gli altri sensori
  digitalWrite(XS_LOX1, HIGH);
  digitalWrite(XS_LOX2, LOW);
  digitalWrite(XS_LOX3, LOW);

  // Inizializza LOX1
  if (!lox1.begin(LOX1)) {
    Serial.println(F("Failed to boot LOX1 VL53L0X"));
    while (1);
  }

  // Inizializza LOX2
  digitalWrite(XS_LOX2, HIGH);
  delay(10);

  if (!lox2.begin(LOX2)) {
    Serial.println(F("Failed to boot LOX2 VL53L0X"));
    while (1);
  }

  // Inizializza LOX3
  digitalWrite(XS_LOX3, HIGH);
  delay(10);

  if (!lox3.begin(LOX3)) {
    Serial.println(F("Failed to boot LOX3 VL53L0X"));
    while (1);
  }
}

// Funzione per leggere i sensori laser
void readLOX() {
  lox1.rangingTest(&measure1, false);
  lox2.rangingTest(&measure2, false);
  lox3.rangingTest(&measure3, false);

  // Salvataggio delle letture dei sensori laser
  if (measure1.RangeStatus != 4) {   // Se non fuori portata
    sensor1 = measure1.RangeMilliMeter;
  }

  if (measure2.RangeStatus != 4) {   // Se non fuori portata
    sensor2 = measure2.RangeMilliMeter;
  }

  if (measure3.RangeStatus != 4) {   // Se non fuori portata
    sensor3 = measure3.RangeMilliMeter;
  }
}

void sensorConfig() {
  lox1.configSensor(Adafruit_VL53L0X::VL53L0X_SENSE_DEFAULT);
  lox2.configSensor(Adafruit_VL53L0X::VL53L0X_SENSE_DEFAULT);
  lox3.configSensor(Adafruit_VL53L0X::VL53L0X_SENSE_DEFAULT);
}

void setup() {
  // Inizializza i pin dei motori
  for (int i = 0; i < max; i++) pinMode(pin_easy[i], OUTPUT);

  Serial.begin(9600);
  while (!Serial) {
    delay(1);
  }

  // Inizializza i pin XSHUT per i sensori laser
  pinMode(XS_LOX1, OUTPUT);
  pinMode(XS_LOX2, OUTPUT);
  pinMode(XS_LOX3, OUTPUT);

  Serial.println("Starting...");
  setID();
  sensorConfig();
}

void loop() {
  // Leggi la distanza dagli ultrasuoni
  int distance1 = sonar1.ping_cm();
  int distance2 = sonar2.ping_cm();
  int distance3 = sonar3.ping_cm();
  media = (distance1 + distance2 + distance3) / 3.0;

  // Leggi i sensori laser a intervalli
  unsigned long currentMillis = millis();
  if (currentMillis - previousMillis >= interval) {
    previousMillis = currentMillis;
    readLOX();
  }

  Serial.print("Media Distanza: ");
  Serial.println(media);

  // Se la media delle letture degli ultrasuoni è inferiore a 20 cm, ferma il robot
  if (media < 15) {
    fermo(); // Ferma subito il robot

    // Compara i sensori laser e decidi la direzione
    if (sensor1 > sensor2 && sensor1 > sensor3) {
      giraSx(); // Girare a sinistra
    } else if (sensor2 > sensor1 && sensor2 > sensor3) {
      giraDx(); // Girare a destra
    } else {
      // Se entrambi i sensori sono uguali, puoi scegliere un'azione predefinita
      giraSx(); // Puoi cambiare la logica se necessario
    }
  } else {
    avanti(); // Continua a muoversi in avanti
  }
}

void avanti() {
  digitalWrite(AENA, HIGH);
  digitalWrite(AENB, HIGH);
  digitalWrite(BENA, HIGH);
  digitalWrite(BENB, HIGH);
  analogWrite(AIN1, 0);
  analogWrite(AIN2, 255);
  analogWrite(AIN3, 255);
  analogWrite(AIN4, 0);
  analogWrite(BIN1, 255);
  analogWrite(BIN2, 0);
  analogWrite(BIN3, 0);
  analogWrite(BIN4, 255);
}

void fermo() {
  digitalWrite(AENA, LOW);
  digitalWrite(AENB, LOW);
  digitalWrite(BENA, LOW);
  digitalWrite(BENB, LOW);
  analogWrite(AIN1, 0);
  analogWrite(AIN2, 0);
  analogWrite(AIN3, 0);
  analogWrite(AIN4, 0);
  analogWrite(BIN1, 0);
  analogWrite(BIN2, 0);
  analogWrite(BIN3, 0);
  analogWrite(BIN4, 0);
}

void giraSx() {
  digitalWrite(AENA, HIGH);
  digitalWrite(AENB, HIGH);
  digitalWrite(BENA, HIGH);
  digitalWrite(BENB, HIGH);
  analogWrite(AIN1, 255);
  analogWrite(AIN2, 0);
  analogWrite(AIN3, 0);
  analogWrite(AIN4, 255);
  analogWrite(BIN1, 255);
  analogWrite(BIN2, 0);
  analogWrite(BIN3, 0);
  analogWrite(BIN4, 255);
  delay(850);  // Puoi modificare questo tempo in base alla velocità di rotazione
}

void giraDx() {
  digitalWrite(AENA, HIGH);
  digitalWrite(AENB, HIGH);
  digitalWrite(BENA, HIGH);
  digitalWrite(BENB, HIGH);
  analogWrite(AIN1, 0);
  analogWrite(AIN2, 255);
  analogWrite(AIN3, 255);
  analogWrite(AIN4, 0);
  analogWrite(BIN1, 0);
  analogWrite(BIN2, 255);
  analogWrite(BIN3, 255);
  analogWrite(BIN4, 0);
  delay(850);  // Puoi modificare questo tempo in base alla velocità di rotazione
}