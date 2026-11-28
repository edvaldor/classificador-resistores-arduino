/*
  Classificador de resistores - Arduino Uno R3 / ATmega328P
  Ligacao: resistor isolado entre A0 e GND.
  Usa o pull-up interno. Resultados sao estimativas.
  Monitor Serial: 9600 baud.

  Calibracao a cada reinicio:
  1. Conecte um resistor conhecido de 10 kOhm entre A0 e GND.
  2. Envie C e aguarde a confirmacao.
  3. Troque pelo resistor a classificar.

  Se souber o valor real da referencia, ajuste REFERENCIA_OHMS.
  Media reduz oscilacao; nao elimina erros do pull-up interno.
*/
#include <Arduino.h>
#include <math.h>

const byte PINO = A0;
const float REFERENCIA_OHMS = 1000.0;
const byte AMOSTRAS = 32;
const byte TAMANHO_JANELA = 5;

// Limites inferiores das classes 2 a 8, em ohms.
const float LIMITES[] = {
  100.0, 1000.0, 10000.0, 33000.0,
  100000.0, 330000.0, 1000000.0
};

float janela[TAMANHO_JANELA];
byte posicao = 0;
byte quantidade = 0;
float resistenciaInterna = 0;
bool calibrando = false;
unsigned long ultimaMensagem = 0;

float lerMedia() {
  unsigned long soma = 0;
  for (byte i = 0; i < AMOSTRAS; i++) {
    soma += analogRead(PINO);
    delayMicroseconds(500);
  }
  return soma / float(AMOSTRAS);
}

byte classificar(float resistencia) {
  for (byte i = 0; i < 7; i++) {
    if (resistencia < LIMITES[i]) return i + 1;
  }
  return 8;
}

bool pertoDoLimite(float resistencia) {
  for (byte i = 0; i < 7; i++) {
    // Margem de triagem, nao especificacao de exatidao.
    if (fabs(resistencia - LIMITES[i]) <= LIMITES[i] * 0.05) {
      return true;
    }
  }
  return false;
}

void imprimirResistencia(float resistencia) {
  if (resistencia >= 1000000.0) {
    Serial.print(resistencia / 1000000.0, 2);
    Serial.print(F(" MOhm"));
  } else if (resistencia >= 1000.0) {
    Serial.print(resistencia / 1000.0, 2);
    Serial.print(F(" kOhm"));
  } else {
    Serial.print(resistencia, 0);
    Serial.print(F(" ohms"));
  }
}

void setup() {
  Serial.begin(9600);
  analogReference(DEFAULT);
  pinMode(PINO, INPUT_PULLUP);
  delay(100);
  Serial.println(F("CLASSIFICADOR - 8 COMPARTIMENTOS"));
  Serial.println(F("Conecte a referencia entre A0 e GND."));
  Serial.print(F("Referencia configurada: "));
  imprimirResistencia(REFERENCIA_OHMS);
  Serial.println();
  Serial.println(F("Envie C para calibrar. Repita apos cada reinicio."));
}

void loop() {
  while (Serial.available() > 0) {
    char comando = Serial.read();
    if (comando == 'c' || comando == 'C') {
      calibrando = true;
      quantidade = 0;
      posicao = 0;
      Serial.println(F("Calibrando: mantenha a referencia conectada."));
    }
  }

  float leitura = lerMedia();
  delay(150);
  bool mostrar = millis() - ultimaMensagem >= 800;
  if (mostrar) ultimaMensagem = millis();

  // Valores extremos nao permitem distinguir com seguranca
  // um componente de um curto, circuito aberto ou mau contato.
  if (leitura <= 2.0 || leitura >= 1020.0) {
    quantidade = 0;
    posicao = 0;
    if (mostrar) {
      if (leitura <= 2.0) {
        Serial.println(F("Muito baixa ou curto: conferir com multimetro."));
      } else {
        Serial.println(F("Sem contato ou resistencia acima da faixa."));
      }
    }
    return;
  }

  janela[posicao] = leitura;
  posicao = (posicao + 1) % TAMANHO_JANELA;
  if (quantidade < TAMANHO_JANELA) quantidade++;

  if (quantidade < TAMANHO_JANELA) return;

  float soma = 0;
  float menor = janela[0];
  float maior = janela[0];
  for (byte i = 0; i < TAMANHO_JANELA; i++) {
    soma += janela[i];
    menor = min(menor, janela[i]);
    maior = max(maior, janela[i]);
  }
  float media = soma / TAMANHO_JANELA;

  // Ajusta a estabilidade a aproximadamente 2% em resistencia,
  // com piso de um passo do ADC. A resolucao e avaliada abaixo.
  float toleranciaADC = max(1.0f, 0.02f * media * (1023.0f - media) / 1023.0f);
  if (maior - menor > toleranciaADC) {
    if (mostrar) Serial.println(F("Estabilizando... confira os contatos."));
    return;
  }

  if (calibrando) {
    float estimativa = REFERENCIA_OHMS * (1023.0 - media) / media;
    // Verificacao ampla para pegar erros grosseiros de montagem.
    if (estimativa < 15000.0 || estimativa > 70000.0) {
      if (mostrar) Serial.println(F("Confira a referencia e a ligacao. Calibracao pendente."));
      return;
    }
    resistenciaInterna = estimativa;
    calibrando = false;
    quantidade = 0;
    posicao = 0;
    Serial.println(F("Calibrado. Agora troque pelo resistor a medir."));
    return;
  }

  if (resistenciaInterna == 0) {
    if (mostrar) Serial.println(F("Conecte a referencia e envie C para calibrar."));
    return;
  }
  if (!mostrar) return;

  float resistencia = resistenciaInterna * media / (1023.0 - media);
  Serial.print(F("Estimativa: "));
  imprimirResistencia(resistencia);

  if (media < 20.0 || media > 1003.0) {
    Serial.println(F(" | RESOLUCAO BAIXA: confirmar antes de separar."));
    return;
  }

  Serial.print(F(" | Compartimento "));
  Serial.print(classificar(resistencia));
  if (pertoDoLimite(resistencia)) {
    Serial.print(F(" | PERTO DO LIMITE: conferir valor nominal."));
  }
  Serial.println();
}
