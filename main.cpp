#include "mbed.h"
#include "DHT.h"
#include <cstdio>
#include <cstdarg>
#include <cstring>

// ================== USER SETTINGS ==================
#define TEMP_THRESHOLD 40.0f

// HM-10 Bluetooth
#define HM10_TX D8
#define HM10_RX D2

// DHT11 Sensors
#define PIN_ZONE_A D14
#define PIN_ZONE_B D3
#define PIN_ZONE_C D4
#define PIN_ZONE_D D5

// Zone LEDs
#define A_RED D6
#define A_GREEN D7
#define B_RED D15
#define B_GREEN D9
#define C_RED D10
#define C_GREEN D11
#define D_RED D12
#define D_GREEN D13

// Exit LEDs and Buzzers
#define UPPER_RED A0
#define UPPER_GREEN A1
#define UPPER_BUZZER A2

#define LOWER_RED A3
#define LOWER_GREEN A4
#define LOWER_BUZZER A5

// ================== BLUETOOTH CLASS ==================
class Bluetooth {
private:
    BufferedSerial serial;

public:
    Bluetooth(PinName tx, PinName rx, int baud)
        : serial(tx, rx, baud) {
    }

    void print(const char* text) {
        serial.write(text, strlen(text));
    }
};

Bluetooth hm10(HM10_TX, HM10_RX, 9600);

// ================== ENUMS ==================
enum ZoneStatus {
    SAFE,
    DANGER,
    SENSOR_FAULT
};

enum ExitStatus {
    EXIT_SAFE,
    EXIT_BLOCKED
};

// ================== SENSOR CLASS ==================
class Sensor {
private:
    DHT dht;
    float temperature;
    float humidity;
    bool fault;

public:
    Sensor(PinName pin)
        : dht(pin, DHT11) {
        temperature = 0.0f;
        humidity = 0.0f;
        fault = false;
    }

    void readSensor() {
        int error = dht.readData();

        if (error == 0) {
            temperature = dht.ReadTemperature(CELCIUS);
            humidity = dht.ReadHumidity();

            if (temperature < -10 || temperature > 80 || humidity < 0 || humidity > 100) {
                fault = true;
            } else {
                fault = false;
            }
        } else {
            fault = true;
        }
    }

    float getTemperature() {
        return temperature;
    }

    float getHumidity() {
        return humidity;
    }

    bool hasFault() {
        return fault;
    }
};

// ================== ZONE CLASS ==================
class Zone {
private:
    const char* name;
    Sensor sensor;
    DigitalOut redLED;
    DigitalOut greenLED;
    ZoneStatus status;

public:
    Zone(const char* zoneName, PinName sensorPin, PinName redPin, PinName greenPin)
        : name(zoneName), sensor(sensorPin), redLED(redPin), greenLED(greenPin) {
        status = SAFE;
        redLED = 0;
        greenLED = 1;
    }

    void update() {
        sensor.readSensor();

        if (sensor.hasFault()) {
            status = SENSOR_FAULT;
        } else if (sensor.getTemperature() > TEMP_THRESHOLD) {
            status = DANGER;
        } else {
            status = SAFE;
        }

        updateLED();
    }

    void updateLED() {
        if (status == DANGER || status == SENSOR_FAULT) {
            redLED = 1;
            greenLED = 0;
        } else {
            redLED = 0;
            greenLED = 1;
        }
    }

    ZoneStatus getStatus() {
        return status;
    }

    const char* getStatusText() {
        if (status == SAFE) return "SAFE";
        if (status == DANGER) return "DANGER";
        return "SENSOR FAULT";
    }

    float getTemperature() {
        return sensor.getTemperature();
    }

    float getHumidity() {
        return sensor.getHumidity();
    }

    const char* getName() {
        return name;
    }

    bool isDanger() {
        return status == DANGER;
    }

    bool isFault() {
        return status == SENSOR_FAULT;
    }
};

// ================== ALARM CLASS ==================
class Alarm {
private:
    DigitalOut upperBuzzer;
    DigitalOut lowerBuzzer;

public:
    Alarm(PinName upperPin, PinName lowerPin)
        : upperBuzzer(upperPin), lowerBuzzer(lowerPin) {
        off();
    }

    void on() {
        upperBuzzer = 1;
        lowerBuzzer = 1;
    }

    void off() {
        upperBuzzer = 0;
        lowerBuzzer = 0;
    }
};

// ================== EVACUATION ROUTE CLASS ==================
class EvacuationRoute {
private:
    DigitalOut upperRed;
    DigitalOut upperGreen;
    DigitalOut lowerRed;
    DigitalOut lowerGreen;

