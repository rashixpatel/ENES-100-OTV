
#ifndef MISSION_H
#define MISSION_H

#include <Arduino.h>
#include "Pins.h"
#include "Drive.h"
#include "Navigation.h"
#include "Sensors.h"
#include "Vision.h"

// Objects declared in main .ino file
extern Navigation navigation;
extern Ultrasonic ultrasonic;
extern HallEffect hall;

// Mission-specific objects
DutyCycle dutySensor(OUTPUT_PIN1);
Motor winchMotor(ENA_PIN3, IN1_PIN3, IN2_PIN3);


void alignMission(MecanumDrive &drive, float &targetX, float &targetY, unsigned long timeoutMs = 15000) {
  float currentY = getCurrentY();
  float targetTheta = 0.0f;
  targetX = 0.55f;

  if (currentY < 1.0f) {
    // At bottom so face top 
    Enes100.println("bottom");
    targetY = 1.45f;
    targetTheta = 1.5707963f; // +PI/2 
  } else {
    // At top so face bottom 
    Enes100.println("top");
    targetY = 0.55f;
    targetTheta = -1.5707963f; // -PI/2 
  }

  unsigned long startTime = millis();
  float currentTheta = getCurrentTheta();
  float angleError = targetTheta - currentTheta;

  while (fabsf(angleError) > 0.1f && (millis() - startTime) < timeoutMs) {
    if (angleError > 0.0f) {
      drive.move(0.0f, 0.0f, 0.3f);
    } else {
      drive.move(0.0f, 0.0f, -0.3f);
    }

    delay(50);
    currentTheta = getCurrentTheta();
    angleError = targetTheta - currentTheta;
  }

  drive.stop();
}


void reachMission(MecanumDrive &drive, LimitSwitch &limitswitch) {
    unsigned long startTime = millis();

    while (!limitswitch.pressed() &&
           (millis() - startTime < 15000)) {
        drive.move(0, 0.5, 0);
    }

    drive.stop();
    delay(5000);
}


void probeAndSense() {
    winchMotor.motorSetPow(0.5f);

    unsigned long startTime = millis();

    while ((millis() - startTime) < 5000) {
        if (hall.detected()) {
            Serial.println("Magnetism detected");
        } else {
            Serial.println("No magnetism detected");
        }

        float duty = dutySensor.getDutyCycle();

        if (duty >= 0) {
            Serial.print("Duty Cycle: ");
            Serial.print(duty);
            Serial.println("%");
        } else {
            Serial.println("No signal detected");
        }

        delay(1000);
    }

    winchMotor.motorSetPow(0.0);
    delay(500);

    winchMotor.motorSetPow(-0.5);
    delay(5000);

    winchMotor.motorSetPow(0.0);
}


void navigateObstacle1() {

    // Back up from the pylon
    if (!navigation.goToXY(0.5, 1))
        return;

    // Rotate 90 degrees
    if (!navigation.setHeading(PI / 2))
        return;

    // Move to center of leftmost obstacle
    if (!navigation.goToXY(1.2, 0.3))
        return;

    if (ultrasonic.getDistanceCm() < 0)
        return;

    // Move to center of second obstacle
    if (!navigation.goToXY(1.2, 1.0))
        return;

    if (ultrasonic.getDistanceCm() < 0)
        return;

    // Move to center of third obstacle
    if (!navigation.goToXY(1.2, 1.7))
        return;
}


void navigateObstacle2() {

    float startY = getCurrentY();

    // Move forward in X direction
    if (!navigation.goToXY(1.9, startY))
        return;

    // Starting closer to the bottom
    if (fabsf(startY - 0.3f) < fabsf(startY - 1.7f)) {

        if (!navigation.goToXY(1.9, 0.3))
            return;

        if (ultrasonic.getDistanceCm() < 0)
            return;

        if (!navigation.goToXY(1.9, 1.0))
            return;

        if (ultrasonic.getDistanceCm() < 0)
            return;

        if (!navigation.goToXY(1.9, 1.7))
            return;
    }

    // Starting closer to the top
    else {

        if (!navigation.goToXY(1.9, 1.7))
            return;

        if (ultrasonic.getDistanceCm() < 0)
            return;

        if (!navigation.goToXY(1.9, 1.0))
            return;

        if (ultrasonic.getDistanceCm() < 0)
            return;

        if (!navigation.goToXY(1.9, 0.3))
            return;
    }
}


void navigateToEnd() {

    if (!navigation.goToXY(3.0, 1.5))
        return;

    if (!navigation.goToXY(3.8, 1.5))
        return;
}

#endif
