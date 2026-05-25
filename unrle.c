#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <fcntl.h>
#include <unistd.h>

void unrle(int fd_out, int original_length, int indice_original, int rle_tamano, unsigned char *rle_buffer) {
    unsigned char *bwt_buffer = (unsigned char *)malloc(original_length); // Almacenar datos descomprimidos
    
    int in_pos = 0;  // Posición de lectura en el buffer RLE
    int out_pos = 0; // Posición de escritura en el buffer bwt
    
    int run_len = 0;
    int last_char = -1;

    while (in_pos < rle_tamano && out_pos < original_length) {
        unsigned char c = rle_buffer[in_pos++];

        // Actualizamos nuestro contador de rachas
        if (c == last_char) {
            run_len++;
        } else {
            last_char = c;
            run_len = 1;
        }

        // Escribimos el carácter actual
        bwt_buffer[out_pos++] = c;

        // Si llegamos a 3 caracteres iguales seguidos, el siguiente byte es el "exceso"
        if (run_len == 3) {
            if (in_pos < rle_tamano) {
                int exceso = rle_buffer[in_pos++]; // Leemos el número de repeticiones extra
                
                // Generamos los caracteres faltantes
                for (int j = 0; j < exceso; j++) {
                    bwt_buffer[out_pos++] = c;
                }
            }
            // Reiniciamos la racha para la siguiente secuencia
            run_len = 0;
        }
    }

    // Encabezado para unbwt
    write(fd_out, &original_length, sizeof(int));
    write(fd_out, &indice_original, sizeof(int));
    
    // Datos descomprimidos
    write(fd_out, bwt_buffer, original_length);

    free(bwt_buffer);
}

int main(int argc, char *argv[]) {
    if (argc != 2) {
        perror("Uso: unrle <archivo.rle>");
        exit(EXIT_FAILURE);
    }

    int fd_in = open(argv[1], O_RDONLY);
    if (fd_in < 0) {
        perror("Error: No se pudo abrir archivo RLE.");
        exit(EXIT_FAILURE);
    }

    // Renombrar para archivo de salida (quitar extension .rle)
    char archivo_salida[256];
    strncpy(archivo_salida, argv[1], sizeof(archivo_salida)-1);
    archivo_salida[sizeof(archivo_salida)-1] = '\0';
    char* punto = strrchr(archivo_salida, '.');
    if (punto != NULL && strcmp(punto, ".rle") == 0) {
        *punto = '\0';
    } else {
        perror("Error: El archivo debe ser .rle.");
        exit(EXIT_FAILURE);
    }

    int fd_out = open(archivo_salida, O_WRONLY | O_CREAT | O_TRUNC, 0644);
    if (fd_out < 0) {
        printf("Error al crear archivo de salida");
        close(fd_in);
        exit(EXIT_FAILURE);
    }

    int original_length, indice_original, rle_tamano;
    ssize_t bytes_leidos;

    while (1) {
        bytes_leidos = read(fd_in, &original_length, sizeof(int));
        
        if (bytes_leidos == 0) break;
        if (bytes_leidos < (ssize_t)sizeof(int)) break;

        read(fd_in, &indice_original, sizeof(int));
        read(fd_in, &rle_tamano, sizeof(int));

        unsigned char *rle_buffer = (unsigned char *)malloc(rle_tamano);
        read(fd_in, rle_buffer, rle_tamano);

        unrle(fd_out, original_length, indice_original, rle_tamano, rle_buffer);

        free(rle_buffer);
    }

    close(fd_in);
    close(fd_out);

    exit(EXIT_SUCCESS);
}
