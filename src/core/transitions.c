#include "retrowave/transitions.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <time.h>
#include <X11/Xlib.h>
#include <X11/extensions/Xrender.h>
#include <GL/glx.h>

// Global transition system state
static Display *global_display = NULL;
static Window global_window = None;
static GLXContext global_gl_context = NULL;
static int global_screen_width = 0;
static int global_screen_height = 0;
static bool transitions_initialized = false;

// Predefined transition configurations
TransitionConfig slide_config = {
    .type = TRANSITION_SLIDE_LEFT,
    .default_duration = 0.5,
    .use_3d = false,
    .use_textures = true,
    .use_shaders = false,
    .easing_function = 0.3
};

TransitionConfig cube_config = {
    .type = TRANSITION_CUBE_ROTATE,
    .default_duration = 0.8,
    .use_3d = true,
    .use_textures = true,
    .use_shaders = false,
    .easing_function = 0.5
};

TransitionConfig flip_config = {
    .type = TRANSITION_FLIP_HORIZONTAL,
    .default_duration = 0.6,
    .use_3d = true,
    .use_textures = true,
    .use_shaders = false,
    .easing_function = 0.4
};

TransitionConfig fade_config = {
    .type = TRANSITION_FADE,
    .default_duration = 0.4,
    .use_3d = false,
    .use_textures = true,
    .use_shaders = false,
    .easing_function = 0.2
};

TransitionConfig zoom_config = {
    .type = TRANSITION_ZOOM_IN,
    .default_duration = 0.5,
    .use_3d = true,
    .use_textures = true,
    .use_shaders = false,
    .easing_function = 0.3
};

TransitionConfig spiral_config = {
    .type = TRANSITION_SPIRAL,
    .default_duration = 1.0,
    .use_3d = true,
    .use_textures = true,
    .use_shaders = false,
    .easing_function = 0.6
};

// Easing functions
static float ease_in_out(float t) {
    return t < 0.5 ? 2 * t * t : -1 + (4 - 2 * t) * t;
}

static float ease_out(float t) {
    return 1 - (1 - t) * (1 - t);
}

static float ease_in(float t) {
    return t * t;
}

// Initialize OpenGL context for transitions
static bool init_opengl_context(Display *dpy, Window window) {
    if (!dpy || !window) return false;
    
    // OpenGL attributes
    static int visual_attribs[] = {
        GLX_RGBA,
        GLX_DEPTH_SIZE, 24,
        GLX_DOUBLEBUFFER, True,
        None
    };
    
    XVisualInfo *vi = glXChooseVisual(dpy, DefaultScreen(dpy), visual_attribs);
    if (!vi) {
        fprintf(stderr, "Failed to choose OpenGL visual\n");
        return false;
    }
    
    GLXContext gl_context = glXCreateContext(dpy, vi, NULL, True);
    if (!gl_context) {
        fprintf(stderr, "Failed to create OpenGL context\n");
        XFree(vi);
        return false;
    }
    
    if (!glXMakeCurrent(dpy, window, gl_context)) {
        fprintf(stderr, "Failed to make OpenGL context current\n");
        glXDestroyContext(dpy, gl_context);
        XFree(vi);
        return false;
    }
    
    // Set up OpenGL state
    glEnable(GL_DEPTH_TEST);
    glEnable(GL_TEXTURE_2D);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    
    // Set up projection matrix
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    transitions_set_perspective(45.0, (float)global_screen_width / global_screen_height, 0.1, 100.0);
    
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
    
    XFree(vi);
    return true;
}

// Initialize 3D transition system
bool transitions_init(Display *dpy, Window root, int screen_width, int screen_height) {
    if (transitions_initialized) return true;
    
    global_display = dpy;
    global_window = root;
    global_screen_width = screen_width;
    global_screen_height = screen_height;
    
    // Initialize OpenGL context
    if (!init_opengl_context(dpy, root)) {
        fprintf(stderr, "Failed to initialize OpenGL for transitions\n");
        return false;
    }
    
    transitions_initialized = true;
    printf("3D transition system initialized\n");
    return true;
}

// Cleanup 3D transition system
void transitions_cleanup(void) {
    if (!transitions_initialized) return;
    
    if (global_gl_context) {
        glXDestroyContext(global_display, global_gl_context);
        global_gl_context = NULL;
    }
    
    transitions_initialized = false;
    printf("3D transition system cleaned up\n");
}

