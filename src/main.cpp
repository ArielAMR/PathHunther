#include <Arduino.h>
#include <WiFi.h>
#include <WebServer.h>
#include <iostream>
#include <fstream>
#include "FS.h"
#include "SPIFFS.h"

const char* ssid = "ETNA25 - Students";
const char* password = "etnawifi";

// Motor A
int motor1Pin1 = 13; 
int motor1Pin2 = 14; 
int enable1Pin = 27; 

// Setting PWM properties
const int freq = 30000;
const int pwmChannel = 0;
const int resolution = 8;

int speed = 0; // From -100 to 100
int step = 1;

#define MIN_SPEED 170
#define MAX_SPEED 255

WebServer server(80);

String read_file(const char *filename) {
    if (!SPIFFS.begin(true)) {
        Serial.println("Erreur : impossible de monter SPIFFS");
        return "";
    }

    File file = SPIFFS.open(filename, "r");
    if (!file) {
        Serial.printf("Erreur : impossible d'ouvrir le fichier %s\n", filename);
        return "";
    }

    String content;
    while (file.available()) {
        content += (char)file.read();
    }

    file.close();
    return content;
}

void handleRoot() {
    String page = read_file("/index.html");
    server.send(200, "text/html", page);
}

void handleNotFound(){
    server.send(404, "text/plain","404: Not found");
}

void slow() {
    speed = 50;
    Serial.println("Slow = " + String(speed) + "\n");
    server.send(200);
}

void fast() {
    speed = 100;
    Serial.println("Fast = " + String(speed) + "\n");
    server.send(200);
}

void slowrev() {
    speed = -50;
    Serial.println("SlowRev = " + String(speed) + "\n");
    server.send(200);
}

void fastrev() {
    speed = -100;
    Serial.println("FastRev = " + String(speed) + "\n");
    server.send(200);
}

void stop() {
    speed = 0;
    Serial.println("Stop = " + String(speed) + "\n");
    server.send(200);
}

void drive(const int speed) {
    int processed_speed = speed;

    if (!processed_speed) {
        digitalWrite(motor1Pin1, LOW);
        digitalWrite(motor1Pin2, LOW);
        return;
    }
    if (speed > 100)
        processed_speed = 100;
    if (speed < -100)
        processed_speed = -100;
    if (processed_speed > 0) {
        digitalWrite(motor1Pin1, LOW);
        digitalWrite(motor1Pin2, HIGH);
        ledcWrite(pwmChannel, ((processed_speed / 100) * (MAX_SPEED - MIN_SPEED)) + MIN_SPEED);
    } else {
        digitalWrite(motor1Pin1, HIGH);
        digitalWrite(motor1Pin2, LOW);
        ledcWrite(pwmChannel, (((processed_speed * -1) / 100) * (MAX_SPEED - MIN_SPEED)) + MIN_SPEED);
    }
}

void setup() {
    pinMode(motor1Pin1, OUTPUT);
    pinMode(motor1Pin2, OUTPUT);
    pinMode(enable1Pin, OUTPUT);

    ledcSetup(pwmChannel, freq, resolution);
    ledcAttachPin(enable1Pin, pwmChannel);

    Serial.begin(9600);

    // web server

    delay(1000);
    Serial.println("\n");
    WiFi.begin(ssid, password);
    Serial.print("Attente de connexion ...");
    while (WiFi.status() != WL_CONNECTED) {
      Serial.print(".");
      delay(100);
    }

    Serial.println("\n");
    Serial.println("Connexion etablie !");
    Serial.print("Adresse IP: ");
    Serial.println(WiFi.localIP());
    server.on("/", handleRoot);
    server.on("/slow", slow);
    server.on("/fast", fast);
    server.on("/slowrev", slowrev);
    server.on("/fastrev", fastrev);
    server.on("/stop", stop);
    server.onNotFound(handleNotFound);
    server.begin();
    Serial.println("Serveur web actif");
}

void loop() {
    server.handleClient();
    drive(speed);
}
