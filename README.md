# ▤ Construtor de Apresentações (estilo PowerPoint)

<p align="center">
  Editor de slides com a estrutura de dados em <b>C</b> e a interface web em <b>Python (Flask)</b>.
</p>

<p align="center">
  <img src="https://img.shields.io/badge/C-00599C?style=for-the-badge&logo=c&logoColor=white" alt="C">
  <img src="https://img.shields.io/badge/Python-3776AB?style=for-the-badge&logo=python&logoColor=white" alt="Python">
  <img src="https://img.shields.io/badge/Flask-000000?style=for-the-badge&logo=flask&logoColor=white" alt="Flask">
</p>

| | |
|---|---|
| **Aluno(a)** | _[preencha com seu nome]_ |
| **Disciplina** | Estrutura de Dados — Prova Prática 02 |
| **Estrutura de dados** | Lista **duplamente encadeada** (slides) + lista **simplesmente encadeada** (elementos de cada slide) |
| **Aplicação prática** | Construtor de Apresentações de Slides (ex.: PowerPoint) |
| **Demonstração** | Modalidade 1 (terminal, `main.c`) **e** Modalidade 2 — Desafio Extra (Web com CPython via `ctypes`) |

## 🎯 A aplicação

O programa gerencia a **sequência de slides** de uma apresentação, permitindo **avançar, retroceder e mudar a
ordem** das páginas, e gerencia os **elementos de texto e imagens** inseridos em cada slide.

Por que essas estruturas?

| Operação no editor | Operação na estrutura | Custo |
|---|---|---|
| Próximo slide | `atual = atual->prox` | O(1) |
| Slide anterior | `atual = atual->ant` | O(1) |
| Primeiro / último slide | `atual = inicio` / `atual = fim` | O(1) |
| Inserir slide depois do atual | aloca nó e religa `ant`/`prox` dos vizinhos | O(1) a partir do nó* |
| Remover slide | religa os vizinhos e dá `free()` no nó | O(1) a partir do nó* |
| Mudar a ordem (arrastar miniatura) | **desencadeia** o nó e **encadeia** em outra posição — nenhum dado é copiado | O(n) para achar a posição |
| Duplicar slide | cópia profunda do nó e da lista de elementos | O(k) |
| Camadas (trazer para frente / enviar para trás) | move o nó dentro da lista simples de elementos | O(k) |

\* a busca pelo id/posição é O(n); `slide_buscar_posicao` percorre a partir da ponta mais próxima
(`inicio` ou `fim`), aproveitando o encadeamento duplo.

```
           inicio            atual              fim
             ↓                 ↓                 ↓
NULL ← [ Slide 1 ] ⇄ [    Slide 2    ] ⇄ [ Slide 3 ] → NULL
                            │
                  elementos ↓   (lista simples: ordem = camada, fundo → frente)
                     [Título] → [Texto] → [Imagem] → NULL
```

## 🧱 Arquitetura (MVC)

| Camada | Linguagem | Arquivos | Responsabilidade |
|---|---|---|---|
| **Model** | C | `apresentacao.h`, `apresentacao.c` | `struct`s e funções da ED (criar, inserir, remover, consultar, mover, navegar, liberar). |
| **Controller** | C | `controller.h`, `controller.c` | Mantém a apresentação aberta, valida os comandos, chama o Model e devolve o estado em **JSON** (com os endereços reais de cada nó e seus ponteiros). |
| **View** | Python + HTML/CSS/JS | `app.py`, `templates/`, `static/` | Flask carrega `libslides.dll`/`.so` com `ctypes`, traduz cada clique em uma chamada `ctrl_*` e desenha o editor e a **lista na memória**. |
| Demo/Testes | C | `main.c` | Menu no terminal (Modalidade 1) e testes automáticos (`slides teste`). |

O Python **não** guarda nenhum slide: todo o estado vive na memória alocada pelo C. A página mostra, em tempo
real, cada nó da lista dupla (`end`, `ant`, `prox`, cabeça da lista de elementos) e a lista simples de elementos do
slide atual, além de um log com a descrição de cada operação feita em C.

### Funções essenciais da ED (`apresentacao.h`)

