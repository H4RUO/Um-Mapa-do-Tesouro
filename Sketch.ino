#include <DHT.h>

// ** PINAGEM SINCRONIZADA COM SEU DIAGRAM.JSON **
#define UMIDADE_PIN 17   // Pino de Dados do Sensor DHT22
#define DHT_TIPO DHT22   
#define BOMBA_PIN 16     // Pino de Controle do Relé (GPIO 16 no diagrama)
#define NITROGENIO_PIN 18 // Botão N (GPIO 18 - btn2)
#define FOSFORO_PIN 19   // Botão P (GPIO 19 - btn1)
#define POTASSIO_PIN 21  // Botão K (GPIO 21 - btn3)
#define PH_LDR_PIN 34    // Pino Analógico para o LDR

// ** PARAMETROS DA CULTURA (Tomateiro) **
const float LIMITE_UMIDADE_MIN = 50.0;
const float PH_FAIXA_INFERIOR = 5.5;  
const float PH_FAIXA_SUPERIOR = 7.5;  
const int NPK_MINIMO_ATIVO = 2;       

DHT sensorUmidade(UMIDADE_PIN, DHT_TIPO);

void leituraEProcessamento();
void acionarBomba(bool n_ok, bool p_ok, bool k_ok, float ph_lido, float umidade_lida);

void setup() {
  Serial.begin(115200);
  sensorUmidade.begin();
  
  // Configuração dos Pinos
  pinMode(BOMBA_PIN, OUTPUT);
  digitalWrite(BOMBA_PIN, HIGH); // Inicia a bomba DESLIGADA (HIGH = OFF no módulo Wokwi)
  
  pinMode(NITROGENIO_PIN, INPUT_PULLUP);
  pinMode(FOSFORO_PIN, INPUT_PULLUP);
  pinMode(POTASSIO_PIN, INPUT_PULLUP);
  
  Serial.println(">>> FarmTech Solutions - Sistema de Irrigacao Ativo (Revisado) <<<");
}

void loop() {
  leituraEProcessamento();
  delay(3000); // Espera 3 segundos entre os ciclos
}

void leituraEProcessamento() {
  // Leitura de Sensores e Botões
  bool n_ok = digitalRead(NITROGENIO_PIN) == LOW; // Pressionado = TRUE
  bool p_ok = digitalRead(FOSFORO_PIN) == LOW;
  bool k_ok = digitalRead(POTASSIO_PIN) == LOW;

  float umidade_lida = sensorUmidade.readHumidity();
  int valor_analogico_ldr = analogRead(PH_LDR_PIN); 

  // Mapeamento Didático do LDR (0-4095) para pH (0-14)
  float ph_lido = map(valor_analogico_ldr, 0, 4095, 0, 14.0); 

  if (isnan(umidade_lida)) {
    Serial.println("Falha na leitura do sensor DHT. Pulando.");
    return;
  }
  
  // Exibição de Dados no Monitor Serial
  Serial.println("--- Dados Coletados ---");
  Serial.print("N: "); Serial.print(n_ok ? "SIM" : "NAO");
  Serial.print(" | P: "); Serial.print(p_ok ? "SIM" : "NAO");
  Serial.print(" | K: "); Serial.print(k_ok ? "SIM" : "NAO");
  Serial.print(" | pH: "); Serial.print(ph_lido, 1);
  Serial.print(" | Umidade: "); Serial.print(umidade_lida, 1); Serial.println("%");

  acionarBomba(n_ok, p_ok, k_ok, ph_lido, umidade_lida);
}

void acionarBomba(bool n_ok, bool p_ok, bool k_ok, float ph_lido, float umidade_lida) {
  
  // Avaliação das Condições da Irrigação
  bool condicao_umidade = (umidade_lida < LIMITE_UMIDADE_MIN);
  int npk_ativos = n_ok + p_ok + k_ok;
  bool condicao_npk = (npk_ativos >= NPK_MINIMO_ATIVO);
  bool condicao_ph = (ph_lido >= PH_FAIXA_INFERIOR && ph_lido <= PH_FAIXA_SUPERIOR);

  // Lógica de Controle: Liga SE (Umidade BAIXA E NPK SUFICIENTE E pH ACEITÁVEL)
  if (condicao_umidade && condicao_npk && condicao_ph) {
    digitalWrite(BOMBA_PIN, LOW); // LIGA o relé (LOW)
    Serial.println("!!! LIGANDO BOMBA D'ÁGUA !!!");
  } else {
    digitalWrite(BOMBA_PIN, HIGH); // DESLIGA o relé (HIGH)
    Serial.printf("Bomba DESLIGADA. Condições pendentes: UMIDADE(%s) NPK(%s) pH(%s)\n",
                  condicao_umidade ? "OK" : "ALTA",
                  condicao_npk ? "OK" : "FALHA",
                  condicao_ph ? "OK" : "FORA");
  }
}
