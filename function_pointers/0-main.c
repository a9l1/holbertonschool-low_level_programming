#include <stdio.h>
#include "function_pointers.h"

/**
 * print_name_as_is - Prints a name as is
 * @name: Name to print
 */
void print_name_as_is(char *name)
{
	printf("Hello, my name is %s\n", name);
}

/**
 * print_name_uppercase - Prints a name in uppercase
 * @name: Name to print
 */
void print_name_uppercase(char *name)
{
	unsigned int i = 0;

	printf("Hello, my uppercase name is ");

	while (name[i])
	{
		if (name[i] >= 'a' && name[i] <= 'z')
			putchar(name[i] + 'A' - 'a');
		else
			putchar(name[i]);
		i++;
	}
}

/**
 * main - Tests print_name
 *
 * Return: Always 0
 */
int main(void)
{
	print_name("Bob", print_name_as_is);
	print_name("Bob Dylan", print_name_uppercase);
	printf("\n");

	return (0);
}
