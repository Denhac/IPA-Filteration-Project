
#include "HD44780_LCD_PCF8574.h"
HD44780LCD LCD(2, 16, 0x27, &Wire); // instantiate an object

  // set the LCD address and the number of columns and rows
long last_time = 0,minute = 0,second = 1,ps = 0; 

int LED = 8, LED_VAL = 255;
int FLOW = 2, BUTTON = 11, buttonState = 0, MOTOR = 10, MOTOR_ON = 255, UVLIGHT = 6, UVLIGHT_ON = 255;

bool ON = false;
unsigned long last_press = 0;
unsigned long current_time = 0;
unsigned long end_time = 0;
unsigned long remaining_time = 0;
volatile unsigned long NumPulses = 0;  //variable for the number of pulses received
double pulseRate = 0;
double pulseRateOld = 0; // to switchOver every 5 seconds
unsigned long pulseResetClock = 0;
unsigned long FLOWDELAY = 5000;
unsigned long MINFLOW = 30;

void  PulseCount  ( )   
{  
  NumPulses++ ;   //increment the pulse variable 
}

void clear () {
  LCD.PCF8574_LCDClearScreen();
}

void printTop(char * topstr){
  LCD.PCF8574_LCDGOTO(1, 0);
  LCD.PCF8574_LCDSendString(topstr);
}

void printBottom(char * bottomstr){
  LCD.PCF8574_LCDGOTO(2, 0);
  LCD.PCF8574_LCDSendString(bottomstr);
}

void printCurrent(char * nextStr){
  LCD.PCF8574_LCDSendString(nextStr);
}

void setup()
{                    
  Serial.begin(115200);   
  LCD.PCF8574_LCDInit(LCD.LCDCursorTypeOff);
  LCD.PCF8574_LCDClearScreen();
  LCD.PCF8574_LCDBackLightSet(true);
  printTop("Off");
  //printTop("On");
  pinMode(BUTTON, INPUT);
  pinMode(MOTOR, OUTPUT);
  pinMode(UVLIGHT, OUTPUT);
  last_press = millis();

  pinMode ( FLOW ,  INPUT ) ;  
  attachInterrupt ( 0 , PulseCount , RISING ) ; //(Interrupt 0(Pin2),function,rising edge) 
}

void loop(){
  current_time = millis();
  buttonState = digitalRead(BUTTON);
  if (buttonState == HIGH) {    
    if (current_time - last_press < 1000){
      // do nothing
    }
    else {
      ON = !ON;
	    last_press = current_time;
      end_time = last_press + 300000;
      NumPulses = 0;
      pulseResetClock = last_press + (FLOWDELAY);
      pulseRate = 0;
      pulseRateOld = 0;
      clear();
      if (ON) {
          printTop("On - Button");
      }
      else {
          printTop("Off - Button"); 
      }
      printBottom(String(last_press).c_str());
    }
  }

  if (ON) {
    analogWrite(LED, LED_VAL);
	  analogWrite(MOTOR, MOTOR_ON);
	  analogWrite(UVLIGHT, UVLIGHT_ON);

    remaining_time = end_time - current_time;
    second = remaining_time / 1000;
	  minute = second / 60;
    second %= 60;
    minute %= 60;
    if (pulseResetClock < current_time){
      pulseResetClock = current_time + FLOWDELAY;
      pulseRateOld = pulseRate;
      NumPulses = 0;
    }
    pulseRate = NumPulses / ((current_time - (pulseResetClock - FLOWDELAY) + 1) / 1000.0);
    clear();
    printTop("On");
    if (current_time < end_time) {
      printBottom(String(minute).c_str());
      printCurrent(":");
      printCurrent(String(second).c_str());
    }
    else {
      ON = false;
      clear();
	    printTop("Off");
      printBottom("05:00:00");
    }

    if ( (current_time - last_press) > (FLOWDELAY*2) ) {
      if ((pulseRate < MINFLOW) && (pulseRateOld < MINFLOW))
      {
        ON = false;
        clear();
        printTop("Off");
        printBottom("Pulse rate under minimum");
      }
    }
       Serial.print("\r\nFlow: ");  
       Serial.print(pulseRate, DEC);
      Serial.print("\r\nFlow Old: ");  
      Serial.print(pulseRateOld, DEC);
      Serial.print("\r\nPulses: ");  
      Serial.print(NumPulses, DEC);
      delay (100);

  }
  else {
    analogWrite(LED, 0);
    analogWrite(MOTOR, 0);
    analogWrite(UVLIGHT, 0);
  }
}
