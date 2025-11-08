#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <limits.h>

#ifdef _WIN32
#include <windows.h>
#include <conio.h>
#else
#include <unistd.h>
#include <sys/time.h>
#endif

#define MAX_STATIONS 100
#define MAX_NAME_LEN 50
#define INF INT_MAX

/**
 * Funcao para obter tempo atual em milissegundos
 */
double get_time_ms() {
#ifdef _WIN32
    LARGE_INTEGER frequency, counter;
    QueryPerformanceFrequency(&frequency);
    QueryPerformanceCounter(&counter);
    return (double)counter.QuadPart * 1000.0 / frequency.QuadPart;
#else
    struct timeval tv;
    gettimeofday(&tv, NULL);
    return tv.tv_sec * 1000.0 + tv.tv_usec / 1000.0;
#endif
}

/**
 * Enum para definir as cores do terminal
 */
typedef enum {
    COLOR_BLACK = 0,
    COLOR_DARK_BLUE = 1,
    COLOR_DARK_GREEN = 2,
    COLOR_DARK_CYAN = 3,
    COLOR_DARK_RED = 4,
    COLOR_DARK_MAGENTA = 5,
    COLOR_DARK_YELLOW = 6,
    COLOR_LIGHT_GRAY = 7,
    COLOR_DARK_GRAY = 8,
    COLOR_BLUE = 9,
    COLOR_GREEN = 10,
    COLOR_CYAN = 11,
    COLOR_RED = 12,
    COLOR_MAGENTA = 13,
    COLOR_YELLOW = 14,
    COLOR_WHITE = 15,
    COLOR_RESET = 16
} TerminalColor;

/**
 * Funcao para definir cor do texto no terminal
 * @param color Cor a ser aplicada (enum TerminalColor)
 */
void set_color(TerminalColor color) {
    #ifdef _WIN32
        HANDLE hConsole = GetStdHandle(STD_OUTPUT_HANDLE);
        if (color == COLOR_RESET) {
            SetConsoleTextAttribute(hConsole, COLOR_LIGHT_GRAY);
        } else {
            SetConsoleTextAttribute(hConsole, color);
        }
    #else
        switch(color) {
            case COLOR_BLACK: printf("\033[0;30m"); break;
            case COLOR_DARK_RED: printf("\033[0;31m"); break;
            case COLOR_DARK_GREEN: printf("\033[0;32m"); break;
            case COLOR_DARK_YELLOW: printf("\033[0;33m"); break;
            case COLOR_DARK_BLUE: printf("\033[0;34m"); break;
            case COLOR_DARK_MAGENTA: printf("\033[0;35m"); break;
            case COLOR_DARK_CYAN: printf("\033[0;36m"); break;
            case COLOR_LIGHT_GRAY: printf("\033[0;37m"); break;
            case COLOR_DARK_GRAY: printf("\033[1;30m"); break;
            case COLOR_RED: printf("\033[1;31m"); break;
            case COLOR_GREEN: printf("\033[1;32m"); break;
            case COLOR_YELLOW: printf("\033[1;33m"); break;
            case COLOR_BLUE: printf("\033[1;34m"); break;
            case COLOR_MAGENTA: printf("\033[1;35m"); break;
            case COLOR_CYAN: printf("\033[1;36m"); break;
            case COLOR_WHITE: printf("\033[1;37m"); break;
            case COLOR_RESET: printf("\033[0m"); break;
        }
    #endif
}

/**
 * Funcao para imprimir texto colorido
 * @param text Texto a ser impresso
 * @param color Cor do texto
 */
void print_colored(const char* text, TerminalColor color) {
    set_color(color);
    printf("%s", text);
    set_color(COLOR_RESET);
}

/**
 * Funcao para imprimir texto colorido com quebra de linha
 * @param text Texto a ser impresso
 * @param color Cor do texto
 */
void println_colored(const char* text, TerminalColor color) {
    set_color(color);
    printf("%s\n", text);
    set_color(COLOR_RESET);
}

/**
 * Funcao para limpar a tela
 */
void clear_screen() {
    #ifdef _WIN32
        system("cls");
    #else
        system("clear");
    #endif
}

typedef struct Edge {
    int to;
    int weight;
    int blocked;  // 0 = desbloqueada, 1 = bloqueada
    struct Edge* next;
} Edge;

typedef struct Station {
    char name[MAX_NAME_LEN];
    Edge* edges;
} Station;

typedef struct Graph {
    Station stations[MAX_STATIONS];
    int num_stations;
} Graph;

typedef struct HeapNode {
    int vertex;
    int distance;
} HeapNode;

typedef struct MinHeap {
    HeapNode* array;
    int size;
    int capacity;
} MinHeap;

/**
 * Funcao para encontrar ou adicionar estacao no grafo
 * @param g Ponteiro para o grafo
 * @param name Nome da estacao a ser encontrada ou adicionada
 * @return Indice da estacao no grafo, -1 se erro
 */
int find_or_add_station(Graph* g, const char* name) {
    for (int i = 0; i < g->num_stations; i++) {
        if (strcmp(g->stations[i].name, name) == 0) {
            return i;
        }
    }
    
    if (g->num_stations < MAX_STATIONS) {
        strcpy(g->stations[g->num_stations].name, name);
        g->stations[g->num_stations].edges = NULL;
        return g->num_stations++;
    }
    
    return -1;
}

/**
 * Funcao para adicionar uma aresta entre duas estacoes
 * @param g Ponteiro para o grafo
 * @param from Indice da estacao de origem
 * @param to Indice da estacao de destino
 * @param weight Peso da conexao
 */
void add_edge(Graph* g, int from, int to, int weight) {
    // Verificar se a rota ja existe
    Edge* edge = g->stations[from].edges;
    while (edge) {
        if (edge->to == to) {
            // Rota ja existe, apenas atualizar peso se necessario
            edge->weight = weight;
            return;
        }
        edge = edge->next;
    }
    
    // Rota nao existe, criar nova
    Edge* new_edge = (Edge*)malloc(sizeof(Edge));
    new_edge->to = to;
    new_edge->weight = weight;
    new_edge->blocked = 0;  // Rota criada desbloqueada por padrao
    new_edge->next = g->stations[from].edges;
    g->stations[from].edges = new_edge;
}

/**
 * Funcao para bloquear/desbloquear uma rota
 * @param g Ponteiro para o grafo
 * @param from_name Nome da estacao de origem
 * @param to_name Nome da estacao de destino
 * @param block 1 para bloquear, 0 para desbloquear
 * @return 1 se sucesso, 0 se falha
 */
int block_unblock_route(Graph* g, const char* from_name, const char* to_name, int block) {
    int from_idx = -1, to_idx = -1;
    
    for (int i = 0; i < g->num_stations; i++) {
        if (strcmp(g->stations[i].name, from_name) == 0) from_idx = i;
        if (strcmp(g->stations[i].name, to_name) == 0) to_idx = i;
    }
    
    if (from_idx == -1 || to_idx == -1) return 0;
    
    int success = 0;
    
    // Bloquear/desbloquear em ambas as direcoes
    Edge* edge = g->stations[from_idx].edges;
    while (edge) {
        if (edge->to == to_idx) {
            edge->blocked = block;
            success = 1;
            break;
        }
        edge = edge->next;
    }
    
    edge = g->stations[to_idx].edges;
    while (edge) {
        if (edge->to == from_idx) {
            edge->blocked = block;
            break;
        }
        edge = edge->next;
    }
    
    return success;
}

