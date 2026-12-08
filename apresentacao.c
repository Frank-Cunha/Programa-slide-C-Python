/**
 * @file apresentacao.c
 * @brief MODEL - Implementação da lista duplamente encadeada de slides e da
 *        lista simplesmente encadeada de elementos.
 */
#include "apresentacao.h"

#include <ctype.h>
#include <stdlib.h>
#include <string.h>

/* ==================== Funções auxiliares (privadas) ==================== */

/** Copia uma string para um bloco novo alocado com malloc. */
static char *copiar_texto(const char *texto)
{
    size_t n;
    char *copia;

    if (texto == NULL)
        texto = "";
    n = strlen(texto);
    copia = (char *)malloc(n + 1);
    if (copia != NULL)
        memcpy(copia, texto, n + 1);
    return copia;
}

/** Substitui *destino por uma cópia de texto, liberando o valor antigo. */
static int trocar_texto(char **destino, const char *texto)
{
    char *novo = copiar_texto(texto);
    if (novo == NULL)
        return 0;
    free(*destino);
    *destino = novo;
    return 1;
}

static int limitar(int valor, int minimo, int maximo)
{
    if (valor < minimo)
        return minimo;
    if (valor > maximo)
        return maximo;
    return valor;
}

/** Verifica se a cor está no formato "#rrggbb". */
static int cor_valida(const char *cor)
{
    int i;
    if (cor == NULL || strlen(cor) != 7 || cor[0] != '#')
        return 0;
    for (i = 1; i < 7; i++)
        if (!isxdigit((unsigned char)cor[i]))
            return 0;
    return 1;
}

/** Libera uma lista de elementos inteira. */
static void elementos_liberar(Elemento *e)
{
    while (e != NULL) {
        Elemento *prox = e->prox;
        free(e->conteudo);
        free(e);
        e = prox;
    }
}

/** Libera um nó de slide (e seus elementos). Não mexe nos vizinhos. */
static void slide_liberar_no(Slide *s)
{
    elementos_liberar(s->elementos);
    free(s->titulo);
    free(s);
}

/** Aloca um nó de slide ainda não encadeado. */
static Slide *slide_novo(Apresentacao *ap, const char *titulo)
{
    Slide *s = (Slide *)calloc(1, sizeof(Slide));
    if (s == NULL)
        return NULL;
    s->titulo = copiar_texto(titulo);
    if (s->titulo == NULL) {
        free(s);
        return NULL;
    }
    strcpy(s->cor_fundo, "#ffffff");
    s->id = ap->proximo_id_slide++;
    return s; /* ant, prox e elementos já são NULL (calloc) */
}

/**
 * Encadeia o nó s na posição pos da lista, religando os ponteiros.
 * Não aloca memória: serve tanto para inserir quanto para mover.
 */
static void encadear(Apresentacao *ap, Slide *s, int pos)
{
    if (pos < 0 || pos > ap->qtd_slides)
        pos = ap->qtd_slides;

    if (ap->inicio == NULL) {              /* lista vazia */
        s->ant = s->prox = NULL;
        ap->inicio = ap->fim = s;
    } else if (pos == 0) {                  /* novo início */
        s->ant = NULL;
        s->prox = ap->inicio;
        ap->inicio->ant = s;
        ap->inicio = s;
    } else if (pos == ap->qtd_slides) {     /* novo fim */
        s->prox = NULL;
        s->ant = ap->fim;
        ap->fim->prox = s;
        ap->fim = s;
    } else {                                /* meio: entra antes de ref */
        Slide *ref = slide_buscar_posicao(ap, pos);
        s->prox = ref;
        s->ant = ref->ant;
        ref->ant->prox = s;
        ref->ant = s;
    }
    ap->qtd_slides++;
}

/** Retira o nó s da lista (sem liberar), religando os vizinhos. */
static void desencadear(Apresentacao *ap, Slide *s)
{
    if (s->ant != NULL)
        s->ant->prox = s->prox;
    else
        ap->inicio = s->prox;

    if (s->prox != NULL)
        s->prox->ant = s->ant;
    else
        ap->fim = s->ant;

    s->ant = s->prox = NULL;
    ap->qtd_slides--;
}

/* ==================== Criação / destruição ==================== */

Apresentacao *apresentacao_criar(const char *titulo)
{
    Apresentacao *ap = (Apresentacao *)calloc(1, sizeof(Apresentacao));
    if (ap == NULL)
        return NULL;
    ap->titulo = copiar_texto(titulo != NULL ? titulo : "Apresentação sem título");
    if (ap->titulo == NULL) {
        free(ap);
        return NULL;
    }
    ap->proximo_id_slide = 1;
    ap->proximo_id_elemento = 1;
    return ap; /* inicio, fim e atual começam NULL */
}

void apresentacao_liberar(Apresentacao *ap)
{
    Slide *s;
    if (ap == NULL)
        return;
    s = ap->inicio;
    while (s != NULL) {
        Slide *prox = s->prox;
        slide_liberar_no(s);
        s = prox;
    }
    free(ap->titulo);
    free(ap);
}

