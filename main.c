/**
 * @file main.c
 * @brief Demonstração no terminal (Modalidade 1) e testes da biblioteca.
 *
 * Uso:
 *   slides          -> menu interativo
 *   slides teste    -> executa os testes automáticos da estrutura
 */
#include "apresentacao.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifdef _WIN32
#include <windows.h>
#endif

/* ==================== Entrada ==================== */

static void ler_linha(const char *prompt, char *buf, int tam)
{
    printf("%s", prompt);
    fflush(stdout);
    if (fgets(buf, tam, stdin) == NULL) {
        buf[0] = '\0';
        return;
    }
    buf[strcspn(buf, "\r\n")] = '\0';
}

static int ler_int(const char *prompt)
{
    char buf[32];
    ler_linha(prompt, buf, sizeof(buf));
    return atoi(buf);
}

/* ==================== Exibição ==================== */

/** Desenha a lista duplamente encadeada no terminal. */
static void imprimir_lista(const Apresentacao *ap)
{
    const Slide *s;
    int pos = 1;

    printf("\n=== %s (%d slides) ===\n", ap->titulo, apresentacao_tamanho(ap));
    if (apresentacao_vazia(ap)) {
        printf("inicio = fim = atual = NULL  (lista vazia)\n");
        return;
    }
    printf("NULL <- ");
    for (s = ap->inicio; s != NULL; s = s->prox, pos++) {
        if (s == ap->atual)
            printf("[>%d. %s<]", pos, s->titulo);
        else
            printf("[%d. %s]", pos, s->titulo);
        printf(s->prox != NULL ? " <-> " : " -> NULL\n");
    }
}

/** Mostra o slide atual com sua lista de elementos. */
static void imprimir_atual(const Apresentacao *ap)
{
    const Slide *s = apresentacao_atual(ap);
    const Elemento *e;

    if (s == NULL)
        return;
    printf("\n+-- Slide atual: #%d \"%s\" (%p) --- fundo %s\n", s->id, s->titulo,
           (void *)s, s->cor_fundo);
    printf("|   ant = %p | prox = %p\n", (void *)s->ant, (void *)s->prox);
    printf("|   elementos (fundo -> frente):\n");
    if (s->elementos == NULL)
        printf("|     (nenhum)\n");
    for (e = s->elementos; e != NULL; e = e->prox) {
        printf("|     #%d %-6s (%3d%%,%3d%%) %3dx%-3d%% : %s\n", e->id,
               e->tipo == ELEMENTO_IMAGEM ? "imagem" : "texto",
               e->x, e->y, e->largura, e->altura, e->conteudo);
    }
    printf("+----------------------------------------------\n");
}

/* ==================== Testes automáticos ==================== */

static int g_ok = 0, g_falhas = 0;

