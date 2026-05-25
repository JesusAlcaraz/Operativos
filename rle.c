#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <fcntl.h>
#include <unistd.h>

void rle(int fd_out, int original_length, int indice_original, unsigned char *buffer) {
    // Doble de memoria porque en el peor de los casos duplicaríamos los datos
    unsigned char *rle_buffer = (unsigned char *)malloc(original_length * 2);
    int rle_tam = 0;

    int i = 0;
    while (i < original_length) {
        unsigned char char_actual = buffer[i];
        int conteo = 1;

        // Contamos repeticiones del caracter actual
        // Límite de 255 extra DESPUÉS de los 3 primeros (total 258)
        while (i + conteo < original_length && buffer[i + conteo] == char_actual && conteo < 258) {
            conteo++;
        }

        // Solo agregamos un conteo si detectamos más de 2 repeticiones
        if (conteo > 2) {
            rle_buffer[rle_tam++] = char_actual;
            rle_buffer[rle_tam++] = char_actual;
            rle_buffer[rle_tam++] = char_actual;
            rle_buffer[rle_tam++] = (unsigned char)(conteo - 3); // Caracteres extra repetidos
        } else if (conteo == 2) {
            rle_buffer[rle_tam++] = char_actual;
            rle_buffer[rle_tam++] = char_actual;
        } else {
            rle_buffer[rle_tam++] = char_actual;
        }

        i += conteo; // Saltamos los caracteres repetidos
    }

    // Encabezado (12 bytes, 4 c/u)
    write(fd_out, &original_length, sizeof(int));
    write(fd_out, &indice_original, sizeof(int));
    write(fd_out, &rle_tam, sizeof(int));

    // Datos comprimidos
    write(fd_out, rle_buffer, rle_tam);

    free(rle_buffer);
}

int main(int argc, char *argv[]) {
    if (argc != 2) {
        perror("Uso: rle <archivo.bwt>");
        exit(EXIT_FAILURE);
    }

    int fd_in = open(argv[1], O_RDONLY);
    if (fd_in < 0) {
        perror("Error: No se pudo abrir el archivo de entrada.");
        exit(EXIT_FAILURE);
    }

    char archivo_salida[256];
    snprintf(archivo_salida, sizeof(archivo_salida), "%s.rle", argv[1]);

    int fd_out = open(archivo_salida, O_WRONLY | O_CREAT | O_TRUNC, 0644);
    if (fd_out < 0) {
        perror("Error: No se pudo crear el archivo de salida.");
        close(fd_in);
        exit(EXIT_SUCCESS);
    }

    int original_length, indice_original;
    ssize_t bytes_leidos;

    while (1) {
        // Leer tamaño original (Primeros 4 bytes)
        bytes_leidos = read(fd_in, &original_length, sizeof(int));
        
        if (bytes_leidos == 0) break;
        if (bytes_leidos < (ssize_t)sizeof(int)) break;

        // Leer índice original (Siguientes 4 bytes)
        read(fd_in, &indice_original, sizeof(int));

        // Leer los datos que vienen de BWT
        unsigned char *buffer = (unsigned char *)malloc(original_length);
        read(fd_in, buffer, original_length);

        // Procesar
        rle(fd_out, original_length, indice_original, buffer);

        free(buffer);
    }

    close(fd_in);
    close(fd_out);

    exit(EXIT_SUCCESS);
}
