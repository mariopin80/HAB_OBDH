# HAB OBDH — 6.0.0-alpha.2

Primeira implementação modular da arquitetura UPPAAL 5.8.1, baseada no firmware HAB_OBDH v4.0 (IFSP Boituva, Prof. Mario Pin). Protótipo de engenharia; **não liberado para voo**.

## Instalação

1. Extraia o ZIP e abra `HAB_OBDH/HAB_OBDH.ino` no Arduino IDE. Todos os 22 arquivos do sketch devem permanecer na mesma pasta `HAB_OBDH`.
2. Selecione a placa AVR efetivamente usada no hardware original (a pinagem é a original; o modelo exato do MCU e a versão das bibliotecas não foram fornecidos). O código de reset e suspensão é específico de AVR clássico com MCUSR/WDT e EEPROM.
3. Instale as mesmas bibliotecas da v4.0: Adafruit BMP085, DallasTemperature, OneWire, LowPower (Rocket Scream), SdFat com API legada `SdFat`/`SdFile` e `SPI_HALF_SPEED`. SoftwareSerial, Wire, SPI e EEPROM são do ambiente Arduino AVR. Não há dependência nova de terceiros.
4. Compile antes de gravar. Registre modelo da placa, core, versões das bibliotecas e uso de Flash/SRAM. Não conecte a referência externa de 3,3 V a uma placa que não foi preparada para ela; mantenha a configuração AREF do hardware original.
5. Para ensaios de uma **nova missão**, inicialize deliberadamente os primeiros 40 bytes da EEPROM para 0xFF usando ferramenta de bancada apropriada, somente com a sonda fora de missão. O firmware não apaga automaticamente dados persistidos. Um reset comum não começa uma missão nova. A EEPROM deve ser reservada para esta aplicação.

## Estrutura

| Arquivo | Responsabilidade |
|---|---|
| HAB_OBDH.ino | Inicialização e loop principal |
| Config.h | Pinagem e constantes de controle |
| Telemetry.h | Estrutura DATA da v4.0, layout packed de 51 bytes |
| MissionControl.h/.cpp | OBDH: oito estados, 17 transições operacionais |
| TaskControl.h/.cpp | TASK_CONTROL: nove estados, execução sequencial |
| EPS.h/.cpp | Conversões ADC A1 (bateria), A0 (painel) |
| GNSS.h/.cpp | SoftwareSerial, parser NMEA local, validação de frames e atualidade |
| COMM.h/.cpp | E32, configuração e transmissão LoRa |
| Sensors.h/.cpp | OneWire, DS18B20 e BMP180 |
| SDCard.h/.cpp | SdFat, inicialização, log e tratamento de falhas |
| Persistence.h/.cpp | Dois registros EEPROM alternados, CRC16 e commit |
| System.h/.cpp | Captura MCUSR, WDT interno, tempo e power-down |

O ambiente físico e observadores de teste dos XMLs não integram o firmware. Os nomes dos estados são os mesmos do modelo. Nenhum RTOS ou alocação dinâmica explícita foi introduzido.

## Compatibilidade e mudanças deliberadas