/**
 * Funcao para listar todas as rotas existentes
 * @param g Ponteiro para o grafo
 */
void list_all_routes(Graph* g) {
    int route_count = 0;
    
    println_colored("\n+==============================================+", COLOR_CYAN);
    println_colored("|            ROTAS EXISTENTES               |", COLOR_CYAN);
    println_colored("+==============================================+", COLOR_CYAN);
    
    for (int i = 0; i < g->num_stations; i++) {
        Edge* edge = g->stations[i].edges;
        while (edge) {
            // Evitar duplicatas mostrando apenas rotas onde origem < destino lexicograficamente
            if (strcmp(g->stations[i].name, g->stations[edge->to].name) < 0) {
                route_count++;
                print_colored("| ", COLOR_CYAN);
                set_color(COLOR_YELLOW);
                printf("%3d. ", route_count);
                set_color(COLOR_WHITE);
                printf("%-15s", g->stations[i].name);
                print_colored(" <-> ", COLOR_CYAN);
                printf("%-15s", g->stations[edge->to].name);
                print_colored(" (peso: ", COLOR_LIGHT_GRAY);
                
                if (edge->weight <= 2) {
                    set_color(COLOR_GREEN);
                } else if (edge->weight <= 4) {
                    set_color(COLOR_YELLOW);
                } else {
                    set_color(COLOR_RED);
                }
                printf("%d", edge->weight);
                print_colored(") ", COLOR_LIGHT_GRAY);
                
                // Mostrar status de bloqueio
                if (edge->blocked) {
                    print_colored("[BLOQUEADA] ", COLOR_RED);
                } else {
                    print_colored("[ATIVA] ", COLOR_GREEN);
                }
                println_colored("|", COLOR_CYAN);
            }
            edge = edge->next;
        }
    }
    
    if (route_count == 0) {
        println_colored("|            NENHUMA ROTA ENCONTRADA         |", COLOR_RED);
    }
    
    println_colored("+==============================================+", COLOR_CYAN);
    print_colored("| Total de rotas: ", COLOR_CYAN);
    set_color(COLOR_GREEN);
    printf("%d", route_count);
    for (int i = 0; i < 25 - (route_count >= 10 ? 2 : 1); i++) {
        printf(" ");
    }
    println_colored("|", COLOR_CYAN);
    println_colored("+==============================================+", COLOR_CYAN);
}

/**
 * Funcao para remover uma aresta entre duas estacoes
 * @param g Ponteiro para o grafo
 * @param from_name Nome da estacao de origem
 * @param to_name Nome da estacao de destino
 */
void remove_edge(Graph* g, const char* from_name, const char* to_name) {
    int from_idx = -1, to_idx = -1;
    
    for (int i = 0; i < g->num_stations; i++) {
        if (strcmp(g->stations[i].name, from_name) == 0) from_idx = i;
        if (strcmp(g->stations[i].name, to_name) == 0) to_idx = i;
    }
    
    if (from_idx == -1 || to_idx == -1) return;
    
    Edge** current = &g->stations[from_idx].edges;
    while (*current) {
        if ((*current)->to == to_idx) {
            Edge* to_remove = *current;
            *current = (*current)->next;
            free(to_remove);
            break;
        }
        current = &(*current)->next;
    }
    
    current = &g->stations[to_idx].edges;
    while (*current) {
        if ((*current)->to == from_idx) {
            Edge* to_remove = *current;
            *current = (*current)->next;
            free(to_remove);
            break;
        }
        current = &(*current)->next;
    }
}

/**
 * Funcao para criar um heap minimo
 * @param capacity Capacidade maxima do heap
 * @return Ponteiro para o heap criado
 */
MinHeap* create_min_heap(int capacity) {
    MinHeap* heap = (MinHeap*)malloc(sizeof(MinHeap));
    heap->array = (HeapNode*)malloc(capacity * sizeof(HeapNode));
    heap->size = 0;
    heap->capacity = capacity;
    return heap;
}

/**
 * Funcao para trocar dois nos do heap
 * @param a Ponteiro para o primeiro no
 * @param b Ponteiro para o segundo no
 */
void swap_nodes(HeapNode* a, HeapNode* b) {
    HeapNode temp = *a;
    *a = *b;
    *b = temp;
}

/**
 * Funcao para manter a propriedade de heap minimo
 * @param heap Ponteiro para o heap
 * @param idx Indice do no a ser processado
 */
void min_heapify(MinHeap* heap, int idx) {
    int smallest = idx;
    int left = 2 * idx + 1;
    int right = 2 * idx + 2;
    
    if (left < heap->size && heap->array[left].distance < heap->array[smallest].distance)
        smallest = left;
    
    if (right < heap->size && heap->array[right].distance < heap->array[smallest].distance)
        smallest = right;
    
    if (smallest != idx) {
        swap_nodes(&heap->array[smallest], &heap->array[idx]);
        min_heapify(heap, smallest);
    }
}

/**
 * Funcao para extrair o elemento minimo do heap
 * @param heap Ponteiro para o heap
 * @return No com menor distancia
 */
HeapNode extract_min(MinHeap* heap) {
    HeapNode root = heap->array[0];
    heap->array[0] = heap->array[heap->size - 1];
    heap->size--;
    min_heapify(heap, 0);
    return root;
}

/**
 * Funcao para inserir um elemento no heap
 * @param heap Ponteiro para o heap
 * @param vertex Vertice a ser inserido
 * @param distance Distancia do vertice
 */
void insert_heap(MinHeap* heap, int vertex, int distance) {
    if (heap->size >= heap->capacity) return;
    
    int i = heap->size++;
    heap->array[i].vertex = vertex;
    heap->array[i].distance = distance;
    
    while (i && heap->array[i].distance < heap->array[(i-1)/2].distance) {
        swap_nodes(&heap->array[i], &heap->array[(i-1)/2]);
        i = (i-1)/2;
    }
}

/**
 * Funcao para verificar se o heap esta vazio
 * @param heap Ponteiro para o heap
 * @return 1 se vazio, 0 caso contrario
 */
int is_heap_empty(MinHeap* heap) {
    return heap->size == 0;
}

/**
 * Funcao de busca em profundidade para verificar conectividade
 * @param g Ponteiro para o grafo
 * @param start Vertice inicial
 * @param visited_dfs Array de visitados
 */
void dfs(Graph* g, int start, int* visited_dfs) {
    visited_dfs[start] = 1;
    Edge* edge = g->stations[start].edges;
    while (edge) {
        if (!visited_dfs[edge->to]) {
            dfs(g, edge->to, visited_dfs);
        }
        edge = edge->next;
    }
}