int apresentacao_definir_titulo(Apresentacao *ap, const char *titulo)
{
    if (ap == NULL || titulo == NULL)
        return 0;
    return trocar_texto(&ap->titulo, titulo);
}

/* ==================== Consultas ==================== */

int apresentacao_vazia(const Apresentacao *ap)
{
    return ap == NULL || ap->inicio == NULL;
}

int apresentacao_tamanho(const Apresentacao *ap)
{
    return ap == NULL ? 0 : ap->qtd_slides;
}

Slide *apresentacao_atual(const Apresentacao *ap)
{
    return ap == NULL ? NULL : ap->atual;
}

Slide *slide_buscar(const Apresentacao *ap, int id)
{
    Slide *s;
    if (ap == NULL)
        return NULL;
    for (s = ap->inicio; s != NULL; s = s->prox)
        if (s->id == id)
            return s;
    return NULL;
}

Slide *slide_buscar_posicao(const Apresentacao *ap, int pos)
{
    Slide *s;
    int i;
    if (ap == NULL || pos < 0 || pos >= ap->qtd_slides)
        return NULL;

    if (pos < ap->qtd_slides / 2) {          /* mais perto do início */
        s = ap->inicio;
        for (i = 0; i < pos; i++)
            s = s->prox;
    } else {                                 /* mais perto do fim: anda para trás */
        s = ap->fim;
        for (i = ap->qtd_slides - 1; i > pos; i--)
            s = s->ant;
    }
    return s;
}

int slide_posicao(const Apresentacao *ap, int id)
{
    Slide *s;
    int pos = 0;
    if (ap == NULL)
        return -1;
    for (s = ap->inicio; s != NULL; s = s->prox, pos++)
        if (s->id == id)
            return pos;
    return -1;
}

/* ==================== Inserção / remoção de slides ==================== */

Slide *slide_inserir(Apresentacao *ap, int pos, const char *titulo)
{
    Slide *s;
    if (ap == NULL)
        return NULL;
    s = slide_novo(ap, titulo);
    if (s == NULL)
        return NULL;
    encadear(ap, s, pos);
    if (ap->atual == NULL)
        ap->atual = s;
    return s;
}

Slide *slide_inserir_inicio(Apresentacao *ap, const char *titulo)
{
    return slide_inserir(ap, 0, titulo);
}

Slide *slide_inserir_fim(Apresentacao *ap, const char *titulo)
{
    return slide_inserir(ap, -1, titulo);
}

int slide_remover(Apresentacao *ap, int id)
{
    Slide *s = slide_buscar(ap, id);
    if (s == NULL)
        return 0;
    if (ap->atual == s)
        ap->atual = (s->prox != NULL) ? s->prox : s->ant;
    desencadear(ap, s);
    slide_liberar_no(s);
    return 1;
}

Slide *slide_duplicar(Apresentacao *ap, int id)
{
    Slide *orig = slide_buscar(ap, id);
    Slide *copia;
    Elemento *e;
    size_t n;
    char *titulo;

    if (orig == NULL)
        return NULL;

    /* título "X (cópia)" montado em memória dinâmica */
    n = strlen(orig->titulo) + sizeof(" (cópia)");
    titulo = (char *)malloc(n);
    if (titulo == NULL)
        return NULL;
    strcpy(titulo, orig->titulo);
    strcat(titulo, " (cópia)");

    copia = slide_inserir(ap, slide_posicao(ap, id) + 1, titulo);
    free(titulo);
    if (copia == NULL)
        return NULL;
    strcpy(copia->cor_fundo, orig->cor_fundo);

    /* copia profunda: cada elemento ganha um nó novo, na mesma ordem */
    for (e = orig->elementos; e != NULL; e = e->prox) {
        Elemento *novo = elemento_adicionar(ap, copia, e->tipo, e->conteudo, e->x, e->y,
                                            e->largura, e->altura, e->tamanho_fonte);
        if (novo == NULL)
            break;
        strcpy(novo->cor, e->cor);
    }
    return copia;
}

int slide_mover(Apresentacao *ap, int id, int nova_pos)
{
    Slide *s = slide_buscar(ap, id);
    if (s == NULL)
        return 0;
    nova_pos = limitar(nova_pos, 0, ap->qtd_slides - 1);
    if (slide_posicao(ap, id) == nova_pos)
        return 0;
    /* Retira o nó e o encadeia de novo: só ponteiros são alterados. */
    desencadear(ap, s);
    encadear(ap, s, nova_pos);
    return 1;
}

int slide_definir_titulo(Slide *s, const char *titulo)
{
    if (s == NULL || titulo == NULL)
        return 0;
    return trocar_texto(&s->titulo, titulo);
}

int slide_definir_cor(Slide *s, const char *cor)
{
    if (s == NULL || !cor_valida(cor))
        return 0;
    strcpy(s->cor_fundo, cor);
    return 1;
}

/* ==================== Navegação ==================== */

