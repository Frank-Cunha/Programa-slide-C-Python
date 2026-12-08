/*
 * VIEW (navegador) - desenha o estado que o Controller em C devolve.
 *
 * Nenhuma regra da estrutura de dados fica aqui: cada clique vira uma
 * requisição para o Flask, que chama a função ctrl_* correspondente em C
 * e responde com o estado completo (slides, elementos, endereços e ponteiros).
 */

const $ = (sel) => document.querySelector(sel);

let estado = null;            // último estado recebido do C
let selecionado = null;       // id do elemento selecionado no slide atual
let enderecosVistos = null;   // para animar nós recém-alocados
const historico = [];         // log de operações

// ======================================================================
// Comunicação com o Flask / C
// ======================================================================

async function api(metodo, url, corpo) {
  let dados;
  try {
    const resp = await fetch(url, {
      method: metodo,
      headers: { "Content-Type": "application/json" },
      body: corpo === undefined ? undefined : JSON.stringify(corpo),
    });
    dados = await resp.json();
  } catch (erro) {
    toast("Falha de comunicação com o servidor.");
    throw erro;
  }
  if (dados.estado) {
    if (metodo !== "GET") registrarLog(dados.estado.mensagem, dados.ok);
    aplicarEstado(dados.estado);
  }
  if (!dados.ok) toast(dados.erro || (dados.estado && dados.estado.mensagem) || "Operação não realizada.");
  return dados;
}

const slideAtual = () => (estado ? estado.slides.find((s) => s.id === estado.atual_id) : null);
const elementoSelecionado = () => {
  const s = slideAtual();
  return s ? s.elementos.find((e) => e.id === selecionado) : null;
};

function aplicarEstado(novo) {
  estado = novo;
  if (!elementoSelecionado()) selecionado = null;
  renderizar();
}

// ======================================================================
// Renderização
// ======================================================================

function renderizar() {
  const atual = slideAtual();
  const tituloInput = $("#titulo-apresentacao");
  if (document.activeElement !== tituloInput) tituloInput.value = estado.titulo || "";
  document.title = `${estado.titulo || "Apresentação"} — Construtor de Apresentações`;

  renderizarMiniaturas();

  $("#vazio").hidden = !!atual;
  $("#slide-editor").hidden = !atual;
  if (atual) desenharSlide($("#slide-editor"), atual, true);

  // navegação
  $("#nav-pos").textContent = atual ? `Slide ${estado.posicao_atual + 1} de ${estado.qtd_slides}` : "Lista vazia";
  $("#nav-anterior").disabled = $("#nav-primeiro").disabled = !atual || !atual.ant;
  $("#nav-proximo").disabled = $("#nav-ultimo").disabled = !atual || !atual.prox;
  for (const id of ["#btn-add-texto", "#btn-add-imagem", "#btn-duplicar", "#btn-remover-slide", "#btn-apresentar"]) {
    $(id).disabled = !atual;
  }

  renderizarPropriedades(atual);
  renderizarEstrutura(atual);
  if (!$("#modo-apresentacao").hidden) renderizarShow();
}

/** Desenha um slide (editor, miniatura ou modo apresentação). */
function desenharSlide(div, slide, editavel) {
  div.innerHTML = "";
  div.style.background = slide.cor_fundo;
  // A ordem da lista é a ordem das camadas: o último nó fica por cima.
  for (const e of slide.elementos) {
    const el = document.createElement("div");
    el.className = "elem";
    el.dataset.id = e.id;
    el.style.left = `${e.x}%`;
    el.style.top = `${e.y}%`;
    el.style.width = `${e.largura}%`;
    el.style.height = `${e.altura}%`;
    el.style.setProperty("--fs", e.fonte);
    el.style.color = e.cor;
    if (e.tipo === "imagem") {
      const img = document.createElement("img");
      img.src = e.conteudo;
      img.alt = "";
      el.appendChild(img);
    } else {
      const span = document.createElement("span");
      span.textContent = e.conteudo;
      el.appendChild(span);
    }
    if (editavel) {
      if (e.id === selecionado) el.classList.add("selecionado");
      const alca = document.createElement("div");
      alca.className = "alca";
      el.appendChild(alca);
      el.addEventListener("pointerdown", (ev) => iniciarArraste(ev, e, el, div, ev.target === alca));
      el.addEventListener("dblclick", () => $("#p-conteudo").focus());
    }
    div.appendChild(el);
  }
}

