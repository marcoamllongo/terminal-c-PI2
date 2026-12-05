# Terminal em C

Interpretador de comandos simplificado, desenvolvido em **linguagem C** como parte do Projeto Integrador II do curso de Cibersegurança da PUC-Campinas.

O projeto tem como foco a modularidade, a manipulação de arquivos, a criptografia, a autenticação de usuários e a aplicação prática de conceitos de segurança de software.

## Visão geral

O programa utiliza uma interface de linha de comando (CLI), na qual o usuário digita instruções que são interpretadas e encaminhadas para suas respectivas funções.

O terminal permanece em execução até receber o comando `sair` ou atingir o fim da entrada.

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
| `registrar <usuario>` | Cadastra um novo usuário |
| `login <usuario>` | Realiza a autenticação do usuário |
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
- Limite de texto cifrado: 800 caracteres hexadecimais.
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

Exemplo de utilização com credenciais fictícias:

```text
terminal> registrar demo
Senha: ********
Confirme a senha: ********

terminal> login demo
Senha: ********

terminal> quem-sou
demo

terminal> logout
```

O nome de usuário deve conter de 3 a 30 caracteres, incluindo letras, números ou sublinhado.

A senha deve conter de 4 a 64 caracteres ASCII visíveis, sem espaços ou ponto e vírgula. Durante o cadastro, a senha não pode ser igual ao nome do usuário.

A implementação inclui:

- Validação de nomes de usuário e senhas.
- Verificação de usuários duplicados.
- Tratamento de credenciais incorretas.
- Transformação das senhas antes do armazenamento.
- Confirmação da senha durante o cadastro.
- Ocultação da senha durante a digitação interativa.
- Limpeza dos buffers de credenciais após o uso.
- Controle de sessões.
- Impedimento de múltiplas sessões na mesma execução.
- Bloqueio temporário de 30 segundos após três tentativas de login com credenciais incorretas.
- Rejeição de argumentos inválidos.

O bloqueio temporário é aplicado localmente durante a execução do programa.

A exigência de uma sessão autenticada para utilizar determinados comandos será implementada na próxima etapa de desenvolvimento.

## Arquitetura

O projeto adota uma arquitetura modular, com responsabilidades distribuídas entre seus componentes.

A organização busca facilitar a manutenção, a integração, a realização de testes e a expansão das funcionalidades.

### Command Registry e Dispatcher

O interpretador utiliza um **Command Registry**, uma estrutura que associa os nomes dos comandos às suas respectivas funções por meio de ponteiros de função.

O dispatcher consulta essa estrutura, identifica o comando solicitado e direciona sua execução ao módulo responsável.

Essa abordagem reduz a necessidade de estruturas condicionais repetitivas e facilita a inclusão de novos comandos.

O comando `sair` é tratado separadamente, pois controla o encerramento do laço principal do programa.

Fluxo simplificado da aplicação:

```mermaid
flowchart TD
    A[Entrada do usuario] --> B[Validacao da entrada]
    B --> C[Interpretacao do comando]
    C --> D[Command Registry e Dispatcher]
    D --> E[Comandos gerais]
    D --> F[Manipulacao de arquivos]
    D --> G[Criptografia]
    D --> H[Autenticacao e sessoes]
    H --> F
```