/**
 * Funcao para carregar dados do arquivo CSV
 * @param graph Ponteiro para o grafo
 * @param filename Nome do arquivo CSV
 * @return Numero de linhas processadas
 */
int load_from_csv(Graph* graph, const char* filename) {
    FILE* file = fopen(filename, "r");
    if (!file) {
        printf("ERRO: Nao foi possivel abrir o arquivo %s!\n", filename);
        return 0;
    }
    
    char line[1000];
    int lines_processed = 0;
    
    while (fgets(line, sizeof(line), file)) {
        char* token = strtok(line, ",\n");
        if (!token) continue;
        
        char station_from[MAX_NAME_LEN];
        strcpy(station_from, token);
        
        int from_idx = find_or_add_station(graph, station_from);
        
        while ((token = strtok(NULL, ",\n")) != NULL) {
            char station_to[MAX_NAME_LEN];
            strcpy(station_to, token);
            
            token = strtok(NULL, ",\n");
            if (!token) break;
            
            int weight = atoi(token);
            int to_idx = find_or_add_station(graph, station_to);
            
            add_edge(graph, from_idx, to_idx, weight);
        }
        lines_processed++;
    }
    fclose(file);
    
    // Bloquear rotas especificas por padrao (devido ao incidente)
    block_unblock_route(graph, "Elysium", "Idris", 1);
    block_unblock_route(graph, "Idris", "Rhetor", 1);
    block_unblock_route(graph, "Rhetor", "Croshaw", 1);
    block_unblock_route(graph, "Croshaw", "Nul", 1);
    
    return lines_processed;
}

/**
 * Funcao para executar algoritmo de Dijkstra
 * @param graph Ponteiro para o grafo
 * @param start_name Nome da estacao inicial
 * @param end_name Nome da estacao final
 * @param distance Array para armazenar distancias
 * @param previous Array para reconstruir caminho
 * @return Distancia minima encontrada
 */
int dijkstra(Graph* graph, const char* start_name, const char* end_name, int** distance, int** previous) {
    int start_idx = -1, end_idx = -1;
    
    for (int i = 0; i < graph->num_stations; i++) {
        if (strcmp(graph->stations[i].name, start_name) == 0) start_idx = i;
        if (strcmp(graph->stations[i].name, end_name) == 0) end_idx = i;
    }
    
    if (start_idx == -1 || end_idx == -1) return INF;
    
    *distance = (int*)malloc(graph->num_stations * sizeof(int));
    *previous = (int*)malloc(graph->num_stations * sizeof(int));
    int* visited = (int*)malloc(graph->num_stations * sizeof(int));
    
    for (int i = 0; i < graph->num_stations; i++) {
        (*distance)[i] = INF;
        (*previous)[i] = -1;
        visited[i] = 0;
    }
    
    (*distance)[start_idx] = 0;
    
    MinHeap* heap = create_min_heap(graph->num_stations * 10);
    insert_heap(heap, start_idx, 0);
    
    while (!is_heap_empty(heap)) {
        HeapNode min_node = extract_min(heap);
        int u = min_node.vertex;
        
        if (visited[u]) continue;
        visited[u] = 1;
        
        if (u == end_idx) break;
        
        Edge* edge = graph->stations[u].edges;
        while (edge) {
            int v = edge->to;
            int weight = edge->weight;
            
            // Ignorar rotas bloqueadas
            if (!edge->blocked && !visited[v] && (*distance)[u] != INF && (*distance)[u] + weight < (*distance)[v]) {
                (*distance)[v] = (*distance)[u] + weight;
                (*previous)[v] = u;
                insert_heap(heap, v, (*distance)[v]);
            }
            edge = edge->next;
        }
    }
    
    int result = (*distance)[end_idx];
    free(visited);
    free(heap->array);
    free(heap);
    return result;
}

/**
 * Funcao para exibir menu principal
 */
void show_menu() {
    clear_screen();
    print_colored("\n+=============================================+\n", COLOR_CYAN);
    print_colored("|      ", COLOR_CYAN);
    print_colored("SISTEMA DE NAVEGACAO ESPACIAL", COLOR_WHITE);
    print_colored("       |\n", COLOR_CYAN);
    print_colored("|              ", COLOR_CYAN);
    print_colored("ANO 2157", COLOR_YELLOW);
    print_colored("                   |\n", COLOR_CYAN);
    print_colored("+=============================================+\n", COLOR_CYAN);
    
    print_colored("| ", COLOR_CYAN);
    print_colored("1.", COLOR_GREEN);
    print_colored(" Carregar estacoes do arquivo CSV     ", COLOR_WHITE);
    print_colored("|\n", COLOR_CYAN);
    
    print_colored("| ", COLOR_CYAN);
    print_colored("2.", COLOR_GREEN);
    print_colored(" Adicionar nova estacao               ", COLOR_WHITE);
    print_colored("|\n", COLOR_CYAN);
    
    print_colored("| ", COLOR_CYAN);
    print_colored("3.", COLOR_GREEN);
    print_colored(" Adicionar rota entre estacoes        ", COLOR_WHITE);
    print_colored("|\n", COLOR_CYAN);
    
    print_colored("| ", COLOR_CYAN);
    print_colored("4.", COLOR_RED);
    print_colored(" Remover rota entre estacoes          ", COLOR_WHITE);
    print_colored("|\n", COLOR_CYAN);
    
    print_colored("| ", COLOR_CYAN);
    print_colored("5.", COLOR_BLUE);
    print_colored(" Listar todas as estacoes             ", COLOR_WHITE);
    print_colored("|\n", COLOR_CYAN);
    
    print_colored("| ", COLOR_CYAN);
    print_colored("6.", COLOR_BLUE);
    print_colored(" Listar todas as rotas                ", COLOR_WHITE);
    print_colored("|\n", COLOR_CYAN);
    
    print_colored("| ", COLOR_CYAN);
    print_colored("7.", COLOR_MAGENTA);
    print_colored(" Encontrar caminho mais curto         ", COLOR_WHITE);
    print_colored("|\n", COLOR_CYAN);
    
    print_colored("| ", COLOR_CYAN);
    print_colored("8.", COLOR_RED);
    print_colored(" Bloquear/Desbloquear rotas           ", COLOR_WHITE);
    print_colored("|\n", COLOR_CYAN);
    
    print_colored("| ", COLOR_CYAN);
    print_colored("9.", COLOR_YELLOW);
    print_colored(" Verificar conectividade da rede      ", COLOR_WHITE);
    print_colored("|\n", COLOR_CYAN);
    
    print_colored("| ", COLOR_CYAN);
    print_colored("10.", COLOR_RED);
    print_colored(" Executar missao de resgate completa  ", COLOR_WHITE);
    print_colored("|\n", COLOR_CYAN);
    
    print_colored("| ", COLOR_CYAN);
    print_colored("11.", COLOR_BLUE);
    print_colored(" Salvar dados em arquivo             ", COLOR_WHITE);
    print_colored("|\n", COLOR_CYAN);
    
    print_colored("| ", COLOR_CYAN);
    print_colored("0.", COLOR_DARK_RED);
    print_colored(" Sair do sistema                     ", COLOR_WHITE);
    print_colored("|\n", COLOR_CYAN);
    
    print_colored("+=============================================+\n", COLOR_CYAN);
    print_colored("Escolha uma opcao: ", COLOR_WHITE);
}

