#include <Servo.h>

// Ultrasonic
#define TRIG_PIN 11
#define ECHO_PIN 12

Servo myServo;

// L298N #1 (Front + Middle)
#define ENA1 5
#define IN1_1 2
#define IN2_1 3

#define ENB1 6
#define IN3_1 4
#define IN4_1 7

// L298N #2 (Rear)
#define ENA2 9
#define IN1_2 A2
#define IN2_2 A3

#define ENB2 13
#define IN3_2 A0
#define IN4_2 A1

long duration;
int distance;
int leftDistance;
int rightDistance;

void setup()
{
  Serial.begin(9600);

  pinMode(TRIG_PIN, OUTPUT);
  pinMode(ECHO_PIN, INPUT);

  // Driver 1
  pinMode(ENA1, OUTPUT);
  pinMode(IN1_1, OUTPUT);
  pinMode(IN2_1, OUTPUT);
  pinMode(ENB1, OUTPUT);
  pinMode(IN3_1, OUTPUT);
  pinMode(IN4_1, OUTPUT);

  // Driver 2
  pinMode(ENA2, OUTPUT);
  pinMode(IN1_2, OUTPUT);
  pinMode(IN2_2, OUTPUT);
  pinMode(ENB2, OUTPUT);
  pinMode(IN3_2, OUTPUT);
  pinMode(IN4_2, OUTPUT);

  // Enable drivers
  digitalWrite(ENA1, HIGH);
  digitalWrite(ENB1, HIGH);
  digitalWrite(ENA2, HIGH);
  digitalWrite(ENB2, HIGH);

  myServo.attach(10);
  myServo.write(90);

  delay(1000);

  Serial.println("Rover Ready");
}

void loop()
{
  distance = getDistance();

  Serial.print("Front Distance: ");
  Serial.println(distance);

  if (distance > 40)
  {
    moveForward();
  }
  else
  {
    stopMotors();
    delay(300);

    // Check Right First
    myServo.write(20);
    delay(700);

    rightDistance = getDistance();

    Serial.print("Right Distance: ");
    Serial.println(rightDistance);

    // Right side clear
    if (rightDistance > 40)
    {
      myServo.write(90);
      delay(300);

      turnRight();
      delay(650);

      stopMotors();
      delay(100);

      moveForward();
      delay(400);

      stopMotors();
      delay(100);
    }
    else
    {
      // Check Left only if Right blocked
      myServo.write(160);
      delay(700);

      leftDistance = getDistance();

      Serial.print("Left Distance: ");
      Serial.println(leftDistance);

      myServo.write(90);
      delay(300);

      // Left side clear
      if (leftDistance > 40)
      {
        turnLeft();
        delay(650);

        stopMotors();
        delay(100);

        moveForward();
        delay(400);

        stopMotors();
        delay(100);
      }
      else
      {
        // Front, Right and Left all blocked
        moveBackward();
        delay(600);

        stopMotors();
        delay(200);
      }
    }
  }
}

int getDistance()
{
  digitalWrite(TRIG_PIN, LOW);
  delayMicroseconds(2);

  digitalWrite(TRIG_PIN, HIGH);
  delayMicroseconds(10);

  digitalWrite(TRIG_PIN, LOW);

  duration = pulseIn(ECHO_PIN, HIGH, 30000);

  if (duration == 0)
    return 400;

  return duration * 0.034 / 2;
}

void moveForward()
{
  digitalWrite(IN1_1, HIGH);
  digitalWrite(IN2_1, LOW);

  digitalWrite(IN3_1, HIGH);
  digitalWrite(IN4_1, LOW);

  digitalWrite(IN1_2, HIGH);
  digitalWrite(IN2_2, LOW);

  digitalWrite(IN3_2, HIGH);
  digitalWrite(IN4_2, LOW);
}

void moveBackward()
{
  digitalWrite(IN1_1, LOW);
  digitalWrite(IN2_1, HIGH);

  digitalWrite(IN3_1, LOW);
  digitalWrite(IN4_1, HIGH);

  digitalWrite(IN1_2, LOW);
  digitalWrite(IN2_2, HIGH);

  digitalWrite(IN3_2, LOW);
  digitalWrite(IN4_2, HIGH);
}

// CORRECTED LEFT TURN
void turnLeft()
{
  // Left Side Forward
  digitalWrite(IN1_1, HIGH);
  digitalWrite(IN2_1, LOW);

  digitalWrite(IN1_2, HIGH);
  digitalWrite(IN2_2, LOW);

  // Right Side Backward
  digitalWrite(IN3_1, LOW);
  digitalWrite(IN4_1, HIGH);

  digitalWrite(IN3_2, LOW);
  digitalWrite(IN4_2, HIGH);
}

// CORRECTED RIGHT TURN
void turnRight()
{
  // Left Side Backward
  digitalWrite(IN1_1, LOW);
  digitalWrite(IN2_1, HIGH);

  digitalWrite(IN1_2, LOW);
  digitalWrite(IN2_2, HIGH);

  // Right Side Forward
  digitalWrite(IN3_1, HIGH);
  digitalWrite(IN4_1, LOW);

  digitalWrite(IN3_2, HIGH);
  digitalWrite(IN4_2, LOW);
}

void stopMotors()
{
  digitalWrite(IN1_1, LOW);
  digitalWrite(IN2_1, LOW);

  digitalWrite(IN3_1, LOW);
  digitalWrite(IN4_1, LOW);

  digitalWrite(IN1_2, LOW);
  digitalWrite(IN2_2, LOW);

  digitalWrite(IN3_2, LOW);
  digitalWrite(IN4_2, LOW);
}