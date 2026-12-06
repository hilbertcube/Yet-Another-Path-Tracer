/**
 * @file third_party_impl.cpp
 * @brief Compiles the single-header libraries stb_image, stb_image_write and tinyobjloader. Exactly
 *        one source file defines their IMPLEMENTATION macros; every other file only sees the
 *        declarations.
 */

#define STB_IMAGE_IMPLEMENTATION
#define STBI_FAILURE_USERMSG
#include "stb/stb_image.h"

#define STB_IMAGE_WRITE_IMPLEMENTATION
#include "stb/stb_image_write.h"

#define TINYOBJLOADER_IMPLEMENTATION
#include "tinyobjloader/tiny_obj_loader.h"
