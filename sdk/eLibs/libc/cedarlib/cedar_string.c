
int cedar_memcmp(const void *s1, const void *s2, unsigned int count)
{
	int res = 0;
	const unsigned char *p1 = (const unsigned char *)s1;
	const unsigned char *p2 = (const unsigned char *)s2;

	for (; count > 0; p1++, p2++, count--)
		if ((res = *p1 - *p2) != 0)
			break;
	return res;
}