// Start a 3D workspace transition
bool transition_start(Transition3D *transition, 
                      Display *dpy, 
                      Window window,
                      int from_workspace, 
                      int to_workspace, 
                      TransitionType type,
                      double duration) {
    if (!transition || !dpy || !window) return false;
    
    // Initialize transition structure
    memset(transition, 0, sizeof(Transition3D));
    
    transition->type = type;
    transition->state = STATE_STARTING;
    transition->duration = duration;
    transition->from_workspace = from_workspace;
    transition->to_workspace = to_workspace;
    transition->display = dpy;
    transition->window = window;
    transition->screen_width = global_screen_width;
    transition->screen_height = global_screen_height;
    
    // Set start time
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    transition->start_time = ts.tv_sec + ts.tv_nsec / 1000000000.0;
    
    // Initialize animation parameters
    transition->progress = 0.0;
    transition->rotation_angle = 0.0;
    transition->zoom_factor = 1.0;
    transition->fade_alpha = 0.0;
    
    // Load identity matrices
    transitions_load_identity(transition->model_matrix);
    transitions_load_identity(transition->view_matrix);
    transitions_load_identity(transition->projection_matrix);
    
    // Create workspace snapshots
    if (!transition_create_workspace_snapshot(transition, from_workspace, &transition->from_texture) ||
        !transition_create_workspace_snapshot(transition, to_workspace, &transition->to_texture)) {
        fprintf(stderr, "Failed to create workspace snapshots\n");
        return false;
    }
    
    transition->state = STATE_RUNNING;
    
    // Call start callback
    if (transition->on_start) {
        transition->on_start(from_workspace, to_workspace);
    }
    
    printf("Started 3D transition from workspace %d to %d\n", from_workspace, to_workspace);
    return true;
}

// Update transition animation
bool transition_update(Transition3D *transition, double current_time) {
    if (!transition || transition->state != STATE_RUNNING) return false;
    
    // Calculate elapsed time
    transition->elapsed = current_time - transition->start_time;
    
    // Calculate progress (0.0 to 1.0)
    transition->progress = transition->elapsed / transition->duration;
    
    // Apply easing
    float eased_progress = ease_in_out(transition->progress);
    
    // Update animation parameters based on transition type
    switch (transition->type) {
        case TRANSITION_SLIDE_LEFT:
        case TRANSITION_SLIDE_RIGHT:
        case TRANSITION_SLIDE_UP:
        case TRANSITION_SLIDE_DOWN:
            // Slide transitions use progress directly
            break;
            
        case TRANSITION_CUBE_ROTATE:
            transition->rotation_angle = eased_progress * 90.0;
            break;
            
        case TRANSITION_FLIP_HORIZONTAL:
        case TRANSITION_FLIP_VERTICAL:
            transition->rotation_angle = eased_progress * 180.0;
            break;
            
        case TRANSITION_FADE:
            transition->fade_alpha = eased_progress;
            break;
            
        case TRANSITION_ZOOM_IN:
            transition->zoom_factor = 1.0 + eased_progress * 0.5;
            break;
            
        case TRANSITION_ZOOM_OUT:
            transition->zoom_factor = 1.0 - eased_progress * 0.5;
            break;
            
        case TRANSITION_SPIRAL:
            transition->rotation_angle = eased_progress * 360.0;
            transition->zoom_factor = 1.0 + sin(eased_progress * M_PI) * 0.3;
            break;
            
        case TRANSITION_WAVE:
            transition->rotation_angle = sin(eased_progress * M_PI * 2) * 15.0;
            break;
            
        default:
            break;
    }
    
    // Call update callback
    if (transition->on_update) {
        transition->on_update(transition->progress);
    }
    
    // Check if transition is complete
    if (transition->progress >= 1.0) {
        transition->state = STATE_COMPLETE;
        transition->progress = 1.0;
        
        // Call complete callback
        if (transition->on_complete) {
            transition->on_complete(transition->from_workspace, transition->to_workspace);
        }
        
        return false;
    }
    
    return true;
}

