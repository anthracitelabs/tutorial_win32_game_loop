#if !defined(OPENGL_TEST_H)
#define OPENGL_TEST_H

#include "game_math.h"

#include <stddef.h>

#define VERTEX_COUNT_IN_RECTANGLE	6
#define MAX_WORLD_RECTANGLE_COUNT	1000
#define MAX_UI_RECTANGLE_COUNT	1



m4x4 myMVP;
// try giving MVP matrix to our shader program
// Get a handle for our "MVP" uniform
// Only during the initialisation
GLuint MatrixID;

float ortho[16];


typedef struct {
    GLuint shader_program;
    GLuint vao;
    GLuint vbo;
	GLuint textureID;
} GLRenderer;

typedef struct {
    float x, y;
	float u, v;
    float r, g, b, a;
} Vertex;


/*size_t WorldGraphicsArenaSize()
{
	return (MAX_WORLD_RECTANGLE_COUNT * VERTEX_COUNT_IN_RECTANGLE * sizeof(Vertex));
}

size_t UIGraphicsArenaSize()
{
	return (MAX_UI_RECTANGLE_COUNT * VERTEX_COUNT_IN_RECTANGLE * sizeof(Vertex));
}*/

Vertex* WorldVertices;
Vertex* UIVertices;

size_t world_vertex_count;
size_t ui_vertex_count;

static const char* vs_src =
    "#version 330 core\n"
    "layout (location = 0) in vec2 aPos;\n"
	"layout (location = 1) in vec2 aTexCoord;\n"
    "layout (location = 2) in vec4 aColor;\n"
	"uniform mat4 MVP;\n"
	"out vec2 TexCoord;\n"
    "out vec4 vColor;\n"
    "void main() {\n"
    "    vColor = aColor;\n"
	"	 TexCoord = aTexCoord;\n"
    "    gl_Position = MVP * vec4(aPos, 0.0, 1.0);\n"
    "}\n";

static const char* fs_src =
    "#version 330 core\n"
    "in vec4 vColor;\n"
	"in vec2 TexCoord;\n"
    "out vec4 FragColor;\n"
	"uniform sampler2D uSpriteSheet;\n"
    "void main() {\n"
	"	vec4 texColor = texture(uSpriteSheet, TexCoord) * vColor;\n"
    "	if (texColor.a < 0.01) discard; // Optional alpha cutout\n"
    "	FragColor = texColor;\n"
    "}\n";

GLRenderer r;

#endif
