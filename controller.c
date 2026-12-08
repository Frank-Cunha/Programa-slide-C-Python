/**
 * @file controller.c
 * @brief CONTROLLER - Recebe os comandos da View, aciona o Model e devolve
 *        o estado da estrutura em JSON (incluindo os endereços de memória
 *        reais de cada nó, para que a View desenhe a lista encadeada).
 */
#include "controller.h"
#include "apresentacao.h"

#include <stdarg.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAX_CONTEUDO 4000

/* ==================== Estado do Controller ==================== */

static Apresentacao *g_ap = NULL;   /* apresentação aberta              */
static char g_msg[512] = "";        /* descrição da última operação     */

/** Buffer de texto que cresce dinamicamente (usado para montar o JSON). */
typedef struct {
    char *dados;
    size_t tam;
    size_t cap;
} Buffer;

static Buffer g_json = {NULL, 0, 0};

static void msg(const char *formato, ...)
{
    va_list args;
    va_start(args, formato);
    vsnprintf(g_msg, sizeof(g_msg), formato, args);
    va_end(args);
}

/** Converte um ponteiro em número para exibir "0x..." de forma portável. */
static unsigned long long end(const void *p)
{
    return (unsigned long long)(uintptr_t)p;
}

/* ==================== Buffer / JSON ==================== */

static int buf_garantir(Buffer *b, size_t extra)
{
    if (b->tam + extra + 1 > b->cap) {
        size_t nova = b->cap ? b->cap : 1024;
        char *p;
        while (b->tam + extra + 1 > nova)
            nova *= 2;
        p = (char *)realloc(b->dados, nova);
        if (p == NULL)
            return 0;
        b->dados = p;
        b->cap = nova;
    }
    return 1;
}

static void buf_add(Buffer *b, const char *texto)
{
    size_t n = strlen(texto);
    if (!buf_garantir(b, n))
        return;
    memcpy(b->dados + b->tam, texto, n + 1);
    b->tam += n;
}

static void buf_addf(Buffer *b, const char *formato, ...)
{
    char tmp[256];
    va_list args;
    va_start(args, formato);
    vsnprintf(tmp, sizeof(tmp), formato, args);
    va_end(args);
    buf_add(b, tmp);
}

/** Escreve uma string JSON entre aspas, escapando os caracteres especiais. */
static void buf_add_str(Buffer *b, const char *s)
{
    char tmp[8];
    buf_add(b, "\"");
    for (; s != NULL && *s; s++) {
        unsigned char c = (unsigned char)*s;
        if (c == '"')
            buf_add(b, "\\\"");
        else if (c == '\\')
            buf_add(b, "\\\\");
        else if (c == '\n')
            buf_add(b, "\\n");
        else if (c == '\r')
            buf_add(b, "\\r");
        else if (c == '\t')
            buf_add(b, "\\t");
        else if (c < 0x20) {
            snprintf(tmp, sizeof(tmp), "\\u%04x", c);
            buf_add(b, tmp);
        } else {
            tmp[0] = (char)c;
            tmp[1] = '\0';
            buf_add(b, tmp);
        }
    }
    buf_add(b, "\"");
}

/** Escreve um endereço como string "0x..." ou null. */
static void buf_add_ptr(Buffer *b, const void *p)
{
    if (p == NULL)
        buf_add(b, "null");
    else
        buf_addf(b, "\"0x%llx\"", end(p));
}

/* ==================== Validação ==================== */

static int tem_apresentacao(void)
{
    if (g_ap != NULL)
        return 1;
    msg("Nenhuma apresentação aberta.");
    return 0;
}

static Slide *achar_slide(int id)
{
    Slide *s;
    if (!tem_apresentacao())
        return NULL;
    s = slide_buscar(g_ap, id);
    if (s == NULL)
        msg("Slide #%d não existe na lista.", id);
    return s;
}

static Elemento *achar_elemento(Slide *s, int id)
{
    Elemento *e = elemento_buscar(s, id);
    if (e == NULL)
        msg("Elemento #%d não existe no slide #%d.", id, s->id);
    return e;
}

