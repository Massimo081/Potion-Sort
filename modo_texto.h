/*
 * modo_texto.h  -  cores e caracteres para desenhar em modo texto com printf()
 * Versao 1.0
 *
 * Biblioteca de apoio (apenas este arquivo .h) para o Trabalho Pratico do
 * BCC201 - Introducao a Programacao - DECOM/UFOP.
 *
 * Este arquivo e 100% ASCII: os caracteres especiais (linhas, blocos, setas)
 * estao escritos como bytes UTF-8 em hexadecimal, entao a biblioteca funciona
 * independente da codificacao com que o seu editor salva os arquivos.
 *
 * ---------------------------------------------------------------------------
 * USO RAPIDO
 * ---------------------------------------------------------------------------
 *   #include "modo_texto.h"
 *
 *   int main(void) {
 *       iniciarModoTexto();              // chame UMA vez, no inicio do main
 *
 *       printf(TEXTO_VERMELHO "Erro!" COR_RESET "\n");
 *       printf(FUNDO_AZUL " 3 " COR_RESET "\n");
 *       printf("%s %d " COR_RESET "\n", corPaleta(5), 5);  // cor pelo numero
 *
 *       printf(BOX_SE); repetir(BOX_H, 8); printf(BOX_SD "\n");
 *
 *       finalizarModoTexto();            // antes de sair do programa
 *       return 0;
 *   }
 *
 * COMO FUNCIONA: cada macro e um texto entre aspas. Em C, textos escritos um
 * ao lado do outro sao juntados pelo compilador, por isso e possivel escrever
 *     printf(TEXTO_VERDE "ola" COR_RESET "\n");
 * Sempre termine com COR_RESET, senao a cor "vaza" para o resto da tela.
 * Para imprimir SOMENTE uma macro, use puts/fputs ou junte com algum texto,
 * por exemplo printf(COR_RESET "\n").
 *
 * ---------------------------------------------------------------------------
 * COMPILANDO
 * ---------------------------------------------------------------------------
 *   gcc -std=c99 -Wall seu_programa.c -o seu_programa
 *
 *   -DMODO_TEXTO_ASCII      so usa caracteres ASCII ('+', '-', '|', '#'...).
 *                           Use se as linhas/blocos aparecerem quebrados.
 *   -DMODO_TEXTO_SEM_CORES  todas as macros de cor viram texto vazio.
 *                           Use em consoles antigos que nao entendem cores.
 *   (ou escreva #define MODO_TEXTO_ASCII antes do #include "modo_texto.h")
 *
 * NOTAS DE PLATAFORMA
 *   - Linux e macOS: funciona em qualquer terminal comum.
 *   - Windows 10/11: iniciarModoTexto() liga o suporte a cores e a UTF-8. Use o
 *     Windows Terminal ou o terminal do VS Code. Salve seus .c como UTF-8.
 *   - Se o seu terminal nao tiver fonte com as linhas e blocos, use ASCII.
 *
 * Esta biblioteca NAO usa variaveis globais: so macros (constantes) e funcoes
 * "static inline". Pode ser incluida em varios arquivos .c sem conflito.
 */

#ifndef MODO_TEXTO_H
#define MODO_TEXTO_H

#include <stdio.h>
#include <stdlib.h>

#ifdef _WIN32
  #ifndef WIN32_LEAN_AND_MEAN
    #define WIN32_LEAN_AND_MEAN
  #endif
  #include <windows.h>
  #ifndef ENABLE_VIRTUAL_TERMINAL_PROCESSING
    #define ENABLE_VIRTUAL_TERMINAL_PROCESSING 0x0004
  #endif
  #ifndef CP_UTF8
    #define CP_UTF8 65001
  #endif
#endif

#define MODO_TEXTO_VERSAO "1.0"

/* Compatibilidade: "static inline" so existe a partir do C99 (e no C++). */
#if (defined(__STDC_VERSION__) && __STDC_VERSION__ >= 199901L) || defined(__cplusplus)
  #define MT_FUNC static inline
#elif defined(__GNUC__)
  #define MT_FUNC static __inline__
#else
  #define MT_FUNC static
