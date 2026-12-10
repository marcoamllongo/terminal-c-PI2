# Terminal em C

Interpretador de comandos simplificado, desenvolvido em **linguagem C** como parte do Projeto Integrador II do curso de Cibersegurança da PUC-Campinas.

O projeto tem como foco a modularidade, a manipulação de arquivos, a criptografia, a autenticação de usuários, o controle de acesso e a aplicação prática de conceitos de segurança de software.

## Visão geral

O programa utiliza uma interface de linha de comando (CLI), na qual o usuário digita instruções que são interpretadas, validadas e encaminhadas para suas respectivas funções.

O terminal permanece em execução até receber o comando `sair` ou atingir o fim da entrada.

A arquitetura foi organizada em módulos com responsabilidades específicas, permitindo desenvolver, testar e modificar funcionalidades sem concentrar toda a lógica em um único arquivo.

O projeto também incorpora uma suíte de testes automatizados em Python, responsável pela validação externa do comportamento da aplicação.

## Funcionalidades

| Comando | Descrição | Sessão necessária |
|---|---|---|
| `ajuda` | Lista os comandos disponíveis | Não |
| `ajuda <comando>` | Exibe instruções de utilização | Não |
| `sair` | Encerra o terminal | Não |
| `ec <texto>` | Exibe um texto na tela | Sim |
| `criar <arquivo> <texto>` | Cria um arquivo sem sobrescrever arquivos existentes | Sim |
| `cat <arquivo>` | Exibe o conteúdo de um arquivo | Sim |
| `cesar cifrar` | Cifra textos ou arquivos | Sim |
| `cesar decifrar` | Decifra textos ou arquivos | Sim |
| `chacha20 cifrar` | Cifra textos ou arquivos utilizando ChaCha20 | Sim |
| `chacha20 decifrar` | Decifra textos ou arquivos utilizando ChaCha20 | Sim |
| `registrar <usuario>` | Cadastra um novo usuário | Não |
| `login <usuario>` | Realiza a autenticação do usuário | Não |
| `logout` | Encerra a sessão do usuário autenticado | Sim |
| `quem-sou` | Informa o estado da sessão e identifica o usuário autenticado | Não |

O comando `logout` possui uma verificação de sessão própria no módulo de autenticação.

## Criptografia

### Cifra de César

A cifra de César utiliza um deslocamento de 0 a 25 posições no alfabeto, preservando letras maiúsculas, minúsculas e caracteres não alfabéticos.

A implementação possui finalidade educacional, permitindo compreender conceitos fundamentais de criptografia simétrica, substituição de caracteres e aritmética modular.

Permite trabalhar com textos (`-t`) ou arquivos (`-f`).

Parâmetros:

- Deslocamento: 0 a 25.
- Limite de texto: 497 bytes.
- Limite de arquivo: 10 MiB.
- Preservação de caracteres não alfabéticos.
- Proteção contra sobrescrita dos arquivos de saída.

Exemplos:

```text
cesar cifrar -t ABC 3
cesar decifrar -t DEF 3
cesar cifrar -f mensagem.txt 3
cesar decifrar -f mensagem.txt.cifrado 3
```

### ChaCha20

ChaCha20 é uma cifra de fluxo simétrica que utiliza uma chave de 256 bits e um nonce de 96 bits.

A implementação utiliza operações de adição modular, XOR e rotação de bits, seguindo a estrutura apresentada na RFC 8439.

Sua implementação permite explorar conceitos de criptografia moderna, geração de fluxo de chave, operações binárias e processamento de dados.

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

Durante a decifragem de textos, determinados caracteres não imprimíveis são representados por sequências de escape.

A implementação apresenta um aviso sobre a importância de não reutilizar um nonce com a mesma chave em diferentes operações de cifragem.

### Processamento de arquivos

As duas cifras utilizam funções compartilhadas para:

