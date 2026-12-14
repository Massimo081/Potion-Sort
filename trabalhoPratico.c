/*
 * Aluno: André Massimo Sério Machado
 * Matricula: 26.2.4002
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <time.h>
#include <limits.h>
#include "modo_texto.h"

// Opcoes do menu 
#define NOVO_JOGO 'N'
#define CONTINUAR 'P'
#define CARREGAR 'C'
#define RANKING_OP 'R'
#define SALVAR 'S'
#define AJUDA 'A'
#define SAIR 'X'
#define CAPACIDADE 4
#define MAX_NOME 51
#define MAX_RANKING 10
#define MAX_ARQUIVO 220
#define ARQUIVO_RANKING "ranking.rnk"

// Registro de movimento valido; o historico cresce com realloc.
typedef struct {
    int origem;
    int destino;
    int cor;
} Movimento;

// Dados de uma partida. Nao usamos variaveis globais.
typedef struct {
    char nome[MAX_NOME];
    int nivel;
    int numFrascos;
    int movimentos;
    int **frascos;
    int ativa;
    Movimento *historico;
    int totalHistorico;
    int capacidadeHistorico;
} Jogo;

// Formato EXATO da struct exigida para o arquivo binario.
typedef struct {
    char nome[51];
    int nivel;
    int movimentos;
} Ranking;

// Prototipos para permitir chamar funcoes antes de sua definicao.
char converteMaiusculo(char letra);
int AlocaJogos(Jogo *jogo, int numFrascos);
void liberarJogo(Jogo *jogo);
void novoJogo(Jogo *jogo);
void gerarFrascos(Jogo *jogo);
void mostrarFrascos(const Jogo *jogo);
int indiceTopo(const Jogo *jogo, int frasco);
int movimentoValido(const Jogo *jogo, int origem, int destino);
int moverPocao(Jogo *jogo, int origem, int destino);
int verificarVitoria(const Jogo *jogo);
void jogar(Jogo *jogo);
int salvarJogo(const Jogo *jogo);
int carregarJogo(Jogo *jogo);
void mostrarRanking(void);
int atualizarRanking(const Jogo *jogo);
void mostrarAjuda(void);
void exibirMenu(void);

/* ---------------------- ENTRADA SEGURA ---------------------- */
// fgets permite ler nomes com espacos e evita scanf misturado com fgets.
int lerLinha(char *saida, size_t capacidade) {
    size_t n;
    int c;
    if (fgets(saida, (int)capacidade, stdin) == NULL) return 0;
    n = strcspn(saida, "\n");
    if (saida[n] == '\n') saida[n] = '\0';
    else while ((c = getchar()) != '\n' && c != EOF) { }
    return 1;
}

int lerInteiro(const char *mensagem, int *numero) {
    char linha[100], extra;
    printf("%s", mensagem);
    if (!lerLinha(linha, sizeof(linha))) return 0;
    return sscanf(linha, " %d %c", numero, &extra) == 1 ? 1 : -1;
}

char converteMaiusculo(char letra) {
    return (char)toupper((unsigned char)letra);
}

// Recebe apenas uma opcao alfabetica, independentemente de maiusculas.
char lerComando(const char *mensagem) {
    char linha[64];
    printf("%s", mensagem);
    if (!lerLinha(linha, sizeof(linha))) return '\0';
    if (linha[0] == '\0') return '?';
    if (linha[1] != '\0') return '?';
    return converteMaiusculo(linha[0]);
}

void pausar(void) {
    char linha[8];
    printf("\n  " TEXTO_CINZA "Pressione ENTER para continuar..." COR_RESET);
    (void)lerLinha(linha, sizeof(linha));
}

void titulo(const char *texto) {
    int tamanho = (int)strlen(texto);
    int espacos = (45 - tamanho) / 2;
    if (espacos < 0) espacos = 0;
    printf(TEXTO_CIANO "  ");
    repetir(BOX2_H, 49);
    printf(COR_RESET "\n  " ESTILO_NEGRITO TEXTO_AMARELO);
    repetir(" ", espacos);
    printf("%s" COR_RESET "\n" TEXTO_CIANO "  ", texto);
    repetir(BOX2_H, 49);
    printf(COR_RESET "\n\n");
}

void mensagemCaixa(const char *mensagem, const char *cor) {
    int n = (int)strlen(mensagem);
    printf("\n  %s" BOX_ARRED_SE, cor);
    repetir(BOX_H, n + 2);
    printf(BOX_ARRED_SD "\n  " BOX_V " %s " BOX_V "\n  " BOX_ARRED_IE, mensagem);
    repetir(BOX_H, n + 2);
    printf(BOX_ARRED_ID COR_RESET "\n");
}

