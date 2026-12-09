#if !defined(OPENGL_TEST_H)
#define OPENGL_TEST_H

#include "game_math.h"

#include <stddef.h>

#define MAX_WORLD_VERTEX_COUNT	1044
#define MAX_UI_VERTEX_COUNT	6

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
} GLRenderer;

typedef struct {
    float x, y;
    float r, g, b, a;
} Vertex;

Vertex* WorldVertices;
Vertex* UIVertices;

size_t world_vertex_count;
size_t ui_vertex_count;

static const char* vs_src =
    "#version 330 core\n"
    "layout (location = 0) in vec2 aPos;\n"
    "layout (location = 1) in vec4 aColor;\n"
	"uniform mat4 MVP;\n"
    "out vec4 vColor;\n"
    "void main() {\n"
    "    vColor = aColor;\n"
    "    gl_Position = MVP * vec4(aPos, 0.0, 1.0);\n"
    "}\n";

static const char* fs_src =
    "#version 330 core\n"
    "in vec4 vColor;\n"
    "out vec4 FragColor;\n"
    "void main() {\n"
    "    FragColor = vColor;\n"
    "}\n";

GLRenderer r;

#endif
