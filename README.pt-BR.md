# HAB OBDH — SAIRUS | baseline de pesquisa v5.0

[English](README.md)

Firmware modular experimental e acervo de modelos formais do OBDH para balões de grande altitude do IFSP Boituva. **v5.0** é a identificação pretendida do pacote de pesquisa; o firmware preserva o identificador original **6.0.0-alpha.2** e a baseline formal é **UPPAAL 5.8.1**, composta por 19 cenários. **Não qualificado para voo.** Releases anteriores permanecem históricos.

Leia o [relatório de engenharia](docs/ENGINEERING_REPORT.pt-BR.md) para a sequência de desenvolvimento, arquitetura, discretização, falhas, correções, rastreabilidade, resultados e limitações. As [notas originais de implementação](docs/IMPLEMENTATION_ORIGINAL.pt-BR.md) descrevem pinagem, bibliotecas, configuração e dependências. O README original antecede a última compilação Arduino; veja o relatório atualizado.

O firmware está em `HAB_OBDH/`; abra `HAB_OBDH/HAB_OBDH.ino` no Arduino IDE. A referência AREF externa de 3,3 V requer placa preparada. Os XMLs históricos estão em `formal/history/` e as campanhas completas em `formal/campaigns/`. Para repetir a auditoria final no Windows, entre em `formal/campaigns/HAB_OBDH_5.8.1_auditoria/HAB_OBDH_5.8.1_auditoria/` e execute `Executar_Verificacao_5.8.1.bat` com `verifyta.exe`. Os arquivos originais estão em `archive/`, as evidências em `evidence/` e os testes de host em `tests/` (`bash tests/run_tests.sh` com g++).

**Resultados:** 308/313 na 5.8 (CSV original), 313/313 na 5.8.1 (captura da execução; CSV final não recuperado), 14 grupos de testes de host reexecutados e aprovados, 30.252 B Flash e 1.312 B SRAM global segundo a compilação Uno registrada. Os 19 hashes XML e a contagem de 313 queries foram conferidos. A verificação UPPAAL e compilação AVR não foram repetidas nesta consolidação. Conformidade modelo–firmware, integração em hardware e validação em voo ainda pendentes.