/* ------------------ ALOCACAO E ESTADO ------------------ */
int AlocaJogos(Jogo *jogo, int numFrascos) {
    int i;
    jogo->frascos = (int **)calloc((size_t)numFrascos, sizeof(int *));
    if (jogo->frascos == NULL) return 0;
    for (i = 0; i < numFrascos; i++) {
        jogo->frascos[i] = (int *)calloc(CAPACIDADE, sizeof(int));
        if (jogo->frascos[i] == NULL) {
            int j;
            for (j = 0; j < i; j++) free(jogo->frascos[j]);
            free(jogo->frascos);
            jogo->frascos = NULL;
            return 0;
        }
    }
    jogo->numFrascos = numFrascos;
    return 1;
}

void liberarJogo(Jogo *jogo) {
    int i;
    if (jogo->frascos != NULL) {
        for (i = 0; i < jogo->numFrascos; i++) free(jogo->frascos[i]);
        free(jogo->frascos);
    }
    free(jogo->historico);
    memset(jogo, 0, sizeof(*jogo));
}

int registrarMovimento(Jogo *jogo, int origem, int destino, int cor) {
    Movimento *novo;
    int novaCapacidade;
    if (jogo->totalHistorico == jogo->capacidadeHistorico) {
        novaCapacidade = jogo->capacidadeHistorico == 0 ? 16 : jogo->capacidadeHistorico * 2;
        if (novaCapacidade < jogo->capacidadeHistorico ||
            (size_t)novaCapacidade > ((size_t)-1) / sizeof(Movimento)) return 0;
        novo = (Movimento *)realloc(jogo->historico, (size_t)novaCapacidade * sizeof(Movimento));
        if (novo == NULL) return 0;
        jogo->historico = novo;
        jogo->capacidadeHistorico = novaCapacidade;
    }
    jogo->historico[jogo->totalHistorico].origem = origem;
    jogo->historico[jogo->totalHistorico].destino = destino;
    jogo->historico[jogo->totalHistorico].cor = cor;
    jogo->totalHistorico++;
    return 1;
}

/* ------------- GERACAO SOLUCIONAVEL DE FRASCOS ------------- */
// Usa o padrao solucionavel do enunciado para as 3 primeiras cores;
// grupos complementares de duas cores tambem podem ser separados nos vazios.
void gerarFrascos(Jogo *jogo) {
    int quantidadeCores = jogo->numFrascos - 2;
    int cores[7], i, j, grupo;
    const int padrao[3][4] = {
        {2, 1, 2, 1}, {3, 2, 3, 2}, {1, 3, 1, 3}
    };
    for (i = 0; i < quantidadeCores; i++) cores[i] = i + 1;
    // sorteia uma permutacao dos identificadores.
    for (i = quantidadeCores - 1; i > 0; i--) {
        int alvo = rand() % (i + 1), tmp = cores[i];
        cores[i] = cores[alvo]; cores[alvo] = tmp;
    }
    for (i = 0; i < 3; i++)
        for (j = 0; j < CAPACIDADE; j++)
            jogo->frascos[i][j] = cores[padrao[i][j] - 1];
    for (grupo = 3; grupo < quantidadeCores; grupo += 2) {
        int a = cores[grupo], b = cores[grupo + 1];
        for (j = 0; j < CAPACIDADE; j++) {
            jogo->frascos[grupo][j] = j % 2 == 0 ? a : b;
            jogo->frascos[grupo + 1][j] = j % 2 == 0 ? b : a;
        }
    }
    // Troca ponteiros para embaralhar frascos ocupados sem copiar as unidades.
    for (i = quantidadeCores - 1; i > 0; i--) {
        int alvo = rand() % (i + 1);
        int *tmp = jogo->frascos[i];
        jogo->frascos[i] = jogo->frascos[alvo];
        jogo->frascos[alvo] = tmp;
    }
}

