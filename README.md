# Terminal em C

Interpretador de comandos simplificado, desenvolvido em **linguagem C** como parte do Projeto Integrador II do curso de Cibersegurança da PUC-Campinas.

O projeto tem como foco a modularidade, a manipulação de arquivos, a criptografia, a autenticação de usuários e a aplicação prática de conceitos de segurança de software.

## Visão geral

O programa utiliza uma interface de linha de comando (CLI), na qual o usuário digita instruções que são interpretadas e encaminhadas para suas respectivas funções.

O terminal permanece em execução até receber o comando `sair`.

A arquitetura foi organizada em módulos com responsabilidades específicas, permitindo desenvolver, testar e modificar funcionalidades sem concentrar toda a lógica em um único arquivo.

## Funcionalidades

| Comando | Descrição | Situação |
|---|---|---|
| `ajuda` | Lista os comandos disponíveis | Implementado |
| `ajuda <comando>` | Exibe instruções de utilização | Atualização A2 em andamento |
| `sair` | Encerra o terminal | Implementado |
| `ec <texto>` | Exibe um texto na tela | Implementado |
| `criar <arquivo> <texto>` | Cria um arquivo sem sobrescrever arquivos existentes | Implementado |
| `cat <arquivo>` | Exibe o conteúdo de um arquivo | Implementado |
| `cesar cifrar` | Cifra textos ou arquivos | Implementado |
| `cesar decifrar` | Decifra textos ou arquivos | Implementado |
| `chacha20 cifrar` | Cifra textos ou arquivos utilizando ChaCha20 | Implementado |
| `chacha20 decifrar` | Decifra textos ou arquivos utilizando ChaCha20 | Implementado |
| `registrar` | Realiza o cadastro de usuários | Em desenvolvimento |
| `login` | Realiza a autenticação de usuários | Em desenvolvimento |
| `logout` | Encerra a sessão do usuário | Em desenvolvimento |
| `quem-sou` | Identifica o usuário autenticado | Em desenvolvimento |

## Criptografia

### Cifra de César

A cifra de César utiliza um deslocamento de 0 a 25 posições no alfabeto, preservando letras maiúsculas, minúsculas e caracteres não alfabéticos.

Permite trabalhar com textos (`-t`) ou arquivos (`-f`).

Exemplos:

```text
cesar cifrar -t ABC 3
cesar decifrar -t DEF 3
cesar cifrar -f mensagem.txt 3
cesar decifrar -f mensagem.txt.cifrado 3
```

### ChaCha20

ChaCha20 é uma cifra de fluxo simétrica que utiliza uma chave de 256 bits e um nonce de 96 bits.

A implementação desenvolvida utiliza operações de adição modular, XOR e rotação de bits, seguindo a estrutura apresentada na RFC 8439.

Parâmetros:

- Chave: 64 caracteres hexadecimais.
- Nonce: 24 caracteres hexadecimais.
- Contador inicial: 1.
- Limite de texto: 400 bytes.
- Limite de arquivo: 10 MiB.

Sintaxe:

```text
chacha20 cifrar -t <chave_hex> <nonce_hex> <texto>
chacha20 decifrar -t <chave_hex> <nonce_hex> <hexadecimal>
chacha20 cifrar -f <chave_hex> <nonce_hex> <arquivo>
chacha20 decifrar -f <chave_hex> <nonce_hex> <arquivo>
```

O modo texto apresenta o conteúdo cifrado em hexadecimal. O modo arquivo realiza o processamento dos dados em blocos binários.

A implementação também apresenta um aviso sobre a importância de não reutilizar um nonce com a mesma chave em diferentes operações de cifragem.

## Arquitetura

O projeto adota uma estrutura modular, com responsabilidades distribuídas entre seus componentes.

```text
terminal-c-PI2/
├── src/
│   ├── main.c
│   ├── comandos.c
│   ├── comandos.h
│   ├── arquivos.c
│   ├── arquivos.h
│   ├── cesar.c
│   ├── cesar.h
│   ├── chacha20.c
│   ├── chacha20.h
│   ├── validacoes.c
│   └── validacoes.h
├── .gitignore
└── README.md
```