- Pinagem, baud rate 9600, arrays Lo_P/Hi_P, M0/M1, AREF externa e `teste3.txt` preservados. Ordem, largura e representação dos campos DATA e ordem das colunas do SD preservadas. AVR little-endian. Não foi testado com a estação terrestre. Altitudes negativas são mantidas internamente com sinal e saturadas em zero nos campos unsigned legados (evita wrap). Age passa a representar idade da última posição em ms, incluindo sleep nominal; sem posição, UINT32_MAX. Posição anterior é mantida se a nova for inválida; Sats sinaliza ausência/insuficiência de fix quando a aquisição falha. Não acrescentamos campos ao pacote.
- Critérios: lançamento +50 m e velocidade >1 m/s por 10 s; descida -100 m do máximo e velocidade <=-1 m/s por 15 s; pouso velocidade vertical entre -0,5 e +0,5 m/s por 60 s, após evidência de descida. Amostras válidas consecutivas com lacuna máxima de 15 s; validade nominal 60 s. Sem critério de velocidade horizontal. Não há discretização UPPAAL no código físico. Não há filtro de salto fixo de 1000 m; a plausibilidade e o ruído devem ser caracterizados em bancada.
- GNSS: uma janela de 2 s, validação checksum NMEA, GGA atual e >=4 satélites. UTC independente do fix, a partir de frames GGA/RMC com hora sintaticamente válida. O parser local aceita GGA/RMC de diferentes talkers, sem TinyGPS. Isso não prova que a fonte de UTC seja confiável ou que um receptor não esteja repetindo frames congelados; verificar com o módulo real. A idade é baseada na chegada do frame. O parser aceita no máximo 99 caracteres por sentença.
- Prioridade EPS: ADC <=390 entra em SAFE; >401 durante pelo menos 30 s de evidência amostrada permite recuperação se os demais requisitos forem atendidos. Releitura antes de transmitir. Não transmitir em SAFE com bateria crítica ou contexto corrompido. Essa é a política da baseline, distinta da v4.0 que tentava emitir beacon mesmo com bateria crítica. A amostragem não garante ausência de quedas entre leituras.
- NIGHT apenas após LANDED: 21h–11h UTC, sem beacon; saída via SAFE e RECOVERY com horário diurno válido. Se horário for desconhecido após pouso, TX é inibido. O firmware conserva a aquisição e gravação noturnas do original. O horário GNSS deve ser obtido novamente após suspensão.
- TX PRELAUNCH a cada ciclo em baixa potência; CLIMB baixa a cada 60 s e alta a cada 600 s; DESCENT alta 30 s; LANDED alta 300 s; SAFE baixa 600 s se autorizada. Intervalos mínimos, medidos de tentativa a tentativa; uma TX alta em CLIMB substitui a baixa do ciclo. Mudança de estado reinicia contadores. Sem garantia de atraso máximo ou recepção RF. AUX não conectado: confirmar tempo real de transmissão e os níveis de potência do módulo específico (bytes originais mantidos).
- WDT ativo de 8 s durante trabalho, atualizado somente após funções concluídas; LowPower usa o WDT para despertar. Soma 4/8 s nominais ao millis() após power-down, não um relógio absoluto nem medição calibrada do oscilador WDT. A precisão depende da placa e de ausência de outros despertares. Bootloader pode limpar MCUSR antes de .init3; validar watchdog/brownout no hardware. O refresh após uma chamada não significa que um periférico funcionou corretamente. Drivers bloqueantes podem disparar WDT e provocar resets sucessivos.
- Persistência: dois slots de 20 bytes; CRC-16/CCITT-FALSE, marcador gravado por último, read-back. Fase e referência de lançamento persistidas imediatamente; máximo de altitude em checkpoints de pelo menos 60 s. Registro comprometido com CRC inválido implica SAFE conservador. Interrupção de escrita pode restaurar o último registro completo (mais antigo); perda de máximo entre checkpoints, falhas no marcador e quedas de tensão durante EEPROM ainda exigem ensaios reais. Contexto inválido não é apagado automaticamente. Em primeiro boot com EEPROM vazia e bateria baixa, a recuperação pode estabelecer uma referência inicial e retornar a PRELAUNCH; extensão explícita para evitar bloqueio da inicialização, ainda não verificada no XML.
- SD: reinicialização aceita, falha de init ou escrita não impede outras funções. Não há tentativa automática periódica de reabrir cartão após falha; reset reinicializa. Temperatura desconectada usa -1270 (décimos de °C); barômetro inválido sinalizado internamente e por pressão zero. Falhas não críticas não forçam SAFE. Não há novos comandos RX.

## Validação realizada e limites

A campanha UPPAAL 5.8.1 teve 313/313 queries satisfeitas em 19 cenários segundo a execução confirmada pelo usuário. Isso é evidência do **modelo formal**, não prova do código gerado. Os testes C++ incluídos verificam lógica de missão, sequência com drivers falsos e persistência em EEPROM simulada. Foram executados com g++ C++11, `-Wall -Wextra -Werror`. Consulte `tests/RESULTADOS.txt`.

Ainda não foi realizada compilação Arduino/AVR nem medição de SRAM/Flash, execução em hardware, verificação do parser NMEA com o módulo real, teste do LoRa/SD ou conformidade exaustiva modelo–firmware. Esta versão deverá primeiro compilar com as versões reais das bibliotecas e medir consumo de memória; depois ensaiar os subsistemas individualmente. Nenhuma autorização de voo é inferida dos resultados.

## Otimização alpha.2

A alpha.1 compilou até a etapa de tamanho no Uno, com 34846 bytes Flash (limite 32256) e 1654 bytes de SRAM global. Esta revisão remove as dependências TinyGPS e EBYTE do sketch: NMEA.h interpreta diretamente GGA/RMC com checksum e ponto fixo, COMM escreve os mesmos bytes pela UART e conserva a espera de 1 s sem AUX (referência: https://github.com/KrisKasprzak/EBYTE/blob/master/EBYTE.cpp). A leitura de parâmetros/modelo do E32 feita por init() foi removida pois o firmware não usava o resultado. É necessário verificar a inicialização e a transmissão real em bancada. Os cálculos de velocidade vertical usam comparações inteiras de 32 bits equivalentes às anteriores, e os separadores do SD são caracteres simples. A estrutura DATA, EEPROM, pinagem, estados, política energética e intervalos não foram modificados. A equivalência dos drivers com o hardware e as versões locais das bibliotecas ainda não foi demonstrada; os testes do parser utilizam sentenças sintéticas. Não há medição de Flash/SRAM desta revisão no AVR: compilar novamente no Uno.