static int conteudo_ok(const char *c)
{
    if (c != NULL && strlen(c) > MAX_CONTEUDO) {
        msg("Conteúdo muito grande (máximo %d caracteres).", MAX_CONTEUDO);
        return 0;
    }
    return 1;
}

/* ==================== Ciclo de vida ==================== */

API int ctrl_iniciar(const char *titulo)
{
    apresentacao_liberar(g_ap);
    g_ap = apresentacao_criar(titulo);
    if (g_ap == NULL) {
        msg("Falha de memória ao criar a apresentação.");
        return 0;
    }
    msg("Apresentação criada: inicio = fim = atual = NULL (lista vazia).");
    return 1;
}

/** Atalho para adicionar texto já com cor definida (usado no exemplo). */
static void texto(Slide *s, const char *t, int x, int y, int w, int h, int fonte, const char *cor)
{
    Elemento *e = elemento_adicionar(g_ap, s, ELEMENTO_TEXTO, t, x, y, w, h, fonte);
    if (e != NULL)
        elemento_definir_cor(e, cor);
}

API int ctrl_carregar_exemplo(void)
{
    Slide *s;

    if (!ctrl_iniciar("Construtor de Apresentações — Demo"))
        return 0;

    s = slide_inserir_fim(g_ap, "Capa");
    if (s == NULL)
        return 0;
    slide_definir_cor(s, "#1e3a5f");
    texto(s, "Construtor de Apresentações", 8, 28, 84, 18, 58, "#ffffff");
    texto(s, "Lista duplamente encadeada em C + interface em Python", 8, 50, 84, 12, 26, "#cfe0f5");
    texto(s, "Estrutura de Dados — 2026", 8, 80, 60, 8, 18, "#8fb3dc");

    s = slide_inserir_fim(g_ap, "Por que lista dupla?");
    slide_definir_cor(s, "#ffffff");
    texto(s, "Por que uma lista duplamente encadeada?", 6, 7, 88, 14, 40, "#1e3a5f");
    texto(s, "• Avançar:  atual = atual->prox   →  O(1)\n"
             "• Retroceder:  atual = atual->ant   →  O(1)\n"
             "• Reordenar: só religa ponteiros, nenhum dado é copiado\n"
             "• Inserir/remover no meio sem deslocar um vetor",
          8, 28, 84, 56, 26, "#333333");

    s = slide_inserir_fim(g_ap, "Slides na memória");
    slide_definir_cor(s, "#f4f7fb");
    texto(s, "Como os slides ficam na memória", 6, 6, 88, 13, 38, "#1e3a5f");
    elemento_adicionar(g_ap, s, ELEMENTO_IMAGEM, "/static/img/lista_dupla.svg", 6, 26, 88, 54, 0);
    texto(s, "Cada nó guarda ponteiros para o anterior e o próximo.", 6, 84, 88, 8, 20, "#555555");

    s = slide_inserir_fim(g_ap, "Elementos do slide");
    slide_definir_cor(s, "#fffaf0");
    texto(s, "Elementos = lista simplesmente encadeada", 6, 7, 88, 13, 36, "#9a3412");
    texto(s, "slide->elementos → [Título] → [Texto] → [Imagem] → NULL\n\n"
             "A ordem na lista é a ordem das camadas:\n"
             "o primeiro nó é desenhado no fundo e o último na frente.\n"
             "\"Trazer para frente\" move o nó uma posição na lista.",
          8, 28, 84, 56, 24, "#333333");

    s = slide_inserir_fim(g_ap, "Encerramento");
    slide_definir_cor(s, "#0f766e");
    texto(s, "Obrigado!", 30, 30, 50, 22, 80, "#ffffff");
    texto(s, "Perguntas?", 38, 58, 40, 12, 32, "#ccfbf1");

    apresentacao_ir_primeiro(g_ap);
    msg("Exemplo carregado: %d slides encadeados (inicio=0x%llx, fim=0x%llx).",
        g_ap->qtd_slides, end(g_ap->inicio), end(g_ap->fim));
    return 1;
}

