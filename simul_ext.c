/*
* En cabeceras he observado que deberia de hacer falta una estructura de bloque de directorias tal
* como existe para inodos en la que se rellene el bloque con entradas vacias ya que ahora mismo es como 
* si el bloque de directorios tuviera el tamaño del solamente lo que ocupa y no los 512 bytes que ocupa cada bloque
* Por lo que me parece funciona gracias a que al crear el array donde se guarda el bloque de directorios el array 
* que se crea tiene el tamaño fijo de 512 bytes que viene de la variable SIZE_BLOQUE y gracias a eso es como si 
* el bloque se rellenase al completo.
*/

#include<stdio.h>
#include<string.h>
#include<ctype.h>
#include "cabeceras.h"

#define LONGITUD_COMANDO 100

void Printbytemaps(EXT_BYTE_MAPS *ext_bytemaps);
int ComprobarComando(char *strcomando, char *orden, char *argumento1, char *argumento2);
void LeeSuperBloque(EXT_SIMPLE_SUPERBLOCK *psup);
int BuscaFich(EXT_ENTRADA_DIR *directorio, EXT_BLQ_INODOS *inodos, 
              char *nombre);
void Directorio(EXT_ENTRADA_DIR *directorio, EXT_BLQ_INODOS *inodos);
int Renombrar(EXT_ENTRADA_DIR *directorio, EXT_BLQ_INODOS *inodos, 
              char *nombreantiguo, char *nombrenuevo);
int Imprimir(EXT_ENTRADA_DIR *directorio, EXT_BLQ_INODOS *inodos, 
             EXT_DATOS *memdatos, char *nombre);
int Borrar(EXT_ENTRADA_DIR *directorio, EXT_BLQ_INODOS *inodos,
           EXT_BYTE_MAPS *ext_bytemaps, EXT_SIMPLE_SUPERBLOCK *ext_superblock,
           char *nombre,  FILE *fich);
int Copiar(EXT_ENTRADA_DIR *directorio, EXT_BLQ_INODOS *inodos,
           EXT_BYTE_MAPS *ext_bytemaps, EXT_SIMPLE_SUPERBLOCK *ext_superblock,
           EXT_DATOS *memdatos, char *nombreorigen, char *nombredestino,  FILE *fich);
void Grabarinodosydirectorio(EXT_ENTRADA_DIR *directorio, EXT_BLQ_INODOS *inodos, FILE *fich);
void GrabarByteMaps(EXT_BYTE_MAPS *ext_bytemaps, FILE *fich);
void GrabarSuperBloque(EXT_SIMPLE_SUPERBLOCK *ext_superblock, FILE *fich);
void GrabarDatos(EXT_DATOS *memdatos, FILE *fich);