#endif

/* ===========================================================================
 * Chaves de compilacao (uso interno)
 *   MT_SGR(codigos) : sequencia de cor/estilo ANSI  (vazia sem cores)
 *   MT_CHAR(u, a)   : caractere especial em UTF-8   (ou a alternativa ASCII)
 * ======================================================================== */
#ifdef MODO_TEXTO_SEM_CORES
  #define MT_SGR(codigos) ""
#else
  #define MT_SGR(codigos) "\033[" codigos "m"
#endif

#ifdef MODO_TEXTO_ASCII
  #define MT_CHAR(utf8, ascii) ascii
#else
  #define MT_CHAR(utf8, ascii) utf8
#endif

#define MT_TEXTO_(x) #x

/* ===========================================================================
 * 1. ESTILOS
 * ======================================================================== */
#define COR_RESET            MT_SGR("0")   /* volta ao normal (cor e estilo) */
#define ESTILO_NEGRITO       MT_SGR("1")
#define ESTILO_FRACO         MT_SGR("2")
#define ESTILO_ITALICO       MT_SGR("3")
#define ESTILO_SUBLINHADO    MT_SGR("4")
#define ESTILO_INVERTIDO     MT_SGR("7")   /* troca cor do texto e do fundo */

/* ===========================================================================
 * 2. CORES BASICAS (16 cores)
 *    TEXTO_xxx  : cor das letras         FUNDO_xxx : cor atras das letras
 *    Sufixo _CLARO : versao mais brilhante.  TEXTO_CINZA = preto claro.
 * ======================================================================== */
#define TEXTO_PADRAO         MT_SGR("39")  /* cor padrao do terminal */
#define FUNDO_PADRAO         MT_SGR("49")

#define TEXTO_PRETO            MT_SGR("30")
#define TEXTO_VERMELHO         MT_SGR("31")
#define TEXTO_VERDE            MT_SGR("32")
#define TEXTO_AMARELO          MT_SGR("33")
#define TEXTO_AZUL             MT_SGR("34")
#define TEXTO_MAGENTA          MT_SGR("35")
#define TEXTO_CIANO            MT_SGR("36")
#define TEXTO_BRANCO           MT_SGR("37")
#define TEXTO_PRETO_CLARO      MT_SGR("90")
#define TEXTO_VERMELHO_CLARO   MT_SGR("91")
#define TEXTO_VERDE_CLARO      MT_SGR("92")
#define TEXTO_AMARELO_CLARO    MT_SGR("93")
#define TEXTO_AZUL_CLARO       MT_SGR("94")
#define TEXTO_MAGENTA_CLARO    MT_SGR("95")
#define TEXTO_CIANO_CLARO      MT_SGR("96")
#define TEXTO_BRANCO_CLARO     MT_SGR("97")

#define FUNDO_PRETO            MT_SGR("40")
#define FUNDO_VERMELHO         MT_SGR("41")
#define FUNDO_VERDE            MT_SGR("42")
#define FUNDO_AMARELO          MT_SGR("43")
#define FUNDO_AZUL             MT_SGR("44")
#define FUNDO_MAGENTA          MT_SGR("45")
#define FUNDO_CIANO            MT_SGR("46")
#define FUNDO_BRANCO           MT_SGR("47")
#define FUNDO_PRETO_CLARO      MT_SGR("100")
#define FUNDO_VERMELHO_CLARO   MT_SGR("101")
#define FUNDO_VERDE_CLARO      MT_SGR("102")
#define FUNDO_AMARELO_CLARO    MT_SGR("103")
#define FUNDO_AZUL_CLARO       MT_SGR("104")
#define FUNDO_MAGENTA_CLARO    MT_SGR("105")
#define FUNDO_CIANO_CLARO      MT_SGR("106")
#define FUNDO_BRANCO_CLARO     MT_SGR("107")

#define TEXTO_CINZA          TEXTO_PRETO_CLARO
#define FUNDO_CINZA          FUNDO_PRETO_CLARO

