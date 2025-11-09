#include <WiFi.h>
#include <PubSubClient.h>
#include <ArduinoOTA.h>
#include <WireGuard-ESP32.h>
#include <string>
using namespace std;

char ssid[] = "SSID";
char password[] = "*****";

const char broker[] = "192.168.***.***";//"test.mosquitto.org";
const char hertopic[] = "IoT/KataAraLights";
int port = 1883;

// WireGuard configuration --- UPDATE this configuration from JSON
char private_key[] = "*****";
IPAddress local_ip(10, 8, 0, 11);
char public_key[] = "*****";
char endpoint_address[] = "*****"; // IP of Wireguard endpoint to connect to.
int endpoint_port = 51820;

static WireGuard wg;
WiFiClient Wclient;
PubSubClient client(Wclient);



const int lightPin = 2;

int powerState = 0; // 0 = OFF, 1 = ON, 2 = MORSE
//~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

//For letters
char* letters[] = {
".-", "-...", "-.-.", "-..", ".", "..-.", "--.", "....", "..", // A-I
".---", "-.-", ".-..", "--", "-.", "---", ".--.", "--.-", ".-.", // J-R 
"...", "-", "..-", "...-", ".--", "-..-", "-.--", "--.." // S-Z
};

//For Numbers
char* numbers[] = {
  "-----", ".----", "..---", "...--", "....-", ".....",
"-....", "--...", "---..", "----."
};
int dotDelay = 200;

//~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

void WifiConnect() {
  
    WiFi.begin(ssid, password);
    while (WiFi.status() != WL_CONNECTED) {
        Serial.print(".");
        delay(500); // waiting for the connection
    }
    Serial.println();
    Serial.println("Connected to the network, IP: ");
    Serial.println(WiFi.localIP()); 

    wg.begin(
        local_ip,
        private_key,
        endpoint_address,
        public_key,
        endpoint_port);

    delay(1000);

}

void callback(char* topic, byte* payload, unsigned int length) {
  Serial.print("Message arrived [");
  Serial.print(topic);
  Serial.print("] ");

  string str_mesg;
  for (int i=0;i<length;i++) {
    char curbyte = (char)payload[i];
    Serial.print(curbyte);
    str_mesg += curbyte;
  }
  
  if (str_mesg == "PowerOn") {
    powerState = 1;
    digitalWrite(lightPin, HIGH);
  }

  else if (str_mesg == "PowerOff") {
    powerState = 0;
    digitalWrite(lightPin, LOW);
  }

  else {
    for (int i=0;i<length;i++) {
      morseTranslator((char)payload[i]);
    }

    if (powerState==0) {
      digitalWrite(lightPin, LOW);
    }
    else if (powerState==1) {
      digitalWrite(lightPin, HIGH);
    }
  }

  
//  Serial.println();
//  digitalWrite(lightPin, HIGH);
//  delay(1000);
//  digitalWrite(lightPin, LOW);
//  delay(1000);
}

void reconnect() {
  // Loop until we're reconnected
  while (!client.connected()) {
    Serial.print("Attempting MQTT connection...");
    // Attempt to connect
    if (client.connect("espClient", "USER", "Pass")) {
      Serial.println("connected");
      // Once connected, publish an announcement...
      client.publish("KataAra","hello world");
      // ... and resubscribe
      client.subscribe(hertopic);
    } else {
      Serial.print("failed, rc=");
      Serial.print(client.state());
      Serial.println(" try again in 5 seconds");
      // Wait 5 seconds before retrying
      delay(5000);
    }
  }
}

void setup()
{
    Serial.begin(115200);
    client.setServer(broker, 1883);
    client.setCallback(callback);
    pinMode(8,OUTPUT);
    WifiConnect();
    
    Serial.println("Adjusting system time...");
    configTime(9 * 60 * 60, 0, "ntp.jst.mfeed.ad.jp", "ntp.nict.jp", "time.google.com");

    Serial.println("Connected. Initializing WireGuard...");
    wg.begin(
        local_ip,
        private_key,
        endpoint_address,
        public_key,
        endpoint_port);

    delay(1000);

        
    //=====__ OTA __========//
              ArduinoOTA.onStart([]() {
                String type;
                if (ArduinoOTA.getCommand() == U_FLASH) {
                  type = "sketch";
                } else {  // U_FS
                  type = "filesystem";
                }
            
                // NOTE: if updating FS this would be the place to unmount FS using FS.end()
                Serial.println("Start updating " + type);
              });
              ArduinoOTA.onEnd([]() {
                Serial.println("\nEnd");
              });
              ArduinoOTA.onProgress([](unsigned int progress, unsigned int total) {
                Serial.printf("Progress: %u%%\r", (progress / (total / 100)));
              });
              ArduinoOTA.onError([](ota_error_t error) {
                Serial.printf("Error[%u]: ", error);
                if (error == OTA_AUTH_ERROR) {
                  Serial.println("Auth Failed");
                } else if (error == OTA_BEGIN_ERROR) {
                  Serial.println("Begin Failed");
                } else if (error == OTA_CONNECT_ERROR) {
                  Serial.println("Connect Failed");
                } else if (error == OTA_RECEIVE_ERROR) {
                  Serial.println("Receive Failed");
                } else if (error == OTA_END_ERROR) {
                  Serial.println("End Failed");
                }
              });
              ArduinoOTA.begin();
    //=====__ OTA __========//
    if (!client.connected()) {
      reconnect();
    }

    pinMode(lightPin, OUTPUT);
    digitalWrite(lightPin, LOW);
    
    for (int i=0; i<7; i++){
      digitalWrite(8, LOW);
      delay(50);
      digitalWrite(8, HIGH);
      delay(50);
    }
    
}


void loop() {
  if (!client.connected()) {
    reconnect();
  }
  
  ArduinoOTA.handle();
  
  client.loop();
}

void morseTranslator(char ch) {
  if (ch >= 'a' && ch <= 'z')
  {
  flashSequence(letters[ch - 'a']);
  }
  else if (ch >= 'A' && ch <= 'Z') {
  flashSequence(letters[ch - 'A']); }
  else if (ch >= '0' && ch <= '9') {
  flashSequence(numbers[ch - '0']); }
  else if (ch == ' ') {
  delay(dotDelay * 4);
  }
}

void flashSequence(char* sequence) {
int i = 0;
while (sequence[i] != NULL) {
        flashDotOrDash(sequence[i]);
i++; }
delay(dotDelay * 3);
}


void flashDotOrDash(char dotOrDash) {
digitalWrite(lightPin, HIGH); if (dotOrDash == '.')
{
    delay(dotDelay);
  }
else // must be a - 
{
delay(dotDelay * 3); }
digitalWrite(lightPin, LOW); delay(dotDelay);
}