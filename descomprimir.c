#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <fcntl.h>
#include <unistd.h>

// Toma el buffer comprimido y lo expande en bwt_buffer
void unrle(int original_length, int rle_tamano, unsigned char *rle_buffer, unsigned char *bwt_buffer) {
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
}

// Toma los datos expandidos, reconstruye el orden original y los escribe al disco
void unbwt(int fd_out, int length, int indice_original, unsigned char *ultima_col) {
    // 1. Contar la frecuencia de cada carácter (Histograma)
    int count[256] = {0};
    for (int i = 0; i < length; i++) {
        count[ultima_col[i]]++;
    }

    // 2. Calcular las posiciones de inicio en la Primera Columna (F)
    int start_pos[256];
    int sum = 0;
    for (int i = 0; i < 256; i++) {
        start_pos[i] = sum;
        sum += count[i];
    }

    // 3. Construir el vector LF (Last-to-First Mapping)
    int *LF = (int *)malloc(length * sizeof(int));
    for (int i = 0; i < length; i++) {
        unsigned char c = ultima_col[i];
        LF[i] = start_pos[c];
        start_pos[c]++;
    }

    // 4. Reconstruir la cadena original (de atrás hacia adelante)
    unsigned char *original_data = (unsigned char *)malloc(length);
    int curr = indice_original;
    
    for (int i = length - 1; i >= 0; i--) {
        original_data[i] = ultima_col[curr];
        curr = LF[curr]; // El salto mágico
    }

    // 5. Escribir el bloque descomprimido al archivo de salida final
    write(fd_out, original_data, length);

    // Liberar memoria
    free(LF);
    free(original_data);
}

int main(int argc, char *argv[]) {
    if (argc != 2) {
        perror("Uso: descomprimir <archivo.rle>");
        exit(EXIT_FAILURE);
    }

    // Abrimos el archivo comprimido
    int fd_in = open(argv[1], O_RDONLY);
    if (fd_in < 0) {
        perror("Error: No se pudo abrir archivo RLE.");
        exit(EXIT_FAILURE);
    }

    // Archivo de salida tendra mismo nombre pero sin .rle
    char archivo_salida[256];
    strncpy(archivo_salida, argv[1], sizeof(archivo_salida)-1);
    archivo_salida[sizeof(archivo_salida)-1] = '\0';
    
    char* punto = strrchr(archivo_salida, '.');
    if (punto != NULL && strcmp(punto, ".rle") == 0) {
        *punto = '\0'; // Cortamos la cadena justo donde empieza ".rle"
    } else {
        perror("Error: El archivo de entrada debe tener extension .rle.");
        close(fd_in);
        exit(EXIT_FAILURE);
    }

    int fd_out = open(archivo_salida, O_WRONLY | O_CREAT | O_TRUNC, 0644);
    if (fd_out < 0) {
        perror("Error al crear archivo de salida.");
        close(fd_in);
        exit(EXIT_FAILURE);
    }

    int original_length, indice_original, rle_tamano;
    ssize_t bytes_leidos;

    // Procesamos bloque a bloque
    while (1) {
        // Leer tamaño original del bloque reconstruido (Primeros 4 bytes)
        bytes_leidos = read(fd_in, &original_length, sizeof(int));
        
        if (bytes_leidos == 0) break; // Fin del archivo
        if (bytes_leidos < (ssize_t)sizeof(int)) break;

        read(fd_in, &indice_original, sizeof(int));
        read(fd_in, &rle_tamano, sizeof(int));

        unsigned char* rle_buffer = (unsigned char *)malloc(rle_tamano);
        unsigned char* bwt_buffer = (unsigned char *)malloc(original_length);

        // Leer datos RLE del disco a la memoria RAM
        read(fd_in, rle_buffer, rle_tamano);

        // Expandir RLE en memoria y almacenar en bwt_buffer
        unrle(original_length, rle_tamano, rle_buffer, bwt_buffer);

        // Invertir BWT y escribir al disco (fd_out)
        unbwt(fd_out, original_length, indice_original, bwt_buffer);

        // Liberar la memoria usada por este bloque antes de seguir con el siguiente
        free(rle_buffer);
        free(bwt_buffer);
    }

    close(fd_in);
    close(fd_out);

    exit(EXIT_SUCCESS);
}