void novoJogo(Jogo *jogo) {
    char nome[MAX_NOME];
    int nivel, status;
    int qtd;
    system("clear");
    titulo("NOVO JOGO");
    printf("  Nome do jogador (ate 50 caracteres): ");
    if (!lerLinha(nome, sizeof(nome))) return;
    if (nome[0] == '\0') strcpy(nome, "Jogador");
    do {
        printf("\n  1 - Facil  (3 cores / 5 frascos)\n");
        printf("  2 - Medio  (5 cores / 7 frascos)\n");
        printf("  3 - Dificil(7 cores / 9 frascos)\n");
        status = lerInteiro("  Escolha o nivel: ", &nivel);
        if (status == 0) return;
        if (status != 1 || nivel < 1 || nivel > 3)
            printf(TEXTO_VERMELHO "  Nivel invalido!\n" COR_RESET);
    } while (status != 1 || nivel < 1 || nivel > 3);
    qtd = nivel == 1 ? 5 : nivel == 2 ? 7 : 9;
    // Cria a nova partida em estrutura temporaria: a anterior so e
    // descartada apos confirmar que a memoria nova foi alocada.
    {
        Jogo novo = {0};
        strcpy(novo.nome, nome);
        novo.nivel = nivel;
        if (!AlocaJogos(&novo, qtd)) {
            mensagemCaixa("Erro ao alocar memoria!", TEXTO_VERMELHO);
            return;
        }
        novo.ativa = 1;
        gerarFrascos(&novo);
        liberarJogo(jogo);
        *jogo = novo;
    }
    mensagemCaixa("Partida criada!", TEXTO_VERDE_CLARO);
}

/* ---------------------- APRESENTACAO ---------------------- */
const char *nomeNivel(int nivel) {
    return nivel == 1 ? "FACIL" : nivel == 2 ? "MEDIO" : "DIFICIL";
}

void linhaFrascos(int quantidade, int inferior) {
    int i;
    printf("          ");
    for (i = 0; i < quantidade; i++) {
        printf("%s", inferior ? BOX_IE : BOX_SE);
        repetir(BOX_H, 5);
        printf("%s ", inferior ? BOX_ID : BOX_SD);
    }
    printf("\n");
}

// Os frascos sao desenhados do topo [3] ao fundo [0].
// A paleta 256 foi fornecida em modo_texto.h.
void mostrarFrascos(const Jogo *jogo) {
    int i, j;
    char subtitulo[90];
    if (!jogo->ativa) return;
    system("clear");
    snprintf(subtitulo, sizeof(subtitulo), "POTION SORT - NIVEL %s", nomeNivel(jogo->nivel));
    titulo(subtitulo);
    printf("  " TEXTO_CIANO "Jogador: " COR_RESET "%s" COR_RESET
           "    " TEXTO_AMARELO "Jogadas: %d" COR_RESET "\n\n", jogo->nome, jogo->movimentos);
    printf("          ");
    for (j = 0; j < jogo->numFrascos; j++) printf(ESTILO_NEGRITO " F%-5d" COR_RESET, j + 1);
    printf("\n");
    linhaFrascos(jogo->numFrascos, 0);
    for (i = CAPACIDADE - 1; i >= 0; i--) {
        printf("%s", i == CAPACIDADE - 1 ? " " TEXTO_CIANO "Topo " SETA_DIR COR_RESET "  " : "          ");
        for (j = 0; j < jogo->numFrascos; j++) {
            int cor = jogo->frascos[j][i];
            printf(BOX_V);
            if (cor == 0) printf("  " TEXTO_CINZA SIM_QUADRADO_VAZIO COR_RESET "  ");
            else printf(" %s %d " COR_RESET " ", corPaleta(cor), cor);
            printf(BOX_V " ");
        }
        printf("\n");
    }
    linhaFrascos(jogo->numFrascos, 1);
    // Indicador de progresso, como no exemplo de grafico de barras.
    {
        int completos = 0;
        for (j = 0; j < jogo->numFrascos; j++) {
            int v = jogo->frascos[j][0], certo = v != 0;
            for (i = 1; i < CAPACIDADE; i++)
                if (jogo->frascos[j][i] != v) certo = 0;
            completos += certo;
        }
        printf("\n  " TEXTO_CIANO "Frascos completos: %d de %d " COR_RESET, completos, jogo->numFrascos - 2);
        printf(TEXTO_VERDE);
        repetir(BLOCO_CHEIO, completos);
        printf(COR_RESET "\n");
    }
    printf("\n  " ESTILO_SUBLINHADO "Legenda de cores" COR_RESET "\n  ");
    for (i = 1; i <= jogo->numFrascos - 2; i++)
        printf("%s %d " COR_RESET " ", corPaleta(i), i);
    printf("\n  " TEXTO_CINZA "0 / quadrado vazio = espaco livre" COR_RESET "\n");
}

