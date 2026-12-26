#include "stk_graphics.h"

#include <GL/gl.h>
#include <GL/glext.h>

/* Windows only links OpenGL 1.1 directly. Newer functions are looked up in the driver at startup,
   using the lookup function given to stk_graphics_start. */
static PFNGLACTIVETEXTUREPROC glActiveTexture;
static PFNGLCREATESHADERPROC glCreateShader;
static PFNGLSHADERSOURCEPROC glShaderSource;
static PFNGLCOMPILESHADERPROC glCompileShader;
static PFNGLGETSHADERIVPROC glGetShaderiv;
static PFNGLGETSHADERINFOLOGPROC glGetShaderInfoLog;
static PFNGLDELETESHADERPROC glDeleteShader;
static PFNGLCREATEPROGRAMPROC glCreateProgram;
static PFNGLATTACHSHADERPROC glAttachShader;
static PFNGLLINKPROGRAMPROC glLinkProgram;
static PFNGLGETPROGRAMIVPROC glGetProgramiv;
static PFNGLGETPROGRAMINFOLOGPROC glGetProgramInfoLog;
static PFNGLUSEPROGRAMPROC glUseProgram;
static PFNGLDELETEPROGRAMPROC glDeleteProgram;
static PFNGLGETUNIFORMLOCATIONPROC glGetUniformLocation;
static PFNGLUNIFORM1FVPROC glUniform1fv;
static PFNGLUNIFORM2FVPROC glUniform2fv;
static PFNGLUNIFORM3FVPROC glUniform3fv;
static PFNGLUNIFORM4FVPROC glUniform4fv;
static PFNGLUNIFORMMATRIX4FVPROC glUniformMatrix4fv;
static PFNGLGENVERTEXARRAYSPROC glGenVertexArrays;
static PFNGLBINDVERTEXARRAYPROC glBindVertexArray;
static PFNGLDELETEVERTEXARRAYSPROC glDeleteVertexArrays;
static PFNGLGENBUFFERSPROC glGenBuffers;
static PFNGLBINDBUFFERPROC glBindBuffer;
static PFNGLBUFFERDATAPROC glBufferData;
static PFNGLDELETEBUFFERSPROC glDeleteBuffers;
static PFNGLVERTEXATTRIBPOINTERPROC glVertexAttribPointer;
static PFNGLENABLEVERTEXATTRIBARRAYPROC glEnableVertexAttribArray;
static PFNGLGENERATEMIPMAPPROC glGenerateMipmap;

