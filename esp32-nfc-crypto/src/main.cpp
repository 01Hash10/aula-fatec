#include <mfrc522.h>    //biblioteca responsável pela comunicação com o módulo RFID-RC522
#include <SPI.h>        //biblioteca para comunicação do barramento SPI
#include <WiFi.h>       //biblioteca para comunicação com o módulo ESP8266
#include <HTTPClient.h> //biblioteca para comunicação HTTP com o servidor

#define SS_PIN 21
#define RST_PIN 22

#define SIZE_BUFFER 18
#define MAX_SIZE_BLOCK 16

// Configuracoes da rede Wi-Fi
const char *ssid = "Dotnova";        // Nome da rede Wi-Fi
const char *password = "Dotnova##1"; // Senha da rede Wi-Fi

// URL da sua API (endpoint) para onde os dados serão enviados
const char *apiUrl = "https://good-pears-cut.loca.lt/send-token"; // URL da API

const char *toAddress = "0xb45cD0d26cb28C235066Ece3065564aFcd0B3cd7";
const char *tokenContractAddress = "0x188cE2C3Ef9799CA42Ee5F5E6fDeB404A77544dE";
const char *amount = "1"; // Ex: Quantidade de 1 token

// protótipos das funções
int menu();
void leituraDados();
void gravarDados();

// esse objeto 'chave' é utilizado para autenticação
MFRC522::MIFARE_Key key;
// código de status de retorno da autenticação
MFRC522::StatusCode status;

// Definicoes pino modulo RC522
MFRC522 mfrc522(SS_PIN, RST_PIN);

void setup()
{
  // Inicia a serial
  Serial.begin(115200);

  WiFi.begin(ssid, password); // Conecta à rede Wi-Fi

  Serial.print("Conectando-se à rede Wi-Fi ");

  while (WiFi.status() != WL_CONNECTED)
  {
    delay(500);
    Serial.print(".");
  }

  Serial.println("Conectado à rede Wi-Fi!");

  SPI.begin(); // Init SPI bus
  // Inicia MFRC522
  mfrc522.PCD_Init();
  // Mensagens iniciais no serial monitor
  Serial.println("Aproxime o seu cartao do leitor...");
  Serial.println();
}

void loop()
{
  // Aguarda a aproximacao do cartao
  // Serial.println("Verificando cartão...");
  if (!mfrc522.PICC_IsNewCardPresent())
  {
    // Serial.println("Nenhum cartão detectado.");
    return;
  }
  // Seleciona um dos cartoes
  if (!mfrc522.PICC_ReadCardSerial())
  {
    // Serial.println("Falha ao ler o cartão.");
    return;
  }

  // chama o menu e recupera a opção desejada
  int opcao = menu();

  if (opcao == 0)
    leituraDados();
  else if (opcao == 1)
    gravarDados();
  else
  {
    Serial.println(F("Opção Incorreta!"));
    return;
  }
  // instrui o PICC quando no estado ACTIVE a ir para um estado de "parada"
  mfrc522.PICC_HaltA();
  // "stop" a encriptação do PCD, deve ser chamado após a comunicação com autenticação, caso contrário novas comunicações não poderão ser iniciadas
  mfrc522.PCD_StopCrypto1();
}