    ExitStatus upperStatus;
    ExitStatus lowerStatus;

public:
    EvacuationRoute(PinName uRed, PinName uGreen, PinName lRed, PinName lGreen)
        : upperRed(uRed), upperGreen(uGreen), lowerRed(lRed), lowerGreen(lGreen) {
        upperStatus = EXIT_SAFE;
        lowerStatus = EXIT_SAFE;
    }

    void calculate(bool A, bool B, bool C, bool D) {
        upperStatus = EXIT_SAFE;
        lowerStatus = EXIT_SAFE;

        if (A && C) {
            upperStatus = EXIT_BLOCKED;
            lowerStatus = EXIT_SAFE;
        }

        if (B && D) {
            lowerStatus = EXIT_BLOCKED;
            upperStatus = EXIT_SAFE;
        }

        updateExitLEDs();
    }

    void updateExitLEDs() {
        if (upperStatus == EXIT_SAFE) {
            upperGreen = 1;
            upperRed = 0;
        } else {
            upperGreen = 0;
            upperRed = 1;
        }

        if (lowerStatus == EXIT_SAFE) {
            lowerGreen = 1;
            lowerRed = 0;
        } else {
            lowerGreen = 0;
            lowerRed = 1;
        }
    }

    const char* getUpperStatus() {
        return upperStatus == EXIT_SAFE ? "SAFE" : "BLOCKED";
    }

    const char* getLowerStatus() {
        return lowerStatus == EXIT_SAFE ? "SAFE" : "BLOCKED";
    }
};

// ================== DASHBOARD CLASS ==================
class Dashboard {
public:
    const char* getEvacuationInstruction(bool A, bool B, bool C, bool D) {
        if (A && !B && !C && !D) {
            return "Fire in Zone A: Use Upper Exit or go through Zone B to Lower Exit.";
        } else if (B && !A && !C && !D) {
            return "Fire in Zone B: Use Lower Exit or go through Zone A to Upper Exit.";
        } else if (C && !A && !B && !D) {
            return "Fire in Zone C: Use Upper Exit or go through Zone D to Lower Exit.";
        } else if (D && !A && !B && !C) {
            return "Fire in Zone D: Use Lower Exit or go through Zone C to Upper Exit.";
        } else if (A && B && !C && !D) {
            return "Fire in Zone A and B: Zone A use Upper Exit, Zone B use Lower Exit.";
        } else if (C && D && !A && !B) {
            return "Fire in Zone C and D: Zone C use Upper Exit, Zone D use Lower Exit.";
        } else if (A && C) {
            return "Fire in Zone A and C: Upper Exit blocked. Use Lower Fire Exit.";
        } else if (B && D) {
            return "Fire in Zone B and D: Lower Exit blocked. Use Upper Fire Exit.";
        } else if (A && D) {
            return "Fire in Zone A and D: Both exits are available. Follow safe route.";
        } else if (B && C) {
            return "Fire in Zone B and C: Both exits are available. Follow safe route.";
        } else {
            return "Multiple danger zones detected. Follow nearest SAFE exit.";
        }
    }

