#ifndef NAVIGATION_H
#define NAVIGATION_H

#include <Arduino.h>
#include <math.h>
#include "Drive.h"
#include "Vision.h"

class Navigation {
private:
  MecanumDrive &drive;

  float wrapAngle(float error) {
    while (error > PI) error -= 2.0f * PI;
    while (error < -PI) error += 2.0f * PI;
    return error;
  }

public:
  Navigation(MecanumDrive &driveSystem)
    : drive(driveSystem) {}

  void stop() {
    drive.stop();
  }

  // Step 1: Turn in place to face a specific angle (radians)
  bool setHeading(float targetTheta, unsigned long timeout = 10000) {
    unsigned long startTime = millis();

    while ((millis() - startTime) < timeout) {
      float error = wrapAngle(targetTheta - getCurrentTheta());

      if (fabsf(error) < 0.12f) { // Within ~7 degrees
        stop();
        return true;
      }

      // Turn slowly so we don't overshoot
      float turnSpeed = (error > 0.0f) ? 0.22f : -0.22f;
      drive.move(0.0f, 0.0f, turnSpeed);
      delay(40);
    }

    stop();
    return false;
  }

  // Step 2: Face the target point, then drive straight to it
  bool goToXY(float targetX, float targetY, unsigned long timeout = 20000) {
    float dx = targetX - getCurrentX();
    float dy = targetY - getCurrentY();

    // First, turn to face the destination
    float angleToTarget = atan2f(dy, dx);
    setHeading(angleToTarget, 8000);

    // Next, drive straight forward until we arrive
    unsigned long startTime = millis();
    while ((millis() - startTime) < timeout) {
      dx = targetX - getCurrentX();
      dy = targetY - getCurrentY();
      float distance = sqrtf(dx * dx + dy * dy);

      if (distance < 0.12f) { // Within 12 cm
        stop();
        return true;
      }

      // Gentle steering correction while driving forward
      float headingError = wrapAngle(atan2f(dy, dx) - getCurrentTheta());
      float steer = constrain(headingError * 0.4f, -0.15f, 0.15f);

      // Assumes drive.move(strafeX, forwardY, turnZ)
      drive.move(0.0f, 0.30f, steer);
      delay(40);
    }

    stop();
    return false;
  }
};

#endif