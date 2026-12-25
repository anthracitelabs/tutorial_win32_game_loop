#include "opengl_test.h"

const float BASE_H = 360.0f;

void calculate_ortho(float screenWidth, float screenHeight)
{
	// Screen / logical UI bounds (Top-Left Origin: (0,0) top-left, +X right, +Y down)
	float L = 0.0f;                 // Left
	float R = (float)screenWidth;   // Right (e.g., 800.0f)
	float B = (float)screenHeight;  // Bottom (e.g., 600.0f)
	float T = 0.0f;                 // Top
	float N = -1.0f;                // Near plane
	float F = 1.0f;                 // Far plane

	// Column-major 4x4 matrix stored in a 1D 16-float array
	// Column 0 (X basis)
	ortho[0] = 2.0f / (R - L);
	ortho[1] = 0.0f;
	ortho[2] = 0.0f;
	ortho[3] = 0.0f;

	// Column 1 (Y basis)
	ortho[4] = 0.0f;
	ortho[5] = 2.0f / (T - B);
	ortho[6] = 0.0f;
	ortho[7] = 0.0f;

	// Column 2 (Z basis)
	ortho[8] = 0.0f;
	ortho[9] = 0.0f;
	ortho[10] = -2.0f / (F - N);
	ortho[11] = 0.0f;

	// Column 3 (Translation)
	ortho[12] = -(R + L) / (R - L);
	ortho[13] = -(T + B) / (T - B);
	ortho[14] = -(F + N) / (F - N);
	ortho[15] = 1.0f;
}

/*
If your camera stays flat facing -Z at (cam_x, cam_y, cam_z) with vertical fov_y_rad (no pitch/tilt/roll), 
you don't even need a matrix inverse—perspective scaling at world_z is just basic trigonometry.
*/
v2 ScreenToWorld2D_FlatPerspective(float px, float py,
                                     float vp_x, float vp_y, float vp_w, float vp_h,
                                     float cam_x, float cam_y, float cam_z,
                                     float fov_y_rad, float world_z = 0.0f) {
    float ndc_x = (2.0f * (px - vp_x)) / vp_w - 1.0f;
    float ndc_y = 1.0f - (2.0f * (py - vp_y)) / vp_h;
	
    float dist   = cam_z - world_z; // Distance from camera to the 2D plane
    float aspect = vp_w / vp_h;
    float half_h = dist * tanf(fov_y_rad * 0.5f);
    float half_w = half_h * aspect;

    return { cam_x + ndc_x * half_w, cam_y + ndc_y * half_h };
}