int main()
{
	char comando[LONGITUD_COMANDO];
	char orden[LONGITUD_COMANDO];
	char argumento1[LONGITUD_COMANDO];
	char argumento2[LONGITUD_COMANDO];
	 
	int i,j;
	unsigned long int m;
    EXT_SIMPLE_SUPERBLOCK ext_superblock;
    EXT_BYTE_MAPS ext_bytemaps;
    EXT_BLQ_INODOS ext_blq_inodos;
    EXT_ENTRADA_DIR directorio[MAX_FICHEROS];
    EXT_DATOS memdatos[MAX_BLOQUES_DATOS];
    EXT_DATOS datosfich[MAX_BLOQUES_PARTICION];
    int entradadir;
    int grabardatos;
    FILE *fent;

    grabardatos = 0;
     
    // Lectura del fichero completo de una sola vez    
    fent = fopen("particion.bin","r+b");
    fread(&datosfich, SIZE_BLOQUE, MAX_BLOQUES_PARTICION, fent);    
     
     
    memcpy(&ext_superblock,(EXT_SIMPLE_SUPERBLOCK *)&datosfich[0], SIZE_BLOQUE);
    memcpy(&directorio,(EXT_ENTRADA_DIR *)&datosfich[3], SIZE_BLOQUE);
    memcpy(&ext_bytemaps,(EXT_BLQ_INODOS *)&datosfich[1], SIZE_BLOQUE);
    memcpy(&ext_blq_inodos,(EXT_BLQ_INODOS *)&datosfich[2], SIZE_BLOQUE);
    memcpy(&memdatos,(EXT_DATOS *)&datosfich[4],MAX_BLOQUES_DATOS*SIZE_BLOQUE);
     
    // Buce de tratamiento de comandos
    for (;;){
        // Lectura de comando
		do {
		printf (">> ");
		fflush(stdin);
		fgets(comando, LONGITUD_COMANDO, stdin);
		} while (ComprobarComando(comando,orden,argumento1,argumento2) != 0);

        // Comprobación de comando
	    if (strcmp(orden,"dir")==0) {
            Directorio(&directorio,&ext_blq_inodos);
        } else if (strcmp(orden, "info") == 0) {
            LeeSuperBloque(&ext_superblock);
        } else if (strcmp(orden, "bytemaps") == 0) {
            Printbytemaps(&ext_bytemaps);
        } else if (strcmp(orden, "rename") == 0) {
            Renombrar(&directorio, &ext_blq_inodos, argumento1, argumento2);
        } else if (strcmp(orden, "imprimir") == 0) {
            Imprimir(&directorio, &ext_blq_inodos, &memdatos, argumento1);
        } else if (strcmp(orden, "remove") == 0) {
            Borrar(&directorio, &ext_blq_inodos, &ext_bytemaps, &ext_superblock, argumento1, fent);
        } else if (strcmp(orden, "copy") == 0) {
            Copiar(&directorio, &ext_blq_inodos, &ext_bytemaps, &ext_superblock, &memdatos, argumento1, argumento2, fent);
        }

        // Escritura de metadatos en comandos rename, remove, copy
        Grabarinodosydirectorio(directorio, &ext_blq_inodos,fent);
        GrabarByteMaps(&ext_bytemaps,fent);
        GrabarSuperBloque(&ext_superblock,fent);
        if (grabardatos)
           GrabarDatos(&memdatos,fent);
        grabardatos = 0;
        //Si el comando es salir se habrán escrito todos los metadatos
        //faltan los datos y cerrar
        if (strcmp(orden,"salir")==0){
            GrabarDatos(&memdatos,fent);
            fclose(fent);
            return 0;
        }
    }
}

int ComprobarComando(char *strcomando, char *orden, char *argumento1, char *argumento2) {
    // Línea más larga que el buffer
    if (strchr(strcomando, '\n') == NULL) {
        int c;
        while ((c = getchar()) != '\n' && c != EOF);
        printf("ERROR: comando demasiado largo\n");
        return 1;
    }

    // Línea vacía
    if (strcomando[0] == '\n') {
        return 1;
    }

    // Separar orden y argumentos
    orden[0] = argumento1[0] = argumento2[0] = '\0';
    sscanf(strcomando, "%s %s %s", orden, argumento1, argumento2);

    if (strcmp(orden, "info") == 0 || strcmp(orden, "bytemaps") == 0 
    || strcmp(orden, "dir") == 0 || strcmp(orden, "salir") == 0) {
        if (argumento1[0] != '\0' || argumento2[0] != '\0') {
            printf("ERROR: comando '%s' no requiere argumentos\n", orden);
            return 1;
        }
    } else if (strcmp(orden, "imprimir") == 0 || strcmp(orden, "remove") == 0) {
        if (argumento1[0] == '\0' || argumento2[0] != '\0') {
            printf("ERROR: comando '%s' requiere un argumento\n", orden);
            return 1;
        }
    } else if (strcmp(orden, "copy") == 0 || strcmp(orden, "rename") == 0) {
        if (argumento1[0] == '\0' || argumento2[0] == '\0') {
            printf("ERROR: comando '%s' requiere dos argumentos\n", orden);
            return 1;
        }
    } else {
        printf("ERROR: comando ilegal [bytemaps, copy, dir, info, imprimir, rename, remove, salir]\n");
        return 1;
    }

    return 0;
}

