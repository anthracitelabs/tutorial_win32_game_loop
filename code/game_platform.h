#if !defined(GAME_PLATFORM_H)
#define GAME_PLATFORM_H

typedef unsigned char      uint8;
typedef unsigned short     uint16;
typedef unsigned int       uint32;
typedef unsigned long long uint64;

typedef signed char        int8;
typedef signed short       int16;
typedef signed int         int32;
typedef signed long long   int64;

typedef int32                b32; // Used explicitly for boolean values (padded to 32 bits for speed)

#include "game_math.h"
#include "ui_scroll_view.h"


#define ArrayCount(Array) (sizeof(Array) / sizeof((Array)[0]))

#if DEBUG_BUILD
#define Assert(Expression) if (!(Expression)) { *(int *)0 = 0; }
#else
#define Assert(Expression)
#endif

struct png_contents
{
	uint32 ContentsSize;
	void* Contents;
	int width, height;
};

#define PLATFORM_READ_PNG(name) png_contents name(char *FileName)
typedef PLATFORM_READ_PNG(read_PNG_contents);

#define PLATFORM_FREE_PNG(name) void name(unsigned char *Data)
typedef PLATFORM_FREE_PNG(free_stb_memory);
/*
#define PLATFORM_WRITE_ENTIRE_FILE(name) bool32 name(char *Filename, uint32 MemorySize, void *Memory)
typedef PLATFORM_WRITE_ENTIRE_FILE(platform_write_entire_file);*/



struct game_memory
{
    bool IsInitialized;

    uint64 PermanentStorageSize;
    void *PermanentStorage; // Must be cleared to zero at startup

    uint64 TransientStorageSize;
    void *TransientStorage; // Must be cleared to zero at startup
	
	read_PNG_contents *ReadPNG; 
	free_stb_memory *FreePNG;
};

#define PushStruct(Arena, type) (type *)PushSize_(Arena, sizeof(type))
#define PushArray(Arena, Count, type) (type *)PushSize_(Arena, (Count)*sizeof(type))

struct memory_arena
{
    size_t Capacity;
    uint8_t *Buffer;
    size_t Offset;
};

void InitializeArena(memory_arena *Arena, size_t Size, void *Base)
{	
    Arena->Capacity = Size;
    Arena->Buffer = (uint8_t *)Base;
	
	uint8_t* ptr = Arena->Buffer;
	
	size_t free_block_size = Size;
	for(size_t i = 0; i < free_block_size; i++)
	{
		*ptr++ = 0x00;
	}
		
    Arena->Offset = 0;
}

struct frame
{
	int x, y;
	int w, h;
};

struct frame_buffer_dimensions
{
	int frame_buffer_width;
	int frame_buffer_height;
	float dpi_scale;
	
	int window_width;
	int window_height;
};

typedef enum {
	CMD_CLEAR = 1,
	CMD_DRAW_RECTANGLE, 
	CMD_DRAW_UI, 
	CMD_CAMERA,
	CMD_MOUSE_CLICK
} CmdType;

typedef struct {
    uint16_t type;
    uint16_t size;
} CmdHeader;

typedef struct {
    float r, g, b, a;
} CmdClear;

typedef struct {
	float x, y, w, h;
	frame Frame;
	bool faceRight;
	float r, g, b, a;
} CmdDrawRectangle;

typedef struct {
    float x, y, w, h;
    frame Frame;
    float r, g, b, a;
} CmdDrawUI;

typedef struct {
    float x, y, z;
} CmdCamera;

typedef struct {
    float x, y;
	float camera_x, camera_y, camera_z;
} CmdMouseClick;


void ResetArena(memory_arena *Arena) {
    Arena->Offset = 0;
}

