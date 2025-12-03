#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <PubSubClient.h>
#include <ArduinoJson.h>

const char* ssid     = "iPhone de Alex";
const char* password = "Adrianito1";

const char* mqttServer = "a2pbgif2rfjea8-ats.iot.us-east-2.amazonaws.com";
const char* clientID   = "esp32_riego1";
const char* thingName  = "riego_thing";

const int PIN_SENSOR_HUMEDAD = 32;
const int PIN_BOMBA          = 12;

int humedadAnterior = -1;
bool bombaEstado = false;

bool modoAuto = true;
bool overrideAlexa = false;
unsigned long overrideTimer = 0;
const unsigned long overrideDuration = 180000;

const char* mqtt_ca_cert =
"-----BEGIN CERTIFICATE-----\n"
"MIIDQTCCAimgAwIBAgITBmyfz5m/jAo54vB4ikPmljZbyjANBgkqhkiG9w0BAQsF\n"
"ADA5MQswCQYDVQQGEwJVUzEPMA0GA1UEChMGQW1hem9uMRkwFwYDVQQDExBBbWF6\n"
"b24gUm9vdCBDQSAxMB4XDTE1MDUyNjAwMDAwMFoXDTM4MDExNzAwMDAwMFowOTEL\n"
"MAkGA1UEBhMCVVMxDzANBgNVBAoTBkFtYXpvbjEZMBcGA1UEAxMQQW1hem9uIFJv\n"
"b3QgQ0EgMTCCASIwDQYJKoZIhvcNAQEBBQADggEPADCCAQoCggEBALJ4gHHKeNXj\n"
"ca9HgFB0fW7Y14h29Jlo91ghYPl0hAEvrAIthtOgQ3pOsqTQNroBvo3bSMgHFzZM\n"
"9O6II8c+6zf1tRn4SWiw3te5djgdYZ6k/oI2peVKVuRF4fn9tBb6dNqcmzU5L/qw\n"
"IFAGbHrQgLKm+a/sRxmPUDgH3KKHOVj4utWp+UhnMJbulHheb4mjUcAwhmahRWa6\n"
"VOujw5H5SNz/0egwLX0tdHA114gk957EWW67c4cX8jJGKLhD+rcdqsq08p8kDi1L\n"
"93FcXmn/6pUCyziKrlA4b9v7LWIbxcceVOF34GfID5yHI9Y/QCB/IIDEgEw+OyQm\n"
"jgSubJrIqg0CAwEAAaNCMEAwDwYDVR0TAQH/BAUwAwEB/zAOBgNVHQ8BAf8EBAMC\n"
"AYYwHQYDVR0OBBYEFIQYzIU07LwMlJQuCFmcx7IQTgoIMA0GCSqGSIb3DQEBCwUA\n"
"A4IBAQCY8jdaQZChGsV2USggNiMOruYou6r4lK5IpDB/G/wkjUu0yKGX9rbxenDI\n"
"U5PMCCjjmCXPI6T53iHTfIUJrU6adTrCC2qJeHZERxhlbI1Bjjt/msv0tadQ1wUs\n"
"N+gDS63pYaACbvXy8MWy7Vu33PqUXHeeE6V/Uq2V8viTO96LXFvKWlJbYK8U90vv\n"
"o/ufQJVtMVT8QtPHRh8jrdkPSHCa2XV4cdFyQzR1bldZwgJcJmApzyMZFo6IQ6XU\n"
"5MsI+yMRQ+hDKXJioaldXgjUkK642M4UwtBV8ob2xJNDd2ZhwLnoQdeXeGADbkpy\n"
"rqXRfboQnoZsG4q5WTP468SQvvG5\n"
"-----END CERTIFICATE-----\n";