/**
 * Funcao para listar todas as estacoes
 * @param graph Ponteiro para o grafo
 */
void list_stations(Graph* graph) {
    println_colored("\n+==============================================+", COLOR_CYAN);
    println_colored("|          ESTACOES CADASTRADAS          |", COLOR_CYAN);
    println_colored("+==============================================+", COLOR_CYAN);
    
    for (int i = 0; i < graph->num_stations; i++) {
        print_colored("| ", COLOR_CYAN);
        set_color(COLOR_YELLOW);
        printf("%3d.", i+1);
        set_color(COLOR_WHITE);
        printf(" %-20s", graph->stations[i].name);
        
        Edge* edge = graph->stations[i].edges;
        int connections = 0;
        while (edge) {
            connections++;
            edge = edge->next;
        }
        
        print_colored(" (", COLOR_LIGHT_GRAY);
        if (connections >= 5) {
            set_color(COLOR_GREEN);
        } else if (connections >= 3) {
            set_color(COLOR_YELLOW);
        } else {
            set_color(COLOR_RED);
        }
        printf("%d conexoes", connections);
        print_colored(") ", COLOR_LIGHT_GRAY);
        println_colored("|", COLOR_CYAN);
    }
    
    println_colored("+==============================================+", COLOR_CYAN);
    print_colored("| Total: ", COLOR_CYAN);
    set_color(COLOR_GREEN);
    printf("%d estacoes", graph->num_stations);
    for (int i = 0; i < 30 - (graph->num_stations >= 10 ? 2 : 1); i++) {
        printf(" ");
    }
    println_colored("|", COLOR_CYAN);
    println_colored("+==============================================+", COLOR_CYAN);
}

/**
 * Funcao para adicionar nova estacao manualmente
 * @param graph Ponteiro para o grafo
 */
void add_station_manually(Graph* graph) {
    char name[MAX_NAME_LEN];
    println_colored("\n+==============================================+", COLOR_CYAN);
    println_colored("|           ADICIONAR NOVA ESTACAO          |", COLOR_CYAN);
    println_colored("+==============================================+", COLOR_CYAN);
    
    print_colored("Digite o nome da nova estacao: ", COLOR_YELLOW);
    scanf("%s", name);
    
    // Verificar se a estacao ja existe
    for (int i = 0; i < graph->num_stations; i++) {
        if (strcmp(graph->stations[i].name, name) == 0) {
            print_colored("! Estacao '", COLOR_YELLOW);
            print_colored(name, COLOR_WHITE);
            print_colored("' ja existe! (Indice: ", COLOR_YELLOW);
            set_color(COLOR_YELLOW);
            printf("%d", i);
            println_colored(")", COLOR_YELLOW);
            return;
        }
    }
    
    int idx = find_or_add_station(graph, name);
    if (idx != -1) {
        print_colored("+ Estacao '", COLOR_GREEN);
        print_colored(name, COLOR_WHITE);
        print_colored("' adicionada com sucesso! (Indice: ", COLOR_GREEN);
        set_color(COLOR_YELLOW);
        printf("%d", idx);
        println_colored(")", COLOR_GREEN);
    } else {
        println_colored("x ERRO: Nao foi possivel adicionar a estacao.", COLOR_RED);
    }
}

/**
 * Funcao para adicionar rota manualmente
 * @param graph Ponteiro para o grafo
 */
void add_route_manually(Graph* graph) {
    char from[MAX_NAME_LEN], to[MAX_NAME_LEN];
    int weight;
    char continuar;
    
    if (graph->num_stations == 0) {
        println_colored("\n!!! AVISO: Nenhuma estacao carregada!", COLOR_RED);
        println_colored("    Carregue primeiro o arquivo CSV (opcao 1)", COLOR_YELLOW);
        return;
    }
    
    do {
        println_colored("\n+==============================================+", COLOR_CYAN);
        println_colored("|            ADICIONAR NOVA ROTA             |", COLOR_CYAN);
        println_colored("+==============================================+", COLOR_CYAN);
        
        // Mostrar estacoes disponiveis
        println_colored("\nEstacoes disponiveis:", COLOR_WHITE);
        for (int i = 0; i < graph->num_stations; i++) {
            print_colored("  ", COLOR_CYAN);
            set_color(COLOR_YELLOW);
            printf("%3d. ", i+1);
            set_color(COLOR_WHITE);
            printf("%-20s", graph->stations[i].name);
            if ((i + 1) % 3 == 0) printf("\n");
        }
        if (graph->num_stations % 3 != 0) printf("\n");
        
        print_colored("\nEscolha o metodo de selecao:", COLOR_CYAN);
        println_colored("\n1. Digitar nome da estacao", COLOR_WHITE);
        println_colored("2. Selecionar por indice", COLOR_WHITE);
        print_colored("Opcao: ", COLOR_YELLOW);
        int opcao;
        scanf("%d", &opcao);
        
        if (opcao == 2) {
            print_colored("\nDigite o indice da estacao de origem (1-", COLOR_YELLOW);
            printf("%d): ", graph->num_stations);
            int from_idx;
            scanf("%d", &from_idx);
            from_idx--; // Converter para indice baseado em 0
            
            if (from_idx >= 0 && from_idx < graph->num_stations) {
                strcpy(from, graph->stations[from_idx].name);
            } else {
                println_colored("Indice invalido!", COLOR_RED);
                continue;
            }
            
            print_colored("Digite o indice da estacao de destino (1-", COLOR_YELLOW);
            printf("%d): ", graph->num_stations);
            int to_idx;
            scanf("%d", &to_idx);
            to_idx--; // Converter para indice baseado em 0
            
            if (to_idx >= 0 && to_idx < graph->num_stations) {
                strcpy(to, graph->stations[to_idx].name);
            } else {
                println_colored("Indice invalido!", COLOR_RED);
                continue;
            }
        } else {
            print_colored("\nDigite a estacao de origem: ", COLOR_YELLOW);
            scanf("%s", from);
            print_colored("Digite a estacao de destino: ", COLOR_YELLOW);
            scanf("%s", to);
        }
        
        // Verificar se as estacoes existem
        int from_exists = 0, to_exists = 0;
        for (int i = 0; i < graph->num_stations; i++) {
            if (strcmp(graph->stations[i].name, from) == 0) from_exists = 1;
            if (strcmp(graph->stations[i].name, to) == 0) to_exists = 1;
        }
        
        if (!from_exists) {
            print_colored("Aviso: Estacao '", COLOR_YELLOW);
            print_colored(from, COLOR_WHITE);
            println_colored("' nao existe. Sera criada automaticamente.", COLOR_YELLOW);
        }
        if (!to_exists) {
            print_colored("Aviso: Estacao '", COLOR_YELLOW);
            print_colored(to, COLOR_WHITE);
            println_colored("' nao existe. Sera criada automaticamente.", COLOR_YELLOW);
        }
        
        print_colored("\nDigite o peso da rota:\n", COLOR_WHITE);
        print_colored("  ", COLOR_WHITE);
        print_colored("1", COLOR_GREEN);
        print_colored(" = Rota rapida/grande\n", COLOR_WHITE);
        print_colored("  ", COLOR_WHITE);
        print_colored("3", COLOR_YELLOW);
        print_colored(" = Rota media\n", COLOR_WHITE);
        print_colored("  ", COLOR_WHITE);
        print_colored("6", COLOR_RED);
        print_colored(" = Rota lenta/pequena\n", COLOR_WHITE);
        print_colored("Peso: ", COLOR_CYAN);
        scanf("%d", &weight);
        
        if (weight < 1) weight = 1;
        if (weight > 10) weight = 10;
        
        int from_idx = find_or_add_station(graph, from);
        int to_idx = find_or_add_station(graph, to);
        
        // Verificar se a rota ja existe
        int route_exists = 0;
        Edge* edge = graph->stations[from_idx].edges;
        while (edge) {
            if (edge->to == to_idx) {
                route_exists = 1;
                break;
            }
            edge = edge->next;
        }
        
        add_edge(graph, from_idx, to_idx, weight);
        add_edge(graph, to_idx, from_idx, weight);
        
        if (route_exists) {
            print_colored("\n! Rota ", COLOR_YELLOW);
            print_colored(from, COLOR_WHITE);
            print_colored(" <-> ", COLOR_CYAN);
            print_colored(to, COLOR_WHITE);
            print_colored(" ja existia. Peso atualizado para ", COLOR_YELLOW);
            set_color(weight <= 2 ? COLOR_GREEN : weight <= 4 ? COLOR_YELLOW : COLOR_RED);
            printf("%d", weight);
            println_colored("!", COLOR_YELLOW);
        } else {
            print_colored("\n+ Rota ", COLOR_GREEN);
            print_colored(from, COLOR_WHITE);
            print_colored(" <-> ", COLOR_CYAN);
            print_colored(to, COLOR_WHITE);
            print_colored(" (peso ", COLOR_GREEN);
            set_color(weight <= 2 ? COLOR_GREEN : weight <= 4 ? COLOR_YELLOW : COLOR_RED);
            printf("%d", weight);
            println_colored(") adicionada com sucesso!", COLOR_GREEN);
        }
        
        print_colored("\nDeseja adicionar outra rota? (s/n): ", COLOR_CYAN);
        scanf(" %c", &continuar);
        
    } while (continuar == 's' || continuar == 'S');
}

