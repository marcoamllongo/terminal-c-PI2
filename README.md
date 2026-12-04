# Terminal em C

Interpretador de comandos simplificado, desenvolvido em **linguagem C** como parte do Projeto Integrador II do curso de Cibersegurança da PUC-Campinas.

O projeto tem como foco a modularidade, a manipulação de arquivos, a criptografia, a autenticação de usuários e a aplicação prática de conceitos de segurança de software.

## Visão geral

O programa utiliza uma interface de linha de comando (CLI), na qual o usuário digita instruções que são interpretadas e encaminhadas para suas respectivas funções.

O terminal permanece em execução até receber o comando `sair`.

A arquitetura foi organizada em módulos com responsabilidades específicas, permitindo desenvolver, testar e modificar funcionalidades sem concentrar toda a lógica em um único arquivo.

## Funcionalidades

| Comando | Descrição |
|---|---|
| `ajuda` | Lista os comandos disponíveis |
| `ajuda <comando>` | Exibe instruções de utilização |
| `sair` | Encerra o terminal |
| `ec <texto>` | Exibe um texto na tela |
| `criar <arquivo> <texto>` | Cria um arquivo sem sobrescrever arquivos existentes |
| `cat <arquivo>` | Exibe o conteúdo de um arquivo |
| `cesar cifrar` | Cifra textos ou arquivos |
| `cesar decifrar` | Decifra textos ou arquivos |
| `chacha20 cifrar` | Cifra textos ou arquivos utilizando ChaCha20 |
| `chacha20 decifrar` | Decifra textos ou arquivos utilizando ChaCha20 |
| `registrar <usuario> <senha>` | Cadastra um novo usuário |
| `login <usuario> <senha>` | Realiza a autenticação do usuário |
| `logout` | Encerra a sessão do usuário |
| `quem-sou` | Identifica o usuário autenticado |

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
- Limite de texto em claro: 400 bytes.
- Limite de arquivo: 10 MiB.

Sintaxe:

```text
chacha20 cifrar -t <chave_hex> <nonce_hex> <texto>
chacha20 decifrar -t <chave_hex> <nonce_hex> <hexadecimal>
chacha20 cifrar -f <chave_hex> <nonce_hex> <arquivo>
chacha20 decifrar -f <chave_hex> <nonce_hex> <arquivo>
```

O modo texto apresenta o conteúdo cifrado em hexadecimal. O modo arquivo realiza o processamento dos dados em blocos binários.

A implementação apresenta um aviso sobre a importância de não reutilizar um nonce com a mesma chave em diferentes operações de cifragem.

## Autenticação e gerenciamento de sessões

O terminal permite cadastrar usuários, verificar credenciais, iniciar e encerrar sessões e identificar o usuário autenticado.

O módulo de autenticação utiliza as funções de persistência do módulo de arquivos, permitindo manter os cadastros disponíveis após o encerramento do terminal.

Exemplos com credenciais fictícias:

```text
registrar demo teste123
login demo teste123
quem-sou
logout
```

A implementação inclui:

- Validação de nomes de usuário e senhas.
- Verificação de usuários duplicados.
- Tratamento de credenciais incorretas.
- Transformação das senhas antes do armazenamento.
- Controle de sessões.
- Rejeição de argumentos inválidos.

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
│   ├── autenticacao.c
│   ├── autenticacao.h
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
| `arquivos.c` | Manipulação de arquivos e persistência dos dados de usuários |
| `cesar.c` | Implementação da cifra de César |
| `chacha20.c` | Implementação da cifra ChaCha20 |
| `autenticacao.c` | Cadastro, autenticação e gerenciamento de sessões |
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
- Validação das credenciais de usuários.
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
- Restrição de acesso direto ao arquivo de credenciais.
- Proteção contra sobrescrita de arquivos existentes no comando `criar` e nas operações de ChaCha20.
- Tratamento de erros de leitura, gravação e criação de arquivos.

A criação exclusiva de arquivos possui implementação compatível com Windows e Linux.

### Autenticação e proteção de credenciais

O módulo de autenticação verifica as informações fornecidas pelo usuário e realiza a transformação das senhas antes de armazená-las.

Também são adotadas medidas de controle de sessões, validação de credenciais e prevenção de cadastros duplicados.

### Proteção de informações sensíveis

O arquivo `.gitignore` foi configurado para evitar o versionamento acidental de:

- Executáveis e arquivos gerados durante a compilação.
- Arquivos locais de credenciais.
- Arquivos cifrados e decifrados.
- Determinados arquivos de testes.
- Arquivos de configuração e dados sensíveis.

Os testes utilizam dados fictícios e vetores públicos.

### Evolução das medidas de segurança

As práticas de segurança estão sendo aplicadas progressivamente ao projeto.

O grupo busca ampliar e padronizar as validações, o tratamento de erros e as medidas de proteção entre os diferentes módulos.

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

Foram realizadas verificações de compilação, funcionamento dos comandos, manipulação de arquivos, criptografia, autenticação e gerenciamento de sessões.

### Verificações realizadas

| Teste | Resultado |
|---|---|
| Compilação dos módulos integrados em Linux | Aprovado |
| Interpretação dos comandos | Aprovado nos casos testados |
| Tratamento de entradas excessivamente longas | Aprovado |
| Criação e leitura de arquivos | Aprovado |
| Proteção contra sobrescrita no comando criar | Aprovado |
| Rejeição de caminhos inválidos | Aprovado |
| Restrição de acesso direto ao arquivo de credenciais | Aprovado nos casos testados |
| Cifragem e decifragem com César | Aprovado nos casos testados |
| Cifragem e decifragem com ChaCha20 | Aprovado |
| Vetores de referência da RFC 8439 | Aprovado |
| Operações de arquivos em Windows e Linux | Aprovado nos casos testados |
| Cadastro e autenticação de usuários | Aprovado em testes locais |
| Gerenciamento de sessões | Aprovado em testes locais |
| Comandos de ajuda da A2 | Aprovado em testes locais |
| Verificação das regras relevantes do `.gitignore` | Aprovado |
| Validação final de todos os módulos em Windows | Pendente |

A revisão geral das validações e os testes adicionais fazem parte da evolução do projeto.

## Desenvolvimento colaborativo

O projeto é desenvolvido por uma equipe de cinco integrantes, com responsabilidades distribuídas entre os diferentes módulos.

| Integrante | Contribuições |
|---|---|
| Marco Antonio Moura Leite Longo | Desenvolvimento do interpretador, integração dos módulos, documentação e adaptação da cifra ChaCha20 |
| Rayan Cabral | Implementação da cifra de César e da estrutura original de ChaCha20 |
| Vinícius Teixeira | Manipulação de arquivos, comandos criar e cat e persistência de usuários |
| Gabriel da Silva Pinheiro | Validações de entrada, cadastro, autenticação e gerenciamento de sessões |
| Vinícius Silva Dias | Comandos de ajuda e exibição de texto, atualização das instruções de utilização e apoio aos testes de integração |

O grupo utiliza **Git e GitHub** para controle de versão.

As funcionalidades são desenvolvidas em branches separadas e submetidas por Pull Requests para revisão antes da integração à branch `main`.

Essa abordagem permite acompanhar as contribuições individuais, revisar alterações, identificar problemas e reduzir conflitos durante o desenvolvimento.

## Estado do desenvolvimento

A etapa A2 contempla a implementação e integração das funcionalidades previstas para o Minimum Viable Product (MVP).

### Funcionalidades integradas

- Interpretador de comandos.
- Comandos gerais do terminal.
- Manipulação de arquivos.
- Cifra de César.
- Cifra ChaCha20.
- Cadastro e autenticação de usuários.
- Gerenciamento de sessões.
- Persistência dos dados de usuários.
- Validações e medidas iniciais de segurança.

### Próximos passos

- Ampliar os testes de integração.
- Realizar uma revisão geral dos módulos.
- Padronizar as validações e o tratamento de erros.
- Identificar e corrigir possíveis vulnerabilidades.
- Refinar a organização, qualidade e segurança do código.

## Limitações

Este projeto possui finalidade acadêmica e educacional.

A cifra de César não oferece segurança criptográfica adequada para aplicações reais.

A implementação de ChaCha20 não inclui um mecanismo de autenticação de mensagens, como Poly1305, e não garante a integridade ou autenticidade dos dados cifrados.

A proteção de senhas utiliza um mecanismo simplificado, que não substitui algoritmos específicos para armazenamento seguro de credenciais.

O controle de sessão e as validações implementadas não constituem, por si só, um sistema de autorização ou isolamento completo.

## Referências

- [RFC 8439 — ChaCha20 and Poly1305 for IETF Protocols](https://www.rfc-editor.org/rfc/rfc8439.html).