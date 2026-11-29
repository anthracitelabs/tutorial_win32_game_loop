To handle render state changes (like switching projections, textures, or blend modes) inside a single unified push buffer, split the push buffer into two streams: a contiguous flat vertex array for geometry, and a lightweight command/batch list that automatically breaks into a new batch whenever the active render state changes.

This lets you keep pushing quads freely in any order (e.g., world sprites, additive particles, UI elements) while uploading all vertex data to the GPU in a single glBufferSubData call.

Group the OpenGL state that requires breaking a draw call into a RenderState struct. Each RenderBatch records a snapshot of that state and the slice of vertices it owns.
~~~~ C
typedef enum {
    BLEND_ALPHA,
    BLEND_ADDITIVE
} BlendMode;

typedef struct {
    const float* projection; // Pointer to active projection matrix
    GLuint texture_id;       // Active texture (0 for untextured/white)
    BlendMode blend_mode;    // Active blend mode
} RenderState;

typedef struct {
    RenderState state;
    uint32_t first_vertex;
    uint32_t vertex_count;
} RenderBatch;

typedef struct {
    Vertex* vertices;
    uint32_t vertex_count;
    uint32_t max_vertices;

    RenderBatch* batches;
    uint32_t batch_count;
    uint32_t max_batches;

    RenderState current_state;
} RenderPushBuffer;
~~~~

When your game code pushes geometry (push_quad), compare pb->current_state against the active batch's state. If anything differs (or no batch exists yet), start a new RenderBatch pointing to the current vertex_count.
~~~~ C
static bool states_equal(RenderState a, RenderState b) {
    return a.projection == b.projection &&
           a.texture_id == b.texture_id &&
           a.blend_mode == b.blend_mode;
}

void push_quad(RenderPushBuffer* pb, Vertex quad_verts[6]) {
    if (pb->vertex_count + 6 > pb->max_vertices) return;

    // Check if we need to start a new batch due to a state change
    RenderBatch* active_batch = (pb->batch_count > 0) ? &pb->batches[pb->batch_count - 1] : NULL;

    if (!active_batch || !states_equal(active_batch->state, pb->current_state)) {
        if (pb->batch_count >= pb->max_batches) return;
        active_batch = &pb->batches[pb->batch_count++];
        active_batch->state = pb->current_state;
        active_batch->first_vertex = pb->vertex_count;
        active_batch->vertex_count = 0;
    }

    // Append vertices into the single contiguous vertex buffer
    memcpy(&pb->vertices[pb->vertex_count], quad_verts, 6 * sizeof(Vertex));
    pb->vertex_count += 6;
    active_batch->vertex_count += 6;
}
~~~~

(In your gameplay/render code, changing projection, texture, or blend mode is just updating pb->current_state.texture_id = enemy_tex; before calling push_quad.)

At the end of the frame, upload the entire vertex array in one shot, then walk through pb->batches, applying OpenGL state changes only when they differ from the previous batch.
~~~~ C
static void apply_blend_mode(BlendMode mode) {
    if (mode == BLEND_ADDITIVE) {
        glBlendFunc(GL_SRC_ALPHA, GL_ONE);
    } else {
        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    }
}

void flush_push_buffer(RenderPushBuffer* pb, GLuint vao, GLuint vbo, GLint proj_loc) {
    if (pb->vertex_count == 0) return;

    glBindVertexArray(vao);
    glBindBuffer(GL_ARRAY_BUFFER, vbo);

    // 1. Single GPU upload for the entire frame's geometry
    size_t total_bytes = pb->vertex_count * sizeof(Vertex);
    glBufferData(GL_ARRAY_BUFFER, total_bytes, NULL, GL_STREAM_DRAW);
    glBufferSubData(GL_ARRAY_BUFFER, 0, total_bytes, pb->vertices);

    // Track applied state to avoid redundant OpenGL driver calls
    RenderState applied = {0};

    // 2. Execute each batch with its vertex offset
    for (uint32_t i = 0; i < pb->batch_count; i++) {
        RenderBatch* b = &pb->batches[i];
        if (b->vertex_count == 0) continue;

        if (i == 0 || b->state.projection != applied.projection) {
            glUniformMatrix4fv(proj_loc, 1, GL_FALSE, b->state.projection);
            applied.projection = b->state.projection;
        }
        if (i == 0 || b->state.texture_id != applied.texture_id) {
            glBindTexture(GL_TEXTURE_2D, b->state.texture_id);
            applied.texture_id = b->state.texture_id;
        }
        if (i == 0 || b->state.blend_mode != applied.blend_mode) {
            apply_blend_mode(b->state.blend_mode);
            applied.blend_mode = b->state.blend_mode;
        }

        glDrawArrays(GL_TRIANGLES, b->first_vertex, b->vertex_count);
    }

    pb->vertex_count = 0;
    pb->batch_count = 0;
}
~~~~


## Practical Tips for a 2D Engine

* Texture Atlases: Packing sprites into a texture atlas prevents texture_id from changing between different entities, keeping hundreds of sprites merged into a single RenderBatch.
* Sort Keys (Optional): If you draw interleaved entities with different textures (e.g., player, enemy, player, enemy), it creates 4 batches instead of 2. Adding a z_layer or sort key to your commands and sorting before batching minimizes draw calls while preserving draw order.

Other things to explore:
* Adding draw-order / Z-layer sorting before batch generation to minimize draw calls
* Storing RenderBatch headers and Vertex data inside one single memory arena without separate arrays
* Handling shader program switches (e.g., switching between a normal-lit world shader and an unlit UI shader) in RenderState