/**
 * Funcao para remover rota manualmente
 * @param graph Ponteiro para o grafo
 */
void remove_route_manually(Graph* graph) {
    if (graph->num_stations == 0) {
        println_colored("\n!!! AVISO: Nenhuma estacao carregada!", COLOR_RED);
        println_colored("    Carregue primeiro o arquivo CSV (opcao 1)", COLOR_YELLOW);
        return;
    }
    
    // Criar array para armazenar todas as rotas
    typedef struct {
        char from[MAX_NAME_LEN];
        char to[MAX_NAME_LEN];
        int weight;
        int blocked;
    } RouteInfo;
    
    RouteInfo routes[MAX_STATIONS * MAX_STATIONS];
    int route_count = 0;
    
    // Coletar todas as rotas
    for (int i = 0; i < graph->num_stations; i++) {
        Edge* edge = graph->stations[i].edges;
        while (edge) {
            // Evitar duplicatas mostrando apenas rotas onde origem < destino lexicograficamente
            if (strcmp(graph->stations[i].name, graph->stations[edge->to].name) < 0) {
                strcpy(routes[route_count].from, graph->stations[i].name);
                strcpy(routes[route_count].to, graph->stations[edge->to].name);
                routes[route_count].weight = edge->weight;
                routes[route_count].blocked = edge->blocked;
                route_count++;
            }
            edge = edge->next;
        }
    }
    
    if (route_count == 0) {
        println_colored("\n!!! AVISO: Nenhuma rota disponivel para remover!", COLOR_RED);
        return;
    }
    
    // Listar todas as rotas com indices
    println_colored("\n+==============================================+", COLOR_RED);
    println_colored("|            REMOVER ROTA EXISTENTE          |", COLOR_RED);
    println_colored("+==============================================+", COLOR_RED);
    println_colored("\nROTAS DISPONIVEIS PARA REMOCAO:", COLOR_WHITE);
    
    for (int i = 0; i < route_count; i++) {
        print_colored("  ", COLOR_CYAN);
        set_color(COLOR_YELLOW);
        printf("%3d. ", i+1);
        set_color(COLOR_WHITE);
        printf("%-15s", routes[i].from);
        print_colored(" <-> ", COLOR_CYAN);
        printf("%-15s", routes[i].to);
        print_colored(" (peso: ", COLOR_LIGHT_GRAY);
        
        if (routes[i].weight <= 2) {
            set_color(COLOR_GREEN);
        } else if (routes[i].weight <= 4) {
            set_color(COLOR_YELLOW);
        } else {
            set_color(COLOR_RED);
        }
        printf("%d", routes[i].weight);
        print_colored(") ", COLOR_LIGHT_GRAY);
        
        if (routes[i].blocked) {
            print_colored("[BLOQUEADA]", COLOR_RED);
        } else {
            print_colored("[ATIVA]", COLOR_GREEN);
        }
        printf("\n");
    }
    
    print_colored("\nEscolha o metodo de remocao:", COLOR_CYAN);
    println_colored("\n1. Digitar nomes das estacoes", COLOR_WHITE);
    println_colored("2. Selecionar rota por indice", COLOR_WHITE);
    print_colored("Opcao: ", COLOR_YELLOW);
    int opcao;
    scanf("%d", &opcao);
    
    char from[MAX_NAME_LEN], to[MAX_NAME_LEN];
    
    if (opcao == 2) {
        print_colored("\nDigite o indice da rota a remover (1-", COLOR_YELLOW);
        printf("%d): ", route_count);
        int route_idx;
        scanf("%d", &route_idx);
        route_idx--; // Converter para indice baseado em 0
        
        if (route_idx >= 0 && route_idx < route_count) {
            strcpy(from, routes[route_idx].from);
            strcpy(to, routes[route_idx].to);
        } else {
            println_colored("Indice invalido!", COLOR_RED);
            return;
        }
    } else {
        print_colored("\nDigite a estacao de origem: ", COLOR_YELLOW);
        scanf("%s", from);
        print_colored("Digite a estacao de destino: ", COLOR_YELLOW);
        scanf("%s", to);
        
        // Verificar se as estacoes existem
        int from_exists = 0, to_exists = 0;
        for (int i = 0; i < graph->num_stations; i++) {
            if (strcmp(graph->stations[i].name, from) == 0) from_exists = 1;
            if (strcmp(graph->stations[i].name, to) == 0) to_exists = 1;
        }
        
        if (!from_exists || !to_exists) {
            println_colored("\nX ERRO: Uma ou ambas estacoes nao existem!", COLOR_RED);
            return;
        }
    }
    
    // Verificar se a rota realmente existe antes de tentar remover
    int route_exists = 0;
    int from_idx = -1, to_idx = -1;
    for (int i = 0; i < graph->num_stations; i++) {
        if (strcmp(graph->stations[i].name, from) == 0) from_idx = i;
        if (strcmp(graph->stations[i].name, to) == 0) to_idx = i;
    }
    
    if (from_idx != -1 && to_idx != -1) {
        Edge* edge = graph->stations[from_idx].edges;
        while (edge) {
            if (edge->to == to_idx) {
                route_exists = 1;
                break;
            }
            edge = edge->next;
        }
    }
    
    if (!route_exists) {
        println_colored("\nX ERRO: Rota nao existe entre essas estacoes!", COLOR_RED);
        return;
    }
    
    remove_edge(graph, from, to);
    print_colored("\n+ Rota ", COLOR_GREEN);
    print_colored(from, COLOR_WHITE);
    print_colored(" <-> ", COLOR_CYAN);
    print_colored(to, COLOR_WHITE);
    println_colored(" removida com sucesso!", COLOR_GREEN);
}

