/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   ezgalloc.c                                         :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: rceschel <rceschel@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2025/10/15 12:25:10 by rceschel          #+#    #+#             */
/*   Updated: 2025/10/15 12:25:22 by rceschel         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "ezalloc_internal.h"
#include "ezgalloc.h"

void	*ezg_alloc(char *name, size_t size)
{
	return (ezg_alloc_handler(size, NEW, NO_DATA, name));
}

void	*ezg_calloc(char *name, size_t size, size_t count)
{
	void	*new_ptr;

	if (count != 0 && size > SIZE_MAX / count)
	{
		errno = EOVERFLOW;
		return (NULL);
	}
	new_ptr = ezg_alloc_handler(size * count, NEW, NO_DATA, name);
	if (new_ptr)
	{
		internal_bzero(new_ptr, size * count);
	}
	return (new_ptr);
}

void	*ezg_add(char *name, void *data)
{
	return (ezg_alloc_handler(NO_BYTES, ADD, data, name));
}

void	ezg_release(char *name, void *data)
{
	ezg_alloc_handler(NO_BYTES, RELEASE, data, name);
}

void	ezg_cleanup(void)
{
	free_error();
	ezg_alloc_handler(NO_BYTES, CLEANUP, NO_DATA, NO_GROUP);
}