API void ctrl_finalizar(void)
{
    apresentacao_liberar(g_ap);
    g_ap = NULL;
    free(g_json.dados);
    g_json.dados = NULL;
    g_json.tam = g_json.cap = 0;
    msg("Memória liberada.");
}

API int ctrl_definir_titulo(const char *titulo)
{
    if (!tem_apresentacao() || titulo == NULL || !conteudo_ok(titulo))
        return 0;
    if (!apresentacao_definir_titulo(g_ap, titulo)) {
        msg("Falha de memória.");
        return 0;
    }
    msg("Título da apresentação alterado.");
    return 1;
}

/* ==================== Slides ==================== */

API int ctrl_slide_inserir(int pos, const char *titulo)
{
    Slide *s;
    if (!tem_apresentacao() || !conteudo_ok(titulo))
        return -1;
    s = slide_inserir(g_ap, pos, titulo != NULL && *titulo ? titulo : "Novo slide");
    if (s == NULL) {
        msg("Falha de memória ao inserir slide.");
        return -1;
    }
    g_ap->atual = s;
    msg("slide_inserir(): nó #%d alocado em 0x%llx na posição %d (ant=0x%llx, prox=0x%llx).",
        s->id, end(s), slide_posicao(g_ap, s->id) + 1, end(s->ant), end(s->prox));
    return s->id;
}

API int ctrl_slide_remover(int id)
{
    Slide *s = achar_slide(id);
    Slide *ant, *prox;
    if (s == NULL)
        return 0;
    ant = s->ant;
    prox = s->prox;
    slide_remover(g_ap, id);
    msg("slide_remover(): nó #%d liberado com free(); vizinhos religados (0x%llx <-> 0x%llx).",
        id, end(ant), end(prox));
    return 1;
}

API int ctrl_slide_duplicar(int id)
{
    Slide *copia;
    if (achar_slide(id) == NULL)
        return -1;
    copia = slide_duplicar(g_ap, id);
    if (copia == NULL) {
        msg("Falha de memória ao duplicar.");
        return -1;
    }
    g_ap->atual = copia;
    msg("slide_duplicar(): cópia profunda do #%d criada como #%d (%d elementos copiados).",
        id, copia->id, copia->qtd_elementos);
    return copia->id;
}

API int ctrl_slide_mover(int id, int nova_pos)
{
    int antes;
    if (achar_slide(id) == NULL)
        return 0;
    antes = slide_posicao(g_ap, id);
    if (!slide_mover(g_ap, id, nova_pos)) {
        msg("Slide #%d já está na posição %d.", id, antes + 1);
        return 0;
    }
    msg("slide_mover(): nó #%d desencadeado da posição %d e reencadeado na %d — só ponteiros mudaram.",
        id, antes + 1, slide_posicao(g_ap, id) + 1);
    return 1;
}

API int ctrl_slide_editar(int id, const char *titulo, const char *cor_fundo)
{
    Slide *s = achar_slide(id);
    if (s == NULL || !conteudo_ok(titulo))
        return 0;
    if (titulo != NULL && !slide_definir_titulo(s, titulo)) {
        msg("Falha de memória.");
        return 0;
    }
    if (cor_fundo != NULL && !slide_definir_cor(s, cor_fundo)) {
        msg("Cor inválida: use o formato #rrggbb.");
        return 0;
    }
    msg("Slide #%d atualizado.", id);
    return 1;
}

/* ==================== Navegação ==================== */

API int ctrl_avancar(void)
{
    if (!tem_apresentacao())
        return 0;
    if (apresentacao_vazia(g_ap)) {
        msg("Lista vazia: atual == NULL.");
        return 0;
    }
    if (!apresentacao_avancar(g_ap)) {
        msg("Fim da lista: atual->prox == NULL.");
        return 0;
    }
    msg("apresentacao_avancar(): atual = atual->prox → slide #%d (0x%llx).",
        g_ap->atual->id, end(g_ap->atual));
    return 1;
}