const char* mqtt_client_cert =
"-----BEGIN CERTIFICATE-----\n"
"MIIDWTCCAkGgAwIBAgIUbt8NsC/uib7YC/kkpuX2gENSg68wDQYJKoZIhvcNAQEL\n"
"BQAwTTFLMEkGA1UECwxCQW1hem9uIFdlYiBTZXJ2aWNlcyBPPUFtYXpvbi5jb20g\n"
"SW5jLiBMPVNlYXR0bGUgU1Q9V2FzaGluZ3RvbiBDPVVTMB4XDTI1MTExNzE5NDY1\n"
"MFoXDTQ5MTIzMTIzNTk1OVowHjEcMBoGA1UEAwwTQVdTIElvVCBDZXJ0aWZpY2F0\n"
"ZTCCASIwDQYJKoZIhvcNAQEBBQADggEPADCCAQoCggEBANH/NBZyiZ/oPeliua8+\n"
"4YZ5l9u1wyQ5Eipog6t/J4Rt/86GgPFXwo4HX0RSCmbZRdK3TKEvb1bB0M7AUaup\n"
"ZfmJlIRKJxE7+rbtauQLL3a1dhE3Ti/yRc2D+AHN60On2SU4DWQpCABLrXzakAHq\n"
"Ahi5Rw6bPGDHfGM+NVHhtsUSXZUh1YgnKq+a0JlQh40meduSlXdLFBqJCfu3CCPN\n"
"ID2TqjIui5wPWsaG7oO2HhqnUCo0P8nc9Rk2/m8ghJ+eG/2nJqxlZZOSfHU8Uen7\n"
"+pTwhzaaHq6WDf4kT6p1/32z/t3ePbEJYwVnxPfGvfoBTViQk5twe/Ni2A/Qt9y4\n"
"NZUCAwEAAaNgMF4wHwYDVR0jBBgwFoAU9WGsau/ZgujIA1N5atZ1QHKN068wHQYD\n"
"VR0OBBYEFIy2vce0bwVZeij9Tf5SI7odyrehMAwGA1UdEwEB/wQCMAAwDgYDVR0P\n"
"AQH/BAQDAgeAMA0GCSqGSIb3DQEBCwUAA4IBAQCbC5Ft/FIdyMzot/6tctCXCx8Z\n"
"LEkTQk5ueAxWfcNUoc/1uJhEiw88+PnytXg/nzSBj/+TD6VtZQnE2ClLTtsRN24R\n"
"pICkejZsfRHh3m/C4xbbk/S4Nvh7pjGUJXdV8+AwLd/eCKCNUk6MwVixQ2R7+UkB\n"
"96Vpy227MTLbE7ABYwaMbNdNRH0TWkWIOY1Mwx99AU3qGr3GITSDNzo5vsBJ/Pjy\n"
"PTgG19YzS+JaIs6g0V9xG/vXXx92dhTnbF+GpONOxrBAp0z9qMB/ccah3KPAVNcu\n"
"tWNdkPU6RzuwIcW6TPfjrf9g6yK8W4IbhmhlNod54b2rR3FAWXxI6qxBfDCj\n"
"-----END CERTIFICATE-----\n";



const char* mqtt_private_key =
"-----BEGIN RSA PRIVATE KEY-----\n"
"MIIEowIBAAKCAQEA0f80FnKJn+g96WK5rz7hhnmX27XDJDkSKmiDq38nhG3/zoaA\n"
"8VfCjgdfRFIKZtlF0rdMoS9vVsHQzsBRq6ll+YmUhEonETv6tu1q5AsvdrV2ETdO\n"
"L/JFzYP4Ac3rQ6fZJTgNZCkIAEutfNqQAeoCGLlHDps8YMd8Yz41UeG2xRJdlSHV\n"
"iCcqr5rQmVCHjSZ525KVd0sUGokJ+7cII80gPZOqMi6LnA9axobug7YeGqdQKjQ/\n"
"ydz1GTb+byCEn54b/acmrGVlk5J8dTxR6fv6lPCHNpoerpYN/iRPqnX/fbP+3d49\n"
"sQljBWfE98a9+gFNWJCTm3B782LYD9C33Lg1lQIDAQABAoIBAD5/ts/rfNxTsYFx\n"
"eZQXoeV08OZaHV79gVOP0YhMCsXWOykLTPsHRIci2I6r4B6mEaraFPtv87Idcvjl\n"
"sijl/Myczs/kheYSNNcWqBaA4bpx3VbYX/PTJkU5PqnC0H9NSEpUeV/S+mekHlkn\n"
"b26yZ7dWBTjqqLihBns++32IMO5Ls/VISHCLRhalaD5tLfpqazM8lEYCnKv1+mxf\n"
"1kh3mWQ6i2xEEO7xs+eqqHUTp0sEIgbQ9TyO7GJPvJxC4GlsyceiquiUtPZ9ngPV\n"
"HER0O9vXNnfhSzfXFYXbX1H0EV3szkEGgUIqcFpWXN7YHzCyUNbBhIzRoCoK/cN5\n"
"Nldf8m0CgYEA7L5ZaFBsjhOuMKRLPvRagonexQhFSpDwdFJVfa4qCwpHkQHPf0cz\n"
"d0JiDGiCG5B9dObZwsLEcrmqvIafAO4gBYLsnCc9JWFVlDC0kvmiWtIYltQl8wTt\n"
"lfHeEB+UZqtn/rACMZyxncUODztHIjALMZ/z3zRqeI0C9FU5zi7D1L8CgYEA4xPq\n"
"TjS6JOKlx0SoF4dFFk+5M6mxME+ClRRbsRGdOyIoNN8pVrW2P6ksy765Xdcl8doD\n"
"gmbxwJuvLwWIG33D0UDhss9leJP1NnkDzO+Hn13LX92iL1lbOXgwLttHZvJ6ClBQ\n"
"v+GHBriT47x1jfHQmoTvWQk3y8f7YdAnaBcbZqsCgYEAnZBqrRSpyz2p91HBitrS\n"
"yoK8M2K3y1L/1ktd/tHFxadHzmjoEwvuYvdZjmyX+4SFGyLx18ANQ1XzHppyhQn3\n"
"YfOrSpqLBa/sZz6rUA65Ubz3BJuZzk5/WgaqBw0dld+KzWWTcDWbuSeHnfeT9lsH\n"
"eDW+99VI74baaoe2e1WAnL0CgYBtTLO2CwkiIfn7rV9fW9v0PlF9vYstHshS66aq\n"
"1zigMvO5Z0UlmHdtswd91oKw2ZNJE1AnH1f0BrvO3VHDMcjkWt+ISu2jmUwpeRxM\n"
"M2tLWUFAFpUvR0pyohhHJYL72XDGsBv+EBcHNCbzMk4/EYsAJUZzy80QiGTGkwO0\n"
"xZKJ2wKBgAXK3XoEtSP0B46LBFmuxH94Z1wd2HkY0116dIirCLreUF0Eo8xjUVxb\n"
"weZbOhis86+yN8FR/qlq7gcINet2QdaNG0FU5e9hK1V+NcmaWRPbV1CgqStWND2U\n"
"7ZMbjHl+fj7BfyHOcd8ZdYvpwcd9ZY2rqe7xFJU2KsKYP/2rp+sq\n"
"-----END RSA PRIVATE KEY-----\n";