int apresentacao_avancar(Apresentacao *ap)
{
    if (ap == NULL || ap->atual == NULL || ap->atual->prox == NULL)
        return 0;
    ap->atual = ap->atual->prox;
    return 1;
}

int apresentacao_retroceder(Apresentacao *ap)
{
    if (ap == NULL || ap->atual == NULL || ap->atual->ant == NULL)
        return 0;
    ap->atual = ap->atual->ant;
    return 1;
}

int apresentacao_ir_primeiro(Apresentacao *ap)
{
    if (apresentacao_vazia(ap))
        return 0;
    ap->atual = ap->inicio;
    return 1;
}

int apresentacao_ir_ultimo(Apresentacao *ap)
{
    if (apresentacao_vazia(ap))
        return 0;
    ap->atual = ap->fim;
    return 1;
}

int apresentacao_ir_para(Apresentacao *ap, int id)
{
    Slide *s = slide_buscar(ap, id);
    if (s == NULL)
        return 0;
    ap->atual = s;
    return 1;
}

/* ==================== Elementos (lista simples) ==================== */

Elemento *elemento_adicionar(Apresentacao *ap, Slide *s, TipoElemento tipo,
                             const char *conteudo, int x, int y,
                             int largura, int altura, int tamanho_fonte)
{
    Elemento *e;
    if (ap == NULL || s == NULL)
        return NULL;

    e = (Elemento *)calloc(1, sizeof(Elemento));
    if (e == NULL)
        return NULL;
    e->conteudo = copiar_texto(conteudo);
    if (e->conteudo == NULL) {
        free(e);
        return NULL;
    }
    e->id = ap->proximo_id_elemento++;
    e->tipo = (tipo == ELEMENTO_IMAGEM) ? ELEMENTO_IMAGEM : ELEMENTO_TEXTO;
    strcpy(e->cor, "#222222");
    elemento_definir_geometria(e, x, y, largura, altura);
    elemento_definir_fonte(e, tamanho_fonte);

    /* insere no fim da lista simples (camada mais à frente) */
    if (s->elementos == NULL) {
        s->elementos = e;
    } else {
        Elemento *ultimo = s->elementos;
        while (ultimo->prox != NULL)
            ultimo = ultimo->prox;
        ultimo->prox = e;
    }
    s->qtd_elementos++;
    return e;
}

Elemento *elemento_buscar(const Slide *s, int id)
{
    Elemento *e;
    if (s == NULL)
        return NULL;
    for (e = s->elementos; e != NULL; e = e->prox)
        if (e->id == id)
            return e;
    return NULL;
}

int elemento_remover(Slide *s, int id)
{
    Elemento *ant = NULL, *e;
    if (s == NULL)
        return 0;
    e = s->elementos;
    while (e != NULL && e->id != id) {
        ant = e;
        e = e->prox;
    }
    if (e == NULL)
        return 0;

    if (ant == NULL)
        s->elementos = e->prox;   /* era a cabeça */
    else
        ant->prox = e->prox;      /* "pula" o nó removido */

    free(e->conteudo);
    free(e);
    s->qtd_elementos--;
    return 1;
}

int elemento_definir_conteudo(Elemento *e, const char *conteudo)
{
    if (e == NULL || conteudo == NULL)
        return 0;
    return trocar_texto(&e->conteudo, conteudo);
}

int elemento_definir_geometria(Elemento *e, int x, int y, int largura, int altura)
{
    if (e == NULL)
        return 0;
    e->largura = limitar(largura, 2, 100);
    e->altura = limitar(altura, 2, 100);
    e->x = limitar(x, 0, 100 - e->largura);
    e->y = limitar(y, 0, 100 - e->altura);
    return 1;
}

int elemento_definir_fonte(Elemento *e, int tamanho_fonte)
{
    if (e == NULL)
        return 0;
    e->tamanho_fonte = limitar(tamanho_fonte, 8, 160);
    return 1;
}

int elemento_definir_cor(Elemento *e, const char *cor)
{
    if (e == NULL || !cor_valida(cor))
        return 0;
    strcpy(e->cor, cor);
    return 1;
}

int elemento_mover_camada(Slide *s, int id, int delta)
{
    Elemento *ant = NULL, *e, *p;
    int indice = 0, novo, i;

    if (s == NULL)
        return 0;
    e = s->elementos;
    while (e != NULL && e->id != id) {
        ant = e;
        e = e->prox;
        indice++;
    }
    if (e == NULL)
        return 0;

    novo = limitar(indice + delta, 0, s->qtd_elementos - 1);
    if (novo == indice)
        return 0;

    /* 1) desencadeia o nó */
    if (ant == NULL)
        s->elementos = e->prox;
    else
        ant->prox = e->prox;

    /* 2) encadeia de novo na posição "novo" */
    if (novo == 0) {
        e->prox = s->elementos;
        s->elementos = e;
    } else {
        p = s->elementos;
        for (i = 0; i < novo - 1; i++)
            p = p->prox;
        e->prox = p->prox;
        p->prox = e;
    }
    return 1;
}
