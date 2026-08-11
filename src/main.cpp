#include <Arduino.h>
#include <Wire.h>
#include <Adafruit_MLX90614.h>
#include <VL53L1X.h> // Changed from VL53L0X
#include <WiFi.h>
#include <WebServer.h>

#define I2C_SDA 15
#define I2C_SCL 14

Adafruit_MLX90614 mlx = Adafruit_MLX90614();
VL53L1X tof; // Using the L1X class
WebServer server(80);

void handleRoot() {
  String html = "<html><head><meta name='viewport' content='width=device-width, initial-scale=1'>";
  html += "<style>body{font-family:sans-serif; text-align:center; background:#222; color:#fff;}";
  html += ".data{font-size:3em; margin:20px; color:#00ff00;}</style>";
  html += "<script>setInterval(function(){fetch('/data').then(r=>r.json()).then(d=>{";
  html += "document.getElementById('t').innerText=d.temp+' C';";
  html += "document.getElementById('d').innerText=d.dist+' mm';});}, 200);</script>";
  html += "</head><body><h1>Laser Telemetry</h1>";
  html += "<div class='data' id='t'>--</div><div class='data' id='d'>--</div>";
  html += "</body></html>";
  server.send(200, "text/html", html);
}

void handleData() {
  char json[100];
  sprintf(json, "{\"temp\":%.2f, \"dist\":%u}", mlx.readObjectTempC(), tof.read());
  server.send(200, "application/json", json);
}

void setup() {
  Serial.begin(115200);
  Wire.begin(I2C_SDA, I2C_SCL);
  Wire.setClock(100000); 

  Serial.println("--- VL53L1X Specific Test ---");

  if (mlx.begin()) {
    Serial.println("MLX90614: OK");
  }

  tof.setTimeout(500);
  if (!tof.init()) {
    Serial.println("VL53L1X: INIT FAILED (Hardware Mismatch)");
  } else {
    Serial.println("VL53L1X: INIT SUCCESS!");

    tof.setDistanceMode(VL53L1X::Medium); // Good for laser standoff
    tof.setMeasurementTimingBudget(50000);
    tof.startContinuous(50);
  }
  WiFi.softAP("Laser-Bot-Link", "laser123");
  server.on("/", handleRoot);
  server.on("/data", handleData);
  server.begin();
}

void loop() {
  server.handleClient();
  uint16_t distance = tof.read(); 

  float objTemp = mlx.readObjectTempC();

  Serial.print("Temp: ");
  Serial.print(objTemp);
  Serial.print(" C | Distance: ");

  if (distance > 5000) { 
    Serial.println("Out of Range");
  } else {
    Serial.print(distance);
    Serial.println(" mm");
  }

  delay(100);
}