WiFiClientSecure net;
PubSubClient client(net);


void publicarShadow(int humedad, const char* bomba)
{
    String topic = "$aws/things/" + String(thingName) + "/shadow/update";

    String payload =
      "{\"state\":{\"reported\":{"
      "\"humedad_actual\":" + String(humedad) + ","
      "\"bomba\":\"" + String(bomba) + "\""
      "}}}";

    client.publish(topic.c_str(), payload.c_str());
    Serial.println("[AWS] PUBLICADO:");
    Serial.println(payload);
}

void setBomba(bool on)
{
    bombaEstado = on;
    digitalWrite(PIN_BOMBA, on ? HIGH : LOW);
}


void callback(char* topic, byte* payload, unsigned int length)
{
    String msg;
    for (int i = 0; i < length; i++) msg += (char)payload[i];

    StaticJsonDocument<512> doc;
    if (deserializeJson(doc, msg)) return;

    if (String(topic).endsWith("/delta"))
    {
        if (doc["state"].containsKey("bomba"))
        {
            String cmd = doc["state"]["bomba"].as<String>();
            Serial.println("[ALEXA] comando = " + cmd);

            overrideAlexa = true;
            overrideTimer = millis();

            setBomba(cmd == "on");
            publicarShadow(humedadAnterior, cmd.c_str());
        }
        return;
    }
}

void connectWiFi()
{
    WiFi.begin(ssid, password);
    while (WiFi.status() != WL_CONNECTED)
    {
        Serial.println("Conectando WiFi...");
        delay(800);
    }
    Serial.println("WiFi OK");
}

void connectMQTT()
{
    net.setCACert(mqtt_ca_cert);
    net.setCertificate(mqtt_client_cert);
    net.setPrivateKey(mqtt_private_key);

    client.setServer(mqttServer, 8883);

    while (!client.connected())
    {
        Serial.println("Conectando MQTT...");

        if (client.connect(clientID))
        {
            Serial.println("MQTT OK");

            client.subscribe(("$aws/things/" + String(thingName) + "/shadow/update/delta").c_str());
            client.subscribe(("$aws/things/" + String(thingName) + "/shadow/update/doc").c_str());
        }
        else
        {
            Serial.println("MQTT FAIL");
            delay(1200);
        }
    }

    client.setCallback(callback);
}


void setup()
{
    Serial.begin(115200);
    pinMode(PIN_BOMBA, OUTPUT);
    pinMode(PIN_SENSOR_HUMEDAD, INPUT);
    digitalWrite(PIN_BOMBA, LOW);

    connectWiFi();
    connectMQTT();
}


void loop()
{
    if (!client.connected()) connectMQTT();
    client.loop();

    int humedad = analogRead(PIN_SENSOR_HUMEDAD);
    humedadAnterior = humedad;

    Serial.print("[HUMEDAD] = ");
    Serial.println(humedad);

    if (overrideAlexa)
    {
        if (millis() - overrideTimer > overrideDuration)
        {
            Serial.println("[OVERRIDE] Expirado, vuelve modo automático");
            overrideAlexa = false;
        }
    }


    if (!overrideAlexa && modoAuto)
    {
        if (!bombaEstado && humedad > 3500)
        {
            Serial.println("[AUTO] Encendiendo bomba por humedad alta");
            setBomba(true);
            publicarShadow(humedad, "on");
        }
        else if (bombaEstado && humedad < 3000)
        {
            Serial.println("[AUTO] Apagando bomba por humedad baja");
            setBomba(false);
            publicarShadow(humedad, "off");
        }
    }

    delay(1500);
}