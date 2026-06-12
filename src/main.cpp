#include "Adafruit_SSD1306.h" //h files for the oled screen
#include "Adafruit_GFX.h"
#include "Wire.h"
#include <Arduino.h>
#include <Servo.h>
#include <STM32FreeRTOS.h>

//Define the oled screen
#define width 128
#define length 64
#define reset -1

//Defining the threshold for the phototransistors
#define MAX 4095
#define MIN 0
HardwareSerial btSerial(PA3, PA2); // RX, TX

Servo myservo; //Declared the servo 
int servo_position = 90; //starting servo position

//Class adafruit that has the parameters we just defined 
//use wire to link SDA and SCL to the screen
Adafruit_SSD1306 display(width, length, &Wire, reset); //calling function to display it on the OLED

volatile uint16_t left, right;
volatile uint16_t sensitivity; 
SemaphoreHandle_t dataMutex;

//FreeRTOS functions
void sensorTask(void *pvParameters);
void controlTask(void *pvParameters);
void displayTask(void *pvParameters);
void hc05Task(void *pvParameters);

void phototransistors(volatile uint16_t &left, volatile uint16_t &right);
uint16_t potentiomotor();
void servo(uint16_t left, uint16_t right, uint16_t pot_value);

//Using FreeRTOS, I took the data from the left and right phototransistors with the current potentiomotor settings dictating where the servo points to and up to what values the OLED screen displays
void controlTask(void *pvParameters){ 
    while(1){
        uint16_t l, r, sens;
        xSemaphoreTake(dataMutex, portMAX_DELAY);
        l = left;
        r = right;
        sens = sensitivity;
        xSemaphoreGive(dataMutex);
        
        servo(l, r, sens);
        vTaskDelay(pdMS_TO_TICKS(100));
    }
}

void displayTask(void *pvParameters){
    while(1){
        uint16_t l, r;
        xSemaphoreTake(dataMutex, portMAX_DELAY);
        l = left;
        r = right;
        xSemaphoreGive(dataMutex);
        
        display.clearDisplay();
        display.setCursor(0,0);
        display.setTextColor(SSD1306_WHITE);
        display.print("Left: ");
        display.println(l);
        display.print("Right: ");
        display.println(r);
        display.display();
        
        vTaskDelay(pdMS_TO_TICKS(200));
    }
}

void hc05Task(void *pvParameters){
    while(1){
        uint16_t l, r;
        int pos;
        xSemaphoreTake(dataMutex, portMAX_DELAY);
        l = left;
        r = right;
        pos = servo_position;
        xSemaphoreGive(dataMutex);
        
        btSerial.print("L:"); btSerial.print(l);
        btSerial.print(" R:"); btSerial.print(r);
        btSerial.print(" Servo:"); btSerial.println(pos);
        
        vTaskDelay(pdMS_TO_TICKS(500));
    }
}

void sensorTask(void *pvParamters){
    while(1){
        xSemaphoreTake(dataMutex, portMAX_DELAY); // lock
        phototransistors(right, left);
        sensitivity = potentiomotor();
        xSemaphoreGive(dataMutex); // unlock
        vTaskDelay(pdMS_TO_TICKS(100));
    }
}

void setup(){
    btSerial.begin(9600); //Sets up all of USART
    delay(3000);
    Serial.begin(115200); //set the baud rate, and begin the communication
    Wire.begin(PB9,PB8); //link SCL to D15 and SDA to D14 || Wire.begin(SDA,SCL), same thing but PB8/9 are more precise
    myservo.attach(PC7);
    myservo.write(90); //starting position at 90 degrees
    if(!display.begin(SSD1306_SWITCHCAPVCC, 0x3C)){
    Serial.println("Display not found"); //prints on the serial monitor that display is not found 
    while(true){};
    } else {
    Serial.println("Found Display!");
    }
    display.clearDisplay(); //clears display
    dataMutex = xSemaphoreCreateMutex();
    xTaskCreate(sensorTask,  "Sensor",  512, NULL, 3, NULL);
    xTaskCreate(controlTask, "Control", 512, NULL, 2, NULL);
    xTaskCreate(displayTask, "Display", 1024, NULL, 1, NULL);
    xTaskCreate(hc05Task,    "HC05",    512, NULL, 1, NULL);    
    vTaskStartScheduler();
}


//Constantly reads the sens of the potentiometer, and stores it into a int pot_value, which we will use to 
//adjsut the readings from the phototransistors
uint16_t potentiomotor(){
    uint16_t pot_value = analogRead(A0); //store the current value of the potentiometer
    //map function takes the 12 bit A0 reading and converts it to a number we can actually use 
    pot_value = map(pot_value, 0, 4095, 0, 5); //map(variable we want to adjust, lowest bound, highest bound, lowest in range, highest in range)
    return pot_value; 
    //i chose 10 to 200 because this is a range where the meter can be sensitive and where (if adjusted correctly) only reads huge changes
}

void phototransistors(volatile uint16_t &left, volatile uint16_t &right){
    //Reading the values 
    analogReadResolution(12); //make the result of the analog read 12 bits (4096 = 2^12);
    left = analogRead(A1);
    right = analogRead(A2);
}

void servo(uint16_t left, uint16_t right, uint16_t pot_value){
    if((abs(left - right) > pot_value)){
        Serial.print("Tracking");
    }
    if (left > right){
        servo_position = (min(servo_position + 5, 180));//servo moves to the left
        myservo.write(servo_position);  
    } else if (right > left) {
        servo_position = (max(servo_position - 5, 0));//servo moves the other way 
        myservo.write(servo_position);
    }
}

void loop(){}