/* ===========================================================================
 * 3. PALETA DE 256 CORES
 *    TEXTO_256(n) / FUNDO_256(n) : n deve ser um NUMERO ESCRITO NO CODIGO (0 a
 *    255), por exemplo FUNDO_256(208) e laranja.
 *        0-15 : as 16 cores basicas      16-231 : cubo de cores
 *        232-255 : tons de cinza
 *    Para usar um numero que esta numa variavel, use usarTexto256(n) e
 *    usarFundo256(n) (funcoes, mais abaixo).
 * ======================================================================== */
#define TEXTO_256(n)         MT_SGR("38;5;" MT_TEXTO_(n))
#define FUNDO_256(n)         MT_SGR("48;5;" MT_TEXTO_(n))

/* ===========================================================================
 * 4. CARACTERES PARA DESENHO
 *    Cada macro e um unico caractere (ou, no modo ASCII, o equivalente).
 *    Execute exemplo_modo_texto.c, opcao 4, para ver todos na sua tela.
 * ======================================================================== */
/* --- Moldura simples --- */
#define BOX_H                MT_CHAR("\xE2\x94\x80", "-")       /* U+2500  linha horizontal */
#define BOX_V                MT_CHAR("\xE2\x94\x82", "|")       /* U+2502  linha vertical */
#define BOX_SE               MT_CHAR("\xE2\x94\x8C", "+")       /* U+250C  canto superior esquerdo */
#define BOX_SD               MT_CHAR("\xE2\x94\x90", "+")       /* U+2510  canto superior direito */
#define BOX_IE               MT_CHAR("\xE2\x94\x94", "+")       /* U+2514  canto inferior esquerdo */
#define BOX_ID               MT_CHAR("\xE2\x94\x98", "+")       /* U+2518  canto inferior direito */
#define BOX_TE               MT_CHAR("\xE2\x94\x9C", "+")       /* U+251C  T voltado para a direita (junta a esquerda) */
#define BOX_TD               MT_CHAR("\xE2\x94\xA4", "+")       /* U+2524  T voltado para a esquerda (junta a direita) */
#define BOX_TS               MT_CHAR("\xE2\x94\xAC", "+")       /* U+252C  T normal (junta por cima) */
#define BOX_TI               MT_CHAR("\xE2\x94\xB4", "+")       /* U+2534  T invertido (junta por baixo) */
#define BOX_X                MT_CHAR("\xE2\x94\xBC", "+")       /* U+253C  cruzamento */

/* --- Cantos arredondados --- */
#define BOX_ARRED_SE         MT_CHAR("\xE2\x95\xAD", "+")       /* U+256D  canto superior esquerdo arredondado */
#define BOX_ARRED_SD         MT_CHAR("\xE2\x95\xAE", "+")       /* U+256E  canto superior direito arredondado */
#define BOX_ARRED_IE         MT_CHAR("\xE2\x95\xB0", "+")       /* U+2570  canto inferior esquerdo arredondado */
#define BOX_ARRED_ID         MT_CHAR("\xE2\x95\xAF", "+")       /* U+256F  canto inferior direito arredondado */

/* --- Moldura dupla --- */
#define BOX2_H               MT_CHAR("\xE2\x95\x90", "=")       /* U+2550  linha horizontal dupla */
#define BOX2_V               MT_CHAR("\xE2\x95\x91", "|")       /* U+2551  linha vertical dupla */
#define BOX2_SE              MT_CHAR("\xE2\x95\x94", "+")       /* U+2554  canto superior esquerdo */
#define BOX2_SD              MT_CHAR("\xE2\x95\x97", "+")       /* U+2557  canto superior direito */
#define BOX2_IE              MT_CHAR("\xE2\x95\x9A", "+")       /* U+255A  canto inferior esquerdo */
#define BOX2_ID              MT_CHAR("\xE2\x95\x9D", "+")       /* U+255D  canto inferior direito */
#define BOX2_TE              MT_CHAR("\xE2\x95\xA0", "+")       /* U+2560  T voltado para a direita */
#define BOX2_TD              MT_CHAR("\xE2\x95\xA3", "+")       /* U+2563  T voltado para a esquerda */
#define BOX2_TS              MT_CHAR("\xE2\x95\xA6", "+")       /* U+2566  T normal */
#define BOX2_TI              MT_CHAR("\xE2\x95\xA9", "+")       /* U+2569  T invertido */
#define BOX2_X               MT_CHAR("\xE2\x95\xAC", "+")       /* U+256C  cruzamento */

