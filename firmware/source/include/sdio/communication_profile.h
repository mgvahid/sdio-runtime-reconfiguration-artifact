#ifndef SDIO_COMMUNICATION_PROFILE_H
#define SDIO_COMMUNICATION_PROFILE_H

int is_endpoint_enabled(const char *topic);

void apply_communication_profile(const char *profile_name);
void publish_communication_profiles(void);
void show_communication_status(void);

void set_endpoint_enabled(const char *name, int enabled);
void set_endpoint_enabled_silent(const char *name, int enabled);
void publish_endpoint_list(void);
void publish_endpoint_status(const char *name);
const char *sdio_get_active_communication_profile(void);

#endif