// Render transition frame
void transition_render(Transition3D *transition) {
    if (!transition || transition->state != STATE_RUNNING) return;
    
    if (!glXMakeCurrent(transition->display, transition->window, global_gl_context)) {
        return;
    }
    
    // Clear screen
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    glClearColor(0.0, 0.0, 0.0, 1.0);
    
    // Set up view matrix
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
    
    // Position camera for 3D transitions
    if (transition->type == TRANSITION_CUBE_ROTATE || 
        transition->type == TRANSITION_FLIP_HORIZONTAL ||
        transition->type == TRANSITION_FLIP_VERTICAL ||
        transition->type == TRANSITION_ZOOM_IN ||
        transition->type == TRANSITION_ZOOM_OUT ||
        transition->type == TRANSITION_SPIRAL) {
        gluLookAt(0.0, 0.0, 5.0,  // Eye position
                  0.0, 0.0, 0.0,  // Look at position
                  0.0, 1.0, 0.0); // Up vector
    }
    
    // Apply transformations based on transition type
    switch (transition->type) {
        case TRANSITION_SLIDE_LEFT:
            glTranslatef(-transition->progress * 2.0, 0.0, 0.0);
            break;
            
        case TRANSITION_SLIDE_RIGHT:
            glTranslatef(transition->progress * 2.0, 0.0, 0.0);
            break;
            
        case TRANSITION_SLIDE_UP:
            glTranslatef(0.0, transition->progress * 2.0, 0.0);
            break;
            
        case TRANSITION_SLIDE_DOWN:
            glTranslatef(0.0, -transition->progress * 2.0, 0.0);
            break;
            
        case TRANSITION_CUBE_ROTATE:
            glRotatef(transition->rotation_angle, 0.0, 1.0, 0.0);
            break;
            
        case TRANSITION_FLIP_HORIZONTAL:
            glRotatef(transition->rotation_angle, 0.0, 1.0, 0.0);
            break;
            
        case TRANSITION_FLIP_VERTICAL:
            glRotatef(transition->rotation_angle, 1.0, 0.0, 0.0);
            break;
            
        case TRANSITION_ZOOM_IN:
            glScalef(transition->zoom_factor, transition->zoom_factor, transition->zoom_factor);
            break;
            
        case TRANSITION_ZOOM_OUT:
            glScalef(transition->zoom_factor, transition->zoom_factor, transition->zoom_factor);
            break;
            
        case TRANSITION_SPIRAL:
            glRotatef(transition->rotation_angle, 0.0, 1.0, 0.0);
            glTranslatef(cos(transition->rotation_angle * M_PI / 180.0) * 0.5, 
                       sin(transition->rotation_angle * M_PI / 180.0) * 0.5, 0.0);
            glScalef(transition->zoom_factor, transition->zoom_factor, transition->zoom_factor);
            break;
            
        case TRANSITION_WAVE:
            glRotatef(transition->rotation_angle, 0.0, 0.0, 1.0);
            break;
            
        default:
            break;
    }
    
    // Render workspace textures
    glEnable(GL_TEXTURE_2D);
    
    // Render from workspace (fading out)
    glBindTexture(GL_TEXTURE_2D, transition->from_texture);
    glColor4f(1.0, 1.0, 1.0, 1.0 - transition->progress);
    
    glBegin(GL_QUADS);
    glTexCoord2f(0.0, 0.0); glVertex3f(-1.0, -1.0, 0.0);
    glTexCoord2f(1.0, 0.0); glVertex3f(1.0, -1.0, 0.0);
    glTexCoord2f(1.0, 1.0); glVertex3f(1.0, 1.0, 0.0);
    glTexCoord2f(0.0, 1.0); glVertex3f(-1.0, 1.0, 0.0);
    glEnd();
    
    // Render to workspace (fading in)
    glBindTexture(GL_TEXTURE_2D, transition->to_texture);
    glColor4f(1.0, 1.0, 1.0, transition->progress);
    
    glBegin(GL_QUADS);
    glTexCoord2f(0.0, 0.0); glVertex3f(-1.0, -1.0, 0.0);
    glTexCoord2f(1.0, 0.0); glVertex3f(1.0, -1.0, 0.0);
    glTexCoord2f(1.0, 1.0); glVertex3f(1.0, 1.0, 0.0);
    glTexCoord2f(0.0, 1.0); glVertex3f(-1.0, 1.0, 0.0);
    glEnd();
    
    glDisable(GL_TEXTURE_2D);
    
    // Swap buffers
    glXSwapBuffers(transition->display, transition->window);
}

// Check if transition is active
bool transition_is_active(Transition3D *transition) {
    return transition && (transition->state == STATE_STARTING || 
                         transition->state == STATE_RUNNING || 
                         transition->state == STATE_FINISHING);
}

// Stop transition
void transition_stop(Transition3D *transition) {
    if (!transition) return;
    
    transition->state = STATE_COMPLETE;
    
    // Clean up textures
    if (transition->from_texture) {
        glDeleteTextures(1, &transition->from_texture);
        transition->from_texture = 0;
    }
    
    if (transition->to_texture) {
        glDeleteTextures(1, &transition->to_texture);
        transition->to_texture = 0;
    }
}

