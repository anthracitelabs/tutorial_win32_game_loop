// debug_overlay.c
#if ENABLE_DEBUG_OVERLAY

#include <cstdint>

// Internal state: completely absent from release binary
static struct {
    bool is_visible;
	
	float view_proj[16];
    float screen_w;
    float screen_h;

    GLuint shader;
    GLuint vao;
    GLuint vbo;
    GLuint ebo;
    GLuint font_tex;
    GLint  loc_proj;
    GLint  loc_tex;
	
} g_DebugOverlay;

static const char *kImGuiVertSrc =
    "#version 330 core\n"
    "layout (location = 0) in vec2 aPos;\n"
    "layout (location = 1) in vec2 aUV;\n"
    "layout (location = 2) in vec4 aColor;\n"
    "uniform mat4 uProj;\n"
    "out vec2 vUV;\n"
    "out vec4 vColor;\n"
    "void main() {\n"
    "    vUV = aUV;\n"
    "    vColor = aColor;\n"
    "    gl_Position = uProj * vec4(aPos.xy, 0.0, 1.0);\n"
    "}\n";

static const char *kImGuiFragSrc =
    "#version 330 core\n"
    "in vec2 vUV;\n"
    "in vec4 vColor;\n"
    "uniform sampler2D uTex;\n"
    "out vec4 FragColor;\n"
    "void main() {\n"
    "    FragColor = vColor * texture(uTex, vUV);\n"
    "}\n";
	
void DebugOverlay_Init(SDL_Window *window, SDL_GLContext gl_context) {
    IMGUI_CHECKVERSION();
    ImGui::CreateContext();

    ImGuiIO &io = ImGui::GetIO();
    io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;

	// Initialize view_proj to an identity matrix as a safe fallback
    for (int i = 0; i < 16; ++i) {
        g_DebugOverlay.view_proj[i] = (i % 5 == 0) ? 1.0f : 0.0f;
    }
    g_DebugOverlay.screen_w = 640.0f;
    g_DebugOverlay.screen_h = 480.0f;
	
    ImGui::StyleColorsDark();

    // Initialize platform and renderer backends (example: SDL3 + OpenGL3)
    ImGui_ImplSDL3_InitForOpenGL(window, gl_context);
    
	//ImGui_ImplOpenGL3_Init("#version 330");
	// CUSTOM IMPLEMENTATION OF OPENGL INIT
	// 1. Compile and link shader (use your engine's shader helper)
    //g_DebugOverlay.shader   = CreateShaderProgram(kImGuiVertSrc, kImGuiFragSrc);
	GLuint vs = glCreateShader(GL_VERTEX_SHADER);
	glShaderSource(vs, 1, &kImGuiVertSrc, NULL);
	glCompileShader(vs);
	GLuint fs = glCreateShader(GL_FRAGMENT_SHADER);
	glShaderSource(fs, 1, &kImGuiFragSrc, NULL);
	glCompileShader(fs);
	g_DebugOverlay.shader = glCreateProgram();
	glAttachShader(g_DebugOverlay.shader, vs);
	glAttachShader(g_DebugOverlay.shader, fs);
	glLinkProgram(g_DebugOverlay.shader);
	
	
    g_DebugOverlay.loc_proj = glGetUniformLocation(g_DebugOverlay.shader, "uProj");
    g_DebugOverlay.loc_tex  = glGetUniformLocation(g_DebugOverlay.shader, "uTex");

    // 2. Create VAO, VBO, EBO matching ImDrawVert
    glGenVertexArrays(1, &g_DebugOverlay.vao);
    glGenBuffers(1, &g_DebugOverlay.vbo);
    glGenBuffers(1, &g_DebugOverlay.ebo);

    glBindVertexArray(g_DebugOverlay.vao);
    glBindBuffer(GL_ARRAY_BUFFER, g_DebugOverlay.vbo);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, g_DebugOverlay.ebo);

    glEnableVertexAttribArray(0);
    glEnableVertexAttribArray(1);
    glEnableVertexAttribArray(2);

    // ImDrawVert: ImVec2 pos (offset 0), ImVec2 uv (offset 8), ImU32 col (offset 16)
    glVertexAttribPointer(0, 2, GL_FLOAT,         GL_FALSE, sizeof(ImDrawVert), (void *)offsetof(ImDrawVert, pos));
    glVertexAttribPointer(1, 2, GL_FLOAT,         GL_FALSE, sizeof(ImDrawVert), (void *)offsetof(ImDrawVert, uv));
    glVertexAttribPointer(2, 4, GL_UNSIGNED_BYTE, GL_TRUE,  sizeof(ImDrawVert), (void *)offsetof(ImDrawVert, col));

    glBindVertexArray(0);

    // 3. Build and upload the font atlas texture
    unsigned char *pixels = NULL;
    int width = 0, height = 0;
    io.Fonts->GetTexDataAsRGBA32(&pixels, &width, &height);

    glGenTextures(1, &g_DebugOverlay.font_tex);
    glBindTexture(GL_TEXTURE_2D, g_DebugOverlay.font_tex);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, width, height, 0, GL_RGBA, GL_UNSIGNED_BYTE, pixels);

    // Store the GLuint texture handle inside ImTextureID so ImDrawCmd::GetTexID() returns it
    io.Fonts->SetTexID((ImTextureID)(intptr_t)g_DebugOverlay.font_tex);
}

