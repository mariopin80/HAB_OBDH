# Auditoria de cobertura — HAB OBDH 5.8

## Baselines
- v4.0: firmware original, cabeçalho informa não testado em hardware.
- v5.6.2: 100 resultados satisfeitos relatados pelo usuário em seis cenários.
- v5.7: 164 resultados satisfeitos relatados pelo usuário em dez cenários.
- v5.8: regressão de 264 queries e 49 novas queries. Resultados pendentes.

## Matriz de cobertura por requisito

| ID | Requisito / propriedade | Evidência anterior | Complemento 5.8 | Limite |
|---|---|---|---|---|
| R01 | Progressão nominal de fase | REG_562_NOMINAL 01–06 | AUDIT_LONG_CLIMB 05–08, 14–17 | Perfil físico controlado |
| R02 | Ausência de deadlock | Todos os 16 cenários | 01 nos três cenários AUDIT | Não garante progresso por si só |
| R03 | Histerese ADC e recuperação | REG_562_ENERGY; REG_57_ENERGY_OSCILLATION | AUDIT_SAFE_DESCENT 09–11 | ADC amostrado; não prova comportamento elétrico |
| R04 | Validade GNSS e satélites | REG_562_GNSS_FAILURE; REG_57_EPS_GNSS | Sem alteração | Perda de frames, ruído e congelamento não cobertos exaustivamente |
| R05 | Suspensão noturna após pouso | REG_562_NIGHT_RESUME; REG_57_RESET_NIGHT | 03,08 nos três AUDIT; AUDIT_LONG_CLIMB 17 | Um ciclo noturno; horizonte satura em END_TIME |
| R06 | Falha SD não impede missão | REG_562_SD_FAILURE | Sem alteração | Escrita instantânea abstrata; sem corrupção de arquivos |
| R07 | Recuperação após reset | REG_57_RESET_* | Sem alteração | Um reset em ponto controlado por cenário; não é modelo de WDT físico |
| R08 | Contexto inválido não aceito | REG_57_CONTEXT_CORRUPT | Sem alteração | SAFE permanente é política provisória; CRC e atomicidade ainda abstraídos |
| R09 | Potência e intervalo mínimo de transmissão | Domínio 20/30 dBm nos modelos anteriores | 02 em três AUDIT; AUDIT_LONG_CLIMB 09–13; AUDIT_SAFE_DESCENT 11 | Não garante atraso máximo nem recepção RF |
| R10 | Fase física muda durante SAFE | Recuperações anteriores em cenários controlados | AUDIT_SAFE_DESCENT 12–16; AUDIT_SAFE_LANDING 11–16 | Perfis específicos |
| R11 | Coerência estado/mirror | Algumas queries 5.7 só verificam INITIALIZATION | 04 nos três AUDIT | Verifica todas as oito localidades |
| R12 | Discretização de altitude, velocidade, temperatura | Queries de grade em modelos anteriores | Regressão | Não substitui teste dos algoritmos com dados reais |

## Revisão de vacuidade e interpretação
As propriedades A[] com implicação precisam de estados testemunha que satisfaçam o antecedente. Os cenários de reset já têm queries de alcançabilidade do reset e da recuperação; os testes de corrupção têm testemunha explícita da corrupção. As novas queries de transmissão usam flags latched atualizadas na transação efetiva; isso evita confundir domínio de potência com ocorrência de uma transmissão. A query de progresso usa leads-to (-->), distinta de E<>. Nem todos os antecedentes das 264 queries foram isoladamente verificados; a auditoria reduz lacunas identificadas, sem constituir prova geral de não vacuidade.

## Pendências para implementação e validação
- Confirmar os tempos de aquisição/LoRa/SD por medição; os valores 0/1/2 s do modelo são abstrações, não WCET. Definir tolerância máxima de atraso e requisitos temporais de resposta a energia crítica.
- A passagem do tempo no modelo satura em END_TIME; não demonstra vários ciclos consecutivos de dia/noite.
- A primeira altitude válida em PRELAUNCH é usada como referência; aquisição inicial tardia após lançamento pode comprometer a identificação. Cenários com perda longa de GNSS e perfil de voo variável merecem validação dedicada.
- A política de SAFE com contexto corrompido impede transmissão no modelo 5.7; avaliar risco de perder a sonda e alternativas de beacon mínimo antes de congelar requisitos de recuperação.
- A política atual de beacon SAFE exige ADC >390 e ausência de falha crítica, além de horário válido após pouso. É uma mudança deliberada em relação à versão original, que transmitia após 150 ciclos mesmo abaixo do limiar. Confirmar reserva de energia e queda de tensão sob carga de RF.
- A resolução de altitude de 20 m e a velocidade discretizada não reproduzem toda a dinâmica nem o ruído do GNSS. Os critérios de voo usam deltas antes de quantizar a velocidade armazenada; ainda precisam de testes com dados reais.
- Watchdog interno, brownout, EEPROM (CRC, escrita interrompida, vida útil) e perdas de dados seriais durante sleep requerem implementação e testes específicos. Reset em INITIALIZATION e resets repetidos não foram cobertos exaustivamente.
- Firmware 6.0 deverá preservar interfaces físicas, pacote de telemetria e funções de aquisição quando possível. Rastrear explicitamente cada mudança intencional da v4.0.

## Critério de fechamento
Executar regressão e auditoria; confrontar resultados esperados e observados; resolver contraexemplos e registrar limitações aceitas. Só então congelar o conjunto de modelos como baseline para implementação. Os resultados dos cenários não equivalem à certificação do firmware nem a uma verificação de todas as combinações físicas possíveis.
