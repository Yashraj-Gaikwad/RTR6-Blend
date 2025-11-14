#include <inttypes.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int main(void)
{
    char date_str[] = "13/11/2025";  
    char vertex_entry[] = "v 1.1 2.2 3.3";
    char face_entry[] = "f 11/12/13 14/15/16 17/18/19";
    
    char* token = NULL;
    char* date_separater = "/";
    char* vertex_entry_separater = " ";
    char* face_entry_separater_1 = " ";
    char* face_entry_separater_2 = "/";

    int day, month, year;
    float x, y, z;
    
    printf("---------------- TOKENIZING DATE STRING ----------------\n");
    // strtok 1st param - non null - tokenize new string
    token = strtok(date_str, date_separater);
    printf("token = %s\n", token);
    
    day = atoi(token); 
    printf("day = %d\n", day);
    
    // strtok 1st param - null - tokenize same string
    token = strtok(NULL, date_separater);
    printf("token = %s\n", token);
    month = atoi(token);
    printf("month = %d\n", month);
    
    token = strtok(NULL, date_separater);
    printf("token = %s\n", token);
    year = atoi(token);
    printf("year = %d\n", year);
    
    printf("---------------- TOKENIZING VERTEX STRING ----------------\n");
    // tokenize vertex string
    token = strtok(vertex_entry, vertex_entry_separater); // label
    
    printf("vertex label = %s\n", token);

    // next tokens -> x, y, z
    token = strtok(NULL, vertex_entry_separater);
    printf("token = %s\n", token);
    x = atof(token);
    printf("x = %f\n", x);
    
    token = strtok(NULL, vertex_entry_separater);
    printf("token = %s\n", token);
    y = atof(token);
    printf("y = %f\n", y);

    token = strtok(NULL, vertex_entry_separater);
    printf("token = %s\n", token);
    z = atof(token);
    printf("z = %f\n", z);

    printf("---------------- TOKENIZING FACE STRING ----------------\n");
    char* top_level_token_1 = NULL;
    char* top_level_token_2 = NULL;
    char* top_level_token_3 = NULL;
    int n;

    // tokenize vertex string
    token = strtok(face_entry, face_entry_separater_1); // label
    
    printf("face label = %s\n", token);

    top_level_token_1 = strtok(NULL, face_entry_separater_1);
    top_level_token_2 = strtok(NULL, face_entry_separater_1);
    top_level_token_3 = strtok(NULL, face_entry_separater_1);
    
    token = strtok(top_level_token_1, face_entry_separater_2);
    printf("token = %s\n", token);
    n = atoi(token);
    printf("n = %d\n", n);

    token = strtok(NULL, face_entry_separater_2);
    printf("token = %s\n", token);
    n = atoi(token);
    printf("n = %d\n", n);

    token = strtok(NULL, face_entry_separater_2);
    printf("token = %s\n", token);
    n = atoi(token);
    printf("n = %d\n", n);

    token = strtok(top_level_token_2, face_entry_separater_2);
    printf("token = %s\n", token);
    n = atoi(token);
    printf("n = %d\n", n);

    token = strtok(NULL, face_entry_separater_2);
    printf("token = %s\n", token);
    n = atoi(token);
    printf("n = %d\n", n);

    token = strtok(NULL, face_entry_separater_2);
    printf("token = %s\n", token);
    n = atoi(token);
    printf("n = %d\n", n);

    token = strtok(top_level_token_3, face_entry_separater_2);
    printf("token = %s\n", token);
    n = atoi(token);
    printf("n = %d\n", n);

    token = strtok(NULL, face_entry_separater_2);
    printf("token = %s\n", token);
    n = atoi(token);
    printf("n = %d\n", n);

    token = strtok(NULL, face_entry_separater_2);
    printf("token = %s\n", token);
    n = atoi(token);
    printf("n = %d\n", n);

    return (EXIT_SUCCESS);
}