function renderizarMiniaturas() {
  const lista = $("#miniaturas");
  lista.innerHTML = "";
  for (const s of estado.slides) {
    const li = document.createElement("li");
    li.className = "mini" + (s.id === estado.atual_id ? " ativa" : "");
    li.draggable = true;
    li.dataset.id = s.id;
    li.dataset.posicao = s.posicao;

    const num = document.createElement("span");
    num.className = "mini-num";
    num.textContent = s.posicao + 1;
    const miniatura = document.createElement("div");
    miniatura.className = "slide";
    desenharSlide(miniatura, s, false);
    const titulo = document.createElement("div");
    titulo.className = "mini-titulo";
    titulo.textContent = s.titulo;
    const botoes = document.createElement("div");
    botoes.className = "mini-botoes";
    botoes.innerHTML = `<button class="btn" data-d="-1" title="Mover para cima">▲</button>
                        <button class="btn" data-d="1" title="Mover para baixo">▼</button>`;
    botoes.querySelectorAll("button").forEach((b) => {
      b.disabled = (b.dataset.d === "-1" && !s.ant) || (b.dataset.d === "1" && !s.prox);
      b.addEventListener("click", (ev) => {
        ev.stopPropagation();
        api("POST", `/api/slides/${s.id}/mover`, { posicao: s.posicao + Number(b.dataset.d) });
      });
    });

    li.append(num, miniatura, titulo, botoes);
    li.addEventListener("click", () => selecionarSlide(s.id));
    configurarArrasteMiniatura(li);
    lista.appendChild(li);
  }
}

function renderizarPropriedades(atual) {
  const elem = elementoSelecionado();
  $("#props-slide").hidden = !!elem;
  $("#props-elemento").hidden = !elem;

  const definir = (sel, valor) => {
    const campo = $(sel);
    if (document.activeElement !== campo) campo.value = valor;
  };

  if (!elem) {
    definir("#p-slide-titulo", atual ? atual.titulo : "");
    definir("#p-slide-cor", atual ? atual.cor_fundo : "#ffffff");
    $("#p-slide-titulo").disabled = $("#p-slide-cor").disabled = !atual;
    return;
  }
  const ehImagem = elem.tipo === "imagem";
  $("#p-elem-titulo").textContent = `${ehImagem ? "Imagem" : "Texto"} #${elem.id} — camada ${elem.indice + 1} de ${atual.qtd_elementos}`;
  $("#lbl-conteudo").firstChild.textContent = ehImagem ? "URL da imagem" : "Texto";
  $("#p-conteudo").rows = ehImagem ? 2 : 5;
  $("#grupo-texto").hidden = ehImagem;
  definir("#p-conteudo", elem.conteudo);
  definir("#p-x", elem.x);
  definir("#p-y", elem.y);
  definir("#p-largura", elem.largura);
  definir("#p-altura", elem.altura);
  definir("#p-fonte", elem.fonte);
  definir("#p-cor", elem.cor);
  $("#btn-tras").disabled = elem.indice === 0;
  $("#btn-frente").disabled = elem.indice === atual.qtd_elementos - 1;
}

// ----------------------------------------------------------------------
// Visualização da memória
// ----------------------------------------------------------------------

function criarNo({ cabecalho, campos, rotulos = [], classes = [], aoClicar }) {
  const no = document.createElement("div");
  no.className = ["no", ...classes].join(" ");
  if (rotulos.length) {
    const r = document.createElement("div");
    r.className = "no-rotulos";
    for (const rotulo of rotulos) {
      const span = document.createElement("span");
      span.className = "rotulo" + (rotulo === "atual" ? " atual" : "");
      span.textContent = rotulo;
      r.appendChild(span);
    }
    no.appendChild(r);
  }
  const cab = document.createElement("div");
  cab.className = "no-cab";
  cab.textContent = cabecalho;
  cab.title = cabecalho;
  const corpo = document.createElement("div");
  corpo.className = "no-campos";
  for (const [nome, valor] of campos) {
    const a = document.createElement("span");
    a.textContent = nome;
    const b = document.createElement("span");
    b.textContent = valor ?? "NULL";
    corpo.append(a, b);
  }
  no.append(cab, corpo);
  if (aoClicar) no.addEventListener("click", aoClicar);
  return no;
}