int indiceTopo(const Jogo *jogo, int frasco) {
    int i;
    for (i = CAPACIDADE - 1; i >= 0; i--)
        if (jogo->frascos[frasco][i] != 0) return i;
    return -1;
}

/* ----------------- VALIDACAO E MOVIMENTOS ----------------- */
int movimentoValido(const Jogo *jogo, int origem, int destino) {
    int o, d, topoO, topoD;
    if (!jogo->ativa || jogo->frascos == NULL) {
        printf(TEXTO_VERMELHO "  Nao ha partida ativa.\n" COR_RESET); return 0;
    }
    if (origem < 1 || origem > jogo->numFrascos ||
        destino < 1 || destino > jogo->numFrascos) {
        printf(TEXTO_VERMELHO "  Frasco inexistente.\n" COR_RESET); return 0;
    }
    if (origem == destino) {
        printf(TEXTO_VERMELHO "  Origem e destino precisam ser diferentes.\n" COR_RESET); return 0;
    }
    o = origem - 1; d = destino - 1;
    topoO = indiceTopo(jogo, o);
    topoD = indiceTopo(jogo, d);
    if (topoO == -1) {
        printf(TEXTO_VERMELHO "  A origem esta vazia.\n" COR_RESET); return 0;
    }
    if (topoD == CAPACIDADE - 1) {
        printf(TEXTO_VERMELHO "  O destino esta cheio.\n" COR_RESET); return 0;
    }
    if (topoD != -1 && jogo->frascos[o][topoO] != jogo->frascos[d][topoD]) {
        printf(TEXTO_VERMELHO "  As cores no topo sao diferentes.\n" COR_RESET); return 0;
    }
    return 1;
}

int moverPocao(Jogo *jogo, int origem, int destino) {
    int o, d, topoO, topoD, cor;
    if (!movimentoValido(jogo, origem, destino)) return 0;
    o = origem - 1; d = destino - 1;
    topoO = indiceTopo(jogo, o); topoD = indiceTopo(jogo, d);
    cor = jogo->frascos[o][topoO];
    // Se o historico nao puder crescer, nao modifica a partida.
    if (!registrarMovimento(jogo, origem, destino, cor)) {
        printf(TEXTO_VERMELHO "  Memoria insuficiente para o historico.\n" COR_RESET);
        return 0;
    }
    jogo->frascos[o][topoO] = 0;
    jogo->frascos[d][topoD + 1] = cor;
    jogo->movimentos++;
    printf(TEXTO_VERDE_CLARO "  " SETA_DIR " F%d para F%d: cor %d.\n" COR_RESET,
           origem, destino, cor);
    return 1;
}

int verificarVitoria(const Jogo *jogo) {
    int i, j;
    if (!jogo->ativa) return 0;
    for (i = 0; i < jogo->numFrascos; i++) {
        int cor = jogo->frascos[i][0];
        if (cor == 0) {
            for (j = 1; j < CAPACIDADE; j++)
                if (jogo->frascos[i][j] != 0) return 0;
        } else {
            for (j = 1; j < CAPACIDADE; j++)
                if (jogo->frascos[i][j] != cor) return 0;
        }
    }
    return 1;
}

void mostrarHistorico(const Jogo *jogo) {
    int i;
    printf("\n  " ESTILO_NEGRITO "HISTORICO DE JOGADAS" COR_RESET "\n");
    if (jogo->totalHistorico == 0) {
        printf("  Nenhuma jogada registrada nesta sessao.\n"); return;
    }
    for (i = 0; i < jogo->totalHistorico; i++) {
        const Movimento *m = &jogo->historico[i];
        printf("  %3d. F%d " SETA_DIR " F%d  %s %d " COR_RESET "\n",
               i + 1, m->origem, m->destino, corPaleta(m->cor), m->cor);
    }
}

