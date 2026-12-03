// DuoFit - Fase de Basquete

#include "duofit.h"

#define REGRAS   1
#define JOGO     2
#define VITORIA  3
#define DERROTA  4

#define LINHA_3    470
#define RICO_MAX_X 750
#define ARO_Y      300
#define ARO_X1     990
#define ARO_X2     1070
#define TABELA_X   1072
#define TABELA_Y1  160
#define TABELA_Y2  310

#define META_PONTOS 10
#define MAX_PASSOS  2

int jogar_basquete(void) {

    int retorno = VOLTAR_MENU;
    ALLEGRO_TIMER* timer = al_create_timer(1.0 / 60);
    ALLEGRO_EVENT_QUEUE* fila = criar_fila(timer);

    ALLEGRO_COLOR branco = al_map_rgb(255, 255, 255);
    ALLEGRO_COLOR preto = al_map_rgb(0, 0, 0);

    int estado = REGRAS;

    float ricoX = 150, ricoY = CHAO - RICO_A, ricoVelY = 0;
    int direcao = 1;             // 1 = direita, -1 = esquerda
    int tempoAndando = 0;
    bool noChao = true;
    bool jaMexeuNoAr = false;

    bool comBola = true;
    int passos = 0;
    int tempoDrible = 0;
    float bolaX = 0, bolaY = 0, bolaVelX = 0, bolaVelY = 0;
    float forca = 0;
    float variacaoForca = 2;
    bool deTres = false;
    bool voltando = false;       // a bola ja quicou no chao e esta voltando para o Rico?

    int pontos = 0, arremessos = 0, cestas = 0;
    bool andada = false;
    char* resultado = NULL;
    int tempoResultado = 0;
    bool reiniciar = true;

    bool rodando = true, redesenhar = false;
    char texto[100], texto2[100];

    al_start_timer(timer);

    while (rodando) {

        ALLEGRO_EVENT evento;
        al_wait_for_event(fila, &evento);
        clique_vira_enter(&evento);

        if (verificar_saida(evento) != -1) {
            retorno = verificar_saida(evento);
            rodando = false;
        }

        if (rodando && evento.type == ALLEGRO_EVENT_KEY_DOWN) {
            int tecla = evento.keyboard.keycode;

            if ((estado == REGRAS || estado == DERROTA) && tecla == ALLEGRO_KEY_ENTER) {
                pontos = 0; arremessos = 0; cestas = 0; andada = false; resultado = NULL;
                reiniciar = true;
                estado = JOGO;
            }
            else if (estado == VITORIA && tecla == ALLEGRO_KEY_ENTER) {
                char* opcoes[3] = { "1 ponto", "2 pontos", "3 pontos" };
                retorno = fazer_pergunta("BASQUETE",
                    "Quanto vale uma cesta feita de tras da linha de 3 pontos?", opcoes, 2,
                    "Vale 3 pontos. Dentro da linha, a cesta vale 2.",
                    calcular_pontos(arremessos - cestas, 2), true);
                rodando = false;
            }
            else if (estado == JOGO && andada) {
                if (tecla == ALLEGRO_KEY_ENTER) andada = false;
            }
            else if (estado == JOGO && resultado == NULL) {

                if (mover_rico(tecla, MAX_PASSOS, comBola, &ricoX, &ricoVelY, &direcao, &noChao,
                    &jaMexeuNoAr, &tempoAndando, &passos, &tempoDrible)) {
                    andada = true;
                }

                if (tecla == ALLEGRO_KEY_SPACE && comBola && tempoDrible == 0) {
                    bolaX = ricoX + (direcao == 1 ? 105 : -5);
                    bolaY = ricoY + (noChao ? 100 : 20);

                    // sai a uns 67 graus (cos = 0.39, sen = 0.92); mais forca, mais longe
                    float velocidade = 14 + forca * 0.12;
                    bolaVelX = velocidade * 0.39 * direcao;
                    bolaVelY = -velocidade * 0.92;

                    deTres = (ricoX + RICO_L / 2 <= LINHA_3);
                    comBola = false;
                    arremessos++;
                }
            }
        }

        if (evento.type == ALLEGRO_EVENT_TIMER) redesenhar = true;

        if (evento.type == ALLEGRO_EVENT_TIMER && estado == JOGO) {

            if (reiniciar) {
                ricoX = 150; ricoY = CHAO - RICO_A; ricoVelY = 0; noChao = true; direcao = 1;
                comBola = true; passos = 0; tempoDrible = 0;
                reiniciar = false;
            }

            atualizar_pulo(&ricoY, &ricoVelY, &noChao);

            if (ricoX < 0) ricoX = 0;
            if (ricoX > RICO_MAX_X) ricoX = RICO_MAX_X;

            if (tempoAndando > 0) tempoAndando--;
            if (tempoDrible > 0) tempoDrible--;

            if (comBola) {
                forca = forca + variacaoForca;
                if (forca >= 100 || forca <= 0) variacaoForca = -variacaoForca;
            }

            if (!comBola && resultado == NULL) {

                float meioAntesY = bolaY + BOLA_T / 2;

                bolaX = bolaX + bolaVelX;
                bolaY = bolaY + bolaVelY;
                bolaVelY = bolaVelY + 0.5;

                float meioX = bolaX + BOLA_T / 2;
                float meioY = bolaY + BOLA_T / 2;

                // bateu na tabela: volta mais devagar (pode entrar de tabela)
                if (bolaVelX > 0 && bolaX + BOLA_T >= TABELA_X && meioY >= TABELA_Y1 && meioY <= TABELA_Y2) {
                    bolaX = TABELA_X - BOLA_T;
                    bolaVelX = -bolaVelX * 0.6;
                }

                // cesta: o meio da bola passa pela altura do aro DESCENDO e dentro do aro
                if (bolaVelY > 0 && meioAntesY < ARO_Y && meioY >= ARO_Y &&
                    meioX >= ARO_X1 + 8 && meioX <= ARO_X2 - 8) {
                    resultado = deTres ? "CESTA DE 3!" : "CESTA DE 2!";
                    pontos = pontos + (deTres ? 3 : 2);
                    cestas++;
                    bolaVelX = 0;
                    tocar_som_gol();
                }
                else if (bolaY + BOLA_T >= CHAO) resultado = "ERROU!";
                else if (bolaX > LARGURA || bolaX < -BOLA_T) resultado = "PARA FORA!";

                if (resultado != NULL) {
                    tempoResultado = 120;
                    voltando = false;
                }
            }

            if (resultado != NULL) {

                // enquanto a mensagem aparece, a bola quica no chao e volta para o Rico
                bolaY = bolaY + bolaVelY;
                bolaVelY = bolaVelY + 0.5;
                if (bolaY + BOLA_T >= CHAO) {
                    bolaY = CHAO - BOLA_T;
                    bolaVelY = -bolaVelY * 0.75;
                    voltando = true;
                }

                if (!voltando) bolaX = bolaX + bolaVelX;
                else {
                    float maoX = ricoX + (direcao == 1 ? 102 : -3);
                    bolaX = bolaX + (maoX - bolaX) / tempoResultado;
                    if (tempoResultado <= 20) bolaY = bolaY + (ricoY + 100 - bolaY) / tempoResultado;
                }

                tempoResultado--;
                if (tempoResultado <= 0) {
                    resultado = NULL;
                    reiniciar = true;
                    if (pontos >= META_PONTOS) estado = VITORIA;
                    else if (arremessos >= MAX_TENTATIVAS) estado = DERROTA;
                }
            }
        }

        if (rodando && redesenhar && al_is_event_queue_empty(fila)) {

            redesenhar = false;

            if (estado == REGRAS) {
                char* regras[5] = { "1. Com a bola na mao, no maximo 2 passos (senao e ANDADA).",
                    "2. Aperte S para quicar a bola e ganhar mais 2 passos.",
                    "3. A barra de forca define a distancia do arremesso.",
                    "4. De tras da linha branca, a cesta vale 3 pontos!",
                    "5. Pode pular (W) e arremessar no ar. Bola na tabela vale!" };
                tela_regras("BASQUETE", regras, "Faca 10 pontos em 7 tentativas para passar de fase.", bola, 80, 80);
            }
            else if (estado == VITORIA || estado == DERROTA) {
                sprintf(texto, "Pontos: %d / %d  |  Cestas: %d  |  Arremessos: %d / %d", pontos, META_PONTOS, cestas, arremessos, MAX_TENTATIVAS);
                if (estado == VITORIA) sprintf(texto2, "Pontos da fase: %d  (30 - 2 por arremesso errado)", calcular_pontos(arremessos - cestas, 2));
                else sprintf(texto2, "Voce precisa fazer 10 pontos em 7 tentativas.");
                tela_fim(estado == VITORIA, texto, texto2);
            }
            else {
                al_clear_to_color(al_map_rgb(215, 235, 245));
                al_draw_filled_rectangle(0, CHAO, LARGURA, ALTURA, al_map_rgb(40, 90, 170));
                al_draw_filled_rectangle(900, CHAO, LARGURA, ALTURA, al_map_rgb(240, 140, 40));

                al_draw_line(LINHA_3, CHAO, LINHA_3, CHAO + 45, branco, 5);
                al_draw_text(fonte, branco, LINHA_3 - 10, CHAO + 8, ALLEGRO_ALIGN_RIGHT, "3 PONTOS");

                al_draw_filled_rectangle(1150, 200, 1162, CHAO, al_map_rgb(90, 90, 90));
                al_draw_filled_rectangle(1088, 225, 1156, 235, al_map_rgb(90, 90, 90));
                al_draw_filled_rectangle(TABELA_X, TABELA_Y1, TABELA_X + 16, TABELA_Y2, branco);
                al_draw_rectangle(TABELA_X, TABELA_Y1, TABELA_X + 16, TABELA_Y2, preto, 3);
                al_draw_line(ARO_X1, ARO_Y, TABELA_X, ARO_Y, al_map_rgb(220, 30, 30), 6);
                for (int i = 0; i <= 4; i++) {
                    al_draw_line(ARO_X1 + 5 + i * 18, ARO_Y + 3, ARO_X1 + 15 + i * 13, ARO_Y + 50, branco, 2);
                }

                sprintf(texto, "Pontos: %d / %d    Passos: %d / %d    Tentativas: %d / %d",
                    pontos, META_PONTOS, passos, MAX_PASSOS, arremessos, MAX_TENTATIVAS);
                escrever(fonte, preto, 20, texto);
                desenhar_barra(forca);

                desenhar_rico(ricoX, ricoY, direcao, noChao, tempoAndando);
                if (comBola) desenhar_bola_na_mao(ricoX, ricoY, direcao, noChao, tempoDrible);
                else desenhar(bola, bolaX, bolaY, BOLA_T, BOLA_T, 0);

                char* teclas[6] = { "A", "D", "W", "S", "ESPACO", "ESC" };
                char* acoes[6] = { NULL, "andar", "pular", "quicar", "arremessar", "menu" };
                desenhar_legenda(6, teclas, acoes);
                if (resultado != NULL) escrever(fonteGrande, al_map_rgb(255, 140, 0), 200, resultado);

                if (andada) caixa_aviso("ANDADA!", "Mais de 2 passos segurando a bola.", "Quique a bola (S) para andar mais.");
            }

            al_flip_display();
        }
    }

    al_destroy_timer(timer);
    al_destroy_event_queue(fila);
    return retorno;
}