function simbolo(texto, classe) {
  const span = document.createElement("span");
  span.className = classe;
  span.textContent = texto;
  return span;
}

function renderizarEstrutura(atual) {
  const novos = new Set();
  const marcarNovo = (end) => {
    novos.add(end);
    return enderecosVistos && !enderecosVistos.has(end) ? ["novo"] : [];
  };

  $("#resumo").innerHTML =
    `qtd_slides = <b>${estado.qtd_slides}</b> · inicio = <b>${estado.inicio ?? "NULL"}</b> · ` +
    `fim = <b>${estado.fim ?? "NULL"}</b> · atual = <b>${estado.atual ?? "NULL"}</b> · ` +
    `sizeof(Slide) = ${estado.sizeof_slide} B · sizeof(Elemento) = ${estado.sizeof_elemento} B`;

  // lista dupla de slides
  const lista = $("#lista-slides");
  lista.innerHTML = "";
  if (!estado.slides.length) {
    lista.appendChild(simbolo("inicio = fim = atual = NULL (lista vazia)", "lista-vazia"));
  } else {
    lista.appendChild(simbolo("NULL", "nulo"));
    lista.appendChild(simbolo("←", "ligacao"));
    estado.slides.forEach((s, i) => {
      const rotulos = [];
      if (s.endereco === estado.inicio) rotulos.push("inicio");
      if (s.endereco === estado.atual) rotulos.push("atual");
      if (s.endereco === estado.fim) rotulos.push("fim");
      lista.appendChild(criarNo({
        cabecalho: `#${s.id} ${s.titulo}`,
        campos: [["end", s.endereco], ["ant", s.ant], ["prox", s.prox], ["elementos", s.cabeca_elementos], ["qtd", String(s.qtd_elementos)]],
        rotulos,
        classes: [...(s.id === estado.atual_id ? ["atual"] : []), ...marcarNovo(s.endereco)],
        aoClicar: () => selecionarSlide(s.id),
      }));
      lista.appendChild(simbolo(i < estado.slides.length - 1 ? "⇄" : "→", "ligacao"));
    });
    lista.appendChild(simbolo("NULL", "nulo"));
    const noAtual = lista.querySelector(".no.atual");
    if (noAtual) {
      // rola só o painel da lista (horizontalmente) para mostrar o nó atual
      const esq = noAtual.offsetLeft; // .lista-mem é position: relative
      if (esq < lista.scrollLeft || esq + noAtual.offsetWidth > lista.scrollLeft + lista.clientWidth) {
        lista.scrollLeft = esq - lista.clientWidth / 2 + noAtual.offsetWidth / 2;
      }
    }
  }

  // lista simples de elementos do slide atual
  const listaElem = $("#lista-elementos");
  listaElem.innerHTML = "";
  $("#titulo-lista-elem").textContent = atual
    ? `Lista simplesmente encadeada de elementos do slide #${atual.id} (fundo → frente)`
    : "Lista simplesmente encadeada de elementos";
  if (!atual) {
    listaElem.appendChild(simbolo("nenhum slide atual", "lista-vazia"));
  } else {
    listaElem.appendChild(simbolo("slide->elementos", "cabeca"));
    listaElem.appendChild(simbolo("→", "ligacao"));
    atual.elementos.forEach((e) => {
      const resumo = e.conteudo.replace(/\s+/g, " ");
      listaElem.appendChild(criarNo({
        cabecalho: `#${e.id} ${e.tipo}: ${resumo.length > 22 ? resumo.slice(0, 22) + "…" : resumo}`,
        campos: [["end", e.endereco], ["prox", e.prox], ["camada", String(e.indice + 1)]],
        classes: [...(e.id === selecionado ? ["atual"] : []), ...marcarNovo(e.endereco)],
        aoClicar: () => { selecionado = e.id; renderizar(); },
      }));
      listaElem.appendChild(simbolo("→", "ligacao"));
    });
    listaElem.appendChild(simbolo("NULL", "nulo"));
  }
  enderecosVistos = novos;
}