/* --- Blocos e sombras --- */
#define BLOCO_CHEIO          MT_CHAR("\xE2\x96\x88", "#")       /* U+2588  bloco cheio */
#define BLOCO_SUPERIOR       MT_CHAR("\xE2\x96\x80", "^")       /* U+2580  meio bloco superior */
#define BLOCO_INFERIOR       MT_CHAR("\xE2\x96\x84", "_")       /* U+2584  meio bloco inferior */
#define BLOCO_ESQUERDO       MT_CHAR("\xE2\x96\x8C", "[")       /* U+258C  meio bloco esquerdo */
#define BLOCO_DIREITO        MT_CHAR("\xE2\x96\x90", "]")       /* U+2590  meio bloco direito */
#define SOMBRA_LEVE          MT_CHAR("\xE2\x96\x91", ".")       /* U+2591  sombra leve */
#define SOMBRA_MEDIA         MT_CHAR("\xE2\x96\x92", ":")       /* U+2592  sombra media */
#define SOMBRA_FORTE         MT_CHAR("\xE2\x96\x93", "%")       /* U+2593  sombra forte */

/* --- Simbolos e setas --- */
#define SIM_QUADRADO         MT_CHAR("\xE2\x96\xA0", "#")       /* U+25A0  quadrado cheio */
#define SIM_QUADRADO_VAZIO   MT_CHAR("\xE2\x96\xA1", "-")       /* U+25A1  quadrado vazio */
#define SIM_BOLA             MT_CHAR("\xE2\x97\x8F", "O")       /* U+25CF  bola cheia */
#define SIM_BOLA_VAZIA       MT_CHAR("\xE2\x97\x8B", "o")       /* U+25CB  bola vazia */
#define SIM_TRI_CIMA         MT_CHAR("\xE2\x96\xB2", "^")       /* U+25B2  triangulo para cima */
#define SIM_TRI_BAIXO        MT_CHAR("\xE2\x96\xBC", "v")       /* U+25BC  triangulo para baixo */
#define SIM_TRI_DIR          MT_CHAR("\xE2\x96\xBA", ">")       /* U+25BA  triangulo para a direita */
#define SIM_TRI_ESQ          MT_CHAR("\xE2\x97\x84", "<")       /* U+25C4  triangulo para a esquerda */
#define SIM_PONTO            MT_CHAR("\xC2\xB7", ".")           /* U+00B7  ponto central pequeno */
#define SIM_PONTO_GRANDE     MT_CHAR("\xE2\x80\xA2", "*")       /* U+2022  ponto central grande */
#define SETA_DIR             MT_CHAR("\xE2\x86\x92", "->")      /* U+2192  seta para a direita */
#define SETA_ESQ             MT_CHAR("\xE2\x86\x90", "<-")      /* U+2190  seta para a esquerda */
#define SETA_CIMA            MT_CHAR("\xE2\x86\x91", "^")       /* U+2191  seta para cima */
#define SETA_BAIXO           MT_CHAR("\xE2\x86\x93", "v")       /* U+2193  seta para baixo */

/* ===========================================================================
 * 5. FUNCOES AUXILIARES
 * ======================================================================== */

/* Chame uma vez no inicio do main. No Windows, liga o suporte a cores ANSI e a
 * UTF-8 no console. Nos demais sistemas nao faz nada. */
MT_FUNC void iniciarModoTexto(void) {
#ifdef _WIN32
  #ifndef MODO_TEXTO_ASCII
    SetConsoleOutputCP(CP_UTF8);
  #endif
  #ifndef MODO_TEXTO_SEM_CORES
    {
        HANDLE saida = GetStdHandle(STD_OUTPUT_HANDLE);
        DWORD modo = 0;
        if (saida != INVALID_HANDLE_VALUE && GetConsoleMode(saida, &modo))
            SetConsoleMode(saida, modo | ENABLE_VIRTUAL_TERMINAL_PROCESSING);
    }
  #endif
#endif
}