void jogar(Jogo *jogo) {
    int origem = 0, destino = 0, resultado;
    if (!jogo->ativa) { mensagemCaixa("Nenhuma partida ativa!", TEXTO_VERMELHO); return; }
    while (jogo->ativa) {
        char resp;
        mostrarFrascos(jogo);
        printf("\n  " TEXTO_CIANO "H" COR_RESET " = historico   "
               TEXTO_AMARELO "0" COR_RESET " = voltar ao menu\n");
        // Historico tambem pode ser consultado digitando H.
        {
            char linha[100], extra;
            int qtd;
            printf("  Digite os frascos de origem e destino: ");
            if (!lerLinha(linha, sizeof(linha))) return;
            if (converteMaiusculo(linha[0]) == 'H' && linha[1] == '\0') {
                mostrarHistorico(jogo); pausar(); continue;
            }
            qtd = sscanf(linha, " %d %d %c", &origem, &destino, &extra);
            if (qtd == 1 && origem == 0) resultado = 2;
            else resultado = qtd == 2 ? 1 : -1;
        }
        if (resultado == 2) {
            do {
                resp = lerComando("   Deseja voltar ao menu principal (S/N): ");
                if (resp == '\0') return;
                if (resp != 'S' && resp != 'N')
                    printf(TEXTO_VERMELHO "  Responda S ou N.\n" COR_RESET);
            } while (resp != 'S' && resp != 'N');
            if (resp == 'S') return;
            continue;
        }
        if (resultado != 1) {
            printf(TEXTO_VERMELHO "  Entrada invalida! Use dois numeros.\n" COR_RESET);
            pausar(); continue;
        }
        if (moverPocao(jogo, origem, destino) && verificarVitoria(jogo)) {
            int posicao;
            mostrarFrascos(jogo);
            mensagemCaixa("PARABENS! VOCE AJUDOU O ALQUIMISTA!", TEXTO_VERDE_CLARO);
            printf("\n  Voce fez %d movimentos.\n", jogo->movimentos);
            posicao = atualizarRanking(jogo);
            if (posicao > 0) printf(TEXTO_AMARELO "  Posicao no ranking: %d\n" COR_RESET, posicao);
            else printf("  Seu resultado nao entrou no Top 10.\n");
            jogo->ativa = 0;
            pausar();
            return;
        }
        pausar();
    }
}

/* ------------------ SALVAR E CARREGAR ------------------ */
void nomeComExtensao(char *arquivo, size_t capacidade) {
    size_t n = strlen(arquivo);
    // Aceita nomes digitados sem extensao, ou com .POTION / .potion.
    if (n >= 7) {
        const char *fim = arquivo + n - 7;
        if (strcmp(fim, ".POTION") == 0 || strcmp(fim, ".potion") == 0) return;
    }
    if (n + 7 < capacidade) strcat(arquivo, ".POTION");
    else arquivo[0] = '\0';
}

int salvarJogo(const Jogo *jogo) {
    FILE *arq;
    char arquivo[MAX_ARQUIVO];
    int i, j, erro = 0;
    if (!jogo->ativa) {
        mensagemCaixa("Nao ha jogo em andamento!", TEXTO_VERMELHO); return 0;
    }
    printf("  Nome do arquivo (sem extensao): ");
    if (!lerLinha(arquivo, sizeof(arquivo))) return 0;
    if (!arquivo[0]) { printf("  Nome vazio.\n"); return 0; }
    nomeComExtensao(arquivo, sizeof(arquivo));
    if (!arquivo[0]) { printf("  Nome grande demais.\n"); return 0; }
    arq = fopen(arquivo, "w");
    if (arq == NULL) { perror("  Erro ao salvar"); return 0; }
    // Formato solicitado: nome, nivel, movimentos, frascos (de baixo a cima).
    if (fprintf(arq, "%s.\n%c\n%d\n", jogo->nome,
                jogo->nivel == 1 ? 'F' : jogo->nivel == 2 ? 'M' : 'D',
                jogo->movimentos) < 0) erro = 1;
    for (i = 0; i < jogo->numFrascos; i++) {
        for (j = 0; j < CAPACIDADE; j++) {
            if (fprintf(arq, "%d%c", jogo->frascos[i][j],
                        j == CAPACIDADE - 1 ? '\n' : ' ') < 0) erro = 1;
        }
    }
    // Secao adicional opcional: restaura historico sem alterar as linhas obrigatorias.
    if (fprintf(arq, "HISTORICO %d\n", jogo->totalHistorico) < 0) erro = 1;
    for (i = 0; i < jogo->totalHistorico; i++) {
        Movimento m = jogo->historico[i];
        if (fprintf(arq, "%d %d %d\n", m.origem, m.destino, m.cor) < 0) erro = 1;
    }
    if (fclose(arq) != 0) erro = 1;
    if (erro) { printf(TEXTO_VERMELHO "  Erro na escrita.\n" COR_RESET); return 0; }
    printf(TEXTO_VERDE "  Partida salva em %s\n" COR_RESET, arquivo);
    return 1;
}