void DebugOverlay_Shutdown(void) {
    //ImGui_ImplOpenGL3_Shutdown();
    ImGui_ImplSDL3_Shutdown();
    ImGui::DestroyContext();
}

void DebugOverlay_Toggle(void) {
    g_DebugOverlay.is_visible = true;//!g_DebugOverlay.is_visible;
}

void DebugOverlay_BeginFrame(float window_w, float window_h, float fb_scale_x, float fb_scale_y, float dt) {
	
	ImGuiIO &io = ImGui::GetIO();
    io.DisplaySize = ImVec2(window_w, window_h);
    io.DisplayFramebufferScale = ImVec2(fb_scale_x, fb_scale_y);
    io.DeltaTime = dt > 0.0f ? dt : (1.0f / 60.0f);

    ImGui_ImplSDL3_NewFrame(); // Keep your platform backend, or feed mouse/keys to io manually
    ImGui::NewFrame();
}

// Converts 0xRRGGBBAA hex color into ImGui's native IM_COL32 format
static inline ImU32 HexToImCol32(uint32_t rgba) {
	uint8_t r = (rgba >> 24) & 0xFF;
	uint8_t g = (rgba >> 16) & 0xFF;
	uint8_t b = (rgba >> 8) & 0xFF;
	uint8_t a = (rgba) & 0xFF;
	return IM_COL32(r, g, b, a);
}

// Projects a 2D world point into top-left ImGui screen space
static bool WorldToScreen(float wx, float wy, ImVec2 *out_screen) {
	const float *m = g_DebugOverlay.view_proj;

	// Multiply column-major 4x4 View-Projection matrix by (wx, wy, 0.0f, 1.0f)
	float clip_x = m[0] * wx + m[4] * wy + m[12];
	float clip_y = m[1] * wx + m[5] * wy + m[13];
	float clip_w = m[3] * wx + m[7] * wy + m[15];

	if(clip_w <= 0.0001f) {
		return false;
	}

	float ndc_x = clip_x / clip_w;
	float ndc_y = clip_y / clip_w;

	// Map NDC [-1, 1] to screen [0, screen_w/h] and flip Y for ImGui's top-left origin
	out_screen->x = (ndc_x + 1.0f) * 0.5f * g_DebugOverlay.screen_w;
	out_screen->y = (1.0f - ndc_y) * 0.5f * g_DebugOverlay.screen_h;
	return true;
}

void DebugOverlay_SetCamera(const float view_proj[16], float screen_w, float screen_h) {
	
	// Orthographic Projection setup
	float screenWidth = 640;
	float screenHeight = 480;
	//glViewport(0, 0, 800, 600);

    for (int i = 0; i < 16; ++i) {
        g_DebugOverlay.view_proj[i] = view_proj[i];
    }
    g_DebugOverlay.screen_w = screen_w;
    g_DebugOverlay.screen_h = screen_h;
}