void gl_renderer_init(game_memory* Memory) 
{
	game_state *GameState = (game_state *)Memory->PermanentStorage;
	WorldVertices = (Vertex *)GameState->WorldGraphicsMemoryArena.Buffer;
	UIVertices = (Vertex *)GameState->UIGraphicsMemoryArena.Buffer;
	world_vertex_count = 0;
	ui_vertex_count = 0;
	
	// set up matrix
	v3 camera = {10.0f, 12.0f, 30.0f};

	// Projection matrix: 45° Field of View, 4:3 ratio, display range: 0.1 unit <-> 100 units
	m4x4 P = Perspective(60.0f, (float) 16.0f / (float)9.0f, 0.1f, 100.0f);

	v3 eye = {camera.x , camera.y, camera.z};	// Camera is at same as above in World Space
	v3 center = {camera.x , camera.y, 0.0f};	// and looks at the origin
	v3 up = {0.0f, 1.0f, 0.0f};		// Head is up (set to 0,-1,0 to look upside-down)

	// Camera matrix
	m4x4 V = LookAt(eye, center, up);

	// Model matrix: an identity matrix (model will be at the origin)
	m4x4 M = Identity();

	// Our ModelViewProjection: multiplication of our 3 matrices
	myMVP = P * V * M;

	// 1. Compile Shaders
	GLuint vs = glCreateShader(GL_VERTEX_SHADER);
	glShaderSource(vs, 1, &vs_src, NULL);
	glCompileShader(vs);

	GLuint fs = glCreateShader(GL_FRAGMENT_SHADER);
	glShaderSource(fs, 1, &fs_src, NULL);
	glCompileShader(fs);

	r.shader_program = glCreateProgram();
	glAttachShader(r.shader_program, vs);
	glAttachShader(r.shader_program, fs);
	glLinkProgram(r.shader_program);

	glDeleteShader(vs);
	glDeleteShader(fs);

	// try giving MVP matrix to our shader program
	// Get a handle for our "MVP" uniform
	// Only during the initialisation
	MatrixID = glGetUniformLocation(r.shader_program, "MVP");

	// 2. Setup Dynamic VAO & VBO for 6 vertices (1 quad)
	glGenVertexArrays(1, &r.vao);
	glGenBuffers(1, &r.vbo);

	glBindVertexArray(r.vao);
	glBindBuffer(GL_ARRAY_BUFFER, r.vbo);
	glBufferData(GL_ARRAY_BUFFER, sizeof(Vertex) * ((MAX_WORLD_RECTANGLE_COUNT + MAX_UI_RECTANGLE_COUNT) * VERTEX_COUNT_IN_RECTANGLE), NULL, GL_DYNAMIC_DRAW);
	
	//size_t totalGLBufferSize = sizeof(Vertex) * (MAX_WORLD_VERTEX_COUNT + MAX_UI_VERTEX_COUNT);
	//SDL_Log("GL Buffer reserved %d bytes..", totalGLBufferSize);
	
	// offsetof is defined as a macro int stddef header: #define offsetof(type, member) ((size_t)&(((type *)0)->member))

	// Position attribute (location = 0)
	glEnableVertexAttribArray(0);
	glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)offsetof(Vertex, x));
	
	// Texture attribute (location = 1)
	glEnableVertexAttribArray(1);
	glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)offsetof(Vertex, u));
	
	// Color attribute (location = 2)
	glEnableVertexAttribArray(2);
	glVertexAttribPointer(2, 4, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)offsetof(Vertex, r));
	
	glBindVertexArray(0);
	
	
	//////// LOAD SPRITE SHEET ////////////////////
	///////////////////////////////////////////////
	glEnable(GL_BLEND);
	glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    glGenTextures(1, &r.textureID);
    glBindTexture(GL_TEXTURE_2D, r.textureID);

    // Prevent texture bleeding at sprite borders
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);

    // Crisp pixel art filtering (use GL_LINEAR if using smooth/sharp-bilinear shaders)
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);

    // Upload pixel data to GPU
    glTexImage2D(
        GL_TEXTURE_2D,
        0,                // Mipmap level
        GL_RGBA8,         // Internal GPU format
        GameState->Image->width,
        GameState->Image->height,
        0,                // Border (must be 0)
        GL_RGBA,          // Source data format
        GL_UNSIGNED_BYTE, // Source data type
        (unsigned char *)GameState->Image->Contents
    );
	
	glUseProgram(r.shader_program);
	GLint samplerLoc = glGetUniformLocation(r.shader_program, "uSpriteSheet");
	glUniform1i(samplerLoc, 0); // Tell the shader to read from GL_TEXTURE0

}