// ----------------------------------------------------------------------
// Log
// ----------------------------------------------------------------------

function registrarLog(mensagem, ok) {
  if (!mensagem) return;
  const hora = new Date().toLocaleTimeString("pt-BR");
  historico.unshift({ hora, mensagem: (ok ? "" : "✗ ") + mensagem });
  historico.length = Math.min(historico.length, 80);
  const log = $("#log");
  log.innerHTML = "";
  for (const item of historico) {
    const li = document.createElement("li");
    li.innerHTML = `<span class="hora"></span>`;
    li.firstChild.textContent = item.hora;
    li.appendChild(document.createTextNode(item.mensagem));
    log.appendChild(li);
  }
}

let toastTimer = null;
function toast(texto) {
  const t = $("#toast");
  t.textContent = texto;
  t.hidden = false;
  clearTimeout(toastTimer);
  toastTimer = setTimeout(() => (t.hidden = true), 2600);
}

// ======================================================================
// Ações
// ======================================================================

function selecionarSlide(id) {
  if (estado && id === estado.atual_id) return;
  selecionado = null;
  api("POST", `/api/slides/${id}/selecionar`);
}

const navegar = (acao) => api("POST", `/api/navegar/${acao}`);

async function novoSlide() {
  const pos = estado.posicao_atual + 1; // insere logo depois do atual (como no PowerPoint)
  const r = await api("POST", "/api/slides", { posicao: pos, titulo: `Slide ${estado.qtd_slides + 1}` });
  if (r.ok) {
    await api("POST", `/api/slides/${r.resultado}/elementos`, {
      tipo: "texto", conteudo: "Clique para editar o título", x: 6, y: 8, largura: 88, altura: 16, fonte: 40,
    });
    selecionado = null;
    renderizar();
  }
}

async function adicionarElemento(tipo, conteudo, geometria) {
  const atual = slideAtual();
  if (!atual) return;
  const r = await api("POST", `/api/slides/${atual.id}/elementos`, { tipo, conteudo, ...geometria });
  if (r.ok) {
    selecionado = r.resultado;
    renderizar();
  }
}

function editarElemento(campos) {
  const atual = slideAtual();
  const elem = elementoSelecionado();
  if (!atual || !elem) return;
  return api("PATCH", `/api/slides/${atual.id}/elementos/${elem.id}`, campos);
}

// ----- arrastar / redimensionar elementos no editor -----

function iniciarArraste(ev, elem, el, palco, redimensionar) {
  if (ev.button !== 0) return;
  ev.preventDefault();
  if (selecionado !== elem.id) {
    selecionado = elem.id;
    palco.querySelectorAll(".elem.selecionado").forEach((n) => n.classList.remove("selecionado"));
    el.classList.add("selecionado");
    renderizarPropriedades(slideAtual());
    renderizarEstrutura(slideAtual());
  }
  const rect = palco.getBoundingClientRect();
  const inicio = { x: ev.clientX, y: ev.clientY };
  let novo = { x: elem.x, y: elem.y, largura: elem.largura, altura: elem.altura };
  let moveu = false;
  el.setPointerCapture(ev.pointerId);

  const mover = (e) => {
    const dx = ((e.clientX - inicio.x) / rect.width) * 100;
    const dy = ((e.clientY - inicio.y) / rect.height) * 100;
    if (Math.abs(dx) + Math.abs(dy) > 0.3) moveu = true;
    if (redimensionar) {
      novo.largura = Math.max(2, Math.min(100 - elem.x, elem.largura + dx));
      novo.altura = Math.max(2, Math.min(100 - elem.y, elem.altura + dy));
      el.style.width = `${novo.largura}%`;
      el.style.height = `${novo.altura}%`;
    } else {
      novo.x = Math.max(0, Math.min(100 - elem.largura, elem.x + dx));
      novo.y = Math.max(0, Math.min(100 - elem.altura, elem.y + dy));
      el.style.left = `${novo.x}%`;
      el.style.top = `${novo.y}%`;
    }
  };
  const soltar = () => {
    el.removeEventListener("pointermove", mover);
    el.removeEventListener("pointerup", soltar);
    if (moveu) editarElemento(novo);
  };
  el.addEventListener("pointermove", mover);
  el.addEventListener("pointerup", soltar);
}

