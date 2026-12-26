#include "stk_model.h"

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAX_LINE_LENGTH 4096

/* A growing list of values read from the file. Faces refer to them by number. */
typedef struct ValueList {
    StkVec3 *items;
    int count;
    int capacity;
} ValueList;

/* Makes room for needed items by doubling, so adding one at a time stays fast.
   Returns the array, which may have moved, or NULL if memory ran out. The old array is then still valid. */
static void *make_room(void *array, int *capacity, int needed, size_t item_size)
{
    if (needed <= *capacity) {
        return array;
    }

    int new_capacity = *capacity == 0 ? 256 : *capacity * 2;
    void *new_array = realloc(array, (size_t)new_capacity * item_size);
    if (new_array != NULL) {
        *capacity = new_capacity;
    }
    return new_array;
}

/* The model being read, with how much room its arrays have. */
typedef struct Loader {
    StkModel *model;
    int vertex_capacity;
    int part_capacity;
    int material_capacity;
    int object_capacity;
    int material; /* Used by the faces that follow, or -1. */
    int object;   /* The same. */

    ValueList positions;
    ValueList texture_positions;
    ValueList normals;
} Loader;

/* Changes the length to 1. Returns false if there is no direction to keep. */
static bool make_unit_length(StkVec3 *vector)
{
    float length = stk_vec3_length(*vector);
    if (length == 0.0f) {
        return false;
    }
    *vector = stk_vec3_multiply(*vector, 1.0f / length);
    return true;
}

/* One corner of a face. Values the file leaves out are zero. */
typedef struct Corner {
    StkVec3 position;
    StkVec3 texture_position; /* (0, 0) is the bottom left of the image. z is not used. */
    StkVec3 normal;
} Corner;

static bool add_triangle(Loader *loader, const Corner corners[3])
{
    StkModel *model = loader->model;
    StkModelVertex *vertices = make_room(model->vertices, &loader->vertex_capacity, model->vertex_count + 3,
                                         sizeof *vertices);
    if (vertices == NULL) {
        return false;
    }
    model->vertices = vertices;

    /* The cross product of two edges points straight out of the triangle. */
    StkVec3 triangle_normal = stk_vec3_cross(stk_vec3_subtract(corners[1].position, corners[0].position),
                                             stk_vec3_subtract(corners[2].position, corners[0].position));
    if (!make_unit_length(&triangle_normal)) {
        triangle_normal = (StkVec3){ 0.0f, 1.0f, 0.0f }; /* No area, so it is never visible. */
    }

    for (int i = 0; i < 3; i++) {
        StkVec3 normal = corners[i].normal;
        if (!make_unit_length(&normal)) {
            normal = triangle_normal;
        }
        vertices[model->vertex_count++] = (StkModelVertex){
            .position = corners[i].position,
            .normal = normal,
            .u = corners[i].texture_position.x,
            .v = corners[i].texture_position.y,
        };
    }
    return true;
}

/* Reads a number and looks it up in the list, moving text past it. Returns NULL if there is no such value. */
static const StkVec3 *read_reference(const char **text, const ValueList *list)
{
    char *end;
    long number = strtol(*text, &end, 10);
    /* Numbers start at 1. Negative ones count back from the newest value. */
    long index = number > 0 ? number - 1 : list->count + number;

    if (end == *text || number == 0 || index < 0 || index >= list->count) {
        return NULL;
    }
    *text = end;
    return &list->items[index];
}

/* Reads a face such as "1 2 3 4", "1/1 2/2 3/3", "1//1 2//1 3//1" or "1/1/1 2/2/1 3/3/1": position, texture
   position, then normal. Faces with more than three corners are split into triangles that share the first corner.
   Returns NULL if it worked, or a description of the problem. */
static const char *read_face(Loader *loader, const char *text)
{
    Corner triangle[3] = { 0 }; /* The first, previous and current corners. */
    int corner_count = 0;

    for (;;) {
        text += strspn(text, " \t\r\n");
        if (*text == '\0' || *text == '#') {
            break;
        }

        Corner corner = { 0 };
        const StkVec3 *position = read_reference(&text, &loader->positions);
        if (position == NULL) {
            return "a face uses a position that does not exist";
        }
        corner.position = *position;

        if (text[0] == '/' && text[1] != '/') {
            text++;
            const StkVec3 *texture_position = read_reference(&text, &loader->texture_positions);
            if (texture_position == NULL) {
                return "a face uses a texture position that does not exist";
            }
            corner.texture_position = *texture_position;
        }
        if (text[0] == '/') {
            text += text[1] == '/' ? 2 : 1;
            const StkVec3 *normal = read_reference(&text, &loader->normals);
            if (normal == NULL) {
                return "a face uses a normal that does not exist";
            }
            corner.normal = *normal;
        }
        text += strcspn(text, " \t\r\n");

        if (corner_count == 0) {
            triangle[0] = corner;
        } else {
            triangle[1] = triangle[2];
            triangle[2] = corner;
            if (corner_count >= 2 && !add_triangle(loader, triangle)) {
                return "out of memory";
            }
        }
        corner_count++;
    }
    return corner_count >= 3 ? NULL : "a face has fewer than three corners";
}

