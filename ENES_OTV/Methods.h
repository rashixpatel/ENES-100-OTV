#ifndef METHODS_H
#define METHODS_H

#include <Arduino.h>
#include <math.h>
#include "Pins.h"
#include "Drive.h"
#include "Navigation.h"
#include "Sensors.h"
#include "Vision.h"

// Objects defined in ENES_OTV.ino
extern Navigation navigation;
extern Ultrasonic ultrasonic;
extern HallEffect hall;
extern MecanumDrive drive;

// Mission-specific objects
DutyCycle dutySensor(OUTPUT_PIN1);
Motor winchMotor(ENA_PIN3, IN1_PIN3, IN2_PIN3);

float wrapAngleError(float error) {
  const float PI_F = 3.14159265f;
  const float TWO_PI_F = 6.2831853f;

  while (error > PI_F) {
    error -= TWO_PI_F;
  }
  while (error < -PI_F) {
    error += TWO_PI_F;
  }
  return error;
}

// Turns in place to targetTheta using proportional speed + minimum breakaway floor
void turnToAngle(MecanumDrive &drive, float targetTheta, unsigned long timeoutMs = 12000) {
  const float threshold = 0.10f;
  unsigned long startTime = millis();

  while ((millis() - startTime) < timeoutMs) {
    float errorTheta = wrapAngleError(targetTheta - getCurrentTheta());
    if (fabsf(errorTheta) < threshold) {
      break;
    }

    // Negated sign so positive errorTheta turns toward targetTheta
    float turnCmd = constrain(-errorTheta * 0.35f, -0.35f, 0.35f);
    if (turnCmd > 0.0f && turnCmd < 0.16f) turnCmd = 0.16f;
    if (turnCmd < 0.0f && turnCmd > -0.16f) turnCmd = -0.16f;

    drive.move(0.0f, 0.0f, turnCmd);
    delay(25);
  }

  drive.stop();
  delay(150);
}

void alignMission(MecanumDrive &drive, unsigned long timeoutMs = 15000) {
  float currentY = getCurrentY();
  unsigned long visionWaitStart = millis();

  while (fabsf(currentY) < 0.001f && (millis() - visionWaitStart) < 1500) {
    delay(100);
    currentY = getCurrentY();
  }

  float targetTheta = 0.0f;
  if (currentY < 1.0f) {
    Enes100.println("bottom");
    targetTheta = -1.5707963f; // Face -Y (down toward bottom)
  } else {
    Enes100.println("top");
    targetTheta = 1.5707963f; // Face +Y (up toward top)
  }

  turnToAngle(drive, targetTheta, timeoutMs);
}

void reachMission(MecanumDrive &drive, LimitSwitch &limitswitch, unsigned long timeoutMs = 15000) {
  unsigned long startTime = millis();

  while (!limitswitch.pressed() && (millis() - startTime) < timeoutMs) {
    drive.move(0.0f, 0.4f, 0.0f);
    delay(20);
  }

  drive.stop();
  delay(1000);
}

void probeAndSense() {
  // Lower probe
  winchMotor.motorSetPow(-0.5f);

  unsigned long startTime = millis();
  while ((millis() - startTime) < 5000) {
    if (hall.detected()) {
      Serial.println("Magnetism detected");
    } else {
      Serial.println("No magnetism detected");
    }

    float duty = dutySensor.getDutyCycle();
    if (duty >= 0.0f) {
      Serial.print("Duty Cycle: ");
      Serial.print(duty);
      Serial.println("%");
    } else {
      Serial.println("No signal detected");
    }

    delay(1000);
  }

  // Pause and raise probe back up, then stop motor
  winchMotor.motorSetPow(0.0f);
  delay(500);

  winchMotor.motorSetPow(0.7f);
  delay(6000);

  winchMotor.motorSetPow(0.0f);
}

