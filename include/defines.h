#include <SPI.h>       
#include <LoRa.h>      
#include <TinyGPSPlus.h>
#include "DHT.h"       

// // --- LoRa Module Definitions ---
// #define ss 13
// #define rst 12
// #define dio0 4


// // --- GPS Module Definitions ---
// #define RXD2 16    
// #define TXD2 17    
// #define GPS_BAUD 9600 
// #define gpsSerial Serial2

// // --- DHT22 Sensor Definitions ---
// #define DHTPIN 5     
// #define DHTTYPE DHT22 

// // --- Global Objects ---
// TinyGPSPlus gps;
// HardwareSerial gpsSerial(2); 
// DHT dht(DHTPIN, DHTTYPE);    

// // --- Global Variables for Sensor Data and Timing ---
// int packetCounter = 0; // Counter for LoRa packets sent

// // Timers for non-blocking operations
// unsigned long lastDhtReadMillis = 0;
// const long DHT_READ_INTERVAL = 2000; // Read DHT every 2 seconds (2000 ms)

// unsigned long lastLoRaSendMillis = 0;
// const long LORA_SEND_INTERVAL = 10000; // Send LoRa packet every 10 seconds (10000 ms)

// // Variables to store current sensor readings
// float currentHumidity = 0.0;
// float currentTemperatureC = 0.0;
// double currentLatitude = 0.0;
// double currentLongitude = 0.0;
// float currentAltitude = 0.0; // In meters
// float currentSpeed = 0.0;    // In km/h
// int currentSatellites = 0;
// String currentTimeUTC = "N/A";