API int ctrl_retroceder(void)
{
    if (!tem_apresentacao())
        return 0;
    if (apresentacao_vazia(g_ap)) {
        msg("Lista vazia: atual == NULL.");
        return 0;
    }
    if (!apresentacao_retroceder(g_ap)) {
        msg("Início da lista: atual->ant == NULL.");
        return 0;
    }
    msg("apresentacao_retroceder(): atual = atual->ant → slide #%d (0x%llx).",
        g_ap->atual->id, end(g_ap->atual));
    return 1;
}

API int ctrl_ir_primeiro(void)
{
    if (!tem_apresentacao() || !apresentacao_ir_primeiro(g_ap)) {
        msg("Lista vazia.");
        return 0;
    }
    msg("atual = inicio → slide #%d.", g_ap->atual->id);
    return 1;
}

API int ctrl_ir_ultimo(void)
{
    if (!tem_apresentacao() || !apresentacao_ir_ultimo(g_ap)) {
        msg("Lista vazia.");
        return 0;
    }
    msg("atual = fim → slide #%d.", g_ap->atual->id);
    return 1;
}

API int ctrl_ir_para(int id)
{
    if (achar_slide(id) == NULL)
        return 0;
    apresentacao_ir_para(g_ap, id);
    msg("atual = slide #%d (0x%llx).", id, end(g_ap->atual));
    return 1;
}

/* ==================== Elementos ==================== */

API int ctrl_elemento_adicionar(int slide_id, int tipo, const char *conteudo,
                                int x, int y, int largura, int altura, int fonte)
{
    Slide *s = achar_slide(slide_id);
    Elemento *e;
    if (s == NULL || !conteudo_ok(conteudo))
        return -1;
    e = elemento_adicionar(g_ap, s, tipo == 1 ? ELEMENTO_IMAGEM : ELEMENTO_TEXTO,
                           conteudo, x, y, largura, altura, fonte);
    if (e == NULL) {
        msg("Falha de memória ao adicionar elemento.");
        return -1;
    }
    msg("elemento_adicionar(): %s #%d alocado em 0x%llx no fim da lista do slide #%d.",
        e->tipo == ELEMENTO_IMAGEM ? "imagem" : "texto", e->id, end(e), slide_id);
    return e->id;
}

API int ctrl_elemento_editar(int slide_id, int elem_id, const char *conteudo,
                             int x, int y, int largura, int altura, int fonte,
                             const char *cor)
{
    Slide *s = achar_slide(slide_id);
    Elemento *e;
    if (s == NULL || (e = achar_elemento(s, elem_id)) == NULL || !conteudo_ok(conteudo))
        return 0;

    if (conteudo != NULL && !elemento_definir_conteudo(e, conteudo)) {
        msg("Falha de memória.");
        return 0;
    }
    if (cor != NULL && !elemento_definir_cor(e, cor)) {
        msg("Cor inválida: use o formato #rrggbb.");
        return 0;
    }
    elemento_definir_geometria(e,
                               x >= 0 ? x : e->x,
                               y >= 0 ? y : e->y,
                               largura >= 0 ? largura : e->largura,
                               altura >= 0 ? altura : e->altura);
    if (fonte >= 0)
        elemento_definir_fonte(e, fonte);
    msg("Elemento #%d atualizado (x=%d%%, y=%d%%, %dx%d%%).",
        elem_id, e->x, e->y, e->largura, e->altura);
    return 1;
}

API int ctrl_elemento_remover(int slide_id, int elem_id)
{
    Slide *s = achar_slide(slide_id);
    if (s == NULL || achar_elemento(s, elem_id) == NULL)
        return 0;
    elemento_remover(s, elem_id);
    msg("elemento_remover(): nó #%d liberado; o anterior agora aponta para o seguinte.", elem_id);
    return 1;
}

API int ctrl_elemento_camada(int slide_id, int elem_id, int delta)
{
    Slide *s = achar_slide(slide_id);
    if (s == NULL || achar_elemento(s, elem_id) == NULL)
        return 0;
    if (!elemento_mover_camada(s, elem_id, delta)) {
        msg("Elemento #%d já está na %s.", elem_id, delta > 0 ? "frente" : "camada de trás");
        return 0;
    }
    msg("elemento_mover_camada(): nó #%d religado %s na lista.",
        elem_id, delta > 0 ? "uma posição à frente" : "uma posição atrás");
    return 1;
}

