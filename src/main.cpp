//Transmitter

#include "defines.h"    
#include <DHTread.h>
#include <GPSread.h>
#include <HardwareSerial.h>

// --- LoRa Module Definitions ---
#define ss 13
#define rst 12
#define dio0 4


// --- GPS Module Definitions ---
#define RXD2 16    
#define TXD2 17    
#define GPS_BAUD 9600 
#define gpsSerial Serial2

// --- DHT22 Sensor Definitions ---
// #define DHTPIN 5     
// #define DHTTYPE DHT22 

// --- Global Objects ---
TinyGPSPlus gps;
HardwareSerial gpsSerial(2); 
// DHT dht(DHTPIN, DHTTYPE);    

// --- Global Variables for Sensor Data and Timing ---
int packetCounter = 0; // Counter for LoRa packets sent

// Timers for non-blocking operations
unsigned long lastDhtReadMillis = 0;
const long DHT_READ_INTERVAL = 2000; // Read DHT every 2 seconds (2000 ms)

unsigned long lastLoRaSendMillis = 0;
const long LORA_SEND_INTERVAL = 10000; // Send LoRa packet every 10 seconds (10000 ms)

// Variables to store current sensor readings
float currentHumidity = 0.0;
float currentTemperatureC = 0.0;
double currentLatitude = 0.0;
double currentLongitude = 0.0;
float currentAltitude = 0.0; // In meters
float currentSpeed = 0.0;    // In km/h
int currentSatellites = 0;
String currentTimeUTC = "N/A";

void setup() {
  Serial.begin(9600);
  Serial.println(F("DHTxx test!"));

  dht.begin();
  // setup_dht();
  // setup_gps();
  Serial.begin(115200);
  Serial.println("GPS Neo-6M dengan ESP32");
  gpsSerial.begin(9600, SERIAL_8N1, 16, 17);

  Serial.begin(115200);
  while (!Serial); // Wait for Serial Monitor to be ready (useful for some boards)
  Serial.println("--- Combined ESP32 Sensor Node (GPS, DHT22, LoRa) ---");

  // --- Setup LoRa Transceiver Module ---
  LoRa.setPins(ss, rst, dio0); // Set LoRa module pins

  Serial.print("Initializing LoRa at 865.0625 MHz...");
  if (!LoRa.begin(865.0625E6)) {
    Serial.println("FAILED!");
    Serial.println("LoRa initialization failed! Check wiring and frequency.");
    while (true); // Halt program if LoRa fails to initialize
  }
  LoRa.setSyncWord(0xF3); // Change sync word (0xF3) to match the receiver
  Serial.println("OK!");
  Serial.println("LoRa Initialized successfully with sync word 0xF3.");

  // --- Start GPS Serial Communication ---
  gpsSerial.begin(GPS_BAUD, SERIAL_8N1, RXD2, TXD2); // Start Serial 2 for GPS
  Serial.print("GPS Serial (Serial2) started at ");
  Serial.print(GPS_BAUD);
  Serial.println(" baud rate.");
}

