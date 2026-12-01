#include "Vision.h"
#include "Pins.h"
#include "Drive.h"
#include "Sensors.h"
#include "Navigation.h"
#include "Methods.h"


Motor frontLeft(ENA_PIN1, IN1_PIN1, IN2_PIN1, false);
Motor frontRight(ENB_PIN1, IN3_PIN1, IN4_PIN1, true);
Motor backLeft(ENA_PIN2, IN1_PIN2, IN2_PIN2, true);
Motor backRight(ENB_PIN2, IN3_PIN2, IN4_PIN2, true);


MecanumDrive drive(frontLeft, frontRight, backLeft, backRight);
Navigation nav(drive);


// Define the single global HallEffect object here
HallEffect hall(OUTPUT_PIN1, true);


const float LIMBO_PAST_X = 3.55f;
const float LIMBO_PAST_Y = 2.45f;


void setup() {
  Serial.begin(9600);


  drive.begin();
  hall.begin();
  dutySensor.begin();
  winchMotor.begin();
  beginVision();


  
}


void loop() {
  drive.move(0.0f, 0.5f, 0.0f);
  delay(3000);
}

