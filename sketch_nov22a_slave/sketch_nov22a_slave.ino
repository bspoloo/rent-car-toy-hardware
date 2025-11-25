#include <Wire.h>

// Pines L298N
const int ENA = 9;

const int IN1 = 2;
const int IN2 = 3;
const int IN3 = 4;
const int IN4 = 5;

const int ENB = 10;

// Velocidad (0-255)
const int SPEED = 255;

void setup() {
  // Configurar pines motores
  pinMode(ENA, OUTPUT);
  pinMode(IN1, OUTPUT);
  pinMode(IN2, OUTPUT);
  pinMode(IN3, OUTPUT);
  pinMode(IN4, OUTPUT);
  pinMode(ENB, OUTPUT);

  // Iniciar I2C como esclavo
  Wire.begin(0x08);
  Wire.onReceive(receiveEvent);

  // Detener motores inicialmente
  stopMotors(0);

  Serial.begin(115200);
  Serial.println("Arduino I2C Slave Ready");
}

void receiveEvent(int bytes) {
  Serial.print("recibiendo");
  char buf[32];
  int i = 0;

  while (Wire.available() && i < sizeof(buf) - 1) {
    buf[i++] = Wire.read();
  }
  buf[i] = '\0';

  String received = String(buf);

  int separator = received.indexOf('-');
  if (separator == -1) {
    return;
  }

  char cmd = received.substring(0, separator)[0];
  int speed = received.substring(separator + 1).toInt();

  executeCommand(cmd, speed);
}

void executeCommand(char cmd, int speed) {
  Serial.print("Command received: ");
  Serial.println(cmd);

  switch (cmd) {
    case 'F':  // Forward
      moveForward(speed);
      break;
    case 'B':  // Backward
      moveBackward(speed);
      break;
    case 'L':  // Left
      turnLeft(speed);
      break;
    case 'R':  // Right
      turnRight(speed);
      break;
    case 'S':  // Stop
      stopMotors(speed);
      break;
  }
}

void setMotorSpeed() {
  analogWrite(ENA, SPEED);
  analogWrite(ENB, SPEED);
}

void moveForward(int speed) {

  digitalWrite(IN1, LOW);
  digitalWrite(IN2, HIGH);
  digitalWrite(IN3, LOW);
  digitalWrite(IN4, HIGH);

  analogWrite(ENA, speed);
  analogWrite(ENB, speed);

  Serial.println("Moving: FORWARD");
}

void moveBackward(int speed) {
  digitalWrite(IN1, HIGH);
  digitalWrite(IN2, LOW);
  digitalWrite(IN3, HIGH);
  digitalWrite(IN4, LOW);

  analogWrite(ENA, speed);
  analogWrite(ENB, speed);

  Serial.println("Moving: BACKWARD");
}

void turnLeft(int speed) {
  digitalWrite(IN1, LOW);
  digitalWrite(IN2, HIGH);
  digitalWrite(IN3, HIGH);
  digitalWrite(IN4, LOW);

  analogWrite(ENA, speed);
  analogWrite(ENB, speed);

  Serial.println("Moving: LEFT");
}

void turnRight(int speed) {
  digitalWrite(IN1, HIGH);
  digitalWrite(IN2, LOW);
  digitalWrite(IN3, LOW);
  digitalWrite(IN4, HIGH);

  analogWrite(ENA, speed);
  analogWrite(ENB, speed);

  Serial.println("Moving: RIGHT");
}

void stopMotors(int speed) {
  digitalWrite(IN1, LOW);
  digitalWrite(IN2, LOW);
  digitalWrite(IN3, LOW);
  digitalWrite(IN4, LOW);

  analogWrite(ENA, speed);
  analogWrite(ENB, speed);

  Serial.println("Moving: STOP");
}

void loop() {
  delay(100);
}