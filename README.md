# ControleAcessoVeiculos

Aplicacao desktop em Qt Widgets para controle local de entrada e saida de veiculos em ambiente de portaria ou recepcao.

O sistema foi desenhado para operacao rapida, auditavel e offline-first, com persistencia em SQLite local, fluxo manual de registro, catalogo local de veiculos, filtros operacionais, auditoria administrativa e atalhos visiveis por perfil.

## Visao Geral

O objetivo do projeto e registrar cada entrada e saida de veiculos com o menor atrito possivel, preservando rastreabilidade e separacao clara entre camadas.

Principais objetivos:

- registrar acessos de forma rapida e confiavel
- preservar trilha de auditoria local
- manter a base totalmente local, sem dependencia de backend externo
- separar UI, servicos, repositorios e validacoes
- facilitar manutencao com build CMake e testes automatizados

## Funcionalidades

- autenticacao local de usuarios
- fluxo operacional de entrada, alteracao, conclusao de saida e exclusao auditada
- telas de `Entrada`, `Saidas` e `Finalizadas`
- filtros operacionais por contexto e periodo
- catalogo local de `tipo -> marca -> modelo`
- autocomplete e atalhos de teclado visiveis
- area administrativa com usuarios, auditoria e exportacao
- soft delete rastreavel na auditoria administrativa
- logs locais com payload reduzido
- exportacao administrativa assincrona com feedback operacional
- separacao de camadas em admin e relatorios
- revalidacao de acesso na troca de turno e janela de reutilizacao de 30 minutos

## Estado Atual

O projeto esta no milestone `v1.8 - Hardening de Seguranca e Estrutura Qt`, com as phases 30 a 35 concluidas e validadas.

Resumo do ciclo atual:

- Phase 30: identidade local e unicidade de login
- Phase 31: autorizacao administrativa centralizada
- Phase 32: logging e exportacao seguros
- Phase 33: separacao de camadas em admin e relatorios
- Phase 34: higiene de build e estrutura do projeto
- Phase 35: revalidacao de acesso na troca de turno

## Stack Tecnologica

- C++17
- Qt Widgets
- Qt Sql
- Qt Quick e QML para componentes de relatorios
- Qt Concurrent
- CMake 3.16+
- SQLite local
- testes com `ctest`

## Requisitos

### Recomendado

- Windows 10/11
- Qt 6.10.x com MinGW 64-bit
- CMake 3.16 ou superior
- Ninja ou MinGW Makefiles
- `mingw32-make`
- `g++`

### Dependencias Qt usadas no projeto

- Core
- Widgets
- Sql
- Svg
- Quick
- QuickWidgets
- Qml
- Concurrent

## Como Executar

### Pelo Qt Creator

1. Abra o projeto a partir do `CMakeLists.txt`.
2. Selecione a kit Qt com MinGW 64-bit.
3. Configure o build dir.
4. Compile e execute a aplicacao.

### Via linha de comando

Este espelho publico nao inclui scripts locais de automacao. O build pode ser feito diretamente com CMake:

```bash
cmake -S . -B build -G "Ninja" -DCMAKE_BUILD_TYPE=Release -DCMAKE_PREFIX_PATH="C:/Qt/6.10.2/mingw_64"
cmake --build build --parallel
ctest --test-dir build --output-on-failure
```

### Variaveis de ambiente uteis

- `QT_PATH`: raiz do Qt instalado
- `MINGW_BIN`: pasta com `mingw32-make` e `g++`
- `CMAKE_GENERATOR`: gerador CMake a usar

Valores de referencia usados no desenvolvimento local:

- `QT_PATH=/c/Qt/6.10.2/mingw_64`
- `MINGW_BIN=/c/Qt/Tools/mingw1310_64/bin`

## Dados Locais

Na inicializacao, a aplicacao cria a pasta `PastaDados` dentro de `Documents` do usuario e usa o arquivo:

```text
Documents/PastaDados/dados.db
```

O logger local tambem usa essa base de pasta para registrar os arquivos de atividade.

O catalogo local de veiculos fica em:

```text
data/vehicle_catalog.json
```

## Testes

Os testes estao configurados em `tests/CMakeLists.txt` e executados com `ctest`.

Exemplo:

```bash
ctest --test-dir build --output-on-failure
```

Casos cobertos incluem:

- revalidacao de acesso
- visibilidade de auditoria administrativa
- integridade de identidade
- invariantes de autorizacao
- logging e exportacao
- separacao de camadas

## Estrutura do Projeto

```text
.
|-- controller/        # coordena fluxos de tela e shell principal
|-- database/          # abertura e gerenciamento do SQLite local
|-- models/            # modelos de tabela e adaptadores de dados
|-- repositories/      # acesso a dados e consultas persistentes
|-- services/          # regras de negocio e casos de uso
|-- ui/                # widgets, dialogs, forms e QML de interface
|-- utils/             # utilitarios compartilhados
|-- validators/        # validacoes de entrada e regras de consistencia
|-- tests/             # suites automatizadas com CTest
|-- data/              # dados de apoio do projeto
|-- images/            # recursos visuais e assets
|-- resources.qrc      # recursos Qt
`-- CMakeLists.txt     # configuracao principal do build
```

## Arquitetura

O projeto usa uma separacao progressiva de responsabilidades:

- `ui/` para telas, dialogs e widgets
- `controller/` para orquestracao dos fluxos da aplicacao
- `services/` para regras de negocio e casos de uso
- `repositories/` para persistencia e consultas
- `models/` para estruturas exibidas em tabelas e dashboards
- `validators/` para validacoes e guardas de entrada

Essa separacao foi reforcada nas phases 33 a 35 para reduzir acoplamento entre widgets e repositorios diretos.

## Milestones

- `v1.8` concluido: hardening de seguranca e estrutura Qt
- `v1.7` concluido: auditoria melhorada e atalhos
- `v1.6` concluido: arquitetura de software Qt/C++
- `v1.5` concluido: operacao acelerada e perfis de acesso
- `v1.4` concluido: relatorios operacionais
- `v1.3` concluido: alterar e excluir em saidas e finalizadas
- `v1.2` concluido: sessao, persistencia de catalogo e filtros avancados
- `v1.1` concluido: catalogo de veiculos e permanencia
- `v1.0` concluido: registro manual de acessos

## Fluxo de Inicializacao

1. A aplicacao resolve o caminho do banco em `Documents/PastaDados`.
2. Inicializa o SQLite local.
3. Ativa o logger local.
4. Abre a janela de login.
5. Carrega o shell principal apos autenticacao valida.

## Contribuicao

Se for alterar o projeto:

- mantenha a separacao entre UI, servicos e repositorios
- preserve compatibilidade com a base SQLite local
- adicione testes para qualquer regra de negocio nova
- evite introduzir dependencia externa desnecessaria

## Conteudo do Espelho Publico

Este espelho publico publica apenas o necessario para compilar e entender a aplicacao:

- codigo-fonte principal
- recursos Qt e imagens
- catalogo local em JSON
- testes automatizados
- arquivo de build CMake
- README de orientacao

Ele nao inclui:

- `scripts/`
- `.planning/`
- artefatos de build
- documentos internos de auditoria e planejamento
- bases locais ou arquivos temporarios sensiveis

## Licenca

Este repositorio nao possui licenca declarada ainda. Adicione uma licenca explicita antes de distribuicao ampla.
