# v5.0 — Model-based OBDH research baseline

Experimental pre-release, not flight-qualified. Archives the transition from v4.0 to a modular embedded implementation based on UPPAAL timed automata. Public version v5.0; preserved internal IDs: formal 5.8.1 and firmware 6.0.0-alpha.2.

- Mission FSM with eight operational modes; separate sequential task controller.
- 19 formal scenario models and 313 queries; 5.8 regression failure (308/313) and corrected 5.8.1 run (313/313 as shown in the execution screenshot).
- Complete historical models, scripts, matrices, hashes, original packages and engineering report.
- Modular AVR firmware; host tests rerun (14 PASS groups); Arduino Uno compilation reported 30,252 B Flash, 1,312 B global SRAM.
- Detailed final UPPAAL CSV unavailable; hardware conformance and flight qualification pending.

### Português

Pré-release experimental, não qualificado para voo. Baseline de pesquisa com firmware modular, modelos UPPAAL históricos e finais, automação de verificação, matrizes, hashes, evidências e relatório de desenvolvimento. Preserva os identificadores internos 5.8.1 (modelos) e 6.0.0-alpha.2 (firmware). Resultado final 313/313 registrado por captura; CSV final não recuperado. Ensaios de conformidade e integração pendentes.
