#include <SDL2/SDL.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <math.h>

// --- PARÂMETROS DA SIMULAÇÃO (MACROS) ---
#define LARGURA_JANELA 800
#define ALTURA_JANELA 600
#define RAIO_ESFERA 20.0     // Raio das esferas (em pixels)
#define DT 0.01              // Intervalo de tempo de integração (Delta t)
#define VELOCIDADE_MAX_INICIAL 150.0 // Velocidade máxima inicial (em pixels/s)
#define VELOCIDADE_MIN_INICIAL 50.0  // Velocidade mínima inicial

// Estrutura para representar uma Esfera
typedef struct {
    float x, y;     // Posição
    float vx, vy;   // Velocidade
    float r;        // Raio
    Uint8 cor_r, cor_g, cor_b; // Cor RGB
} Esfera;

// --- PROTÓTIPOS DAS FUNÇÕES ---
void desenhar_circulo_preenchido(SDL_Renderer* renderizador, int centroX, int centroY, int raio);
void inicializar_esferas(Esfera *esferas, int num_esferas);
void atualizar_posicoes(Esfera *esferas, int num_esferas, float dt);
void tratar_colisao_parede(Esfera *e);
void tratar_colisao_esferas(Esfera *e1, Esfera *e2);
void verificar_e_resolver_colisoes(Esfera *esferas, int num_esferas);

// --- FUNÇÕES AUXILIARES ---

// Desenha um círculo preenchido (adaptado para SDL puro)
void desenhar_circulo_preenchido(SDL_Renderer* renderizador, int centroX, int centroY, int raio) {
    for (int y = -raio; y <= raio; y++) {
        for (int x = -raio; x <= raio; x++) {
            if (x * x + y * y <= raio * raio) {
                SDL_RenderDrawPoint(renderizador, centroX + x, centroY + y);
            }
        }
    }
}

// Inicializa as esferas com posições e velocidades aleatórias
void inicializar_esferas(Esfera *esferas, int num_esferas) {
    srand(time(NULL));

    for (int i = 0; i < num_esferas; i++) {
        Esfera *e = &esferas[i];

        e->r = RAIO_ESFERA;

        // Gera cor aleatória (entre 55 e 254 para maior visibilidade no fundo preto)
        e->cor_r = (rand() % 200) + 55;
        e->cor_g = (rand() % 200) + 55;
        e->cor_b = (rand() % 200) + 55;

        // Garante que as esferas iniciem sem sobreposição e dentro da borda
        int sobreposicao = 1;
        while (sobreposicao) {
            sobreposicao = 0;
            // Posição aleatória dentro dos limites (com margem do raio)
            e->x = (float)(rand() % (LARGURA_JANELA - 2 * (int)e->r)) + e->r;
            e->y = (float)(rand() % (ALTURA_JANELA - 2 * (int)e->r)) + e->r;

            // Verifica sobreposição com esferas já criadas
            for (int j = 0; j < i; j++) {
                float dx = e->x - esferas[j].x;
                float dy = e->y - esferas[j].y;
                float dist_sq = dx * dx + dy * dy;
                // Colisão ocorre se a distância ao quadrado for menor que (2R)^2
                if (dist_sq < 4.0 * e->r * e->r) {
                    sobreposicao = 1; // Sobremposição detectada, tenta nova posição
                    break;
                }
            }
        }

        // Velocidade aleatória
        float angulo = (float)rand() / RAND_MAX * 2.0 * M_PI; // Ângulo em radianos
        float velocidade = (float)(rand() % (int)(VELOCIDADE_MAX_INICIAL - VELOCIDADE_MIN_INICIAL)) + VELOCIDADE_MIN_INICIAL;

        e->vx = velocidade * cosf(angulo);
        e->vy = velocidade * sinf(angulo);
    }
}

// --- FÍSICA E COLISÕES ---