void DebugOverlay_DrawRect_Internal(float x, float y, float w, float h, uint32_t color) {
	if(!g_DebugOverlay.is_visible) {
		return;
	}

	ImVec2 p0, p1;
	if(!WorldToScreen(x, y, &p0) || !WorldToScreen(x + w, y + h, &p1)) {
		return;
	}

	// Sort min/max so p_min is always top-left and p_max is always bottom-right,
	// regardless of whether your world +Y points up or down.
	ImVec2 p_min(p0.x < p1.x ? p0.x : p1.x, p0.y < p1.y ? p0.y : p1.y);
	ImVec2 p_max(p0.x > p1.x ? p0.x : p1.x, p0.y > p1.y ? p0.y : p1.y);

	ImDrawList *draw_list = ImGui::GetBackgroundDrawList();
	draw_list->AddRect(p_min, p_max, HexToImCol32(color), 0.0f, 0, 2.0f);
}

void DebugOverlay_Text_Internal(float wx, float wy, const char *fmt, ...) {
    if (!g_DebugOverlay.is_visible) return;

    ImVec2 screen_pos;
    if (!WorldToScreen(wx, wy, &screen_pos)) {
        return;
    }

    char buf[256];
    va_list args;
    va_start(args, fmt);
    vsnprintf(buf, sizeof(buf), fmt, args);
    va_end(args);

    ImDrawList *draw_list = ImGui::GetBackgroundDrawList();

    // Optional: draw a dark translucent pill behind the text for readability
    ImVec2 text_size = ImGui::CalcTextSize(buf);
    ImVec2 pad(4.0f, 2.0f);
    draw_list->AddRectFilled(
        screen_pos - pad,
        screen_pos + text_size + pad,
        IM_COL32(0, 0, 0, 160),
        3.0f
    );

    draw_list->AddText(screen_pos, IM_COL32(255, 255, 255, 255), buf);
}

static void DebugOverlay_DrawParameterTweaker(hero_entity* Hero) {
    ImGui::Begin("Parameter Tweaker");

    if (ImGui::CollapsingHeader("Player Movement", ImGuiTreeNodeFlags_DefaultOpen)) {
        // DragFloat is great for unbounded or fine-grained tweaking (hold Shift/Alt for speed)
        ImGui::DragFloat("Horizontal Acceleration", &Hero->horizontalAcceleration, 100.0f, 10.0f, 1000.0f, "%.1f");
        ImGui::DragFloat("Jump Height", &Hero->jumpHeight, 7.0f, 1.0f, 100.0f, "%.1f");
        
        // SliderFloat is ideal when you have strict min/max bounds
        ImGui::SliderFloat("Move Speed", &Hero->moveSpeed, 1.0f, 100.0f, "%.0f m/s");
        ImGui::SliderFloat("Max Fall Speed", &Hero->maxFallSpeed, 1.0f, 50.0f, "%.0f m/s");
    }

    if (ImGui::CollapsingHeader("Debug Flags")) {
        ImGui::Checkbox("Face Right", &Hero->faceRight);
    }

    // Optional: Reset button to restore defaults
    //if (ImGui::Button("Reset Defaults")) {
    //    *config = GameConfig{};
    //}

    ImGui::End();
}

void DebugOverlay_InitializeTileset(unsigned char* rgba_pixels, int width, int height)
{
	
	atlas_width = width;
	atlas_height = height;

	GLuint texture_id = 0;
	glGenTextures(1, &texture_id);
	glBindTexture(GL_TEXTURE_2D, texture_id);

	// Prevent texture bleeding at the edges of the atlas
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);

	// Keep pixel-art tiles sharp when zoomed in (avoid blurry bilinear filtering)
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);

	// Safe default for arbitrary image widths (prevents row-alignment skew)
	glPixelStorei(GL_UNPACK_ALIGNMENT, 1);

	// Upload pixel data to the GPU
	glTexImage2D(
			GL_TEXTURE_2D,
			0,                // Mipmap level
			GL_RGBA8,         // Internal GPU format
			width,
			height,
			0,                // Border (must be 0)
			GL_RGBA,          // Input pixel format
			GL_UNSIGNED_BYTE, // Input data type
			rgba_pixels
		    );

	glBindTexture(GL_TEXTURE_2D, 0);
	TilesetTextureID = (ImTextureID)(intptr_t)texture_id;
}

