#include <stdio.h>
#include <stdlib.h>
#include <fcntl.h>
#include <unistd.h>

void unbwt(int fd_out, int length, int original_index, unsigned char *last_col) {
    // 1. Contar la frecuencia de cada carácter (Histograma)
    int count[256] = {0};
    for (int i = 0; i < length; i++) {
        count[last_col[i]]++;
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
        unsigned char c = last_col[i];
        LF[i] = start_pos[c];
        start_pos[c]++;
    }

    // 4. Reconstruir la cadena original (de atrás hacia adelante)
    unsigned char *original_data = (unsigned char *)malloc(length);
    int curr = original_index;
    
    for (int i = length - 1; i >= 0; i--) {
        original_data[i] = last_col[curr];
        curr = LF[curr]; // El salto mágico
    }

    // 5. Escribir el bloque descomprimido al archivo de salida
    write(fd_out, original_data, length);

    // Liberar memoria
    free(LF);
    free(original_data);
}

int main(int argc, char *argv[]) {
    if (argc != 3) {
        printf("Uso: %s <archivo_comprimido.bwt> <archivo_descomprimido>\n", argv[0]);
        return 1;
    }

    int fd_in = open(argv[1], O_RDONLY);
    if (fd_in < 0) {
        printf("Error al abrir archivo comprimido");
        return 1;
    }

    int fd_out = open(argv[2], O_WRONLY | O_CREAT | O_TRUNC, 0644);
    if (fd_out < 0) {
        printf("Error al crear archivo de salida");
        close(fd_in);
        return 1;
    }

    int length, original_index;
    ssize_t bytes_read;

    while (1) {
        // Leer tamaño del bloque
        bytes_read = read(fd_in, &length, sizeof(int));
        if (bytes_read == 0) break; // Fin del archivo
        if (bytes_read < (ssize_t)sizeof(int)) break; // Lectura incompleta/error

        // Leer índice original
        read(fd_in, &original_index, sizeof(int));

        // Leer los datos numéricos (generados por MTF)
        unsigned char *last_col = (unsigned char *)malloc(length);
        read(fd_in, last_col, length);

        // 2. Ahora que ya son letras, aplicamos la descompresión BWT
        unbwt(fd_out, length, original_index, last_col);

        free(last_col);
    }

    close(fd_in);
    close(fd_out);

    return 0;
}
