"""VIEW - Interface web (Flask) do Construtor de Apresentações.

Toda a regra de negócio e a estrutura de dados ficam em C
(Model: apresentacao.c, Controller: controller.c), compilados como
biblioteca dinâmica (libslides.dll / libslides.so). Este arquivo apenas:

1. carrega a biblioteca com ``ctypes``;
2. transforma cada requisição HTTP em uma chamada ``ctrl_*`` do Controller;
3. devolve para o navegador o estado em JSON gerado pelo próprio C,
   que a página usa para desenhar o editor e a lista encadeada.
"""

import ctypes
import json
import os
import sys
import threading
import uuid

from flask import Flask, jsonify, render_template, request

BASE_DIR = os.path.dirname(os.path.abspath(__file__))
UPLOAD_DIR = os.path.join(BASE_DIR, "static", "uploads")
EXTENSOES_IMAGEM = {"png", "jpg", "jpeg", "gif", "webp", "svg"}


# ---------------------------------------------------------------------------
# Carregamento da biblioteca C
# ---------------------------------------------------------------------------

def _caminho_biblioteca():
    """Retorna o caminho da biblioteca compilada de acordo com o sistema."""
    if sys.platform.startswith("win"):
        nome = "libslides.dll"
    elif sys.platform == "darwin":
        nome = "libslides.dylib"
    else:
        nome = "libslides.so"
    return os.path.join(BASE_DIR, nome)


def _carregar_biblioteca():
    """Carrega a biblioteca C e declara a assinatura de cada função."""
    caminho = _caminho_biblioteca()
    if not os.path.isfile(caminho):
        raise RuntimeError(
            f"Biblioteca C não encontrada em {caminho}.\n"
            "Compile antes (veja o README):\n"
            "  gcc -shared -fPIC -O2 apresentacao.c controller.c -o "
            + os.path.basename(caminho)
        )
    try:
        lib = ctypes.CDLL(caminho)
    except OSError as erro:
        raise RuntimeError(
            f"Não foi possível carregar {caminho}: {erro}\n"
            "Verifique se o gcc e o Python têm a mesma arquitetura (64-bit)."
        ) from erro

    i, s, v = ctypes.c_int, ctypes.c_char_p, None
    assinaturas = {
        "ctrl_iniciar": (i, [s]),
        "ctrl_carregar_exemplo": (i, []),
        "ctrl_finalizar": (v, []),
        "ctrl_definir_titulo": (i, [s]),
        "ctrl_slide_inserir": (i, [i, s]),
        "ctrl_slide_remover": (i, [i]),
        "ctrl_slide_duplicar": (i, [i]),
        "ctrl_slide_mover": (i, [i, i]),
        "ctrl_slide_editar": (i, [i, s, s]),
        "ctrl_avancar": (i, []),
        "ctrl_retroceder": (i, []),
        "ctrl_ir_primeiro": (i, []),
        "ctrl_ir_ultimo": (i, []),
        "ctrl_ir_para": (i, [i]),
        "ctrl_elemento_adicionar": (i, [i, i, s, i, i, i, i, i]),
        "ctrl_elemento_editar": (i, [i, i, s, i, i, i, i, i, s]),
        "ctrl_elemento_remover": (i, [i, i]),
        "ctrl_elemento_camada": (i, [i, i, i]),
        "ctrl_estado_json": (s, []),
        "ctrl_mensagem": (s, []),
    }
    for nome, (retorno, argumentos) in assinaturas.items():
        funcao = getattr(lib, nome)
        funcao.restype = retorno
        funcao.argtypes = argumentos
    return lib


lib = _carregar_biblioteca()
lib_lock = threading.Lock()  # o estado em C é global: uma chamada por vez
lib.ctrl_carregar_exemplo()

app = Flask(__name__)
app.config["MAX_CONTENT_LENGTH"] = 5 * 1024 * 1024  # uploads de até 5 MB


# ---------------------------------------------------------------------------
# Auxiliares
# ---------------------------------------------------------------------------

def _c_str(valor):
    """Converte str do Python em char* (UTF-8); None vira NULL."""
    if valor is None:
        return None
    return str(valor).encode("utf-8")


def _c_int(valor, padrao=-1):
    """Converte para int; valores ausentes viram o padrão (-1 = manter)."""
    try:
        return int(round(float(valor)))
    except (TypeError, ValueError):
        return padrao


def _estado():
    """Lê o JSON montado pelo Controller em C."""
    return json.loads(lib.ctrl_estado_json().decode("utf-8"))


def executar(funcao, *args):
    """Chama uma função do Controller e devolve {ok, resultado, estado}."""
    with lib_lock:
        resultado = funcao(*args)
        estado = _estado()
    ok = resultado is None or resultado > 0
    return jsonify({"ok": ok, "resultado": resultado, "estado": estado})


def _dados():
    return request.get_json(silent=True) or {}


# ---------------------------------------------------------------------------
# Rotas
# ---------------------------------------------------------------------------