### Estrutura do projeto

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
| `main.c` | Interface do terminal, interpretação e despacho de comandos |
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
- **Baixo acoplamento:** comunicação entre módulos por interfaces, reduzindo dependências desnecessárias.
- **Separação de responsabilidades:** o interpretador encaminha as operações aos módulos responsáveis.
- **DRY (Don't Repeat Yourself):** redução progressiva da duplicação de código e reutilização de funções.
- **Simplicidade:** soluções compreensíveis e sem abstrações excessivas.
- **Extensibilidade:** facilidade de incorporar novas funcionalidades.
- **Manutenibilidade:** facilidade de testar, corrigir e modificar o código.
- **Programação defensiva:** tratamento de entradas inválidas e situações inesperadas.

### Centralização das validações

O módulo `validacoes.c` concentra funções reutilizáveis destinadas à verificação de entradas e parâmetros.

Entre as funções disponibilizadas estão:

- Validação de nomes de arquivos.
- Validação dos deslocamentos da cifra de César.
- Validação de nomes de usuários.
- Validação do formato dos hashes armazenados.
- Verificação dos limites de nomes de arquivos utilizados nas cifras.
- Leitura limitada das entradas do interpretador.

A centralização busca evitar a duplicação de regras e inconsistências entre os módulos.

A migração das validações internas dos demais módulos será realizada progressivamente.

## Segurança da aplicação

A segurança da aplicação é tratada como um requisito transversal da arquitetura, orientando as decisões de implementação, organização dos módulos e tratamento das informações processadas pelo terminal.

Buscando reduzir a superfície de ataque e aumentar a confiabilidade do software, foram adotadas práticas de programação defensiva, validação de entradas, segurança de memória, proteção de credenciais e manipulação segura de arquivos.

A centralização das validações e a separação de responsabilidades contribuem para a consistência das medidas de segurança entre os módulos, reduzindo a duplicação de código e facilitando a identificação, correção e prevenção de vulnerabilidades.

A abordagem prioriza a prevenção de comportamentos inesperados, a integridade dos dados e o tratamento adequado de situações de erro, considerando as limitações e o escopo atual da aplicação.

### Validação de entradas — Input Validation

O projeto utiliza verificações de tamanho, formato e conteúdo das entradas fornecidas pelo usuário.

Entre as medidas implementadas estão:

- Validação dos nomes de arquivos.
- Validação dos parâmetros dos comandos.
- Verificação dos limites de deslocamento da cifra de César.
- Validação do tamanho e formato das chaves e nonces de ChaCha20.
- Validação das credenciais de usuários.
- Tratamento de comandos e argumentos inválidos.
- Rejeição de entradas contendo caracteres nulos.

### Prevenção de Buffer Overflow

Foram adotadas medidas para reduzir riscos relacionados ao acesso indevido à memória:

- Utilização de buffers com tamanhos definidos.
- Verificação do comprimento das entradas antes das operações de cópia.
- Limitação das entradas do interpretador a 1023 bytes.
- Rejeição de comandos que excedem a capacidade permitida.
- Descarte do restante de entradas excessivamente longas, evitando interferência no próximo comando.
- Tratamento de diferentes formatos de quebra de linha e fim de entrada.

### Segurança na manipulação de arquivos

As operações de arquivos incluem medidas destinadas a reduzir riscos de manipulação indevida:

- Restrições aos nomes de arquivos permitidos.
- Rejeição de caminhos absolutos e externos ao diretório de trabalho.
- Prevenção de tentativas de navegação para diretórios superiores por meio dos nomes informados.
- Restrição de acesso direto ao arquivo de credenciais pelos comandos do terminal.
- Rejeição de determinados nomes reservados pelo sistema operacional.
- Proteção contra sobrescrita de arquivos existentes no comando `criar` e nas operações de ChaCha20.
- Verificação de erros de leitura, gravação e fechamento de arquivos.
- Tentativa de remoção de arquivos parcialmente gravados em caso de falha.

A criação exclusiva de arquivos possui implementação compatível com Windows e Linux.

A proteção contra sobrescrita no comando `criar` foi adotada como medida de preservação da integridade dos dados. Sua conformidade com o comportamento solicitado no enunciado ainda deverá ser confirmada.

### Autenticação e proteção de credenciais

O módulo de autenticação verifica as informações fornecidas pelo usuário e realiza a transformação das senhas antes do armazenamento.

Entre as medidas adotadas estão:

- Armazenamento de hashes em vez de senhas em texto puro.
- Ocultação da digitação interativa das senhas.
- Confirmação de senha durante o cadastro.
- Limpeza dos buffers de credenciais após o uso.
- Validação dos registros de usuários.
- Controle de sessões.
- Bloqueio temporário de tentativas incorretas de login.

A implementação utiliza o algoritmo FNV-1a de 64 bits para fins educacionais.

Esse mecanismo não oferece proteção equivalente a algoritmos específicos para armazenamento seguro de senhas, como Argon2id ou bcrypt.

### Proteção de informações sensíveis

O arquivo `.gitignore` foi configurado para reduzir o risco de versionamento acidental de:

- Executáveis e arquivos gerados durante a compilação.
- Arquivos locais de credenciais.
- Arquivos cifrados e decifrados.
- Determinados arquivos de testes.
- Arquivos de configuração e dados sensíveis.

Os testes utilizam dados fictícios e vetores públicos de referência.

### Evolução das medidas de segurança

As práticas de segurança estão sendo aplicadas progressivamente ao projeto.

O grupo busca ampliar e padronizar as validações, o tratamento de erros e as medidas de proteção entre os diferentes módulos, priorizando a identificação e correção de vulnerabilidades durante o desenvolvimento.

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

Compilação:

```powershell
gcc -std=c11 -Wall -Wextra -Wpedantic -Werror (Get-ChildItem src -Filter *.c | Select-Object -ExpandProperty FullName) -o terminal.exe
```

Execução:

```powershell
.\terminal.exe
```

### Linux

Compilação:

```bash
gcc -std=c11 -Wall -Wextra -Wpedantic -Werror src/*.c -o terminal
```

Execução:

```bash
./terminal
```

## Testes e validação

O desenvolvimento inclui testes funcionais, testes de integração e testes com entradas inválidas.

As verificações buscam avaliar o funcionamento individual dos módulos e sua integração ao interpretador de comandos.

### Categorias de testes

| Categoria | Objetivo |
|---|---|
| Compilação | Identificar erros e avisos do compilador |
| Comandos básicos | Verificar sintaxe, funcionamento e tratamento de erros |
| Manipulação de arquivos | Verificar criação, leitura e preservação dos dados |
| Cifra de César | Verificar cifragem, decifragem e deslocamentos |
| ChaCha20 | Verificar operações criptográficas e vetores de referência |
| Autenticação | Verificar cadastro e validação de credenciais |
| Sessões | Verificar login, logout e identificação do usuário |
| Segurança de memória | Verificar limites de buffers e entradas inválidas |
| Integração | Verificar a comunicação entre os módulos |

### Resultados da revisão inicial

Em 04/12/2026, foram realizados e documentados 51 casos de testes funcionais e de integração sobre a versão correspondente ao commit `e99d5be`.

| Resultado | Quantidade |
|---|---:|
| Casos bem-sucedidos | 46 |
| Problemas identificados | 4 |
| Comportamento a definir | 1 |
| Total | 51 |

Os testes contribuíram para identificar inconsistências entre os módulos, melhorar o tratamento de erros e reforçar as medidas de segurança da aplicação.

Entre os pontos identificados estavam:

- Sobrescrita de arquivos nas operações da cifra de César.
- Comportamento do comando `criar` diante de arquivos existentes.
- Mensagens de erro pouco específicas nos comandos `criar` e `cat`.
- Mensagem de erro do comando `login` quando utilizado sem argumentos.
- Tratamento de aspas no comando `ec`.

Esses resultados correspondem à versão testada naquela data. Algumas correções já foram desenvolvidas, mas os resultados deverão ser confirmados novamente após a integração de todas as alterações.

### Testes adicionais

Durante a revisão do código, também foram realizadas verificações relacionadas a:

- Compilação com avisos adicionais habilitados.
- Entradas excessivamente longas.
- Caracteres inválidos e nulos.
- Limites das operações criptográficas.
- Vetores de referência da RFC 8439.
- Prevenção de sobrescrita de arquivos.
- Persistência de usuários.
- Segurança de memória com AddressSanitizer e UndefinedBehaviorSanitizer.
- Regras de exclusão do `.gitignore`.

Os resultados obtidos durante as revisões locais não substituem a validação final do projeto integrado.

A execução da suíte completa de testes após as últimas alterações permanece pendente.

### Testes automatizados e TDD

Como parte da evolução do projeto, está prevista a incorporação de uma suíte de testes automatizados desenvolvida em Python.

A proposta utiliza o módulo `unittest` para organizar os casos de teste e o módulo `subprocess` para executar o terminal desenvolvido em C.

Essa abordagem permitirá automatizar a verificação das entradas, das saídas e do comportamento da aplicação.

O grupo também pretende aplicar a metodologia **Test-Driven Development (TDD)** às próximas funcionalidades, seguindo o ciclo:

1. **Red:** desenvolver um teste que inicialmente falha.
2. **Green:** implementar a funcionalidade necessária para que o teste seja aprovado.
3. **Refactor:** melhorar a estrutura do código preservando seu comportamento.

A automatização busca facilitar a identificação de regressões e aumentar a confiabilidade das futuras alterações.

A integração definitiva da suíte de testes ao repositório ainda está pendente.

## Desenvolvimento colaborativo

O projeto é desenvolvido por uma equipe de cinco integrantes, com responsabilidades distribuídas entre os diferentes módulos.

| Integrante | Contribuições |
|---|---|
| Marco Antonio Moura Leite Longo | Desenvolvimento do interpretador, integração dos módulos, documentação e refinamento arquitetural |
| Rayan Cabral | Implementação da cifra de César e da estrutura original de ChaCha20 |
| Vinícius Teixeira | Manipulação de arquivos, comandos criar e cat e persistência de usuários |
| Gabriel da Silva Pinheiro | Validações de entrada, cadastro, autenticação e gerenciamento de sessões |
| Vinícius Silva Dias | Comandos de ajuda e exibição de texto, documentação dos comandos e testes de integração |

O grupo utiliza **Git e GitHub** para controle de versão e desenvolvimento colaborativo.

As funcionalidades são desenvolvidas em branches separadas e submetidas por Pull Requests para revisão antes da integração à branch `main`.

Essa abordagem permite:

- Acompanhar as contribuições individuais.
- Revisar alterações antes da integração.
- Identificar problemas durante o desenvolvimento.
- Reduzir conflitos entre implementações.
- Preservar o histórico de evolução do projeto.

## Estado do desenvolvimento

A etapa A2 contempla a implementação e integração das funcionalidades previstas para o Minimum Viable Product (MVP), além da revisão progressiva da qualidade, arquitetura e segurança da aplicação.

### Funcionalidades implementadas

- Interpretador de comandos.
- Command Registry e Dispatcher.
- Comandos gerais do terminal.
- Manipulação de arquivos.
- Cifra de César.
- Cifra ChaCha20.
- Cadastro e autenticação de usuários.
- Gerenciamento de sessões.
- Persistência dos dados de usuários.
- Validação de entradas.
- Funções compartilhadas de validação.
- Medidas iniciais de segurança da aplicação.

### Próximos passos

A evolução do projeto será conduzida de forma incremental, priorizando a qualidade do código, a segurança da aplicação, a confiabilidade das funcionalidades e a evolução da arquitetura.

#### Fase 1 — Qualidade, segurança e arquitetura

- Implementar uma política de controle de acesso baseada em sessões autenticadas.
- Incorporar uma suíte de testes automatizados desenvolvida em Python, utilizando `unittest` e `subprocess`.
- Adotar a metodologia Test-Driven Development (TDD) no desenvolvimento de novas funcionalidades.
- Ampliar a centralização das validações entre os módulos.
- Refinar a arquitetura, priorizando coesão, baixo acoplamento e separação de responsabilidades.
- Padronizar o tratamento de erros e as medidas de segurança.
- Concluir a revisão das implementações criptográficas.
- Executar os testes finais de integração e segurança em Windows e Linux.

#### Fase 2 — Acesso remoto via SSH

- Explorar a execução remota do terminal utilizando o protocolo Secure Shell (SSH).
- Avaliar a integração com uma implementação existente de SSH.
- Demonstrar o acesso remoto à aplicação em um ambiente controlado.
- Analisar os requisitos de autenticação e segurança associados ao acesso remoto.

#### Fase 3 — Comunicação TCP e arquitetura cliente-servidor

- Desenvolver uma prova de conceito de um servidor TCP local.
- Explorar a programação de sockets em linguagem C.
- Implementar a comunicação básica entre cliente e servidor.
- Avaliar a transmissão, interpretação e validação de comandos por meio da rede.

As fases de acesso remoto e comunicação TCP representam possibilidades de expansão futura do projeto. Sua implementação será avaliada após a conclusão e validação das funcionalidades prioritárias.

## Limitações

Este projeto possui finalidade acadêmica e educacional.

A cifra de César não oferece segurança criptográfica adequada para aplicações reais.

A implementação de ChaCha20 não inclui um mecanismo de autenticação de mensagens, como Poly1305, e não garante a integridade ou autenticidade dos dados cifrados.

A reutilização de um nonce com a mesma chave compromete a segurança da cifra. A implementação atual apresenta um aviso, mas não controla automaticamente a reutilização.

A proteção de senhas utiliza um mecanismo simplificado, que não substitui algoritmos específicos para armazenamento seguro de credenciais.

O controle de sessão e as validações implementadas não constituem, por si só, um sistema completo de autorização ou isolamento de arquivos.

Atualmente, os nomes de arquivos são restritos, incluindo a rejeição de caminhos externos e nomes contendo espaços. A compatibilidade dessas restrições com os requisitos acadêmicos deverá ser revisada.

O terminal foi desenvolvido para execução local e não deve ser considerado uma aplicação preparada para exposição direta à internet.

## Referências

- [RFC 8439 — ChaCha20 and Poly1305 for IETF Protocols](https://www.rfc-editor.org/rfc/rfc8439.html).
- [Repositório do projeto](https://github.com/marcoamllongo/terminal-c-PI2).