| Requisito | Funções |
|---|---|
| Criação / inicialização | `apresentacao_criar` |
| Inserção | `slide_inserir`, `slide_inserir_inicio`, `slide_inserir_fim`, `slide_duplicar`, `elemento_adicionar` |
| Remoção | `slide_remover`, `elemento_remover`, `apresentacao_liberar` |
| Consulta | `apresentacao_atual`, `slide_buscar`, `slide_buscar_posicao`, `slide_posicao`, `elemento_buscar`, `apresentacao_tamanho` |
| Verificação de vazia | `apresentacao_vazia` |
| Navegação / reordenação | `apresentacao_avancar`, `apresentacao_retroceder`, `apresentacao_ir_primeiro`, `apresentacao_ir_ultimo`, `apresentacao_ir_para`, `slide_mover`, `elemento_mover_camada` |

## 🚀 Como compilar e executar

### Pré-requisitos

- **GCC** (Linux: `build-essential`; Windows: [w64devkit](https://github.com/skeeto/w64devkit) ou MSYS2/MinGW-w64)
- **Python 3.10+**
- Navegador web

> ⚠️ **Windows:** o `gcc` precisa ter a **mesma arquitetura do Python** (normalmente 64-bit).
> Confira com `gcc -dumpmachine` — deve aparecer `x86_64-w64-mingw32`. O MinGW antigo (`mingw32`) gera DLL 32-bit,
> que o Python 64-bit não consegue carregar.

### Modalidade 1 — terminal (C puro)

Linux / macOS:

```bash
gcc -Wall -std=c99 main.c apresentacao.c -o slides
./slides          # menu interativo
./slides teste    # testes automáticos da estrutura
```

Windows (PowerShell):

```powershell
gcc -Wall -std=c99 main.c apresentacao.c -o slides.exe
.\slides.exe
.\slides.exe teste
```

### Modalidade 2 — interface web (C + Python)

Linux / macOS:

```bash
gcc -shared -fPIC -O2 apresentacao.c controller.c -o libslides.so
python3 -m venv .venv
source .venv/bin/activate
pip install -r requirements.txt
python3 app.py
```

Windows (PowerShell):

```powershell
gcc -shared -static-libgcc -O2 apresentacao.c controller.c -o libslides.dll
python -m venv .venv
.\.venv\Scripts\Activate.ps1
pip install -r requirements.txt
python app.py
```

Abra **http://127.0.0.1:5000**. Para encerrar, `Ctrl+C` no terminal (a memória em C é liberada com `ctrl_finalizar`).

> A biblioteca precisa ser recompilada sempre que um `.c` for alterado.
> Com `make` disponível: `make` (compila tudo), `make teste`, `make web`, `make limpar`.

## 🖱️ Usando a interface

- **◀ Anterior / Próximo ▶** (ou setas ← →, Home, End) — percorrem a lista pelos ponteiros `ant`/`prox`.
- **+ Novo slide** — insere um nó logo **após** o slide atual.
- **Arrastar miniaturas** (ou ▲ ▼ ao passar o mouse) — muda a ordem religando ponteiros; repare que o **endereço do
  nó não muda**.
- **Duplicar / Remover slide** — cópia profunda / `free()` do nó.
- **+ Texto / + Imagem** — adiciona um nó no fim da lista de elementos (imagem por upload ou URL).
- Clique em um elemento para selecioná-lo; **arraste** para mover, use o **canto laranja** para redimensionar e o painel
  da direita para editar texto, fonte, cor e **camada** (para frente / para trás). `Delete` remove.
- **▶ Apresentar** (ou F5) — tela cheia; ←/→, espaço ou clique navegam; `Esc` sai.
- Painel **Estrutura na memória (C)** — desenha as duas listas com os endereços reais e um log das operações.

## 🗂️ Estrutura do projeto

```text
.
├── apresentacao.h      # MODEL: structs e protótipos da ED
├── apresentacao.c      # MODEL: implementação da lista dupla e da lista de elementos
├── controller.h        # CONTROLLER: API exportada pela biblioteca dinâmica
├── controller.c        # CONTROLLER: validação, mensagens e serialização em JSON
├── main.c              # Demonstração no terminal + testes automáticos
├── app.py              # VIEW: servidor Flask + integração ctypes
├── templates/
│   └── index.html      # Página do editor
├── static/
│   ├── app.css         # Estilos
│   ├── app.js          # Desenho do editor e da estrutura na memória
│   └── img/
│       └── lista_dupla.svg
├── Makefile
└── requirements.txt
```

## 🎓 Conceitos praticados

Lista duplamente encadeada, lista simplesmente encadeada, ponteiros, `malloc`/`calloc`/`realloc`/`free`,
modularização em `.h`/`.c`, bibliotecas dinâmicas (`.dll`/`.so`) e interoperabilidade C ↔ Python com `ctypes`.