/**
 * Funcao para encontrar caminho mais curto interativo
 * @param graph Ponteiro para o grafo
 */
void find_shortest_path_interactive(Graph* graph) {
    char start[MAX_NAME_LEN], end[MAX_NAME_LEN];
    
    if (graph->num_stations == 0) {
        println_colored("\n!!! AVISO: Nenhuma estacao carregada!", COLOR_RED);
        println_colored("    Carregue primeiro o arquivo CSV (opcao 1)", COLOR_YELLOW);
        return;
    }
    
    println_colored("\n+==============================================+", COLOR_MAGENTA);
    println_colored("|         CALCULAR CAMINHO MAIS CURTO        |", COLOR_MAGENTA);
    println_colored("+==============================================+", COLOR_MAGENTA);
    
    // Mostrar estacoes disponiveis
    println_colored("\nEstacoes disponiveis:", COLOR_WHITE);
    for (int i = 0; i < graph->num_stations; i++) {
        print_colored("  ", COLOR_CYAN);
        set_color(COLOR_YELLOW);
        printf("%3d. ", i+1);
        set_color(COLOR_WHITE);
        printf("%-15s", graph->stations[i].name);
        if ((i + 1) % 4 == 0) printf("\n");
    }
    if (graph->num_stations % 4 != 0) printf("\n");
    
    print_colored("\nEscolha o metodo de selecao:", COLOR_CYAN);
    println_colored("\n1. Digitar nome da estacao", COLOR_WHITE);
    println_colored("2. Selecionar por indice", COLOR_WHITE);
    print_colored("Opcao: ", COLOR_YELLOW);
    int opcao;
    scanf("%d", &opcao);
    
    if (opcao == 2) {
        print_colored("\nDigite o indice da estacao de origem (1-", COLOR_YELLOW);
        printf("%d): ", graph->num_stations);
        int start_idx;
        scanf("%d", &start_idx);
        start_idx--; // Converter para indice baseado em 0
        
        if (start_idx >= 0 && start_idx < graph->num_stations) {
            strcpy(start, graph->stations[start_idx].name);
        } else {
            println_colored("Indice invalido!", COLOR_RED);
            return;
        }
        
        print_colored("Digite o indice da estacao de destino (1-", COLOR_YELLOW);
        printf("%d): ", graph->num_stations);
        int end_idx;
        scanf("%d", &end_idx);
        end_idx--; // Converter para indice baseado em 0
        
        if (end_idx >= 0 && end_idx < graph->num_stations) {
            strcpy(end, graph->stations[end_idx].name);
        } else {
            println_colored("Indice invalido!", COLOR_RED);
            return;
        }
    } else {
        print_colored("\nDigite a estacao de origem: ", COLOR_YELLOW);
        scanf("%s", start);
        print_colored("Digite a estacao de destino: ", COLOR_YELLOW);
        scanf("%s", end);
    }
    
    double start_time = get_time_ms();
    int* distance;
    int* previous;
    
    int result = dijkstra(graph, start, end, &distance, &previous);
    
    double end_time = get_time_ms();
    
    if (result == INF) {
        println_colored("\nX NAO EXISTE CAMINHO!", COLOR_RED);
        print_colored("  Nao foi possivel encontrar rota entre ", COLOR_WHITE);
        print_colored(start, COLOR_YELLOW);
        print_colored(" e ", COLOR_WHITE);
        print_colored(end, COLOR_YELLOW);
        println_colored("", COLOR_WHITE);
        println_colored("  Verifique se as estacoes estao conectadas na rede.", COLOR_CYAN);
    } else {
        println_colored("\n+ CAMINHO ENCONTRADO!", COLOR_GREEN);
        print_colored("  Distancia total: ", COLOR_WHITE);
        set_color(result <= 5 ? COLOR_GREEN : result <= 10 ? COLOR_YELLOW : COLOR_RED);
        printf("%d unidades", result);
        set_color(COLOR_WHITE);
        printf(" (de ");
        print_colored(start, COLOR_CYAN);
        printf(" para ");
        print_colored(end, COLOR_CYAN);
        printf(")\n");
        
        int start_idx = -1, end_idx = -1;
        for (int i = 0; i < graph->num_stations; i++) {
            if (strcmp(graph->stations[i].name, start) == 0) start_idx = i;
            if (strcmp(graph->stations[i].name, end) == 0) end_idx = i;
        }
        
        if (start_idx != -1 && end_idx != -1) {
            int path[MAX_STATIONS];
            int path_length = 0;
            int current = end_idx;
            
            while (current != -1) {
                path[path_length++] = current;
                current = previous[current];
            }
            
            print_colored("\n  Rota completa: ", COLOR_CYAN);
            for (int i = path_length - 1; i >= 0; i--) {
                if (i == path_length - 1) {
                    set_color(COLOR_GREEN);  // Origem em verde
                } else if (i == 0) {
                    set_color(COLOR_RED);    // Destino em vermelho
                } else {
                    set_color(COLOR_WHITE);  // Intermediarios em branco
                }
                printf("%s", graph->stations[path[i]].name);
                if (i > 0) {
                    print_colored(" -> ", COLOR_YELLOW);
                }
            }
            printf("\n");
        }
    }
    
    print_colored("\n  *** Tempo de calculo: ", COLOR_CYAN);
    printf("%.2f ms\n", end_time - start_time);
    
    free(distance);
    free(previous);
}

/**
 * Funcao para verificar conectividade da rede
 * @param graph Ponteiro para o grafo
 */
