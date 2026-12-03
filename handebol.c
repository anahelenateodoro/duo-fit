// DuoFit - Fase de Handebol

#include "duofit.h"
#include <stdlib.h>

#define REGRAS    1
#define HANDEBOL  2
#define VITORIA   3
#define DERROTA   4

#define AREA       780
#define GOL_X      1110
#define GOL_Y      330
#define GOLEIRO_L  130
#define GOLEIRO_A  200

bool colidiu(float x1, float y1, float l1, float a1, float x2, float y2, float l2, float a2) {
    bool sobrepoeX = (x1 < x2 + l2) && (x1 + l1 > x2);
    bool sobrepoeY = (y1 < y2 + a2) && (y1 + a1 > y2);
    return sobrepoeX && sobrepoeY;
}

int jogar_handebol(void) {

    int retorno = VOLTAR_MENU;
    ALLEGRO_TIMER* timer = al_create_timer(1.0 / 60);
    ALLEGRO_EVENT_QUEUE* fila = criar_fila(timer);

    ALLEGRO_COLOR branco = al_map_rgb(255, 255, 255);

    int estado = REGRAS;

    float ricoX = 150, ricoY = CHAO - RICO_A, ricoVelY = 0;
    int direcao = 1;             // 1 = olhando para a direita, -1 = para a esquerda
    int tempoAndando = 0;
    bool noChao = true;
    bool jaMexeuNoAr = false;    // no ar ele so pode mudar de lugar 1 vez

    bool comBola = true;
    int passos = 0;
    int tempoDrible = 0;
    float bolaX = 0, bolaY = 0, bolaVelX = 0, bolaVelY = 0;
    float forca = 0;
    float variacaoForca = 2;

    float goleiroX = 960, goleiroY = CHAO - GOLEIRO_A;
    float goleiroVelX = -2;
    float goleiroVelY = 0;       // diferente de 0 = esta pulando
    bool goleiroDecidiu = false;

    int gols = 0, arremessos = 0;
    int infracao = 0;            // 0 = nenhuma, 1 = mais de 3 passos, 2 = pisou na area
    char* resultado = NULL;      // texto "GOOOL!" etc. NULL = sem mensagem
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
                gols = 0; arremessos = 0; infracao = 0; resultado = NULL;
                reiniciar = true;
                estado = HANDEBOL;
            }
            else if (estado == VITORIA && tecla == ALLEGRO_KEY_ENTER) {
                if (faseLiberada < 2) faseLiberada = 2;
                char* opcoes[3] = { "2 passos", "3 passos", "5 passos" };
                retorno = fazer_pergunta("HANDEBOL",
                    "Quantos passos pode dar quem esta segurando a bola?", opcoes, 1,
                    "No maximo 3 passos. Para andar mais, e preciso quicar a bola.",
                    calcular_pontos(arremessos - gols, 2), false);
                rodando = false;
            }
            else if (estado == HANDEBOL && infracao != 0) {
                if (tecla == ALLEGRO_KEY_ENTER) {
                    if (infracao == 2) reiniciar = true;
                    infracao = 0;
                }
            }
            else if (estado == HANDEBOL && resultado == NULL) {

                if (mover_rico(tecla, 3, comBola, &ricoX, &ricoVelY, &direcao, &noChao,
                    &jaMexeuNoAr, &tempoAndando, &passos, &tempoDrible)) {
                    infracao = 1;
                }

                if (tecla == ALLEGRO_KEY_SPACE && comBola && tempoDrible == 0) {
                    bolaX = ricoX + (direcao == 1 ? 105 : -5);
                    bolaY = ricoY + (noChao ? 100 : 20);
                    bolaVelX = 18 * direcao;
                    bolaVelY = -1 - forca * 0.12;
                    comBola = false;
                    goleiroDecidiu = false;
                    arremessos++;
                }
            }
        }

        if (evento.type == ALLEGRO_EVENT_TIMER) redesenhar = true;

        if (evento.type == ALLEGRO_EVENT_TIMER && estado == HANDEBOL) {

            if (reiniciar) {
                ricoX = 150; ricoY = CHAO - RICO_A; ricoVelY = 0; noChao = true; direcao = 1;
                comBola = true; passos = 0; tempoDrible = 0;
                goleiroX = 960; goleiroY = CHAO - GOLEIRO_A; goleiroVelY = 0;
                reiniciar = false;
            }

            atualizar_pulo(&ricoY, &ricoVelY, &noChao);

            if (ricoX < 0) ricoX = 0;
            if (ricoX > LARGURA - RICO_L) ricoX = LARGURA - RICO_L;

            if (tempoAndando > 0) tempoAndando--;
            if (tempoDrible > 0) tempoDrible--;

            if (comBola && noChao && infracao == 0 && ricoX + RICO_L / 2 > AREA) infracao = 2;

            if (comBola) {
                forca = forca + variacaoForca;
                if (forca >= 100 || forca <= 0) variacaoForca = -variacaoForca;
            }

            goleiroX = goleiroX + goleiroVelX;
            if (goleiroX < 900 || goleiroX > 975) goleiroVelX = -goleiroVelX;

            if (!comBola && resultado == NULL) {

                bolaX = bolaX + bolaVelX;
                bolaY = bolaY + bolaVelY;
                bolaVelY = bolaVelY + 0.4;

                if (bolaY + BOLA_T >= CHAO) {
                    bolaY = CHAO - BOLA_T;
                    bolaVelY = -bolaVelY * 0.6;
                }

                if (!goleiroDecidiu && bolaX > goleiroX - 280) {
                    goleiroDecidiu = true;
                    if (rand() % 2 == 1) goleiroVelY = -15;
                }

                // bateu na goleira? (uso uma caixa um pouco menor que a imagem)
                if (colidiu(bolaX, bolaY, BOLA_T, BOLA_T, goleiroX + 25, goleiroY + 20, GOLEIRO_L - 50, GOLEIRO_A - 20)) {
                    resultado = "DEFESA DA GOLEIRA!";
                }
                else if (bolaX + BOLA_T >= GOL_X) {
                    if (bolaY >= GOL_Y) {
                        resultado = "GOOOL!";
                        gols++;
                        tocar_som_gol();
                    }
                    else resultado = "PARA FORA!";
                }
                else if (bolaX < -BOLA_T) resultado = "PARA FORA!";

                if (resultado != NULL) tempoResultado = 90;
            }

            if (goleiroVelY != 0) {
                goleiroY = goleiroY + goleiroVelY;
                goleiroVelY = goleiroVelY + 0.8;
                if (goleiroY >= CHAO - GOLEIRO_A) {
                    goleiroY = CHAO - GOLEIRO_A;
                    goleiroVelY = 0;
                }
            }

            if (resultado != NULL) {
                tempoResultado--;
                if (tempoResultado <= 0) {
                    resultado = NULL;
                    reiniciar = true;
                    if (gols >= 3) estado = VITORIA;
                    else if (arremessos >= MAX_TENTATIVAS) estado = DERROTA;
                }
            }
        }

        if (rodando && redesenhar && al_is_event_queue_empty(fila)) {

            redesenhar = false;

            if (estado == REGRAS) {
                char* regras[5] = { "1. Com a bola na mao, no maximo 3 passos.",
                    "2. Aperte S para quicar a bola e ganhar mais 3 passos.",
                    "3. Nao pise na area do goleiro segurando a bola.",
                    "4. Mas pode pular na area e arremessar antes de cair!",
                    "5. A barra de forca define a altura do arremesso." };
                tela_regras("HANDEBOL", regras, "Faca 3 gols em 7 tentativas para passar de fase.", bola, 80, 80);
            }
            else if (estado == VITORIA || estado == DERROTA) {
                sprintf(texto, "Gols: %d / 3  |  Arremessos: %d / %d", gols, arremessos, MAX_TENTATIVAS);
                if (estado == VITORIA) sprintf(texto2, "Pontos da fase: %d  (30 - 2 por arremesso errado)", calcular_pontos(arremessos - gols, 2));
                else sprintf(texto2, "Voce precisa fazer 3 gols em 7 tentativas.");
                tela_fim(estado == VITORIA, texto, texto2);
            }
            else {
                al_clear_to_color(al_map_rgb(215, 235, 245));
                al_draw_filled_rectangle(0, CHAO, AREA, ALTURA, al_map_rgb(176, 196, 214));
                al_draw_filled_rectangle(AREA, CHAO, LARGURA, ALTURA, al_map_rgb(143, 168, 192));
                al_draw_line(0, CHAO, LARGURA, CHAO, branco, 4);
                al_draw_line(AREA, CHAO, AREA, CHAO + 45, branco, 5);

                al_draw_filled_rectangle(GOL_X - 8, GOL_Y, GOL_X, CHAO, al_map_rgb(220, 30, 30));
                al_draw_filled_rectangle(GOL_X - 8, GOL_Y - 8, LARGURA, GOL_Y, al_map_rgb(220, 30, 30));

                sprintf(texto, "Gols: %d / 3    Passos: %d / 3    Tentativas: %d / %d", gols, passos, arremessos, MAX_TENTATIVAS);
                escrever(fonte, al_map_rgb(0, 0, 0), 20, texto);
                desenhar_barra(forca);

                // goleira: a imagem do pulo olha para a direita, entao espelho
                // andando, ela fica espelhada quando vai para a esquerda
                if (goleiroVelY != 0) desenhar(anaPulando, goleiroX, goleiroY, GOLEIRO_L, GOLEIRO_A, ALLEGRO_FLIP_HORIZONTAL);
                else desenhar(anaAndando, goleiroX, goleiroY, GOLEIRO_L, GOLEIRO_A, goleiroVelX < 0 ? ALLEGRO_FLIP_HORIZONTAL : 0);

                desenhar_rico(ricoX, ricoY, direcao, noChao, tempoAndando);
                if (comBola) desenhar_bola_na_mao(ricoX, ricoY, direcao, noChao, tempoDrible);
                else if (resultado == NULL) desenhar(bola, bolaX, bolaY, BOLA_T, BOLA_T, 0);

                char* teclas[6] = { "A", "D", "W", "S", "ESPACO", "ESC" };
                char* acoes[6] = { NULL, "andar", "pular", "quicar", "arremessar", "menu" };
                desenhar_legenda(6, teclas, acoes);
                if (resultado != NULL) escrever(fonteGrande, al_map_rgb(255, 140, 0), 200, resultado);

                if (infracao == 1) caixa_aviso("INFRACAO!", "Mais de 3 passos segurando a bola.", "Quique a bola (S) para andar mais.");
                if (infracao == 2) caixa_aviso("INFRACAO!", "Voce pisou na area com a bola.", "Pule e arremesse antes de cair!");
            }

            al_flip_display();
        }
    }

    al_destroy_timer(timer);
    al_destroy_event_queue(fila);
    return retorno;
}
