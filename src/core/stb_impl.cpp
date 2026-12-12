// Jedyne miejsce z implementacją bibliotek stb (każda może być zaimplementowana tylko raz).
#ifdef _MSC_VER
#pragma warning(push)
#pragma warning(disable: 4996)
#pragma warning(disable: 6001)
#pragma warning(disable: 6262)
#pragma warning(disable: 26819)
#endif

#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"

#define STB_IMAGE_RESIZE_IMPLEMENTATION
#include "stb_image_resize2.h"

#ifdef _MSC_VER
#pragma warning(pop)
#endif