// Nao modifica a partida atual caso o arquivo esteja corrompido.
int carregarJogo(Jogo *jogo) {
    Jogo novo = {0};
    FILE *arq;
    char arquivo[MAX_ARQUIVO], linha[256], letra, extra;
    int nivel, i, j, qtd, lidos, c;
    printf("  Nome do arquivo salvo: ");
    if (!lerLinha(arquivo, sizeof(arquivo)) || !arquivo[0]) return 0;
    nomeComExtensao(arquivo, sizeof(arquivo));
    if (!arquivo[0]) { printf("  Nome grande demais.\n"); return 0; }
    arq = fopen(arquivo, "r");
    if (arq == NULL) { perror("  Nao foi possivel abrir"); return 0; }
    if (fgets(linha, sizeof(linha), arq) == NULL) goto erro;
    if (strlen(linha) > MAX_NOME + 1) goto erro;
    strncpy(novo.nome, linha, MAX_NOME - 1);
    novo.nome[MAX_NOME - 1] = '\0';
    // Nome salvo inclui ponto final, removido para exibicao no jogo.
    {
        size_t tamanho = strcspn(novo.nome, "\n");
        if (novo.nome[tamanho] == '\n') novo.nome[tamanho] = '\0';
        if (tamanho && novo.nome[tamanho - 1] == '.') novo.nome[tamanho - 1] = '\0';
        if (novo.nome[0] == '\0') goto erro;
    }
    if (fgets(linha, sizeof(linha), arq) == NULL) goto erro;
    if (sscanf(linha, " %c %c", &letra, &extra) != 1) goto erro;
    letra = converteMaiusculo(letra);
    nivel = letra == 'F' ? 1 : letra == 'M' ? 2 : letra == 'D' ? 3 : 0;
    if (!nivel) goto erro;
    novo.nivel = nivel;
    if (fgets(linha, sizeof(linha), arq) == NULL ||
        sscanf(linha, " %d %c", &novo.movimentos, &extra) != 1 ||
        novo.movimentos < 0) goto erro;
    qtd = nivel == 1 ? 5 : nivel == 2 ? 7 : 9;
    if (!AlocaJogos(&novo, qtd)) goto erro;
    for (i = 0; i < qtd; i++) {
        if (fgets(linha, sizeof(linha), arq) == NULL) goto erro;
        // exatamente 4 inteiros por frasco
        if (sscanf(linha, " %d %d %d %d %c",
                   &novo.frascos[i][0], &novo.frascos[i][1],
                   &novo.frascos[i][2], &novo.frascos[i][3], &extra) != 4) goto erro;
        for (j = 0; j < CAPACIDADE; j++)
            if (novo.frascos[i][j] < 0 || novo.frascos[i][j] > qtd - 2) goto erro;
        // Garante que nunca existam espacos internos no frasco.
        for (j = 1; j < CAPACIDADE; j++)
            if (novo.frascos[i][j] != 0 && novo.frascos[i][j - 1] == 0) goto erro;
    }
    // Cada cor deve ocorrer 4 vezes e as duas vagas restantes sao vazias.
    for (c = 1; c <= qtd - 2; c++) {
        int cont = 0;
        for (i = 0; i < qtd; i++)
            for (j = 0; j < CAPACIDADE; j++)
                cont += novo.frascos[i][j] == c;
        if (cont != CAPACIDADE) goto erro;
    }
    // Leitura opcional do historico para partidas desta versao.
    if (fgets(linha, sizeof(linha), arq) != NULL) {
        if (sscanf(linha, "HISTORICO %d %c", &lidos, &extra) != 1 ||
            lidos < 0 || lidos > novo.movimentos) goto erro;
        for (i = 0; i < lidos; i++) {
            int o, d, cor;
            if (fgets(linha, sizeof(linha), arq) == NULL ||
                sscanf(linha, " %d %d %d %c", &o, &d, &cor, &extra) != 3 ||
                o < 1 || o > qtd || d < 1 || d > qtd ||
                o == d || cor < 1 || cor > qtd - 2) goto erro;
            if (!registrarMovimento(&novo, o, d, cor)) goto erro;
        }
    }
    if (fclose(arq) != 0) { liberarJogo(&novo); return 0; }
    novo.ativa = 1;
    liberarJogo(jogo);
    *jogo = novo;
    printf(TEXTO_VERDE_CLARO "  Partida carregada: %s\n" COR_RESET, arquivo);
    return 1;
 erro:
    printf(TEXTO_VERMELHO "  Arquivo inexistente, incompleto ou invalido.\n" COR_RESET);
    fclose(arq);
    liberarJogo(&novo);
    return 0;
}

