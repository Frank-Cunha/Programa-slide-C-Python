/**
 * @file controller.h
 * @brief CONTROLLER - Interface pública (API) da biblioteca dinâmica.
 *
 * O Controller guarda a apresentação aberta, recebe os comandos da View
 * (Python/Flask, via ctypes), valida os parâmetros, chama o Model
 * (apresentacao.c) e devolve o estado completo em JSON para ser desenhado.
 *
 * Convenções:
 *  - Funções que alteram algo retornam 1 (sucesso) / 0 (falha), ou o id
 *    criado (> 0) / -1 em caso de erro.
 *  - Em ctrl_*_editar, ponteiros NULL e números negativos significam
 *    "manter o valor atual".
 *  - Toda função grava em ctrl_mensagem() uma descrição do que aconteceu
 *    na estrutura (exibida no log da View).
 */
#ifndef CONTROLLER_H
#define CONTROLLER_H

#ifdef _WIN32
#define API __declspec(dllexport)
#else
#define API __attribute__((visibility("default")))
#endif

/* ---------- ciclo de vida ---------- */
API int  ctrl_iniciar(const char *titulo);       /**< Cria uma apresentação vazia (descarta a anterior). */
API int  ctrl_carregar_exemplo(void);            /**< Cria uma apresentação de demonstração.             */
API void ctrl_finalizar(void);                   /**< Libera toda a memória.                              */
API int  ctrl_definir_titulo(const char *titulo);

/* ---------- slides (lista duplamente encadeada) ---------- */
API int ctrl_slide_inserir(int pos, const char *titulo); /**< Retorna o id do novo slide ou -1. */
API int ctrl_slide_remover(int id);
API int ctrl_slide_duplicar(int id);                     /**< Retorna o id da cópia ou -1.      */
API int ctrl_slide_mover(int id, int nova_pos);
API int ctrl_slide_editar(int id, const char *titulo, const char *cor_fundo);

/* ---------- navegação (cursor "atual") ---------- */
API int ctrl_avancar(void);
API int ctrl_retroceder(void);
API int ctrl_ir_primeiro(void);
API int ctrl_ir_ultimo(void);
API int ctrl_ir_para(int id);

/* ---------- elementos (lista simples de cada slide) ---------- */
API int ctrl_elemento_adicionar(int slide_id, int tipo, const char *conteudo,
                                int x, int y, int largura, int altura, int fonte);
API int ctrl_elemento_editar(int slide_id, int elem_id, const char *conteudo,
                             int x, int y, int largura, int altura, int fonte,
                             const char *cor);
API int ctrl_elemento_remover(int slide_id, int elem_id);
API int ctrl_elemento_camada(int slide_id, int elem_id, int delta);

/* ---------- saída para a View ---------- */
API const char *ctrl_estado_json(void); /**< Estado completo (memória pertence ao Controller). */
API const char *ctrl_mensagem(void);    /**< Descrição da última operação.                     */

#endif /* CONTROLLER_H */