### Responsabilidades dos módulos

| Módulo | Responsabilidade |
|---|---|
| `main.c` | Leitura, interpretação e direcionamento dos comandos |
| `comandos.c` | Comandos de ajuda e exibição de texto |
| `arquivos.c` | Criação, leitura e persistência de dados de usuários |
| `cesar.c` | Implementação da cifra de César |
| `chacha20.c` | Implementação da cifra ChaCha20 |
| `validacoes.c` | Validação de entradas e parâmetros compartilhados |

Os arquivos `.h` definem as interfaces entre os módulos, enquanto os arquivos `.c` contêm suas respectivas implementações.

### Princípios de desenvolvimento

A arquitetura prioriza:

- **Alta coesão:** cada módulo possui responsabilidades bem definidas.
- **Baixo acoplamento:** comunicação por interfaces, reduzindo dependências desnecessárias.
- **Separação de responsabilidades:** o interpretador encaminha as operações aos módulos responsáveis.
- **Simplicidade:** soluções compreensíveis e sem abstrações excessivas.
- **Manutenibilidade:** facilidade de testar, corrigir e expandir funcionalidades.

## Segurança da aplicação

Durante o desenvolvimento da etapa A2, o grupo decidiu adotar práticas de segurança de aplicações, buscando relacionar os conceitos estudados no curso de Cibersegurança à implementação prática de software.

### Validação de entradas — Input Validation

O projeto utiliza verificações de tamanho, formato e conteúdo das entradas fornecidas pelo usuário.

Entre as medidas implementadas estão:

- Validação dos nomes de arquivos.
- Validação dos parâmetros dos comandos.
- Verificação dos limites de deslocamento da cifra de César.
- Validação do tamanho e formato das chaves e nonces de ChaCha20.
- Tratamento de comandos e argumentos inválidos.

### Prevenção de Buffer Overflow

Foram adotadas medidas para reduzir riscos relacionados ao acesso indevido à memória:

- Leitura de entradas com `fgets()`.
- Utilização de buffers com tamanhos definidos.
- Verificação do comprimento das entradas antes de determinadas operações de cópia.
- Rejeição de comandos que excedem a capacidade do buffer do interpretador.

### Segurança na manipulação de arquivos

As operações de arquivos incluem medidas destinadas a reduzir riscos de manipulação indevida:

- Restrições aos nomes de arquivos permitidos.
- Rejeição de caminhos absolutos e tentativas de navegação para diretórios superiores.
- Restrição de acesso direto ao arquivo de credenciais pelos comandos de arquivos e criptografia.
- Proteção contra sobrescrita de arquivos existentes no comando `criar` e nas operações de ChaCha20.
- Tratamento de erros de leitura, gravação e criação de arquivos.

A criação exclusiva de arquivos possui implementação compatível com Windows e Linux.

### Proteção de informações sensíveis

O arquivo `.gitignore` foi configurado para evitar o versionamento acidental de:

- Executáveis e arquivos gerados durante a compilação.
- Arquivos locais de credenciais.
- Arquivos cifrados e decifrados.
- Determinados arquivos de testes.
- Arquivos de configuração e dados sensíveis.

O grupo utiliza dados fictícios e vetores públicos de teste nas demonstrações das cifras.

### Evolução das medidas de segurança

As práticas de segurança estão sendo aplicadas progressivamente ao projeto.

A revisão geral dos módulos, a padronização das validações e os testes de autenticação fazem parte das atividades de desenvolvimento e validação da etapa A2.

## Compilação e execução

### Requisitos

- Compilador GCC com suporte ao padrão C11.
- PowerShell, Bash ou terminal equivalente.
- Git para clonagem do repositório.

### Clonar o repositório

```bash
git clone https://github.com/marcoamllongo/terminal-c-PI2.git
cd terminal-c-PI2
```

### Windows — PowerShell

```powershell
gcc -std=c11 -Wall -Wextra -Wpedantic -Werror (Get-ChildItem src -Filter *.c | Select-Object -ExpandProperty FullName) -o terminal.exe
```