// Atualiza a posição das esferas
void atualizar_posicoes(Esfera *esferas, int num_esferas, float dt) {
    for (int i = 0; i < num_esferas; i++) {
        Esfera *e = &esferas[i];
        // Nova Posição = Posição Atual + Velocidade * Delta Tempo
        e->x += e->vx * dt;
        e->y += e->vy * dt;
    }
}

// Trata a colisão de uma esfera com as paredes
void tratar_colisao_parede(Esfera *e) {
    // Colisão com as paredes verticais (esquerda/direita)
    if (e->x < e->r) {
        e->x = e->r;    // Reposiciona na borda
        e->vx *= -1.0; // Inverte a velocidade x (reflexão elástica)
    } else if (e->x > LARGURA_JANELA - e->r) {
        e->x = LARGURA_JANELA - e->r; // Reposiciona na borda
        e->vx *= -1.0; // Inverte a velocidade x
    }

    // Colisão com as paredes horizontais (superior/inferior)
    if (e->y < e->r) {
        e->y = e->r;    // Reposiciona na borda
        e->vy *= -1.0; // Inverte a velocidade y
    } else if (e->y > ALTURA_JANELA - e->r) {
        e->y = ALTURA_JANELA - e->r; // Reposiciona na borda
        e->vy *= -1.0; // Inverte a velocidade y
    }
}

// Trata a colisão elástica entre duas esferas de massa igual
void tratar_colisao_esferas(Esfera *e1, Esfera *e2) {
    float dx = e1->x - e2->x;
    float dy = e1->y - e2->y;
    float dist_sq = dx * dx + dy * dy;
    // min_dist_sq é (2R)^2. O 4.0 é 2^2, pois a distância mínima é 2*R.
    float min_dist_sq = 4.0 * e1->r * e1->r;

    // 1. Verifica se houve colisão (distância ao quadrado <= min_dist_sq)
    if (dist_sq <= min_dist_sq && dist_sq > 0.0) {
        // 2. Resolve a sobreposição (evita que fiquem "presas")
        float dist = sqrtf(dist_sq);
        float sobreposicao = (e1->r + e2->r) - dist; // Profundidade da sobreposição

        // Vetor normal (direção da colisão)
        float nx = dx / dist;
        float ny = dy / dist;

        // Move as esferas para fora da sobreposição (metade para cada)
        e1->x += 0.5 * sobreposicao * nx;
        e1->y += 0.5 * sobreposicao * ny;
        e2->x -= 0.5 * sobreposicao * nx;
        e2->y -= 0.5 * sobreposicao * ny;

        // 3. Aplica a física da Colisão Elástica (para massas iguais)

        // Vetor velocidade relativa (v_rel = v1 - v2)
        float vrel_x = e1->vx - e2->vx;
        float vrel_y = e1->vy - e2->vy;

        // Componente da velocidade relativa na direção normal (v_rel . n)
        float v_proj = vrel_x * nx + vrel_y * ny;

        // Se estiverem se afastando, ignora a colisão
        if (v_proj > 0.0) {
            return;
        }

        // Fator de Impulso (para massas iguais e colisão elástica e=1)
        float impulso = -v_proj;

        // Atualiza as velocidades (v1' = v1 + impulso * n; v2' = v2 - impulso * n)
        e1->vx += impulso * nx;
        e1->vy += impulso * ny;

        e2->vx -= impulso * nx;
        e2->vy -= impulso * ny;
    }
}

// Loop principal de física: testa todas as colisões
void verificar_e_resolver_colisoes(Esfera *esferas, int num_esferas) {
    // 1. Colisão entre as esferas (testa todos os pares)
    for (int i = 0; i < num_esferas; i++) {
        for (int j = i + 1; j < num_esferas; j++) {
            tratar_colisao_esferas(&esferas[i], &esferas[j]);
        }
    }

    // 2. Colisão com as paredes (testa individualmente)
    for (int i = 0; i < num_esferas; i++) {
        tratar_colisao_parede(&esferas[i]);
    }
}

