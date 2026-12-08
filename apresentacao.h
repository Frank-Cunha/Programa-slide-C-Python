/**
 * @file apresentacao.h
 * @brief MODEL - Estruturas de dados do Construtor de Apresentações.
 *
 * Estruturas de dados utilizadas:
 *
 *  1) LISTA DUPLAMENTE ENCADEADA de slides (Slide):
 *       NULL <- [Slide 1] <-> [Slide 2] <-> [Slide 3] -> NULL
 *                  ^inicio      ^atual        ^fim
 *     - "avançar" e "retroceder" = seguir os ponteiros prox / ant do slide atual (O(1));
 *     - "mudar a ordem" = desencadear o nó e encadeá-lo em outra posição,
 *       apenas religando ponteiros (nenhum dado é copiado).
 *
 *  2) LISTA SIMPLESMENTE ENCADEADA de elementos (Elemento) dentro de cada slide:
 *       slide->elementos -> [Texto] -> [Imagem] -> [Texto] -> NULL
 *     A ordem na lista é a ordem de desenho (camadas): o primeiro nó fica no
 *     fundo e o último fica na frente.
 *
 * Toda a memória é alocada dinamicamente (malloc/calloc) e liberada com free.
 */
#ifndef APRESENTACAO_H
#define APRESENTACAO_H

/** Tipos de elemento que podem ser colocados em um slide. */
typedef enum {
    ELEMENTO_TEXTO  = 0,
    ELEMENTO_IMAGEM = 1
} TipoElemento;

/**
 * Nó da lista simplesmente encadeada de elementos de um slide.
 * Posição e tamanho são em porcentagem do slide (0 a 100), de modo que o
 * slide pode ser desenhado em qualquer resolução.
 */
typedef struct Elemento {
    int id;                 /**< Identificador único do elemento.            */
    TipoElemento tipo;      /**< Texto ou imagem.                            */
    char *conteudo;         /**< Texto digitado ou caminho/URL da imagem.    */
    int x, y;               /**< Canto superior esquerdo (% do slide).       */
    int largura, altura;    /**< Dimensões (% do slide).                     */
    int tamanho_fonte;      /**< Tamanho da fonte (px em um slide de 960px). */
    char cor[8];            /**< Cor do texto no formato "#rrggbb".          */
    struct Elemento *prox;  /**< Próximo elemento (camada acima) ou NULL.   */
} Elemento;

/** Nó da lista duplamente encadeada de slides. */
typedef struct Slide {
    int id;                 /**< Identificador único do slide.        */
    char *titulo;           /**< Título do slide (alocado dinamicamente). */
    char cor_fundo[8];      /**< Cor de fundo no formato "#rrggbb".   */
    Elemento *elementos;    /**< Cabeça da lista de elementos.        */
    int qtd_elementos;      /**< Quantidade de elementos no slide.    */
    struct Slide *ant;      /**< Slide anterior ou NULL.              */
    struct Slide *prox;     /**< Próximo slide ou NULL.               */
} Slide;

/** Descritor da lista: a apresentação inteira. */
typedef struct Apresentacao {
    char *titulo;               /**< Nome da apresentação.                 */
    Slide *inicio;              /**< Primeiro slide da lista.              */
    Slide *fim;                 /**< Último slide da lista.                */
    Slide *atual;               /**< Slide exibido no momento (cursor).    */
    int qtd_slides;             /**< Quantidade de nós na lista.           */
    int proximo_id_slide;       /**< Gerador de ids de slides.             */
    int proximo_id_elemento;    /**< Gerador de ids de elementos.          */
} Apresentacao;

/* ==================== Criação / destruição ==================== */

/** Cria uma apresentação vazia. Retorna NULL se faltar memória. */
Apresentacao *apresentacao_criar(const char *titulo);

/** Libera todos os slides, todos os elementos e a própria apresentação. */
void apresentacao_liberar(Apresentacao *ap);

/** Troca o título da apresentação. Retorna 1 em sucesso, 0 em falha. */
int apresentacao_definir_titulo(Apresentacao *ap, const char *titulo);

/* ==================== Consultas ==================== */

/** Retorna 1 se a apresentação não possui slides (lista vazia). */
int apresentacao_vazia(const Apresentacao *ap);

/** Retorna a quantidade de slides. */
int apresentacao_tamanho(const Apresentacao *ap);

/** Retorna o slide atual (consulta, equivalente ao "top"/"front"), ou NULL. */
Slide *apresentacao_atual(const Apresentacao *ap);