void check_connectivity(Graph* graph) {
    if (graph->num_stations == 0) {
        printf("Nenhuma estacao cadastrada!\n");
        return;
    }
    
    double start_time = get_time_ms();
    
    int* visited = (int*)malloc(graph->num_stations * sizeof(int));
    for (int i = 0; i < graph->num_stations; i++) {
        visited[i] = 0;
    }
    
    dfs(graph, 0, visited);
    
    int connected = 0;
    for (int i = 0; i < graph->num_stations; i++) {
        if (visited[i]) connected++;
    }
    
    double end_time = get_time_ms();
    
    printf("Estacoes conectadas: %d/%d\n", connected, graph->num_stations);
    if (connected == graph->num_stations) {
        printf("A rede esta completamente conectada!\n");
    } else {
        printf("ALERTA: A rede possui estacoes isoladas!\n");
    }
    
    printf("Tempo de verificacao: %.2f ms\n", end_time - start_time);
    
    free(visited);
}

/**
 * Funcao para executar missao de resgate completa
 * @param graph Ponteiro para o grafo
 */
void execute_rescue_mission(Graph* graph) {
    clear_screen();
    println_colored("+=============================================================+", COLOR_RED);
    print_colored("|          ", COLOR_RED);
    print_colored("MISSAO DE RESGATE ESPACIAL - CENTAURI", COLOR_WHITE);
    println_colored("           |", COLOR_RED);
    print_colored("|                    ", COLOR_RED);
    print_colored("ANO 2157", COLOR_YELLOW);
    println_colored("                        |", COLOR_RED);
    println_colored("+=============================================================+", COLOR_RED);
    
    double mission_start = get_time_ms();
    
    println_colored("\n*** FASE 1: Removendo rotas bloqueadas pelo incidente...", COLOR_YELLOW);
    remove_edge(graph, "Elysium", "Idris");
    println_colored("   x Rota Elysium-Idris BLOQUEADA", COLOR_RED);
    remove_edge(graph, "Idris", "Rhetor");
    println_colored("   x Rota Idris-Rhetor BLOQUEADA", COLOR_RED);
    remove_edge(graph, "Rhetor", "Croshaw");
    println_colored("   x Rota Rhetor-Croshaw BLOQUEADA", COLOR_RED);
    remove_edge(graph, "Croshaw", "Nul");
    println_colored("   x Rota Croshaw-Nul BLOQUEADA", COLOR_RED);
    println_colored("+ Rotas bloqueadas removidas com sucesso!", COLOR_GREEN);
    
    println_colored("\n>>> FASE 2: Calculando rota de resgate Terra -> Centauri...", COLOR_CYAN);
    int* distance;
    int* previous;
    
    int result = dijkstra(graph, "Terra", "Centauri", &distance, &previous);
    
    if (result == INF) {
        println_colored("\nXXX MISSAO FALHOU!", COLOR_RED);
        println_colored("   Nao existe caminho para Centauri!", COLOR_RED);
        println_colored("   Rotas alternativas necessarias!", COLOR_YELLOW);
    } else {
        println_colored("\n!!! MISSAO BEM-SUCEDIDA!", COLOR_GREEN);
        print_colored("   Distancia total: ", COLOR_WHITE);
        set_color(COLOR_YELLOW);
        printf("%d unidades\n", result);
        
        int terra_idx = -1, centauri_idx = -1;
        for (int i = 0; i < graph->num_stations; i++) {
            if (strcmp(graph->stations[i].name, "Terra") == 0) terra_idx = i;
            if (strcmp(graph->stations[i].name, "Centauri") == 0) centauri_idx = i;
        }
        
        if (terra_idx != -1 && centauri_idx != -1) {
            int path[MAX_STATIONS];
            int path_length = 0;
            int current = centauri_idx;
            
            while (current != -1) {
                path[path_length++] = current;
                current = previous[current];
            }
            
            print_colored("\n>>> Rota de resgate: ", COLOR_CYAN);
            for (int i = path_length - 1; i >= 0; i--) {
                if (i == path_length - 1) {
                    set_color(COLOR_GREEN);
                } else if (i == 0) {
                    set_color(COLOR_RED);
                } else {
                    set_color(COLOR_WHITE);
                }
                printf("%s", graph->stations[path[i]].name);
                if (i > 0) {
                    print_colored(" -> ", COLOR_YELLOW);
                }
            }
            printf("\n");
        }
        
        free(distance);
        free(previous);
    }
    
    double mission_end = get_time_ms();
    print_colored("\n*** Tempo total da missao: ", COLOR_WHITE);
    set_color(COLOR_CYAN);
    printf("%.2f ms\n", mission_end - mission_start);
    
    println_colored("\n+=============================================================+", COLOR_GREEN);
    print_colored("|                   ", COLOR_GREEN);
    print_colored("MISSAO CONCLUIDA", COLOR_WHITE);
    println_colored("                    |", COLOR_GREEN);
    println_colored("+=============================================================+", COLOR_GREEN);
}

/**
 * Funcao para bloquear rotas interativamente
 * @param graph Ponteiro para o grafo
 */
void block_routes_interactive(Graph* graph) {
    if (graph->num_stations == 0) {
        println_colored("\n!!! AVISO: Nenhuma estacao carregada!", COLOR_RED);
        println_colored("    Carregue primeiro o arquivo CSV (opcao 1)", COLOR_YELLOW);
        return;
    }
    
    // Criar array para armazenar todas as rotas ativas
    typedef struct {
        char from[MAX_NAME_LEN];
        char to[MAX_NAME_LEN];
        int weight;
        int blocked;
    } RouteInfo;
    
    RouteInfo routes[MAX_STATIONS * MAX_STATIONS];
    int route_count = 0;
    
    // Coletar todas as rotas
    for (int i = 0; i < graph->num_stations; i++) {
        Edge* edge = graph->stations[i].edges;
        while (edge) {
            if (strcmp(graph->stations[i].name, graph->stations[edge->to].name) < 0) {
                strcpy(routes[route_count].from, graph->stations[i].name);
                strcpy(routes[route_count].to, graph->stations[edge->to].name);
                routes[route_count].weight = edge->weight;
                routes[route_count].blocked = edge->blocked;
                route_count++;
            }
            edge = edge->next;
        }
    }
    
    if (route_count == 0) {
        println_colored("\n!!! AVISO: Nenhuma rota disponivel!", COLOR_RED);
        return;
    }
    
    println_colored("\n+==============================================+", COLOR_RED);
    println_colored("|           BLOQUEAR/DESBLOQUEAR ROTAS       |", COLOR_RED);
    println_colored("+==============================================+", COLOR_RED);
    println_colored("\nROTAS DISPONIVEIS:", COLOR_WHITE);
    
    for (int i = 0; i < route_count; i++) {
        print_colored("  ", COLOR_CYAN);
        set_color(COLOR_YELLOW);
        printf("%3d. ", i+1);
        set_color(COLOR_WHITE);
        printf("%-15s", routes[i].from);
        print_colored(" <-> ", COLOR_CYAN);
        printf("%-15s", routes[i].to);
        print_colored(" (peso: ", COLOR_LIGHT_GRAY);
        printf("%d) ", routes[i].weight);
        
        if (routes[i].blocked) {
            print_colored("[BLOQUEADA]", COLOR_RED);
        } else {
            print_colored("[ATIVA]", COLOR_GREEN);
        }
        printf("\n");
    }
    
    print_colored("\nDigite o indice da rota (1-", COLOR_YELLOW);
    printf("%d): ", route_count);
    int route_idx;
    scanf("%d", &route_idx);
    route_idx--; // Converter para indice baseado em 0
    
    if (route_idx < 0 || route_idx >= route_count) {
        println_colored("Indice invalido!", COLOR_RED);
        return;
    }
    
    RouteInfo* selected = &routes[route_idx];
    
    if (selected->blocked) {
        print_colored("\nRota atualmente BLOQUEADA. Desbloquear? (s/n): ", COLOR_YELLOW);
        char choice;
        scanf(" %c", &choice);
        
        if (choice == 's' || choice == 'S') {
            if (block_unblock_route(graph, selected->from, selected->to, 0)) {
                print_colored("\n+ Rota ", COLOR_GREEN);
                print_colored(selected->from, COLOR_WHITE);
                print_colored(" <-> ", COLOR_CYAN);
                print_colored(selected->to, COLOR_WHITE);
                println_colored(" DESBLOQUEADA com sucesso!", COLOR_GREEN);
            }
        }
    } else {
        print_colored("\nRota atualmente ATIVA. Bloquear? (s/n): ", COLOR_YELLOW);
        char choice;
        scanf(" %c", &choice);
        
        if (choice == 's' || choice == 'S') {
            if (block_unblock_route(graph, selected->from, selected->to, 1)) {
                print_colored("\n+ Rota ", COLOR_GREEN);
                print_colored(selected->from, COLOR_WHITE);
                print_colored(" <-> ", COLOR_CYAN);
                print_colored(selected->to, COLOR_WHITE);
                println_colored(" BLOQUEADA com sucesso!", COLOR_GREEN);
            }
        }
    }
}

