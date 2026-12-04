#include<stdio.h>
#include<string.h>
#include<ctype.h>
#include "cabeceras.h"

#define LONGITUD_COMANDO 100

void Printbytemaps(EXT_BYTE_MAPS *ext_bytemaps);
int ComprobarComando(char *strcomando, char **orden, char **argumento1, char **argumento2);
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

int main(){
	char comando[LONGITUD_COMANDO];
	char *orden;
	char *argumento1;
	char *argumento2;
	
	int i,j;
	unsigned long int m;
    EXT_SIMPLE_SUPERBLOCK ext_superblock;
    EXT_BYTE_MAPS ext_bytemaps;
    EXT_BLQ_INODOS ext_blq_inodos;
    EXT_ENTRADA_DIR directorio[MAX_FICHEROS];
    EXT_DATOS memdatos[MAX_BLOQUES_DATOS];
    EXT_DATOS datosfich[MAX_BLOQUES_PARTICION];
    int entradadir;
    int grabardatos=0;
    FILE *fent;
    
    // Lectura del fichero completo de una sola vez
    fent = fopen("particion.bin","r+b");
	//Comprobacion de errores al leer el fichero
	if (fent == NULL) {
		printf("Error al abrir particion.bin\n");
		return 1;
	}
	
	//comprueba que se han leido TODOS los datos
	if (fread(datosfich, SIZE_BLOQUE, MAX_BLOQUES_PARTICION, fent) != MAX_BLOQUES_PARTICION) {
		printf("Error al leer los bloques de la particion\n");
		fclose(fent);
		return 1;
	}  
	
	
    memcpy(&ext_superblock,(EXT_SIMPLE_SUPERBLOCK *)&datosfich[0], SIZE_BLOQUE);
    memcpy(&directorio,(EXT_ENTRADA_DIR *)&datosfich[3], SIZE_BLOQUE);
    memcpy(&ext_bytemaps,(EXT_BLQ_INODOS *)&datosfich[1], SIZE_BLOQUE);
    memcpy(&ext_blq_inodos,(EXT_BLQ_INODOS *)&datosfich[2], SIZE_BLOQUE);
    memcpy(&memdatos,(EXT_DATOS *)&datosfich[4],MAX_BLOQUES_DATOS*SIZE_BLOQUE);

    // Bucle de tratamiento de comandos
    for (;;){
		do {
		printf (">> ");
		fflush(stdin);
		fgets(comando, LONGITUD_COMANDO, stdin);
		} while (ComprobarComando(comando,&orden,&argumento1,&argumento2) !=0);

		if (strcmp(orden,"dir")==0) {
            Directorio(&directorio,&ext_blq_inodos);
            continue;
        }
		else if (strcmp(orden,"info")==0) {
			LeeSuperBloque(&ext_superblock);
			continue;
		}
		else if (strcmp(orden,"bytemaps")==0) {
			Printbytemaps(&ext_bytemaps);
			continue;
		}
		else if (strcmp(orden,"rename")==0) {
			Renombrar(&directorio,&ext_blq_inodos,argumento1,argumento2);
			continue;
		}
		else if (strcmp(orden,"imprimir")==0){
			Imprimir(&directorio,&ext_blq_inodos,&memdatos,argumento1);
			continue;
		}
		else if (strcmp(orden,"remove")==0){
			Borrar(&directorio, &ext_blq_inodos, &ext_bytemaps, &ext_superblock, argumento1, fent);
			continue;
		}
		else if (strcmp(orden,"copy")==0){
			Copiar(&directorio, &ext_blq_inodos, &ext_bytemaps, &ext_superblock, &memdatos, argumento1, argumento2, fent);
			grabardatos=1;
			continue;
		}
	 
        // Escritura de metadatos en comandos rename, remove, copy     
        Grabarinodosydirectorio(&directorio,&ext_blq_inodos,fent);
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

void Printbytemaps(EXT_BYTE_MAPS *ext_bytemaps){
	
}

int ComprobarComando(char *strcomando, char **orden, char **argumento1, char **argumento2){
	//Comprueba que se ha escrito todo bien (num argumentos, existe comando) y devuelve 0 si funciona. 
	//direcciones de memoria para que se modifique tambien desde el main-
	*orden = strtok(strcomando," \t\n");
	if (*orden == NULL)
    return 1;

	*argumento1 = strtok(NULL," \t\n");
	*argumento2 = strtok(NULL," \t\n");
	char* extra = strtok(NULL," \t\n");
	
	//ERROR DE COMANDO
	if((strcmp(*orden,"dir")!=0) && (strcmp(*orden,"info")!=0) && (strcmp(*orden,"bytemaps")!=0) && (strcmp(*orden,"salir")!=0) && (strcmp(*orden,"imprimir")!=0) && (strcmp(*orden,"remove")!=0) && (strcmp(*orden,"rename")!=0) && (strcmp(*orden,"copy")!=0)){
		printf("ERROR: Comando desconocido [bytemaps,copy,dir,info,imprimir,rename,remove,salir]\n");
		return 1;
	}
	
	//ERRORES DE NUM ARGUMENTOS
	if(((strcmp(*orden,"dir")==0) || (strcmp(*orden,"info")==0) || (strcmp(*orden,"bytemaps")==0) || (strcmp(*orden,"salir")==0)) && (*argumento1!=NULL)){
		printf("ERROR: Demasiados argumentos\n");
		return 1;
	}
	else if(((strcmp(*orden,"imprimir")==0) || (strcmp(*orden,"remove")==0)) && ((*argumento2!=NULL)||(*argumento1==NULL))){
		printf("ERROR: Numero incorrecto de argumentos\n");
		return 1;
	}
	else if(((strcmp(*orden,"rename")==0) || (strcmp(*orden,"copy")==0)) && (extra!=NULL || *argumento1==NULL || *argumento2 ==NULL)){
		printf("ERROR: Numero incorrecto de argumentos\n");
		return 1;
	}

	return 0;
}

void LeeSuperBloque(EXT_SIMPLE_SUPERBLOCK *psup){
	
}

int BuscaFich(EXT_ENTRADA_DIR *directorio, EXT_BLQ_INODOS *inodos, char *nombre){
	
}

void Directorio(EXT_ENTRADA_DIR *directorio, EXT_BLQ_INODOS *inodos){
	
}

int Renombrar(EXT_ENTRADA_DIR *directorio, EXT_BLQ_INODOS *inodos, char *nombreantiguo, char *nombrenuevo){
	
}

int Imprimir(EXT_ENTRADA_DIR *directorio, EXT_BLQ_INODOS *inodos, EXT_DATOS *memdatos, char *nombre){
	
}

int Borrar(EXT_ENTRADA_DIR *directorio, EXT_BLQ_INODOS *inodos, EXT_BYTE_MAPS *ext_bytemaps, EXT_SIMPLE_SUPERBLOCK *ext_superblock, char *nombre,  FILE *fich){
	
}

int Copiar(EXT_ENTRADA_DIR *directorio, EXT_BLQ_INODOS *inodos, EXT_BYTE_MAPS *ext_bytemaps, EXT_SIMPLE_SUPERBLOCK *ext_superblock, EXT_DATOS *memdatos, char *nombreorigen, char *nombredestino,  FILE *fich){
	
}

void Grabarinodosydirectorio(EXT_ENTRADA_DIR *directorio, EXT_BLQ_INODOS *inodos, FILE *fich){
	
}

void GrabarByteMaps(EXT_BYTE_MAPS *ext_bytemaps, FILE *fich){
	
}

void GrabarSuperBloque(EXT_SIMPLE_SUPERBLOCK *ext_superblock, FILE *fich){
	
}

void GrabarDatos(EXT_DATOS *memdatos, FILE *fich){
	
}