#include "main.h"

/**
 * find_sqrt - Tries numbers until the square root is found
 * @n: The number
 * @i: The current guess
 *
 * Return: The square root, or -1 if there is none
 */
int find_sqrt(int n, int i)
{
	if (i > n / i)
		return (-1);

	if (i * i == n)
		return (i);

	return (find_sqrt(n, i + 1));
}

/**
 * _sqrt_recursion - Returns the natural square root of a number
 * @n: The number
 *
 * Return: The square root, or -1 if there is none
 */
int _sqrt_recursion(int n)
{
	if (n < 0)
		return (-1);

	if (n == 0)
		return (0);

	return (find_sqrt(n, 1));
}
