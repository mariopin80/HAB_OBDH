# Publicação do pacote completo no GitHub

O pacote está preparado para o repositório `mariopin80/HAB_OBDH`, branch `release/v5.0`. A branch inicial contém parte do acervo; o script de publicação adiciona todos os artefatos originais e o firmware completo, confirma os hashes, faz commit/push e só então cria o pré-release v5.0. A main e as tags anteriores não são alteradas.

1. Extraia o ZIP em uma pasta local.
2. Tenha Git e GitHub CLI instalados. Autentique o GitHub CLI com `gh auth login` se necessário. Configure identidade Git (`git config --global user.name` e `user.email`) se ainda não houver.
3. Execute `PUBLICAR_V5.0.bat` no Windows. Ele usa as credenciais locais autorizadas, verifica o manifesto SHA-256, preserva o histórico anterior e cria o release somente após o push. A configuração Git de autenticação do GitHub CLI é realizada por `gh auth setup-git`.
4. Confira a URL retornada e o status de pré-release. Os arquivos ZIP e TAR de código-fonte do GitHub incluirão o pacote completo.

Alternativa manual: faça checkout de `release/v5.0`, copie o conteúdo extraído, preserve os changelogs existentes, faça commit/push, e crie um release v5.0 selecionando o commit completo. Marque como pre-release e use `RELEASE_NOTES_v5.0.md`. Não publique o release apontando para a branch incompleta.

O script foi preparado, mas não executado contra o GitHub neste ambiente: não há GitHub CLI autenticado aqui. O pacote é experimental, não qualificado para voo.