/**
 * Funcao para salvar dados em arquivo
 * @param graph Ponteiro para o grafo
 */
void save_to_file(Graph* graph) {
    char filename[100];
    printf("Digite o nome do arquivo para salvar: ");
    scanf("%s", filename);
    
    FILE* file = fopen(filename, "w");
    if (!file) {
        printf("ERRO: Nao foi possivel criar o arquivo!\n");
        return;
    }
    
    for (int i = 0; i < graph->num_stations; i++) {
        Edge* edge = graph->stations[i].edges;
        if (edge) {
            fprintf(file, "%s", graph->stations[i].name);
            while (edge) {
                fprintf(file, ",%s,%d", graph->stations[edge->to].name, edge->weight);
                edge = edge->next;
            }
            fprintf(file, "\n");
        }
    }
    
    fclose(file);
    printf("Dados salvos em '%s' com sucesso!\n", filename);
}

int main() {
    Graph* graph = (Graph*)malloc(sizeof(Graph));
    graph->num_stations = 0;
    
    for (int i = 0; i < MAX_STATIONS; i++) {
        graph->stations[i].edges = NULL;
        strcpy(graph->stations[i].name, "");
    }
    
    int option;
    char filename[100];
    
    clear_screen();
    println_colored("+=======================================================================+", COLOR_CYAN);
    println_colored("|                                                                       |", COLOR_CYAN);
    print_colored("|               ", COLOR_CYAN);
    print_colored(">>> SISTEMA DE RESGATE ESPACIAL <<<", COLOR_WHITE);
    println_colored("               |", COLOR_CYAN);
    print_colored("|                           ", COLOR_CYAN);
    print_colored("ANO 2157", COLOR_YELLOW);
    println_colored("                            |", COLOR_CYAN);
    println_colored("|                                                                       |", COLOR_CYAN);
    println_colored("|      Missao: Resgate da estacao orbital Centauri                    |", COLOR_CYAN);
    println_colored("|      Status: Rotas principais comprometidas                         |", COLOR_CYAN);
    println_colored("|      Objetivo: Encontrar rota alternativa segura                    |", COLOR_CYAN);
    println_colored("|                                                                       |", COLOR_CYAN);
    println_colored("+=======================================================================+", COLOR_CYAN);
    
    println_colored("\n*** Bem-vindo, Engenheiro-Chefe da Missao de Resgate!", COLOR_GREEN);
    println_colored("    A tripulacao de Centauri conta com voce!\n", COLOR_WHITE);
    
    print_colored("Pressione ENTER para continuar...", COLOR_YELLOW);
    getchar();
    
    do {
        show_menu();
        scanf("%d", &option);
        
        switch(option) {
            case 1:
                double start_time = get_time_ms();
                int lines = load_from_csv(graph, "estacoeserotas (1).csv");
                double end_time = get_time_ms();
                
                if (lines > 0) {
                    print_colored("+ ", COLOR_GREEN);
                    set_color(COLOR_WHITE);
                    printf("%d linhas processadas, ", lines);
                    set_color(COLOR_GREEN);
                    printf("%d estacoes carregadas\n", graph->num_stations);
                    print_colored("*** Tempo de carregamento: ", COLOR_CYAN);
                    printf("%.2f ms\n", end_time - start_time);
                } else {
                    println_colored("x Falha no carregamento do arquivo!", COLOR_RED);
                    println_colored("  Certifique-se de que o arquivo 'estacoeserotas (1).csv' existe!", COLOR_YELLOW);
                }
                break;
                
            case 2:
                add_station_manually(graph);
                break;
                
            case 3:
                add_route_manually(graph);
                break;
                
            case 4:
                remove_route_manually(graph);
                break;
                
            case 5:
                list_stations(graph);
                break;
                
            case 6:
                list_all_routes(graph);
                break;
                
            case 7:
                find_shortest_path_interactive(graph);
                break;
                
            case 8:
                block_routes_interactive(graph);
                break;
                
            case 9:
                check_connectivity(graph);
                break;
                
            case 10:
                execute_rescue_mission(graph);
                break;
                
            case 11:
                save_to_file(graph);
                break;
                
            case 0:
                clear_screen();
                println_colored("+=============================================================+", COLOR_YELLOW);
                print_colored("|                  ", COLOR_YELLOW);
                print_colored("ENCERRANDO SISTEMA", COLOR_WHITE);
                println_colored("                   |", COLOR_YELLOW);
                println_colored("+=============================================================+", COLOR_YELLOW);
                println_colored(">>> Obrigado por usar o Sistema de Navegacao Espacial!", COLOR_GREEN);
                println_colored("    A galaxia agradece seus servicos, Engenheiro-Chefe!", COLOR_WHITE);
                break;
                
            default:
                println_colored("XXX Opcao invalida! Tente novamente.", COLOR_RED);
        }
        
        if (option != 0) {
            print_colored("\n*** Pressione Enter para continuar...", COLOR_CYAN);
            getchar();
            getchar();
        }
        
    } while (option != 0);
    
    for (int i = 0; i < graph->num_stations; i++) {
        Edge* edge = graph->stations[i].edges;
        while (edge) {
            Edge* next = edge->next;
            free(edge);
            edge = next;
        }
    }
    
    free(graph);
    
    println_colored("\n>>> Sistema encerrado com sucesso!", COLOR_GREEN);
    println_colored("   Ate a proxima missao espacial! ***", COLOR_CYAN);
    set_color(COLOR_RESET);
    return 0;
}