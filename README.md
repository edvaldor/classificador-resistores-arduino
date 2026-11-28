# Classificador de resistores com Arduino

Projeto experimental para estimar a resistência de componentes e auxiliar sua organização em oito compartimentos. Utiliza um Arduino Uno R3, a entrada A0 e o resistor de pull-up interno, com indicação pelo Monitor Serial.

Desenvolvido por Edvaldo Rodrigues.

## Materiais

- Arduino Uno R3 ou compatível com ATmega328P.
- Cabo USB de dados.
- Dois fios, protoboard ou garras de teste.
- Resistor conhecido de 1 kΩ para calibração.
- Resistores isolados de outros circuitos para classificar.

## Montagem

Conecte uma perna do resistor ao pino A0 e a outra ao GND. A função `INPUT_PULLUP` ativa o resistor interno que fornece a corrente de medição.

| Ligação | Origem | Destino |
|---|---|---|
| Primeiro fio | A0 do Arduino | A10 da protoboard |
| Resistor | B10 da protoboard | B15 da protoboard |
| Segundo fio | A15 da protoboard | GND do Arduino |

Na protoboard convencional, A10 e B10 pertencem ao mesmo grupo de contatos. A15 e B15 também. Monte com o USB desconectado. O resistor deve estar isolado de outros circuitos e fontes de alimentação.

## Carregar e calibrar

1. Abra `classificador_resistores/classificador_resistores.ino` na IDE Arduino.
2. Selecione a placa **Arduino Uno** e a porta correspondente.
3. Envie o programa para a placa.
4. Abra o Monitor Serial em **9600 baud**.
5. Conecte o resistor de referência de **1 kΩ** entre A0 e GND.
6. Envie **C** ou **c** pelo Monitor Serial e aguarde a confirmação de calibração.
7. Substitua a referência pelo resistor a classificar e aguarde a estabilização.

Repita a calibração após cada reinício. A abertura do Monitor Serial pode reiniciar o Uno. Envie C novamente apenas quando o resistor de referência estiver conectado.

Um resistor de quatro faixas **marrom, preto, vermelho e dourado** tem valor nominal de 1 kΩ e tolerância de ±5%. Utilizar esse valor nominal transfere a incerteza da referência para a estimativa. Se o valor real tiver sido medido com um instrumento confiável, configure-o em ohms na constante abaixo.

```cpp
const float REFERENCIA_OHMS = 1000.0;
```

## Compartimentos

As classes consideram a resistência estimada. O limite inferior é incluído e o superior é excluído.

| Compartimento | Faixa |
|---|---|
| 1 | Abaixo de 100 Ω |
| 2 | De 100 Ω até abaixo de 1 kΩ |
| 3 | De 1 kΩ até abaixo de 10 kΩ |
| 4 | De 10 kΩ até abaixo de 33 kΩ |
| 5 | De 33 kΩ até abaixo de 100 kΩ |
| 6 | De 100 kΩ até abaixo de 330 kΩ |
| 7 | De 330 kΩ até abaixo de 1 MΩ |
| 8 | A partir de 1 MΩ |

A existência de uma classe no código representa uma faixa de organização. A capacidade de medir e classificar cada resistor depende da resolução disponível e da calibração.

## Leitura e avisos

O programa calcula médias de 32 amostras e acompanha uma janela de cinco médias. A diferença entre o maior e o menor valor deve atender ao critério de estabilidade antes da classificação.

Exemplo ilustrativo de saída

```text
Estimativa: 4.68 kOhm | Compartimento 3
```

| Mensagem | Significado |
|---|---|
| Estabilizando | As médias ainda variam além do limite configurado. Aguarde e confira os contatos. |
| Resolução baixa | A leitura está perto das extremidades do ADC. O programa apresenta a estimativa e suspende a indicação do compartimento. |
| Perto do limite | O valor está a até 5% de uma divisão entre classes. Confira o valor nominal antes de separar. |
| Sem contato ou resistência acima da faixa | A leitura está próxima do máximo do ADC. Confira as conexões e o componente. |
| Muito baixa ou curto | A leitura está próxima de zero. A montagem exige outra forma de medição nessa região. |
| Calibração pendente | A referência ou a ligação produz uma estimativa de pull-up fora do intervalo de verificação. Confira o valor configurado e os contatos. |

## Funcionamento e limitações

O modelo de divisor de tensão utiliza a leitura ADC de 0 a 1023. Durante a calibração, o programa estima uma resistência interna equivalente.

```text
Rinterno = Rreferencia × (1023 − leitura) / leitura
Rteste = Rinterno × leitura / (1023 − leitura)
```

O pull-up interno tem variação entre dispositivos e comportamento dependente das condições elétricas. Uma calibração em um ponto oferece uma aproximação local. O erro pode variar ao medir componentes de valores distantes da referência.

A média reduz oscilações. A estabilidade de um número na tela, isoladamente, é insuficiente para estabelecer sua exatidão. Os limites de estabilidade e a margem de 5% junto às divisões são critérios de triagem, sem equivalência com uma especificação de precisão.

Na implementação atual, leituras médias abaixo de 20 ou acima de 1003 geram o aviso de resolução baixa. Leituras de cada bloco abaixo ou iguais a 2, ou acima ou iguais a 1020, geram os avisos de extremo. Essa limitação afeta especialmente resistências baixas e muito altas.

A medição estima a resistência elétrica. A identificação da potência nominal e da tolerância depende das marcações ou da documentação do componente. Contatos firmes e terminais limpos ajudam na repetibilidade.

## Estado de validação

A lógica foi verificada em uma simulação C++ com interfaces Arduino substituídas por funções de teste. Foram cobertos calibração, sete fronteiras entre classes, circuito aberto, baixa resolução e instabilidade.

A verificação realizada não incluiu compilação para o microcontrolador AVR. A exatidão das leituras na montagem física permanece em avaliação. Compare componentes conhecidos em diferentes faixas antes de usar as estimativas para organizar um lote.

## Referências

- [Entradas analógicas e pull-up interno — Arduino](https://docs.arduino.cc/learn/microcontrollers/analog-input/)
- [Leitura analógica no Uno R3 — Arduino](https://docs.arduino.cc/tutorials/uno-rev3/AnalogInput/)