/* ----------------- RANKING EM ARQUIVO BINARIO ----------------- */
int compararRanking(const void *a, const void *b) {
    const Ranking *x = (const Ranking *)a, *y = (const Ranking *)b;
    if (x->movimentos != y->movimentos) return x->movimentos < y->movimentos ? -1 : 1;
    if (x->nivel != y->nivel) return x->nivel > y->nivel ? -1 : 1;
    return strcmp(x->nome, y->nome);
}

int lerRanking(Ranking lista[MAX_RANKING]) {
    FILE *arq = fopen("ranking.rnk", "rb");
    size_t n;
    if (arq == NULL) return 0;
    n = fread(lista, sizeof(Ranking), MAX_RANKING, arq);
    fclose(arq);
    qsort(lista, n, sizeof(Ranking), compararRanking);
    return (int)n;
}

int atualizarRanking(const Jogo *jogo) {
    Ranking lista[MAX_RANKING + 1], antigo[MAX_RANKING];
    Ranking novo = {{0}, 0, 0};
    FILE *arq;
    int n = lerRanking(antigo), i, pos = 0;
    for (i = 0; i < n; i++) lista[i] = antigo[i];
    strcpy(novo.nome, jogo->nome);
    novo.nivel = jogo->nivel;
    novo.movimentos = jogo->movimentos;
    lista[n++] = novo;
    qsort(lista, (size_t)n, sizeof(Ranking), compararRanking);
    // Encontra a posicao do registro recem-gerado (empates iguais sao indistinguiveis).
    for (i = 0; i < n && i < MAX_RANKING; i++)
        if (lista[i].nivel == novo.nivel && lista[i].movimentos == novo.movimentos &&
            strcmp(lista[i].nome, novo.nome) == 0) { pos = i + 1; break; }
    arq = fopen(ARQUIVO_RANKING, "wb");
    if (arq == NULL) { perror("  Erro ao abrir ranking"); return 0; }
    if (fwrite(lista, sizeof(Ranking), n < MAX_RANKING ? (size_t)n : MAX_RANKING, arq) !=
        (n < MAX_RANKING ? (size_t)n : MAX_RANKING)) {
        printf("  Falha ao atualizar ranking.\n"); pos = 0;
    }
    if (fclose(arq) != 0) pos = 0;
    return pos;
}

void mostrarRanking(void) {
    Ranking lista[MAX_RANKING];
    int n = lerRanking(lista), i;
    system("clear"); 
    titulo("RANKING - TOP 10");
    if (!n) { mensagemCaixa("Ainda nao ha vencedores.", TEXTO_AMARELO); return; }
    printf("  " BOX_SE); repetir(BOX_H, 50); printf(BOX_SD "\n");
    printf("  " BOX_V " %-4s %-25s %-7s %-8s " BOX_V "\n", "Pos", "Jogador", "Nivel", "Jogadas");
    printf("  " BOX_TE); repetir(BOX_H, 50); printf(BOX_TD "\n");
    for (i = 0; i < n; i++) {
        printf("  " BOX_V " %s%2d" COR_RESET "   %-25.25s %-7s %-8d " BOX_V "\n",
               i < 3 ? TEXTO_AMARELO : TEXTO_PADRAO,
               i + 1, lista[i].nome, nomeNivel(lista[i].nivel), lista[i].movimentos);
    }
    printf("  " BOX_IE); repetir(BOX_H, 50); printf(BOX_ID "\n");
    printf("\n  " TEXTO_CINZA "Desempate: dificil > medio > facil." COR_RESET "\n");
}

