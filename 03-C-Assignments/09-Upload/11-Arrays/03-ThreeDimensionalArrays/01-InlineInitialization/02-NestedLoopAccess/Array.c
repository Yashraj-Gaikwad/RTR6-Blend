#include <stdio.h>
int main(void)
{
//variable declaraions

//IN-LINE INITIALIZATION
int iArray_yag[5][3][2] = { { { 9, 18 },  { 27, 36 },  { 45, 54 } },
	{ { 8, 16 },  { 24, 32 },  { 40, 48 } },
	{ { 7, 14 },  { 21, 28 },  { 35, 42 } },
	{ { 6, 12 },  { 18, 24 },  { 30, 36 } },
	{ { 5, 10 },  { 15, 20 },  { 25, 30 } } };
int int_size_yag;
int iArray_size_yag;
int iArray_num_elements_yag, iArray_width_yag, iArray_height_yag, iArray_depth_yag;
int i_yag, j_yag, k_yag;

//code
printf("\n\n");

int_size_yag = sizeof(int); 

iArray_size_yag = sizeof(iArray_yag);
printf("Size Of Three Dimensional ( 3D) Integer Array Is %d\n\n", iArray_size_yag);

iArray_width_yag = iArray_size_yag / sizeof(iArray_yag[0]);
printf("Number of Rows (Width) In Three Dimensional ( 3D) Integer Array Is %d\n\n", iArray_width_yag);

iArray_height_yag = sizeof(iArray_yag[0]) / sizeof(iArray_yag[0][0]);
printf("Number of Columns (Height) In Three Dimensional ( 3D) Integer Array Is= %d\n\n", iArray_height_yag);

iArray_depth_yag = sizeof(iArray_yag[0][0]) / int_size_yag;
printf("Depth In Three Dimensional ( 3D) Integer Array Is %d\n\n", iArray_depth_yag);

iArray_num_elements_yag = iArray_width_yag * iArray_height_yag * iArray_depth_yag;
printf("Number of Elements In Three Dimensional ( 3D) Integer Array Is  %d\n\n", iArray_num_elements_yag);

printf("\n\n");
printf("Elements In Integer 3D Array	\n\n"); 

for (i_yag = 0; i_yag < iArray_width_yag; i_yag++)
{
	printf("****** ROW %d ******\n", (i_yag + 1));
	for (j_yag = 0; j_yag < iArray_height_yag; j_yag++)
	{
		printf("****** COLUMN %d ******\n", (j_yag + 1));
		for (k_yag = 0; k_yag < iArray_depth_yag; k_yag++)
		{
			printf("iArray[%d][%d][%d] = %d\n", i_yag, j_yag, k_yag, iArray_yag[i_yag][j_yag][k_yag]);
		}
		printf("\n");
	}
	printf("\n\n");
}

return(0);
}