#define LOAD_FUNCTION(type, name)                                     \
    name = (type)find_function(#name);                                \
    if (name == NULL) {                                               \
        stk_error_set(error, "OpenGL function missing: %s", #name);   \
        return false;                                                 \
    }

bool stk_graphics_start(StkOpenGLLookup find_function, StkError *error)
{
    LOAD_FUNCTION(PFNGLACTIVETEXTUREPROC, glActiveTexture)
    LOAD_FUNCTION(PFNGLCREATESHADERPROC, glCreateShader)
    LOAD_FUNCTION(PFNGLSHADERSOURCEPROC, glShaderSource)
    LOAD_FUNCTION(PFNGLCOMPILESHADERPROC, glCompileShader)
    LOAD_FUNCTION(PFNGLGETSHADERIVPROC, glGetShaderiv)
    LOAD_FUNCTION(PFNGLGETSHADERINFOLOGPROC, glGetShaderInfoLog)
    LOAD_FUNCTION(PFNGLDELETESHADERPROC, glDeleteShader)
    LOAD_FUNCTION(PFNGLCREATEPROGRAMPROC, glCreateProgram)
    LOAD_FUNCTION(PFNGLATTACHSHADERPROC, glAttachShader)
    LOAD_FUNCTION(PFNGLLINKPROGRAMPROC, glLinkProgram)
    LOAD_FUNCTION(PFNGLGETPROGRAMIVPROC, glGetProgramiv)
    LOAD_FUNCTION(PFNGLGETPROGRAMINFOLOGPROC, glGetProgramInfoLog)
    LOAD_FUNCTION(PFNGLUSEPROGRAMPROC, glUseProgram)
    LOAD_FUNCTION(PFNGLDELETEPROGRAMPROC, glDeleteProgram)
    LOAD_FUNCTION(PFNGLGETUNIFORMLOCATIONPROC, glGetUniformLocation)
    LOAD_FUNCTION(PFNGLUNIFORM1FVPROC, glUniform1fv)
    LOAD_FUNCTION(PFNGLUNIFORM2FVPROC, glUniform2fv)
    LOAD_FUNCTION(PFNGLUNIFORM3FVPROC, glUniform3fv)
    LOAD_FUNCTION(PFNGLUNIFORM4FVPROC, glUniform4fv)
    LOAD_FUNCTION(PFNGLUNIFORMMATRIX4FVPROC, glUniformMatrix4fv)
    LOAD_FUNCTION(PFNGLGENVERTEXARRAYSPROC, glGenVertexArrays)
    LOAD_FUNCTION(PFNGLBINDVERTEXARRAYPROC, glBindVertexArray)
    LOAD_FUNCTION(PFNGLDELETEVERTEXARRAYSPROC, glDeleteVertexArrays)
    LOAD_FUNCTION(PFNGLGENBUFFERSPROC, glGenBuffers)
    LOAD_FUNCTION(PFNGLBINDBUFFERPROC, glBindBuffer)
    LOAD_FUNCTION(PFNGLBUFFERDATAPROC, glBufferData)
    LOAD_FUNCTION(PFNGLDELETEBUFFERSPROC, glDeleteBuffers)
    LOAD_FUNCTION(PFNGLVERTEXATTRIBPOINTERPROC, glVertexAttribPointer)
    LOAD_FUNCTION(PFNGLENABLEVERTEXATTRIBARRAYPROC, glEnableVertexAttribArray)
    LOAD_FUNCTION(PFNGLGENERATEMIPMAPPROC, glGenerateMipmap)
    return true;
}

/* Clears are affected by these settings too, not only draws. */
static void allow_writing_everywhere(void)
{
    glDisable(GL_SCISSOR_TEST);
    glDepthMask(GL_TRUE);
    glColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE);
}

void stk_graphics_begin_frame(int width, int height, float red, float green, float blue)
{
    glViewport(0, 0, width, height);
    allow_writing_everywhere();
    glClearColor(red, green, blue, 1.0f);
    glClearDepth(1.0);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
}

StkMesh stk_mesh_create(StkMeshShape shape, const void *vertices, int vertex_count, const StkVertexLayout *layout)
{
    StkMesh mesh = {
        .shape_type = shape == STK_MESH_LINES ? GL_LINES : GL_TRIANGLES,
        .vertex_count = vertex_count,
    };

    glGenVertexArrays(1, &mesh.vertex_array);
    glBindVertexArray(mesh.vertex_array);

    glGenBuffers(1, &mesh.vertex_buffer);
    glBindBuffer(GL_ARRAY_BUFFER, mesh.vertex_buffer);
    glBufferData(GL_ARRAY_BUFFER, (GLsizeiptr)((size_t)vertex_count * layout->vertex_size), vertices, GL_STATIC_DRAW);

    for (int i = 0; i < layout->field_count; i++) {
        const StkVertexField *field = &layout->fields[i];
        glVertexAttribPointer((GLuint)field->location, field->number_count, GL_FLOAT, GL_FALSE,
                              (GLsizei)layout->vertex_size, (const void *)field->offset);
        glEnableVertexAttribArray((GLuint)field->location);
    }

    /* Let go of it, so later OpenGL calls cannot change this mesh by accident. */
    glBindVertexArray(0);
    return mesh;
}

void stk_mesh_delete(StkMesh *mesh)
{
    glDeleteBuffers(1, &mesh->vertex_buffer);
    glDeleteVertexArrays(1, &mesh->vertex_array);
    *mesh = (StkMesh){ 0 };
}

bool stk_texture_create(StkTexture *texture, const unsigned char *pixels, int width, int height, StkError *error)
{
    *texture = (StkTexture){ 0 };

    GLint largest = 0;
    glGetIntegerv(GL_MAX_TEXTURE_SIZE, &largest);
    if (width > largest || height > largest) {
        stk_error_set(error, "An image of %d x %d is too large for this graphics card (limit %d)", width, height,
                      largest);
        return false;
    }

    glActiveTexture(GL_TEXTURE0);
    glGenTextures(1, &texture->id);
    glBindTexture(GL_TEXTURE_2D, texture->id);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, width, height, 0, GL_RGBA, GL_UNSIGNED_BYTE, NULL);

    /* The pixels start at the top, but OpenGL counts rows from the bottom. */
    for (int row = 0; row < height; row++) {
        glTexSubImage2D(GL_TEXTURE_2D, 0, 0, height - 1 - row, width, 1,
                        GL_RGBA, GL_UNSIGNED_BYTE, pixels + (size_t)row * (size_t)width * 4);
    }

    /* Smaller copies of the image are used at a distance, which stops it shimmering. */
    glGenerateMipmap(GL_TEXTURE_2D);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    return true;
}