void LeeSuperBloque(EXT_SIMPLE_SUPERBLOCK *psup) {
    printf("Bloque %d Bytes\n", psup->s_block_size);
    printf("inodos particion = %d\n", psup->s_inodes_count);
    printf("inodos libres = %d\n", psup->s_free_inodes_count);
    printf("bloques particiones = %d\n", psup->s_blocks_count);
    printf("bloques libres = %d\n", psup->s_free_blocks_count);
    printf("primer bloque de datos = %d\n", psup->s_first_data_block);
}

void Printbytemaps(EXT_BYTE_MAPS *ext_bytemaps) {
    printf("Inodos: ");
    for (int i = 0; i < MAX_INODOS; i++) {
        printf("%d ", ext_bytemaps->bmap_inodos[i]);
    }

    printf("\nBloques [0-25]: ");
    for (int i = 0; i <= 25; i++) {
        printf("%d ", ext_bytemaps->bmap_bloques[i]);
    }

    printf("\n");
}

int BuscaFich(EXT_ENTRADA_DIR *directorio, EXT_BLQ_INODOS *inodos, 
              char *nombre) {
    for (int i = 0; i < MAX_FICHEROS; i++) {
        if (strcmp(nombre, directorio[i].dir_nfich) == 0) {
            return i;
        }
    }

    return -1;
}

void Directorio(EXT_ENTRADA_DIR *directorio, EXT_BLQ_INODOS *inodos) {
    EXT_ENTRADA_DIR fichero;

    for (int i = 0; i < MAX_FICHEROS; i++) {
        fichero = directorio[i];
        if (fichero.dir_inodo != NULL_INODO && fichero.dir_inodo > 2) {
            printf("Nombre: %s  tamaño: %d  inodo: %d bloques:",
                   fichero.dir_nfich, 
                   inodos->blq_inodos[fichero.dir_inodo].size_fichero,
                   fichero.dir_inodo);

            for (int j = 0; j < MAX_NUMS_BLOQUE_INODO; j++) {
                if (inodos->blq_inodos[fichero.dir_inodo].i_nbloque[j] != NULL_BLOQUE) {
                    printf(" %d", inodos->blq_inodos[fichero.dir_inodo].i_nbloque[j]);
                }
            }

            printf("\n");
        }
    }
}

int Renombrar(EXT_ENTRADA_DIR *directorio, EXT_BLQ_INODOS *inodos,
              char *nombreantiguo, char *nombrenuevo) {
    int entrada;

    // Comprobar que el nombre nuevo tenga una longitud valida
    if (strlen(nombrenuevo) >= LEN_NFICH) {
        printf("ERROR: El nombre del fichero es demasiado largo\n");
        return 1;
    }
    
    // Comprobar que el nombre nuevo no exista
    if (BuscaFich(directorio, inodos, nombrenuevo) != -1) {
        printf("ERROR: El fichero %s ya existe\n", nombrenuevo);
        return 1;
    }

    // Comprobar que el nombre antiguo existe
    entrada = BuscaFich(directorio, inodos, nombreantiguo);
    if (entrada == -1) {
        printf("ERROR: Fichero %s no existe\n", nombreantiguo);
        return 1;
    }

    // Renombrar el fichero
    strncpy(directorio[entrada].dir_nfich, nombrenuevo, LEN_NFICH);
    return 0;
}