```powershell
.\terminal.exe
```

### Linux

```bash
gcc -std=c11 -Wall -Wextra -Wpedantic -Werror src/*.c -o terminal
```

```bash
./terminal
```

## Testes e validação

O desenvolvimento inclui testes funcionais, testes de integração e testes com entradas inválidas.

A compilação utiliza as opções `-Wall`, `-Wextra`, `-Wpedantic` e `-Werror`, buscando identificar problemas durante o desenvolvimento.

### Verificações realizadas

| Teste | Resultado |
|---|---|
| Compilação dos módulos integrados | Aprovado |
| Interpretação dos comandos | Aprovado |
| Tratamento de entradas excessivamente longas | Aprovado |
| Criação e leitura de arquivos | Aprovado |
| Proteção contra sobrescrita no comando criar | Aprovado |
| Rejeição de caminhos inválidos | Aprovado |
| Restrição de acesso direto ao arquivo de credenciais | Aprovado |
| Cifragem e decifragem com César | Aprovado nos casos testados |
| Cifragem e decifragem com ChaCha20 | Aprovado |
| Vetores de referência da RFC 8439 | Aprovado |
| Compatibilidade das operações testadas com Windows e Linux | Aprovado |
| Verificação das regras relevantes do `.gitignore` | Aprovado |

Os testes de autenticação, gerenciamento de sessões e integração completa das funcionalidades da A2 serão concluídos após a integração dos módulos restantes.

## Desenvolvimento colaborativo

O projeto é desenvolvido por uma equipe de cinco integrantes, com responsabilidades distribuídas entre os diferentes módulos.

| Integrante | Contribuições e responsabilidades |
|---|---|
| Marco Antonio Moura Leite Longo | Arquitetura do terminal, interpretador de comandos, integração dos módulos, documentação, revisão de segurança e adaptação da implementação ChaCha20 |
| Rayan Cabral | Implementação da cifra de César e da estrutura original de ChaCha20, além da responsabilidade pelo relatório |
| Vinícius Teixeira | Implementação dos comandos criar e cat, manipulação de arquivos e persistência dos dados de usuários |
| Gabriel (Bielxtzppha) | Implementação das validações iniciais e desenvolvimento da autenticação, verificação de credenciais e gerenciamento de usuários |
| Vinícius (Spasmo77) | Implementação dos comandos ajuda e ec, atualização das instruções de utilização e testes de integração |

O grupo utiliza **Git e GitHub** para controle de versão.

As funcionalidades são desenvolvidas em branches separadas e submetidas por Pull Requests para revisão antes da integração à branch `main`.

Essa abordagem permite acompanhar as contribuições individuais, revisar alterações, identificar problemas e reduzir conflitos durante o desenvolvimento.

## Estado do desenvolvimento

A etapa A2 encontra-se em fase de integração e validação do Minimum Viable Product (MVP).

### Funcionalidades integradas

- Interpretador de comandos.
- Comandos básicos do terminal.
- Manipulação de arquivos.
- Cifra de César.
- Cifra ChaCha20.
- Funções de persistência de usuários.
- Validações e medidas iniciais de segurança.

### Próximos passos

- Concluir a integração da autenticação e do gerenciamento de sessões.
- Atualizar o comando ajuda com as funcionalidades da A2.
- Realizar testes de integração de todos os módulos.
- Revisar e padronizar as validações e o tratamento de erros.
- Ampliar as medidas de segurança da aplicação.
- Consolidar a documentação e o relatório do projeto.

## Limitações

Este projeto possui finalidade acadêmica e educacional.

A cifra de César não oferece segurança criptográfica adequada para aplicações reais.

A implementação de ChaCha20 não inclui um mecanismo de autenticação de mensagens, como Poly1305. Portanto, não garante a integridade ou autenticidade dos dados cifrados.

A aplicação também não constitui um ambiente isolado de execução ou um sistema de segurança completo.

## Referências

- [RFC 8439 — ChaCha20 and Poly1305 for IETF Protocols](https://www.rfc-editor.org/rfc/rfc8439.html).