#define CHECAR(cond)                                                     \
    do {                                                                 \
        if (cond) {                                                      \
            g_ok++;                                                      \
        } else {                                                         \
            g_falhas++;                                                  \
            printf("  FALHOU (linha %d): %s\n", __LINE__, #cond);        \
        }                                                                \
    } while (0)

/** Confere se ant/prox estão coerentes em toda a lista. */
static int lista_consistente(const Apresentacao *ap)
{
    const Slide *s, *anterior = NULL;
    int n = 0;
    for (s = ap->inicio; s != NULL; anterior = s, s = s->prox, n++)
        if (s->ant != anterior)
            return 0;
    return anterior == ap->fim && n == ap->qtd_slides;
}

static int ordem_ids(const Apresentacao *ap, const int *ids, int n)
{
    int i;
    for (i = 0; i < n; i++) {
        const Slide *s = slide_buscar_posicao(ap, i);
        if (s == NULL || s->id != ids[i])
            return 0;
    }
    return apresentacao_tamanho(ap) == n;
}

static int executar_testes(void)
{
    Apresentacao *ap = apresentacao_criar("Testes");
    Slide *a, *b, *c, *d, *dup;
    Elemento *e1, *e2, *e3;

    printf("Executando testes da estrutura...\n");

    /* criação e lista vazia */
    CHECAR(ap != NULL);
    CHECAR(apresentacao_vazia(ap));
    CHECAR(apresentacao_atual(ap) == NULL);
    CHECAR(!apresentacao_avancar(ap));

    /* inserção (fim, início, meio) */
    a = slide_inserir_fim(ap, "A");
    b = slide_inserir_fim(ap, "B");
    c = slide_inserir_inicio(ap, "C");
    d = slide_inserir(ap, 2, "D");
    {
        int esperado[] = {c->id, a->id, d->id, b->id};   /* C A D B */
        CHECAR(ordem_ids(ap, esperado, 4));
    }
    CHECAR(lista_consistente(ap));
    CHECAR(!apresentacao_vazia(ap));
    CHECAR(apresentacao_atual(ap) == a);   /* primeiro inserido vira o atual */

    /* navegação */
    CHECAR(apresentacao_avancar(ap) && ap->atual == d);
    CHECAR(apresentacao_avancar(ap) && ap->atual == b);
    CHECAR(!apresentacao_avancar(ap));     /* fim da lista */
    CHECAR(apresentacao_retroceder(ap) && ap->atual == d);
    CHECAR(apresentacao_ir_primeiro(ap) && ap->atual == c);
    CHECAR(!apresentacao_retroceder(ap));  /* início da lista */
    CHECAR(apresentacao_ir_ultimo(ap) && ap->atual == b);

    /* mover (reordenar) */
    CHECAR(slide_mover(ap, b->id, 0));     /* B C A D */
    {
        int esperado[] = {b->id, c->id, a->id, d->id};
        CHECAR(ordem_ids(ap, esperado, 4));
    }
    CHECAR(slide_mover(ap, b->id, 3));     /* C A D B */
    CHECAR(slide_mover(ap, c->id, 2));     /* A D C B */
    {
        int esperado[] = {a->id, d->id, c->id, b->id};
        CHECAR(ordem_ids(ap, esperado, 4));
    }
    CHECAR(lista_consistente(ap));
    CHECAR(ap->inicio == a && ap->fim == b);

    /* elementos e camadas */
    e1 = elemento_adicionar(ap, a, ELEMENTO_TEXTO, "titulo", 0, 0, 50, 10, 30);
    e2 = elemento_adicionar(ap, a, ELEMENTO_IMAGEM, "foto.png", 10, 10, 40, 40, 0);
    e3 = elemento_adicionar(ap, a, ELEMENTO_TEXTO, "rodape", 0, 90, 300, 5, 12);
    CHECAR(e1 && e2 && e3 && a->qtd_elementos == 3);
    CHECAR(a->elementos == e1 && e1->prox == e2 && e2->prox == e3 && e3->prox == NULL);
    CHECAR(e3->largura == 100 && e3->x == 0);            /* valores limitados */
    CHECAR(elemento_mover_camada(a, e1->id, +2));        /* e2 e3 e1 */
    CHECAR(a->elementos == e2 && e2->prox == e3 && e3->prox == e1);
    CHECAR(elemento_mover_camada(a, e1->id, -1));        /* e2 e1 e3 */
    CHECAR(a->elementos == e2 && e2->prox == e1 && e1->prox == e3);
    CHECAR(!elemento_mover_camada(a, e3->id, +1));       /* já está na frente */
    CHECAR(elemento_definir_conteudo(e1, "novo titulo") && strcmp(e1->conteudo, "novo titulo") == 0);
    CHECAR(elemento_definir_cor(e1, "#ff0000") && !elemento_definir_cor(e1, "vermelho"));

    /* duplicação (cópia profunda) */
    dup = slide_duplicar(ap, a->id);
    CHECAR(dup != NULL && dup->qtd_elementos == 3);
    CHECAR(dup->elementos != a->elementos);                  /* nós novos */
    CHECAR(strcmp(dup->elementos->conteudo, "foto.png") == 0); /* mesma ordem */
    CHECAR(slide_posicao(ap, dup->id) == 1);                 /* logo após o original */

    /* remoção */
    CHECAR(elemento_remover(a, e2->id) && a->elementos == e1 && a->qtd_elementos == 2);
    CHECAR(!elemento_remover(a, 9999));
    apresentacao_ir_para(ap, d->id);
    CHECAR(slide_remover(ap, d->id));
    CHECAR(ap->atual != NULL && ap->atual->id == c->id);    /* atual foi para o próximo */
    CHECAR(slide_remover(ap, b->id));                       /* remove o fim */
    CHECAR(ap->fim == c);
    CHECAR(slide_remover(ap, a->id));                       /* remove o início */
    CHECAR(ap->inicio == dup);
    CHECAR(lista_consistente(ap));
    CHECAR(slide_remover(ap, dup->id) && slide_remover(ap, c->id));
    CHECAR(apresentacao_vazia(ap) && ap->atual == NULL && ap->fim == NULL);
    CHECAR(!slide_remover(ap, 1));

    apresentacao_liberar(ap);

    printf("Resultado: %d verificações OK, %d falhas.\n", g_ok, g_falhas);
    return g_falhas == 0 ? 0 : 1;
}

/* ==================== Menu interativo ==================== */

/** Torna s o slide atual (se a alocação deu certo). */
static void definir_atual(Apresentacao *ap, Slide *s)
{
    if (s != NULL)
        ap->atual = s;
    else
        printf("Falha de memória.\n");
}

static void menu(void)
{
    printf("\n 1) Inserir slide no fim         2) Inserir slide em posição\n");
    printf(" 3) Remover slide atual           4) Avançar  (>)\n");
    printf(" 5) Retroceder (<)                6) Mover slide atual para posição\n");
    printf(" 7) Duplicar slide atual          8) Renomear slide atual\n");
    printf(" 9) Adicionar texto              10) Adicionar imagem\n");
    printf("11) Remover elemento             12) Mudar camada de elemento\n");
    printf("13) Ir para posição              14) Rodar testes automáticos\n");
    printf(" 0) Sair\n");
}

int main(int argc, char **argv)
{
    Apresentacao *ap;
    char texto[512];
    int opcao;

#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);
#endif

    if (argc > 1 && strcmp(argv[1], "teste") == 0)
        return executar_testes();

    ap = apresentacao_criar("Minha apresentação");
    if (ap == NULL) {
        fprintf(stderr, "Sem memória.\n");
        return 1;
    }

    do {
        Slide *atual;
        imprimir_lista(ap);
        imprimir_atual(ap);
        menu();
        opcao = ler_int("Opção: ");
        atual = apresentacao_atual(ap);

        switch (opcao) {
        case 1:
            ler_linha("Título do slide: ", texto, sizeof(texto));
            definir_atual(ap, slide_inserir_fim(ap, texto));
            break;
        case 2: {
            int pos = ler_int("Posição (1 = primeiro): ");
            ler_linha("Título do slide: ", texto, sizeof(texto));
            definir_atual(ap, slide_inserir(ap, pos - 1, texto));
            break;
        }
        case 3:
            if (atual == NULL || !slide_remover(ap, atual->id))
                printf("Lista vazia.\n");
            break;
        case 4:
            if (!apresentacao_avancar(ap))
                printf("Já está no último slide (atual->prox == NULL).\n");
            break;
        case 5:
            if (!apresentacao_retroceder(ap))
                printf("Já está no primeiro slide (atual->ant == NULL).\n");
            break;
        case 6:
            if (atual != NULL && !slide_mover(ap, atual->id, ler_int("Nova posição: ") - 1))
                printf("Nada mudou.\n");
            break;
        case 7:
            if (atual != NULL)
                definir_atual(ap, slide_duplicar(ap, atual->id));
            break;
        case 8:
            if (atual != NULL) {
                ler_linha("Novo título: ", texto, sizeof(texto));
                slide_definir_titulo(atual, texto);
            }
            break;
        case 9:
        case 10:
            if (atual == NULL) {
                printf("Crie um slide primeiro.\n");
                break;
            }
            ler_linha(opcao == 9 ? "Texto: " : "Caminho/URL da imagem: ", texto, sizeof(texto));
            elemento_adicionar(ap, atual, opcao == 9 ? ELEMENTO_TEXTO : ELEMENTO_IMAGEM, texto,
                               10, 10 + 10 * atual->qtd_elementos, 60, opcao == 9 ? 10 : 40, 24);
            break;
        case 11:
            if (atual == NULL || !elemento_remover(atual, ler_int("Id do elemento: ")))
                printf("Elemento não encontrado.\n");
            break;
        case 12:
            if (atual != NULL) {
                int id = ler_int("Id do elemento: ");
                int delta = ler_int("Deslocamento (+1 frente, -1 trás): ");
                if (!elemento_mover_camada(atual, id, delta))
                    printf("Nada mudou.\n");
            }
            break;
        case 13: {
            Slide *s = slide_buscar_posicao(ap, ler_int("Posição: ") - 1);
            if (s != NULL)
                ap->atual = s;
            else
                printf("Posição inválida.\n");
            break;
        }
        case 14:
            executar_testes();
            break;
        case 0:
            break;
        default:
            printf("Opção inválida.\n");
        }
    } while (opcao != 0);

    apresentacao_liberar(ap);
    printf("Memória liberada. Até mais!\n");
    return 0;
}