/* Reads two or three numbers. A missing third number is only allowed if needed is 2. */
static const char *read_value(const char *text, int needed, ValueList *list)
{
    StkVec3 value = { 0 };
    if (sscanf(text, "%f %f %f", &value.x, &value.y, &value.z) < needed) {
        return "there are not enough numbers";
    }

    StkVec3 *items = make_room(list->items, &list->capacity, list->count + 1, sizeof *items);
    if (items == NULL) {
        return "out of memory";
    }
    list->items = items;
    list->items[list->count++] = value;
    return NULL;
}

/* Cuts the spaces and line ending from both ends of a name, in place. */
static char *trim(char *text)
{
    text += strspn(text, " \t");
    size_t length = strlen(text);
    while (length > 0 && strchr(" \t\r\n", text[length - 1]) != NULL) {
        length--;
    }
    text[length] = '\0';
    return text;
}

/* Finds a material, or adds a white, dull one, so it does not matter whether the faces or the MTL file name it
   first. */
static const char *find_material(Loader *loader, const char *name, int *index)
{
    StkModel *model = loader->model;

    if (strlen(name) >= STK_MODEL_NAME_LENGTH) {
        return "the material name is too long";
    }
    for (int i = 0; i < model->material_count; i++) {
        if (strcmp(model->materials[i].name, name) == 0) {
            *index = i;
            return NULL;
        }
    }

    StkModelMaterial *materials = make_room(model->materials, &loader->material_capacity,
                                            model->material_count + 1, sizeof *materials);
    if (materials == NULL) {
        return "out of memory";
    }
    model->materials = materials;
    *index = model->material_count++;
    materials[*index] = (StkModelMaterial){ .color = { 1.0f, 1.0f, 1.0f }, .shine_sharpness = 1.0f };
    strcpy(materials[*index].name, name); /* The length was checked above. */
    return NULL;
}

/* Finds an object by name or adds it, and gives it the faces that follow. */
static const char *begin_object(Loader *loader, const char *full_name)
{
    StkModel *model = loader->model;
    StkModelObject object = { 0 };
    strncpy(object.name, full_name, STK_MODEL_NAME_LENGTH - 1); /* The rest is 0, so it always ends properly. */

    for (int i = 0; i < model->object_count; i++) {
        if (strcmp(model->objects[i].name, object.name) == 0) {
            loader->object = i;
            return NULL;
        }
    }

    StkModelObject *objects =
        make_room(model->objects, &loader->object_capacity, model->object_count + 1, sizeof *objects);
    if (objects == NULL) {
        return "out of memory";
    }
    model->objects = objects;
    loader->object = model->object_count++;
    objects[loader->object] = object;
    return NULL;
}

/* Starts a new part if the object or material has changed since the last face. */
static const char *begin_face(Loader *loader)
{
    StkModel *model = loader->model;

    const StkModelPart *last = model->part_count > 0 ? &model->parts[model->part_count - 1] : NULL;
    if (last != NULL && last->object == loader->object && last->material == loader->material) {
        return NULL;
    }
    StkModelPart *parts = make_room(model->parts, &loader->part_capacity, model->part_count + 1, sizeof *parts);
    if (parts == NULL) {
        return "out of memory";
    }
    model->parts = parts;
    parts[model->part_count++] = (StkModelPart){
        .object = loader->object,
        .material = loader->material,
        .first_vertex = model->vertex_count,
    };
    return NULL;
}

/* Reads three numbers, or one that means grey. */
static const char *read_color(const char *text, StkVec3 *color)
{
    StkVec3 value;
    int count = sscanf(text, "%f %f %f", &value.x, &value.y, &value.z);
    if (count == 1) {
        value.y = value.x;
        value.z = value.x;
    } else if (count != 3) {
        return "a colour needs one or three numbers";
    }
    *color = value;
    return NULL;
}

static const char *read_material_line(Loader *loader, char *line, int *material)
{
    line += strspn(line, " \t"); /* 3ds Max indents these. */

    if (strncmp(line, "newmtl ", 7) == 0) {
        return find_material(loader, trim(line + 7), material);
    }
    if (*material < 0) {
        return NULL;
    }
    StkModelMaterial *current = &loader->model->materials[*material];

    if (strncmp(line, "Kd ", 3) == 0) {
        return read_color(line + 3, &current->color);
    }
    if (strncmp(line, "Ks ", 3) == 0) {
        return read_color(line + 3, &current->shine_color);
    }
    if (strncmp(line, "Ns ", 3) == 0) {
        if (sscanf(line + 3, "%f", &current->shine_sharpness) != 1) {
            return "Ns needs a number";
        }
    }
    return NULL;
}