void *PushSize_(memory_arena *Arena, size_t Size)
{
	// Alignment must be a power of two (e.g., 4, 8, 16, 32)
	size_t aligned_offset = (Arena->Offset + 7) & ~((size_t)7);

    // Ensure you don't run out of memory
    Assert((aligned_offset + Size) <= Arena->Capacity);
    
    // Grab the pointer to the start of this specific allocation
    void *Result = Arena->Buffer + aligned_offset;
    
    // Move the pointer forward for the next allocation
    Arena->Offset = aligned_offset + Size;
    
    return(Result);
}

// Core allocation function: writes header and returns pointer to payload
void* cmd_buffer_push_raw(memory_arena *Arena, uint16_t type, size_t payload_size) {
    // Align current offset to an 8-byte boundary
    size_t aligned_offset = (Arena->Offset + 7) & ~((size_t)7);
    size_t total_size = sizeof(CmdHeader) + payload_size;

	// Ensure you don't run out of memory
	Assert(aligned_offset + total_size <= Arena->Capacity);

    CmdHeader* header = (CmdHeader*)(Arena->Buffer + aligned_offset);
    header->type = type;
    header->size = (uint16_t)total_size;

    Arena->Offset = aligned_offset + total_size;
	
    // Return memory address immediately following the header
    return (void*)(header + 1);
}

// Type-safe helper macro for pushing structs
#define CMD_PUSH(cb, type_enum, struct_type) \
    ((struct_type*)cmd_buffer_push_raw((cb), (type_enum), sizeof(struct_type)))


struct game_button_state	// CONTROLLER BUTTON STATES
{
	int32 HalfTransitionCount;
	bool EndedDown;
};

struct game_controller_input	// SINGLE GAME CONTROLLER
{
	bool IsAnalog = false; 
	bool IsConnected = false;

	// Analog Part
	float StickAverageX;
	float StickAverageY;
    
	union
	{
		game_button_state Buttons[10];
		struct	
		{
			// Digital Part
			game_button_state MoveUp;
			game_button_state MoveDown;
			game_button_state MoveLeft;
			game_button_state MoveRight;
			game_button_state Button_A;
			game_button_state Button_B;
			game_button_state Button_X;
			game_button_state Button_Y;
			game_button_state LeftShoulder;
			game_button_state RightShoulder;
		};
	};
};

struct game_input	// ALL CONTROLLERS STORED IN A STRUCT
{
	game_controller_input Controllers[2]; // 4 game controllers and a keyboard
	
	v2 Mouse;
	game_button_state MouseButtons[3];
	float MouseWheel;
};

/*
 * (Rising Edge + Sub-Frame Taps): Returns true if the button was pressed at least once during the frame, even if the player released it before the frame ended.
 * HalfTransitionCount > 1: Guarantees at least one full press occurred during the frame, even if the button ended up (EndedDown == false).
 * HalfTransitionCount == 1 && State.EndedDown: Catches a standard press where the button started up and ended down.
 */
inline bool WasPressed(game_button_state State) {
    bool Result = ((State.HalfTransitionCount > 1) ||
                     ((State.HalfTransitionCount == 1) && (State.EndedDown)));
    return Result;
}

inline void ResetButton(game_button_state* State)
{
	State->HalfTransitionCount = 0;
	State->EndedDown = false;
}

/*
 * (Falling Edge + Sub-Frame Releases): Returns true if the button was released at least once during the frame, even if it was pressed and released within that same frame.
 */
inline bool WasReleased(game_button_state State) {
    bool Result = ((State.HalfTransitionCount > 1) ||
                     ((State.HalfTransitionCount == 1) && (!State.EndedDown)));
    return Result;
}

/*
 * (Currently Held): Returns true if the button is physically held down at the end of the frame. Use this for continuous actions like movement, holding up a shield, or firing an automatic weapon.
 */
inline bool IsDown(game_button_state State) {
    return State.EndedDown;
}

/*
 * (Held Without Transition): Returns true if the button is down and did not change state this frame (i.e., it was already down from the previous frame). 
 * Useful if you need to separate the initial press frame from sustained holding.
 */
inline bool IsHeld(game_button_state State) {
    return (State.EndedDown && (State.HalfTransitionCount == 0));
}
	
#endif
