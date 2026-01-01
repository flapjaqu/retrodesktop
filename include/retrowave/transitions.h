#ifndef RETROWAVE_TRANSITIONS_H
#define RETROWAVE_TRANSITIONS_H

#include <X11/Xlib.h>
#include <GL/gl.h>
#include <GL/glu.h>
#include <GL/glx.h>
#include <stdbool.h>

// Transition types
typedef enum {
    TRANSITION_NONE = 0,
    TRANSITION_SLIDE_LEFT,
    TRANSITION_SLIDE_RIGHT,
    TRANSITION_SLIDE_UP,
    TRANSITION_SLIDE_DOWN,
    TRANSITION_CUBE_ROTATE,
    TRANSITION_FLIP_HORIZONTAL,
    TRANSITION_FLIP_VERTICAL,
    TRANSITION_FADE,
    TRANSITION_ZOOM_IN,
    TRANSITION_ZOOM_OUT,
    TRANSITION_SPIRAL,
    TRANSITION_WAVE
} TransitionType;

// Transition configuration structure
typedef struct {
    TransitionType type;
    double default_duration;
    bool use_3d;
    bool use_textures;
    bool use_shaders;
    float easing_function;  // 0.0 = linear, 1.0 = ease-in-out
} TransitionConfig;

// Transition state
typedef enum {
    STATE_INACTIVE,
    STATE_STARTING,
    STATE_RUNNING,
    STATE_FINISHING,
    STATE_COMPLETE
} TransitionState;

// 3D workspace transition structure
typedef struct {
    TransitionType type;
    TransitionState state;
    
    // Timing
    double duration;        // Transition duration in seconds
    double elapsed;         // Time elapsed since start
    double start_time;      // Start timestamp
    
    // Workspace information
    int from_workspace;
    int to_workspace;
    
    // Screen dimensions
    int screen_width;
    int screen_height;
    
    // OpenGL context
    Display *display;
    Window window;
    GLXContext gl_context;
    
    // Animation parameters
    float progress;         // 0.0 to 1.0
    float rotation_angle;   // For rotation transitions
    float zoom_factor;      // For zoom transitions
    float fade_alpha;       // For fade transitions
    
    // 3D transformation matrices
    float model_matrix[16];
    float view_matrix[16];
    float projection_matrix[16];
    
    // Texture handles for workspace snapshots
    GLuint from_texture;
    GLuint to_texture;
    
    // Animation callbacks
    void (*on_start)(int from, int to);
    void (*on_complete)(int from, int to);
    void (*on_update)(float progress);
} Transition3D;

// Initialize 3D transition system
bool transitions_init(Display *dpy, Window root, int screen_width, int screen_height);

// Cleanup 3D transition system
void transitions_cleanup(void);

// Start a 3D workspace transition
bool transition_start(Transition3D *transition, 
                      Display *dpy, 
                      Window window,
                      int from_workspace, 
                      int to_workspace, 
                      TransitionType type,
                      double duration);

// Update transition animation
bool transition_update(Transition3D *transition, double current_time);

// Render transition frame
void transition_render(Transition3D *transition);

// Check if transition is active
bool transition_is_active(Transition3D *transition);

// Stop transition
void transition_stop(Transition3D *transition);

// Create workspace snapshot texture
bool transition_create_workspace_snapshot(Transition3D *transition, 
                                        int workspace_id, 
                                        GLuint *texture);

// Utility functions
void transitions_set_perspective(float fov, float aspect, float near, float far);
void transitions_load_identity(float *matrix);
void transitions_multiply_matrix(float *result, float *a, float *b);
void transitions_translate(float *matrix, float x, float y, float z);
void transitions_rotate(float *matrix, float angle, float x, float y, float z);
void transitions_scale(float *matrix, float x, float y, float z);

// Predefined transition configurations
extern TransitionConfig slide_config;
extern TransitionConfig cube_config;
extern TransitionConfig flip_config;
extern TransitionConfig fade_config;
extern TransitionConfig zoom_config;
extern TransitionConfig spiral_config;

#endif // RETROWAVE_TRANSITIONS_H