/* ==================== Saída para a View ==================== */

static void json_elemento(Buffer *b, const Elemento *e, int indice)
{
    buf_addf(b, "{\"id\":%d,\"indice\":%d,\"tipo\":\"%s\",\"conteudo\":",
             e->id, indice, e->tipo == ELEMENTO_IMAGEM ? "imagem" : "texto");
    buf_add_str(b, e->conteudo);
    buf_addf(b, ",\"x\":%d,\"y\":%d,\"largura\":%d,\"altura\":%d,\"fonte\":%d,\"cor\":",
             e->x, e->y, e->largura, e->altura, e->tamanho_fonte);
    buf_add_str(b, e->cor);
    buf_add(b, ",\"endereco\":");
    buf_add_ptr(b, e);
    buf_add(b, ",\"prox\":");
    buf_add_ptr(b, e->prox);
    buf_add(b, "}");
}

static void json_slide(Buffer *b, const Slide *s, int pos)
{
    const Elemento *e;
    int i = 0;

    buf_addf(b, "{\"id\":%d,\"posicao\":%d,\"titulo\":", s->id, pos);
    buf_add_str(b, s->titulo);
    buf_add(b, ",\"cor_fundo\":");
    buf_add_str(b, s->cor_fundo);
    buf_add(b, ",\"endereco\":");
    buf_add_ptr(b, s);
    buf_add(b, ",\"ant\":");
    buf_add_ptr(b, s->ant);
    buf_add(b, ",\"prox\":");
    buf_add_ptr(b, s->prox);
    buf_add(b, ",\"cabeca_elementos\":");
    buf_add_ptr(b, s->elementos);
    buf_addf(b, ",\"qtd_elementos\":%d,\"elementos\":[", s->qtd_elementos);
    for (e = s->elementos; e != NULL; e = e->prox, i++) {
        if (i > 0)
            buf_add(b, ",");
        json_elemento(b, e, i);
    }
    buf_add(b, "]}");
}

API const char *ctrl_estado_json(void)
{
    Buffer *b = &g_json;
    const Slide *s;
    int pos = 0;

    b->tam = 0;
    if (!buf_garantir(b, 0))
        return "{\"erro\":\"sem memoria\"}";
    b->dados[0] = '\0';

    if (g_ap == NULL) {
        buf_add(b, "{\"aberta\":false,\"slides\":[],\"mensagem\":");
        buf_add_str(b, g_msg);
        buf_add(b, "}");
        return b->dados;
    }

    buf_add(b, "{\"aberta\":true,\"titulo\":");
    buf_add_str(b, g_ap->titulo);
    buf_addf(b, ",\"qtd_slides\":%d,\"vazia\":%s,\"posicao_atual\":%d",
             g_ap->qtd_slides, apresentacao_vazia(g_ap) ? "true" : "false",
             g_ap->atual ? slide_posicao(g_ap, g_ap->atual->id) : -1);
    buf_addf(b, ",\"atual_id\":%d", g_ap->atual ? g_ap->atual->id : -1);
    buf_add(b, ",\"inicio\":");
    buf_add_ptr(b, g_ap->inicio);
    buf_add(b, ",\"fim\":");
    buf_add_ptr(b, g_ap->fim);
    buf_add(b, ",\"atual\":");
    buf_add_ptr(b, g_ap->atual);
    buf_addf(b, ",\"sizeof_slide\":%u,\"sizeof_elemento\":%u",
             (unsigned)sizeof(Slide), (unsigned)sizeof(Elemento));
    buf_add(b, ",\"mensagem\":");
    buf_add_str(b, g_msg);
    buf_add(b, ",\"slides\":[");
    for (s = g_ap->inicio; s != NULL; s = s->prox, pos++) {
        if (pos > 0)
            buf_add(b, ",");
        json_slide(b, s, pos);
    }
    buf_add(b, "]}");
    return b->dados;
}

API const char *ctrl_mensagem(void)
{
    return g_msg;
}