int Imprimir(EXT_ENTRADA_DIR *directorio, EXT_BLQ_INODOS *inodos, 
             EXT_DATOS *memdatos, char *nombre) {
    int entrada;
    int inodo;
    int size_fichero;

    // Comprobar que el nombre exista
    entrada = BuscaFich(directorio, inodos, nombre);
    if (entrada == -1) {
        printf("ERROR: Fichero %s no encontrado\n", nombre);
        return 1;
    }

    inodo = directorio[entrada].dir_inodo;
    size_fichero = inodos->blq_inodos[inodo].size_fichero;

    for (int i = 0; i < MAX_NUMS_BLOQUE_INODO; i++) {
        if (inodos->blq_inodos[inodo].i_nbloque[i] != NULL_BLOQUE) {
            if (size_fichero > SIZE_BLOQUE) {
                fwrite(memdatos[inodos->blq_inodos[inodo].i_nbloque[i] - PRIM_BLOQUE_DATOS].dato, sizeof(unsigned char), SIZE_BLOQUE, stdout);
                size_fichero -= SIZE_BLOQUE;
            } else {
                fwrite(memdatos[inodos->blq_inodos[inodo].i_nbloque[i] - PRIM_BLOQUE_DATOS].dato, sizeof(unsigned char), size_fichero, stdout);
                size_fichero = 0;
            }
        }
    }

    printf("\n");
    return 0;
    
}

int Borrar(EXT_ENTRADA_DIR *directorio, EXT_BLQ_INODOS *inodos,
           EXT_BYTE_MAPS *ext_bytemaps, EXT_SIMPLE_SUPERBLOCK *ext_superblock,
           char *nombre,  FILE *fich) {
    int entrada;
    int inodo;

    // Comprobar que el fichero existe
    entrada = BuscaFich(directorio, inodos, nombre);

    if (entrada == -1) {
        printf("ERROR: Fichero %s no encontrado\n", nombre);
        return 1;
    }

    inodo = directorio[entrada].dir_inodo;

    // Liberar lo relacionado con los bloques
    for (int i = 0; i < MAX_NUMS_BLOQUE_INODO; i++) {
        if (inodos->blq_inodos[inodo].i_nbloque[i] != NULL_BLOQUE) {
            ext_bytemaps->bmap_bloques[inodos->blq_inodos[inodo].i_nbloque[i]] = 0;
            ext_superblock->s_free_blocks_count++;
            inodos->blq_inodos[inodo].i_nbloque[i] = NULL_BLOQUE;
        }
    }

    // Liberar lo relacionado con los inodos
    inodos->blq_inodos[inodo].size_fichero = 0;
    ext_bytemaps->bmap_inodos[inodo] = 0;
    ext_superblock->s_free_inodes_count++;

    // Liberar lo relacionado con el directorio
    memset(directorio[entrada].dir_nfich, 0, LEN_NFICH);
    directorio[entrada].dir_inodo = NULL_INODO;

    return 0;
}
        