// Backs up, drops below (-Y), drives past obstacle width in travelDirection (+1 right, -1 left), then returns to targetY
void avoidObstacle(MecanumDrive &drive, int travelDirection, float targetY) {
  drive.stop();
  Enes100.println("Obstacle detected! Avoiding...");
  delay(150);

  // 1. Back up while obstacle is within ~15-20 cm
  unsigned long backupStart = millis();
  while ((millis() - backupStart) < 1500) {
    float distCm = ultrasonic.getDistanceCm();
    if (distCm <= 0.0f || distCm >= 20.0f) break;
    drive.move(0.0f, -0.25f, 0.0f);
    delay(50);
  }
  drive.stop();
  delay(150);

  // 2. Step downward (-Y) by ~0.45 m to clear obstacle height
  turnToAngle(drive, -1.5707963f);
  float bypassStartY = getCurrentY();
  unsigned long downStart = millis();
  while (getCurrentY() > (bypassStartY - 0.45f) && (millis() - downStart) < 6000) {
    drive.move(0.0f, 0.30f, 0.0f);
    delay(50);
  }
  drive.stop();
  delay(150);

  // 3. Drive past obstacle (~0.90 m in X) while watching for a second obstacle ahead
  float bypassTheta = (travelDirection > 0) ? 0.0f : 3.14159265f;
  turnToAngle(drive, bypassTheta);

  float bypassStartX = getCurrentX();
  unsigned long acrossStart = millis();
  while ((millis() - acrossStart) < 10000) {
    float currentX = getCurrentX();
    if (travelDirection > 0 && currentX >= (bypassStartX + 0.90f)) break;
    if (travelDirection < 0 && currentX <= (bypassStartX - 0.90f)) break;

    float distCm = ultrasonic.getDistanceCm();
    if (distCm > 0.0f && distCm < 18.0f) {
      turnToAngle(drive, 1.5707963f);
      drive.move(0.0f, 0.28f, 0.0f);
      delay(300);
      drive.stop();
      turnToAngle(drive, bypassTheta);
    }

    drive.move(0.0f, 0.30f, 0.0f);
    delay(50);
  }
  drive.stop();
  delay(150);

  // 4. Return back up to targetY, then re-face travelDirection
  turnToAngle(drive, 1.5707963f);
  unsigned long upStart = millis();
  while (getCurrentY() < (targetY - 0.05f) && (millis() - upStart) < 6000) {
    drive.move(0.0f, 0.30f, 0.0f);
    delay(50);
  }
  drive.stop();
  delay(150);

  turnToAngle(drive, bypassTheta);
}

// Drives horizontally to targetX while holding targetY and triggering avoidObstacle() on close readings
void driveAlongXWithAvoidance(MecanumDrive &drive, float targetX, float targetY, int travelDirection) {
  float heading = (travelDirection > 0) ? 0.0f : 3.14159265f;
  turnToAngle(drive, heading);

  unsigned long startTime = millis();
  while ((millis() - startTime) < 20000) {
    float currentX = getCurrentX();
    if (travelDirection > 0 && currentX >= (targetX - 0.05f)) break;
    if (travelDirection < 0 && currentX <= (targetX + 0.05f)) break;

    float distCm = ultrasonic.getDistanceCm();
    if (distCm > 0.0f && distCm < 22.0f) {
      avoidObstacle(drive, travelDirection, targetY);
      turnToAngle(drive, heading);
    }

    float errorY = targetY - getCurrentY();
    float steer = constrain(-errorY * 0.35f, -0.15f, 0.15f);
    if (travelDirection < 0) steer = -steer;

    drive.move(0.0f, 0.30f, steer);
    delay(50);
  }

  drive.stop();
}

void navigateObstacle1() {
  // Back away from the mission site before turning toward the obstacle lane
  unsigned long backupStart = millis();
  while ((millis() - backupStart) < 1000) {
    drive.move(0.0f, -0.25f, 0.0f);
    delay(50);
  }
  drive.stop();
  delay(150);

  float currentY = getCurrentY();
  int dir = (getCurrentX() < 2.0f) ? 1 : -1;
  float heading = (dir > 0) ? 0.0f : 3.14159265f;

  turnToAngle(drive, heading);
  driveAlongXWithAvoidance(drive, 1.50f, currentY, dir);
}

void navigateObstacle2() {
  float currentY = getCurrentY();
  int dir = (getCurrentX() < 2.4f) ? 1 : -1;
  driveAlongXWithAvoidance(drive, 2.35f, currentY, dir);
}

void navigateToEnd() {
  driveAlongXWithAvoidance(drive, 3.00f, 1.40f, 1);
  driveAlongXWithAvoidance(drive, 3.70f, 1.40f, 1);
  drive.stop();
}

#endif