/* Limpa a tela e leva o cursor para o canto superior esquerdo. */
MT_FUNC void limparTela(void) {
#ifdef MODO_TEXTO_SEM_CORES
  #ifdef _WIN32
    if (system("cls") != 0) { /* ignora */ }
  #else
    if (system("clear") != 0) { /* ignora */ }
  #endif
#else
    fputs("\033[H\033[2J", stdout);
#endif
}

/* Move o cursor para a linha e a coluna indicadas (a tela comeca em 1,1).
 * Sem cores (consoles antigos), nao faz nada. */
MT_FUNC void moverCursor(int linha, int coluna) {
#ifndef MODO_TEXTO_SEM_CORES
    printf("\033[%d;%dH", linha, coluna);
#else
    (void) linha; (void) coluna;
#endif
}

MT_FUNC void esconderCursor(void) {
#ifndef MODO_TEXTO_SEM_CORES
    fputs("\033[?25l", stdout);
#endif
}

MT_FUNC void mostrarCursor(void) {
#ifndef MODO_TEXTO_SEM_CORES
    fputs("\033[?25h", stdout);
#endif
}

/* Imprime o texto 'vezes' vezes. Util para linhas horizontais:
 *     repetir(BOX_H, 20);                                              */
MT_FUNC void repetir(const char *texto, int vezes) {
    int i;
    for (i = 0; i < vezes; i++)
        fputs(texto, stdout);
}

/* Muda a cor das letras / do fundo usando um numero da paleta 256 que esteja
 * em uma variavel. Termine com printf(COR_RESET ...). */
MT_FUNC void usarTexto256(int cor) {
#ifndef MODO_TEXTO_SEM_CORES
    printf("\033[38;5;%dm", cor);
#else
    (void) cor;
#endif
}

MT_FUNC void usarFundo256(int cor) {
#ifndef MODO_TEXTO_SEM_CORES
    printf("\033[48;5;%dm", cor);
#else
    (void) cor;
#endif
}

/* Paleta numerada: devolve a sequencia de cores (fundo + texto legivel) do
 * numero 'indice', de 1 a PALETA_TAMANHO. Para qualquer outro valor (por
 * exemplo 0) devolve COR_RESET, isto e, sem cor.
 *
 * Uso:   printf("%s %d " COR_RESET, corPaleta(n), n);
 *
 *     1  azul      (fundo  33, texto 231)
 *     2  vermelho  (fundo 196, texto 231)
 *     3  verde     (fundo  40, texto  16)
 *     4  amarelo   (fundo 226, texto  16)
 *     5  rosa      (fundo 201, texto  16)
 *     6  ciano     (fundo  51, texto  16)
 *     7  laranja   (fundo 208, texto  16)
 *     8  roxo      (fundo  93, texto 231)
 *     9  cinza     (fundo 250, texto  16)
 */
#define PALETA_TAMANHO 9

MT_FUNC const char *corPaleta(int indice) {
    switch (indice) {
        case 1: return MT_SGR("48;5;33;38;5;231");   /* azul */
        case 2: return MT_SGR("48;5;196;38;5;231");   /* vermelho */
        case 3: return MT_SGR("48;5;40;38;5;16");   /* verde */
        case 4: return MT_SGR("48;5;226;38;5;16");   /* amarelo */
        case 5: return MT_SGR("48;5;201;38;5;16");   /* rosa */
        case 6: return MT_SGR("48;5;51;38;5;16");   /* ciano */
        case 7: return MT_SGR("48;5;208;38;5;16");   /* laranja */
        case 8: return MT_SGR("48;5;93;38;5;231");   /* roxo */
        case 9: return MT_SGR("48;5;250;38;5;16");   /* cinza */
        default: return COR_RESET;
    }
}

/* Volte o terminal ao normal antes de encerrar o programa. */
MT_FUNC void finalizarModoTexto(void) {
    fputs(COR_RESET, stdout);
    mostrarCursor();
    fflush(stdout);
}

#endif /* MODO_TEXTO_H */