// ----- arrastar miniaturas para reordenar a lista -----

let arrastandoId = null;

function configurarArrasteMiniatura(li) {
  li.addEventListener("dragstart", (ev) => {
    arrastandoId = Number(li.dataset.id);
    li.classList.add("arrastando");
    ev.dataTransfer.effectAllowed = "move";
  });
  li.addEventListener("dragend", () => {
    arrastandoId = null;
    document.querySelectorAll(".mini").forEach((m) => m.classList.remove("arrastando", "alvo-antes", "alvo-depois"));
  });
  li.addEventListener("dragover", (ev) => {
    if (arrastandoId === null) return;
    ev.preventDefault();
    const r = li.getBoundingClientRect();
    const antes = ev.clientY < r.top + r.height / 2;
    li.classList.toggle("alvo-antes", antes);
    li.classList.toggle("alvo-depois", !antes);
  });
  li.addEventListener("dragleave", () => li.classList.remove("alvo-antes", "alvo-depois"));
  li.addEventListener("drop", (ev) => {
    ev.preventDefault();
    if (arrastandoId === null) return;
    const origem = estado.slides.find((s) => s.id === arrastandoId).posicao;
    let destino = Number(li.dataset.posicao) + (li.classList.contains("alvo-antes") ? 0 : 1);
    if (origem < destino) destino -= 1; // o nó sai da lista antes de ser reencadeado
    if (destino !== origem) api("POST", `/api/slides/${arrastandoId}/mover`, { posicao: destino });
  });
}

// ----- modo apresentação -----

function renderizarShow() {
  const atual = slideAtual();
  if (!atual) return sairApresentacao();
  desenharSlide($("#slide-show"), atual, false);
  $("#show-pos").textContent = `${estado.posicao_atual + 1} / ${estado.qtd_slides}`;
}

function apresentar() {
  if (!slideAtual()) return;
  $("#modo-apresentacao").hidden = false;
  renderizarShow();
  const tela = $("#modo-apresentacao");
  if (tela.requestFullscreen) tela.requestFullscreen().catch(() => {});
}

function sairApresentacao() {
  $("#modo-apresentacao").hidden = true;
  if (document.fullscreenElement) document.exitFullscreen().catch(() => {});
}

// ======================================================================
// Eventos
// ======================================================================

function debounce(fn, ms) {
  let t = null;
  return (...args) => {
    clearTimeout(t);
    t = setTimeout(() => fn(...args), ms);
  };
}

