# HAB OBDH v5.0 — Relatório de desenvolvimento e verificação

**Data de consolidação:** 2026-12-04. **Status:** baseline experimental de pesquisa, não qualificada para voo. **Identificação:** release pública pretendida v5.0; modelo formal interno 5.8.1; implementação original 6.0.0-alpha.2, preservada sem alterações. O número de release não substitui o identificador dos artefatos usados nos ensaios.

## 1. Objetivo e ponto de partida

O OBDH do balão de grande altitude SAIRUS adquire dados GNSS, temperaturas, pressão e alimentação, registra dados em SD e transmite telemetria binária via E32. O [release v4.0](https://github.com/mariopin80/HAB_OBDH/releases/tag/v4.0) é a referência legada, experimental pós-voo, com seis modos STARTUP, CLIMB, DESCENT, LAND, NIGHT e SAFE. A análise buscou separar a política de missão das rotinas de execução, verificar o comportamento temporal e implementar a arquitetura em AVR com recursos limitados. Este relatório reconstrói o processo retrospectivamente a partir dos arquivos e registros disponíveis; não é um protocolo experimental prospectivo.

### Problemas e decisões

- SAFE retornava à inicialização, podendo perder a fase operacional; NIGHT retornava a LAND independentemente da fase anterior. A arquitetura passou a manter a última fase confirmada e a recuperar explicitamente o contexto.
- O estado NIGHT foi mantido por decisão operacional humana: suspender beacons após o pouso no período em que a equipe não realiza buscas, sem confundir noite com condição de voo.
- A validade/atualidade GNSS, o tempo transcorrido durante suspensão do AVR, os erros de SD e a histerese energética exigiram tratamento explícito. Foram definidos critérios novos de lançamento, descida e pouso; não se trata de simples tradução do código anterior.

## 2. Evolução dos modelos

| Etapa interna | Artefato / transformação | Resultado ou justificativa |
|---|---|---|
| v4 | `HAB_OBDH_v4_UPPAAL.xml` | Modelo inicial da lógica legada; 1 template, 17 localidades, 31 transições, 12 queries. |
| Propostas | `Arquitetura_Proposta`, `Template_Unico` | Exploração de topologias; alternativas descartadas mantidas para auditoria. |
| 5.1 | `HAB_OBDH_5.1.xml` | 1 template, 8 localidades, 17 transições. Máquina principal definida pelo engenheiro. |
| 5.2 | `HAB_OBDH_5.2.xml` | 9 templates, 41 localidades, 60 transições; proposta de subsistemas excessivamente detalhada. |
| 5.3–5.4 | `HAB_OBDH_5.3.xml`, `5.4.xml` | 7 templates, 19 localidades, 30 transições. Simplificação baseada em eventos observáveis e sincronização de interfaces. |
| 5.5 inicial | `HAB_OBDH_5.5.xml` | 7 templates, 19 localidades, 81 transições no total; excesso de autotransições e baixa legibilidade. |
| 5.5 revisada | `HAB_OBDH_5.5_revisada.xml` | 8 templates, 28 localidades, 51 transições; TASK_CONTROL separado da FSM principal, ambas no mesmo MCU. |
| 5.6 / 5.6.1 | XMLs homônimos | 8 templates, 28 localidades, 52 transições; clocks, correções de sintaxe e sincronização. A exploração teve custo excessivo: captura registra 16.563.893 estados na lista past-waiting e 5.598 MB de RAM. |
| 5.6.2 | 6 cenários | Abstrações discretas, perfis controlados, 100 queries relatadas satisfeitas. |
| 5.7 | 10 cenários | Reset por fase, corrupção de contexto, oscilação energética, falha EPS/GNSS; 164 queries relatadas satisfeitas. Automação de regressão BAT/PowerShell. |
| 5.8 | 19 cenários | 264 verificações de regressão e 49 novas; 308/313 satisfeitas, 5 falhas no cenário REG_562_RESET_TEST. CSV original preservado. |
| 5.8.1 | 19 cenários | Correção de reinicialização do SD; nenhuma query alterada. Captura da execução: 313/313 satisfeitas, 0 falhas, 0 inconclusivas, código 0. |

Contagens estruturais derivadas diretamente dos XMLs arquivados (localidades e transições, não estados globais alcançáveis). A versão final consiste em um conjunto de cenários, não em um XML único universal.

## 3. Arquitetura de missão

```mermaid
stateDiagram-v2
  [*] --> INITIALIZATION
  INITIALIZATION --> PRELAUNCH
  PRELAUNCH --> CLIMB
  CLIMB --> DESCENT
  DESCENT --> LANDED
  LANDED --> NIGHT
  INITIALIZATION --> SAFE
  PRELAUNCH --> SAFE
  CLIMB --> SAFE
  DESCENT --> SAFE
  LANDED --> SAFE
  NIGHT --> SAFE
  RECOVERY --> SAFE
  SAFE --> RECOVERY
  RECOVERY --> PRELAUNCH
  RECOVERY --> CLIMB
  RECOVERY --> DESCENT
  RECOVERY --> LANDED
```

O diagrama representa as 17 transições operacionais; a seta inicial não é transição operacional adicional. Os cenários de reset acrescentam mecanismos de teste próprios. A lógica de operação e a execução de tarefas não são duas máquinas independentes de missão. O controlador sequencial executa INIT_SD, READ_EPS, READ_GNSS, READ_TEMP, READ_BARO, STORE_DATA, EVALUATE, TRANSMIT e SLEEP, com desvios segundo o modo. Templates de apoio: EPS, GNSS, COMM, SENSORS, SDCARD, ENVIRONMENT (ambiente de verificação, não módulo de voo). A arquitetura preserva uma única autoridade de modo operacional. As sincronizações e guards concretos estão nos XMLs.

## 4. Abstrações e verificação

Os clocks representam tempo de missão e execução abstraída. Foram utilizados valores discretos para ADC, satélites, altitude (20 m), velocidade vertical armazenada (10 m/s) e temperatura (2 °C); os critérios de fase empregam deltas de altitude anteriores à quantização da velocidade. A velocidade horizontal foi retirada do modelo. Os perfis ambientais controlam a sequência de falhas e mudanças de fase; logo, as propriedades valem no contexto do cenário e da abstração, não em todo ambiente possível. Não se demonstrou uma relação formal de refinamento entre a discretização e a dinâmica real. Os tempos de tarefa são nominais, não WCET.

As queries cobrem alcançabilidade (E<>), invariantes (A[]), ausência de deadlock e progresso (leads-to), com testemunhas de ocorrência dos eventos quando aplicável. A auditoria acrescenta flags de transmissão efetiva, verificação de coerência entre modo e localidade, subida longa, descida em SAFE e pouso durante SAFE. A cobertura por requisito e limites constam de `Auditoria_5.8_original.md`. A auditoria não prova ausência geral de vacuidade.

### Falha de regressão e correção

O CSV 5.8 registra falhas em REG_562_RESET_TEST-04, -06, -07, -08 e -10. O XML 5.8.1 adiciona em SDCARD.AVAILABLE uma autotransição `sd_init?` com `sd_available = true, sd_write_ok = false`. Isso permite reinicializar o SD já disponível. Os 18 demais XMLs e todas as queries permaneceram idênticos. O manifesto original registra hashes anteriores e atuais. Na consolidação, os 19 hashes do conjunto final foram conferidos diretamente e os 313 elementos query contados. O resultado final provém de uma captura da execução feita pelo engenheiro; o CSV detalhado 5.8.1 não está disponível. Não substituir os dados faltantes por resultados fabricados nem alterar a matriz original que ainda indica 'Pendente'.

## 5. Implementação embarcada

A versão original 6.0.0-alpha.2 é mantida em `HAB_OBDH/` e seu ZIP original em `archive/`. A alpha.1 também está arquivada. O sketch é fino; os módulos locais representam MissionControl, TaskControl, EPS, GNSS, COMM, Sensors, SDCard, Persistence e System, com Config, Telemetry e NMEA. Não foi introduzido RTOS. Foram preservados pinagem, protocolo binário DATA de 51 bytes e ordem do log SD como intenção de compatibilidade; a estação terrestre ainda não foi ensaiada. Persistência usa duas posições EEPROM de 20 bytes, CRC16 e commit. O tempo inclui suspensão nominal, e não é medição calibrada.

| Parâmetro | Configuração alpha.2 |
|---|---|
| Bateria | SAFE ADC <=390; recuperação >401 por 30 s de evidência amostrada |
| GNSS | Janela 2 s; mínimo 4 satélites; idade 60 s; lacuna máxima 15 s |
| Lançamento | +50 m e velocidade vertical >1 m/s por 10 s |
| Descida | -100 m do máximo e velocidade <=-1 m/s por 15 s |
| Pouso | velocidade vertical entre -0,5 e +0,5 m/s por 60 s, após descida |
| Noite | 21–11 UTC, após pouso |
| Beacon | CLIMB 60/600 s; DESCENT 30 s; LANDED 300 s; SAFE 600 s (condicionado à energia/estado) |

Na alpha.1, a compilação Uno excedeu Flash. A alpha.2 removeu TinyGPS e EBYTE, introduziu parser NMEA de ponto fixo com checksum GGA/RMC e comandos E32 diretos, simplificou cálculos de 64 para 32 bits e separadores do SD. O comportamento dos drivers substituídos ainda necessita comparação com hardware real.

| Métrica | alpha.1 | alpha.2 | Redução |
|---|---:|---:|---:|
| Flash (limite 32.256 B) | 34.846 B | 30.252 B | 13,18% |
| SRAM global (limite 2.048 B) | 1.654 B | 1.312 B | 20,68% |

Capturas de compilação arquivadas em `evidence/`. A SRAM global não mede o pico de pilha nem a margem dinâmica real. As versões de core e bibliotecas e flags da compilação original não foram registradas completamente. Os testes de host C++11 com mocks foram reexecutados na consolidação: 14 grupos PASS (`evidence/host_tests_reproduced.txt`). Não são ensaios AVR ou HIL.

## 6. Rastreabilidade inicial e próximos ensaios

| Propriedade | Modelo / campanha | Implementação candidata | Evidência pendente |
|---|---|---|---|
| Progressão nominal e fase persistida | NOMINAL, RESET_* | MissionControl, Persistence | Injeção GNSS, reset real |
| Proteção energética e histerese | ENERGY, ENERGY_OSCILLATION | EPS, MissionControl, TaskControl | Tensão sob carga e atraso de detecção |
| GNSS inválido | GNSS_FAILURE, EPS_GNSS | GNSS, NMEA, MissionControl | Receptor real, dados congelados e ruído |
| Noite após pouso | NIGHT_RESUME, RESET_NIGHT | MissionControl, COMM | Dois ciclos dia/noite, UTC inválida |
| SD indisponível ou reset | SD_FAILURE, RESET_TEST | SDCard, TaskControl | Remoção/reinserção, falha de escrita e corrupção |
| Telemetria e cadência | AUDIT_LONG_CLIMB, AUDIT_SAFE_DESCENT | COMM, Telemetry, TaskControl | Captura de bytes e tempos RF |
| Contexto corrompido | CONTEXT_CORRUPT | Persistence, MissionControl | Brownout, resets repetidos, vida útil EEPROM |

Esta tabela é um plano de rastreabilidade preliminar, não uma matriz de requisitos aprovada. Para conformidade, derivar sequências de estímulos dos cenários, emular EPS/GNSS/SD, registrar transições observáveis e comparar ordem e tempos com o modelo, explicitando tolerâncias. Testar requisitos de latência máxima, integração RF, watchdog e consumo. A campanha atual não cobre todas as combinações físicas nem prova a equivalência modelo–código.

## 7. Registro de colaboração humano–IA

A IA auxiliou na geração, revisão e refatoração de XMLs, código e testes. O engenheiro estabeleceu a topologia operacional, manteve NIGHT, questionou estados não observáveis e excesso de transições, sugeriu discretização e executou UPPAAL e compilação no Uno. As ferramentas independentes revelaram falhas de modelo e tamanho de código. As versões intermediárias foram preservadas para estudar decisões e retrabalho. Não há baseline de esforço convencional, horas medidas ou protocolo prospectivo; não se reivindica redução de custo/tempo causada pela IA. Não se publica a conversa privada; para pesquisa, preservar separadamente prompts e registros autorizados, versões do modelo de IA e configurações, com revisão de privacidade.

## 8. Reprodução e limites

1. Instalar UPPAAL e verificar a licença aplicável; extrair/abrir `formal/campaigns/HAB_OBDH_5.8.1_auditoria/HAB_OBDH_5.8.1_auditoria/`. Executar `Executar_Verificacao_5.8.1.bat` no Windows, indicar `verifyta.exe` quando solicitado. Guardar o CSV e logs efetivos da nova execução, versão da ferramenta e configuração de máquina.
2. Conferir `Manifesto_SHA256.csv` do conjunto formal e `SHA256SUMS.txt` do pacote; não editar os XMLs históricos.
3. No Linux/WSL com g++, executar `bash tests/run_tests.sh`. O runner compila logicamente os módulos com mocks, não o sketch AVR completo.
4. Abrir `HAB_OBDH/HAB_OBDH.ino` no Arduino IDE, selecionar Uno como na compilação de referência, instalar as dependências listadas no README original e registrar versões. A referência AREF externa de 3,3 V exige hardware preparado. Não gravar EEPROM nem realizar testes em voo sem preparação apropriada.
5. Realizar ensaios de conformidade e integração em bancada; manter registro de falhas, logs e versões. A compilação e o model checking não são qualificação para voo.

Referências de ferramenta: [UPPAAL documentation](https://docs.uppaal.org/); [releases do HAB](https://github.com/mariopin80/HAB_OBDH/releases). Os artefatos são uma baseline experimental retrospectiva; a documentação não constitui artigo revisado por pares.
