
#include <WiFi.h>
#include <WebServer.h>
#include <OneWire.h>
#include <DallasTemperature.h>



// GPIO pins
const int tempBus = 4;
const int ecBus = 34;
const int phBus = 35;

const float acidVoltage = 2.03; // voltage at ph 4.0
const float neutralVoltage = 1.5; // voltage at ph 7.0


// Setup a oneWire instance to communicate with any OneWire devices
OneWire oneWire(tempBus);

// Pass oneWire reference to Dallas Temperature sensor 
DallasTemperature temp_sensors(&oneWire);

// ec sensor
float voltage = 0, ecValue, temperature = 25.0;

// ph sensor
float ph_v = 0;
float ph = 7.0;



WebServer server(80);

String getHTML() {
  String html = R"rawliteral(
<!DOCTYPE html>
<html>
<head>
  <meta name="viewport" content="width=device-width, initial-scale=1.0">
  <meta http-equiv="refresh" content="5">
  <style>
    body {
      margin: 0;
      font-family: Arial, sans-serif;
      background: #0f172a;
      color: #f1f5f9;
      display: flex;
      justify-content: center;
      align-items: center;
      height: 100vh;
    }

    .container {
      text-align: center;
      background: #1e293b;
      padding: 30px 40px;
      border-radius: 16px;
      box-shadow: 0 10px 30px rgba(0,0,0,0.3);
      width: 90%;
      max-width: 400px;
    }

    h1 {
      margin-bottom: 20px;
      font-size: 24px;
    }

    .value {
      font-size: 20px;
      margin: 15px 0;
      padding: 10px;
      background: #334155;
      border-radius: 10px;
    }

    .label {
      font-weight: bold;
      display: block;
      margin-bottom: 5px;
      color: #94a3b8;
    }
  </style>
</head>
<body>
  <div class="container">
    <h1>Sensor Data</h1>

    <div class="value">
      <span class="label">Temperature</span>
      %VAR1%
    </div>

    <div class="value">
      <span class="label">Electrical Conductivity</span>
      %VAR2%
    </div>

    <div class="value">
      <span class="label">pH</span>
      %VAR3%
    </div>

  </div>
</body>
</html>
)rawliteral";

  html.replace("%VAR1%", String(temperature) + " C");
  html.replace("%VAR2%", String(ecValue) + " ms/cm");
  html.replace("%VAR3%", String(ph));

  return html;
}

void handleRoot() {
  server.send(200, "text/html", getHTML());
}


void setup() {
  // Start the Serial Monitor
  Serial.begin(115200);
  // Start the DS18B20 sensor
  temp_sensors.begin();

  
  analogSetAttenuation(ADC_11db);

  WiFi.softAP("hydrosensors");
  server.on("/",handleRoot);
  server.begin();

  IPAddress IP = WiFi.softAPIP();
  Serial.print("AP IP address: ");
  Serial.println(IP);
  
}

float readTemperature() {
  temp_sensors.requestTemperatures();
  float tempC = temp_sensors.getTempCByIndex(0);
  return tempC;
  
}




void loop() {
  static unsigned long timepoint = millis();
	if (millis() - timepoint > 5000U )
	{

    server.handleClient();
		timepoint = millis();
    temperature = readTemperature();
    temperature = 25.0;
    Serial.print(temperature);
    Serial.println("ºC");
  
    float raw_v = analogRead(ecBus);
    voltage = raw_v * 3.3/4095;
    //Serial.print("Raw analog reading:");
    //Serial.println(raw_v);
    //Serial.print("Voltage:");
    //Serial.println(voltage);

    // convert voltage to EC with temperature compensation

    float raw_ec = (133.42 * voltage * voltage * voltage
            - 255.86 * voltage * voltage
            + 857.39 * voltage) / 90.0;
    
     // normalise for 25 deg C
    float norm_ec = raw_ec / (1.0 + 0.02 * (temperature - 25.0));
    ecValue = norm_ec;  
	  Serial.print("EC:");
	  Serial.print(norm_ec, 4);
	  Serial.println("ms/cm");

      // ph sensor
    float raw_ph = analogRead(phBus);
    ph_v = raw_ph * 3.3/4095.0;
    //Serial.println(raw_ph);
    //Serial.println(ph_v);

    float slope = -3.0/((temperature + 273.15)/298.15);
    //Serial.println(slope);
    
    ph = slope*(ph_v- neutralVoltage) + 7.0;

    Serial.print("pH: ");
    Serial.println(ph);



  }
  

}