int Copiar(EXT_ENTRADA_DIR *directorio, EXT_BLQ_INODOS *inodos,
           EXT_BYTE_MAPS *ext_bytemaps, EXT_SIMPLE_SUPERBLOCK *ext_superblock,
           EXT_DATOS *memdatos, char *nombreorigen, char *nombredestino,  FILE *fich) {
    int entrada;
    int inodo;
    int inodo_nuevo;
    int bloques_necesarios = 0;

    // Comprobar que el nombre nuevo tenga una longitud valida
    if (strlen(nombredestino) >= LEN_NFICH) {
        printf("ERROR: El nombre del fichero es demasiado largo\n");
        return 1;
    }
    
    // Comprobar que el nombre nuevo no exista
    if (BuscaFich(directorio, inodos, nombredestino) != -1) {
        printf("ERROR: El fichero %s ya existe\n", nombredestino);
        return 1;
    }

    // Comprobar que el nombre antiguo existe
    entrada = BuscaFich(directorio, inodos, nombreorigen);
    if (entrada == -1) {
        printf("ERROR: Fichero %s no existe\n", nombreorigen);
        return 1;
    }

    inodo = directorio[entrada].dir_inodo;

    // Contar los bloques que ocupa el origen
    for (int i = 0; i < MAX_NUMS_BLOQUE_INODO; i++) {
        if (inodos->blq_inodos[inodo].i_nbloque[i] != NULL_BLOQUE) {
            bloques_necesarios++;
        }
    }

    // Comprobar que haya suficiente espacio en el disco
    if (ext_superblock->s_free_inodes_count == 0 ||
        ext_superblock->s_free_blocks_count < bloques_necesarios) {
        printf("ERROR: No hay suficiente espacio para copiar el fichero\n");
        return 1;
    }

    // Buscar un inodo libre
    for (int i = 0; i < MAX_INODOS; i++) {
        if (ext_bytemaps->bmap_inodos[i] == 0) {
            inodo_nuevo = i;
            ext_superblock->s_free_inodes_count--;
            ext_bytemaps->bmap_inodos[inodo_nuevo] = 1;
            inodos->blq_inodos[i].size_fichero = inodos->blq_inodos[inodo].size_fichero;
            break;
        }
    }

    // Rellenar los bloques del inodo nuevo
    for (int i = 0; i < MAX_NUMS_BLOQUE_INODO; i++) {
        inodos->blq_inodos[inodo_nuevo].i_nbloque[i] = NULL_BLOQUE;
    }

    // Copiar los bloques en unos bloques libres
    for (int i = 0; i < MAX_NUMS_BLOQUE_INODO; i++) {
        if (inodos->blq_inodos[inodo].i_nbloque[i] == NULL_BLOQUE) {
            continue;
        }

        for (int j = PRIM_BLOQUE_DATOS; j < MAX_BLOQUES_DATOS + PRIM_BLOQUE_DATOS; j++) {
            if (ext_bytemaps->bmap_bloques[j] == 0) {
                memcpy(memdatos[j - PRIM_BLOQUE_DATOS].dato, memdatos[inodos->blq_inodos[inodo].i_nbloque[i] - PRIM_BLOQUE_DATOS].dato, SIZE_BLOQUE);
                ext_bytemaps->bmap_bloques[j] = 1;
                ext_superblock->s_free_blocks_count--;
                inodos->blq_inodos[inodo_nuevo].i_nbloque[i] = j;
                break;
            }
        }
    }
    
    // Agregar el fichero al directorio
    for (int i = 0; i < MAX_FICHEROS; i++) {
        if (directorio[i].dir_inodo == NULL_INODO) {
            strncpy(directorio[i].dir_nfich, nombredestino, LEN_NFICH);
            directorio[i].dir_inodo = inodo_nuevo;
            break;
        }
    }

    return 0;
}

void Grabarinodosydirectorio(EXT_ENTRADA_DIR *directorio, EXT_BLQ_INODOS *inodos, FILE *fich) {
    fseek(fich, 2 * SIZE_BLOQUE, SEEK_SET);
    fwrite(inodos, SIZE_BLOQUE, 1, fich);

    fseek(fich, 3 * SIZE_BLOQUE, SEEK_SET);
    fwrite(directorio, SIZE_BLOQUE, 1, fich);
}

void GrabarByteMaps(EXT_BYTE_MAPS *ext_bytemaps, FILE *fich) {
    fseek(fich, SIZE_BLOQUE, SEEK_SET);
    fwrite(ext_bytemaps, SIZE_BLOQUE, 1, fich);
}

void GrabarSuperBloque(EXT_SIMPLE_SUPERBLOCK *ext_superblock, FILE *fich) {
    fseek(fich, 0, SEEK_SET);
    fwrite(ext_superblock, SIZE_BLOQUE, 1, fich);
}

void GrabarDatos(EXT_DATOS *memdatos, FILE *fich) {
    fseek(fich, 4 * SIZE_BLOQUE, SEEK_SET);
    fwrite(memdatos, SIZE_BLOQUE, MAX_BLOQUES_DATOS, fich);
}