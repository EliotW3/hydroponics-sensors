
#include <WiFi.h>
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

void setup() {
  // Start the Serial Monitor
  Serial.begin(115200);
  // Start the DS18B20 sensor
  temp_sensors.begin();

  
  analogSetAttenuation(ADC_11db);
  
}

float readTemperature() {
  temp_sensors.requestTemperatures();
  float tempC = temp_sensors.getTempCByIndex(0);
  return tempC;
  
}

void loop() {
  static unsigned long timepoint = millis();
	if (millis() - timepoint > 1000U )
	{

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
            + 857.39 * voltage) / 100.0;
    
     // normalise for 25 deg C
    float norm_ec = raw_ec / (1.0 + 0.02 * (temperature - 25.0));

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
    
    float ph_value = slope*(ph_v- neutralVoltage) + 7.0;

    Serial.print("pH: ");
    Serial.println(ph_value);



  }
  

}



/*

// Replace with your network credentials
const char* ssid     = "hydrosensors";


// Set web server port number to 80
WiFiServer server(80);

// Variable to store the HTTP request
String header;

// Auxiliar variables to store the current output state
String output26State = "off";
String output27State = "off";

// Assign output variables to GPIO pins
const int output26 = 26;
const int output27 = 27;

void setup() {
  Serial.begin(115200);
  // Initialize the output variables as outputs
  pinMode(output26, OUTPUT);
  pinMode(output27, OUTPUT);
  // Set outputs to LOW
  digitalWrite(output26, LOW);
  digitalWrite(output27, LOW);

  // Connect to Wi-Fi network with SSID and password
  Serial.print("Setting AP (Access Point)…");
  // Remove the password parameter, if you want the AP (Access Point) to be open
  WiFi.softAP(ssid);

  IPAddress IP = WiFi.softAPIP();
  Serial.print("AP IP address: ");
  Serial.println(IP);
  
  server.begin();
}

void loop(){
  WiFiClient client = server.available();   // Listen for incoming clients

  if (client) {                             // If a new client connects,
    Serial.println("New Client.");          // print a message out in the serial port
    String currentLine = "";                // make a String to hold incoming data from the client
    while (client.connected()) {            // loop while the client's connected
      if (client.available()) {             // if there's bytes to read from the client,
        char c = client.read();             // read a byte, then
        Serial.write(c);                    // print it out the serial monitor
        header += c;
        if (c == '\n') {                    // if the byte is a newline character
          // if the current line is blank, you got two newline characters in a row.
          // that's the end of the client HTTP request, so send a response:
          if (currentLine.length() == 0) {
            // HTTP headers always start with a response code (e.g. HTTP/1.1 200 OK)
            // and a content-type so the client knows what's coming, then a blank line:
            client.println("HTTP/1.1 200 OK");
            client.println("Content-type:text/html");
            client.println("Connection: close");
            client.println();
            
            // turns the GPIOs on and off
            if (header.indexOf("GET /26/on") >= 0) {
              Serial.println("GPIO 26 on");
              output26State = "on";
              digitalWrite(output26, HIGH);
            } else if (header.indexOf("GET /26/off") >= 0) {
              Serial.println("GPIO 26 off");
              output26State = "off";
              digitalWrite(output26, LOW);
            } else if (header.indexOf("GET /27/on") >= 0) {
              Serial.println("GPIO 27 on");
              output27State = "on";
              digitalWrite(output27, HIGH);
            } else if (header.indexOf("GET /27/off") >= 0) {
              Serial.println("GPIO 27 off");
              output27State = "off";
              digitalWrite(output27, LOW);
            }
            
            // Display the HTML web page
            client.println("<!DOCTYPE html><html>");
            client.println("<head><meta name=\"viewport\" content=\"width=device-width, initial-scale=1\">");
            client.println("<link rel=\"icon\" href=\"data:,\">");
            // CSS to style the on/off buttons 
            // Feel free to change the background-color and font-size attributes to fit your preferences
            client.println("<style>html { font-family: Helvetica; display: inline-block; margin: 0px auto; text-align: center;}");
            client.println(".button { background-color: #4CAF50; border: none; color: white; padding: 16px 40px;");
            client.println("text-decoration: none; font-size: 30px; margin: 2px; cursor: pointer;}");
            client.println(".button2 {background-color: #555555;}</style></head>");
            
            // Web Page Heading
            client.println("<body><h1>ESP32 Web Server</h1>");
            
            // Display current state, and ON/OFF buttons for GPIO 26  
            client.println("<p>GPIO 26 - State " + output26State + "</p>");
            // If the output26State is off, it displays the ON button       
            if (output26State=="off") {
              client.println("<p><a href=\"/26/on\"><button class=\"button\">ON</button></a></p>");
            } else {
              client.println("<p><a href=\"/26/off\"><button class=\"button button2\">OFF</button></a></p>");
            } 
               
            // Display current state, and ON/OFF buttons for GPIO 27  
            client.println("<p>GPIO 27 - State " + output27State + "</p>");
            // If the output27State is off, it displays the ON button       
            if (output27State=="off") {
              client.println("<p><a href=\"/27/on\"><button class=\"button\">ON</button></a></p>");
            } else {
              client.println("<p><a href=\"/27/off\"><button class=\"button button2\">OFF</button></a></p>");
            }
            client.println("</body></html>");
            
            // The HTTP response ends with another blank line
            client.println();
            // Break out of the while loop
            break;
          } else { // if you got a newline, then clear currentLine
            currentLine = "";
          }
        } else if (c != '\r') {  // if you got anything else but a carriage return character,
          currentLine += c;      // add it to the end of the currentLine
        }
      }
    }
    // Clear the header variable
    header = "";
    // Close the connection
    client.stop();
    Serial.println("Client disconnected.");
    Serial.println("");
  }
}

*/