- Interpretar os argumentos dos comandos.
- Validar nomes de arquivos.
- Verificar os limites de entrada.
- Gerar nomes de arquivos de saída.
- Criar arquivos sem sobrescrever conteúdos existentes.

Os arquivos são processados em blocos de 4096 bytes, evitando a necessidade de carregar todo o seu conteúdo simultaneamente na memória.

Os arquivos gerados recebem os sufixos `.cifrado` ou `.decifrado`, conforme a operação realizada.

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
Login realizado. Bem-vindo, demo!

terminal> quem-sou
demo

terminal> ec ola mundo
ola mundo

terminal> logout
Ate logo, demo!

terminal> ec ola mundo
Erro: sessao autenticada necessaria. Use login.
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
- Bloqueio temporário de 30 segundos após três tentativas incorretas de login.
- Rejeição de argumentos inválidos.

O bloqueio temporário é aplicado localmente durante a execução do programa.

### Autenticação e autorização

A autenticação verifica a identidade do usuário por meio de suas credenciais.

A autorização determina se o usuário possui permissão para executar uma determinada operação.

O estado da sessão é mantido em memória pelo módulo de autenticação. A função `usuario_esta_logado()` disponibiliza essa informação aos demais componentes.

O Command Registry possui um atributo que identifica os comandos que exigem uma sessão autenticada.

Antes de executar um comando protegido, o dispatcher consulta o estado da sessão e impede sua execução caso o usuário não esteja autenticado.

Essa abordagem centraliza o controle de acesso, evitando a repetição de verificações nos diferentes módulos.

A sessão é encerrada por meio do comando `logout` ou pelo encerramento do programa.

## Arquitetura

O projeto adota uma arquitetura modular, com responsabilidades distribuídas entre seus componentes.

A organização busca facilitar a manutenção, a integração, a realização de testes e a expansão das funcionalidades.

### Command Registry e Dispatcher

O interpretador utiliza um **Command Registry**, uma estrutura que associa os nomes dos comandos às suas respectivas funções por meio de ponteiros de função.

Além da associação entre comandos e funções, a estrutura armazena a exigência de autenticação de cada comando.

O dispatcher consulta essa estrutura, identifica o comando solicitado, verifica a autorização quando necessária e direciona sua execução ao módulo responsável.

Essa abordagem reduz a necessidade de estruturas condicionais repetitivas e facilita a inclusão de novos comandos.

O comando `sair` é tratado separadamente, pois controla o encerramento do laço principal do programa.

Fluxo simplificado da aplicação:

```mermaid
flowchart TD
    A[Entrada do usuario] --> B[Validacao da entrada]
    B --> C[Interpretacao do comando]
    C --> D[Command Registry e Dispatcher]
    D --> E{Requer sessao?}
    E -->|Nao| G[Executar comando]
    E -->|Sim| F{Usuario autenticado?}
    F -->|Sim| G
    F -->|Nao| H[Rejeitar comando]
    G --> I[Comandos gerais]
    G --> J[Manipulacao de arquivos]
    G --> K[Criptografia]
    G --> L[Autenticacao e sessoes]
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
├── tests/
│   └── teste_terminal_sessao.py
├── .gitignore
└── README.md
```

### Responsabilidades dos módulos

| Módulo | Responsabilidade |
|---|---|
| `main.c` | Interface do terminal, interpretação, despacho e autorização de comandos |
| `comandos.c` | Comandos de ajuda e exibição de texto |
| `arquivos.c` | Manipulação de arquivos e persistência dos dados de usuários |
| `cesar.c` | Implementação da cifra de César |
| `chacha20.c` | Implementação da cifra ChaCha20 |
| `autenticacao.c` | Cadastro, autenticação e gerenciamento de sessões |
| `validacoes.c` | Validação de entradas, interpretação de argumentos e regras compartilhadas |
| `teste_terminal_sessao.py` | Testes automatizados de comportamento, integração, regressão e segurança |

Os arquivos `.h` definem as interfaces entre os módulos, enquanto os arquivos `.c` contêm suas respectivas implementações.

