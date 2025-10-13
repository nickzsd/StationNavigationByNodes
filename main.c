#include <stdio.h> //Padrão
#include <time.h>  //Para metricas de tempo

// === TIME UTILS === //

/**
 * @brief Estrutura para armazenar tempos de início e fim.
 */
typedef struct TimeSet {
    time_t start;
    time_t end;
} TimeSet;

/**
 * @brief Inicializa uma estrutura TimeSet com valores padrão.
 * @return Estrutura TimeSet inicializada.
 */
TimeSet initTime_set(){
    return (TimeSet){0, 0};
}

/**
 * @param _FuncName Nome da função que está chamando timenow (para log).
 * @param _Mode Modo de operação (0: Inicio, 1: Fim)
 * @brief Função que imprime o horário atual no console e retorna o tempo atual.
 */
time_t timenow(char* _FuncName, int _Mode) {
    time_t now;
    time(&now);
    printf("%s Horario atual: %s %s", 
        (_FuncName != "" ? _FuncName : ""), ctime(&now),
        (_Mode == 0 ? " (Inicio)\n" : (_Mode == 1 ? " (Fim)\n" : "\n")));

    return now;
}

/**
 * @param _Start Tempo de início.
 * @param _End Tempo de fim. 
 */
void timeDiff(time_t _Start, time_t _End) {
    double diff = difftime(_End, _Start);
    printf("Diferenca de tempo: %.2f segundos\n", diff);
}


int main() {
    TimeSet tset_main = initTime_set();
    
    tset_main.start = timenow("main", 0);
    
    // Simulação de alguma operação

    tset_main.end = timenow("main", 1);

    timeDiff(tset_main.start, tset_main.end);

    return 0;
}