void gl_renderer_execute(game_memory* Memory, frame_buffer_dimensions* fb_dimensions, UIScrollView* ScrollView) 
{
	glUseProgram(r.shader_program);
	
	glActiveTexture(GL_TEXTURE0);
	glBindTexture(GL_TEXTURE_2D, r.textureID);

	game_state *GameState = (game_state *)Memory->PermanentStorage;

	const uint8_t* ptr = GameState->CommandBufferArena.Buffer;
	const uint8_t* end = GameState->CommandBufferArena.Buffer + GameState->CommandBufferArena.Offset;

	Vertex* world_vertex_ptr = WorldVertices;
	Vertex* ui_vertex_ptr = UIVertices;
	ResetArena(&GameState->WorldGraphicsMemoryArena);
	ResetArena(&GameState->UIGraphicsMemoryArena);
	
	glViewport(0, 0, fb_dimensions->frame_buffer_width, fb_dimensions->frame_buffer_height);
	
	while (ptr < end) {
		uintptr_t raw_addr = (uintptr_t)ptr;
		ptr = (const uint8_t*)((raw_addr + 7) & ~((uintptr_t)7));
		if (ptr >= end) break;

		const CmdHeader* header = (const CmdHeader*)ptr;
		const void* payload = (const void*)(header + 1);

		switch (header->type) {
			case CMD_CLEAR: {
						const CmdClear* cmd = (const CmdClear*)payload;
						glClearColor(cmd->r, cmd->g, cmd->b, cmd->a);
						glClear(GL_COLOR_BUFFER_BIT);
						break;
					}
			case CMD_CAMERA: {
						 const CmdCamera* cmd = (const CmdCamera*)payload;
						 v3 eye = {cmd->x, cmd->y, cmd->z};	// Camera is at same as above in World Space
						 v3 center = {cmd->x, cmd->y, 0.0f};	// and looks at the origin
						 v3 up = {0.0f, 1.0f, 0.0f};		// Head is up (set to 0,-1,0 to look upside-down)
						 m4x4 V = LookAt(eye, center, up);
						 m4x4 M = Identity();
						 m4x4 P = Perspective(60.0f, (float)fb_dimensions->frame_buffer_width / (float)fb_dimensions->frame_buffer_height, 0.1f, 100.0f);
						 myMVP = P * V * M;
						 break;
					 }
			case CMD_DRAW_RECTANGLE: {
							 const CmdDrawRectangle* cmd = (const CmdDrawRectangle*)payload;
							 float x0 = cmd->x;
							 float y0 = cmd->y;
							 float x1 = cmd->x + cmd->w;
							 float y1 = cmd->y + cmd->h;

							 float tex_ulx = (cmd->faceRight)? (cmd->Frame.x / (float)GameState->Image->width) : ((cmd->Frame.x + cmd->Frame.w) / (float)GameState->Image->width); 
							 float tex_uly = (cmd->Frame.y / (float)GameState->Image->height);
							 float tex_lrx = (cmd->faceRight)? ((cmd->Frame.x + cmd->Frame.w) / (float)GameState->Image->width) : (cmd->Frame.x / (float)GameState->Image->width); 
							 float tex_lry = ((cmd->Frame.y + cmd->Frame.h) / (float)GameState->Image->height);

							 // Send our transformation to the currently bound shader, in the "MVP" uniform
							 // This is done in the main loop since each model will have a different MVP matrix (At least for the M part)
							 //glUniformMatrix4fv(MatrixID, 1, GL_FALSE, &myMVP.Elements[0]);

							 // Build 2 triangles (6 vertices)
							 world_vertex_ptr = PushStruct(&GameState->WorldGraphicsMemoryArena, Vertex);	
							 *world_vertex_ptr = { x0, y0, tex_ulx, tex_lry, cmd->r, cmd->g, cmd->b, cmd->a };
							 world_vertex_ptr = PushStruct(&GameState->WorldGraphicsMemoryArena, Vertex);	
							 *world_vertex_ptr = { x1, y0, tex_lrx, tex_lry, cmd->r, cmd->g, cmd->b, cmd->a };
							 world_vertex_ptr = PushStruct(&GameState->WorldGraphicsMemoryArena, Vertex);	
							 *world_vertex_ptr = { x1, y1, tex_lrx, tex_uly, cmd->r, cmd->g, cmd->b, cmd->a };
							 world_vertex_ptr = PushStruct(&GameState->WorldGraphicsMemoryArena, Vertex);	
							 *world_vertex_ptr = { x0, y0, tex_ulx, tex_lry, cmd->r, cmd->g, cmd->b, cmd->a };
							 world_vertex_ptr = PushStruct(&GameState->WorldGraphicsMemoryArena, Vertex);	
							 *world_vertex_ptr = { x1, y1, tex_lrx, tex_uly, cmd->r, cmd->g, cmd->b, cmd->a };
							 world_vertex_ptr = PushStruct(&GameState->WorldGraphicsMemoryArena, Vertex);	
							 *world_vertex_ptr = { x0, y1, tex_ulx, tex_uly, cmd->r, cmd->g, cmd->b, cmd->a };
							 world_vertex_count += 6;

							 break;
					}
			case CMD_DRAW_UI: {
						
						  const CmdDrawUI* cmd = (const CmdDrawUI*)payload;
						  
						  float cursor_y = ScrollView->view_rect.y - ScrollView->scroll_y;
						  
						  float x0 = cmd->x;
						  float y0 = cmd->y + cursor_y;
						  float x1 = cmd->x + cmd->w;
						  float y1 = cmd->y + cmd->h + cursor_y;
							
						  float r = cmd->r;
						  float g = cmd->g;
						  float b = cmd->b;
						  Rect item_rect = {x0, y0, cmd->w, cmd->h};
						  float ui_scale = (float)fb_dimensions->window_height / BASE_H;
						  v2 m = {(ScrollView->mouse_pos.x * (float)fb_dimensions->frame_buffer_width) / ui_scale, (ScrollView->mouse_pos.y * (float)fb_dimensions->frame_buffer_height) / ui_scale};
						  if(PointInRect(m, item_rect))
						  {
							  r = 1.0f;
							  g = 1.0f;
							  b = 0.0f;
						  }
						  
						  v2 selected_rect = {(ScrollView->mouse_pressed_pos.x * (float)fb_dimensions->frame_buffer_width) / ui_scale, (ScrollView->mouse_pressed_pos.y * (float)fb_dimensions->frame_buffer_height) / ui_scale};
						  if(PointInRect(selected_rect, item_rect))
						  {
							  r = 0.2f;
							  g = 0.5f;
							  b = 0.9f;
						  }
						  
						  float tex_ulx = (cmd->Frame.x / (float)GameState->Image->width); 
						  float tex_uly = (cmd->Frame.y / (float)GameState->Image->height);
						  float tex_lrx = ((cmd->Frame.x + cmd->Frame.w) / (float)GameState->Image->width); 
						  float tex_lry = ((cmd->Frame.y + cmd->Frame.h) / (float)GameState->Image->height);

						  // Build 2 triangles (6 vertices)
						  ui_vertex_ptr = PushStruct(&GameState->UIGraphicsMemoryArena, Vertex);	
						  *ui_vertex_ptr = { x0, y0, tex_ulx, tex_uly, r, g, b, cmd->a };
						  ui_vertex_ptr = PushStruct(&GameState->UIGraphicsMemoryArena, Vertex);	
						  *ui_vertex_ptr = { x1, y0, tex_lrx, tex_uly, r, g, b, cmd->a };
						  ui_vertex_ptr = PushStruct(&GameState->UIGraphicsMemoryArena, Vertex);	
						  *ui_vertex_ptr = { x1, y1, tex_lrx, tex_lry, r, g, b, cmd->a };
						  ui_vertex_ptr = PushStruct(&GameState->UIGraphicsMemoryArena, Vertex);	
						  *ui_vertex_ptr = { x0, y0, tex_ulx, tex_uly, r, g, b, cmd->a };
						  ui_vertex_ptr = PushStruct(&GameState->UIGraphicsMemoryArena, Vertex);	
						  *ui_vertex_ptr = { x1, y1, tex_lrx, tex_lry, r, g, b, cmd->a };
						  ui_vertex_ptr = PushStruct(&GameState->UIGraphicsMemoryArena, Vertex);	
						  *ui_vertex_ptr = { x0, y1, tex_ulx, tex_lry, r, g, b, cmd->a };

						  ui_vertex_count += 6;

						  break;
					     }
			case CMD_MOUSE_CLICK: {
						const CmdMouseClick* cmd = (const CmdMouseClick*)payload;
						
						v2 click_coord = {(cmd->x * (float)fb_dimensions->frame_buffer_width), (cmd->y * (float)fb_dimensions->frame_buffer_height)};
							
						// if the click is on tileset it is a pick, otherwise it is a place tile command
						// pick command is handled above in DRAW_UI command via ScrollView
						SDL_Log("clicked at  %.1f, %.1f", click_coord.x, click_coord.y);
						
						v2 world_coords = ScreenToWorld2D_FlatPerspective(click_coord.x, click_coord.y,
                                     0.0f, 0.0f, fb_dimensions->frame_buffer_width, fb_dimensions->frame_buffer_height,
                                     cmd->camera_x, cmd->camera_y, cmd->camera_z,
                                     1.04719755f, 0.0f);
						SDL_Log("camera coord:   %.1f %.1f %.1f", cmd->camera_x, cmd->camera_y, cmd->camera_z);			 
						SDL_Log("mouse click coord:   %.1f, %.1f", click_coord.x, click_coord.y);
						SDL_Log("converted world coord:   %.1f, %.1f", world_coords.x, world_coords.y);
			}
						break;
		}

		ptr += header->size;
	}
	
	// Ready for draw calls
	glBindVertexArray(r.vao);
	glBindBuffer(GL_ARRAY_BUFFER, r.vbo);

	// 1. Orphan the buffer to avoid GPU pipeline stalls on dynamic updates
	//size_t total_bytes = (world_vertex_count + ui_vertex_count) * sizeof(Vertex);
	//glBufferData(GL_ARRAY_BUFFER, total_bytes, NULL, GL_STREAM_DRAW);

	// 2. Upload World vertices at byte offset 0
	size_t world_bytes = world_vertex_count * sizeof(Vertex);
	if (world_bytes > 0) {
		glBufferSubData(GL_ARRAY_BUFFER, 0, world_bytes, WorldVertices);
	}

	// 3. Upload UI vertices immediately after World vertices
	size_t ui_bytes = ui_vertex_count * sizeof(Vertex);
	if (ui_bytes > 0) {
		glBufferSubData(GL_ARRAY_BUFFER, world_bytes, ui_bytes, UIVertices);
	}

	//SDL_Log("GL Buffer sub data world_bytes %d ui bytes %d...", world_bytes, ui_bytes);
	
	// 4. Draw Call 1: World Projection (starts at vertex index 0)
	if (world_vertex_count > 0) {
		glUniformMatrix4fv(MatrixID, 1, GL_FALSE, &myMVP.Elements[0]);
		glDrawArrays(GL_TRIANGLES, 0, world_vertex_count);
	}

	// 5. Draw Call 2: UI Projection (starts at vertex index = world_vertex_count)
	if (ui_vertex_count > 0) {
	
		float ui_x = ScrollView->view_rect.x;
		float ui_y = ScrollView->view_rect.y;
		float ui_w = ScrollView->view_rect.w;
		float ui_h = ScrollView->view_rect.h;
			
		// Convert top-left UI rect (ui_x, ui_y, ui_w, ui_h) to OpenGL lower-left framebuffer coords.
		GLint scissor_x = (GLint)(ui_x * fb_dimensions->dpi_scale);
		GLint scissor_y = (GLint)(fb_dimensions->frame_buffer_height - (ui_y + ui_h) * fb_dimensions->dpi_scale);
		GLsizei scissor_w = (GLsizei)(ui_w * fb_dimensions->dpi_scale);
		GLsizei scissor_h = (GLsizei)(ui_h * fb_dimensions->dpi_scale);
		
		glEnable(GL_SCISSOR_TEST);

		glScissor(scissor_x, scissor_y, scissor_w, scissor_h);
		
		
		float ui_scale = (float)fb_dimensions->window_height / BASE_H;
		// Virtual height stays 720; virtual width adapts to the window's aspect ratio
		float virtual_w = (float)fb_dimensions->window_width / ui_scale;
		
		calculate_ortho(virtual_w, BASE_H);
		
		glUniformMatrix4fv(MatrixID, 1, GL_FALSE, &ortho[0]);
		glDrawArrays(GL_TRIANGLES, world_vertex_count, ui_vertex_count);

		glDisable(GL_SCISSOR_TEST);
	}

	// Reset counts for the next frame
	world_vertex_count = 0;
	ui_vertex_count = 0;

	glBindVertexArray(0);
}