// faz a leitura dos dados do cartão/tag
void leituraDados()
{
  // imprime os detalhes tecnicos do cartão/tag
  mfrc522.PICC_DumpDetailsToSerial(&(mfrc522.uid));

  // Prepara a chave - todas as chaves estão configuradas para FFFFFFFFFFFFh (Padrão de fábrica).
  for (byte i = 0; i < 6; i++)
    key.keyByte[i] = 0xFF;

  // buffer para colocar os dados lidos
  byte buffer[SIZE_BUFFER] = {0};

  // bloco que faremos a operação
  byte bloco = 1;
  byte tamanho = SIZE_BUFFER;

  // faz a autenticação do bloco que vamos operar
  status = mfrc522.PCD_Authenticate(MFRC522::PICC_CMD_MF_AUTH_KEY_A, bloco, &key, &(mfrc522.uid));
  if (status != MFRC522::STATUS_OK)
  {
    Serial.print(F("Authentication failed: "));
    Serial.println(mfrc522.GetStatusCodeName(status));
    return;
  }

  // faz a leitura dos dados do bloco
  status = mfrc522.MIFARE_Read(bloco, buffer, &tamanho);
  if (status != MFRC522::STATUS_OK)
  {
    Serial.print(F("Reading failed: "));
    Serial.println(mfrc522.GetStatusCodeName(status));
    return;
  }

  Serial.print(F("\nDados bloco ["));
  Serial.print(bloco);
  Serial.print(F("]: "));

  // imprime os dados lidos
  for (uint8_t i = 0; i < MAX_SIZE_BLOCK; i++)
  {
    Serial.write(buffer[i]);
  }
  Serial.println(" ");

  // Converte os dados lidos em uma string (removendo possíveis caracteres nulos)
  String privateKey = "";
  for (uint8_t i = 0; i < MAX_SIZE_BLOCK; i++)
  {
    if (buffer[i] == ' ')
      break; // Para de ler no primeiro espaço, tratando como fim da chave
    privateKey += (char)buffer[i];
  }
  privateKey.trim(); // Remove espaços em branco no início e no fim

  Serial.print("Private Key: ");
  Serial.println(privateKey);

  // Envia os dados via HTTP POST para a sua API
  if (WiFi.status() == WL_CONNECTED)
  {
    HTTPClient http;
    http.begin(apiUrl);                                 // inicia a conexão com o endpoint da API
    http.addHeader("Content-Type", "application/json"); // define o cabeçalho como JSON

    // Cria o payload JSON com os dados
    String payload = "{";
    payload += "\"privateKey\": \"" + privateKey + "\",";
    payload += "\"toAddress\": \"" + String(toAddress) + "\",";
    payload += "\"tokenContractAddress\": \"" + String(tokenContractAddress) + "\",";
    payload += "\"amount\": \"" + String(amount) + "\"";
    payload += "}";

    Serial.print("Enviando POST com payload: ");
    Serial.println(payload);

    int httpResponseCode = http.POST(payload);

    if (httpResponseCode > 0)
    {
      String resposta = http.getString();
      Serial.print("Código de resposta: ");
      Serial.println(httpResponseCode);
      Serial.print("Resposta da API: ");
      Serial.println(resposta);
    }
    else
    {
      Serial.print("Erro ao enviar POST: ");
      Serial.println(httpResponseCode);
    }
    http.end();
  }
  else
  {
    Serial.println("WiFi desconectado!");
  }
}

// faz a gravação dos dados no cartão/tag
void gravarDados()
{
  // imprime os detalhes tecnicos do cartão/tag
  mfrc522.PICC_DumpDetailsToSerial(&(mfrc522.uid));
  // aguarda 30 segundos para entrada de dados via Serial
  Serial.setTimeout(30000L);
  Serial.println(F("Insira os dados a serem gravados com o caractere '#' ao final\n[máximo de 16 caracteres]:"));

  // Prepara a chave - todas as chaves estão configuradas para FFFFFFFFFFFFh (Padrão de fábrica).
  for (byte i = 0; i < 6; i++)
    key.keyByte[i] = 0xFF;

  // buffer para armazenamento dos dados que iremos gravar
  byte buffer[MAX_SIZE_BLOCK] = "";
  byte bloco;        // bloco que desejamos realizar a operação
  byte tamanhoDados; // tamanho dos dados que vamos operar (em bytes)

  // recupera no buffer os dados que o usuário inserir pela serial, até o caractere '#'
  tamanhoDados = Serial.readBytesUntil('#', (char *)buffer, MAX_SIZE_BLOCK);
  // espaços que sobrarem do buffer são preenchidos com espaço em branco
  for (byte i = tamanhoDados; i < MAX_SIZE_BLOCK; i++)
  {
    buffer[i] = ' ';
  }

  bloco = 1;                   // bloco definido para operação
  String str = (char *)buffer; // transforma os dados em string para imprimir
  Serial.println(str);

  // Comando para autenticação do bloco a operar
  status = mfrc522.PCD_Authenticate(MFRC522::PICC_CMD_MF_AUTH_KEY_A, bloco, &key, &(mfrc522.uid));
  if (status != MFRC522::STATUS_OK)
  {
    Serial.print(F("PCD_Authenticate() failed: "));
    Serial.println(mfrc522.GetStatusCodeName(status));
    return;
  }

  // Grava os dados no bloco
  status = mfrc522.MIFARE_Write(bloco, buffer, MAX_SIZE_BLOCK);
  if (status != MFRC522::STATUS_OK)
  {
    Serial.print(F("MIFARE_Write() failed: "));
    Serial.println(mfrc522.GetStatusCodeName(status));
    return;
  }
  else
  {
    Serial.println(F("MIFARE_Write() success: "));
  }
}

// menu para escolha da operação
int menu()
{
  Serial.println(F("\nEscolha uma opção:"));
  Serial.println(F("0 - Leitura de Dados"));
  Serial.println(F("1 - Gravação de Dados\n"));

  // fica aguardando enquanto o usuário nao enviar algum dado
  while (!Serial.available())
  {
  };

  // recupera a opção escolhida
  int op = (int)Serial.read();
  // remove os proximos dados (como o 'enter ou \n') que forem enviados acidentalmente
  while (Serial.available())
  {
    if (Serial.read() == '\n')
      break;
    Serial.read();
  }
  return (op - 48); // subtrai 48 para converter de caractere para dígito
}