void loop() {
  loop_dht(); // Call the DHT reading function
    static unsigned long lastPrintTime = 0;
  // Define the interval (in milliseconds) at which GPS data should be printed to the Serial Monitor.
  // Here, data will be printed approximately every 1 second.
  const unsigned long PRINT_INTERVAL_MS = 1000;

  // Check two conditions before printing:
  // 1. Has enough time passed since the last print? (Ensures periodic updates).
  // 2. Has the GPS location data been updated? (Ensures new, valid data is available).
  if (millis() - lastPrintTime >= PRINT_INTERVAL_MS && gps.location.isUpdated()) {
    // Print Latitude with 6 decimal places for high precision.
    Serial.print("LAT: ");
    Serial.println(gps.location.lat(), 6);

    // Print Longitude with 6 decimal places for high precision.
    Serial.print("LONG: ");
    Serial.println(gps.location.lng(), 6);

    // Print speed in kilometers per hour (km/h).
    Serial.print("SPEED (km/h) = ");
    Serial.println(gps.speed.kmph());

    // Print altitude in meters.
    Serial.print("ALT (min)= ");
    Serial.println(gps.altitude.meters());

    // Print Horizontal Dilution of Precision (HDOP).
    // HDOP is a measure of the GPS fix quality; lower values indicate better accuracy.
    // The raw value from TinyGPS++ is typically multiplied by 100, so we divide by 100.0.
    Serial.print("HDOP = ");
    Serial.println(gps.hdop.value() / 100.0);

    // Print the number of satellites used to achieve the current GPS fix.
    Serial.print("Satellites = ");
    Serial.println(gps.satellites.value());

    // Print the current time in UTC (Coordinated Universal Time).
    // The time components are converted to String for concatenation.
    Serial.print("Time in UTC: ");
    Serial.println(String(gps.date.year()) + "/" + String(gps.date.month()) + "/" + String(gps.date.day()) + "," + String(gps.time.hour()) + ":" + String(gps.time.minute()) + ":" + String(gps.time.second()));
    Serial.println(""); // Add an empty line for better readability between each set of updates
    
    // Update the last print time to the current time, preparing for the next interval.
    lastPrintTime = millis();
  }

  // This block checks for GPS data activity.
  // It provides a warning if the GPS module isn't sending data or if there's a connection issue.
  static unsigned long lastNoDataWarningTime = 0;
  // Define the interval at which to check for and print the "no data" warning (e.g., every 5 seconds).
  const unsigned long NO_DATA_WARNING_INTERVAL_MS = 5000;

  // After an initial boot-up delay of 5 seconds, and if very few characters have been
  // processed by TinyGPSPlus (indicating no data), and if it's time to print a warning.
  if (millis() > NO_DATA_WARNING_INTERVAL_MS && gps.charsProcessed() < 10) {
    if (millis() - lastNoDataWarningTime > NO_DATA_WARNING_INTERVAL_MS) {
      Serial.println("Tidak ada data GPS yang terdeteksi! Pastikan modul terhubung dengan benar.");
      lastNoDataWarningTime = millis(); // Reset the timer for the next warning check
    }
  }
   while (gpsSerial.available() > 0) {
    gps.encode(gpsSerial.read());
  }

  while (gpsSerial.available() > 0) {
    if (gps.encode(gpsSerial.read())) {
      if (gps.location.isValid()) {
        currentLatitude = gps.location.lat();
        currentLongitude = gps.location.lng();
      }
      if (gps.altitude.isValid()) {
        currentAltitude = gps.altitude.meters();
      }
      if (gps.speed.isValid()) {
        currentSpeed = gps.speed.kmph();
      }
      if (gps.satellites.isValid()) {
        currentSatellites = gps.satellites.value();
      }
      if (gps.time.isValid() && gps.date.isValid()) {
        currentTimeUTC = String(gps.date.year()) + "/" +
                         String(gps.date.month()) + "/" +
                         String(gps.date.day()) + "," +
                         String(gps.time.hour()) + ":" +
                         String(gps.time.minute()) + ":" +
                         String(gps.time.second());
      }
    }
  }


  if (millis() - lastDhtReadMillis >= DHT_READ_INTERVAL) {
    lastDhtReadMillis = millis(); 
    float h = dht.readHumidity();
    float t = dht.readTemperature();


    if (isnan(h) || isnan(t)) {
      Serial.println(F("Failed to read from DHT sensor! Retrying..."));
      
    } else {
      currentHumidity = h;
      currentTemperatureC = t;
      Serial.print(F("DHT22 - Humidity: "));
      Serial.print(currentHumidity, 2); // Print with 2 decimal places
      Serial.print(F("%  Temperature: "));
      Serial.print(currentTemperatureC, 2); // Print with 2 decimal places
      Serial.println(F("°C"));
    }
  }

  // --- LoRa Packet Sending (Timed and Non-blocking) ---
  // Send a LoRa packet only after LORA_SEND_INTERVAL has passed since the last send
  if (millis() - lastLoRaSendMillis >= LORA_SEND_INTERVAL) {
    lastLoRaSendMillis = millis(); // Reset the timer

    packetCounter++; // Increment packet counter

    // Construct the data string for LoRa transmission
    // Format: "Pkt:X,Lat:Y.Y,Lon:Z.Z,Temp:T.T,Hum:H.H,Alt:A.A,Spd:S.S,Sats:K,Time:YYYY/MM/DD,HH:MM:SS"
    String dataToSend = "Pkt:" + String(packetCounter);
    dataToSend += ",Lat:" + String(currentLatitude, 6);   // 6 decimal places for GPS accuracy
    dataToSend += ",Lon:" + String(currentLongitude, 6);
    dataToSend += ",Temp:" + String(currentTemperatureC, 2); // 2 decimal places for temperature
    dataToSend += ",Hum:" + String(currentHumidity, 2);     // 2 decimal places for humidity
    dataToSend += ",Alt:" + String(currentAltitude, 2);    // 2 decimal places for altitude
    dataToSend += ",Spd:" + String(currentSpeed, 2);      // 2 decimal places for speed
    dataToSend += ",Sats:" + String(currentSatellites);
    dataToSend += ",Time:" + currentTimeUTC;


    Serial.print("LoRa - Sending packet: ");
    Serial.println(dataToSend);

    // Send the LoRa packet
    LoRa.beginPacket();        // Start a new LoRa packet
    LoRa.print(dataToSend);    // Add the data string to the packet
    LoRa.endPacket();          // Finish and send the packet
  }


  if (gps.location.isUpdated()) {
    Serial.println("\n--- GPS Data Updated ---");
    Serial.print("LAT: "); Serial.println(gps.location.lat(), 6);
    Serial.print("LONG: "); Serial.println(gps.location.lng(), 6);
    Serial.print("SPEED (km/h) = "); Serial.println(gps.speed.kmph());
    Serial.print("ALT (m) = "); Serial.println(gps.altitude.meters());
    Serial.print("HDOP = "); Serial.println(gps.hdop.value() / 100.0, 2); // Divide by 100 for proper value
    Serial.print("Satellites = "); Serial.println(gps.satellites.value());
    Serial.print("Time in UTC: ");
    Serial.println(String(gps.date.year()) + "/" +
                   String(gps.date.month()) + "/" +
                   String(gps.date.day()) + "," +
                   String(gps.time.hour()) + ":" +
                   String(gps.time.minute()) + ":" +
                   String(gps.time.second()));
    Serial.println("------------------------");
  }
}