### Princípios de desenvolvimento

A arquitetura prioriza:

- **Alta coesão:** cada módulo possui responsabilidades bem definidas.
- **Baixo acoplamento:** comunicação entre módulos por interfaces, reduzindo dependências desnecessárias.
- **Separação de responsabilidades:** distribuição da lógica entre componentes especializados.
- **DRY (Don't Repeat Yourself):** redução da duplicação de código e reutilização de funções.
- **KISS (Keep It Simple, Stupid):** preferência por soluções simples e compreensíveis.
- **YAGNI (You Aren't Gonna Need It):** evitar funcionalidades e abstrações desnecessárias ao escopo atual.
- **Extensibilidade:** facilidade de incorporar novas funcionalidades.
- **Manutenibilidade:** facilidade de testar, corrigir e modificar o código.
- **Programação defensiva:** tratamento de entradas inválidas e situações inesperadas.

### Padronização arquitetural

A integração dos módulos adota convenções compartilhadas de nomenclatura, organização, interpretação de argumentos, validação e tratamento de erros.

As funções responsáveis pela execução dos comandos utilizam uma interface comum:

```c
int comando_nome(const char *args);
```

Por convenção, essas funções retornam `0` em caso de sucesso e `1` em caso de falha.

As funções de validação utilizam, em geral, `1` para representar uma condição válida e `0` para uma condição inválida.

Funções que necessitam representar estados adicionais possuem convenções específicas de retorno.

As funções internas são declaradas com `static` quando não precisam ser acessadas por outros módulos.

A padronização busca tornar o código mais previsível, legível e compreensível, permitindo que o conhecimento adquirido em um módulo seja aproveitado na interpretação dos demais.

A reutilização de soluções é priorizada quando reduz a duplicação sem introduzir complexidade arquitetural desnecessária.

### Centralização das validações

O módulo `validacoes.c` concentra funções reutilizáveis destinadas à verificação de entradas e parâmetros.

Entre as funções disponibilizadas estão:

- Validação de nomes de arquivos.
- Validação dos deslocamentos da cifra de César.
- Validação de nomes de usuários.
- Validação do formato dos hashes armazenados.
- Verificação dos limites de nomes de arquivos utilizados nas cifras.
- Leitura limitada das entradas do interpretador.
- Extração de argumentos individuais.
- Interpretação das ações e modos das cifras.
- Tratamento de espaços e aspas em textos.
- Geração dos nomes dos arquivos de saída das cifras.

O arquivo `validacoes.h` também disponibiliza constantes compartilhadas, garantindo maior consistência entre os limites adotados pelos módulos.

Essa centralização reduz a duplicação de regras e facilita a manutenção das validações.

## Segurança da aplicação

A segurança da aplicação é tratada como um requisito transversal da arquitetura, orientando as decisões de implementação, organização dos módulos e tratamento das informações processadas pelo terminal.

Buscando reduzir a superfície de ataque e aumentar a confiabilidade do software, foram adotadas práticas de programação defensiva, validação de entradas, segurança de memória, proteção de credenciais, controle de acesso e manipulação segura de arquivos.

A centralização das validações e a separação de responsabilidades contribuem para a consistência das medidas de segurança entre os módulos, reduzindo a duplicação de código e facilitando a identificação e correção de vulnerabilidades.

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
- Verificação de limites antes das operações de cópia.

### Segurança de memória e prevenção de Buffer Overflow

Foram adotadas medidas para reduzir riscos relacionados ao acesso indevido à memória:

- Utilização de buffers com tamanhos definidos.
- Verificação do comprimento das entradas.
- Limitação das entradas do interpretador a 1023 bytes.
- Rejeição de comandos que excedem a capacidade permitida.
- Descarte do restante de entradas excessivamente longas.
- Preservação do funcionamento do interpretador após entradas inválidas.
- Tratamento de diferentes formatos de quebra de linha e fim de entrada.
- Processamento de arquivos em blocos de tamanho limitado.
- Limpeza de determinados buffers contendo informações sensíveis.

A validação dessas medidas utiliza testes de valores-limite, entradas malformadas e ferramentas de análise dinâmica.

### Segurança na manipulação de arquivos

As operações de arquivos incluem medidas destinadas a reduzir riscos de manipulação indevida:

- Restrições aos nomes de arquivos permitidos.
- Rejeição de caminhos absolutos e externos informados nos comandos.
- Mitigação de tentativas de Path Traversal por meio da validação dos nomes.
- Restrição de acesso direto ao arquivo de credenciais pelos comandos do terminal.
- Rejeição de determinados nomes reservados pelo sistema operacional.
- Criação exclusiva de arquivos, evitando sobrescrita involuntária.
- Verificação de erros de leitura, gravação e fechamento de arquivos.
- Tentativa de remoção de arquivos parcialmente gravados em caso de falha.
- Representação de determinados caracteres de controle por sequências de escape durante a exibição de arquivos.

A criação exclusiva de arquivos possui implementações destinadas aos ambientes Windows e Linux.

As restrições de nomes não constituem um mecanismo completo de isolamento do sistema de arquivos.

### Autenticação e proteção de credenciais

O módulo de autenticação verifica as informações fornecidas pelo usuário e realiza a transformação das senhas antes do armazenamento.

Entre as medidas adotadas estão:

- Armazenamento de hashes em vez de senhas em texto puro.
- Ocultação da digitação interativa das senhas.
- Confirmação de senha durante o cadastro.
- Limpeza dos buffers de credenciais após o uso.
- Validação dos registros de usuários.
- Verificação de usuários duplicados.
- Controle de sessões.
- Bloqueio temporário de tentativas incorretas de login.
- Verificação de autorização antes da execução dos comandos protegidos.

A implementação utiliza o algoritmo FNV-1a de 64 bits para fins educacionais.

Por ser um algoritmo de hash não criptográfico, FNV-1a não é adequado ao armazenamento de senhas em aplicações reais.

Algoritmos específicos para derivação e proteção de senhas, como Argon2id, bcrypt, scrypt ou PBKDF2, constituem alternativas mais apropriadas.

### Segurança criptográfica

As implementações criptográficas utilizam:

- Validação dos parâmetros de entrada.
- Processamento limitado de textos e arquivos.
- Verificação dos limites do contador de ChaCha20.
- Representação hexadecimal de textos cifrados.
- Proteção contra sobrescrita involuntária.
- Limpeza de determinados buffers de chaves e dados intermediários.
- Avisos relacionados à reutilização de nonces.

A implementação de ChaCha20 não inclui autenticação de mensagens. Portanto, não oferece garantias de integridade e autenticidade equivalentes às de uma construção autenticada, como ChaCha20-Poly1305.

### Proteção de informações sensíveis

O arquivo `.gitignore` foi configurado para reduzir o risco de versionamento acidental de:

- Executáveis e arquivos gerados durante a compilação.
- Arquivos locais de credenciais.
- Arquivos cifrados e decifrados.
- Determinados arquivos temporários de testes.
- Arquivos de configuração e dados sensíveis.

Os testes utilizam credenciais fictícias, dados controlados e vetores públicos de referência.

## Compilação e execução

### Requisitos

- Compilador GCC com suporte ao padrão C11.
- PowerShell, Bash ou terminal equivalente.
- Git para clonagem do repositório.
- Python 3 para execução dos testes automatizados.

Python não é necessário para compilar ou executar normalmente a aplicação desenvolvida em C.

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

O projeto incorpora testes funcionais, de integração, regressão e segurança.

As verificações buscam avaliar o comportamento dos módulos, sua comunicação com o interpretador e a preservação das funcionalidades após alterações no código.

### Arquitetura dos testes automatizados

A suíte de testes foi desenvolvida em Python e está localizada em:

```text
tests/teste_terminal_sessao.py
```

A aplicação permanece integralmente desenvolvida em C. O Python atua como uma ferramenta externa de validação.

O script executa o programa compilado, fornece comandos, captura os resultados e verifica se o comportamento corresponde ao esperado.

São utilizados módulos da biblioteca padrão de Python, sem dependências externas.

| Módulo | Finalidade |
|---|---|
| `unittest` | Organização dos testes, assertions e relatório de resultados |
| `subprocess` | Execução do terminal como um processo externo |
| `tempfile` | Criação de ambientes temporários e isolados |
| `pathlib` | Manipulação e verificação de arquivos e caminhos |
| `random` | Geração reproduzível de entradas variadas para testes |
| `re` | Verificação de padrões nas saídas |
| `os` | Identificação do ambiente de execução |
| `sys` | Recebimento de argumentos e configuração da execução |

Fluxo simplificado:

```mermaid
flowchart TD
    A[Suite de testes em Python] --> B[Ambiente temporario]
    B --> C[Execucao do terminal em C]
    C --> D[Envio de comandos]
    D --> E[Captura de saidas e verificacao de arquivos]
    E --> F[Comparacao com resultados esperados]
    F --> G{Assertions satisfeitas?}
    G -->|Sim| H[Teste aprovado]
    G -->|Nao| I[Teste reprovado]
```

### Reutilização da infraestrutura

A classe `TerminalTests` concentra os casos de teste.

As principais funções compartilhadas da suíte são:

- `setUp()`: prepara um ambiente temporário para cada teste.
- `run_terminal()`: executa o terminal, fornece entradas e captura resultados.
- `expect()`: verifica a presença de uma saída esperada.

A reutilização dessas funções reduz a duplicação da lógica de execução dos testes.

Cada teste especifica os comandos utilizados, os resultados esperados e, quando necessário, as verificações adicionais sobre arquivos e estado da aplicação.

### Categorias de testes

| Categoria | Objetivo |
|---|---|
| Compilação | Identificar erros e avisos do compilador |
| Comandos básicos | Verificar sintaxe, funcionamento e tratamento de erros |
| Manipulação de arquivos | Verificar criação, leitura e preservação dos dados |
| Cifra de César | Verificar cifragem, decifragem e todos os deslocamentos permitidos |
| ChaCha20 | Verificar operações criptográficas e vetores de referência |
| Autenticação | Verificar cadastro, persistência e validação de credenciais |
| Sessões | Verificar login, logout e identificação do usuário |
| Autorização | Verificar a rejeição de operações sem autenticação |
| Segurança de memória | Verificar limites de buffers e entradas inválidas |
| Integração | Verificar a comunicação entre os módulos |
| Regressão | Verificar a preservação de funcionalidades após alterações |

### Execução dos testes

Após compilar o programa, execute a suíte a partir da raiz do repositório.

Windows:

```powershell
python tests/teste_terminal_sessao.py .\terminal.exe
```

Linux:

```bash
python3 tests/teste_terminal_sessao.py ./terminal
```

A suíte contém 35 métodos de teste, incluindo cenários com múltiplas assertions e subtestes.

O resultado informa a quantidade de testes executados, o tempo de execução e eventuais falhas identificadas.

### Análise dinâmica de segurança de memória

O projeto utiliza AddressSanitizer (ASan) e UndefinedBehaviorSanitizer (UBSan) durante as verificações locais em Linux.

O AddressSanitizer auxilia na identificação de acessos inválidos à memória.

O UndefinedBehaviorSanitizer auxilia na identificação de determinados comportamentos indefinidos durante a execução do programa.

Compilação instrumentada:

```bash
gcc -std=c11 -Wall -Wextra -Wpedantic -Werror \
    -g -fsanitize=address,undefined \
    -fno-omit-frame-pointer src/*.c -o terminal_san
```

Execução:

```bash
python3 tests/teste_terminal_sessao.py ./terminal_san
```

A ausência de erros detectados durante esses testes não constitui prova da inexistência de vulnerabilidades.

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
- Mensagens de erro pouco específicas.
- Tratamento de argumentos do comando `login`.
- Tratamento de aspas no comando `ec`.

Esses resultados correspondem à versão testada naquela data.

### Resultados da suíte automatizada

Em 10/12/2026, a versão integrada da aplicação foi submetida a testes automatizados em ambientes Windows e Linux.

| Verificação | Windows | Linux |
|---|---|---|
| Compilação C11 com avisos tratados como erros | Aprovada | Aprovada |
| Métodos de teste automatizados | 35/35 | 35/35 |
| Testes de autorização | 5/5 | 5/5 |
| Vetor de referência da RFC 8439 | Aprovado | Aprovado |
| AddressSanitizer | Não executado | Nenhum erro detectado |
| UndefinedBehaviorSanitizer | Não executado | Nenhum erro detectado |

A execução da suíte automatizada em Windows, utilizando Python 3.13.16, apresentou o seguinte resultado:

```text
Ran 35 tests in 2.309s

OK
```

Todos os 35 métodos de teste foram aprovados nos dois ambientes avaliados, incluindo cenários com múltiplas assertions e subtestes.

Os resultados fornecem evidências da consistência funcional, da integração entre os módulos e da eficácia das medidas de segurança nos cenários avaliados.

A aprovação dos testes não constitui garantia absoluta da inexistência de vulnerabilidades ou defeitos.

### Test-Driven Development — TDD

O projeto incorpora testes automatizados de regressão para validar funcionalidades desenvolvidas anteriormente.

Também foi realizada uma demonstração do princípio Red-Green de Test-Driven Development, utilizando o controle de acesso baseado em sessões.

O TDD consiste em um ciclo incremental de desenvolvimento:

1. **Red:** escrever um teste que inicialmente falha por ausência ou inadequação da funcionalidade.
2. **Green:** implementar a solução necessária para satisfazer o comportamento esperado.
3. **Refactor:** aprimorar a estrutura do código, preservando o comportamento e executando novamente os testes.

Na demonstração realizada, os testes de autorização foram executados em duas versões da aplicação.

| Versão avaliada | Resultado |
|---|---|
| Sem a verificação de autorização | 1 de 5 testes aprovados |
| Com a verificação de autorização | 5 de 5 testes aprovados |

Os resultados demonstram a capacidade dos testes de identificar a ausência do controle de acesso.

A comparação entre as versões exemplifica o princípio Red-Green, sem caracterizar retroativamente todo o desenvolvimento do projeto como TDD.

A aplicação completa da metodologia está prevista para futuras funcionalidades.

## Desenvolvimento colaborativo

O projeto é desenvolvido por uma equipe de cinco integrantes, com responsabilidades distribuídas entre os diferentes módulos.

| Integrante | Contribuições |
|---|---|
| Marco Antonio Moura Leite Longo | Interpretador, integração dos módulos, padronização arquitetural, controle de acesso, documentação e integração dos testes automatizados |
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

### Uso de ferramentas de inteligência artificial

Ferramentas de inteligência artificial foram utilizadas como apoio à pesquisa técnica, elaboração e revisão de código, análise de alternativas, identificação de inconsistências e desenvolvimento de testes automatizados.

O uso dessas ferramentas é acompanhado pela necessidade de revisão, compreensão do código e validação do comportamento da aplicação.

## Estado do desenvolvimento

A etapa A2 contempla a implementação e integração das funcionalidades previstas para o Minimum Viable Product (MVP), além do refinamento da qualidade, arquitetura e segurança da aplicação.

### Funcionalidades implementadas

- Interpretador de comandos.
- Command Registry e Dispatcher.
- Comandos gerais do terminal.
- Manipulação de arquivos.
- Cifra de César.
- Cifra ChaCha20.
- Cadastro e autenticação de usuários.
- Gerenciamento de sessões.
- Controle de acesso aos comandos protegidos.
- Persistência dos dados de usuários.
- Validação de entradas.
- Centralização das funções compartilhadas de validação.
- Padronização das interfaces entre módulos.
- Medidas de segurança da aplicação.
- Suíte automatizada de testes em Python.
- Testes funcionais, de integração, regressão e segurança.
- Demonstração do princípio Red-Green de TDD.

### Próximos passos

A evolução futura do projeto poderá ser conduzida de forma incremental, priorizando a qualidade do código, a segurança da aplicação, a confiabilidade das funcionalidades e a evolução da arquitetura.

#### Fase 1 — Qualidade, segurança e arquitetura

- Ampliar a cobertura dos testes automatizados.
- Aplicar TDD no desenvolvimento de novas funcionalidades.
- Explorar a execução automatizada dos testes por meio de integração contínua (CI).
- Refinar progressivamente as interfaces e responsabilidades dos módulos.
- Avaliar a adoção de algoritmos adequados para armazenamento seguro de senhas.
- Avaliar a utilização de criptografia autenticada.
- Aprimorar o isolamento de arquivos entre usuários.
- Verificar a conformidade das restrições de caminhos e arquivos com os requisitos acadêmicos.

#### Fase 2 — Acesso remoto via SSH

- Explorar a execução remota do terminal utilizando o protocolo Secure Shell (SSH).
- Avaliar a integração com uma implementação existente de SSH, como OpenSSH.
- Demonstrar o acesso remoto à aplicação em um ambiente controlado.
- Analisar os requisitos de autenticação, autorização e segurança associados ao acesso remoto.

#### Fase 3 — Comunicação TCP e arquitetura cliente-servidor

- Desenvolver uma prova de conceito de um servidor TCP local.
- Explorar a programação de sockets em linguagem C.
- Implementar a comunicação básica entre cliente e servidor.
- Avaliar a transmissão, interpretação e validação de comandos por meio da rede.
- Estudar a separação entre a lógica de processamento dos comandos e a interface de comunicação.

As extensões relacionadas a SSH e TCP possuem caráter experimental e educacional.

O servidor TCP deverá ser inicialmente desenvolvido em ambiente local e controlado, considerando que o protocolo TCP não fornece, por si só, confidencialidade ou autenticação.

Essas funcionalidades não fazem parte da implementação atual do MVP.

## Limitações

Este projeto possui finalidade acadêmica e educacional.

A cifra de César não oferece segurança criptográfica adequada para aplicações reais.

A implementação de ChaCha20 não inclui um mecanismo de autenticação de mensagens, como Poly1305, e não garante a integridade ou autenticidade dos dados cifrados.

A reutilização de um nonce com a mesma chave compromete a segurança da cifra. A implementação atual apresenta um aviso, mas não controla automaticamente a reutilização.

FNV-1a não constitui um mecanismo adequado para armazenamento de senhas em aplicações reais.

O controle de sessão é local e não oferece isolamento individual de arquivos entre usuários autenticados.

Os nomes de arquivos são restritos, incluindo a rejeição de caminhos externos e nomes contendo espaços. A compatibilidade dessas restrições e da política de não sobrescrita com os requisitos acadêmicos deverá ser confirmada.

Os testes automatizados verificam cenários definidos, mas não garantem a ausência de vulnerabilidades ou defeitos em todas as condições possíveis.

O terminal foi desenvolvido para execução local e não deve ser considerado uma aplicação preparada para exposição direta à internet.

## Referências

- [RFC 8439 — ChaCha20 and Poly1305 for IETF Protocols](https://www.rfc-editor.org/rfc/rfc8439.html).
- [Python — unittest](https://docs.python.org/3/library/unittest.html).
- [Python — subprocess](https://docs.python.org/3/library/subprocess.html).
- [GCC — Instrumentation Options](https://gcc.gnu.org/onlinedocs/gcc/Instrumentation-Options.html).
- [Repositório do projeto](https://github.com/marcoamllongo/terminal-c-PI2).