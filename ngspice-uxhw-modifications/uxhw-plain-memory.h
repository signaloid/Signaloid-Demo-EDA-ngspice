/*
 *	SIGNALOID UXHW MODIFICATION
 *	What:	Route memset, memcpy, memmove, bzero and calloc in every source file
 *		of the build to the plain loops below.
 *	Why:	On the UxHw cores measured, a C library memory routine costs far more
 *		per byte than on C0Pro-Bypass, and more again while a distribution
 *		is live, while a loop over plain-typed memory runs at about the
 *		Bypass speed when ENABLE_UNCERTAIN_TYPE_MODIFIER = ON. ngspice's
 *		buffers hold no distributions in the sweep build, so the loops lose
 *		nothing.
 *	How:	src/config.mk passes `-include` of this header, together with
 *		-fno-builtin-memset -fno-builtin-memcpy -fno-builtin-memmove
 *		-fno-builtin-bzero, when UXHW_PLAIN_MEMORY_LOOPS = ON. For an
 *		x86-64 Linux target those flags stop clang's loop-idiom recognition
 *		from turning these loops, and ngspice's own copy and clear loops,
 *		into llvm.memset and llvm.memcpy (checked on the IR of a test file).
 *		Aggregate copies and zero-initialised structs still become
 *		llvm.memcpy and llvm.memset. The header includes <string.h>,
 *		<strings.h> and <stdlib.h> first, so the macros never rewrite a
 *		library prototype. C++ sources are left alone. Never use it in a
 *		build where the copied memory can hold `uncertain` values: the
 *		loops copy bytes, not distributions.
 */
#ifndef UXHW_PLAIN_MEMORY_H
#define UXHW_PLAIN_MEMORY_H

#ifndef __cplusplus

#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>

typedef uint64_t __attribute__((__may_alias__)) UxhwPlainWord;

static inline int
uxhwPlainIsWordAligned(const void *  pointer)
{
	return ((uintptr_t) pointer & (sizeof(UxhwPlainWord) - 1)) == 0;
}

static inline void *
uxhwPlainMemset(void *  destination, int value, size_t count)
{
	unsigned char *         bytes   = destination;
	const unsigned char     byte    = (unsigned char) value;
	size_t                  i       = 0;

	while ((i < count) && !uxhwPlainIsWordAligned(bytes + i))
	{
		bytes[i++] = byte;
	}

	const UxhwPlainWord     word    = (UxhwPlainWord) byte * (UxhwPlainWord) 0x0101010101010101ULL;

	for (; i + sizeof(UxhwPlainWord) <= count; i += sizeof(UxhwPlainWord))
	{
		*(UxhwPlainWord *) (bytes + i) = word;
	}
	for (; i < count; i++)
	{
		bytes[i] = byte;
	}

	return destination;
}

static inline void *
uxhwPlainMemcpyForward(void *  destination, const void *  source, size_t count)
{
	unsigned char *         to      = destination;
	const unsigned char *   from    = source;
	size_t                  i       = 0;

	if (uxhwPlainIsWordAligned(to) && uxhwPlainIsWordAligned(from))
	{
		for (; i + sizeof(UxhwPlainWord) <= count; i += sizeof(UxhwPlainWord))
		{
			*(UxhwPlainWord *) (to + i) = *(const UxhwPlainWord *) (from + i);
		}
	}
	for (; i < count; i++)
	{
		to[i] = from[i];
	}

	return destination;
}

static inline void *
uxhwPlainMemmove(void *  destination, const void *  source, size_t count)
{
	unsigned char *         to      = destination;
	const unsigned char *   from    = source;

	if ((to <= from) || (to >= from + count))
	{
		return uxhwPlainMemcpyForward(destination, source, count);
	}
	for (size_t i = count; i > 0; i--)
	{
		to[i - 1] = from[i - 1];
	}

	return destination;
}

static inline void *
uxhwPlainCalloc(size_t count, size_t size)
{
	if ((size != 0) && (count > SIZE_MAX / size))
	{
		return NULL;
	}

	void *  block = malloc((count * size) ? (count * size) : 1);

	if (block != NULL)
	{
		uxhwPlainMemset(block, 0, count * size);
	}

	return block;
}

#undef memset
#undef memcpy
#undef memmove
#undef bzero
#undef calloc

#define memset(destination, value, count)       uxhwPlainMemset((destination), (value), (count))
#define memcpy(destination, source, count)      uxhwPlainMemcpyForward((destination), (source), (count))
#define memmove(destination, source, count)     uxhwPlainMemmove((destination), (source), (count))
#define bzero(destination, count)               ((void) uxhwPlainMemset((destination), 0, (count)))
#define calloc(count, size)                     uxhwPlainCalloc((count), (size))

#endif /* __cplusplus */
#endif /* UXHW_PLAIN_MEMORY_H */