// Create workspace snapshot texture
bool transition_create_workspace_snapshot(Transition3D *transition, 
                                        int workspace_id, 
                                        GLuint *texture) {
    if (!transition || !texture) return false;
    
    // Create texture
    glGenTextures(1, texture);
    glBindTexture(GL_TEXTURE_2D, *texture);
    
    // Set texture parameters
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    
    // Create a simple colored texture for now
    // In a real implementation, this would capture the actual workspace
    unsigned char *pixels = malloc(transition->screen_width * transition->screen_height * 4);
    if (!pixels) {
        glDeleteTextures(1, texture);
        return false;
    }
    
    // Generate a simple pattern based on workspace ID
    for (int y = 0; y < transition->screen_height; y++) {
        for (int x = 0; x < transition->screen_width; x++) {
            int index = (y * transition->screen_width + x) * 4;
            
            // Create a gradient pattern
            float r = (float)x / transition->screen_width;
            float g = (float)y / transition->screen_height;
            float b = (float)workspace_id / 8.0; // Assuming 8 workspaces
            
            pixels[index + 0] = (unsigned char)(r * 255);
            pixels[index + 1] = (unsigned char)(g * 255);
            pixels[index + 2] = (unsigned char)(b * 255);
            pixels[index + 3] = 255; // Alpha
        }
    }
    
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, 
                 transition->screen_width, transition->screen_height, 
                 0, GL_RGBA, GL_UNSIGNED_BYTE, pixels);
    
    free(pixels);
    return true;
}

// Utility functions
void transitions_set_perspective(float fov, float aspect, float near, float far) {
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    gluPerspective(fov, aspect, near, far);
}

void transitions_load_identity(float *matrix) {
    if (!matrix) return;
    
    for (int i = 0; i < 16; i++) {
        matrix[i] = (i % 5 == 0) ? 1.0 : 0.0;
    }
}

void transitions_multiply_matrix(float *result, float *a, float *b) {
    if (!result || !a || !b) return;
    
    for (int i = 0; i < 4; i++) {
        for (int j = 0; j < 4; j++) {
            result[i * 4 + j] = 0.0;
            for (int k = 0; k < 4; k++) {
                result[i * 4 + j] += a[i * 4 + k] * b[k * 4 + j];
            }
        }
    }
}

void transitions_translate(float *matrix, float x, float y, float z) {
    if (!matrix) return;
    
    float translation[16] = {
        1.0, 0.0, 0.0, x,
        0.0, 1.0, 0.0, y,
        0.0, 0.0, 1.0, z,
        0.0, 0.0, 0.0, 1.0
    };
    
    float result[16];
    transitions_multiply_matrix(result, matrix, translation);
    
    for (int i = 0; i < 16; i++) {
        matrix[i] = result[i];
    }
}

void transitions_rotate(float *matrix, float angle, float x, float y, float z) {
    if (!matrix) return;
    
    float rad = angle * M_PI / 180.0;
    float c = cos(rad);
    float s = sin(rad);
    
    // Normalize axis
    float length = sqrt(x * x + y * y + z * z);
    if (length > 0.0) {
        x /= length;
        y /= length;
        z /= length;
    }
    
    // Create rotation matrix
    float rotation[16] = {
        c + x * x * (1 - c),     x * y * (1 - c) - z * s,  x * z * (1 - c) + y * s,  0.0,
        y * x * (1 - c) + z * s, c + y * y * (1 - c),     y * z * (1 - c) - x * s,  0.0,
        z * x * (1 - c) - y * s, z * y * (1 - c) + x * s,  c + z * z * (1 - c),      0.0,
        0.0,                     0.0,                     0.0,                     1.0
    };
    
    float result[16];
    transitions_multiply_matrix(result, matrix, rotation);
    
    for (int i = 0; i < 16; i++) {
        matrix[i] = result[i];
    }
}

void transitions_scale(float *matrix, float x, float y, float z) {
    if (!matrix) return;
    
    float scale[16] = {
        x,   0.0, 0.0, 0.0,
        0.0, y,   0.0, 0.0,
        0.0, 0.0, z,   0.0,
        0.0, 0.0, 0.0, 1.0
    };
    
    float result[16];
    transitions_multiply_matrix(result, matrix, scale);
    
    for (int i = 0; i < 16; i++) {
        matrix[i] = result[i];
    }
}
