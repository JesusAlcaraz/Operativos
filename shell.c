#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/wait.h>
#include <fcntl.h>

int main() {
    // Agregar binarios a PATH
    char* path_actual = getenv("PATH");
    char nuevo_path[4096];
    snprintf(nuevo_path, sizeof(nuevo_path), "%s:/home/neo/dev/operativos/proyecto/bin", path_actual);
    if (setenv("PATH", nuevo_path, 1) != 0) {
        perror("Error al configurar PATH");
        exit(EXIT_FAILURE);
    }

    char* linea = NULL;
    size_t tamano = 0;
    char* args[100];
    int argc;

    // LOOP principal
    while (1) {
        printf("UNISHELL> ");
        fflush(stdout);

        // Leer
        if (getline(&linea, &tamano, stdin) == -1) {
            break; // Salir con Ctrl+D
        }

        // Parsear (separar argumentos en un arreglo)
        int i = 0;
        args[i] = strtok(linea, " \t\r\n");
        while (args[i] != NULL) {
            i++;
            args[i] = strtok(NULL, " \t\r\n");
        }

        if (args[0] == NULL) continue; // Línea vacía

        argc = 0;
        while (args[argc] != NULL) {
            argc++;
        }

        // Evaluar Comandos Propios
        // Comandos como exit y cd que modifican el shell deben estar aqui
        if (strcmp(args[0], "exit") == 0) break;
        if (strcmp(args[0], "cd") == 0) {
            chdir(args[1]);
            continue;
        }
        if (strcmp(args[0], "comprimir") == 0) {
            if (argc != 2) {
                printf("Uso: comprimir <archivo>\n");
                continue;
            }

            pid_t pid_comprimir = fork();
            if (pid_comprimir == -1) {
                perror("Error: No se pudo crear el proceso para 'comprimir'.");
                continue;
            } else if (pid_comprimir == 0) {
                execlp("comprimir", "comprimir", args[1], NULL);
                
                perror("Error: No se encontro el ejecutable 'comprimir'.");
                exit(EXIT_FAILURE);
            }
            
            // Esperar a que termine proceso de 'comprimir'
            int estado_comprimir;
            waitpid(pid_comprimir, &estado_comprimir, 0);
            continue;        
        }

        // Evaluar Comandos Externos
        pid_t pid = fork();
        if (pid == 0) {
            execvp(args[0], args);

            // Si falla execvp esto se ejecuta, en caso contrario lo salta
            perror("Error al ejecutar comando");
            exit(EXIT_FAILURE);
        } else {
            waitpid(pid, NULL, 0); // Esperar a que termine el proceso hijo
        }
    }

    free(linea);
    
    exit(EXIT_SUCCESS);
}