@app.get("/")
def index():
    return render_template("index.html")


@app.get("/api/estado")
def api_estado():
    with lib_lock:
        estado = _estado()
    return jsonify({"ok": True, "estado": estado})


@app.post("/api/reiniciar")
def api_reiniciar():
    if _dados().get("vazia"):
        return executar(lib.ctrl_iniciar, _c_str("Nova apresentação"))
    return executar(lib.ctrl_carregar_exemplo)


@app.post("/api/titulo")
def api_titulo():
    return executar(lib.ctrl_definir_titulo, _c_str(_dados().get("titulo", "")))


# ----- slides --------------------------------------------------------------

@app.post("/api/slides")
def api_slide_inserir():
    d = _dados()
    return executar(lib.ctrl_slide_inserir, _c_int(d.get("posicao")), _c_str(d.get("titulo", "Novo slide")))


@app.delete("/api/slides/<int:slide_id>")
def api_slide_remover(slide_id):
    return executar(lib.ctrl_slide_remover, slide_id)


@app.post("/api/slides/<int:slide_id>/duplicar")
def api_slide_duplicar(slide_id):
    return executar(lib.ctrl_slide_duplicar, slide_id)


@app.post("/api/slides/<int:slide_id>/mover")
def api_slide_mover(slide_id):
    return executar(lib.ctrl_slide_mover, slide_id, _c_int(_dados().get("posicao"), 0))


@app.patch("/api/slides/<int:slide_id>")
def api_slide_editar(slide_id):
    d = _dados()
    return executar(lib.ctrl_slide_editar, slide_id, _c_str(d.get("titulo")), _c_str(d.get("cor_fundo")))


# ----- navegação -----------------------------------------------------------

@app.post("/api/navegar/<acao>")
def api_navegar(acao):
    funcoes = {
        "proximo": lib.ctrl_avancar,
        "anterior": lib.ctrl_retroceder,
        "primeiro": lib.ctrl_ir_primeiro,
        "ultimo": lib.ctrl_ir_ultimo,
    }
    if acao not in funcoes:
        return jsonify({"ok": False, "erro": "ação inválida"}), 404
    return executar(funcoes[acao])


@app.post("/api/slides/<int:slide_id>/selecionar")
def api_selecionar(slide_id):
    return executar(lib.ctrl_ir_para, slide_id)


# ----- elementos -----------------------------------------------------------

@app.post("/api/slides/<int:slide_id>/elementos")
def api_elemento_adicionar(slide_id):
    d = _dados()
    tipo = 1 if d.get("tipo") == "imagem" else 0
    return executar(
        lib.ctrl_elemento_adicionar, slide_id, tipo, _c_str(d.get("conteudo", "")),
        _c_int(d.get("x"), 10), _c_int(d.get("y"), 10),
        _c_int(d.get("largura"), 50), _c_int(d.get("altura"), 20),
        _c_int(d.get("fonte"), 28),
    )


@app.patch("/api/slides/<int:slide_id>/elementos/<int:elem_id>")
def api_elemento_editar(slide_id, elem_id):
    d = _dados()
    return executar(
        lib.ctrl_elemento_editar, slide_id, elem_id, _c_str(d.get("conteudo")),
        _c_int(d.get("x")), _c_int(d.get("y")),
        _c_int(d.get("largura")), _c_int(d.get("altura")),
        _c_int(d.get("fonte")), _c_str(d.get("cor")),
    )


@app.delete("/api/slides/<int:slide_id>/elementos/<int:elem_id>")
def api_elemento_remover(slide_id, elem_id):
    return executar(lib.ctrl_elemento_remover, slide_id, elem_id)


@app.post("/api/slides/<int:slide_id>/elementos/<int:elem_id>/camada")
def api_elemento_camada(slide_id, elem_id):
    return executar(lib.ctrl_elemento_camada, slide_id, elem_id, _c_int(_dados().get("delta"), 1))


# ----- upload de imagens ---------------------------------------------------

@app.post("/api/upload")
def api_upload():
    """Salva a imagem enviada e devolve a URL que será guardada no nó em C."""
    arquivo = request.files.get("imagem")
    if arquivo is None or not arquivo.filename:
        return jsonify({"ok": False, "erro": "Nenhum arquivo enviado."}), 400
    extensao = arquivo.filename.rsplit(".", 1)[-1].lower()
    if extensao not in EXTENSOES_IMAGEM:
        return jsonify({"ok": False, "erro": "Formato de imagem não suportado."}), 400
    os.makedirs(UPLOAD_DIR, exist_ok=True)
    nome = f"{uuid.uuid4().hex}.{extensao}"
    arquivo.save(os.path.join(UPLOAD_DIR, nome))
    return jsonify({"ok": True, "url": f"/static/uploads/{nome}"})


if __name__ == "__main__":
    try:
        app.run(host="127.0.0.1", port=5000, debug=False)
    finally:
        lib.ctrl_finalizar()  # libera toda a memória alocada em C