/* -------------------- MENU E INSTRUCOES -------------------- */
void mostrarAjuda(void) {
    system("clear");
    titulo("INSTRUCOES - POTION SORT");
    printf("  " TEXTO_CIANO SIM_BOLA " OBJETIVO" COR_RESET "\n");
    printf("  Separe as cores ate cada frasco ficar vazio ou cheio\n");
    printf("  com quatro unidades do mesmo numero.\n\n");
    printf("  " TEXTO_CIANO SIM_TRI_DIR " COMO JOGAR" COR_RESET "\n");
    printf("  Digite dois numeros: origem e destino (ex.: 1 4).\n");
    printf("  Cada jogada move UMA unidade do topo.\n");
    printf("  Destino: vazio ou topo da mesma cor; nao pode estar cheio.\n");
    printf("  Um movimento invalido nao conta.\n\n");
    printf("  " TEXTO_CIANO SIM_TRI_DIR " COMANDOS" COR_RESET "\n");
    printf("  N novo  P continuar  C carregar  R ranking  S salvar  A ajuda  X sair\n");
    printf("  No jogo: 0 volta ao menu | H consulta historico.\n\n");
    printf("  " ESTILO_SUBLINHADO "PALETA" COR_RESET "\n  ");
    for (int i = 1; i <= PALETA_TAMANHO; i++)
        printf("%s %d " COR_RESET " ", corPaleta(i), i);
    printf("\n\n  " ESTILO_ITALICO "Os frascos sao lidos do fundo para o topo." COR_RESET "\n");
    printf("  " ESTILO_INVERTIDO "  DICA  " COR_RESET " Sempre preserve dois frascos de apoio.\n");
    printf("  " TEXTO_256(208) SIM_PONTO_GRANDE "" COR_RESET
           "  " TEXTO_CINZA "Ranking: 10 menores contagens de movimentos." COR_RESET "\n");
    // Demonstracao das alternativas do roteiro: fundo 256 e blocos.
    printf("  " TEXTO_CIANO "Exemplo visual: " COR_RESET);
    usarFundo256(33); printf("  1  " COR_RESET " ");
    usarFundo256(196); printf("  2  " COR_RESET " ");
    printf(FUNDO_256(208) "  7  " COR_RESET " ");
    printf(TEXTO_VERDE " " BLOCO_CHEIO BLOCO_SUPERIOR BLOCO_INFERIOR
           BLOCO_ESQUERDO BLOCO_DIREITO SOMBRA_LEVE SOMBRA_MEDIA SOMBRA_FORTE COR_RESET "\n");
}

void exibirMenu(void) {
    system("clear");
    titulo("POTION SORT - EM C");
    printf("  " TEXTO_VERDE SIM_TRI_DIR COR_RESET " N - Novo jogo\n");
    printf("  " TEXTO_VERDE SIM_TRI_DIR COR_RESET " P - Continuar partida\n");
    printf("  " TEXTO_AZUL SIM_TRI_DIR COR_RESET " C - Carregar jogo salvo\n");
    printf("  " TEXTO_AMARELO SIM_TRI_DIR COR_RESET " R - Visualizar ranking\n");
    printf("  " TEXTO_MAGENTA SIM_TRI_DIR COR_RESET " S - Salvar\n");
    printf("  " TEXTO_CIANO SIM_TRI_DIR COR_RESET " A - Instrucoes\n");
    printf("  " TEXTO_VERMELHO SIM_TRI_DIR COR_RESET " X - Sair\n\n");
}

int main(void) {
    Jogo jogo = {0};
    char opcao, resp;
    int sair = 0;
    srand((unsigned int)time(NULL));
    do {
        exibirMenu();
        if (jogo.ativa) printf("  " TEXTO_VERDE "Partida em andamento: %s (%d jogadas)" COR_RESET "\n\n",
                               jogo.nome, jogo.movimentos);
        opcao = lerComando("  Escolha uma opcao: ");
        if (opcao == '\0') opcao = SAIR;
        switch (opcao) {
            case NOVO_JOGO:
                if (jogo.ativa) {
                    resp = lerComando("  Substituir partida atual? (S/N): ");
                    if (resp != 'S') break;
                }
                novoJogo(&jogo);
                if (jogo.ativa) jogar(&jogo);
                break;
            case CONTINUAR:
                if (jogo.ativa) jogar(&jogo);
                else { mensagemCaixa("Nao ha jogo em andamento!", TEXTO_VERMELHO); pausar(); }
                break;
            case CARREGAR:
                if (jogo.ativa) {
                    resp = lerComando("  Substituir partida atual? (S/N): ");
                    if (resp != 'S') break;
                }
                if (carregarJogo(&jogo)) jogar(&jogo);
                else pausar();
                break;
            case RANKING_OP: mostrarRanking(); pausar(); break;
            case SALVAR: (void)salvarJogo(&jogo); pausar(); break;
            case AJUDA: mostrarAjuda(); pausar(); break;
            case SAIR:
                if (jogo.ativa) {
                    resp = lerComando("  Deseja salvar antes de sair? (S/N): ");
                    if (resp == 'S') {
                        if (!salvarJogo(&jogo)) {
                            resp = lerComando("  Sair sem salvar? (S/N): ");
                            if (resp != 'S') break;
                        }
                    }
                }
                sair = 1;
                break;
            default:
                printf(TEXTO_VERMELHO "  Opcao invalida!\n" COR_RESET);
                pausar();
        }
    } while (!sair);
    liberarJogo(&jogo);
    return 0;
}