void stk_texture_delete(StkTexture *texture)
{
    glDeleteTextures(1, &texture->id);
    *texture = (StkTexture){ 0 };
}

/* Returns 0 if the shader does not compile. */
static GLuint compile_shader(GLenum type, const char *label, const char *source, StkError *error)
{
    GLuint shader = glCreateShader(type);
    GLint compiled = GL_FALSE;

    glShaderSource(shader, 1, &source, NULL);
    glCompileShader(shader);
    glGetShaderiv(shader, GL_COMPILE_STATUS, &compiled);
    if (!compiled) {
        char message[1024] = "";
        glGetShaderInfoLog(shader, sizeof message, NULL, message);
        stk_error_set(error, "The %s shader did not compile:\n%s", label, message);
        glDeleteShader(shader);
        return 0;
    }
    return shader;
}

/* Returns 0 if either shader does not compile or they do not fit together. */
static GLuint create_program(const char *vertex_source, const char *fragment_source, StkError *error)
{
    GLuint vertex_shader = compile_shader(GL_VERTEX_SHADER, "vertex", vertex_source, error);
    GLuint fragment_shader = 0;
    GLuint program = 0;

    if (vertex_shader != 0) { /* Otherwise the first problem is the one worth reporting. */
        fragment_shader = compile_shader(GL_FRAGMENT_SHADER, "fragment", fragment_source, error);
    }
    if (vertex_shader != 0 && fragment_shader != 0) {
        GLint linked = GL_FALSE;

        program = glCreateProgram();
        glAttachShader(program, vertex_shader);
        glAttachShader(program, fragment_shader);
        glLinkProgram(program);
        glGetProgramiv(program, GL_LINK_STATUS, &linked);
        if (!linked) {
            char message[1024] = "";
            glGetProgramInfoLog(program, sizeof message, NULL, message);
            stk_error_set(error, "The shaders did not link:\n%s", message);
            glDeleteProgram(program);
            program = 0;
        }
    }

    /* The finished program keeps what it needs. Deleting id 0 does nothing. */
    glDeleteShader(vertex_shader);
    glDeleteShader(fragment_shader);
    return program;
}

bool stk_shader_create(StkShader *shader, const char *vertex_source, const char *fragment_source, StkError *error)
{
    shader->id = create_program(vertex_source, fragment_source, error);
    return shader->id != 0;
}

void stk_shader_delete(StkShader *shader)
{
    glDeleteProgram(shader->id);
    *shader = (StkShader){ 0 };
}

int stk_shader_find_value(const StkShader *shader, const char *name)
{
    return glGetUniformLocation(shader->id, name);
}

bool stk_shader_set_numbers(const StkShader *shader, int location, const float *numbers, int number_count)
{
    glUseProgram(shader->id);
    switch (number_count) {
    case 1: glUniform1fv(location, 1, numbers); break;
    case 2: glUniform2fv(location, 1, numbers); break;
    case 3: glUniform3fv(location, 1, numbers); break;
    case 4: glUniform4fv(location, 1, numbers); break;
    default: return false;
    }
    return true;
}

void stk_shader_set_matrix(const StkShader *shader, int location, const float matrix[16])
{
    glUseProgram(shader->id);
    glUniformMatrix4fv(location, 1, GL_FALSE, matrix);
}

void stk_graphics_draw(const StkShader *shader, const StkMesh *mesh, const StkTexture *texture)
{
    allow_writing_everywhere();
    glDisable(GL_BLEND);
    glDisable(GL_CULL_FACE);
    glDisable(GL_STENCIL_TEST);
    glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);

    /* Nearer surfaces hide farther ones, whatever order they are drawn in. */
    glEnable(GL_DEPTH_TEST);
    glDepthFunc(GL_LESS);

    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, texture != NULL ? texture->id : 0);

    glUseProgram(shader->id);
    glBindVertexArray(mesh->vertex_array);
    glDrawArrays(mesh->shape_type, 0, mesh->vertex_count);
    glBindVertexArray(0);
}