/** Busca um slide pelo id. Retorna NULL se não existir. */
Slide *slide_buscar(const Apresentacao *ap, int id);

/**
 * Retorna o slide que está na posição pos (0 = primeiro).
 * Percorre a partir da extremidade mais próxima (inicio ou fim),
 * aproveitando o encadeamento duplo.
 */
Slide *slide_buscar_posicao(const Apresentacao *ap, int pos);

/** Retorna a posição (0..n-1) do slide com o id informado, ou -1. */
int slide_posicao(const Apresentacao *ap, int id);

/* ==================== Inserção / remoção de slides ==================== */

/**
 * Insere um novo slide na posição pos (0 = início; pos >= n ou pos < 0 = fim).
 * Se a lista estava vazia, o novo slide passa a ser o atual.
 * Retorna o slide criado ou NULL se faltar memória.
 */
Slide *slide_inserir(Apresentacao *ap, int pos, const char *titulo);

/** Atalho para inserir no início da lista. */
Slide *slide_inserir_inicio(Apresentacao *ap, const char *titulo);

/** Atalho para inserir no fim da lista. */
Slide *slide_inserir_fim(Apresentacao *ap, const char *titulo);

/**
 * Remove (e libera) o slide com o id informado.
 * Se ele era o atual, o atual passa a ser o próximo (ou o anterior).
 * Retorna 1 se removeu, 0 se não encontrou.
 */
int slide_remover(Apresentacao *ap, int id);

/**
 * Cria uma cópia profunda do slide (inclusive dos elementos) e a insere
 * logo depois do original. Retorna a cópia ou NULL.
 */
Slide *slide_duplicar(Apresentacao *ap, int id);

/**
 * Muda a ordem: move o slide para a posição nova_pos (0..n-1)
 * religando apenas os ponteiros ant/prox. Retorna 1 se moveu.
 */
int slide_mover(Apresentacao *ap, int id, int nova_pos);

/** Altera o título do slide. Retorna 1 em sucesso. */
int slide_definir_titulo(Slide *s, const char *titulo);

/** Altera a cor de fundo ("#rrggbb"). Retorna 1 se a cor for válida. */
int slide_definir_cor(Slide *s, const char *cor);

/* ==================== Navegação ==================== */

/** Avança para o próximo slide (atual = atual->prox). Retorna 1 se andou. */
int apresentacao_avancar(Apresentacao *ap);

/** Retrocede para o slide anterior (atual = atual->ant). Retorna 1 se andou. */
int apresentacao_retroceder(Apresentacao *ap);

/** Vai para o primeiro slide. Retorna 1 se a lista não está vazia. */
int apresentacao_ir_primeiro(Apresentacao *ap);

/** Vai para o último slide. Retorna 1 se a lista não está vazia. */
int apresentacao_ir_ultimo(Apresentacao *ap);

/** Torna atual o slide com o id informado. Retorna 1 se encontrou. */
int apresentacao_ir_para(Apresentacao *ap, int id);

/* ==================== Elementos (lista simples) ==================== */

/**
 * Adiciona um elemento no FIM da lista do slide (camada da frente).
 * Valores de posição/tamanho são limitados ao intervalo válido.
 * Retorna o elemento criado ou NULL.
 */
Elemento *elemento_adicionar(Apresentacao *ap, Slide *s, TipoElemento tipo,
                             const char *conteudo, int x, int y,
                             int largura, int altura, int tamanho_fonte);

/** Busca um elemento pelo id dentro do slide. */
Elemento *elemento_buscar(const Slide *s, int id);

/** Remove (e libera) o elemento do slide. Retorna 1 se removeu. */
int elemento_remover(Slide *s, int id);

/** Troca o conteúdo (texto ou caminho da imagem). Retorna 1 em sucesso. */
int elemento_definir_conteudo(Elemento *e, const char *conteudo);

/** Define posição e tamanho (em % do slide). Retorna 1 em sucesso. */
int elemento_definir_geometria(Elemento *e, int x, int y, int largura, int altura);

/** Define o tamanho da fonte (8 a 160). Retorna 1 em sucesso. */
int elemento_definir_fonte(Elemento *e, int tamanho_fonte);

/** Define a cor do texto ("#rrggbb"). Retorna 1 se a cor for válida. */
int elemento_definir_cor(Elemento *e, const char *cor);

/**
 * Move o elemento delta posições na lista (camadas):
 * delta > 0 traz para frente, delta < 0 envia para trás.
 * Retorna 1 se a ordem mudou.
 */
int elemento_mover_camada(Slide *s, int id, int delta);

#endif /* APRESENTACAO_H */
