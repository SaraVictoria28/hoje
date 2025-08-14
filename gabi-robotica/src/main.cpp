#include <Arduino.h>
#include "estado.h"
#include <WiFi.h>


// Configurando a rede
const char *ssid = "gabi";
const char *password = "gabi1551";

// Define o número da porta do servidor web
WiFiServer server(80);

String header;

// Variáveis para controle de tempo da conexão do cliente
bool executarAutomatico = false;

// Entradas (nomes e GPIOs)
#define ENTRADA_VP 36  // ED0 - SENSOR DE INICIO
#define ENTRADA_VN 39  // ED1 - SENSOR METALICO
#define ENTRADA_D34 34 // ED2 - SENSOR FINAL
#define ENTRADA_D32 32 // ED3 - SENSOR OPTICO2
#define ENTRADA_D33 33 // ED4 - SENSOR MEDIDOR MEIO
#define ENTRADA_D25 25 // ED5 - SENSOR MEDIDOR FINAL
#define ENTRADA_D26 26 // ED6 - SENSOR MAGAZINE AVANÇADO
#define ENTRADA_D27 27 // ED7 -

// Saídas correspondentes
#define SAIDA_D23 23 // SD0 - TRAVA/PINO
#define SAIDA_D22 22 // SD1 - ESTEIRA
#define SAIDA_D21 21 // SD2 - SEPARADOR
#define SAIDA_D19 19 // SD3 - MAGAZINE
#define SAIDA_D18 18 // SD4 - MEDIDOR
#define SAIDA_TX2 17 // SD5 -
#define SAIDA_RX2 16 // SD6 -
#define SAIDA_D4 4   // SD7 -


Estado estadoAtual = ESTADO_1;
// 

void setup()
{
  Serial.begin(9600);
  // Configurar entradas
  pinMode(ENTRADA_VP, INPUT);
  pinMode(ENTRADA_VN, INPUT);
  pinMode(ENTRADA_D34, INPUT);
  pinMode(ENTRADA_D32, INPUT);
  pinMode(ENTRADA_D33, INPUT);
  pinMode(ENTRADA_D25, INPUT);
  pinMode(ENTRADA_D26, INPUT);
  pinMode(ENTRADA_D27, INPUT);

  // Configurar saídas
  pinMode(SAIDA_D23, OUTPUT);
  pinMode(SAIDA_D22, OUTPUT);
  pinMode(SAIDA_D21, OUTPUT); // separador
  pinMode(SAIDA_D19, OUTPUT);
  pinMode(SAIDA_D18, OUTPUT);
  pinMode(SAIDA_TX2, OUTPUT);
  pinMode(SAIDA_RX2, OUTPUT);
  pinMode(SAIDA_D4, OUTPUT);

    pinMode(ENTRADA_VP, LOW);
  pinMode(ENTRADA_VN, LOW);
  pinMode(ENTRADA_D34, LOW);
  pinMode(ENTRADA_D32, LOW);
  pinMode(ENTRADA_D33, LOW);
  pinMode(ENTRADA_D25, LOW);
  pinMode(ENTRADA_D26, LOW);
  pinMode(ENTRADA_D27, LOW);

  // Reset das Saídas
  digitalWrite(SAIDA_D23, LOW); // trava
  digitalWrite(SAIDA_D22, LOW); // esteira
  digitalWrite(SAIDA_D21, LOW); // separador
  digitalWrite(SAIDA_D19, LOW); // magazine
  digitalWrite(SAIDA_D18, LOW); // medidor
  digitalWrite(SAIDA_TX2, LOW); // (não utilizado)
  digitalWrite(SAIDA_RX2, LOW); // (não utilizado)
  digitalWrite(SAIDA_D4, LOW);  // (não utilizado)

  //Inicializa Wi-Fi
  IPAddress local_IP(10, 200, 7, 39);
  IPAddress gateway(10, 200, 7, 1);
  IPAddress subnet(255, 255, 255, 0);
  WiFi.softAPConfig(local_IP, gateway, subnet);
  WiFi.softAP(ssid, password);
  delay(1000); // Aguarda a conexão do Wi-Fi
 server.begin();
  Serial.println("Servidor iniciado.");
  Serial.print("Endereço IP: ");
  Serial.println(WiFi.localIP());
}

void executarEstadosAutomaticamente()
{
  while (estadoAtual != ESTADO_1 || executarAutomatico)
  {
    switch (estadoAtual)
    {
      case ESTADO_1:
        if (digitalRead(ENTRADA_VP) == HIGH)
        {
          digitalWrite(SAIDA_D22, HIGH);
          estadoAtual = ESTADO_2;
          delay(2000);
        }
        break;

      case ESTADO_2:
        if (digitalRead(ENTRADA_D32) == HIGH)
        {
          bool ehMetal = digitalRead(ENTRADA_VN) == LOW;
          digitalWrite(SAIDA_D21, ehMetal ? LOW : HIGH);
          estadoAtual = ESTADO_3;
        }
        break;

      case ESTADO_3:
        if (digitalRead(ENTRADA_D32) == HIGH)
        {
          digitalWrite(SAIDA_D19, HIGH);
          delay(2000);
          estadoAtual = ESTADO_4;
        }
        break;

      case ESTADO_4:
        if (digitalRead(ENTRADA_D26) == LOW)
        {
          digitalWrite(SAIDA_D19, LOW);
          delay(1500);
          digitalWrite(SAIDA_D23, HIGH);
          digitalWrite(SAIDA_D19, HIGH);
          delay(1000);
          digitalWrite(SAIDA_D19, LOW);
          estadoAtual = ESTADO_5;
        }
        break;

      case ESTADO_5:
        if (digitalRead(ENTRADA_D34) == LOW)
        {
          digitalWrite(SAIDA_D21, LOW);
          digitalWrite(SAIDA_D23, LOW);
          delay(1500);
          digitalWrite(SAIDA_D22, LOW);
          estadoAtual = ESTADO_1;
          executarAutomatico = false;
        }
        break;
    }
  }
}

void loop()
{
  WiFiClient client = server.available();
  if (client)
  {
    String currentLine = "";
    header = "";

    while (client.connected())
    {
      if (client.available())
      {
        char c = client.read();
        header += c;

        if (c == '\n')
        {
          if (currentLine.length() == 0)
          {
            client.println("HTTP/1.1 200 OK");
            client.println("Content-type:text/html");
            client.println("Connection: close");
            client.println();

            client.println("<!DOCTYPE html><html><head><meta charset='UTF-8'><title>Controle</title></head><body>");
            client.println("<a href='/modo_automatico'><button>Iniciar Automático</button></a>");
            client.println("</body></html>");
            client.println();

            if (header.indexOf("GET /modo_automatico") >= 0)
            {
              executarAutomatico = true;
            }

            break;
          }
          else
          {
            currentLine = "";
          }
        }
        else if (c != '\r')
        {
          currentLine += c;
        }
      }
    }

    header = "";
    client.stop();
  }

  if (executarAutomatico)
  {
    executarEstadosAutomaticamente();
  }
}