    void showSystemStatus(Zone& A, Zone& B, Zone& C, Zone& D,
                          EvacuationRoute& route,
                          bool fault,
                          bool emergency) {
        char buffer[1200];

        const char* systemStatus =
            (!emergency && !fault) ? "ALL CLEAR" : "EMERGENCY / FAULT DETECTED";

        if (emergency) {
            snprintf(buffer, sizeof(buffer),
                     "\r\n========== REAL-TIME MONITORING DASHBOARD ==========\r\n"
                     "%s | Temp: %.2f C | Humidity: %.2f %% | Status: %s\r\n"
                     "%s | Temp: %.2f C | Humidity: %.2f %% | Status: %s\r\n"
                     "%s | Temp: %.2f C | Humidity: %.2f %% | Status: %s\r\n"
                     "%s | Temp: %.2f C | Humidity: %.2f %% | Status: %s\r\n"
                     "Upper Fire Exit: %s\r\n"
                     "Lower Fire Exit: %s\r\n"
                     "System Status: %s\r\n"
                     "Evacuation Instruction:\r\n%s\r\n"
                     "====================================================\r\n\r\n",
                     A.getName(), A.getTemperature(), A.getHumidity(), A.getStatusText(),
                     B.getName(), B.getTemperature(), B.getHumidity(), B.getStatusText(),
                     C.getName(), C.getTemperature(), C.getHumidity(), C.getStatusText(),
                     D.getName(), D.getTemperature(), D.getHumidity(), D.getStatusText(),
                     route.getUpperStatus(),
                     route.getLowerStatus(),
                     systemStatus,
                     getEvacuationInstruction(A.isDanger(), B.isDanger(), C.isDanger(), D.isDanger()));
        } else if (fault) {
            snprintf(buffer, sizeof(buffer),
                     "\r\n========== REAL-TIME MONITORING DASHBOARD ==========\r\n"
                     "Sensor Fault Detected!\r\n"
                     "%s | Temp: %.2f C | Humidity: %.2f %% | Status: %s\r\n"
                     "%s | Temp: %.2f C | Humidity: %.2f %% | Status: %s\r\n"
                     "%s | Temp: %.2f C | Humidity: %.2f %% | Status: %s\r\n"
                     "%s | Temp: %.2f C | Humidity: %.2f %% | Status: %s\r\n"
                     "Upper Fire Exit: %s\r\n"
                     "Lower Fire Exit: %s\r\n"
                     "System Status: %s\r\n"
                     "====================================================\r\n\r\n",
                     A.getName(), A.getTemperature(), A.getHumidity(), A.getStatusText(),
                     B.getName(), B.getTemperature(), B.getHumidity(), B.getStatusText(),
                     C.getName(), C.getTemperature(), C.getHumidity(), C.getStatusText(),
                     D.getName(), D.getTemperature(), D.getHumidity(), D.getStatusText(),
                     route.getUpperStatus(),
                     route.getLowerStatus(),
                     systemStatus);
        } else {
            snprintf(buffer, sizeof(buffer),
                     "\r\n========== REAL-TIME MONITORING DASHBOARD ==========\r\n"
                     "%s | Temp: %.2f C | Humidity: %.2f %% | Status: %s\r\n"
                     "%s | Temp: %.2f C | Humidity: %.2f %% | Status: %s\r\n"
                     "%s | Temp: %.2f C | Humidity: %.2f %% | Status: %s\r\n"
                     "%s | Temp: %.2f C | Humidity: %.2f %% | Status: %s\r\n"
                     "Upper Fire Exit: %s\r\n"
                     "Lower Fire Exit: %s\r\n"
                     "System Status: %s\r\n"
                     "====================================================\r\n\r\n",
                     A.getName(), A.getTemperature(), A.getHumidity(), A.getStatusText(),
                     B.getName(), B.getTemperature(), B.getHumidity(), B.getStatusText(),
                     C.getName(), C.getTemperature(), C.getHumidity(), C.getStatusText(),
                     D.getName(), D.getTemperature(), D.getHumidity(), D.getStatusText(),
                     route.getUpperStatus(),
                     route.getLowerStatus(),
                     systemStatus);
        }

        hm10.print(buffer);
    }
};

// ================== SYSTEM CONTROLLER CLASS ==================
class SystemController {
private:
    Zone zoneA;
    Zone zoneB;
    Zone zoneC;
    Zone zoneD;

    Alarm alarm;
    EvacuationRoute route;
    Dashboard dashboard;

public:
    SystemController()
        : zoneA("Zone A", PIN_ZONE_A, A_RED, A_GREEN),
          zoneB("Zone B", PIN_ZONE_B, B_RED, B_GREEN),
          zoneC("Zone C", PIN_ZONE_C, C_RED, C_GREEN),
          zoneD("Zone D", PIN_ZONE_D, D_RED, D_GREEN),
          alarm(UPPER_BUZZER, LOWER_BUZZER),
          route(UPPER_RED, UPPER_GREEN, LOWER_RED, LOWER_GREEN) {
    }

    void run() {
        while (true) {
            zoneA.update();
            zoneB.update();
            zoneC.update();
            zoneD.update();

            bool A = zoneA.isDanger();
            bool B = zoneB.isDanger();
            bool C = zoneC.isDanger();
            bool D = zoneD.isDanger();

            bool fault = zoneA.isFault() || zoneB.isFault() ||
                         zoneC.isFault() || zoneD.isFault();

            bool emergency = A || B || C || D;

            route.calculate(A, B, C, D);

            if (emergency || fault) {
                alarm.on();
            } else {
                alarm.off();
            }

            dashboard.showSystemStatus(zoneA, zoneB, zoneC, zoneD,
                                       route, fault, emergency);

            thread_sleep_for(2000);
        }
    }
};

// ================== MAIN FUNCTION ==================
int main() {
    hm10.print("IoT-Based Emergency Alert & Intelligent Evacuation System\r\n");
    hm10.print("STM32F401RE | DHT11 | HM-10 Bluetooth | Mbed C++ OOP\r\n\r\n");

    SystemController system;
    system.run();
}
