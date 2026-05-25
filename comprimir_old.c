#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/wait.h>
#include <string.h>

int main(int argc, char *argv[]) {
    if (argc != 2) {
        perror("Uso: comprimir <archivo>");
        exit(EXIT_FAILURE);
    }

    char *archivo_entrada = argv[1];
    char archivo_bwt[256];
    char archivo_rle[256];

    snprintf(archivo_bwt, sizeof(archivo_bwt), "%s.bwt", archivo_entrada);
    snprintf(archivo_rle, sizeof(archivo_rle), "%s.rle", archivo_entrada);

    // Proceso para ejecutar 'bwt'
    pid_t pid_bwt = fork();

    if (pid_bwt == -1) {
        perror("Error: Fallo en fork() para BWT.");
        return 1;
    } else if (pid_bwt == 0) {
        execlp("bwt", "bwt", archivo_entrada, NULL);
        
        // Si execlp tiene éxito, el código NUNCA llega aquí.
        perror("Error: No se encontro ejecutable para BWT.");
        exit(EXIT_FAILURE);
    }

    int estado_bwt;
    waitpid(pid_bwt, &estado_bwt, 0); // Esperar a que BWT termine

    // Verificamos si BWT terminó sin errores (return 0)
    if (WIFEXITED(estado_bwt) && WEXITSTATUS(estado_bwt) == 0) {
        
        // Proceso para ejecutar 'rle'
        pid_t pid_rle = fork();

        if (pid_rle == -1) {
            perror("Error: Fallo en fork() para RLE.");
            exit(EXIT_FAILURE);
        } else if (pid_rle == 0) {
            execlp("rle", "rle", archivo_bwt, NULL);
            
            perror("Error: No se encontro ejecutable para RLE.");
            exit(EXIT_FAILURE);
        }

        int estado_rle;
        waitpid(pid_rle, &estado_rle, 0); // Esperar a que RLE termine

        if (WIFEXITED(estado_rle) && WEXITSTATUS(estado_rle) == 0) {
            unlink(archivo_bwt);
        } else {
            perror("Error durante la ejecucion de RLE.");
            exit(EXIT_FAILURE);
        }
    } else {
        perror("Error durante la ejecucion de BWT.");
        exit(EXIT_FAILURE);
    }

    exit(EXIT_SUCCESS);
}