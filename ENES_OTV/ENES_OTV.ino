#include "Vision.h"
#include "Pins.h"
#include "Drive.h"
#include "Sensors.h"
#include "Navigation.h"
#include "Methods.h"


Motor frontLeft(ENA_PIN1, IN1_PIN1, IN2_PIN1, false);
Motor frontRight(ENB_PIN1, IN3_PIN1, IN4_PIN1, false);
Motor backLeft(ENA_PIN2, IN1_PIN2, IN2_PIN2, true);
Motor backRight(ENB_PIN2, IN3_PIN2, IN4_PIN2, true);

LimitSwitch limitSwitch(NO_PIN1, true);
Ultrasonic ultrasonic(TRIG_PIN2, ECHO_PIN2);

MecanumDrive drive(frontLeft, frontRight, backLeft, backRight);
Navigation navigation(drive);


// Define the single global HallEffect object here
HallEffect hall(OUTPUT_PIN1, true);


const float LIMBO_PAST_X = 3.55f;
const float LIMBO_PAST_Y = 2.45f;


void setup() {
  Serial.begin(9600);
  delay(5000);


  drive.begin();
  hall.begin();
  dutySensor.begin();
  winchMotor.begin();
  limitSwitch.begin();
  ultrasonic.begin();
  beginVision();

  //alignMission(drive);
  //reachMission(drive, limitSwitch);
  //probeAndSense();
  //navigateObstacle1();
  //navigateObstacle2();
  //navigateToEnd();


  
}


void loop() {
  //drive.stop();
  //delay(250);
  //drive.move(0.0f, 0.5f, 0.0);
  //winchMotor.motorSetPow(-0.7f);
  delay(5000);

}