/* name is relative to the folder of the OBJ file. Returns false, after giving the reason, if the file is wrong. */
static bool load_materials(Loader *loader, const char *model_path, const char *name, StkError *error)
{
    /* The folder is everything up to the last slash. */
    size_t folder_length = 0;
    for (size_t i = 0; model_path[i] != '\0'; i++) {
        if (model_path[i] == '/' || model_path[i] == '\\') {
            folder_length = i + 1;
        }
    }
    char *path = malloc(folder_length + strlen(name) + 1);
    if (path == NULL) {
        stk_error_set(error, "Not enough memory to load the materials %s", name);
        return false;
    }
    memcpy(path, model_path, folder_length);
    strcpy(path + folder_length, name);

    FILE *file = fopen(path, "r");
    if (file == NULL) {
        stk_error_set(error, "Could not open the materials %s, so the model will be white and dull", path);
        free(path);
        return true;
    }

    int material = -1;
    int line_number = 0;
    const char *problem = NULL;
    char line[MAX_LINE_LENGTH];
    while (problem == NULL && fgets(line, sizeof line, file) != NULL) {
        line_number++;
        problem = strchr(line, '\n') == NULL && !feof(file) ? "the line is too long"
                                                             : read_material_line(loader, line, &material);
    }
    if (problem == NULL && ferror(file)) {
        problem = "the file could not be read";
    }
    if (problem != NULL) {
        stk_error_set(error, "Could not load the materials %s, line %d: %s", path, line_number, problem);
    }
    fclose(file);
    free(path);
    return problem == NULL;
}

bool stk_model_load_obj(StkModel *model, const char *path, StkError *error)
{
    *model = (StkModel){ 0 };

    FILE *file = fopen(path, "r");
    if (file == NULL) {
        stk_error_set(error, "Could not open the model %s", path);
        return false;
    }

    Loader loader = { .model = model, .material = -1, .object = -1 };
    bool materials_loaded = true;
    int line_number = 0;
    const char *problem = NULL;
    char line[MAX_LINE_LENGTH];

    while (problem == NULL && materials_loaded && fgets(line, sizeof line, file) != NULL) {
        line_number++;
        if (strchr(line, '\n') == NULL && !feof(file)) {
            problem = "the line is too long";
        } else if (strncmp(line, "v ", 2) == 0) {
            problem = read_value(line + 2, 3, &loader.positions);
        } else if (strncmp(line, "vt ", 3) == 0) {
            problem = read_value(line + 3, 2, &loader.texture_positions);
        } else if (strncmp(line, "vn ", 3) == 0) {
            problem = read_value(line + 3, 3, &loader.normals);
        } else if (strncmp(line, "f ", 2) == 0) {
            problem = begin_face(&loader);
            if (problem == NULL) {
                problem = read_face(&loader, line + 2);
            }
            if (problem == NULL) {
                StkModelPart *part = &model->parts[model->part_count - 1];
                part->vertex_count = model->vertex_count - part->first_vertex;
            }
        } else if (strncmp(line, "o ", 2) == 0 || strncmp(line, "g ", 2) == 0) {
            problem = begin_object(&loader, trim(line + 2)); /* 3ds Max writes g instead of o. */
        } else if (strncmp(line, "usemtl ", 7) == 0) {
            problem = find_material(&loader, trim(line + 7), &loader.material);
        } else if (strncmp(line, "mtllib ", 7) == 0) {
            materials_loaded = load_materials(&loader, path, trim(line + 7), error);
        }
        /* Everything else, such as smoothing groups, is skipped. */
    }
    if (problem == NULL && ferror(file)) {
        problem = "the file could not be read";
    }
    if (problem == NULL && materials_loaded && model->vertex_count == 0) {
        problem = "the file has no faces";
    }

    free(loader.positions.items);
    free(loader.texture_positions.items);
    free(loader.normals.items);
    fclose(file);

    if (problem != NULL) {
        stk_error_set(error, "Could not load the model %s, line %d: %s", path, line_number, problem);
    }
    if (problem != NULL || !materials_loaded) {
        stk_model_free(model);
        return false;
    }
    return true;
}

void stk_model_bounds(const StkModel *model, StkVec3 *middle, StkVec3 *half_size)
{
    StkVec3 low = model->vertices[0].position;
    StkVec3 high = low;

    for (int i = 1; i < model->vertex_count; i++) {
        StkVec3 position = model->vertices[i].position;
        low = (StkVec3){ fminf(low.x, position.x), fminf(low.y, position.y), fminf(low.z, position.z) };
        high = (StkVec3){ fmaxf(high.x, position.x), fmaxf(high.y, position.y), fmaxf(high.z, position.z) };
    }
    *middle = stk_vec3_multiply(stk_vec3_add(low, high), 0.5f);
    *half_size = stk_vec3_multiply(stk_vec3_subtract(high, low), 0.5f);
}

void stk_model_free(StkModel *model)
{
    free(model->vertices);
    free(model->parts);
    free(model->materials);
    free(model->objects);
    *model = (StkModel){ 0 };
}