// Returns true if a new tile was selected this frame
bool DebugOverlay_DrawTilePicker(int tile_width, int tile_height, float display_scale, int* selected_tile_index)
{
    bool changed = false;

    const int cols = atlas_width / tile_width;
    const int rows = atlas_height / tile_height;
    const ImVec2 scaled_size(atlas_width * display_scale, atlas_height * display_scale);
    const ImVec2 scaled_tile(tile_width * display_scale, tile_height * display_scale);

    // 1. Capture screen origin before drawing the image
    ImVec2 origin = ImGui::GetCursorScreenPos();

    // 2. Draw the full tileset texture
    // Note: If your OpenGL texture is vertically flipped, swap uv0 and uv1 Y values:
    // ImVec2(0, 1) and ImVec2(1, 0)
    ImGui::Image(TilesetTextureID, scaled_size, ImVec2(0.0f, 0.0f), ImVec2(1.0f, 1.0f));

    // 3. Place an InvisibleButton over the exact same area to capture clicks & hover
    ImGui::SetCursorScreenPos(origin);
    ImGui::InvisibleButton("##TilePickerCanvas", scaled_size);

    ImDrawList* draw_list = ImGui::GetWindowDrawList();
    
    // 4. Handle hover and click math
    if (ImGui::IsItemHovered())
    {
        ImVec2 mouse_pos = ImGui::GetMousePos();
        int hover_col = (int)((mouse_pos.x - origin.x) / scaled_tile.x);
        int hover_row = (int)((mouse_pos.y - origin.y) / scaled_tile.y);

        // Clamp to valid grid bounds
        if (hover_col >= 0 && hover_col < cols && hover_row >= 0 && hover_row < rows)
        {
            ImVec2 hover_min(origin.x + hover_col * scaled_tile.x, origin.y + hover_row * scaled_tile.y);
            ImVec2 hover_max(hover_min.x + scaled_tile.x, hover_min.y + scaled_tile.y);

            // Draw hover outline
            draw_list->AddRect(hover_min, hover_max, IM_COL32(255, 255, 255, 200), 0.0f, 0, 2.0f);

            if (ImGui::IsMouseClicked(ImGuiMouseButton_Left))
            {
                *selected_tile_index = hover_row * cols + hover_col;
                changed = true;
            }
        }
    }

    // 5. Highlight the currently selected tile
    if (*selected_tile_index >= 0 && *selected_tile_index < (cols * rows))
    {
        int sel_col = *selected_tile_index % cols;
        int sel_row = *selected_tile_index / cols;

        ImVec2 sel_min(origin.x + sel_col * scaled_tile.x, origin.y + sel_row * scaled_tile.y);
        ImVec2 sel_max(sel_min.x + scaled_tile.x, sel_min.y + scaled_tile.y);

        draw_list->AddRect(sel_min, sel_max, IM_COL32(255, 220, 0, 255), 0.0f, 0, 2.5f);
    }

    return changed;
}
static void DebugOverlay_RenderDrawData(ImDrawData *draw_data) {
    // Handle minimized window or zero-sized framebuffer
    int fb_width  = (int)(draw_data->DisplaySize.x * draw_data->FramebufferScale.x);
    int fb_height = (int)(draw_data->DisplaySize.y * draw_data->FramebufferScale.y);
    if (fb_width <= 0 || fb_height <= 0) return;

    // 1. Configure OpenGL state for ImGui
    glEnable(GL_BLEND);
    glBlendEquation(GL_FUNC_ADD);
    glBlendFuncSeparate(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA, GL_ONE, GL_ONE_MINUS_SRC_ALPHA);
    glDisable(GL_CULL_FACE);
    glDisable(GL_DEPTH_TEST);
    glEnable(GL_SCISSOR_TEST);

    glViewport(0, 0, (GLsizei)fb_width, (GLsizei)fb_height);

    // 2. Build top-left orthographic projection matrix
    float L = draw_data->DisplayPos.x;
    float R = draw_data->DisplayPos.x + draw_data->DisplaySize.x;
    float T = draw_data->DisplayPos.y;
    float B = draw_data->DisplayPos.y + draw_data->DisplaySize.y;

    const float ortho[4][4] = {
        { 2.0f / (R - L),    0.0f,              0.0f, 0.0f },
        { 0.0f,              2.0f / (T - B),    0.0f, 0.0f },
        { 0.0f,              0.0f,             -1.0f, 0.0f },
        { (R + L) / (L - R), (T + B) / (B - T), 0.0f, 1.0f },
    };

    glUseProgram(g_DebugOverlay.shader);
    glUniform1i(g_DebugOverlay.loc_tex, 0);
    glUniformMatrix4fv(g_DebugOverlay.loc_proj, 1, GL_FALSE, &ortho[0][0]);

    glBindVertexArray(g_DebugOverlay.vao);
    glActiveTexture(GL_TEXTURE0);

    // 3. Iterate over command lists and draw
    ImVec2 clip_off   = draw_data->DisplayPos;
    ImVec2 clip_scale = draw_data->FramebufferScale;

    for (int n = 0; n < draw_data->CmdListsCount; ++n) {
        const ImDrawList *cmd_list = draw_data->CmdLists[n];

        // Orphan and stream vertex/index buffers for this command list
        glBindBuffer(GL_ARRAY_BUFFER, g_DebugOverlay.vbo);
        glBufferData(GL_ARRAY_BUFFER,
                     (GLsizeiptr)cmd_list->VtxBuffer.Size * (int)sizeof(ImDrawVert),
                     (const GLvoid *)cmd_list->VtxBuffer.Data,
                     GL_STREAM_DRAW);

        glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, g_DebugOverlay.ebo);
        glBufferData(GL_ELEMENT_ARRAY_BUFFER,
                     (GLsizeiptr)cmd_list->IdxBuffer.Size * (int)sizeof(ImDrawIdx),
                     (const GLvoid *)cmd_list->IdxBuffer.Data,
                     GL_STREAM_DRAW);

        for (int cmd_i = 0; cmd_i < cmd_list->CmdBuffer.Size; ++cmd_i) {
            const ImDrawCmd *pcmd = &cmd_list->CmdBuffer[cmd_i];

            if (pcmd->UserCallback != NULL) {
                pcmd->UserCallback(cmd_list, pcmd);
            } else {
                // Project scissor rectangle into framebuffer space
                ImVec2 clip_min((pcmd->ClipRect.x - clip_off.x) * clip_scale.x,
                                (pcmd->ClipRect.y - clip_off.y) * clip_scale.y);
                ImVec2 clip_max((pcmd->ClipRect.z - clip_off.x) * clip_scale.x,
                                (pcmd->ClipRect.w - clip_off.y) * clip_scale.y);
                if (clip_max.x <= clip_min.x || clip_max.y <= clip_min.y) continue;

                // Flip Y for OpenGL's bottom-left glScissor origin
                glScissor((int)clip_min.x,
                          (int)((float)fb_height - clip_max.y),
                          (int)(clip_max.x - clip_min.x),
                          (int)(clip_max.y - clip_min.y));

                glBindTexture(GL_TEXTURE_2D, (GLuint)(intptr_t)pcmd->GetTexID());

                GLenum idx_type = sizeof(ImDrawIdx) == 2 ? GL_UNSIGNED_SHORT : GL_UNSIGNED_INT;
                glDrawElementsBaseVertex(GL_TRIANGLES,
                                         (GLsizei)pcmd->ElemCount,
                                         idx_type,
                                         (void *)(intptr_t)(pcmd->IdxOffset * sizeof(ImDrawIdx)),
                                         (GLint)pcmd->VtxOffset);
            }
        }
    }

    // 4. Clean up scissor & VAO so your engine's next frame starts clean
    glDisable(GL_SCISSOR_TEST);
    glBindVertexArray(0);
}

void DebugOverlay_Render(void) {
    // Always call ImGui::Render() to close the frame started by ImGui::NewFrame(),
    // even if is_visible is false, so ImGui's internal state stays balanced.
    ImGui::Render();

    if (!g_DebugOverlay.is_visible) {
        return;
    }

    //ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
	// CUSTOM IMPLEMENTATION
	DebugOverlay_RenderDrawData(ImGui::GetDrawData());
	
}

#endif // ENABLE_DEBUG_OVERLAY
