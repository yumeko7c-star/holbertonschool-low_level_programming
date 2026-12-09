#include "hash_tables.h"

/**
 * _strdup - Duplicates a string in newly allocated memory
 * @str: The string to duplicate
 *
 * Return: Pointer to the duplicated string, or NULL on failure
 */
static char *_strdup(const char *str)
{
	char *dup;
	size_t len = 0, i;

	if (str == NULL)
		return (NULL);

	while (str[len] != '\0')
		len++;

	dup = malloc(sizeof(char) * (len + 1));
	if (dup == NULL)
		return (NULL);

	for (i = 0; i <= len; i++)
		dup[i] = str[i];

	return (dup);
}

/**
 * hash_table_set - Adds or updates an element in a hash table
 * @ht: The hash table to add or update the key/value to
 * @key: The key (cannot be an empty string)
 * @value: The value associated with the key (must be duplicated)
 *
 * Return: 1 if it succeeded, 0 otherwise
 */
int hash_table_set(hash_table_t *ht, const char *key, const char *value)
{
	unsigned long int index;
	hash_node_t *tmp, *new_node;
	char *val_copy, *key_copy;

	if (ht == NULL || ht->array == NULL || ht->size == 0 ||
	    key == NULL || *key == '\0' || value == NULL)
		return (0);

	index = key_index((const unsigned char *)key, ht->size);
	tmp = ht->array[index];
	while (tmp != NULL)
	{
		if (strcmp(tmp->key, key) == 0)
		{
			val_copy = _strdup(value);
			if (val_copy == NULL)
				return (0);
			free(tmp->value);
			tmp->value = val_copy;
			return (1);
		}
		tmp = tmp->next;
	}

	new_node = malloc(sizeof(hash_node_t));
	if (new_node == NULL)
		return (0);

	key_copy = _strdup(key);
	val_copy = _strdup(value);
	if (key_copy == NULL || val_copy == NULL)
	{
		free(key_copy);
		free(val_copy);
		free(new_node);
		return (0);
	}

	new_node->key = key_copy;
	new_node->value = val_copy;
	new_node->next = ht->array[index];
	ht->array[index] = new_node;

	return (1);
}
