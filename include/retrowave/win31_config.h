#ifndef RETROWAVE_WIN31_CONFIG_H
#define RETROWAVE_WIN31_CONFIG_H

#include <stdbool.h>

// Initialize configuration system
void win31_config_init(void);

// Cleanup configuration system
void win31_config_cleanup(void);

// Set default configuration values
void win31_config_set_defaults(void);

// Load/save configuration
bool win31_config_load(const char *filepath);
bool win31_config_save(const char *filepath);

// Get values
const char* win31_config_get_string(const char *section, const char *key, const char *default_value);
int win31_config_get_int(const char *section, const char *key, int default_value);
bool win31_config_get_bool(const char *section, const char *key, bool default_value);
float win31_config_get_float(const char *section, const char *key, float default_value);

// Set values
void win31_config_set_string(const char *section, const char *key, const char *value);
void win31_config_set_int(const char *section, const char *key, int value);
void win31_config_set_bool(const char *section, const char *key, bool value);
void win31_config_set_float(const char *section, const char *key, float value);

// Status
bool win31_config_is_modified(void);
const char* win31_config_get_path(void);

#endif // RETROWAVE_WIN31_CONFIG_H
