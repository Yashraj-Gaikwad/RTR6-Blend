#include <stdio.h>
int main(void)
{
//variable declaraions

//IN-LINE INITIALIZATION
int iArray_yag[5][3][2] = { { { 9, 18 }, { 27, 36 },  { 45, 54 } },
	{ { 8, 16 },  { 24, 32 },  { 40, 48 } },
	{ { 7, 14 },  { 21, 28 },  { 35, 42 } },
	{ { 6, 12 },  { 18, 24 },  { 30, 36 } },
	{ { 5, 10 },  { 15, 20 },  { 25, 30 } } };
int int_size_yag;
int iArray_size_yag;
int iArray_num_elements_yag, iArray_width_yag, iArray_height_yag, iArray_depth_yag; 

//code
printf("\n\n");

int_size_yag = sizeof(int); 

iArray_size_yag = sizeof(iArray_yag);
printf("Size Of Three Dimensional ( 3D) Integer Array Is %d\n\n", iArray_size_yag);

iArray_width_yag = iArray_size_yag / sizeof(iArray_yag[0]);
printf("Number of Rows (Width) In Three Dimensional ( 3D) Integer Array Is= %d\n\n", iArray_width_yag);

iArray_height_yag = sizeof(iArray_yag[0]) / sizeof(iArray_yag[0][0]);
printf("Number of Columns (Height) In Three Dimensional ( 3D) Integer Array Is= %d\n\n", iArray_height_yag);

iArray_depth_yag = sizeof(iArray_yag[0][0]) / int_size_yag;
printf("Depth In Three Dimensional ( 3D) Integer Array Is %d\n\n", iArray_depth_yag);

iArray_num_elements_yag = iArray_width_yag * iArray_height_yag * iArray_depth_yag;
printf("Number of Elements In Three Dimensional ( 3D) Integer Array Is  %d\n\n", iArray_num_elements_yag);

printf("\n\n");
printf("Elements In Integer 3D Array	\n\n"); 

//***PIECE-MEAL DISPLAY***
//******ROW 1 ******
printf("****** ROW 1 ******\n");
printf("****** COLUMN 1 ******\n");
printf("iArray_yag[0][0][0] %d\n", iArray_yag[0][0][0]);
printf("iArray_yag[0][0][1] = %d\n", iArray_yag[0][0][1]);
printf("\n");

printf("****** COLUMN 2 ******\n");
printf("iArray_yag[0][1][0] = %d\n", iArray_yag[0][1][0]);
printf("iArray_yag[0][1][1] = %d\n", iArray_yag[0][1][1]);
printf("\n");

printf("****** COLUMN 3 ******\n");
printf("iArray_yag[0][2][0] = %d\n", iArray_yag[0][2][0]);
printf("iArray_yag[0][2][1] = %d\n", iArray_yag[0][2][1]);
printf("\n\n");

//****** ROW 2 ******
printf("****** ROW 2 ******\n");
printf("****** COLUMN 1 ******\n");
printf("iArray_yag[1][0][0] = %d\n", iArray_yag[1][0][0]);
printf("iArray_yag[1][0][1] = %d\n", iArray_yag[1][0][1]);
printf("\n");

printf("****** COLUMN 2 ******\n");
printf("iArray_yag[1][1][0] = %d\n", iArray_yag[1][1][0]);
printf("iArray_yag[1][1][1] = %d\n", iArray_yag[1][1][1]);
printf("\n");

printf("****** COLUMN 3 ******\n");
printf("iArray_yag[1][2][0] = %d\n", iArray_yag[1][2][0]);
printf("iArray_yag[1][2][1] = %d\n", iArray_yag[1][2][1]);
printf("\n\n");

//****** ROW 3 ******
printf("****** ROW 3 ******\n");
printf("****** COLUMN 1 ******\n");
printf("iArray_yag[2][0][0] = %d\n", iArray_yag[2][0][0]);
printf("iArray_yag[2][0][1] = %d\n", iArray_yag[2][0][1]);
printf("\n");

printf("****** COLUMN 2 ******\n");
printf("iArray_yag[2][1][0] = %d\n", iArray_yag[2][1][0]);
printf("iArray_yag[2][1][1] = %d\n", iArray_yag[2][1][1]);
printf("\n");

printf("****** COLUMN 3 ******\n");
printf("iArray_yag[2][2][0] = %d\n", iArray_yag[2][2][0]);
printf("iArray_yag[2][2][1] = %d\n", iArray_yag[2][2][1]);
printf("\n\n");

//****** ROW 4 ******
printf("****** ROW 4 ******\n");
printf("****** COLUMN 1 ******\n");
printf("iArray_yag[3][0][0] = %d\n", iArray_yag[3][0][0]);
printf("iArray_yag[3][0][1] = %d\n", iArray_yag[3][0][1]);
printf("\n");

printf("****** COLUMN 2 ******\n");
printf("iArray_yag[3][1][0] = %d\n", iArray_yag[3][1][0]);
printf("iArray_yag[3][1][1] = %d\n", iArray_yag[3][1][1]);
printf("\n");

printf("****** COLUMN 3 ******\n");
printf("iArray_yag[3][2][0] = %d\n", iArray_yag[3][2][0]);
printf("iArray_yag[3][2][1] = %d\n", iArray_yag[3][2][1]);
printf("\n\n");

//****** ROW 5 ******
printf("****** ROW 5 ******\n");
printf("****** COLUMN 1 ******\n");
printf("iArray_yag[4][0][0] = %d\n", iArray_yag[4][0][0]);
printf("iArray_yag[4][0][1] = %d\n", iArray_yag[4][0][1]);
printf("\n");

printf("****** COLUMN 2 ******\n");
printf("iArray_yag[4][1][0] = %d\n", iArray_yag[4][1][0]);
printf("iArray_yag[4][1][1] = %d\n", iArray_yag[4][1][1]);
printf("\n");

printf("****** COLUMN 3 ******\n");
printf("iArray_yag[4][2][0] = %d\n", iArray_yag[4][2][0]);
printf("iArray_yag[4][2][1] = %d\n", iArray_yag[4][2][1]);
printf("\n\n");

return(0);
}