function ligarEventos() {
  $("#btn-novo-slide").addEventListener("click", novoSlide);
  $("#btn-duplicar").addEventListener("click", () => api("POST", `/api/slides/${estado.atual_id}/duplicar`));
  $("#btn-remover-slide").addEventListener("click", () => {
    const atual = slideAtual();
    if (atual && confirm(`Remover o slide "${atual.titulo}"? O nó será liberado com free().`)) {
      selecionado = null;
      api("DELETE", `/api/slides/${atual.id}`);
    }
  });
  $("#btn-exemplo").addEventListener("click", () => {
    if (confirm("Descartar a apresentação atual e carregar o exemplo?")) api("POST", "/api/reiniciar", {});
  });
  $("#btn-nova").addEventListener("click", () => {
    if (confirm("Descartar a apresentação atual e começar uma vazia?")) api("POST", "/api/reiniciar", { vazia: true });
  });
  $("#btn-apresentar").addEventListener("click", apresentar);

  $("#nav-primeiro").addEventListener("click", () => navegar("primeiro"));
  $("#nav-anterior").addEventListener("click", () => navegar("anterior"));
  $("#nav-proximo").addEventListener("click", () => navegar("proximo"));
  $("#nav-ultimo").addEventListener("click", () => navegar("ultimo"));

  $("#titulo-apresentacao").addEventListener("change", (ev) => api("POST", "/api/titulo", { titulo: ev.target.value }));

  // propriedades do slide
  $("#p-slide-titulo").addEventListener("change", (ev) =>
    api("PATCH", `/api/slides/${estado.atual_id}`, { titulo: ev.target.value }));
  $("#p-slide-cor").addEventListener("change", (ev) =>
    api("PATCH", `/api/slides/${estado.atual_id}`, { cor_fundo: ev.target.value }));

  // propriedades do elemento
  $("#p-conteudo").addEventListener("input", debounce((ev) => editarElemento({ conteudo: ev.target.value }), 350));
  for (const campo of ["x", "y", "largura", "altura", "fonte"]) {
    $(`#p-${campo}`).addEventListener("change", (ev) => editarElemento({ [campo]: ev.target.value }));
  }
  $("#p-cor").addEventListener("change", (ev) => editarElemento({ cor: ev.target.value }));
  const camada = (delta) =>
    api("POST", `/api/slides/${estado.atual_id}/elementos/${selecionado}/camada`, { delta });
  $("#btn-frente").addEventListener("click", () => camada(1));
  $("#btn-tras").addEventListener("click", () => camada(-1));
  $("#btn-remover-elem").addEventListener("click", removerElementoSelecionado);
  $("#btn-desselecionar").addEventListener("click", () => { selecionado = null; renderizar(); });

  // clicar no fundo do slide desmarca o elemento
  $("#slide-editor").addEventListener("pointerdown", (ev) => {
    if (ev.target.id === "slide-editor" && selecionado !== null) {
      selecionado = null;
      renderizar();
    }
  });

  // adicionar texto / imagem
  $("#btn-add-texto").addEventListener("click", () =>
    adicionarElemento("texto", "Novo texto", { x: 20, y: 40, largura: 60, altura: 14, fonte: 28 }));
  $("#btn-add-imagem").addEventListener("click", () => {
    $("#img-arquivo").value = "";
    $("#img-url").value = "";
    $("#dlg-imagem").showModal();
  });
  $("#dlg-imagem").addEventListener("close", inserirImagem);

  // modo apresentação: clique avança
  $("#modo-apresentacao").addEventListener("click", () => navegar("proximo"));
  document.addEventListener("fullscreenchange", () => {
    if (!document.fullscreenElement && !$("#modo-apresentacao").hidden) sairApresentacao();
  });

  document.addEventListener("keydown", teclado);
}

async function inserirImagem() {
  if ($("#dlg-imagem").returnValue !== "ok") return;
  let url = $("#img-url").value.trim();
  const arquivo = $("#img-arquivo").files[0];
  if (arquivo) {
    const form = new FormData();
    form.append("imagem", arquivo);
    const resp = await fetch("/api/upload", { method: "POST", body: form });
    const dados = await resp.json().catch(() => ({ ok: false }));
    if (!dados.ok) return toast(dados.erro || "Falha no envio da imagem.");
    url = dados.url;
  }
  if (!url) return toast("Escolha um arquivo ou informe uma URL.");
  adicionarElemento("imagem", url, { x: 25, y: 20, largura: 50, altura: 60 });
}

function removerElementoSelecionado() {
  const atual = slideAtual();
  if (!atual || selecionado === null) return;
  const id = selecionado;
  selecionado = null;
  api("DELETE", `/api/slides/${atual.id}/elementos/${id}`);
}

function teclado(ev) {
  const emApresentacao = !$("#modo-apresentacao").hidden;
  const digitando = ["INPUT", "TEXTAREA"].includes(document.activeElement.tagName) || $("#dlg-imagem").open;
  if (digitando && !emApresentacao) return;

  if (["ArrowRight", "PageDown"].includes(ev.key) || (emApresentacao && [" ", "Enter"].includes(ev.key))) {
    ev.preventDefault();
    navegar("proximo");
  } else if (["ArrowLeft", "PageUp"].includes(ev.key)) {
    ev.preventDefault();
    navegar("anterior");
  } else if (ev.key === "Home") {
    navegar("primeiro");
  } else if (ev.key === "End") {
    navegar("ultimo");
  } else if (ev.key === "Escape" && emApresentacao) {
    sairApresentacao();
  } else if (ev.key === "Delete" && !emApresentacao && selecionado !== null) {
    removerElementoSelecionado();
  } else if (ev.key === "F5") {
    ev.preventDefault();
    apresentar();
  }
}

// ======================================================================
// Início
// ======================================================================

ligarEventos();
api("GET", "/api/estado").then((d) => registrarLog(d.estado.mensagem, true));