// --- FUNÇÃO MAIN ---

int main(int argc, char* argv[]) {
    int num_esferas;

    // 1. Entrada de Dados: Leitura do número de esferas via scanf
    printf("Digite o numero de esferas para a simulacao (Entre 1 e 20): ");
    if (scanf("%d", &num_esferas) != 1 || num_esferas <= 0) {
        fprintf(stderr, "Erro: Entrada invalida. O numero de esferas deve ser um inteiro positivo.\n");
        return 1;
    }else if(num_esferas > 20)
    {
        printf("limite de esferas excedido\n");
        return 1;
    }

    // 2. Alocação de Memória Dinâmica
    Esfera *esferas = (Esfera *)malloc(num_esferas * sizeof(Esfera));
    if (!esferas) {
        fprintf(stderr, "Erro: Falha ao alocar memoria para as esferas.\n");
        return 1;
    }

    // 3. Configuração inicial do SDL
    if (SDL_Init(SDL_INIT_VIDEO) < 0) {
        fprintf(stderr, "Erro ao inicializar SDL: %s\n", SDL_GetError());
        free(esferas); // Libera a memória antes de sair
        return 1;
    }

    SDL_Window* janela = SDL_CreateWindow("Simulacao de Colisoes 2D - Bolas de Sinuca",
                                          SDL_WINDOWPOS_UNDEFINED,
                                          SDL_WINDOWPOS_UNDEFINED,
                                          LARGURA_JANELA,
                                          ALTURA_JANELA,
                                          SDL_WINDOW_SHOWN);
    if (!janela) {
        fprintf(stderr, "Erro ao criar a janela: %s\n", SDL_GetError());
        SDL_Quit();
        free(esferas);
        return 1;
    }

    SDL_Renderer* renderizador = SDL_CreateRenderer(janela, -1, SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC);
    if (!renderizador) {
        fprintf(stderr, "Erro ao criar o renderizador: %s\n", SDL_GetError());
        SDL_DestroyWindow(janela);
        SDL_Quit();
        free(esferas);
        return 1;
    }

    // 4. Inicializa as esferas e seus parâmetros
    inicializar_esferas(esferas, num_esferas);

    // Loop principal da simulação
    int executando = 1;
    SDL_Event evento;

    while (executando) {
        // --- Processamento de Eventos ---
        while (SDL_PollEvent(&evento)) {
            if (evento.type == SDL_QUIT) {
                executando = 0;
            }
            if (evento.type == SDL_KEYDOWN) {
                if (evento.key.keysym.sym == SDLK_ESCAPE) {
                    executando = 0;
                }
            }
        }

        // --- Step da Simulação (Física) ---
        atualizar_posicoes(esferas, num_esferas, DT);
        verificar_e_resolver_colisoes(esferas, num_esferas);

        // --- Renderização ---

        // Limpa a tela com a cor de fundo (preto)
        SDL_SetRenderDrawColor(renderizador, 0, 0, 0, 255);
        SDL_RenderClear(renderizador);

        // Desenha as esferas
        for (int i = 0; i < num_esferas; i++) {
            Esfera *e = &esferas[i];

            // Define a cor de desenho para a cor da bola
            SDL_SetRenderDrawColor(renderizador, e->cor_r, e->cor_g, e->cor_b, 255);

            // Desenha o círculo preenchido
            desenhar_circulo_preenchido(renderizador, (int)e->x, (int)e->y, (int)e->r);
        }

        // Apresenta o que foi renderizado na tela
        SDL_RenderPresent(renderizador);

        // Controla a velocidade da simulação
        SDL_Delay(10);
    }

    // --- Finalização e Limpeza ---
    SDL_DestroyRenderer(renderizador);
    SDL_DestroyWindow(janela);
    SDL_Quit();
    free(esferas); // Liberação obrigatória da memória alocada dinamicamente!

    return 0;
}
